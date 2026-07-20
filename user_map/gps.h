#ifndef GPS_H
#define GPS_H

#include "uart.h"

#include <QReadWriteLock>
#include <QThread>
#include <vector>

struct GpsInfo
{
    char latitude_raw[32];
    char ns;
    char longitude_raw[32];
    char ew;
    double latitude;
    double longitude;
    int valid;
};

class Gps : public QThread
{
public:
    explicit Gps(QObject *parent = nullptr);
    ~Gps() override;

    Gps(const Gps &) = delete;
    Gps &operator=(const Gps &) = delete;

    bool init(const char *device = "/dev/ttymxc1");
    bool getInfo(GpsInfo &info) const;

protected:
    void run() override;

private:
    bool parseGNGGA(const std::vector<char> &buf, GpsInfo &info) const;
    static double nmeaToDecimal(const char *nmea);

    int m_fd;
    uart_cfg_t m_uartConfig;
    mutable QReadWriteLock m_lock;
    GpsInfo m_info;
};

#endif
