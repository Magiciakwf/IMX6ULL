#ifndef _DEEPSEEK_H_
#define _DEEPSEEK_H_

#include <QObject>
#include <QJsonObject>
#include <QString>
#include <QJsonArray>
#include <QNetworkAccessManager>
#include <QNetworkReply>

class DeepSeek:public QObject{
    Q_OBJECT;
public:
    explicit DeepSeek(QObject *parent = nullptr);//构造函数也要声明
    QJsonObject CreatMsg(const QString &keys,const QString &val);
    void send(const QString &str);
    void sendRequest();
    // void error_send(QString errorString);
    // void error_send(QNetworkReply::NetworkError error);
signals:
    void error_send(QString errorMsg);
    void receive(void);
    // void onReadyRead(void);
    void finished(QString Msg);
    void received(QString content);
    // void ErrorMsg(QString Msg);
    void Sentence_Speak(QString speak_sentence);
    void speechRecognized(QString result); // 确保信号带有 QString 参数
private slots:
    void onReadyRead();

private:
    QNetworkAccessManager *manager;
    QJsonArray JsonMessage;
    QString sseBuffer;
    QString response;
    QString sentence_buf;
};



#endif
