#pragma once

#include "DiagnosticEngine/DiagnosticEngine.h"
#include "core/Types.h"

#include <QWidget>

class QLabel;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QVBoxLayout;

namespace lc {

class GradeBar;
class KeyboardWidget;
class TouchpadPad;
class DisplayTestWindow;
class AudioProbe;
class CameraPreview;

class ManualPage : public QWidget {
    Q_OBJECT

public:
    explicit ManualPage(DiagnosticEngine *engine, QWidget *parent = nullptr);
    void start(const QString &testId = {});
    void refreshList();

signals:
    void backRequested();
    void reportRequested();

private:
    void showTest(const QString &id);
    void applyGrade(ManualGrade grade);
    void collectInteractiveMetrics(ManualTestResult *result);
    QWidget *buildInteractive(const ManualTest &test);
    void persistManualResults() const;
    void loadPersistedResults();

    DiagnosticEngine *m_engine = nullptr;
    QString m_currentId;
    QListWidget *m_list = nullptr;
    QLabel *m_title = nullptr;
    QLabel *m_body = nullptr;
    QVBoxLayout *m_interactiveLayout = nullptr;
    QPlainTextEdit *m_notes = nullptr;
    GradeBar *m_grades = nullptr;
    KeyboardWidget *m_keyboard = nullptr;
    TouchpadPad *m_touchpad = nullptr;
    DisplayTestWindow *m_displayWindow = nullptr;
    AudioProbe *m_audio = nullptr;
    CameraPreview *m_camera = nullptr;
    QVector<QPushButton *> m_portButtons;
};

} // namespace lc
