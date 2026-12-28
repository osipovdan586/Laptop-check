#pragma once

#include "DiagnosticEngine/DiagnosticEngine.h"

#include <QWidget>

class QVBoxLayout;

namespace lc {

class HardwareInfoPage : public QWidget {
    Q_OBJECT

public:
    explicit HardwareInfoPage(DiagnosticEngine *engine, QWidget *parent = nullptr);
    void refresh();
    void refreshFromSession();

signals:
    void backRequested();

private:
    void display(const HardwareSnapshot &hardware);

    DiagnosticEngine *m_engine = nullptr;
    QVBoxLayout *m_content = nullptr;
};

} // namespace lc
