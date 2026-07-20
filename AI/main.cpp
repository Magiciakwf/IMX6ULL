#include "mainwindow.h"

#include <QApplication>
#include <QDebug>
#include <QSslSocket>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    qDebug() << "supportsSsl:" << QSslSocket::supportsSsl();
    qDebug() << "build ssl:" << QSslSocket::sslLibraryBuildVersionString();
    qDebug() << "runtime ssl:" << QSslSocket::sslLibraryVersionString();
    return a.exec();
}
