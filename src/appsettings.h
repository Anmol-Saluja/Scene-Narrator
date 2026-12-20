#pragma once
#include <QObject>
#include <QSettings>

// Endpoint settings for any OpenAI-compatible server (OpenAI, Gemini's OpenAI endpoint,
// OpenRouter, a local Ollama, ...). Persisted with QSettings.
class AppSettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString baseUrl READ baseUrl WRITE setBaseUrl NOTIFY changed)
    Q_PROPERTY(QString apiKey READ apiKey WRITE setApiKey NOTIFY changed)
    Q_PROPERTY(QString chatModel READ chatModel WRITE setChatModel NOTIFY changed)
    Q_PROPERTY(QString ttsModel READ ttsModel WRITE setTtsModel NOTIFY changed)
    Q_PROPERTY(QString voice READ voice WRITE setVoice NOTIFY changed)

public:
    explicit AppSettings(QObject *parent = nullptr);

    QString baseUrl() const { return value("baseUrl", "http://localhost:11434/v1"); }
    QString apiKey() const { return value("apiKey", ""); }
    QString chatModel() const { return value("chatModel", "llama3.2"); }
    QString ttsModel() const { return value("ttsModel", "tts-1"); }
    QString voice() const { return value("voice", "alloy"); }

    void setBaseUrl(const QString &v) { set("baseUrl", v); }
    void setApiKey(const QString &v) { set("apiKey", v); }
    void setChatModel(const QString &v) { set("chatModel", v); }
    void setTtsModel(const QString &v) { set("ttsModel", v); }
    void setVoice(const QString &v) { set("voice", v); }

signals:
    void changed();

private:
    QString value(const char *key, const char *fallback) const;
    void set(const char *key, const QString &v);
    QSettings m_settings;
};
