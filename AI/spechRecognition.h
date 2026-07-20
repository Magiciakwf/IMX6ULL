#ifndef _SPECHRECOGNITION_H_
#define _SPECHRECOGNITION_H_

#include <QObject>
#include <QAudioRecorder>
#include <QAudioProbe>
#include <QString>
#include <QList>
#include <QNetworkAccessManager>
#include <QVariant>
#include <QNetworkReply>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonValue>
#include <QTimer>


class spech_Recognition: public QObject
{
    Q_OBJECT;
public:

    explicit spech_Recognition(QObject *parent);
    void Start_Record();
    void AudioRecordInit();
    void Send_Avi();
private:
    QAudioRecorder *record = nullptr;
    QTimer *timer;
    QList<QVariant> devicesVar;
    QList<QVariant> codecVar;
    QList<QVariant> sampleRateVar;
    QList<QVariant> containerName;
    QList<QVariant> channelsVar;
    QList<QVariant> qualityVar;
    QList<QVariant> bitratesVar;
    QNetworkAccessManager *manager;
    QList<QVariant> containersVar;

signals:
    void recognizefinished(QString str);

public  slots:
    void on_speakButton();
    void off_speakButton();
    void getSpeechResult(QNetworkReply *reply);
};


#endif