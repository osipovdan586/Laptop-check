#include "DiagnosticEngine/DiagnosticEngine.h"
#include "DiagnosticEngine/DeviceProfile.h"
#include "HardwareComparison/HardwareComparison.h"
#include "HealthAnalyzer/HealthAnalyzer.h"
#include "ManualDiagnostics/ManualDiagnostics.h"

#include <QDateTime>
#include <QMetaObject>
#include <QThread>
#include <exception>
#include "i18n/I18n.h"

namespace lc {

DiagnosticEngine::DiagnosticEngine(QObject *parent)
    : QObject(parent)
{
}

DiagnosticEngine::~DiagnosticEngine()
{
    cancelScan();
    if (m_thread) {
        m_thread->wait(8000);
    }
}

HardwareSnapshot DiagnosticEngine::refreshHardware()
{
    HardwareSnapshot snapshot = m_hardwareInfo.collectSystem();
    snapshot.displays = HardwareInfo::collectDisplays();
    m_session.setHardware(snapshot);
    return snapshot;
}

void DiagnosticEngine::refreshHardwareAsync()
{
    startWorker({}, false);
}

DiagnosticSnapshot DiagnosticEngine::collect(const QString &moduleId)
{
    IDiagnosticModule *module = m_registry.find(moduleId);
    if (module == nullptr) {
        DiagnosticSnapshot snapshot;
        snapshot.automaticAttempted = true;
        snapshot.automaticSucceeded = false;
        snapshot.automaticMessage = I18n::t("Unknown verification section.");
        return snapshot;
    }

    HardwareSnapshot hardware = m_session.hardware();
    if (!hardware.collected) {
        hardware = refreshHardware();
    }
    return module->collectFromHardware(hardware);
}

DiagnosticResult DiagnosticEngine::analyze(const QString &moduleId, const DiagnosticSnapshot &snapshot)
{
    IDiagnosticModule *module = m_registry.find(moduleId);
    DiagnosticResult result;
    if (module == nullptr) {
        result.moduleId = moduleId;
        result.status = HealthStatus::Error;
        result.headline = I18n::t("Section not found");
        return result;
    }

    result = module->analyze(snapshot);
    m_session.storeResult(result);
    if (!snapshot.userNotes.trimmed().isEmpty()) {
        m_session.addUserNote(QStringLiteral("%1: %2").arg(module->title(), snapshot.userNotes.trimmed()));
    }
    return result;
}

QString DiagnosticEngine::nextModuleId(const QString &currentId) const
{
    const QStringList ids = m_registry.ids();
    const int index = ids.indexOf(currentId);
    if (index < 0 || index + 1 >= ids.size()) {
        return {};
    }
    return ids.at(index + 1);
}

QStringList DiagnosticEngine::automaticModuleIds() const
{
    return automaticModuleIds(m_session.hardware());
}

QStringList DiagnosticEngine::automaticModuleIds(const HardwareSnapshot &hardware) const
{
    QStringList ids;
    for (const auto &module : m_registry.modules()) {
        if (module->checkKind() != CheckKind::Automatic
            || !module->supportsAutomaticCollection()
            || module->isDemonstration()) {
            continue;
        }
        if (!DeviceProfile::includeAutomatic(m_deviceType, module->id(), hardware)) {
            continue;
        }
        ids << module->id();
    }
    return ids;
}

bool DiagnosticEngine::moduleVisible(const QString &moduleId) const
{
    return DeviceProfile::includeAutomatic(m_deviceType, moduleId, m_session.hardware());
}

QVector<ManualTest> DiagnosticEngine::visibleManualTests() const
{
    QVector<ManualTest> tests;
    for (const ManualTest &test : ManualDiagnostics::allTests()) {
        if (DeviceProfile::includeManual(m_deviceType, test.id, m_session.hardware())) {
            tests << test;
        }
    }
    return tests;
}

void DiagnosticEngine::reassess()
{
    m_session.setAssessment(HealthAnalyzer().analyze(m_session, m_registry.modules(),
                                                     m_deviceType, m_session.hardware()));
}

void DiagnosticEngine::startAutomaticScan(const ClaimedSpecs &claimed)
{
    if (m_running) {
        return;
    }
    m_session.reset();
    m_session.setDeviceType(m_deviceType);
    ManualDiagnostics::clearPersistedResults();
    m_session.setClaimedSpecs(claimed);
    startWorker(automaticModuleIds(), true);
}

void DiagnosticEngine::rerunModule(const QString &moduleId)
{
    if (m_running) {
        return;
    }
    IDiagnosticModule *module = m_registry.find(moduleId);
    if (module == nullptr || !module->supportsAutomaticCollection() || module->isDemonstration()) {
        return;
    }
    startWorker({moduleId}, false);
}

void DiagnosticEngine::cancelScan()
{
    m_cancelled.store(true);
}

void DiagnosticEngine::startWorker(const QStringList &moduleIds, bool fullScan)
{
    m_cancelled.store(false);
    m_running = true;
    m_fullScan = fullScan;
    emit scanStarted();
    emit progressChanged(0, qMax(1, moduleIds.size()), I18n::t("Collecting Windows information…"));

    auto *thread = QThread::create([this, moduleIds, fullScan]() {
        HardwareSnapshot hardware;
        try {
            hardware = HardwareInfo().collectSystem();
        } catch (const std::exception &error) {
            const QString message = QString::fromUtf8(error.what());
            QMetaObject::invokeMethod(this, [this, message]() {
                m_running = false;
                emit scanFailed(message);
            }, Qt::QueuedConnection);
            return;
        } catch (...) {
            QMetaObject::invokeMethod(this, [this]() {
                m_running = false;
                emit scanFailed(I18n::t("Unknown error while collecting Windows information."));
            }, Qt::QueuedConnection);
            return;
        }

        if (m_cancelled.load()) {
            QMetaObject::invokeMethod(this, [this, hardware]() {
                handleHardwareCollected(hardware);
                handleScanFinished(true);
            }, Qt::QueuedConnection);
            return;
        }

        QMetaObject::invokeMethod(this, [this, hardware]() {
            handleHardwareCollected(hardware);
        }, Qt::QueuedConnection);

        QStringList ids = moduleIds;
        if (fullScan) {
            ids = automaticModuleIds(hardware);
        }

        int index = 0;
        for (const QString &id : ids) {
            if (m_cancelled.load()) {
                break;
            }
            IDiagnosticModule *module = m_registry.find(id);
            ++index;
            const QString title = module ? module->title() : id;
            QMetaObject::invokeMethod(this, [this, index, total = ids.size(), title]() {
                emit progressChanged(index, total, title);
            }, Qt::QueuedConnection);

            DiagnosticResult result;
            try {
                if (module == nullptr) {
                    result = errorResult(id, I18n::t("Module not found."));
                } else {
                    const DiagnosticSnapshot snapshot = module->collectFromHardware(hardware);
                    result = module->analyze(snapshot);
                }
            } catch (const std::exception &error) {
                result = errorResult(id, QString::fromUtf8(error.what()));
            } catch (...) {
                result = errorResult(id, I18n::t("Technical error during section analysis."));
            }

            QMetaObject::invokeMethod(this, [this, result]() {
                handleModuleFinished(result);
            }, Qt::QueuedConnection);
        }

        const bool cancelled = m_cancelled.load();
        QMetaObject::invokeMethod(this, [this, cancelled]() {
            handleScanFinished(cancelled);
        }, Qt::QueuedConnection);
    });
    m_thread = thread;
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
}

void DiagnosticEngine::handleHardwareCollected(const HardwareSnapshot &incoming)
{
    HardwareSnapshot hardware = incoming;
    hardware.displays = HardwareInfo::collectDisplays();
    m_session.setHardware(hardware);
    emit hardwareReady(hardware);
}

void DiagnosticEngine::handleModuleFinished(const DiagnosticResult &result)
{
    m_session.storeResult(result);
    emit moduleFinished(result);
}

void DiagnosticEngine::handleScanFinished(bool cancelled)
{
    m_running = false;
    if (!cancelled) {
        const ComparisonReport comparison = HardwareComparison().compare(m_session.claimedSpecs(),
                                                                         m_session.hardware());
        m_session.setComparison(comparison);
        m_session.setAssessment(HealthAnalyzer().analyze(m_session, m_registry.modules()));
    }
    emit scanFinished(cancelled);
}

DiagnosticResult DiagnosticEngine::errorResult(const QString &moduleId, const QString &message) const
{
    DiagnosticResult result;
    IDiagnosticModule *module = m_registry.find(moduleId);
    result.moduleId = moduleId;
    result.moduleTitle = module ? module->title() : moduleId;
    result.status = HealthStatus::Error;
    result.headline = I18n::t("Check error");
    result.summary = message;
    result.completedAt = QDateTime::currentDateTime();
    result.findings << message;
    return result;
}

} // namespace lc
