#include "ap3216c.h"

#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <stdio.h>
#include <string.h>

#include <QDebug>

Ap3216::Ap3216(QObject *parent)
    : QThread(parent)
{

}

void Ap3216::stop()
{
    requestInterruption();
}

void Ap3216::run()
{
    QString irStr;
    QString alsStr;
    QString psStr;

#ifdef __arm__

    while (!isInterruptionRequested())
    {
        int fd;
        int ret;
        char buf[128];

        int ir = 0;
        int als = 0;
        int ps = 0;

        memset(buf, 0, sizeof(buf));

        fd = open("/dev/ap3216c", O_RDONLY);
        if (fd < 0)
        {
            qDebug() << "open /dev/ap3216c failed";
            irStr = "error";
            alsStr = "error";
            psStr = "error";
            emit ap3216_data(irStr, alsStr, psStr);
            msleep(500);
            continue;
        }

        ret = read(fd, buf, sizeof(buf) - 1);
        close(fd);

        if (ret <= 0)
        {
            qDebug() << "read /dev/ap3216c failed";
            irStr = "error";
            alsStr = "error";
            psStr = "error";
            emit ap3216_data(irStr, alsStr, psStr);
            msleep(500);
            continue;
        }

        buf[ret] = '\0';

        /*
         * 驱动返回格式：
         * IR=0 ALS=1 PS=0
         */
        ret = sscanf(buf, "IR=%d ALS=%d PS=%d", &ir, &als, &ps);

        if (ret == 3)
        {
            irStr = QString::number(ir);
            alsStr = QString::number(als);
            psStr = QString::number(ps);
        }
        else
        {
            qDebug() << "ap3216 data parse error:" << buf;
            irStr = "error";
            alsStr = "error";
            psStr = "error";
        }

        emit ap3216_data(irStr, alsStr, psStr);

        msleep(500);
    }

#else

    while (!isInterruptionRequested())
    {
        irStr = "1";
        alsStr = "2";
        psStr = "3";

        emit ap3216_data(irStr, alsStr, psStr);

        msleep(500);
    }

#endif
}
