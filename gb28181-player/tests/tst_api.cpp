#include "api/ApiClient.h"
#include "api/EventSocket.h"
#include "player/StreamWorker.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QtTest>

class TestApi : public QObject {
    Q_OBJECT
    QProcess m_proc;
    QUrl m_url;
    Trust m_trust;

    void control(const QString &what, const QByteArray &body = "{}")
    {
        QProcess p;
        p.start("curl", {"-sk", "-m", "5", "-X", "POST", "-d", QString::fromUtf8(body), m_url.toString() + "/test/" + what});
        QVERIFY(p.waitForFinished());
    }
    int logged(const QString &path)
    {
        QProcess p;
        p.start("curl", {"-sk", "-m", "5", m_url.toString() + "/test/log"});
        p.waitForFinished();
        int n = 0;
        for (const auto &v : QJsonDocument::fromJson(p.readAll()).object().value("log").toArray())
            n += v.toObject().value("path").toString() == path;
        return n;
    }
    QString login(ApiClient &c, const QString &password = "test1234")
    {
        QString result = "超时";
        bool done = false;
        c.login("zhiban", password, [&](const QString &e) { result = e; done = true; });
        for (int i = 0; i < 100 && !done; ++i)
            QTest::qWait(50);
        return result;
    }
private slots:
    void initTestCase()
    {
        m_proc.start("python3", {TOOLS_DIR "/fake_platform.py", "--flv-dir", TEST_DIR "/data"});
        QVERIFY(m_proc.waitForReadyRead(15000));
        const int port = QJsonDocument::fromJson(m_proc.readLine()).object().value("port").toInt();
        m_url = QUrl(QStringLiteral("https://127.0.0.1:%1").arg(port));
        // 首次连接：不发送密码，先给出指纹
        ApiClient c;
        c.setServer(m_url, {});
        QSignalSpy spy(&c, &ApiClient::untrusted);
        bool called = false;
        c.login("zhiban", "test1234", [&](const QString &) { called = true; });
        QVERIFY(spy.wait(5000));
        QTest::qWait(200);
        QVERIFY(!called);
        QCOMPARE(logged("/api/auth/login"), 0);
        QCOMPARE(spy[0][1].toBool(), false);
        m_trust.pin = spy[0][0].toByteArray();
        QCOMPARE(m_trust.pin.size(), 32);
    }
    void cleanupTestCase()
    {
        m_proc.kill();
        m_proc.waitForFinished();
    }
    void changedCertificate()
    {
        ApiClient c;
        Trust other;
        other.pin = QByteArray(32, 'x');
        c.setServer(m_url, other);
        QSignalSpy spy(&c, &ApiClient::untrusted);
        c.login("zhiban", "test1234", [](const QString &) {});
        QVERIFY(spy.wait(5000));
        QVERIFY(spy[0][1].toBool());
    }
    void destroyedWhileBusy() // 关闭程序时的情形
    {
        auto *c = new ApiClient;
        c->setServer(m_url, m_trust);
        QCOMPARE(login(*c), QString());
        auto *s = new EventSocket;
        int changes = 0;
        QObject context;
        connect(s, &EventSocket::liveChanged, &context, [&] { ++changes; });
        s->open(m_url, m_trust, c->token());
        QTRY_COMPARE_WITH_TIMEOUT(changes, 1, 5000);
        delete s;
        QCOMPARE(changes, 1); // 销毁过程中不再发信号

        bool called = false;
        c->tree([&](const QVector<Device> &, const QString &) { called = true; });
        delete c;
        QTest::qWait(300);
        QVERIFY(!called);
    }
    void loginAndPlay()
    {
        ApiClient c;
        c.setServer(m_url, m_trust);
        QCOMPARE(login(c, "wrong"), QStringLiteral("用户名或密码错误"));
        QCOMPARE(login(c), QString());
        QVERIFY(c.canControl());
        QVector<Device> list;
        c.tree([&](const QVector<Device> &d, const QString &) { list = d; });
        QTRY_COMPARE(list.size(), 3);
        PlayInfo info;
        c.play(100, true, [&](const PlayInfo &p, const QString &) { info = p; });
        QTRY_VERIFY(!info.stream.isEmpty());
        QCOMPARE(info.stream, QStringLiteral("live_100_sub"));

        auto box = std::make_shared<FrameBox>();
        StreamWorker w(c.mediaUrl(info), m_trust, box, true);
        QSignalSpy playing(&w, &StreamWorker::playing);
        w.start();
        QVERIFY(playing.wait(5000));

        // 视频连接同样只认已信任的证书
        Trust other;
        other.pin = QByteArray(32, 'x');
        for (const Trust &t : {Trust(), other}) {
            StreamWorker bad(c.mediaUrl(info), t, std::make_shared<FrameBox>(), true);
            QSignalSpy failed(&bad, &StreamWorker::failed);
            bad.start();
            QVERIFY(failed.wait(5000));
            QVERIFY(failed[0][0].toString().contains(QStringLiteral("证书")));
        }
    }
    void relogin()
    {
        ApiClient c;
        c.setServer(m_url, m_trust);
        QCOMPARE(login(c), QString());
        QSignalSpy out(&c, &ApiClient::loggedOut);
        control("expire");
        const int before = logged("/api/auth/login");
        int ok = 0;
        for (int i = 0; i < 5; ++i) // 多个请求同时遇到失效，只重登一次
            c.tree([&](const QVector<Device> &d, const QString &) { ok += d.size() == 3; });
        QTRY_COMPARE_WITH_TIMEOUT(ok, 5, 5000);
        QCOMPARE(logged("/api/auth/login"), before + 1);
        QCOMPARE(out.size(), 0);

        control("password", R"({"password":"changed"})");
        control("expire");
        QString error;
        c.tree([&](const QVector<Device> &, const QString &e) { error = e; });
        QTRY_COMPARE(out.size(), 1);
        QVERIFY(!error.isEmpty());
        QVERIFY(c.token().isEmpty());
        control("password", R"({"password":"test1234"})");
    }
    void events()
    {
        ApiClient c;
        c.setServer(m_url, m_trust);
        QCOMPARE(login(c), QString());
        EventSocket s;
        QSignalSpy live(&s, &EventSocket::liveChanged), dev(&s, &EventSocket::devicesChanged), un(&s, &EventSocket::unauthorized);
        s.open(m_url, m_trust, c.token());
        QVERIFY(live.wait(5000));
        const int n = dev.size();
        control("offline", R"({"device":2})");
        QTRY_COMPARE(dev.size(), n + 1);
        control("online", R"({"device":2})");
        s.open(m_url, m_trust, "bad");
        QTRY_COMPARE(un.size(), 1);
        s.close();
    }
    void unreachable()
    {
        ApiClient c;
        c.setServer(QUrl("https://127.0.0.1:1"), m_trust);
        QVERIFY(login(c).contains(QStringLiteral("连接不上")));
    }
};
QTEST_GUILESS_MAIN(TestApi)
#include "tst_api.moc"
