#include "appsettings.h"

AppSettings::AppSettings(QObject *parent)
    : QObject(parent), m_settings(QStringLiteral("SceneNarrator"), QStringLiteral("SceneNarrator"))
{
}

QString AppSettings::value(const char *key, const char *fallback) const
{
    return m_settings.value(QLatin1String(key), QString::fromUtf8(fallback)).toString();
}

void AppSettings::set(const char *key, const QString &v)
{
    if (value(key, "") == v)
        return;
    m_settings.setValue(QLatin1String(key), v);
    emit changed();
}
