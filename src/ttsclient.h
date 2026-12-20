#pragma once
#include <QAudioOutput>
#include <QBuffer>
#include <QMediaPlayer>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <memory>

#include "appsettings.h"
class QNetworkReply;

// Text-to-speech through an OpenAI-compatible /audio/speech endpoint, played with Qt Multimedia.
class TtsClient : public QObject
{
    Q_OBJECT
    Q_PROPERTY(AppSettings *settings READ settings WRITE setSettings NOTIFY settingsChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
    Q_PROPERTY(bool playing READ playing NOTIFY stateChanged)
    Q_PROPERTY(qreal volume READ volume WRITE setVolume NOTIFY volumeChanged)

public:
    explicit TtsClient(QObject *parent = nullptr);

    AppSettings *settings() const { return m_settings; }
    void setSettings(AppSettings *s);
    bool busy() const { return !m_reply.isNull(); }
    bool playing() const { return m_player && m_player->playbackState() == QMediaPlayer::PlayingState; }
    qreal volume() const { return m_volume; }
    void setVolume(qreal v);

    Q_INVOKABLE void speak(const QString &text);
    Q_INVOKABLE void stop();

signals:
    void settingsChanged();
    void stateChanged();
    void volumeChanged();
    void failed(const QString &message);

private:
    void onFinished();
    void ensurePlayer();

    QNetworkAccessManager m_net;
    QPointer<QNetworkReply> m_reply;
    QPointer<AppSettings> m_settings;
    // Created on first use, so the editor still starts on machines without an audio backend.
    std::unique_ptr<QMediaPlayer> m_player;
    std::unique_ptr<QAudioOutput> m_audio;
    qreal m_volume = 1.0;
    QBuffer m_buffer;
};
