#include "dht11.h"

#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <QDebug>

Dht11::Dht11(QObject *parent)
    : QThread(parent)
{
}

void Dht11::stop()
{
    requestInterruption();
}

void Dht11::run()
{
    QString temp;
    QString humi;

#ifdef __arm__
    while (!isInterruptionRequested())
    {
        unsigned char dht11_buf[5] = {0};
        int fd = open("/dev/dht11", O_RDONLY);

        if (fd < 0)
        {
            qDebug() << "open /dev/dht11 failed";
            emit humi_temp("error", "error");
            msleep(500);
            continue;
        }

        int ret = read(fd, dht11_buf, sizeof(dht11_buf));
        close(fd);

        if (ret != static_cast<int>(sizeof(dht11_buf)))
        {
            qDebug() << "read /dev/dht11 failed";
            emit humi_temp("error", "error");
            msleep(500);
            continue;
        }

        int sum = dht11_buf[0] + dht11_buf[1] + dht11_buf[2] + dht11_buf[3];
        if ((sum & 0xff) == dht11_buf[4])
        {
            temp = QString("%1.%2").arg(dht11_buf[2]).arg(dht11_buf[3]);
            humi = QString("%1.%2").arg(dht11_buf[0]).arg(dht11_buf[1]);
        }
        else
        {
            temp = "error";
            humi = "error";
        }

        emit humi_temp(humi, temp);
        msleep(500);
    }
#else
    while (!isInterruptionRequested())
    {
        temp = "13";
        humi = "14";
        emit humi_temp(humi, temp);
        msleep(500);
    }
#endif
}
