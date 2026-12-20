#pragma once
#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QTimer>

#include "sseparser.h"

#include "appsettings.h"
class QNetworkReply;

// Streams chat completions from an OpenAI-compatible endpoint.
// Retries 429/5xx and network errors with exponential backoff (honouring Retry-After),
// but only before any tokens have arrived, so partial output is never duplicated.
class AiClient : public QObject
{
    Q_OBJECT
    Q_PROPERTY(AppSettings *settings READ settings WRITE setSettings NOTIFY settingsChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString text READ text NOTIFY textChanged)

public:
    explicit AiClient(QObject *parent = nullptr);

    AppSettings *settings() const { return m_settings; }
    void setSettings(AppSettings *s);
    bool busy() const { return !m_reply.isNull() || m_retryTimer.isActive(); }
    QString text() const { return m_text; }

    // Endpoint overrides (used by tests and when no AppSettings is set).
    void setEndpoint(const QString &baseUrl, const QString &apiKey, const QString &model);
    void setMaxRetries(int n) { m_maxRetries = n; }
    void setBaseBackoffMs(int ms) { m_backoffMs = ms; }
    int attempts() const { return m_attempt; }

    Q_INVOKABLE void summarizeScene(const QString &sceneText);
    Q_INVOKABLE void complete(const QString &system, const QString &user);
    Q_INVOKABLE void cancel();

signals:
    void settingsChanged();
    void busyChanged();
    void textChanged();
    void chunk(const QString &delta);
    void finished(const QString &fullText);
    void failed(const QString &message);

private:
    void send();
    void onReadyRead();
    void onFinished();
    bool retryable(int httpStatus, int networkError) const;
    QString baseUrl() const;
    QString apiKey() const;
    QString model() const;

    QNetworkAccessManager m_net;
    QPointer<QNetworkReply> m_reply;
    QPointer<AppSettings> m_settings;
    QTimer m_retryTimer;
    SseParser m_sse;
    QByteArray m_body;
    QString m_text;
    QString m_baseUrl, m_apiKey, m_model;
    bool m_gotData = false;
    bool m_done = false;
    int m_attempt = 0;
    int m_maxRetries = 3;
    int m_backoffMs = 500;
};
