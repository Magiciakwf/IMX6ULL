#include "deepseek.h"
#include <QByteArray>
#include <QJsonDocument>
#include <QNetworkRequest>
#include <QPointer>
#include <QTimer>
#include <QDebug>
#include <QString>
#include <QStringList>
#include <QJsonParseError>
#include <QObject>
#include <QJsonArray>
#include "mainwindow.h"

DeepSeek::DeepSeek(QObject *parent)
    : QObject(parent),
      manager(new QNetworkAccessManager(this))
{
    JsonMessage.append(CreatMsg("system","你是一个乐于助人的助手"));
}

//连接超时错误，主机未找到错误，连接被拒绝错误
// void DeepSeek::error_send(QString errorString)
// void DeepSeek::error_send(QNetworkReply::NetworkError error)
// {
//     QString Error_Msg;
//     switch(error)
//     {
//         case QNetworkReply::TimeoutError:
//         {
//             Error_Msg = "连接超时";
//             break;
//         }

//         case QNetworkReply::ConnectionRefusedError:
//         {
//            Error_Msg="连接被拒绝";
//            break;
//         }
//         case QNetworkReply::HostNotFoundError:
//         {
//            Error_Msg = "主机未找到";
//            break; 
//         }
//     }
//     emit ErrorMsg(Error_Msg);
// }

void DeepSeek::send(const QString &str)//向DeepSeek发送数据
{
    sseBuffer.clear();
    response.clear();
    sentence_buf.clear();
    JsonMessage.append(CreatMsg("user",str));
    sendRequest();        
}

// readyRead()
//     有流式数据到达时触发，进入 onReadyRead()

// error(...)
//     网络出错时触发，进入 onErrorOccurred()

// finished()
//     请求彻底结束时触发，执行 lambda 收尾

//：构建 JSON 请求体： QJsonObject → QJsonDocument → QByteArray
// 配置网络请求：设置 URL → 设置 Header → POST 发送
//  阶段三：绑定三个信号处理器 
//   readyRead  →  流式数据到达时逐块处理
//   timeout    →  30s 超时强制中断
//   finished   →  请求结束时收尾/报错
//阶段四：启动定时器

void DeepSeek::sendRequest()
{
    //先使用Object类型配置
    //再转成Document格式
    //再转成Json格式
    QJsonObject requestObject;
    requestObject["model"] = "deepseek-v4-flash";
    requestObject["messages"] = JsonMessage;
    requestObject["stream"] = true;
    requestObject["max_tokens"] = 1024;
    requestObject["temperature"] = 0.7;

    QJsonDocument Doc(requestObject);//转换成能发出去的数据
    QByteArray RequestData = Doc.toJson();//QByteArray偏向于给机器看

    // QString baseUrl = "https://api.deepseek.com/";
    QString baseUrl = "https://api.deepseek.com/chat/completions";
    
    QString api = "sk-c37eb008229541528e6c2dd657587e16";
    QNetworkRequest request;
    request.setUrl(QUrl(baseUrl));
    //告诉服务器我发过去的是json数据
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    //告诉服务器，这是我的api密钥
    request.setRawHeader("Authorization", ("Bearer " + api).toUtf8());
    //总结，发送操作由网络管家manager发送
    QNetworkReply *reply = manager->post(request,RequestData);

    connect(reply,&QNetworkReply::readyRead,this,&DeepSeek::onReadyRead);
    
    QTimer *newtimer = new QTimer(reply);
    newtimer->setSingleShot(true);
    QPointer<QNetworkReply> safeReply(reply);
    //信号连接 lambda 函数
    connect(newtimer,&QTimer::timeout,this,[safeReply](){
        if(safeReply && safeReply->isRunning())
        {
            qDebug()<<"强制中断请求";
            safeReply->abort();
        }
    });

    connect(reply,&QNetworkReply::finished,this,[this,reply,newtimer]
    {
        newtimer->stop();
        if(reply->error() == QNetworkReply::NoError)
        {
            if(!response.isEmpty())
            {
                JsonMessage.append(CreatMsg("assistant",response));
                QJsonDocument doc(JsonMessage);
                QString msg = QString::fromUtf8(doc.toJson(QJsonDocument::Compact));
                emit finished(msg);
                response.clear();
                sentence_buf.clear();
            }
        }
        else
        {
            emit error_send(reply->errorString());
        }
        reply->deleteLater();
    });
    newtimer->start(30000);

}

