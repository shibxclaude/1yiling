#pragma once
#include <QDateTime>
#include <QMetaType>
#include <QString>
#include <QVector>

struct Channel {
    qint64 id = 0;
    qint64 deviceId = 0;
    QString name;
    bool online = false;
};

struct Device {
    qint64 id = 0;
    QString name;
    bool online = false;
    bool enabled = true;
    bool subStream = false; ///< 设备支持单独点播子码流
    QVector<Channel> channels;
};

struct PlayInfo {
    QString stream;
    QString token;
    QString path; ///< 相对平台地址，其中的令牌 60 秒内有效
};

struct RecordItem {
    QDateTime start;
    QDateTime end;
};

struct StreamStats {
    int width = 0;
    int height = 0;
    double fps = 0;
    int kbps = 0;
    int delayMs = 0; ///< 本机积压的估算，不是端到端延迟
    QString codec;
};
Q_DECLARE_METATYPE(StreamStats)
Q_DECLARE_METATYPE(PlayInfo)
