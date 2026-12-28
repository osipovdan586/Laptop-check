#pragma once

#include "HardwareTier/HardwareTier.h"

#include <QObject>

class QNetworkAccessManager;
class QNetworkReply;

namespace lc {

class HardwareTierUpdater : public QObject {
    Q_OBJECT

public:
    explicit HardwareTierUpdater(QObject *parent = nullptr);

    HardwareTierCatalog loadBest(QString *warning = nullptr) const;
    void refresh(const HardwareTierCatalog &current);

signals:
    void finished(bool ok, const QString &message);

private:
    QNetworkAccessManager *m_nam = nullptr;
};

} // namespace lc
