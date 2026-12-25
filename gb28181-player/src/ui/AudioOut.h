#pragma once
#include <QAudioOutput>
#include <QObject>
#include <QPointer>
#include <memory>

class Session;

/// 播放一路声音，同一时间只有一个来源。
class AudioOut : public QObject {
    Q_OBJECT
public:
    explicit AudioOut(QObject *parent) : QObject(parent) {}
    void setSource(Session *session); ///< 空表示静音

private:
    void write(const QByteArray &pcm, int rate);

    QPointer<Session> m_source;
    std::unique_ptr<QAudioOutput> m_out;
    QPointer<QIODevice> m_device;
    int m_rate = 0;
};
