#include "spechRecognition.h"
#include <QTimer>
#include <QDebug>
#include <QString>
#include <QUrl>
#include <QNetworkRequest>
#include <QFile>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QAudioEncoderSettings>
#include <QVideoEncoderSettings>

spech_Recognition :: spech_Recognition(QObject *parent)
    : QObject(parent),
      timer(new QTimer(this)),
      manager(new QNetworkAccessManager(this))
{

    timer->setInterval(200);
    AudioRecordInit();

    connect(timer,&QTimer::timeout,this,&spech_Recognition::Start_Record);  
    connect(manager,&QNetworkAccessManager::finished,this,&spech_Recognition::getSpeechResult);
}

void spech_Recognition::AudioRecordInit()
{
    record = new QAudioRecorder(this);
    
    devicesVar.append(QVariant(QString()));//传个空字符进去，当系统选这个空字符时会随机选个默认的参数
    for(auto &device:record->audioInputs())
    {
        devicesVar.append(QVariant(device));
        qDebug() << "音频设备" << device;
    }

    codecVar.append(QVariant(QString()));
    for(auto &codec:record->supportedAudioCodecs())
    {
        codecVar.append(QVariant(codec));
        qDebug()<<"支持的音频编码"<<codec;
    }

    containerName.append(QVariant(QString()));
    for (auto &containerName: record->supportedContainers()) {
        containersVar.append(QVariant(containerName));
        qDebug()<<"支持的格式："<<containerName;
    }


    /* 采样率 */
    sampleRateVar.append(QVariant(0));
    sampleRateVar.append(QVariant(8000));
    sampleRateVar.append(QVariant(16000));
    for (int sampleRate: record->supportedAudioSampleRates()) {
        sampleRateVar.append(QVariant(sampleRate));
        qDebug()<<"采样率："<<sampleRate;
    }

    /* 通道 */
    channelsVar.append(QVariant(-1));
    channelsVar.append(QVariant(1));
    channelsVar.append(QVariant(2));
    channelsVar.append(QVariant(4));

    /* 质量 */
    qualityVar.append(QVariant(int(QMultimedia::LowQuality)));
    qualityVar.append(QVariant(int(QMultimedia::NormalQuality)));
    qualityVar.append(QVariant(int(QMultimedia::HighQuality)));

    /* 比特率 */
    bitratesVar.append(QVariant(0));
    bitratesVar.append(QVariant(32000));
    bitratesVar.append(QVariant(64000));
    bitratesVar.append(QVariant(96000));
    bitratesVar.append(QVariant(128000));    
}

void spech_Recognition::Send_Avi()
{
    QFile file("./record.wav");
    if(!file.open(QIODevice::ReadOnly))
    {
        qDebug()<<"文件打开失败";
        return;
    }
    QString baseUrl = "https://vop.baidu.com/server_api";
    QNetworkRequest request;
    request.setUrl(QUrl(baseUrl));
    request.setHeader(QNetworkRequest::ContentTypeHeader,"application/json");

    QByteArray filedata = file.readAll();
    file.close();
    QByteArray fileEncode64 =filedata.toBase64();

    QJsonObject obj;
    obj.insert("format",QJsonValue("wav"));
    obj.insert("rate",QJsonValue(16000));
    obj.insert("channel",QJsonValue(1));
    obj.insert("cuid",QJsonValue("1"));
    obj.insert("token",QJsonValue("8CC84BD8F5E7"));
    obj.insert("speech",QJsonValue(QString::fromLatin1(fileEncode64)));
    obj.insert("len",QJsonValue(filedata.length()));

    QByteArray postData = QJsonDocument(obj).toJson();
    manager->post(request,postData);

}

void  spech_Recognition::getSpeechResult(QNetworkReply *reply)
{
    if(reply->error() != QNetworkReply::NoError)
    {
        qDebug() << reply->errorString();
        reply->deleteLater();
        return;
    }

    QByteArray rawData = reply->readAll();
    QJsonParseError jsonError;
    QJsonDocument doc = QJsonDocument::fromJson(rawData,&jsonError);
    if(jsonError.error != QJsonParseError::NoError || !doc.isObject()){
        qDebug()<<"Network json is not an object!";
        reply->deleteLater();
        return;
    }
    QJsonObject obj = doc.object();
    QJsonArray resutls = obj.value("result").toArray();
    if(resutls.isEmpty())
    {
        reply->deleteLater();
        return;
    }
    QString AsrResult = resutls.at(0).toString();
    emit recognizefinished(AsrResult);
    reply->deleteLater();

}


//选择录音输入的硬件设备
//配置音频录音参数
//编码格式
// 采样率
// 比特率
// 声道数
// 音质
// 编码模式
void spech_Recognition::Start_Record()
{
    timer->stop();
    qDebug()<<"开始录音";
    record->setAudioInput(devicesVar.at(0).toString());
    QAudioEncoderSettings settings;
    settings.setBitRate(0);
    settings.setSampleRate(16000);
    settings.setCodec(codecVar.at(0).toString());
    settings.setQuality(QMultimedia::HighQuality);
    settings.setChannelCount(1);
    settings.setEncodingMode(QMultimedia::ConstantQualityEncoding);
    record->setEncodingSettings(settings,QVideoEncoderSettings(),"audio/x-wav");
    record->setOutputLocation(QUrl::fromLocalFile(tr("./record.wav")));//把录音保存到当前目录下的 record.wav 文件
    record->record();   
}

void spech_Recognition::on_speakButton()
{
    timer->start();
}

void spech_Recognition::off_speakButton()
{
    timer->stop();
    if(record)
    {
        record->stop();
        Send_Avi();
    }
}
