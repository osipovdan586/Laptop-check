#pragma once

#include "DiagnosticEngine/DiagnosticEngine.h"

#include <QWidget>

class QLabel;
class QGridLayout;

namespace lc {

class HardwareInfoPage : public QWidget {
    Q_OBJECT

public:
    explicit HardwareInfoPage(DiagnosticEngine *engine, QWidget *parent = nullptr);
    void refresh();
    void refreshFromSession();

signals:
    void backRequested();
    void runScanRequested();

private:
    void display(const HardwareSnapshot &hardware);

    DiagnosticEngine *m_engine = nullptr;
    QLabel *m_updated = nullptr;
    QGridLayout *m_grid = nullptr;
};

} // namespace lc
