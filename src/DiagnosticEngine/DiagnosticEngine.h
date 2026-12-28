#pragma once

#include "DiagnosticEngine/DiagnosticSession.h"
#include "DiagnosticEngine/ModuleRegistry.h"
#include "HardwareInfo/HardwareInfo.h"

#include <QObject>
#include <QPointer>
#include <QThread>
#include <atomic>

namespace lc {

class DiagnosticEngine : public QObject {
    Q_OBJECT

public:
    explicit DiagnosticEngine(QObject *parent = nullptr);
    ~DiagnosticEngine() override;

    ModuleRegistry &registry() { return m_registry; }
    const ModuleRegistry &registry() const { return m_registry; }
    DiagnosticSession &session() { return m_session; }
    const DiagnosticSession &session() const { return m_session; }

    HardwareSnapshot refreshHardware();
    void refreshHardwareAsync();
    DiagnosticSnapshot collect(const QString &moduleId);
    DiagnosticResult analyze(const QString &moduleId, const DiagnosticSnapshot &snapshot);
    QString nextModuleId(const QString &currentId) const;

    bool isScanRunning() const { return m_running; }
    bool lastScanWasFull() const { return m_fullScan; }
    DeviceType deviceType() const { return m_deviceType; }
    void setDeviceType(DeviceType type)
    {
        m_deviceType = type;
        m_session.setDeviceType(type);
    }
    bool moduleVisible(const QString &moduleId) const;
    QVector<ManualTest> visibleManualTests() const;
    void startAutomaticScan(const ClaimedSpecs &claimed = {});
    void rerunModule(const QString &moduleId);
    void cancelScan();
    void reassess();

signals:
    void scanStarted();
    void progressChanged(int current, int total, const QString &message);
    void moduleFinished(const DiagnosticResult &result);
    void hardwareReady(const HardwareSnapshot &hardware);
    void scanFinished(bool cancelled);
    void scanFailed(const QString &error);

private:
    void startWorker(const QStringList &moduleIds, bool fullScan);
    void handleHardwareCollected(const HardwareSnapshot &hardware);
    void handleModuleFinished(const DiagnosticResult &result);
    void handleScanFinished(bool cancelled);
    QStringList automaticModuleIds() const;
    QStringList automaticModuleIds(const HardwareSnapshot &hardware) const;
    DiagnosticResult errorResult(const QString &moduleId, const QString &message) const;

    ModuleRegistry m_registry;
    DiagnosticSession m_session;
    HardwareInfo m_hardwareInfo;
    std::atomic<bool> m_cancelled {false};
    bool m_running = false;
    bool m_fullScan = false;
    DeviceType m_deviceType = DeviceType::Unset;
    QPointer<QThread> m_thread;
};

} // namespace lc
