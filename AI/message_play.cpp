#include "deepseek.h"
#include "message_play.h"
#include <QNetworkReply>
#include <QString>
#include <QUrl>
#include <QNetworkRequest>
#include <QNetworkAccessManager>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>

//构造函数不能用void
play_media::play_media(QObject *parent)

    : QObject(parent),
      manager(new QNetworkAccessManager(this)),
      player(new QMediaPlayer(this))
{
    connect(manager,&QNetworkAccessManager::finished,this,&play_media::Message_Play);
    connect(player,&QMediaPlayer::stateChanged,this,[this](QMediaPlayer::State state)
    {
        if(state == QMediaPlayer::StoppedState)
        {
            if(!playQueue.isEmpty())
            {
                QString nextUrl = playQueue.dequeue();
                player->setMedia(QUrl(nextUrl));
                player->setVolume(50);
                player->play();
            }
        }
    });
}


//判断数据是否为空
//发送网络请求（发送要阅读的句子）
void play_media::Msg_Request(QString Speak_Msg)
{
    if(Speak_Msg.isEmpty())
    {
        return;
    }

    QNetworkRequest request;
    QString encoder_text = QUrl::toPercentEncoding(Speak_Msg);
    request.setUrl(QUrl(applyurl.arg(encoder_text)));
    manager->get(request);
}

//原始数据用 QByteArray接收
//接收完后用 QJsonDocument类型变量从formjson转回来
//QJsonObject 去括号操作
//取出URL
//设置音频源，设置音量，播放
void play_media::Message_Play(QNetworkReply *reply)
{
    if(reply->error() != QNetworkReply::NoError)
    {
        qDebug() << reply->errorString();
        reply->deleteLater();
        return;
    }

    QByteArray raw_data = reply->readAll();
    QJsonDocument Doc = QJsonDocument::fromJson(raw_data);
    QJsonObject Obj = Doc.object();
    if(Obj["code"].toInt() == 200)
    {
        QString audio_url = Obj["data"].toObject()["audio_url"].toString();
        if(audio_url.isEmpty())
        {
            reply->deleteLater();
            return;
        }

        if (player->state() == QMediaPlayer::PlayingState)
        {
            playQueue.enqueue(audio_url);
            // 当前正在播放，先加入队列
        }

        else
        {
            player->setMedia(QUrl(audio_url));
            player->setVolume(50);
            player->play();
        }
        
    }
    reply->deleteLater();
}

//    Get请求和Post请求的核心区别

//   ┌───────────┬───────────────────────────┬──────────────────────────────┐
//   │           │   manager->get(request)   │ manager->post(request, data) │
//   ├───────────┼───────────────────────────┼──────────────────────────────┤
//   │ HTTP 方法 │ GET                       │ POST                         │
//   ├───────────┼───────────────────────────┼──────────────────────────────┤
//   │ 参数位置  │ URL 查询字符串里          │ Request Body 里              │
//   ├───────────┼───────────────────────────┼──────────────────────────────┤
//   │ 数据量    │ 受 URL 长度限制（约 2KB） │ 没有限制                     │
//   ├───────────┼───────────────────────────┼──────────────────────────────┤
//   │ 数据格式  │ 只能 key=value 字符串     │ JSON / 二进制 / 任意格式     │
//   ├───────────┼───────────────────────────┼──────────────────────────────┤
//   │ 安全性    │ 参数暴露在 URL 中         │ 参数在 Body 中，相对隐蔽     │
//   ├───────────┼───────────────────────────┼──────────────────────────────┤
//   │ 适用场景  │ 简单查询、获取资源        │ 提交复杂数据                 │
//   └───────────┴───────────────────────────┴──────────────────────────────┘
