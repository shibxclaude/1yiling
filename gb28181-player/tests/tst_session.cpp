#include "player/Session.h"
#include "player/StreamWorker.h"
#include <QtTest>

class TestSession : public QObject {
    Q_OBJECT
    /// 不启动真正的拉流：地址不可达，信号由测试发出
    struct Rig {
        QVector<Session::Reply> asked;
        QVector<QPointer<StreamWorker>> workers;
        Session s{[this](const PlayInfo &, std::shared_ptr<FrameBox> box) {
            auto *w = new StreamWorker(QUrl("http://192.0.2.1/x"), {}, box, true);
            workers.append(w);
            return w;
        }};
        void start(bool online = true)
        {
            s.start([this](const Session::Reply &r) { asked.append(r); }, online);
        }
        static PlayInfo info(const QString &n) { return {n, "t", "/media/" + n}; }
    };
private slots:
    void delays()
    {
        const QVector<int> want{1000, 2000, 4000, 8000, 16000, 60000, 60000};
        for (int i = 0; i < want.size(); ++i)
            QCOMPARE(retryDelayMs(i + 1, true), want[i]);
        QCOMPARE(retryDelayMs(1, false), 12000);
        QCOMPARE(retryDelayMs(2, false), 60000);
    }
    void staleReplyIgnored()
    {
        Rig r;
        r.start();
        r.start(); // 第一次的结果还没回来就换了通道
        QCOMPARE(r.asked.size(), 2);
        r.asked[0](Rig::info("old"), {});
        QCOMPARE(r.workers.size(), 0);
        r.asked[1](Rig::info("new"), {});
        QCOMPARE(r.workers.size(), 1);
        QCOMPARE(r.s.info().stream, QStringLiteral("new"));
        r.s.stop();
        QCOMPARE(r.s.state(), Session::Idle);
    }
    void reconnectAsksAgain()
    {
        Rig r;
        r.start();
        r.asked[0](Rig::info("a"), {});
        emit r.workers[0]->playing();
        QCOMPARE(r.s.state(), Session::Playing);
        emit r.workers[0]->failed(QStringLiteral("视频中断"));
        QCOMPARE(r.s.state(), Session::Waiting);
        QCOMPARE(r.s.message(), QStringLiteral("视频中断"));
        QTRY_COMPARE_WITH_TIMEOUT(r.asked.size(), 2, 1500);
        QTRY_VERIFY_WITH_TIMEOUT(r.workers[0].isNull(), 1000); // 旧线程已清理
    }
    void failedRequestWaits()
    {
        Rig r;
        r.start();
        r.asked[0]({}, QStringLiteral("设备没有响应点播请求"));
        QCOMPARE(r.s.state(), Session::Waiting);
        QVERIFY(r.s.retryInMs() > 11000);
        r.s.retryNow();
        QCOMPARE(r.asked.size(), 2);
        r.asked[1]({}, "x");
        QVERIFY(r.s.retryInMs() > 59000);
    }
    void offline()
    {
        Rig r;
        r.start(false);
        QCOMPARE(r.s.state(), Session::Offline);
        QCOMPARE(r.asked.size(), 0);
        r.s.setOnline(true);
        QCOMPARE(r.asked.size(), 1);
        r.asked[0](Rig::info("a"), {});
        r.s.setOnline(false);
        QCOMPARE(r.s.state(), Session::Offline);
        QVERIFY(r.s.retryInMs() == 0);
    }
    void destroyedWhileWaiting()
    {
        Session::Reply late;
        {
            Rig r;
            r.start();
            late = r.asked[0];
        }
        late(Rig::info("a"), {}); // 不应崩溃
    }
};
QTEST_GUILESS_MAIN(TestSession)
#include "tst_session.moc"
