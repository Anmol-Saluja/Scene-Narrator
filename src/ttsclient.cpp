#include "ttsclient.h"

#include "appsettings.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>

TtsClient::TtsClient(QObject *parent) : QObject(parent) {}

void TtsClient::ensurePlayer()
{
    if (m_player)
        return;
    m_audio = std::make_unique<QAudioOutput>();
    m_audio->setVolume(float(m_volume));
    m_player = std::make_unique<QMediaPlayer>();
    m_player->setAudioOutput(m_audio.get());
    connect(m_player.get(), &QMediaPlayer::playbackStateChanged, this, &TtsClient::stateChanged);
    connect(m_player.get(), &QMediaPlayer::errorOccurred, this,
            [this](QMediaPlayer::Error, const QString &msg) { emit failed(msg); });
}

void TtsClient::setSettings(AppSettings *s)
{
    if (m_settings == s)
        return;
    m_settings = s;
    emit settingsChanged();
}

void TtsClient::setVolume(qreal v)
{
    m_volume = qBound(0.0, v, 1.0);
    if (m_audio)
        m_audio->setVolume(float(m_volume));
    emit volumeChanged();
}

void TtsClient::speak(const QString &text)
{
    stop();
    if (!m_settings || text.trimmed().isEmpty())
        return;
    QNetworkRequest req(QUrl(m_settings->baseUrl().trimmed() + QStringLiteral("/audio/speech")));
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    if (!m_settings->apiKey().isEmpty())
        req.setRawHeader("Authorization", "Bearer " + m_settings->apiKey().toUtf8());
    const QJsonObject body{{"model", m_settings->ttsModel()},
                           {"voice", m_settings->voice()},
                           {"input", text},
                           {"response_format", "mp3"}};
    m_reply = m_net.post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(m_reply, &QNetworkReply::finished, this, &TtsClient::onFinished);
    emit stateChanged();
}

void TtsClient::stop()
{
    if (m_reply) {
        m_reply->disconnect(this);
        m_reply->abort();
        m_reply->deleteLater();
        m_reply = nullptr;
    }
    if (m_player)
        m_player->stop();
    emit stateChanged();
}

void TtsClient::onFinished()
{
    QNetworkReply *reply = m_reply;
    m_reply = nullptr;
    reply->deleteLater();
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (reply->error() != QNetworkReply::NoError || status >= 400) {
        emit stateChanged();
        emit failed(QStringLiteral("Speech request failed: %1").arg(reply->errorString()));
        return;
    }
    ensurePlayer();
    m_player->setSourceDevice(nullptr);
    m_buffer.close();
    m_buffer.setData(reply->readAll());
    m_buffer.open(QIODevice::ReadOnly);
    m_player->setSourceDevice(&m_buffer, QUrl(QStringLiteral("speech.mp3")));
    m_player->play();
    emit stateChanged();
}
