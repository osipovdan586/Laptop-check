#include "TestHistory/TestHistory.h"

#include <algorithm>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QUuid>

namespace lc {

TestHistory::TestHistory(QObject *parent)
    : QObject(parent)
{
    load();
}

QString TestHistory::storagePath() const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + QStringLiteral("/history.json");
}

void TestHistory::addCompletedScan(const QDateTime &finishedAt, const QString &scanKey)
{
    if (!scanKey.isEmpty() && scanKey == m_lastScanKey) {
        return;
    }
    HistoryEntry stored;
    stored.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    stored.timestamp = finishedAt.isValid() ? finishedAt : QDateTime::currentDateTime();
    stored.completed = true;
    m_lastScanKey = scanKey;
    m_entries.prepend(stored);
    save();
    emit changed();
}

void TestHistory::load()
{
    m_entries.clear();
    QFile file(storagePath());
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }

    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    const QJsonArray array = document.array();
    for (const QJsonValue &value : array) {
        const QJsonObject object = value.toObject();
        HistoryEntry entry;
        entry.id = object.value(QStringLiteral("id")).toString();
        entry.timestamp = QDateTime::fromString(object.value(QStringLiteral("timestamp")).toString(), Qt::ISODate);
        if (object.contains(QStringLiteral("completed"))) {
            entry.completed = object.value(QStringLiteral("completed")).toBool();
        } else {
            entry.completed = true;
        }
        if (!entry.timestamp.isValid() || !entry.completed) {
            continue;
        }
        m_entries.push_back(entry);
    }
    std::sort(m_entries.begin(), m_entries.end(), [](const HistoryEntry &left, const HistoryEntry &right) {
        return left.timestamp > right.timestamp;
    });
}

void TestHistory::save() const
{
    QJsonArray array;
    for (const HistoryEntry &entry : m_entries) {
        QJsonObject object;
        object.insert(QStringLiteral("id"), entry.id);
        object.insert(QStringLiteral("timestamp"), entry.timestamp.toUTC().toString(Qt::ISODate));
        object.insert(QStringLiteral("completed"), entry.completed);
        array.append(object);
    }

    QFile file(storagePath());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return;
    }
    file.write(QJsonDocument(array).toJson(QJsonDocument::Indented));
}

} // namespace lc
