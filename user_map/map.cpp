#include "map.h"
#include "ui_mainwindow.h"
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QUrl>
#include <QFile>
#include <QNetworkReply>
#include <QObject>
#include <QDir>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    gps.init();
    connect(&mapRefreshTimer, &QTimer::timeout, this, &MainWindow::UpdateMap);
    mapRefreshTimer.start(10000);
    connect(&netManager, &QNetworkAccessManager::finished, this, &MainWindow::MapShow);
    //新式connect写法&符＋类引用
    connect(&netManager,&QNetworkAccessManager::finished,this,&MainWindow::MapShow);
    
    UpdateMap();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::UpdateMap()
{
    GpsInfo gpsInfo;
    gps_valid = gps.getInfo(gpsInfo) ? 1 : 0;
    qDebug() << "gps_valid:"<<gps_valid<<"经度："<<jingdu<<"维度："<<weidu;
    if(gps_valid) 
    {
        jingdu = gpsInfo.longitude;
        weidu = gpsInfo.latitude;
        center = QString("%1,%2").arg(jingdu, 0, 'f', 6).arg(weidu, 0, 'f', 6);
    }

    qDebug() << "gps_valid:" << gps_valid << "longitude:" << jingdu << "latitude:" << weidu;
    QString url = MapImgUrl.arg(center).arg(img_Zoom);
    request.setUrl(QUrl(url));
    netManager.get(request);
    qDebug() << "map url:" << url;
    
}

//原先无法获取百度地图图片的代码
// void MainWindow::MapShow(QNetworkReply *reply)
// {
//     QFile file;
//     file.setFileName("test.png");
//     QByteArray data = reply->readAll();
//     // if(!data.isEmpty())
//     if(data.isEmpty())//逻辑反了
//     {
//         qDebug() << "网络请求失败" << endl;
//         return;
//     }
//     qDebug()<<"当前工作目录为："<< QDir::currentPath;
//     file.open(QIODevice::Append | QIODevice::Truncate);
//     file.write(data);
//     file.close();
//     ui->centralwidget->setStyleSheet("QWidget#centralwidget{border-image: url(./test.png);}");
//     // this->setStyleSheet("Qwidget{border-image:url(./test.png)}");
// }

//codex修改后的代码
void MainWindow::MapShow(QNetworkReply *reply)
{
    qDebug() << "HTTP status:"
             << reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    qDebug() << "content-type:"
             << reply->header(QNetworkRequest::ContentTypeHeader).toString();

    if(reply->error() != QNetworkReply::NoError)
    {
        qDebug() << "网络请求错误:" << reply->errorString();
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();

    if(data.isEmpty())
    {
        qDebug() << "返回数据为空";
        reply->deleteLater();
        return;
    }

    if(!data.startsWith("\x89PNG") && !data.startsWith("\xFF\xD8"))
    {
        qDebug() << "返回的不是图片，内容是:"
                 << QString::fromUtf8(data.left(300));
        reply->deleteLater();
        return;
    }

    qDebug() << "当前工作目录为：" << QDir::currentPath();

    QFile file("test.png");
    if(!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        qDebug() << "test.png 打开失败:" << file.errorString();
        reply->deleteLater();
        return;
    }

    file.write(data);
    file.close();

    ui->centralwidget->setStyleSheet(
        "QWidget#centralwidget{border-image: url(./test.png) 0 0 0 0 stretch stretch;}"
    );

    reply->deleteLater();
}

void MainWindow::on_largebutton_clicked()
{
    if(img_Zoom < img_Zoom_Max)
    {
        img_Zoom = img_Zoom+1;
    }
    MainWindow::UpdateMap();
}

void MainWindow::on_smallbotton_clicked()
{
    if(img_Zoom > img_Zoon_Min)
    {
        img_Zoom = img_Zoom-1;
    }
    MainWindow::UpdateMap();
}
