#include "ApiClient.h"
#include "Parse.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkProxy>
#include <QNetworkReply>
#include <QTimer>
#include <QUrlQuery>
#include <memory>

namespace {
constexpr int PlayTimeout = 35000; ///< 平台最长约 30 秒后答复
const QString LocalTime = QStringLiteral("yyyy-MM-ddTHH:mm:ss");

QByteArray json(const QJsonObject &o) { return QJsonDocument(o).toJson(QJsonDocument::Compact); }
}

ApiClient::ApiClient(QObject *parent) : QObject(parent)
{
    m_net.setProxy(QNetworkProxy::NoProxy);
    m_net.setRedirectPolicy(QNetworkRequest::ManualRedirectPolicy);
}

ApiClient::~ApiClient()
{
    // 未完成的请求不再回调：调用方可能已经销毁
    for (auto *r : m_net.findChildren<QNetworkReply *>())
        r->disconnect(this);
}

QUrl ApiClient::parseServer(const QString &text)
{
    QString t = text.trimmed();
    if (t.startsWith(QLatin1String("https://"), Qt::CaseInsensitive))
        t = t.mid(8);
    if (t.isEmpty() || t.contains(QLatin1String("://")) || t.contains('@') || t.contains(' '))
        return {};
    const QUrl u("https://" + t.section('/', 0, 0), QUrl::StrictMode);
    return u.isValid() && !u.host().isEmpty() ? u : QUrl();
}

void ApiClient::setServer(const QUrl &base, const Trust &trust)
{
    m_base = base;
    m_trust = trust;
    m_net.clearConnectionCache();
}

QUrl ApiClient::mediaUrl(const PlayInfo &info) const { return m_base.resolved(QUrl(info.path)); }

void ApiClient::send(const QByteArray &method, const QString &path, const QByteArray &body, Raw done, int timeoutMs, bool retry)
{
    QNetworkRequest req(m_base.resolved(QUrl(path)));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    const QString used = m_token;
    if (!used.isEmpty())
        req.setRawHeader("Authorization", "Bearer " + used.toLatin1());
    QNetworkReply *r = m_net.sendCustomRequest(req, method, body);

    auto refused = std::make_shared<bool>(false);
    connect(r, &QNetworkReply::sslErrors, this, [this, r, refused](const QList<QSslError> &e) {
        const auto cert = r->sslConfiguration().peerCertificate();
        if (m_trust.accepts(cert, e)) {
            r->ignoreSslErrors(e);
        } else if (!*refused) {
            *refused = true;
            emit untrusted(Trust::fingerprint(cert), !m_trust.pin.isEmpty());
        }
    });
    // 保存过指纹时，即使新证书能通过系统校验也要重新确认
    connect(r, &QNetworkReply::encrypted, this, [this, r, refused] {
        const auto cert = r->sslConfiguration().peerCertificate();
        if (!*refused && !m_trust.pin.isEmpty() && Trust::fingerprint(cert) != m_trust.pin) {
            *refused = true;
            emit untrusted(Trust::fingerprint(cert), true);
            r->abort();
        }
    });
    auto *timer = new QTimer(r);
    timer->setSingleShot(true);
    connect(timer, &QTimer::timeout, r, &QNetworkReply::abort);
    timer->start(timeoutMs);

    connect(r, &QNetworkReply::finished, this, [=] {
        r->deleteLater();
        const int status = r->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray data = r->readAll();
        if (*refused && path == QLatin1String("/api/auth/login"))
            return; // 等待用户确认证书
        if (status != 401 || !retry || used.isEmpty()) {
            done(status, data);
            return;
        }
        // 登录失效：重登一次再重发。期间其他请求已经换到新令牌时直接重发。
        auto again = [=](bool ok) {
            if (ok)
                send(method, path, body, done, timeoutMs, false);
            else
                done(status, data);
        };
        if (m_token != used && !m_token.isEmpty()) {
            again(true);
            return;
        }
        m_waiting.append(again);
        relogin();
    });
}

void ApiClient::relogin()
{
    if (m_relogging)
        return;
    m_relogging = true;
    const auto finish = [this](bool ok, const QString &reason) {
        m_relogging = false;
        const auto waiting = m_waiting;
        m_waiting.clear();
        if (!ok) {
            m_token.clear();
            m_password.clear();
        }
        for (const auto &f : waiting)
            f(ok);
        if (!ok)
            emit loggedOut(reason);
    };
    if (m_password.isEmpty()) {
        finish(false, QStringLiteral("登录已失效，请重新登录"));
        return;
    }
    const QString user = m_user, password = m_password;
    m_token.clear();
    login(user, password, [finish](const QString &error) { finish(error.isEmpty(), error); });
}

