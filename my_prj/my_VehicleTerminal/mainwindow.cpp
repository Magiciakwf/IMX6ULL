#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QPixmap>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , dht11(nullptr)
    , hcsr04(nullptr)
    , ap3216(nullptr)
    , ui(new Ui::MainWindow)
    , hcsr04DistanceLabel(nullptr)
    , hcsr04RiskLabel(nullptr)
    , ap3216IrLabel(nullptr)
    , ap3216AlsLabel(nullptr)
    , ap3216PsLabel(nullptr)
    , ap3216RiskLabel(nullptr)
{
    ui->setupUi(this);
    ui->groupBox6->setStyleSheet("border-image: url(img/map.jpg);");
    ui->groupBox5->setStyleSheet("QGroupBox#groupBox5 { border-image: url(img/monitor.png); }");
    ui->groupBox4->setStyleSheet("border-image: url(img/weather.jpg);");
    ui->groupBox3->setStyleSheet("border-image: url(img/music.png);");
    ui->groupBox1->setStyleSheet("border-image: url(img/map.jpg);");

    QPixmap pixmap_tmp("img/temperature.png");
    ui->label_3->setPixmap(pixmap_tmp);
    ui->label_3->setScaledContents(true);

    QPixmap pixmap_humi("img/humidity.png");
    ui->label_4->setPixmap(pixmap_humi);
    ui->label_4->setScaledContents(true);

    initMonitorDisplay();

    dht11 = new Dht11(this);
    connect(dht11, &Dht11::humi_temp, this, &MainWindow::updateDht11Data);
    dht11->start();

    hcsr04 = new Hcsr04(this);
    connect(hcsr04, &Hcsr04::hcsr04_data, this, &MainWindow::updateHcsr04Data);
    hcsr04->start();

    ap3216 = new Ap3216(this);
    connect(ap3216, &Ap3216::ap3216_data, this, &MainWindow::updateAp3216Data);
    ap3216->start();
}

void MainWindow::initMonitorDisplay()
{
    auto *layout = new QVBoxLayout(ui->groupBox5);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(4);

    auto *titleLabel = new QLabel("超声波避障", ui->groupBox5);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet(
        "QLabel { color: white; background-color: rgba(0, 0, 0, 120);"
        " border-radius: 4px; padding: 3px; font-weight: bold; }");

    hcsr04DistanceLabel = new QLabel("距离: -- cm", ui->groupBox5);
    hcsr04DistanceLabel->setAlignment(Qt::AlignCenter);
    hcsr04DistanceLabel->setStyleSheet(
        "QLabel { color: white; background-color: rgba(0, 0, 0, 150);"
        " border-radius: 4px; padding: 3px; font-size: 13px; }");

    hcsr04RiskLabel = new QLabel("风险: 无数据", ui->groupBox5);
    hcsr04RiskLabel->setAlignment(Qt::AlignCenter);
    hcsr04RiskLabel->setStyleSheet(
        "QLabel { color: white; background-color: rgba(90, 90, 90, 180);"
        " border-radius: 4px; padding: 3px; font-size: 13px; font-weight: bold; }");

    auto *ap3216TitleLabel = new QLabel("AP3216C环境", ui->groupBox5);
    ap3216TitleLabel->setAlignment(Qt::AlignCenter);
    ap3216TitleLabel->setStyleSheet(
        "QLabel { color: white; background-color: rgba(0, 0, 0, 120);"
        " border-radius: 4px; padding: 3px; font-weight: bold; }");

    ap3216IrLabel = new QLabel("IR: --", ui->groupBox5);
    ap3216IrLabel->setAlignment(Qt::AlignCenter);
    ap3216IrLabel->setStyleSheet(
        "QLabel { color: white; background-color: rgba(0, 0, 0, 150);"
        " border-radius: 4px; padding: 3px; font-size: 12px; }");

    ap3216AlsLabel = new QLabel("ALS: --", ui->groupBox5);
    ap3216AlsLabel->setAlignment(Qt::AlignCenter);
    ap3216AlsLabel->setStyleSheet(
        "QLabel { color: white; background-color: rgba(0, 0, 0, 150);"
        " border-radius: 4px; padding: 3px; font-size: 12px; }");

    ap3216PsLabel = new QLabel("PS: --", ui->groupBox5);
    ap3216PsLabel->setAlignment(Qt::AlignCenter);
    ap3216PsLabel->setStyleSheet(
        "QLabel { color: white; background-color: rgba(0, 0, 0, 150);"
        " border-radius: 4px; padding: 3px; font-size: 12px; }");

    ap3216RiskLabel = new QLabel("接近: 无数据", ui->groupBox5);
    ap3216RiskLabel->setAlignment(Qt::AlignCenter);
    ap3216RiskLabel->setStyleSheet(
        "QLabel { color: white; background-color: rgba(90, 90, 90, 180);"
        " border-radius: 4px; padding: 3px; font-size: 13px; font-weight: bold; }");

    layout->addWidget(titleLabel);
    layout->addWidget(hcsr04DistanceLabel);
    layout->addWidget(hcsr04RiskLabel);
    layout->addWidget(ap3216TitleLabel);
    layout->addWidget(ap3216IrLabel);
    layout->addWidget(ap3216AlsLabel);
    layout->addWidget(ap3216PsLabel);
    layout->addWidget(ap3216RiskLabel);
}

