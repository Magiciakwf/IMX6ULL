#ifndef DHT11_H
#define DHT11_H

#include <QThread>
#include <QString>

class Dht11 : public QThread
{
    Q_OBJECT

public:
    explicit Dht11(QObject *parent = nullptr);
    void stop();

signals:
    void humi_temp(QString humidity, QString temp);

protected:
    void run() override;
};

#endif // DHT11_H
