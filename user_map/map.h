#ifndef MAP_H
#define MAP_H
#include <QApplication>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QUrl>
#include <QFile>
#include <QNetworkReply>
#include <QObject>
#include <QMainWindow>
#include <QString>
#include <QTimer>
#include "gps.h"


QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    void on_largebutton_clicked();
    void on_smallbotton_clicked();
    void UpdateMap(void);
    QNetworkRequest request;
    QNetworkAccessManager netManager;
    int gps_valid = 0;
    char N_S_Flag = 'N';
    char E_W_Flag = 'E';
    QString center = "武汉";
    double jingdu = 113.3800;
    double weidu = 34.3500;
    int img_Zoom=10;
    int img_Zoon_Min=3;
    int img_Zoom_Max=18;
    int img_Width=800;
    int img_Height=480;
    QString MapImgUrl="http://api.map.baidu.com/staticimage/v2?ak=3K1H45PXwQdKqD1z6d2pljVkKQOWsZrA"
                        "&width=800&height=480&scale=1&copyright=1&center=%1&markers=%1&zoom=%2";

    
private slots://slots前要加private
    void MapShow(QNetworkReply *reply);

private:
    
    Ui::MainWindow *ui;
    Gps gps;
    QTimer mapRefreshTimer;
};
#endif // MAP_H