void ApiClient::login(const QString &user, const QString &password, Finished done)
{
    m_token.clear();
    send("POST", "/api/auth/login", json({{"username", user}, {"password", password}}),
         [=](int status, const QByteArray &body) {
             const auto o = QJsonDocument::fromJson(body).object();
             if (status != 200 || o.value("token").toString().isEmpty()) {
                 done(status == 200 ? QStringLiteral("这个地址不是视频平台，请检查服务器地址") : parse::error(status, body));
                 return;
             }
             m_token = o.value("token").toString();
             m_user = o.value("username").toString(user);
             m_role = o.value("role").toString();
             m_password = password;
             done({});
             if (!m_relogging)
                 emit loggedIn();
         },
         15000, false);
}

void ApiClient::resume(const QString &token, const QString &user, const QString &role)
{
    m_token = token;
    m_user = user;
    m_role = role;
    m_password.clear();
}

void ApiClient::logout()
{
    if (!m_token.isEmpty())
        send("POST", "/api/auth/logout", {}, [](int, const QByteArray &) {}, 5000, false);
    m_token.clear();
    m_password.clear();
    m_role.clear();
}

void ApiClient::tree(Done<QVector<Device>> done)
{
    send("GET", "/api/channels/tree", {}, [done](int status, const QByteArray &body) {
        QVector<Device> list;
        if (status == 200 && parse::tree(body, &list))
            done(list, {});
        else
            done({}, parse::error(status, body));
    });
}

void ApiClient::sync(qint64 deviceId, Finished done)
{
    send("POST", QStringLiteral("/api/devices/%1/sync").arg(deviceId), {},
         [done](int status, const QByteArray &body) { done(status == 200 ? QString() : parse::error(status, body)); });
}

namespace {
std::function<void(int, const QByteArray &)> playReply(ApiClient::Done<PlayInfo> done)
{
    return [done](int status, const QByteArray &body) {
        PlayInfo info;
        if (status == 200 && parse::play(body, &info))
            done(info, {});
        else
            done({}, parse::error(status, body));
    };
}
}

void ApiClient::play(qint64 channelId, bool sub, Done<PlayInfo> done)
{
    send("POST", QStringLiteral("/api/play/%1?stream=%2").arg(channelId).arg(sub ? "sub" : "main"), {}, playReply(done), PlayTimeout);
}

void ApiClient::records(qint64 channelId, const QDate &date, std::function<void(const QVector<RecordItem> &, bool, const QString &)> done)
{
    send("GET", QStringLiteral("/api/records/%1?date=%2").arg(channelId).arg(date.toString("yyyy-MM-dd")), {},
         [done](int status, const QByteArray &body) {
             QVector<RecordItem> list;
             bool complete = true;
             if (status == 200 && parse::records(body, &list, &complete))
                 done(list, complete, {});
             else
                 done({}, true, parse::error(status, body));
         },
         20000);
}

void ApiClient::playback(qint64 channelId, const QDateTime &start, const QDateTime &end, const QString &player, Done<PlayInfo> done)
{
    send("POST", "/api/playback",
         json({{"channelId", double(channelId)}, {"start", start.toString(LocalTime)}, {"end", end.toString(LocalTime)}, {"player", player}}),
         playReply(done), PlayTimeout);
}

void ApiClient::playbackControl(const QString &stream, const QString &action, double speed, Finished done)
{
    QJsonObject o{{"action", action}};
    if (speed > 0)
        o.insert("speed", speed);
    send("POST", "/api/playback/" + stream + "/control", json(o),
         [done](int status, const QByteArray &body) { done(status == 200 ? QString() : parse::error(status, body)); });
}

void ApiClient::stopPlayer(const QString &player)
{
    if (!m_token.isEmpty())
        send("DELETE", "/api/playback?player=" + player, {}, [](int, const QByteArray &) {}, 5000, false);
}

void ApiClient::ptz(qint64 channelId, const QString &command, int speed, Finished done)
{
    send("POST", QStringLiteral("/api/ptz/%1").arg(channelId), json({{"command", command}, {"speed", speed}}),
         [done](int status, const QByteArray &body) { done(status == 200 ? QString() : parse::error(status, body)); }, 5000);
}
