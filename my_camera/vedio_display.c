#include <errno.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <linux/videodev2.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <unistd.h>

#define CAMERA_DEVICE "/dev/video1"
#define FRAME_WIDTH 640
#define FRAME_HEIGHT 480
#define BUFFER_COUNT 4

struct Buffer
{
    void *start;
    size_t length;
};

static int fd_fb = -1;
static struct fb_var_screeninfo var;
static struct fb_fix_screeninfo fix;
static unsigned char *fb_base = NULL;
static int lcd_w = 800;
static int lcd_h = 480;
static int fb_bytes_per_pixel = 4;

static int xioctl(int fd, unsigned long request, void *arg)
{
    int result;
    do {
        result = ioctl(fd, request, arg);
    } while (result < 0 && errno == EINTR);
    return result;
}

static unsigned char clip_value(int value)
{
    if (value > 255) {
        return 255;
    }
    if (value < 0) {
        return 0;
    }
    return (unsigned char)value;
}

static uint32_t channel_to_field(unsigned char value, struct fb_bitfield field)
{
    uint32_t scaled = value;

    if (field.length == 0) {
        return 0;
    }
    if (field.length < 8) {
        scaled >>= 8 - field.length;
    } else if (field.length > 8) {
        scaled <<= field.length - 8;
    }

    return scaled << field.offset;
}

static void yuyv_to_rgb24(const unsigned char *yuyv,
                          unsigned char *rgb,
                          int width,
                          int height,
                          int yuyv_bytes_per_line)
{
    for (int row = 0; row < height; ++row) {
        const unsigned char *src = yuyv + row * yuyv_bytes_per_line;
        unsigned char *dst = rgb + row * width * 3;

        for (int col = 0; col + 1 < width; col += 2) {
            const int y0 = src[0];
            const int u = src[1];
            const int y1 = src[2];
            const int v = src[3];

            const int c0 = y0 - 16;
            const int c1 = y1 - 16;
            const int d = u - 128;
            const int e = v - 128;

            dst[col * 3 + 0] = clip_value((298 * c0 + 409 * e + 128) >> 8);
            dst[col * 3 + 1] = clip_value((298 * c0 - 100 * d - 208 * e + 128) >> 8);
            dst[col * 3 + 2] = clip_value((298 * c0 + 516 * d + 128) >> 8);

            dst[(col + 1) * 3 + 0] = clip_value((298 * c1 + 409 * e + 128) >> 8);
            dst[(col + 1) * 3 + 1] = clip_value((298 * c1 - 100 * d - 208 * e + 128) >> 8);
            dst[(col + 1) * 3 + 2] = clip_value((298 * c1 + 516 * d + 128) >> 8);

            src += 4;
        }
    }
}

static int framebuffer_open(void)
{
    fd_fb = open("/dev/fb0", O_RDWR);
    if (fd_fb < 0) {
        perror("/dev/fb0");
        return -1;
    }

    if (ioctl(fd_fb, FBIOGET_VSCREENINFO, &var) < 0) {
        perror("FBIOGET_VSCREENINFO");
        return -1;
    }

    if (ioctl(fd_fb, FBIOGET_FSCREENINFO, &fix) < 0) {
        perror("FBIOGET_FSCREENINFO");
        return -1;
    }

    lcd_w = (int)var.xres;
    lcd_h = (int)var.yres;
    fb_bytes_per_pixel = (int)var.bits_per_pixel / 8;

    if (fb_bytes_per_pixel < 3 || fb_bytes_per_pixel > 4) {
        fprintf(stderr, "Framebuffer is %u bpp, expected RGB888/RGB8888\n", var.bits_per_pixel);
        return -1;
    }

    size_t map_size = fix.smem_len;
    if (map_size == 0) {
        map_size = (size_t)fix.line_length * var.yres_virtual;
    }

    fb_base = mmap(NULL, map_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd_fb, 0);
    if (fb_base == MAP_FAILED) {
        fb_base = NULL;
        perror("mmap framebuffer");
        return -1;
    }

    return 0;
}

static void framebuffer_close(void)
{
    if (fb_base != NULL) {
        size_t map_size = fix.smem_len;
        if (map_size == 0) {
            map_size = (size_t)fix.line_length * var.yres_virtual;
        }
        munmap(fb_base, map_size);
        fb_base = NULL;
    }

    if (fd_fb >= 0) {
        close(fd_fb);
        fd_fb = -1;
    }
}

static void lcd_show_rgb(const unsigned char *rgbdata, int w, int h)
{
    const int show_w = w < lcd_w ? w : lcd_w;
    const int show_h = h < lcd_h ? h : lcd_h;

    for (int y = 0; y < show_h; ++y) {
        const unsigned char *src_line = rgbdata + y * w * 3;
        unsigned char *dst_line = fb_base + y * fix.line_length;

        for (int x = 0; x < show_w; ++x) {
            const unsigned char *src = src_line + x * 3;
            uint32_t pixel = 0;

            pixel |= channel_to_field(src[0], var.red);
            pixel |= channel_to_field(src[1], var.green);
            pixel |= channel_to_field(src[2], var.blue);

            memcpy(dst_line + x * fb_bytes_per_pixel, &pixel, fb_bytes_per_pixel);
        }
    }
}

