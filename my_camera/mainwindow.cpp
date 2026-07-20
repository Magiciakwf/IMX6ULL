#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QCoreApplication>
#include <QComboBox>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QPixmap>
#include <QPushButton>
#include <QTimer>

namespace {
const char kDefaultCameraDevice[] = "/dev/video1";
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , mccamera(new mycamera(this))
    , timer(new QTimer(this))
{
    ui->setupUi(this);

    ui->camera_button->setText(QStringLiteral("打开相机"));
    ui->camera_button->setChecked(false);
    ui->camera_button->setCheckable(true);

    timer->setTimerType(Qt::PreciseTimer);

    scanAddDevice();

    connect(ui->comboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::DeviceChange);
    connect(mccamera, &mycamera::imageshifted, this, &MainWindow::ShowImage);
    connect(ui->camera_button, &QPushButton::clicked, this, &MainWindow::startCamera);
    connect(ui->camera_shot, &QPushButton::clicked, this, &MainWindow::ImageSaved);
    connect(timer, &QTimer::timeout, mccamera, &mycamera::ScreenChange);
}

MainWindow::~MainWindow()
{
    timer->stop();
    mccamera->closeDevice();
    delete ui;
}

void MainWindow::scanAddDevice()
{
    ui->comboBox->clear();

    QDir dir(QStringLiteral("/dev"));
    QStringList filter;
    filter << QStringLiteral("video*");
    const QFileInfoList list = dir.entryInfoList(filter, QDir::System | QDir::NoSymLinks);

    for (const QFileInfo &info : list) {
        qDebug() << "Found V4L2 device:" << info.absoluteFilePath();
        ui->comboBox->addItem(info.absoluteFilePath());
    }

    const int defaultIndex = ui->comboBox->findText(QString::fromLatin1(kDefaultCameraDevice));
    if (defaultIndex >= 0) {
        ui->comboBox->setCurrentIndex(defaultIndex);
    } else {
        ui->comboBox->addItem(QString::fromLatin1(kDefaultCameraDevice));
        ui->comboBox->setCurrentIndex(ui->comboBox->count() - 1);
    }
}

void MainWindow::DeviceChange(int index)
{
    if (index < 0 || !mccamera->isOpened()) {
        return;
    }

    timer->stop();

    const QString deviceName = ui->comboBox->itemText(index);
    if (!mccamera->openDevice(deviceName, 640, 480)) {
        qDebug() << "Open camera failed:" << mccamera->lastError();
        ui->camera_button->setChecked(false);
        ui->camera_button->setText(QStringLiteral("打开相机"));
        return;
    }

    timer->start(33);
}

void MainWindow::ShowImage(QImage image)
{
    if (image.isNull()) {
        return;
    }

    currentImage = image.copy();
    const QImage scaledImage = image.scaled(ui->mainscreen->size(),
                                            Qt::KeepAspectRatio,
                                            Qt::SmoothTransformation);
    ui->mainscreen->setPixmap(QPixmap::fromImage(scaledImage));
}

void MainWindow::startCamera(bool click)
{
    if (click) {
        const QString deviceName = ui->comboBox->currentText();
        if (deviceName.isEmpty()) {
            qDebug() << "No V4L2 camera device found";
            ui->camera_button->setChecked(false);
            return;
        }

        if (!mccamera->openDevice(deviceName, 640, 480)) {
            qDebug() << "Open camera failed:" << mccamera->lastError();
            ui->camera_button->setChecked(false);
            return;
        }

        timer->start(33);
        ui->camera_button->setText(QStringLiteral("关闭相机"));
        return;
    }

    timer->stop();
    mccamera->closeDevice();
    ui->camera_button->setText(QStringLiteral("打开相机"));
}

void MainWindow::ImageSaved()
{
    if (currentImage.isNull()) {
        return;
    }

    const QString savePath = QCoreApplication::applicationDirPath() + QStringLiteral("/test.png");
    qDebug() << savePath;
    currentImage.save(savePath, "PNG", -1);
}
