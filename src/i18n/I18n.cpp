#include "i18n/I18n.h"

#include <QCoreApplication>
#include <QGuiApplication>

namespace lc {

I18n &I18n::instance()
{
    static I18n object;
    return object;
}

I18n::I18n() = default;

QStringList I18n::languageCodes()
{
    return {QStringLiteral("en"), QStringLiteral("fr"), QStringLiteral("ar"),
            QStringLiteral("pt"), QStringLiteral("pl")};
}

QString I18n::nativeLanguageName(AppLanguage language)
{
    switch (language) {
    case AppLanguage::English:
        return QStringLiteral("English");
    case AppLanguage::French:
        return QStringLiteral("Français");
    case AppLanguage::Arabic:
        return QStringLiteral("العربية");
    case AppLanguage::Portuguese:
        return QStringLiteral("Português");
    case AppLanguage::Polish:
        return QStringLiteral("Polski");
    }
    return QStringLiteral("English");
}

AppLanguage I18n::fromCode(const QString &code)
{
    const QString normalized = code.trimmed().toLower();
    if (normalized.startsWith(QLatin1String("fr"))) {
        return AppLanguage::French;
    }
    if (normalized.startsWith(QLatin1String("ar"))) {
        return AppLanguage::Arabic;
    }
    if (normalized.startsWith(QLatin1String("pt"))) {
        return AppLanguage::Portuguese;
    }
    if (normalized.startsWith(QLatin1String("pl"))) {
        return AppLanguage::Polish;
    }
    return AppLanguage::English;
}

QString I18n::toCode(AppLanguage language)
{
    switch (language) {
    case AppLanguage::French:
        return QStringLiteral("fr");
    case AppLanguage::Arabic:
        return QStringLiteral("ar");
    case AppLanguage::Portuguese:
        return QStringLiteral("pt");
    case AppLanguage::Polish:
        return QStringLiteral("pl");
    case AppLanguage::English:
        break;
    }
    return QStringLiteral("en");
}

QString I18n::languageCode() const
{
    return toCode(m_language);
}

QLocale I18n::locale() const
{
    switch (m_language) {
    case AppLanguage::French:
        return QLocale(QLocale::French, QLocale::France);
    case AppLanguage::Arabic:
        return QLocale(QLocale::Arabic, QLocale::SaudiArabia);
    case AppLanguage::Portuguese:
        return QLocale(QLocale::Portuguese, QLocale::Portugal);
    case AppLanguage::Polish:
        return QLocale(QLocale::Polish, QLocale::Poland);
    case AppLanguage::English:
        break;
    }
    return QLocale(QLocale::English, QLocale::UnitedKingdom);
}

bool I18n::isRtl() const
{
    return m_language == AppLanguage::Arabic;
}

bool I18n::loadTranslator(AppLanguage language)
{
    m_app->removeTranslator(&m_translator);
    if (language == AppLanguage::English) {
        return true;
    }
    const QString path = QStringLiteral(":/i18n/laptopcheck_%1.qm").arg(toCode(language));
    if (!m_translator.load(path)) {
        return false;
    }
    return m_app->installTranslator(&m_translator);
}

void I18n::apply(QCoreApplication *app, AppLanguage language)
{
    m_app = app;
    m_language = language;
    loadTranslator(language);
    QLocale::setDefault(locale());
    if (auto *gui = qobject_cast<QGuiApplication *>(app)) {
        gui->setLayoutDirection(isRtl() ? Qt::RightToLeft : Qt::LeftToRight);
    }
}

void I18n::setLanguage(AppLanguage language)
{
    if (m_language == language && m_app != nullptr) {
        return;
    }
    if (m_app != nullptr) {
        apply(m_app, language);
    } else {
        m_language = language;
    }
    emit languageChanged(m_language);
}

QString I18n::formatScanTimestamp(const QDateTime &when)
{
    const QDateTime local = when.toLocalTime();
    return instance().locale().toString(local, QStringLiteral("d MMMM yyyy, HH:mm"));
}

} // namespace lc
