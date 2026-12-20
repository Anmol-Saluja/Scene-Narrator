#include <QtTest>

#include "sseparser.h"

class TestSseParser : public QObject
{
    Q_OBJECT
private slots:
    void parsesCompleteEvents()
    {
        SseParser p;
        const auto ev = p.feed("data: {\"a\":1}\n\ndata: [DONE]\n\n");
        QCOMPARE(ev.size(), 2);
        QCOMPARE(ev[0], QByteArray("{\"a\":1}"));
        QCOMPARE(ev[1], QByteArray("[DONE]"));
    }
    void handlesEventsSplitAcrossReads()
    {
        SseParser p;
        QVERIFY(p.feed("da").isEmpty());
        QVERIFY(p.feed("ta: hel").isEmpty());
        QVERIFY(p.feed("lo\r\n").isEmpty());
        const auto ev = p.feed("\r\n");
        QCOMPARE(ev.size(), 1);
        QCOMPARE(ev[0], QByteArray("hello"));
    }
    void joinsMultiLineData()
    {
        SseParser p;
        const auto ev = p.feed(": keep-alive\ndata: line1\ndata: line2\nevent: x\n\n");
        QCOMPARE(ev.size(), 1);
        QCOMPARE(ev[0], QByteArray("line1\nline2"));
    }
    void ignoresEventsWithoutData()
    {
        SseParser p;
        QVERIFY(p.feed("event: ping\n\n").isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestSseParser)
#include "tst_sseparser.moc"
