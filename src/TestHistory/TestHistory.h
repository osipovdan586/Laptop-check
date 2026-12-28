#pragma once

#include <QDateTime>
#include <QObject>
#include <QString>
#include <QVector>

namespace lc {

struct HistoryEntry {
    QString id;
    QDateTime timestamp;
    bool completed = true;
};

class TestHistory : public QObject {
    Q_OBJECT

public:
    explicit TestHistory(QObject *parent = nullptr);

    QVector<HistoryEntry> entries() const { return m_entries; }
    void addCompletedScan(const QDateTime &finishedAt, const QString &scanKey = {});
    void load();
    void save() const;
    QString storagePath() const;

signals:
    void changed();

private:
    QVector<HistoryEntry> m_entries;
    QString m_lastScanKey;
};

} // namespace lc
