#include "DiagnosticEngine/DiagnosticEngine.h"
#include "Settings/AppSettings.h"
#include "UI/MainWindow.h"
#include "UI/Theme.h"
#include "core/Types.h"
#include "i18n/I18n.h"

#include <QApplication>
#include <QEventLoop>
#include <QFile>
#include <QTextStream>
#include <QTimer>

namespace {

QString optionalUInt(const std::optional<quint32> &value)
{
    return value ? QString::number(*value) : QStringLiteral("no");
}

int runAuditDump(int argc, char *argv[], const QString &path)
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("LaptopCheck"));
    app.setOrganizationName(QStringLiteral("LaptopCheck"));

    lc::DiagnosticEngine engine;
    QEventLoop loop;
    QString error;
    bool cancelled = true;
    QObject::connect(&engine, &lc::DiagnosticEngine::scanFinished, &loop, [&](bool wasCancelled) {
        cancelled = wasCancelled;
        loop.quit();
    });
    QObject::connect(&engine, &lc::DiagnosticEngine::scanFailed, &loop, [&](const QString &message) {
        error = message;
        loop.quit();
    });
    QTimer::singleShot(180000, &loop, [&]() {
        error = QStringLiteral("scan timeout 180s");
        engine.cancelScan();
        loop.quit();
    });
    engine.startAutomaticScan();
    loop.exec();

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        return 2;
    }
    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    const lc::DiagnosticSession &session = engine.session();
    const lc::HardwareSnapshot &hw = session.hardware();
    const lc::OverallAssessment assessment = session.assessment();

    out << "LaptopCheck audit dump\n";
    out << "time=" << QDateTime::currentDateTime().toString(QStringLiteral("dd.MM.yyyy HH:mm:ss")) << "\n";
    if (!error.isEmpty()) {
        out << "error=" << error << "\n";
    }
    out << "cancelled=" << (cancelled ? "yes" : "no") << "\n";
    out << "verdict=" << lc::overallVerdictLabel(assessment.verdict)
        << " score=" << assessment.score
        << " coverage=" << assessment.coveragePercent << "%\n";
    out << "auto=" << assessment.automaticChecked << "/" << assessment.automaticTotal << "\n";
    out << "headline=" << assessment.headline << "\n";
    out << "summary=" << assessment.summary << "\n";
    for (const QString &reason : assessment.verdictReasons) {
        out << "reason=" << reason << "\n";
    }
    for (const lc::ScoreFactor &item : assessment.scoreBreakdown) {
        out << "factor=" << item.component << " | " << item.reason
            << " | points=" << item.points
            << " | evidence=" << lc::scoreEvidenceLabel(item.evidence)
            << " | " << item.influence << "\n";
    }
    out << "\n";

    out << "[hardware]\n";
    out << "model=" << hw.manufacturer << " " << hw.model << "\n";
    out << "cpu=" << hw.cpuName << " cores=" << hw.cpuCores
        << " threads=" << hw.cpuLogicalProcessors
        << " status=" << hw.cpuStatus << "\n";
    out << "ramBytes=" << hw.ramBytes << "\n";
    out << "os=" << hw.osName << " " << hw.osVersion << "\n";
    for (const lc::GpuAdapterSnapshot &gpu : hw.gpus) {
        out << "gpu=" << gpu.name << " driver=" << gpu.driver
            << " dedicated=" << gpu.dedicatedVideoMemory
            << " dxgi=" << (gpu.fromDxgi ? "yes" : "no")
            << " status=" << gpu.status << "\n";
    }
    for (const lc::DiskSnapshot &disk : hw.disks) {
        out << "disk=" << disk.model << " size=" << disk.sizeBytes
            << " kind=" << disk.mediaKind << " bus=" << disk.busType
            << " health=" << disk.healthText
            << " healthSource=" << disk.healthSource
            << " predict=" << (disk.predictFailure
                                   ? (*disk.predictFailure ? "yes" : "no")
                                   : "unavailable")
            << " nvmeUsed=" << optionalUInt(disk.nvmePercentageUsed)
            << " nvmeSpare=" << optionalUInt(disk.nvmeAvailableSpare)
            << " nvmeWarn=" << optionalUInt(disk.nvmeCriticalWarning)
            << " nvmeUnsafe=" << (disk.nvmeUnsafeShutdowns ? QString::number(*disk.nvmeUnsafeShutdowns) : QStringLiteral("no"))
            << " nvmeMedia=" << (disk.nvmeMediaErrors ? QString::number(*disk.nvmeMediaErrors) : QStringLiteral("no"))
            << " nvmePoh=" << (disk.nvmePowerOnHours ? QString::number(*disk.nvmePowerOnHours) : QStringLiteral("no"))
            << " smartSource=" << disk.smartSource << "\n";
    }
    out << "batteryPresent=" << (hw.battery.present ? "yes" : "no") << "\n";
    out << "batteryCharge=" << (hw.battery.chargePercent ? QString::number(*hw.battery.chargePercent) : QStringLiteral("no")) << "\n";
    out << "chargeLimit=" << (hw.battery.chargeLimitPercent ? QString::number(*hw.battery.chargeLimitPercent) : QStringLiteral("no"))
        << " trust=" << lc::chargeLimitTrustLabel(hw.battery.chargeLimitTrust)
        << " source=" << hw.battery.chargeLimitSource << "\n";
    out << "design=" << optionalUInt(hw.battery.designCapacityMWh)
        << " source=" << hw.battery.designCapacitySource << "\n";
    out << "full=" << optionalUInt(hw.battery.fullChargeCapacityMWh)
        << " source=" << hw.battery.fullChargeCapacitySource << "\n";
    out << "powercfgDesign=" << optionalUInt(hw.battery.powercfgDesignCapacityMWh) << "\n";
    out << "powercfgFull=" << optionalUInt(hw.battery.powercfgFullChargeCapacityMWh) << "\n";
    out << "wear=" << (hw.battery.wearPercent ? QString::number(*hw.battery.wearPercent, 'f', 1) : QStringLiteral("no"))
        << " health=" << lc::batteryHealthCode(hw.battery.healthStatus) << "\n";
    if (hw.battery.designCapacityMWh && hw.battery.fullChargeCapacityMWh && *hw.battery.designCapacityMWh > 0) {
        out << "formula=(1 - " << *hw.battery.fullChargeCapacityMWh << " / "
            << *hw.battery.designCapacityMWh << ") * 100\n";
    }
    out << "cycles=" << (hw.battery.cycleCount ? QString::number(*hw.battery.cycleCount) : QStringLiteral("unavailable")) << "\n";
    out << "pnpErrors=" << hw.pnpErrors.size()
        << " unexpectedShutdowns=" << hw.unexpectedShutdowns << "\n\n";

    out << "[modules]\n";
    for (const auto &module : engine.registry().modules()) {
        const auto result = session.result(module->id());
        out << "---- " << module->id() << " / " << module->title() << " ----\n";
        if (!result) {
            out << "status=NotChecked reason=not run, not treated as healthy\n";
            continue;
        }
        out << "status=" << lc::healthStatusLabel(result->status) << "\n";
        out << "headline=" << result->headline << "\n";
        out << "summary=" << result->summary << "\n";
        out << "collection=" << (result->collectionAttempted ? "attempted" : "no")
            << " succeeded=" << (result->collectionSucceeded ? "yes" : "no") << "\n";
        out << "time=" << result->completedAt.toString(QStringLiteral("dd.MM.yyyy HH:mm:ss")) << "\n";
        out << "method=" << result->analysisMethod << "\n";
        out << "reason=" << result->statusReason << "\n";
        for (const lc::Metric &item : result->metrics) {
            out << "  metric " << item.key << " | " << item.label << " = " << item.value;
            if (!item.unit.isEmpty()) {
                out << " " << item.unit;
            }
            out << " | source=" << (item.source.isEmpty() ? QStringLiteral("unspecified") : item.source)
                << " | got=" << (item.available ? "yes" : "no") << "\n";
        }
    }
    return error.isEmpty() && !cancelled ? 0 : 1;
}

} // namespace

int main(int argc, char *argv[])
{
    if (argc >= 3 && QString::fromLocal8Bit(argv[1]) == QStringLiteral("--audit-dump")) {
        return runAuditDump(argc, argv, QString::fromLocal8Bit(argv[2]));
    }

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("LaptopCheck"));
    app.setOrganizationName(QStringLiteral("LaptopCheck"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));

    lc::Theme::applyApplicationFont();
    app.setStyleSheet(lc::Theme::styleSheet());

    lc::AppSettings settings;
    lc::I18n::instance().apply(&app, settings.language());

    lc::MainWindow *mainWindow = new lc::MainWindow;
    mainWindow->show();

    QObject::connect(&lc::I18n::instance(), &lc::I18n::languageChanged, &app, [&app, &mainWindow](lc::AppLanguage) {
        QTimer::singleShot(0, &app, [&app, &mainWindow]() {
            if (mainWindow != nullptr) {
                mainWindow->hide();
                mainWindow->deleteLater();
            }
            mainWindow = new lc::MainWindow;
            mainWindow->show();
        });
    });

    return app.exec();
}
