#ifndef MYCAMERA_H_
#define MYCAMERA_H_

#include <QImage>
#include <QObject>
#include <QString>
#include <QVector>

#include <cstddef>

class mycamera : public QObject
{
    Q_OBJECT
public:
    explicit mycamera(QObject *parent = nullptr);
    ~mycamera() override;

    bool openDevice(const QString &deviceName, int width = 640, int height = 480);
    void closeDevice();
    bool isOpened() const;
    QString lastError() const;

    void ScreenChange();

signals:
    void imageshifted(QImage image);

private:
    struct Buffer
    {
        void *start;
        std::size_t length;
    };

    int xioctl(unsigned long request, void *arg);
    void setError(const QString &message);
    static unsigned char clipValue(int value);
    static void yuyvToRgb24(const unsigned char *yuyv,
                            unsigned char *rgb,
                            int width,
                            int height,
                            int yuyvBytesPerLine,
                            int rgbBytesPerLine);

    int m_fd;
    int m_width;
    int m_height;
    int m_yuyvBytesPerLine;
    bool m_streaming;
    QVector<Buffer> m_buffers;
    QString m_deviceName;
    QString m_lastError;
};

#endif
