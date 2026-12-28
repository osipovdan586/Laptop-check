#pragma once

#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVector>
#include <QMap>

namespace lc {

class WmiClient {
public:
    WmiClient();
    ~WmiClient();

    WmiClient(const WmiClient &) = delete;
    WmiClient &operator=(const WmiClient &) = delete;

    bool isReady() const { return m_ready; }
    QString lastError() const { return m_lastError; }

    QVector<QMap<QString, QVariant>> query(const QString &wql,
                                           const QString &nameSpace = QStringLiteral("ROOT\\CIMV2"));

private:
    bool initialize();
    void shutdown();

    bool m_ready = false;
    bool m_comInitialized = false;
    QString m_lastError;
    void *m_locator = nullptr;
};

} // namespace lc
