#ifndef AP3216_H
#define AP3216_H

#include <QThread>
#include <QString>

class Ap3216 : public QThread
{
    Q_OBJECT

public:
    explicit Ap3216(QObject *parent = nullptr);
    void stop();

protected:
    void run() override;

signals:
    void ap3216_data(QString ir, QString als, QString ps);
};

#endif // AP3216_H
