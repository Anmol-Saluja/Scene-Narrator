#include <QtTest>
#include <QTcpServer>
#include <QTcpSocket>

#include "aiclient.h"

// Minimal HTTP server that answers each request with the next scripted response.
// A response is a list of raw byte chunks written with small gaps, to exercise streaming.
class MockServer : public QObject
{
    Q_OBJECT
public:
    QList<QList<QByteArray>> responses;
    QList<QByteArray> requests;

    MockServer()
    {
        server.listen(QHostAddress::LocalHost);
        connect(&server, &QTcpServer::newConnection, this, [this] {
            while (QTcpSocket *s = server.nextPendingConnection()) {
                connect(s, &QTcpSocket::readyRead, this, [this, s] { onRead(s); });
            }
        });
    }
    QString url() const { return QStringLiteral("http://127.0.0.1:%1/v1").arg(server.serverPort()); }

private:
    void onRead(QTcpSocket *s)
    {
        QByteArray &buf = pending[s];
        buf += s->readAll();
        const qsizetype end = buf.indexOf("\r\n\r\n");
        if (end < 0)
            return;
        const QByteArray headers = buf.left(end);
        const auto m = QRegularExpression("Content-Length: (\\d+)", QRegularExpression::CaseInsensitiveOption)
                           .match(QString::fromLatin1(headers));
        const int len = m.hasMatch() ? m.captured(1).toInt() : 0;
        if (buf.size() < end + 4 + len)
            return;
        requests.append(buf);
        buf.clear();
        const QList<QByteArray> chunks = responses.isEmpty() ? QList<QByteArray>{} : responses.takeFirst();
        int delay = 0;
        for (const QByteArray &c : chunks) {
            QTimer::singleShot(delay, s, [s, c] { s->write(c); s->flush(); });
            delay += 20;
        }
        QTimer::singleShot(delay + 20, s, [s] { s->disconnectFromHost(); });
    }
    QTcpServer server;
    QHash<QTcpSocket *, QByteArray> pending;
};

static QByteArray sseHead()
{
    return "HTTP/1.1 200 OK\r\nContent-Type: text/event-stream\r\nConnection: close\r\n\r\n";
}
static QByteArray delta(const char *text)
{
    return QByteArray("data: {\"choices\":[{\"delta\":{\"content\":\"") + text + "\"}}]}\n\n";
}
static QByteArray error(int status, const char *extra = "")
{
    const QByteArray body = "{\"error\":{\"message\":\"nope\"}}";
    return QByteArray("HTTP/1.1 ") + QByteArray::number(status) + " Err\r\nContent-Type: application/json\r\n"
           + extra + "Content-Length: " + QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n" + body;
}

class TestAiClient : public QObject
{
    Q_OBJECT
private slots:
    void streamsDeltasInOrder()
    {
        MockServer srv;
        srv.responses = {{sseHead(), delta("Ravi "), "data: {\"choices\":[{\"delta\":{\"cont", "ent\":\"loses \"}}]}\n\n",
                          delta("the stall."), "data: [DONE]\n\n"}};
        AiClient ai;
        ai.setEndpoint(srv.url(), "k", "m");
        QSignalSpy chunks(&ai, &AiClient::chunk);
        QSignalSpy done(&ai, &AiClient::finished);
        ai.complete("sys", "scene");
        QVERIFY(done.wait(3000));
        QCOMPARE(done.first().first().toString(), QStringLiteral("Ravi loses the stall."));
        QCOMPARE(chunks.count(), 3);
        QVERIFY(srv.requests.first().contains("Authorization: Bearer k"));
        QVERIFY(srv.requests.first().contains("\"stream\":true"));
        QVERIFY(!ai.busy());
    }
    void retriesServerErrorsThenSucceeds()
    {
        MockServer srv;
        srv.responses = {{error(503)}, {error(429, "Retry-After: 0\r\n")}, {sseHead(), delta("ok"), "data: [DONE]\n\n"}};
        AiClient ai;
        ai.setEndpoint(srv.url(), "", "m");
        ai.setBaseBackoffMs(10);
        QSignalSpy done(&ai, &AiClient::finished);
        ai.complete("s", "u");
        QVERIFY(done.wait(5000));
        QCOMPARE(ai.attempts(), 3);
        QCOMPARE(ai.text(), QStringLiteral("ok"));
    }
    void doesNotRetryClientErrors()
    {
        MockServer srv;
        srv.responses = {{error(401)}, {sseHead(), delta("should not happen")}};
        AiClient ai;
        ai.setEndpoint(srv.url(), "bad", "m");
        ai.setBaseBackoffMs(10);
        QSignalSpy failed(&ai, &AiClient::failed);
        ai.complete("s", "u");
        QVERIFY(failed.wait(3000));
        QCOMPARE(ai.attempts(), 1);
        QVERIFY(failed.first().first().toString().contains("401"));
        QVERIFY(failed.first().first().toString().contains("nope"));
    }
    void givesUpAfterMaxRetries()
    {
        MockServer srv;
        srv.responses = {{error(500)}, {error(500)}, {error(500)}};
        AiClient ai;
        ai.setEndpoint(srv.url(), "", "m");
        ai.setBaseBackoffMs(5);
        ai.setMaxRetries(2);
        QSignalSpy failed(&ai, &AiClient::failed);
        ai.complete("s", "u");
        QVERIFY(failed.wait(5000));
        QCOMPARE(ai.attempts(), 3);
    }
    void cancelStopsWithoutSignals()
    {
        MockServer srv;
        srv.responses = {{sseHead(), delta("a"), delta("b"), delta("c"), "data: [DONE]\n\n"}};
        AiClient ai;
        ai.setEndpoint(srv.url(), "", "m");
        QSignalSpy done(&ai, &AiClient::finished);
        QSignalSpy failed(&ai, &AiClient::failed);
        ai.complete("s", "u");
        QTest::qWait(30);
        ai.cancel();
        QTest::qWait(200);
        QCOMPARE(done.count(), 0);
        QCOMPARE(failed.count(), 0);
        QVERIFY(!ai.busy());
    }
};

QTEST_GUILESS_MAIN(TestAiClient)
#include "tst_aiclient.moc"
