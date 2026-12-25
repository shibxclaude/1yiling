#include "player/HttpFlvSource.h"
#include "player/StreamWorker.h"
#include <QTcpServer>
#include <QTcpSocket>
#include <QtTest>

extern "C" {
#include <libavutil/frame.h>
}

/// 把准备好的字节发给每个连接，可以分块、发完后保持连接或断开
class FlvServer : public QTcpServer {
public:
    QByteArray data;
    bool chunked = false;
    bool close = false;
    int status = 200;
    int open = 0;
    FlvServer() { listen(QHostAddress::LocalHost); }
    QUrl url() const { return QUrl(QStringLiteral("http://127.0.0.1:%1/a.flv?token=x").arg(serverPort())); }

protected:
    void incomingConnection(qintptr fd) override
    {
        auto *s = new QTcpSocket(this);
        s->setSocketDescriptor(fd);
        ++open;
        connect(s, &QTcpSocket::disconnected, s, [this, s] { --open; s->deleteLater(); });
        connect(s, &QTcpSocket::readyRead, s, [this, s] {
            if (!s->readAll().contains("\r\n\r\n"))
                return;
            s->write("HTTP/1.1 " + QByteArray::number(status) + " X\r\n" + (chunked ? "Transfer-Encoding: chunked\r\n" : "") + "\r\n");
            if (chunked)
                for (int i = 0; i < data.size(); i += 1000) {
                    const QByteArray part = data.mid(i, 1000);
                    s->write(QByteArray::number(part.size(), 16) + "\r\n" + part + "\r\n");
                }
            else
                s->write(data);
            if (close)
                s->disconnectFromHost();
        });
    }
};

static QByteArray file(const char *name)
{
    QFile f(QStringLiteral(TEST_DIR "/data/") + name);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
static int threads() { return QDir("/proc/self/task").entryList(QDir::Dirs | QDir::NoDotAndDotDot).size(); }
static int handles() { return QDir("/proc/self/fd").entryList(QDir::Files | QDir::System | QDir::NoDotAndDotDot).size(); }

class TestStream : public QObject {
    Q_OBJECT
private slots:
    void plays_data()
    {
        QTest::addColumn<QByteArray>("name");
        QTest::addColumn<bool>("chunked");
        QTest::newRow("h264") << QByteArray("h264.flv") << false;
        QTest::newRow("h265 分块") << QByteArray("h265.flv") << true;
    }
    void plays()
    {
        QFETCH(QByteArray, name);
        QFETCH(bool, chunked);
        FlvServer srv;
        srv.data = file(name);
        QVERIFY(!srv.data.isEmpty());
        srv.chunked = chunked;
        auto box = std::make_shared<FrameBox>();
        StreamWorker w(srv.url(), {}, box, false);
        int samples = 0;
        connect(&w, &StreamWorker::audio, this, [&](const QByteArray &pcm, int rate) { samples += rate == 8000 ? pcm.size() / 2 : 0; });
        QSignalSpy playing(&w, &StreamWorker::playing);
        w.setAudio(true);
        w.start();
        QVERIFY(playing.wait(5000));
        QTRY_VERIFY(samples > 4000);
        const QImage img = box->image();
        QCOMPARE(img.size(), QSize(640, 360));
        QVERIFY(img.pixel(300, 200) != img.pixel(500, 100)); // 不是纯色
        QElapsedTimer t;
        t.start();
        w.stop();
        QVERIFY(w.wait(500));
        QVERIFY(t.elapsed() < 500);
    }
    void resolutionChanges()
    {
        // 播放途中摄像头改了分辨率：后一段接在同一条连接里
        FlvServer srv;
        srv.data = file("h264.flv") + file("small.flv").mid(13);
        auto box = std::make_shared<FrameBox>();
        StreamWorker w(srv.url(), {}, box, false);
        w.start();
        QTRY_COMPARE_WITH_TIMEOUT(box->image().size(), QSize(320, 240), 8000);
    }
    void silentServer()
    {
        FlvServer srv; // 连上后只有响应头
        StreamWorker w(srv.url(), {}, std::make_shared<FrameBox>(), true);
        w.idleTimeoutMs = 600;
        QSignalSpy failed(&w, &StreamWorker::failed);
        w.start();
        QVERIFY(failed.wait(3000));
        QCOMPARE(failed[0][0].toString(), QStringLiteral("视频没有数据"));
    }
    void pausedIsNotSilent()
    {
        FlvServer srv;
        srv.data = file("h264.flv");
        StreamWorker w(srv.url(), {}, std::make_shared<FrameBox>(), false);
        w.idleTimeoutMs = 500;
        w.setPaused(true);
        QSignalSpy failed(&w, &StreamWorker::failed);
        w.start();
        QVERIFY(!failed.wait(1800));
        w.setPaused(false);
        QVERIFY(failed.wait(2000));
    }
    void cutAndRejected()
    {
        FlvServer srv;
        srv.data = file("h264.flv");
        srv.close = true;
        {
            StreamWorker w(srv.url(), {}, std::make_shared<FrameBox>(), true);
            QSignalSpy failed(&w, &StreamWorker::failed);
            w.start();
            QVERIFY(failed.wait(5000));
            QCOMPARE(failed[0][0].toString(), QStringLiteral("视频中断"));
        }
        srv.status = 401;
        StreamWorker w(srv.url(), {}, std::make_shared<FrameBox>(), true);
        QSignalSpy failed(&w, &StreamWorker::failed);
        w.start();
        QVERIFY(failed.wait(3000));
        QCOMPARE(failed[0][0].toString(), QStringLiteral("播放授权已过期"));
    }
    void garbage()
    {
        FlvServer srv;
        srv.data = QByteArray(200000, 'x');
        srv.close = true;
        StreamWorker w(srv.url(), {}, std::make_shared<FrameBox>(), true);
        QSignalSpy failed(&w, &StreamWorker::failed);
        w.start();
        QVERIFY(failed.wait(5000));
    }
    void trust()
    {
        Trust t;
        QVERIFY(!t.accepts(QSslCertificate(), {}));
        t.pin = QByteArray(32, 'a');
        QVERIFY(!t.accepts(QSslCertificate(), {}));
        QCOMPARE(Trust::display(QByteArray("\x0a\xff", 2)), QStringLiteral("0A:FF"));
    }
    void repeated()
    {
        // 反复开关后线程和句柄回到原来的数量
        FlvServer srv;
        srv.data = file("h264.flv").left(120000);
        auto once = [&](int waitMs) {
            StreamWorker w(srv.url(), {}, std::make_shared<FrameBox>(), true);
            w.start();
            QTest::qWait(waitMs);
        };
        once(200);
        QTRY_COMPARE(srv.open, 0);
        const int t0 = threads(), h0 = handles();
        for (int i = 0; i < 200; ++i)
            once(i % 5 * 12); // 在连接、探测、解码等不同阶段停止
        QTRY_COMPARE(srv.open, 0);
        QTRY_VERIFY(threads() <= t0);
        QTRY_VERIFY2(handles() <= h0, qPrintable(QString("%1 -> %2").arg(h0).arg(handles())));
    }
};
QTEST_GUILESS_MAIN(TestStream)
#include "tst_stream.moc"
