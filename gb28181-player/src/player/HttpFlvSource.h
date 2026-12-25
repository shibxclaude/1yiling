#pragma once
#include "core/Trust.h"
#include <QByteArray>
#include <QUrl>
#include <atomic>
#include <memory>

class QSslSocket;

/// 在工作线程里阻塞读取 HTTP(S)-FLV。所有等待都分成 100 毫秒一段，abort() 后很快返回。
class HttpFlvSource {
public:
    explicit HttpFlvSource(const std::atomic<bool> &stopped, const std::atomic<bool> &paused);
    ~HttpFlvSource();
    /// 失败时 *error 为给用户看的原因。
    bool open(const QUrl &url, const Trust &trust, QString *error);
    /// 返回读到的字节数；0 表示结束或中断，原因见 error()。
    int read(char *buf, int size);
    QString error() const { return m_error; }
    qint64 total() const { return m_total; }

    int idleTimeoutMs = 8000; ///< 这么久没有数据就视为中断

private:
    bool waitFor(bool (*done)(QSslSocket *), int timeoutMs);
    int fill(char *buf, int size);
    bool readLine(QByteArray *line);

    const std::atomic<bool> &m_stopped;
    const std::atomic<bool> &m_paused;
    std::unique_ptr<QSslSocket> m_socket;
    QString m_error;
    bool m_chunked = false;
    qint64 m_chunkLeft = 0;
    bool m_firstChunk = true;
    qint64 m_total = 0;
};
