#include "UI/MainWindow.h"

#include "UI/pages/ComponentsPage.h"
#include "UI/pages/HardwareInfoPage.h"
#include "UI/pages/HistoryPage.h"
#include "UI/pages/HomePage.h"
#include "UI/pages/ManualPage.h"
#include "UI/pages/ReportPage.h"
#include "UI/pages/SectionsPage.h"
#include "UI/pages/SettingsPage.h"
#include "UI/pages/WelcomePage.h"
#include "UI/pages/WizardPage.h"
#include "DiagnosticEngine/DeviceProfile.h"
#include "i18n/I18n.h"

#include <QCloseEvent>
#include <QDateTime>
#include <QGraphicsOpacityEffect>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPropertyAnimation>
#include <QScreen>
#include <QStackedWidget>

namespace lc {

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("LaptopCheck"));
    resize(1280, 820);
    setMinimumSize(1100, 700);
    if (QScreen *screen = QGuiApplication::primaryScreen()) {
        const QRect available = screen->availableGeometry();
        const QSize size(qMin(1280, available.width() - 40), qMin(820, available.height() - 40));
        resize(size);
        move(available.center() - QPoint(size.width() / 2, size.height() / 2));
    }

    m_root = new QStackedWidget;
    setCentralWidget(m_root);

    m_welcome = new WelcomePage;
    auto *shell = new QWidget;
    auto *shellLayout = new QHBoxLayout(shell);
    shellLayout->setContentsMargins(0, 0, 0, 0);
    shellLayout->setSpacing(0);
    m_sidebar = new AppSidebar;
    m_stack = new QStackedWidget;
    shellLayout->addWidget(m_sidebar);
    shellLayout->addWidget(m_stack, 1);

    m_home = new HomePage(&m_engine, &m_history);
    m_sections = new SectionsPage(&m_engine);
    m_wizard = new WizardPage(&m_engine);
    m_info = new HardwareInfoPage(&m_engine);
    m_historyPage = new HistoryPage(&m_history);
    m_settingsPage = new SettingsPage(&m_settings);
    m_report = new ReportPage(&m_engine, &m_settings);
    m_manual = new ManualPage(&m_engine);
    m_components = new ComponentsPage(&m_engine);

    m_root->addWidget(m_welcome);
    m_root->addWidget(shell);

    m_stack->addWidget(m_home);
    m_stack->addWidget(m_sections);
    m_stack->addWidget(m_wizard);
    m_stack->addWidget(m_info);
    m_stack->addWidget(m_historyPage);
    m_stack->addWidget(m_settingsPage);
    m_stack->addWidget(m_report);
    m_stack->addWidget(m_manual);
    m_stack->addWidget(m_components);

    connect(m_welcome, &WelcomePage::deviceTypeChosen, this, [this](DeviceType type) {
        m_settings.setDeviceType(type);
        applyDeviceType(type);
        showPage(m_home);
        m_engine.refreshHardwareAsync();
    });

    connect(m_sidebar, &AppSidebar::navigate, this, &MainWindow::handleSidebar);

    connect(m_home, &HomePage::startCheckRequested, this, [this]() {
        startAutomaticDiagnostics();
    });
    connect(m_home, &HomePage::componentsRequested, this, [this]() {
        m_components->start();
        showPage(m_components);
    });

    connect(m_sections, &SectionsPage::backRequested, this, [this]() {
        m_engine.cancelScan();
        showPage(m_home);
    });
    connect(m_sections, &SectionsPage::moduleRequested, this, [this](const QString &id) {
        m_wizard->startModule(id);
        showPage(m_wizard);
    });
    connect(m_sections, &SectionsPage::manualRequested, this, [this](const QString &id) {
        m_manual->start(id);
        showPage(m_manual);
    });
    connect(m_sections, &SectionsPage::reportRequested, this, [this]() {
        m_report->refresh();
        showPage(m_report);
    });
    connect(m_sections, &SectionsPage::retryRequested, this, [this](const QString &id) {
        m_engine.rerunModule(id);
        m_sections->setScanActive(true);
        m_sections->refresh();
    });
    connect(m_sections, &SectionsPage::cancelRequested, this, [this]() {
        m_engine.cancelScan();
    });

    connect(&m_engine, &DiagnosticEngine::progressChanged, this, [this](int current, int total, const QString &message) {
        m_sections->setProgress(current, total, message);
    });
    connect(&m_engine, &DiagnosticEngine::moduleFinished, this, [this](const DiagnosticResult &) {
        m_sections->refresh();
        m_home->refresh();
    });
    connect(&m_engine, &DiagnosticEngine::hardwareReady, this, [this](const HardwareSnapshot &) {
        m_info->refreshFromSession();
        m_components->refreshFromSession();
        m_sections->refresh();
        m_home->refresh();
        refreshProfileWarning();
    });
    connect(&m_settings, &AppSettings::changed, this, [this]() {
        applyDeviceType(m_settings.deviceType());
        m_sections->refresh();
        m_home->refresh();
        refreshProfileWarning();
    });
    connect(&m_engine, &DiagnosticEngine::scanFinished, this, [this](bool cancelled) {
        m_sections->setScanActive(false);
        m_sections->refresh();
        m_home->refresh();
        if (cancelled || !m_engine.lastScanWasFull()) {
            return;
        }
        const QString scanKey = m_engine.session().startedAt().toString(Qt::ISODate);
        m_history.addCompletedScan(QDateTime::currentDateTime(), scanKey);
        m_manual->start(QString());
        showPage(m_manual);
    });
    connect(&m_engine, &DiagnosticEngine::scanFailed, this, [this](const QString &error) {
        m_sections->setScanActive(false);
        m_sections->refresh();
        QMessageBox::warning(this,
                             QStringLiteral("LaptopCheck"),
                             I18n::t("Automatic diagnostics could not be completed.\n%1", error));
    });

    connect(m_wizard, &WizardPage::backToSectionsRequested, this, [this]() {
        m_sections->refresh();
        showPage(m_sections);
    });
    connect(m_wizard, &WizardPage::nextModuleRequested, this, [this](const QString &id) {
        m_wizard->startModule(id);
        showPage(m_wizard);
    });
    connect(m_wizard, &WizardPage::reportRequested, this, [this]() {
        m_report->refresh();
        showPage(m_report);
    });

    connect(m_components, &ComponentsPage::backRequested, this, [this]() { showPage(m_home); });
    connect(m_info, &HardwareInfoPage::backRequested, this, [this]() { showPage(m_home); });
    connect(m_info, &HardwareInfoPage::runScanRequested, this, [this]() { startAutomaticDiagnostics(); });
    connect(m_historyPage, &HistoryPage::backRequested, this, [this]() { showPage(m_home); });
    connect(m_historyPage, &HistoryPage::newScanRequested, this, [this]() { startAutomaticDiagnostics(); });
    connect(m_historyPage, &HistoryPage::openReportRequested, this, [this](const QString &) {
        m_report->refresh();
        showPage(m_report);
    });
    connect(m_settingsPage, &SettingsPage::backRequested, this, [this]() { showPage(m_home); });
    connect(m_report, &ReportPage::backRequested, this, [this]() {
        m_sections->refresh();
        showPage(m_sections);
    });
    connect(m_report, &ReportPage::sectionsRequested, this, [this]() {
        m_sections->refresh();
        showPage(m_sections);
    });
    connect(m_report, &ReportPage::rescanRequested, this, [this]() {
        startAutomaticDiagnostics();
    });
    connect(m_manual, &ManualPage::backRequested, this, [this]() {
        m_sections->refresh();
        showPage(m_sections);
    });
    connect(m_manual, &ManualPage::reportRequested, this, [this]() {
        m_engine.reassess();
        m_report->refresh();
        showPage(m_report);
    });

    if (m_settings.hasDeviceType()) {
        applyDeviceType(m_settings.deviceType());
        showPage(m_home);
        m_engine.refreshHardwareAsync();
    } else {
        showPage(m_welcome);
    }
}

