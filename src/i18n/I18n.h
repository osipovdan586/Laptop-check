#pragma once

#include <QCoreApplication>
#include <QDateTime>
#include <QLocale>
#include <QObject>
#include <QString>
#include <QTranslator>

namespace lc {

enum class AppLanguage {
    English = 0,
    French,
    Arabic,
    Portuguese,
    Polish
};

class I18n : public QObject {
    Q_OBJECT

public:
    static I18n &instance();

    AppLanguage language() const { return m_language; }
    QString languageCode() const;
    QLocale locale() const;
    bool isRtl() const;

    static QStringList languageCodes();
    static QString nativeLanguageName(AppLanguage language);
    static AppLanguage fromCode(const QString &code);
    static QString toCode(AppLanguage language);

    void apply(QCoreApplication *app, AppLanguage language);
    void setLanguage(AppLanguage language);

    static QString t(const char *source)
    {
        return QCoreApplication::translate("LaptopCheck", source);
    }
    static QString t(const char *source, const QString &a1)
    {
        return t(source).arg(a1);
    }
    static QString t(const char *source, const QString &a1, const QString &a2)
    {
        return t(source).arg(a1, a2);
    }
    static QString t(const char *source, const QString &a1, const QString &a2, const QString &a3)
    {
        return t(source).arg(a1, a2, a3);
    }
    static QString t(const char *source, int n)
    {
        return t(source).arg(n);
    }
    static QString formatScanTimestamp(const QDateTime &when);

signals:
    void languageChanged(AppLanguage language);

private:
    I18n();
    bool loadTranslator(AppLanguage language);

    AppLanguage m_language = AppLanguage::English;
    QTranslator m_translator;
    QCoreApplication *m_app = nullptr;
};

} // namespace lc
