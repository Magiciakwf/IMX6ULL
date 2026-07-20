#ifndef _MESSAGE_PLAY_H_
#define _MESSAGE_PLAY_H_

#include "deepseek.h"
#include <QObject>
#include <QNetworkAccessManager>
#include <QMediaPlayer>
#include <QQueue>
#include <QString>

//继承用：而不是：：
class play_media:public QObject{
    Q_OBJECT;
public:
    explicit play_media(QObject *parent);
    void Msg_Request(QString Speak_Msg);
    void Message_Play(QNetworkReply *reply);
    QString applyurl="https://api.cenguigui.cn/api/speech/AiChat/?module=audio&text=%1&voice=曼波";
private:
    QNetworkAccessManager *manager;
    QMediaPlayer *player;
    QQueue<QString> playQueue;
};

#endif