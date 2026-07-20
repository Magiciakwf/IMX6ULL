#include "hcsr04.h"

#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <stdio.h>
#include <string.h>

#include <QDebug>

Hcsr04::Hcsr04(QObject *parent)
    : QThread(parent)
{

}

void Hcsr04::stop()
{
    requestInterruption();
}

void Hcsr04::run()
{
    QString distanceMmStr;
    QString distanceCmStr;

#ifdef __arm__

    while (!isInterruptionRequested())
    {
        int fd;
        int ret;
        char buf[128];

        int distance_mm = 0;
        int distance_cm_int = 0;
        int distance_cm_dec = 0;

        memset(buf, 0, sizeof(buf));

        fd = open("/dev/hcsr04", O_RDONLY);
        if (fd < 0)
        {
            qDebug() << "open /dev/hcsr04 failed";
            distanceMmStr = "error";
            distanceCmStr = "error";
            emit hcsr04_data(distanceMmStr, distanceCmStr);
            msleep(500);
            continue;
        }

        ret = read(fd, buf, sizeof(buf) - 1);
        close(fd);

        if (ret < 0)
        {
            qDebug() << "read /dev/hcsr04 failed";
            distanceMmStr = "error";
            distanceCmStr = "error";
            emit hcsr04_data(distanceMmStr, distanceCmStr);
            msleep(500);
            continue;
        }

        buf[ret] = '\0';

        /*
         * 驱动返回格式：
         * distance_mm=123 distance_cm=12.3
         */
        ret = sscanf(buf,
                     "distance_mm=%d distance_cm=%d.%d",
                     &distance_mm,
                     &distance_cm_int,
                     &distance_cm_dec);

        if (ret == 3)
        {
            distanceMmStr = QString::number(distance_mm);
            distanceCmStr = QString("%1.%2")
                                .arg(distance_cm_int)
                                .arg(distance_cm_dec);
        }
        else
        {
            qDebug() << "hcsr04 data parse error:" << buf;
            distanceMmStr = "error";
            distanceCmStr = "error";
        }

        emit hcsr04_data(distanceMmStr, distanceCmStr);

        msleep(500);
    }

#else

    while (!isInterruptionRequested())
    {
        distanceMmStr = "123";
        distanceCmStr = "12.3";

        emit hcsr04_data(distanceMmStr, distanceCmStr);

        msleep(500);
    }

#endif
}