void DeepSeek::onReadyRead()
{
//sender()        // 谁发的信号
// qobject_cast    // 把它安全转成我需要的类型
// reply           // 用这个指针操作网络回复   
// 槽函数被触发时，从信号发送者 sender() 反查出来的 reply 
    QNetworkReply *reply = qobject_cast<QNetworkReply*>(sender());
    if(!reply)
    {
        qDebug()<<"网络回复错误";
        return;
    }
    //读原始数据，把Utf8数据转回来 sseBuffer
    //数据按\n分层 ProcedData
    //for循环遍历每一行ProcedData数据
    //进行trimmed去除换行，空白符操作
    //判断data:done来判断数据是否发送完成
    //通过判断data:来取出数据段
    //JsonMessage保留上下文
    //数据再次转回utf8并赋给QJsonDocument Doc
    //取出content内容{
    //先拿到整个json对象
    //取出choice数组
    //JSON 里有 {} 就用 QJsonObject；有 [] 就用 QJsonArray；最终取出来的文字才用 QString。}

    QByteArray rawData = reply->readAll();
    if(rawData.isEmpty())
    {
        qDebug()<<"rawData为空";
        return;
    }
    sseBuffer += QString::fromUtf8(rawData);

    QStringList ProcedData = sseBuffer.split('\n');
    bool endWithNewLine = sseBuffer.endsWith('\n');
    if(!endWithNewLine)
    {
        sseBuffer = ProcedData.takeLast();
    }
    else
    {
        sseBuffer.clear();    
    }

    for(QString line:ProcedData)
    {
        QString Line_Proced = line.trimmed();
        if(Line_Proced == "data: [DONE]")
        {
            qDebug()<<"数据接收完成";

            if(!response.isEmpty())
            {
                JsonMessage.append(CreatMsg("assistant",response));
            }
            QJsonDocument doc(JsonMessage);
            QString msg = QString::fromUtf8(doc.toJson(QJsonDocument::Compact));
            emit finished(msg);
            response.clear();
            sentence_buf.clear();
            continue;
        }

        QString jsonStr;
        if(Line_Proced.startsWith("data: "))
        {
            jsonStr = Line_Proced.mid(6).trimmed();
            if(jsonStr.isEmpty())
            {
                qDebug()<<"jsonStr数据为空";
                continue;
            }
        }
        else
        {
            continue;
        }

        QJsonParseError ParseErr;
        QJsonDocument Doc = QJsonDocument::fromJson(jsonStr.toUtf8(),&ParseErr);
        if(ParseErr.error != QJsonParseError::NoError)
        {
            sseBuffer += line;
            continue;
        }

        if(Doc.isNull())
        {
            continue;
        }


        QJsonObject QObj = Doc.object();
        if(QObj.isEmpty())
        {
            continue;
        }
        QJsonArray choices = QObj.value("choices").toArray();
        if(choices.isEmpty())
        {
            continue;
        }
        //取[]相关的choice对应的值用toArray()
        //取{}相关的值用toObject(); Qjsonarray[0]直接移到{}上了
        //firstChoice["delta"] find delta后面的值
        //取content后面的值QString，因为{}此时已经剥洋葱剥完了
        // QJsonArray Qjsonarray =  QObj["choice"].toArray();
        // QJsonObject QObj2 = Qjsonarray[0].toObject();
        QJsonObject firstChoice = choices.at(0).toObject();
        QJsonObject QObj3 = firstChoice["delta"].toObject();
        //找到键名为content的值
        if(QObj3.contains("content"))
        {
            QString content = QObj3["content"].toString();
            if(!content.isEmpty())
            {
                emit received(content);
                response+=content;

                sentence_buf += content;

                if(sentence_buf.contains("。")||sentence_buf.contains("！")
                ||sentence_buf.contains("？")||sentence_buf.contains("，"))
                {
                    QString speak_sentence = sentence_buf.trimmed();
                    emit Sentence_Speak(speak_sentence);
                    sentence_buf.clear();
                }
            }
        }
        

    }


}



QJsonObject DeepSeek::CreatMsg(const QString &role,const QString &content)
{
    QJsonObject message;
    message["role"] = role;
    message["content"] = content;
    return message;
}
