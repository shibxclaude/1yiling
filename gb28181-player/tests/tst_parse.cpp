#include "api/ApiClient.h"
#include "api/Parse.h"
#include <QtTest>

class TestParse : public QObject {
    Q_OBJECT
private slots:
    void tree()
    {
        QVector<Device> d;
        const QByteArray json1 = R"([{"device":{"id":7,"gbId":"34","displayName":"1 号录像机","online":true,"enabled":true,"streamSelect":"NONE"},"channels":[{"id":71,"displayName":"大门","online":true},{"id":72,"gbId":"3402"}]},{"device":{"id":8,"online":true,"enabled":false,"streamSelect":"STREAMPROFILE"},"channels":[]}])";
        QVERIFY(parse::tree(json1, &d));
        QCOMPARE(d.size(), 2);
        QCOMPARE(d[0].name, QStringLiteral("1 号录像机"));
        QVERIFY(!d[0].subStream);
        QCOMPARE(d[0].channels[0].name, QStringLiteral("大门"));
        QCOMPARE(d[0].channels[0].deviceId, qint64(7));
        QCOMPARE(d[0].channels[1].name, QStringLiteral("3402"));
        QVERIFY(d[1].subStream);
        QVERIFY(!d[1].online); // 已被下线的设备按离线处理
        QCOMPARE(d[1].name, QStringLiteral("未命名"));
        QVERIFY(!parse::tree("<html>", &d));
        QVERIFY(!parse::tree("[{}]", &d));
        QCOMPARE(d.size(), 2);
    }
    void play()
    {
        PlayInfo p;
        const QByteArray json2 = R"({"stream":"a_main","token":"t","wsFlv":"/media/rtp/a_main.live.flv?token=t"})";
        QVERIFY(parse::play(json2, &p));
        QCOMPARE(p.path, QStringLiteral("/media/rtp/a_main.live.flv?token=t"));
        const QByteArray json3 = R"({"stream":"a","wsFlv":"//evil.example/x"})";
        QVERIFY(!parse::play(json3, &p));
        const QByteArray json4 = R"({"stream":"a","wsFlv":"https://evil.example/x"})";
        QVERIFY(!parse::play(json4, &p));
        QVERIFY(!parse::play("{}", &p));
    }
    void records()
    {
        QVector<RecordItem> r;
        bool complete = true;
        const QByteArray json5 = R"({"complete":false,"items":[{"start":"2026-12-24T00:00:00","end":"2026-12-24T06:00:00"},{"start":"x","end":"y"}]})";
        QVERIFY(parse::records(json5, &r, &complete));
        QCOMPARE(r.size(), 1);
        QCOMPARE(r[0].end.time(), QTime(6, 0));
        QVERIFY(!complete);
    }
    void error()
    {
        const QByteArray json6 = R"({"message":"设备离线"})";
        QCOMPARE(parse::error(409, json6), QStringLiteral("设备离线"));
        QVERIFY(parse::error(500, "<html>").contains("500"));
        QVERIFY(parse::error(0, {}).contains(QStringLiteral("连接不上")));
    }
    void server_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("url");
        QTest::newRow("ip") << " 192.168.1.10 " << "https://192.168.1.10";
        QTest::newRow("端口") << "video.example:8443" << "https://video.example:8443";
        QTest::newRow("带路径") << "https://192.168.1.10/live" << "https://192.168.1.10";
        QTest::newRow("明文") << "http://192.168.1.10" << "";
        QTest::newRow("空") << "" << "";
        QTest::newRow("带账号") << "a@b" << "";
    }
    void server()
    {
        QFETCH(QString, text);
        QFETCH(QString, url);
        QCOMPARE(ApiClient::parseServer(text).toString(), url);
    }
};
QTEST_GUILESS_MAIN(TestParse)
#include "tst_parse.moc"
