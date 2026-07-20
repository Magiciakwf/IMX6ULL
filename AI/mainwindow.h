#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "deepseek.h"
#include "spechRecognition.h"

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

    
//     void on_finish(QString JsonMsg);
    void on_receive(QString content);
    void on_error(QString error_Msg);
private slots:
      void on_finish(QString Msg);   

private:
    DeepSeek *deepseek = nullptr;
    spech_Recognition *speech = nullptr;
    Ui::MainWindow *ui;
private slots:
    void Msg_Send();
};
#endif // MAINWINDOW_H
