#pragma once

#include "core/Types.h"

#include <QDate>
#include <QDateTime>
#include <QHash>
#include <QString>
#include <QVector>
#include <optional>

namespace lc {

enum class MarketTier {
    S,
    A,
    B,
    C,
    D,
    E,
    F,
    Unrated
};

enum class ComponentKind {
    Cpu,
    Gpu,
    Ram,
    Storage,
    Display,
    Other
};

struct ComponentRating {
    QString id;
    ComponentKind kind = ComponentKind::Other;
    QString kindTitle;
    QString title;
    QString model;
    QString manufacturer;
    QStringList facts;
    MarketTier tier = MarketTier::Unrated;
    QString tierTitle;
    QString explanation;
    QString relativePerformance;
    QString tasks;
    QString relevance2026;
    QString evidence;
    QString matchSource;
    bool identified = false;
    bool ratingApplicable = false;
};

struct HardwareTierReport {
    QVector<ComponentRating> ratings;
    QDate catalogDate;
    QString catalogSource;
    QString catalogOrigin;
    bool catalogStale = false;
    QString staleWarning;
    QDateTime loadedAt;
};

QString marketTierLabel(MarketTier tier);
QString marketTierTitle(MarketTier tier);
QString marketTierColor(MarketTier tier);
QString componentKindTitle(ComponentKind kind);
MarketTier marketTierFromString(const QString &value);

class HardwareTierCatalog {
public:
    bool loadFromJson(const QByteArray &json, QString *error = nullptr);
    bool loadBundled(QString *error = nullptr);
    bool loadFromFile(const QString &path, QString *error = nullptr);
    static QString cachePath();

    bool isValid() const { return m_valid; }
    QDate asOf() const { return m_asOf; }
    QString source() const { return m_source; }
    QString updateUrl() const { return m_updateUrl; }
    int staleAfterDays() const { return m_staleAfterDays; }
    QString origin() const { return m_origin; }
    void setOrigin(const QString &origin) { m_origin = origin; }

    std::optional<MarketTier> lookup(ComponentKind kind, const QString &normalizedKey) const;

private:
    bool m_valid = false;
    QDate m_asOf;
    QString m_source;
    QString m_updateUrl;
    QString m_origin;
    int m_staleAfterDays = 180;
    QHash<QString, MarketTier> m_aliases;
};

class HardwareTierAnalyzer {
public:
    explicit HardwareTierAnalyzer(HardwareTierCatalog catalog = {});

    HardwareTierReport analyze(const HardwareSnapshot &hardware) const;
    ComponentRating rateCpu(const QString &name, int cores, int threads) const;
    ComponentRating rateGpu(const GpuAdapterSnapshot &gpu) const;
    ComponentRating rateRam(quint64 bytes, const QString &type, quint32 speedMhz) const;
    ComponentRating rateStorage(const DiskSnapshot &disk) const;
    ComponentRating rateDisplay(const DisplaySnapshot &display) const;

    static QString normalizeName(const QString &value);
    static QString cpuIdentityKey(const QString &name);
    static QString gpuIdentityKey(const QString &name);
    static QString ramTypeKey(const QString &type);
    static bool gpuLooksMobile(const QString &name);
    static bool gpuLooksDesktop(const QString &name);

private:
    ComponentRating unrated(ComponentKind kind, const QString &title, const QString &why) const;
    ComponentRating finish(ComponentRating rating, MarketTier tier, const QString &matchSource) const;
    MarketTier applyAlias(ComponentKind kind, const QString &key, MarketTier fallback) const;

    HardwareTierCatalog m_catalog;
};

} // namespace lc
