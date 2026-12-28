#include "HardwareTier/HardwareTierUpdater.h"

#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

#include "i18n/I18n.h"

namespace lc {

HardwareTierUpdater::HardwareTierUpdater(QObject *parent)
    : QObject(parent)
    , m_nam(new QNetworkAccessManager(this))
{
}

HardwareTierCatalog HardwareTierUpdater::loadBest(QString *warning) const
{
    HardwareTierCatalog bundled;
    QString bundledError;
    bundled.loadBundled(&bundledError);

    HardwareTierCatalog cache;
    QString cacheError;
    const bool cacheOk = cache.loadFromFile(HardwareTierCatalog::cachePath(), &cacheError);

    HardwareTierCatalog chosen;
    if (cacheOk && cache.isValid() && bundled.isValid() && cache.asOf() >= bundled.asOf()) {
        chosen = cache;
    } else if (cacheOk && cache.isValid() && !bundled.isValid()) {
        chosen = cache;
    } else if (bundled.isValid()) {
        chosen = bundled;
        if (cacheOk && cache.asOf() < bundled.asOf() && warning) {
            *warning = I18n::t("Cache is older than the bundled catalog; using the bundled catalog.");
        }
    } else if (cacheOk) {
        chosen = cache;
    }

    if (!chosen.isValid() && warning) {
        *warning = bundledError.isEmpty() ? cacheError : bundledError;
    }
    return chosen;
}

void HardwareTierUpdater::refresh(const HardwareTierCatalog &current)
{
    const QString url = current.updateUrl().trimmed();
    if (url.isEmpty()) {
        HardwareTierCatalog bundled;
        QString error;
        if (bundled.loadBundled(&error)) {
            emit finished(true,
                          I18n::t("No remote update URL configured. Using bundled catalog from %1.")
                              .arg(bundled.asOf().toString(QStringLiteral("dd.MM.yyyy"))));
        } else {
            emit finished(false, I18n::t("No update URL and could not load bundled catalog: %1").arg(error));
        }
        return;
    }

    QNetworkRequest request{QUrl(url)};
    request.setTransferTimeout(8000);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("LaptopCheck/0.1"));
    QNetworkReply *reply = m_nam->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit finished(false,
                          I18n::t("No network or source unavailable (%1). Keeping the last saved database.")
                              .arg(reply->errorString()));
            return;
        }
        const QByteArray body = reply->readAll();
        HardwareTierCatalog incoming;
        QString error;
        if (!incoming.loadFromJson(body, &error)) {
            emit finished(false, I18n::t("Source responded but catalog is invalid: %1").arg(error));
            return;
        }
        QFile file(HardwareTierCatalog::cachePath());
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            emit finished(false, I18n::t("Could not save the updated catalog to disk."));
            return;
        }
        file.write(body);
        emit finished(true,
                      I18n::t("Catalog updated. As of: %1.")
                          .arg(incoming.asOf().toString(QStringLiteral("dd.MM.yyyy"))));
    });
}

} // namespace lc