#include "mycamera.h"

#include <QByteArray>
#include <QDebug>

#include <errno.h>
#include <fcntl.h>
#include <linux/videodev2.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/select.h>
#include <unistd.h>

namespace {
const int kBufferCount = 4;
}

mycamera::mycamera(QObject *parent)
    : QObject(parent)
    , m_fd(-1)
    , m_width(640)
    , m_height(480)
    , m_yuyvBytesPerLine(640 * 2)
    , m_streaming(false)
{
}

mycamera::~mycamera()
{
    closeDevice();
}

bool mycamera::openDevice(const QString &deviceName, int width, int height)
{
    closeDevice();

    if (deviceName.isEmpty()) {
        setError(QStringLiteral("No V4L2 device selected"));
        return false;
    }

    m_deviceName = deviceName;
    m_width = width;
    m_height = height;
    m_yuyvBytesPerLine = width * 2;

    const QByteArray deviceNameBytes = deviceName.toLocal8Bit();
    m_fd = ::open(deviceNameBytes.constData(), O_RDWR | O_NONBLOCK, 0);
    if (m_fd < 0) {
        setError(QStringLiteral("Open %1 failed: %2")
                     .arg(deviceName, QString::fromLocal8Bit(strerror(errno))));
        return false;
    }

    v4l2_capability capability;
    memset(&capability, 0, sizeof(capability));
    if (xioctl(VIDIOC_QUERYCAP, &capability) < 0) {
        setError(QStringLiteral("VIDIOC_QUERYCAP failed: %1")
                     .arg(QString::fromLocal8Bit(strerror(errno))));
        closeDevice();
        return false;
    }

    quint32 capabilities = capability.capabilities;
#ifdef V4L2_CAP_DEVICE_CAPS
    if (capability.capabilities & V4L2_CAP_DEVICE_CAPS) {
        capabilities = capability.device_caps;
    }
#endif

    if (!(capabilities & V4L2_CAP_VIDEO_CAPTURE)) {
        setError(QStringLiteral("%1 is not a video capture device").arg(deviceName));
        closeDevice();
        return false;
    }

    if (!(capabilities & V4L2_CAP_STREAMING)) {
        setError(QStringLiteral("%1 does not support streaming mmap").arg(deviceName));
        closeDevice();
        return false;
    }

    v4l2_format format;
    memset(&format, 0, sizeof(format));
    format.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    format.fmt.pix.width = width;
    format.fmt.pix.height = height;
    format.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
    format.fmt.pix.field = V4L2_FIELD_ANY;

    if (xioctl(VIDIOC_S_FMT, &format) < 0) {
        setError(QStringLiteral("VIDIOC_S_FMT failed: %1")
                     .arg(QString::fromLocal8Bit(strerror(errno))));
        closeDevice();
        return false;
    }

    if (format.fmt.pix.pixelformat != V4L2_PIX_FMT_YUYV) {
        setError(QStringLiteral("The camera did not accept YUYV format"));
        closeDevice();
        return false;
    }

    m_width = static_cast<int>(format.fmt.pix.width);
    m_height = static_cast<int>(format.fmt.pix.height);
    m_yuyvBytesPerLine = format.fmt.pix.bytesperline > 0
        ? static_cast<int>(format.fmt.pix.bytesperline)
        : m_width * 2;

    v4l2_requestbuffers requestBuffers;
    memset(&requestBuffers, 0, sizeof(requestBuffers));
    requestBuffers.count = kBufferCount;
    requestBuffers.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    requestBuffers.memory = V4L2_MEMORY_MMAP;

    if (xioctl(VIDIOC_REQBUFS, &requestBuffers) < 0) {
        setError(QStringLiteral("VIDIOC_REQBUFS failed: %1")
                     .arg(QString::fromLocal8Bit(strerror(errno))));
        closeDevice();
        return false;
    }

    if (requestBuffers.count < 2) {
        setError(QStringLiteral("Insufficient V4L2 buffer memory"));
        closeDevice();
        return false;
    }

    for (quint32 i = 0; i < requestBuffers.count; ++i) {
        v4l2_buffer buffer;
        memset(&buffer, 0, sizeof(buffer));
        buffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buffer.memory = V4L2_MEMORY_MMAP;
        buffer.index = i;

        if (xioctl(VIDIOC_QUERYBUF, &buffer) < 0) {
            setError(QStringLiteral("VIDIOC_QUERYBUF failed: %1")
                         .arg(QString::fromLocal8Bit(strerror(errno))));
            closeDevice();
            return false;
        }

        void *start = mmap(nullptr,
                           buffer.length,
                           PROT_READ | PROT_WRITE,
                           MAP_SHARED,
                           m_fd,
                           buffer.m.offset);
        if (start == MAP_FAILED) {
            setError(QStringLiteral("mmap failed: %1")
                         .arg(QString::fromLocal8Bit(strerror(errno))));
            closeDevice();
            return false;
        }

        Buffer mappedBuffer;
        mappedBuffer.start = start;
        mappedBuffer.length = buffer.length;
        m_buffers.append(mappedBuffer);
    }

    for (int i = 0; i < m_buffers.size(); ++i) {
        v4l2_buffer buffer;
        memset(&buffer, 0, sizeof(buffer));
        buffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buffer.memory = V4L2_MEMORY_MMAP;
        buffer.index = static_cast<quint32>(i);

        if (xioctl(VIDIOC_QBUF, &buffer) < 0) {
            setError(QStringLiteral("VIDIOC_QBUF failed: %1")
                         .arg(QString::fromLocal8Bit(strerror(errno))));
            closeDevice();
            return false;
        }
    }

    v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (xioctl(VIDIOC_STREAMON, &type) < 0) {
        setError(QStringLiteral("VIDIOC_STREAMON failed: %1")
                     .arg(QString::fromLocal8Bit(strerror(errno))));
        closeDevice();
        return false;
    }

    m_streaming = true;
    qDebug() << "V4L2 camera opened:" << m_deviceName << m_width << "x" << m_height;
    return true;
}

