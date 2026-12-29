#pragma once

#include "DiagnosticEngine/DiagnosticEngine.h"
#include "Settings/AppSettings.h"
#include "TestHistory/TestHistory.h"
#include "UI/widgets/AppSidebar.h"

#include <QMainWindow>

class QStackedWidget;

namespace lc {

class HomePage;
class SectionsPage;
class WizardPage;
class HardwareInfoPage;
class HistoryPage;
class SettingsPage;
class ReportPage;
class ManualPage;
class ComponentsPage;
class WelcomePage;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void showPage(QWidget *page);
    void fadeIn(QWidget *page);
    void startAutomaticDiagnostics();
    void applyDeviceType(DeviceType type);
    void refreshProfileWarning();
    void handleSidebar(AppNav nav);
    AppNav navForPage(QWidget *page) const;

    DiagnosticEngine m_engine;
    AppSettings m_settings;
    TestHistory m_history;

    QStackedWidget *m_root = nullptr;
    QStackedWidget *m_stack = nullptr;
    AppSidebar *m_sidebar = nullptr;
    HomePage *m_home = nullptr;
    SectionsPage *m_sections = nullptr;
    WizardPage *m_wizard = nullptr;
    HardwareInfoPage *m_info = nullptr;
    HistoryPage *m_historyPage = nullptr;
    SettingsPage *m_settingsPage = nullptr;
    ReportPage *m_report = nullptr;
    ManualPage *m_manual = nullptr;
    ComponentsPage *m_components = nullptr;
    WelcomePage *m_welcome = nullptr;
};

} // namespace lc
