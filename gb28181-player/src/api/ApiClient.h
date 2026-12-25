#pragma once
#include "Types.h"
#include "core/Trust.h"
#include <QNetworkAccessManager>
#include <QObject>
#include <functional>

class QNetworkReply;

/// 1webvideo 平台的 REST 接口。回调都在主线程；error 为空表示成功，否则可直接显示。
class ApiClient : public QObject {
    Q_OBJECT
public:
    template <class T> using Done = std::function<void(const T &value, const QString &error)>;
    using Finished = std::function<void(const QString &error)>;

    explicit ApiClient(QObject *parent = nullptr);
    ~ApiClient() override;

    /// 输入可以是 192.168.1.10、域名或带端口；只使用 https。无法识别时返回无效地址。
    static QUrl parseServer(const QString &text);
    void setServer(const QUrl &base, const Trust &trust);
    QUrl server() const { return m_base; }
    Trust trust() const { return m_trust; }
    QUrl mediaUrl(const PlayInfo &info) const;

    /// 证书需要用户确认时，发出 untrusted 而不调用 done。
    void login(const QString &user, const QString &password, Finished done);
    /// 用保存的令牌恢复登录。
    void resume(const QString &token, const QString &user, const QString &role);
    void logout();
    QString token() const { return m_token; }
    QString user() const { return m_user; }
    QString role() const { return m_role; }
    bool canControl() const { return m_role == QLatin1String("ADMIN") || m_role == QLatin1String("OPERATOR"); }

    void tree(Done<QVector<Device>> done);
    void sync(qint64 deviceId, Finished done);
    void play(qint64 channelId, bool sub, Done<PlayInfo> done);
    void records(qint64 channelId, const QDate &date, std::function<void(const QVector<RecordItem> &, bool complete, const QString &error)> done);
    void playback(qint64 channelId, const QDateTime &start, const QDateTime &end, const QString &player, Done<PlayInfo> done);
    void playbackControl(const QString &stream, const QString &action, double speed, Finished done);
    void stopPlayer(const QString &player);
    void ptz(qint64 channelId, const QString &command, int speed, Finished done);

signals:
    /// 首次连接，或证书变了
    void untrusted(const QByteArray &fingerprint, bool changed);
    void loggedIn();
    /// 登录失效并且无法自动恢复
    void loggedOut(const QString &reason);

private:
    using Raw = std::function<void(int status, const QByteArray &body)>;
    void send(const QByteArray &method, const QString &path, const QByteArray &body, Raw done, int timeoutMs = 15000, bool retry = true);
    void relogin();

    QNetworkAccessManager m_net;
    QUrl m_base;
    Trust m_trust;
    QString m_token, m_user, m_role;
    QString m_password; ///< 只留在内存中，用于登录失效后自动重登
    bool m_relogging = false;
    QVector<std::function<void(bool ok)>> m_waiting;
};