void MainWindow::updateDht11Data(QString humidity, QString temp)
{
    ui->hum_label->setText(humidity);
    ui->temp_lable->setText(temp);
}

void MainWindow::updateHcsr04Data(QString distanceMm, QString distanceCm)
{
    bool ok = false;
    double distance = distanceCm.toDouble(&ok);

    if (!ok || distance <= 0.0)
    {
        hcsr04DistanceLabel->setText("距离: -- cm");
        hcsr04RiskLabel->setText("风险: 无数据");
        hcsr04RiskLabel->setStyleSheet(
            "QLabel { color: white; background-color: rgba(90, 90, 90, 180);"
            " border-radius: 4px; padding: 3px; font-size: 13px; font-weight: bold; }");
        return;
    }

    hcsr04DistanceLabel->setText(QString("距离: %1 cm / %2 mm").arg(distanceCm).arg(distanceMm));

    if (distance <= 20.0)
    {
        hcsr04RiskLabel->setText("风险: 危险");
        hcsr04RiskLabel->setStyleSheet(
            "QLabel { color: white; background-color: rgba(210, 45, 45, 210);"
            " border-radius: 4px; padding: 3px; font-size: 13px; font-weight: bold; }");
    }
    else if (distance <= 50.0)
    {
        hcsr04RiskLabel->setText("风险: 注意");
        hcsr04RiskLabel->setStyleSheet(
            "QLabel { color: white; background-color: rgba(230, 145, 35, 210);"
            " border-radius: 4px; padding: 3px; font-size: 13px; font-weight: bold; }");
    }
    else
    {
        hcsr04RiskLabel->setText("风险: 安全");
        hcsr04RiskLabel->setStyleSheet(
            "QLabel { color: white; background-color: rgba(42, 150, 85, 210);"
            " border-radius: 4px; padding: 3px; font-size: 13px; font-weight: bold; }");
    }
}

void MainWindow::updateAp3216Data(QString ir, QString als, QString ps)
{
    bool ok = false;
    int psValue = ps.toInt(&ok);

    ap3216IrLabel->setText(QString("IR: %1").arg(ir));
    ap3216AlsLabel->setText(QString("ALS: %1").arg(als));
    ap3216PsLabel->setText(QString("PS: %1").arg(ps));

    if (!ok || psValue < 0)
    {
        ap3216RiskLabel->setText("接近: 无数据");
        ap3216RiskLabel->setStyleSheet(
            "QLabel { color: white; background-color: rgba(90, 90, 90, 180);"
            " border-radius: 4px; padding: 3px; font-size: 13px; font-weight: bold; }");
        return;
    }

    if (psValue >= 800)
    {
        ap3216RiskLabel->setText("接近: 危险");
        ap3216RiskLabel->setStyleSheet(
            "QLabel { color: white; background-color: rgba(210, 45, 45, 210);"
            " border-radius: 4px; padding: 3px; font-size: 13px; font-weight: bold; }");
    }
    else if (psValue >= 300)
    {
        ap3216RiskLabel->setText("接近: 注意");
        ap3216RiskLabel->setStyleSheet(
            "QLabel { color: white; background-color: rgba(230, 145, 35, 210);"
            " border-radius: 4px; padding: 3px; font-size: 13px; font-weight: bold; }");
    }
    else
    {
        ap3216RiskLabel->setText("接近: 安全");
        ap3216RiskLabel->setStyleSheet(
            "QLabel { color: white; background-color: rgba(42, 150, 85, 210);"
            " border-radius: 4px; padding: 3px; font-size: 13px; font-weight: bold; }");
    }
}

MainWindow::~MainWindow()
{
    if (dht11 != nullptr)
    {
        dht11->stop();
        dht11->wait();
    }

    if (hcsr04 != nullptr)
    {
        hcsr04->stop();
        hcsr04->wait();
    }

    if (ap3216 != nullptr)
    {
        ap3216->stop();
        ap3216->wait();
    }

    delete ui;
}
