#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QPushButton>
#include "deepseek.h"
#include <QObject>
#include <QTextCursor>
#include "ui_mainwindow.h"

// MainWindow::MainWindow(QWidget *parent)
//     : QMainWindow(parent)
//     , ui(new Ui::MainWindow)
// {
//     ui->setupUi(this);
    
//     deepseek = new DeepSeek(this);
//     speech = new spech_Recognition(this);

//     connect(ui->Send_Button,&QPushButton::clicked,this,&MainWindow::Msg_Send);
//     connect(ui->Speak_Button,&QPushButton::clicked,this,&spech_Recognition::spech_Recognition);
//     connect(DeepSeek,&DeepSeek::receive,this,on_receive);
//     connect(DeepSeek,&DeepSeek::finish,this,on_finish);
//     connect(DeepSeek,&DeepSeek::ErrorMsg,this,on_error);
//     connect(ui->Speak_Button,&QPushButton::clicked,this,&spech_Recognition::spech_Recognition);
//     connect(ui->Speak_Button,&QPushButton::pressed,spech_Recognition,&spech_Recognition::on_speakButton);
//     connect(ui->Speak_Button,&QPushButton::released,spech_Recognition,&spech_Recognition::off_speakButton);
// }

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    deepseek = new DeepSeek(this);
    speech = new spech_Recognition(this);

    connect(ui->Send_Button, &QPushButton::clicked,
            this, &MainWindow::Msg_Send);

    connect(ui->Speak_Button, &QPushButton::pressed,
            speech, &spech_Recognition::on_speakButton);

    connect(ui->Speak_Button, &QPushButton::released,
            speech, &spech_Recognition::off_speakButton);

    connect(deepseek, &DeepSeek::received,
            this, &MainWindow::on_receive);

    connect(deepseek, &DeepSeek::finished,
            this, &MainWindow::on_finish);

    connect(deepseek, &DeepSeek::error_send,
            this, &MainWindow::on_error);

    connect(speech, &spech_Recognition::recognizefinished,
            this, [this](const QString &text) {
                ui->textEdit->setPlainText(text);
                ui->textEdit->setFocus();
            });
}


MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_error(QString error_Msg)
{
    ui->textBrowser->append(QString("--------错误：%1--------").arg(error_Msg));
    ui->Send_Button->setChecked(false);//让按键别保持按下去的样子
    ui->Send_Button->setEnabled(true);//启动button，填flase时禁用按键
}


//移动光标，插入文本，自动滚动
void MainWindow::on_receive(QString content)
{
    ui->textBrowser->moveCursor(QTextCursor::End);

    ui->textBrowser->insertPlainText(content);

    ui->textBrowser->ensureCursorVisible();
}

//append回复完成后，取消按键选中状态，重新启动按键
void MainWindow::on_finish(QString Msg)
{
    ui->textBrowser->append("------回复完成-----");
    qDebug() << "AI返回内容：" << Msg;
    ui->Send_Button->setChecked(false);//让按键别保持按下去的样子
    ui->Send_Button->setEnabled(true);//启动button，填flase时禁用按键
}
//从输入框 textEdit 获取用户输入的文本，并去掉首尾空白字符，存到 question 变量里。
// 如果输入为空（用户没打字或只打了空格），直接返回，什么都不做。防止发送空消息。
//把发送按钮设为"选中/按下"的高亮状态，给用户视觉反馈——"正在处理中"。
// 禁用按钮，防止用户在等待回复期间重复点击发送。
//  把用户的问题显示在聊天区域（textBrowser），格式是 你：xxx。%1 会被 question 替换。
//  清空输入框，方便用户输入下一句话。
//  调用 DeepSeek 对象的 send() 方法，把问题发送给 AI 接口。
//在聊天区先显示一个 助手： 占位，后续 AI 的回复内容会追加在这行后面。
void MainWindow::Msg_Send()
{
    QString Msg_in = ui->textEdit->toPlainText().trimmed() ;
    if(Msg_in.isEmpty())
    {
        return;
    }
    ui->Send_Button->setChecked(true);
    ui->Send_Button->setEnabled(false);
    ui->textBrowser->append(QString("你:%1\r\n").arg(Msg_in));
    ui->textBrowser->append("DeepSeek：");
    ui->textEdit->clear();
    // QString Msg_in = ui->textEdit->toPlainText();
    deepseek->send(Msg_in);

}
