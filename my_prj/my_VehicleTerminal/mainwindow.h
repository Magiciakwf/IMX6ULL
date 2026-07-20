#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QLabel>
#include <QMainWindow>

#include "ap3216c.h"
#include "dht11.h"
#include "hcsr04.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    Dht11 *dht11;
    Hcsr04 *hcsr04;
    Ap3216 *ap3216;

    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    Ui::MainWindow *ui;
    QLabel *hcsr04DistanceLabel;
    QLabel *hcsr04RiskLabel;
    QLabel *ap3216IrLabel;
    QLabel *ap3216AlsLabel;
    QLabel *ap3216PsLabel;
    QLabel *ap3216RiskLabel;

    void initMonitorDisplay();

public slots:
    void updateDht11Data(QString humidity, QString temp);
    void updateHcsr04Data(QString distanceMm, QString distanceCm);
    void updateAp3216Data(QString ir, QString als, QString ps);
};

#endif // MAINWINDOW_H
