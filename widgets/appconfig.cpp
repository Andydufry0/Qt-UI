#include "appconfig.h"

#include <QCoreApplication>

AppConfig &AppConfig::instance()
{
    static AppConfig inst;
    return inst;
}

AppConfig::AppConfig()
    : m_settings(QCoreApplication::applicationDirPath() + QStringLiteral("/config.ini"),
                 QSettings::IniFormat)
{
    m_settings.setIniCodec("UTF-8");
}

QVariant AppConfig::get(const QString &key, const QVariant &defaultValue)
{
    return instance().m_settings.value(key, defaultValue);
}

void AppConfig::set(const QString &key, const QVariant &value)
{
    instance().m_settings.setValue(key, value);
}

void AppConfig::sync()
{
    instance().m_settings.sync();
}