void MainWindow::handleSidebar(AppNav nav)
{
    switch (nav) {
    case AppNav::Overview:
        m_home->refresh();
        showPage(m_home);
        break;
    case AppNav::Scan:
        m_sections->refresh();
        showPage(m_sections);
        break;
    case AppNav::Specs:
        m_info->refreshFromSession();
        if (!m_engine.session().hardware().collected && !m_engine.isScanRunning()) {
            m_engine.refreshHardwareAsync();
        }
        showPage(m_info);
        break;
    case AppNav::Components:
        m_components->start();
        showPage(m_components);
        break;
    case AppNav::History:
        m_historyPage->refresh();
        showPage(m_historyPage);
        break;
    case AppNav::Settings:
        showPage(m_settingsPage);
        break;
    }
}

AppNav MainWindow::navForPage(QWidget *page) const
{
    if (page == m_home) {
        return AppNav::Overview;
    }
    if (page == m_info) {
        return AppNav::Specs;
    }
    if (page == m_components) {
        return AppNav::Components;
    }
    if (page == m_historyPage) {
        return AppNav::History;
    }
    if (page == m_settingsPage) {
        return AppNav::Settings;
    }
    return AppNav::Scan;
}

void MainWindow::applyDeviceType(DeviceType type)
{
    m_engine.setDeviceType(type);
    m_home->setDeviceType(type);
    m_historyPage->setDeviceType(type);
}

void MainWindow::refreshProfileWarning()
{
    m_home->setProfileWarning(DeviceProfile::mismatchWarning(m_engine.deviceType(),
                                                             m_engine.session().hardware()));
}

void MainWindow::startAutomaticDiagnostics()
{
    m_engine.startAutomaticScan();
    m_sections->setScanActive(true);
    m_sections->refresh();
    showPage(m_sections);
}

void MainWindow::showPage(QWidget *page)
{
    if (page == m_welcome) {
        m_root->setCurrentWidget(m_welcome);
        fadeIn(page);
        return;
    }
    m_root->setCurrentIndex(1);
    m_stack->setCurrentWidget(page);
    m_sidebar->setActive(navForPage(page));
    fadeIn(page);
}

void MainWindow::fadeIn(QWidget *page)
{
    if (!m_settings.animationsEnabled() || page == nullptr) {
        return;
    }

    auto *effect = new QGraphicsOpacityEffect(page);
    page->setGraphicsEffect(effect);
    auto *animation = new QPropertyAnimation(effect, "opacity", page);
    animation->setDuration(180);
    animation->setStartValue(0.0);
    animation->setEndValue(1.0);
    connect(animation, &QPropertyAnimation::finished, page, [page]() {
        page->setGraphicsEffect(nullptr);
    });
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (!m_settings.confirmExit()) {
        event->accept();
        return;
    }

    const auto answer = QMessageBox::question(this,
                                              QStringLiteral("LaptopCheck"),
                                              I18n::t("Close LaptopCheck? An unsaved PDF report will not be written automatically."));
    if (answer == QMessageBox::Yes) {
        event->accept();
    } else {
        event->ignore();
    }
}

} // namespace lc
