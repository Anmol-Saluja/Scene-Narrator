#include "aiclient.h"

#include "appsettings.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>

static const char *kSceneSystem =
    "You are a script consultant. Summarise the scene in 3 sentences for a narrator to read "
    "aloud: who is in it, what they want, and what changes by the end. Plain prose, no lists.";

AiClient::AiClient(QObject *parent) : QObject(parent)
{
    m_retryTimer.setSingleShot(true);
    connect(&m_retryTimer, &QTimer::timeout, this, &AiClient::send);
}

void AiClient::setSettings(AppSettings *s)
{
    if (m_settings == s)
        return;
    m_settings = s;
    emit settingsChanged();
}

void AiClient::setEndpoint(const QString &baseUrl, const QString &apiKey, const QString &model)
{
    m_baseUrl = baseUrl;
    m_apiKey = apiKey;
    m_model = model;
}

QString AiClient::baseUrl() const { return m_settings ? m_settings->baseUrl() : m_baseUrl; }
QString AiClient::apiKey() const { return m_settings ? m_settings->apiKey() : m_apiKey; }
QString AiClient::model() const { return m_settings ? m_settings->chatModel() : m_model; }

void AiClient::summarizeScene(const QString &sceneText)
{
    complete(QString::fromUtf8(kSceneSystem), sceneText);
}

void AiClient::complete(const QString &system, const QString &user)
{
    cancel();
    QJsonArray messages{QJsonObject{{"role", "system"}, {"content", system}},
                        QJsonObject{{"role", "user"}, {"content", user}}};
    m_body = QJsonDocument(QJsonObject{{"model", model()}, {"stream", true}, {"messages", messages}})
                 .toJson(QJsonDocument::Compact);
    m_text.clear();
    emit textChanged();
    m_attempt = 0;
    send();
}

void AiClient::cancel()
{
    m_retryTimer.stop();
    if (m_reply) {
        m_reply->disconnect(this);
        m_reply->abort();
        m_reply->deleteLater();
        m_reply = nullptr;
    }
    emit busyChanged();
}

void AiClient::send()
{
    ++m_attempt;
    m_gotData = false;
    m_done = false;
    m_sse.reset();

    QUrl url(baseUrl().trimmed() + QStringLiteral("/chat/completions"));
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    req.setRawHeader("Accept", "text/event-stream");
    if (!apiKey().isEmpty())
        req.setRawHeader("Authorization", "Bearer " + apiKey().toUtf8());
    req.setTransferTimeout(120000);

    m_reply = m_net.post(req, m_body);
    connect(m_reply, &QNetworkReply::readyRead, this, &AiClient::onReadyRead);
    connect(m_reply, &QNetworkReply::finished, this, &AiClient::onFinished);
    emit busyChanged();
}

void AiClient::onReadyRead()
{
    const int status = m_reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status >= 400)
        return; // error body is read in onFinished
    for (const QByteArray &event : m_sse.feed(m_reply->readAll())) {
        if (event == "[DONE]") {
            m_done = true;
            continue;
        }
        const QJsonObject obj = QJsonDocument::fromJson(event).object();
        const QString delta = obj.value("choices").toArray().at(0).toObject()
                                  .value("delta").toObject().value("content").toString();
        if (delta.isEmpty())
            continue;
        m_gotData = true;
        m_text += delta;
        emit chunk(delta);
        emit textChanged();
    }
}

bool AiClient::retryable(int httpStatus, int networkError) const
{
    if (httpStatus == 429 || httpStatus >= 500)
        return true;
    return httpStatus == 0 && networkError != QNetworkReply::NoError
           && networkError != QNetworkReply::OperationCanceledError;
}

void AiClient::onFinished()
{
    QNetworkReply *reply = m_reply;
    m_reply = nullptr;
    reply->deleteLater();

    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const auto netError = reply->error();

    if (status >= 200 && status < 300 && (m_done || m_gotData)) {
        emit busyChanged();
        emit finished(m_text);
        return;
    }

    if (!m_gotData && retryable(status, netError) && m_attempt <= m_maxRetries) {
        int delay = m_backoffMs * (1 << (m_attempt - 1));
        const QByteArray retryAfter = reply->rawHeader("Retry-After");
        bool ok = false;
        const int seconds = retryAfter.toInt(&ok);
        if (ok && seconds > 0)
            delay = qMax(delay, seconds * 1000);
        m_retryTimer.start(qMin(delay, 30000));
        emit busyChanged();
        return;
    }

    emit busyChanged();
    QString message;
    if (status >= 400) {
        const QJsonObject err = QJsonDocument::fromJson(reply->readAll()).object().value("error").toObject();
        message = QStringLiteral("HTTP %1: %2").arg(status).arg(err.value("message").toString(reply->errorString()));
    } else if (netError != QNetworkReply::NoError) {
        message = reply->errorString();
    } else {
        message = QStringLiteral("The server returned no text");
    }
    emit failed(message);
}
