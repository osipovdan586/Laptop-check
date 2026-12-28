#pragma once

#include "DiagnosticEngine/DiagnosticEngine.h"
#include "core/Types.h"

#include <QWidget>

class QLabel;
class QPlainTextEdit;
class QPushButton;
class QStackedWidget;
class QVBoxLayout;
class QProgressBar;
class QComboBox;
class QLineEdit;

namespace lc {

class KeyboardWidget;
class TouchpadPad;
class DisplayTestWindow;
class StatusBadge;

class WizardPage : public QWidget {
    Q_OBJECT

public:
    explicit WizardPage(DiagnosticEngine *engine, QWidget *parent = nullptr);
    void startModule(const QString &moduleId);

signals:
    void backToSectionsRequested();
    void nextModuleRequested(const QString &moduleId);
    void reportRequested();

private:
    void rebuildStep();
    void goToStep(WizardStep step);
    void collectAutomatic();
    void analyzeNow();
    void fillInteractiveMetrics();
    QWidget *buildInteractivePanel();
    QWidget *buildMetricsPanel();

    DiagnosticEngine *m_engine = nullptr;
    QString m_moduleId;
    WizardStep m_step = WizardStep::What;
    DiagnosticSnapshot m_snapshot;
    DiagnosticResult m_result;

    QLabel *m_title = nullptr;
    QLabel *m_stepLabel = nullptr;
    QLabel *m_demoBanner = nullptr;
    QLabel *m_body = nullptr;
    QVBoxLayout *m_dynamicLayout = nullptr;
    QPlainTextEdit *m_notes = nullptr;
    QLineEdit *m_manualDesign = nullptr;
    QLineEdit *m_manualFull = nullptr;
    QComboBox *m_manualChargeLimit = nullptr;
    QPushButton *m_backStep = nullptr;
    QPushButton *m_nextStep = nullptr;
    StatusBadge *m_statusBadge = nullptr;
    KeyboardWidget *m_keyboard = nullptr;
    TouchpadPad *m_touchpad = nullptr;
    DisplayTestWindow *m_displayWindow = nullptr;
    QProgressBar *m_keyboardProgress = nullptr;
    QVector<QPushButton *> m_portButtons;
};

} // namespace lc