int main(void)
{
    int fd = -1;
    int ret = 0;
    struct Buffer buffers[BUFFER_COUNT];
    unsigned int buffer_count = 0;
    unsigned char *rgbdata = NULL;
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    memset(buffers, 0, sizeof(buffers));

    if (framebuffer_open() < 0) {
        goto cleanup;
    }

    fd = open(CAMERA_DEVICE, O_RDWR);
    if (fd < 0) {
        perror(CAMERA_DEVICE);
        goto cleanup;
    }

    struct v4l2_capability capability;
    memset(&capability, 0, sizeof(capability));
    if (xioctl(fd, VIDIOC_QUERYCAP, &capability) < 0) {
        perror("VIDIOC_QUERYCAP");
        goto cleanup;
    }

    unsigned int capabilities = capability.capabilities;
#ifdef V4L2_CAP_DEVICE_CAPS
    if (capability.capabilities & V4L2_CAP_DEVICE_CAPS) {
        capabilities = capability.device_caps;
    }
#endif

    if (!(capabilities & V4L2_CAP_VIDEO_CAPTURE) || !(capabilities & V4L2_CAP_STREAMING)) {
        fprintf(stderr, "%s is not a streaming capture device\n", CAMERA_DEVICE);
        goto cleanup;
    }

    struct v4l2_format format;
    memset(&format, 0, sizeof(format));
    format.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    format.fmt.pix.width = FRAME_WIDTH;
    format.fmt.pix.height = FRAME_HEIGHT;
    format.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
    format.fmt.pix.field = V4L2_FIELD_ANY;

    if (xioctl(fd, VIDIOC_S_FMT, &format) < 0) {
        perror("VIDIOC_S_FMT");
        goto cleanup;
    }

    if (format.fmt.pix.pixelformat != V4L2_PIX_FMT_YUYV) {
        fprintf(stderr, "Camera did not accept YUYV format\n");
        goto cleanup;
    }

    const int width = (int)format.fmt.pix.width;
    const int height = (int)format.fmt.pix.height;
    const int yuyv_bytes_per_line = format.fmt.pix.bytesperline > 0
        ? (int)format.fmt.pix.bytesperline
        : width * 2;

    struct v4l2_requestbuffers request_buffers;
    memset(&request_buffers, 0, sizeof(request_buffers));
    request_buffers.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    request_buffers.count = BUFFER_COUNT;
    request_buffers.memory = V4L2_MEMORY_MMAP;

    if (xioctl(fd, VIDIOC_REQBUFS, &request_buffers) < 0) {
        perror("VIDIOC_REQBUFS");
        goto cleanup;
    }

    if (request_buffers.count < 2) {
        fprintf(stderr, "Insufficient V4L2 buffer memory\n");
        goto cleanup;
    }

    buffer_count = request_buffers.count;
    if (buffer_count > BUFFER_COUNT) {
        buffer_count = BUFFER_COUNT;
    }

    for (unsigned int i = 0; i < buffer_count; ++i) {
        struct v4l2_buffer buffer;
        memset(&buffer, 0, sizeof(buffer));
        buffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buffer.memory = V4L2_MEMORY_MMAP;
        buffer.index = i;

        if (xioctl(fd, VIDIOC_QUERYBUF, &buffer) < 0) {
            perror("VIDIOC_QUERYBUF");
            goto cleanup;
        }

        buffers[i].length = buffer.length;
        buffers[i].start = mmap(NULL,
                                buffer.length,
                                PROT_READ | PROT_WRITE,
                                MAP_SHARED,
                                fd,
                                buffer.m.offset);
        if (buffers[i].start == MAP_FAILED) {
            buffers[i].start = NULL;
            perror("mmap camera");
            goto cleanup;
        }

        if (xioctl(fd, VIDIOC_QBUF, &buffer) < 0) {
            perror("VIDIOC_QBUF");
            goto cleanup;
        }
    }

    rgbdata = malloc((size_t)width * height * 3);
    if (rgbdata == NULL) {
        perror("malloc rgbdata");
        goto cleanup;
    }

    if (xioctl(fd, VIDIOC_STREAMON, &type) < 0) {
        perror("VIDIOC_STREAMON");
        goto cleanup;
    }

    while (1) {
        struct v4l2_buffer read_buffer;
        memset(&read_buffer, 0, sizeof(read_buffer));
        read_buffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        read_buffer.memory = V4L2_MEMORY_MMAP;

        ret = xioctl(fd, VIDIOC_DQBUF, &read_buffer);
        if (ret < 0) {
            perror("VIDIOC_DQBUF");
            break;
        }

        if (read_buffer.index < buffer_count) {
            yuyv_to_rgb24((const unsigned char *)buffers[read_buffer.index].start,
                          rgbdata,
                          width,
                          height,
                          yuyv_bytes_per_line);
            lcd_show_rgb(rgbdata, width, height);
        }

        if (xioctl(fd, VIDIOC_QBUF, &read_buffer) < 0) {
            perror("VIDIOC_QBUF");
            break;
        }
    }

cleanup:
    if (fd >= 0) {
        xioctl(fd, VIDIOC_STREAMOFF, &type);
    }

    for (unsigned int i = 0; i < buffer_count; ++i) {
        if (buffers[i].start != NULL) {
            munmap(buffers[i].start, buffers[i].length);
        }
    }

    free(rgbdata);

    if (fd >= 0) {
        close(fd);
    }

    framebuffer_close();
    return 0;
}
