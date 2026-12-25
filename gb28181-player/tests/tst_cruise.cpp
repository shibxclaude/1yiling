#include "cruise/Cruiser.h"
#include "cruise/GroupStore.h"
#include <QtTest>

using Ids = QVector<qint64>;

class TestCruise : public QObject {
    Q_OBJECT
    struct Rig {
        Cruiser c;
        Ids screen = Ids(16, 0);
        QVector<Move> moves;
        QVector<qint64> times;
        QElapsedTimer t;
        bool duplicate = false;
        Rig()
        {
            t.start();
            c.secondMs = 20;
            QObject::connect(&c, &Cruiser::move, &c, [this](const Move &m) {
                if (m.from >= 0)
                    std::swap(screen[m.slot], screen[m.from]);
                else
                    screen[m.slot] = m.channel;
                moves.append(m);
                times.append(t.elapsed());
                for (qint64 x : screen)
                    duplicate |= x && screen.count(x) > 1;
            });
        }
    };
private slots:
    void plan()
    {
        // 1、2 对调，3 保留，4 换成 5
        const auto steps = planSwitch({1, 2, 3, 4}, {2, 1, 3, 5});
        QCOMPARE(steps.size(), 2);
        QCOMPARE(steps[0], (Move{0, 2, 1}));
        QCOMPARE(steps[1], (Move{3, 5, -1}));
        QVERIFY(planSwitch({1, 2}, {1, 2}).isEmpty());
        // 三个窗口轮换，逐步执行后结果正确
        Ids s{1, 2, 3};
        for (const Move &m : planSwitch(s, {3, 1, 2}))
            std::swap(s[m.slot], s[m.from]);
        QCOMPARE(s, (Ids{3, 1, 2}));
    }
    void batches()
    {
        QCOMPARE(batchCount(40, 16), 3);
        QCOMPARE(batchCount(0, 16), 0);
        QCOMPARE(batch({1, 2, 3, 4, 5}, 4, 1), (Ids{5, 0, 0, 0}));
    }
    void wholeBatch()
    {
        Rig r;
        r.c.setLayout(4);
        r.c.setChannels({1, 2, 3, 4, 5, 6});
        r.c.setStagger(30);
        r.c.setStay(10);
        r.c.start();
        QTRY_COMPARE(r.screen.mid(0, 4), (Ids{1, 2, 3, 4}));
        QVERIFY2(r.times[3] - r.times[0] >= 80, "各窗口应错开切换");
        QCOMPARE(r.c.upcoming(), (Ids{5, 6}));
        QTRY_COMPARE_WITH_TIMEOUT(r.screen.mid(0, 4), (Ids{5, 6, 0, 0}), 1000);
        QTRY_COMPARE_WITH_TIMEOUT(r.screen.mid(0, 4), (Ids{1, 2, 3, 4}), 1000);
        QVERIFY(!r.duplicate);
    }
    void pauseAndStep()
    {
        Rig r;
        r.c.setLayout(4);
        r.c.setStagger(0);
        r.c.setStay(10);
        r.c.setChannels({1, 2, 3, 4, 5, 6, 7, 8, 9});
        r.c.start();
        r.c.pause();
        QTRY_COMPARE(r.screen.mid(0, 4), (Ids{1, 2, 3, 4}));
        QTest::qWait(400);
        QCOMPARE(r.c.batchIndex(), 0);
        r.c.step(-1);
        QCOMPARE(r.c.batchIndex(), 2);
        QTRY_COMPARE(r.screen.mid(0, 4), (Ids{9, 0, 0, 0}));
        r.c.step(1);
        r.c.step(1); // 上一次切换还没做完就再切
        QTRY_COMPARE(r.screen.mid(0, 4), (Ids{5, 6, 7, 8}));
        QVERIFY(!r.duplicate);
    }
    void oneByOne()
    {
        Rig r;
        r.c.setLayout(4);
        r.c.setMode(Cruiser::OneByOne);
        r.c.setStagger(0);
        r.c.setStay(10);
        r.c.setChannels({1, 2, 3, 4, 5, 6});
        r.c.start();
        QTRY_COMPARE(r.screen.mid(0, 4), (Ids{1, 2, 3, 4}));
        QTRY_COMPARE_WITH_TIMEOUT(r.screen.mid(0, 4), (Ids{5, 2, 3, 4}), 300);
        QTRY_COMPARE_WITH_TIMEOUT(r.screen.mid(0, 4), (Ids{5, 6, 3, 4}), 300);
        QTRY_COMPARE_WITH_TIMEOUT(r.screen.mid(0, 4), (Ids{5, 6, 1, 4}), 300);
        QVERIFY(!r.duplicate);
    }
    void layoutShrinks()
    {
        Rig r;
        r.c.setStagger(0);
        r.c.setLayout(9);
        r.c.setChannels({1, 2, 3, 4, 5, 6, 7, 8, 9});
        r.c.start();
        QTRY_COMPARE(r.screen[8], qint64(9));
        const int before = r.moves.size();
        r.c.setLayout(4);
        QTRY_COMPARE(r.screen, (Ids{1, 2, 3, 4} + Ids(12, 0)));
        for (int i = before; i < r.moves.size(); ++i)
            QCOMPARE(r.moves[i].channel, qint64(0)); // 保留的四路不重新点播
    }
    void emptyAndDuplicate()
    {
        Rig r;
        r.c.start();
        QVERIFY(!r.c.running());
        r.c.setStagger(0);
        r.c.setLayout(4);
        r.c.setChannels({1, 1, 0, 2});
        r.c.start();
        QTRY_COMPARE(r.screen.mid(0, 4), (Ids{1, 2, 0, 0}));
        const int n = r.moves.size();
        QTest::qWait(500); // 只有一批时不反复切换
        QCOMPARE(r.moves.size(), n);
        r.c.setChannels({});
        QVERIFY(!r.c.running());
    }
    void store()
    {
        QTemporaryDir dir;
        GroupStore s(dir.filePath("a/groups.json"));
        QVERIFY(s.load().isEmpty());
        QVERIFY(s.save({{QStringLiteral("出入口"), {101, 9007199254740991}}}));
        QCOMPARE(s.load().size(), 1);
        QCOMPARE(s.load()[0].channels[1], qint64(9007199254740991));
        QFile f(dir.filePath("a/groups.json"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("{坏");
        f.close();
        QVERIFY(s.load().isEmpty());
    }
};
QTEST_GUILESS_MAIN(TestCruise)
#include "tst_cruise.moc"
