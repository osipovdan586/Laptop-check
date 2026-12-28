#include "HardwareTier/HardwareTier.h"

#include "i18n/I18n.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QStandardPaths>
#include <QDir>

namespace lc {

QString marketTierLabel(MarketTier tier)
{
    switch (tier) {
    case MarketTier::S:
        return QStringLiteral("S");
    case MarketTier::A:
        return QStringLiteral("A");
    case MarketTier::B:
        return QStringLiteral("B");
    case MarketTier::C:
        return QStringLiteral("C");
    case MarketTier::D:
        return QStringLiteral("D");
    case MarketTier::E:
        return QStringLiteral("E");
    case MarketTier::F:
        return QStringLiteral("F");
    case MarketTier::Unrated:
        return QStringLiteral("—");
    }
    return QStringLiteral("—");
}

QString marketTierTitle(MarketTier tier)
{
    switch (tier) {
    case MarketTier::S:
        return I18n::t("flagship");
    case MarketTier::A:
        return I18n::t("excellent");
    case MarketTier::B:
        return I18n::t("good");
    case MarketTier::C:
        return I18n::t("average");
    case MarketTier::D:
        return I18n::t("below average");
    case MarketTier::E:
        return I18n::t("weak");
    case MarketTier::F:
        return I18n::t("very weak");
    case MarketTier::Unrated:
        return I18n::t("could not determine");
    }
    return I18n::t("could not determine");
}

QString marketTierColor(MarketTier tier)
{
    switch (tier) {
    case MarketTier::S:
        return QStringLiteral("#E8B84A");
    case MarketTier::A:
        return QStringLiteral("#5EE0A8");
    case MarketTier::B:
        return QStringLiteral("#5B91FF");
    case MarketTier::C:
        return QStringLiteral("#9AA6B8");
    case MarketTier::D:
        return QStringLiteral("#F5C15A");
    case MarketTier::E:
        return QStringLiteral("#E89A5A");
    case MarketTier::F:
        return QStringLiteral("#FF7A90");
    case MarketTier::Unrated:
        return QStringLiteral("#93A0B3");
    }
    return QStringLiteral("#93A0B3");
}

QString componentKindTitle(ComponentKind kind)
{
    switch (kind) {
    case ComponentKind::Cpu:
        return I18n::t("CPU");
    case ComponentKind::Gpu:
        return I18n::t("GPU");
    case ComponentKind::Ram:
        return I18n::t("RAM");
    case ComponentKind::Storage:
        return I18n::t("Storage");
    case ComponentKind::Display:
        return I18n::t("Display");
    case ComponentKind::Other:
        return I18n::t("Component");
    }
    return I18n::t("Component");
}

MarketTier marketTierFromString(const QString &value)
{
    const QString t = value.trimmed().toUpper();
    if (t == QLatin1Char('S')) {
        return MarketTier::S;
    }
    if (t == QLatin1Char('A')) {
        return MarketTier::A;
    }
    if (t == QLatin1Char('B')) {
        return MarketTier::B;
    }
    if (t == QLatin1Char('C')) {
        return MarketTier::C;
    }
    if (t == QLatin1Char('D')) {
        return MarketTier::D;
    }
    if (t == QLatin1Char('E')) {
        return MarketTier::E;
    }
    if (t == QLatin1Char('F')) {
        return MarketTier::F;
    }
    return MarketTier::Unrated;
}

QString HardwareTierCatalog::cachePath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + QStringLiteral("/hardware_tiers.json");
}

bool HardwareTierCatalog::loadFromJson(const QByteArray &json, QString *error)
{
    m_valid = false;
    m_aliases.clear();
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        if (error) {
            *error = parseError.errorString();
        }
        return false;
    }
    const QJsonObject object = document.object();
    m_asOf = QDate::fromString(object.value(QStringLiteral("asOf")).toString(), Qt::ISODate);
    m_source = object.value(QStringLiteral("source")).toString();
    m_updateUrl = object.value(QStringLiteral("updateUrl")).toString();
    m_staleAfterDays = object.value(QStringLiteral("staleAfterDays")).toInt(180);
    if (!m_asOf.isValid()) {
        if (error) {
            *error = I18n::t("Catalog has no valid asOf date");
        }
        return false;
    }
    const QJsonObject aliases = object.value(QStringLiteral("aliases")).toObject();
    for (auto it = aliases.begin(); it != aliases.end(); ++it) {
        m_aliases.insert(it.key().toLower(), marketTierFromString(it.value().toString()));
    }
    m_valid = true;
    return true;
}

bool HardwareTierCatalog::loadBundled(QString *error)
{
    QFile file(QStringLiteral(":/hardware_tiers.json"));
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) {
            *error = I18n::t("Bundled catalog not found");
        }
        return false;
    }
    if (!loadFromJson(file.readAll(), error)) {
        return false;
    }
    m_origin = I18n::t("bundled catalog");
    return true;
}

bool HardwareTierCatalog::loadFromFile(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) {
            *error = I18n::t("Could not open %1", path);
        }
        return false;
    }
    if (!loadFromJson(file.readAll(), error)) {
        return false;
    }
    m_origin = I18n::t("local cache");
    return true;
}

std::optional<MarketTier> HardwareTierCatalog::lookup(ComponentKind kind, const QString &normalizedKey) const
{
    if (normalizedKey.isEmpty()) {
        return std::nullopt;
    }
    QString prefix;
    switch (kind) {
    case ComponentKind::Cpu:
        prefix = QStringLiteral("cpu:");
        break;
    case ComponentKind::Gpu:
        prefix = QStringLiteral("gpu:");
        break;
    case ComponentKind::Ram:
        prefix = QStringLiteral("ram:");
        break;
    case ComponentKind::Storage:
        prefix = QStringLiteral("storage:");
        break;
    case ComponentKind::Display:
        prefix = QStringLiteral("display:");
        break;
    case ComponentKind::Other:
        prefix = QStringLiteral("other:");
        break;
    }
    const auto it = m_aliases.constFind(prefix + normalizedKey);
    if (it == m_aliases.cend()) {
        return std::nullopt;
    }
    if (*it == MarketTier::Unrated) {
        return std::nullopt;
    }
    return *it;
}

} // namespace lc
