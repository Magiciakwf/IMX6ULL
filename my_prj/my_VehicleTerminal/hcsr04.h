#ifndef HCSR04_H
#define HCSR04_H

#include <QThread>
#include <QString>

class Hcsr04 : public QThread
{
    Q_OBJECT

public:
    explicit Hcsr04(QObject *parent = nullptr);
    void stop();

protected:
    void run() override;

signals:
    void hcsr04_data(QString distance_mm, QString distance_cm);
};

#endif // HCSR04_H
