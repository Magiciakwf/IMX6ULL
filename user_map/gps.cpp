#include "gps.h"

#include <QReadLocker>
#include <QWriteLocker>
#include <cstdlib>
#include <cstring>
#include <stdio.h>
#include <string>
#include <unistd.h>

Gps::Gps(QObject *parent)
    : QThread(parent)
    , m_fd(-1)
{
    std::memset(&m_uartConfig, 0, sizeof(m_uartConfig));
    std::memset(&m_info, 0, sizeof(m_info));
}

Gps::~Gps()
{
    requestInterruption();

    bool fdClosed = false;
    if (!wait(1000))
    {
        int fd = m_fd;
        if (fd >= 0)
        {
            close(fd);
            fdClosed = true;
        }

        wait();
    }

    if (!fdClosed && m_fd >= 0)
    {
        close(m_fd);
    }

    m_fd = -1;
}

bool Gps::init(const char *device)
{
    if (isRunning())
        return true;

    printf("======== enter gps init ========\n");

    {
        QWriteLocker locker(&m_lock);
        std::memset(&m_info, 0, sizeof(m_info));
    }

    m_fd = uart_init(device);
    if (m_fd < 0)
    {
        printf("gps uart open failed\n");
        return false;
    }

    std::memset(&m_uartConfig, 0, sizeof(m_uartConfig));
    m_uartConfig.baudrate = 38400;
    m_uartConfig.dbit = 8;
    m_uartConfig.parity = 'N';
    m_uartConfig.sbit = 1;

    if (uart_cfg(&m_uartConfig, m_fd) < 0)
    {
        printf("gps uart config failed\n");
        close(m_fd);
        m_fd = -1;
        return false;
    }

    start();
    return true;
}

bool Gps::getInfo(GpsInfo &info) const
{
    QReadLocker locker(&m_lock);
    info = m_info;
    return info.valid == 1;
}

void Gps::run()
{
    std::vector<char> dataBuf;
    char c;

    while (!isInterruptionRequested())
    {
        int ret = read(m_fd, &c, 1);
        if (ret <= 0)
        {
            usleep(1000);
            continue;
        }

        if (c == '$')
        {
            dataBuf.clear();
            dataBuf.push_back(c);
        }
        else if (!dataBuf.empty())
        {
            dataBuf.push_back(c);
        }

        if (!dataBuf.empty() && c == '\n')
        {
            if (dataBuf.size() >= 6 &&
                std::strncmp(dataBuf.data(), "$GNGGA", 6) == 0)//判断开头六个是不是$GNGGA
            {
                GpsInfo temp;

                if (parseGNGGA(dataBuf, temp))
                {
                    QWriteLocker locker(&m_lock);
                    m_info = temp;
                }
            }

            dataBuf.clear();
        }

        if (dataBuf.size() > 256)
        {
            dataBuf.clear();
        }
    }
}

bool Gps::parseGNGGA(const std::vector<char> &buf, GpsInfo &info) const
{
    std::string line(buf.begin(), buf.end());
    std::vector<std::string> field;
    std::string temp;

    for (int i = 0; i < static_cast<int>(line.size()); i++)
    {
        char ch = line[i];

        if (ch == ',')
        {
            field.push_back(temp);
            temp.clear();
        }
        else if (ch == '*')
        {
            field.push_back(temp);
            break;
        }
        else if (ch != '\r' && ch != '\n')
        {
            temp.push_back(ch);
        }
    }

    if (field.size() < 7)
        return false;

    if (field[0] != "$GNGGA")
        return false;

    if (field[2].empty() || field[3].empty() ||
        field[4].empty() || field[5].empty())
    {
        return false;
    }

    std::memset(&info, 0, sizeof(info));

    std::strncpy(info.latitude_raw, field[2].c_str(), sizeof(info.latitude_raw) - 1);
    info.ns = field[3][0];

    std::strncpy(info.longitude_raw, field[4].c_str(), sizeof(info.longitude_raw) - 1);
    info.ew = field[5][0];

    info.latitude = nmeaToDecimal(info.latitude_raw);
    info.longitude = nmeaToDecimal(info.longitude_raw);

    if (info.ns == 'S')
        info.latitude = -info.latitude;

    if (info.ew == 'W')
        info.longitude = -info.longitude;

    info.valid = 1;
    return true;
}

double Gps::nmeaToDecimal(const char *nmea)
{
    if (nmea == nullptr || nmea[0] == '\0')
        return 0.0;

    double val = std::atof(nmea);
    int degree = static_cast<int>(val / 100);
    double minute = val - degree * 100;

    return degree + minute / 60.0;
}
