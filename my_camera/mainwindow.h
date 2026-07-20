#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QImage>
#include <QMainWindow>

#include "mycamera.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class QTimer;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void DeviceChange(int index);
    void scanAddDevice();
    void ShowImage(QImage image);
    void startCamera(bool click);
    void ImageSaved();

    Ui::MainWindow *ui;
    mycamera *mccamera;
    QTimer *timer;
    QImage currentImage;
};

#endif