void mycamera::closeDevice()
{
    if (m_fd < 0) {
        return;
    }

    if (m_streaming) {
        v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        if (xioctl(VIDIOC_STREAMOFF, &type) < 0) {
            qDebug() << "VIDIOC_STREAMOFF failed:" << strerror(errno);
        }
        m_streaming = false;
    }

    for (int i = 0; i < m_buffers.size(); ++i) {
        if (m_buffers[i].start && m_buffers[i].start != MAP_FAILED) {
            munmap(m_buffers[i].start, m_buffers[i].length);
        }
    }
    m_buffers.clear();

    ::close(m_fd);
    m_fd = -1;
}

bool mycamera::isOpened() const
{
    return m_fd >= 0 && m_streaming;
}

QString mycamera::lastError() const
{
    return m_lastError;
}

void mycamera::ScreenChange()
{
    if (!isOpened()) {
        return;
    }

    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(m_fd, &fds);

    timeval timeout;
    timeout.tv_sec = 0;
    timeout.tv_usec = 0;

    const int ready = select(m_fd + 1, &fds, nullptr, nullptr, &timeout);
    if (ready < 0) {
        if (errno != EINTR) {
            qDebug() << "select failed:" << strerror(errno);
        }
        return;
    }

    if (ready == 0) {
        return;
    }

    v4l2_buffer buffer;
    memset(&buffer, 0, sizeof(buffer));
    buffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buffer.memory = V4L2_MEMORY_MMAP;

    if (xioctl(VIDIOC_DQBUF, &buffer) < 0) {
        if (errno != EAGAIN) {
            qDebug() << "VIDIOC_DQBUF failed:" << strerror(errno);
        }
        return;
    }

    if (buffer.index >= static_cast<quint32>(m_buffers.size())) {
        qDebug() << "Invalid V4L2 buffer index:" << buffer.index;
        xioctl(VIDIOC_QBUF, &buffer);
        return;
    }

    const std::size_t requiredBytes =
        static_cast<std::size_t>(m_yuyvBytesPerLine) * static_cast<std::size_t>(m_height);
    if (m_buffers[static_cast<int>(buffer.index)].length >= requiredBytes) {
        QImage image(m_width, m_height, QImage::Format_RGB888);
        if (!image.isNull()) {
            const unsigned char *yuyv =
                static_cast<const unsigned char *>(m_buffers[static_cast<int>(buffer.index)].start);
            yuyvToRgb24(yuyv,
                        image.bits(),
                        m_width,
                        m_height,
                        m_yuyvBytesPerLine,
                        image.bytesPerLine());
            emit imageshifted(image);
        }
    } else {
        qDebug() << "V4L2 frame is smaller than expected";
    }

    if (xioctl(VIDIOC_QBUF, &buffer) < 0) {
        qDebug() << "VIDIOC_QBUF failed:" << strerror(errno);
    }
}

int mycamera::xioctl(unsigned long request, void *arg)
{
    int result = 0;
    do {
        result = ioctl(m_fd, request, arg);
    } while (result < 0 && errno == EINTR);
    return result;
}

void mycamera::setError(const QString &message)
{
    m_lastError = message;
    qDebug() << message;
}

unsigned char mycamera::clipValue(int value)
{
    if (value > 255) {
        return 255;
    }
    if (value < 0) {
        return 0;
    }
    return static_cast<unsigned char>(value);
}

void mycamera::yuyvToRgb24(const unsigned char *yuyv,
                           unsigned char *rgb,
                           int width,
                           int height,
                           int yuyvBytesPerLine,
                           int rgbBytesPerLine)
{
    for (int row = 0; row < height; ++row) {
        const unsigned char *src = yuyv + row * yuyvBytesPerLine;
        unsigned char *dst = rgb + row * rgbBytesPerLine;

        for (int col = 0; col + 1 < width; col += 2) {
            const int y0 = src[0];
            const int u = src[1];
            const int y1 = src[2];
            const int v = src[3];

            const int c0 = y0 - 16;
            const int c1 = y1 - 16;
            const int d = u - 128;
            const int e = v - 128;

            dst[col * 3 + 0] = clipValue((298 * c0 + 409 * e + 128) >> 8);
            dst[col * 3 + 1] = clipValue((298 * c0 - 100 * d - 208 * e + 128) >> 8);
            dst[col * 3 + 2] = clipValue((298 * c0 + 516 * d + 128) >> 8);

            dst[(col + 1) * 3 + 0] = clipValue((298 * c1 + 409 * e + 128) >> 8);
            dst[(col + 1) * 3 + 1] = clipValue((298 * c1 - 100 * d - 208 * e + 128) >> 8);
            dst[(col + 1) * 3 + 2] = clipValue((298 * c1 + 516 * d + 128) >> 8);

            src += 4;
        }
    }
}
