#pragma once

#include "DiagnosticEngine/DiagnosticEngine.h"

#include <QWidget>

class QGridLayout;
class QLabel;
class QProgressBar;
class QPushButton;
class QFrame;

namespace lc {

class SectionsPage : public QWidget {
    Q_OBJECT

public:
    explicit SectionsPage(DiagnosticEngine *engine, QWidget *parent = nullptr);
    void refresh();
    void setProgress(int current, int total, const QString &message);
    void setScanActive(bool active);

signals:
    void backRequested();
    void moduleRequested(const QString &moduleId);
    void manualRequested(const QString &testId = {});
    void reportRequested();
    void retryRequested(const QString &moduleId);
    void cancelRequested();

private:
    DiagnosticEngine *m_engine = nullptr;
    QGridLayout *m_grid = nullptr;
    QFrame *m_scanBar = nullptr;
    QLabel *m_scanLabel = nullptr;
    QProgressBar *m_progress = nullptr;
    QPushButton *m_cancel = nullptr;
};

} // namespace lc
