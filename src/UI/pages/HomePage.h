#pragma once

#include "DiagnosticEngine/DiagnosticEngine.h"
#include "TestHistory/TestHistory.h"
#include "core/Types.h"

#include <QWidget>

class QLabel;

namespace lc {

class StatusBadge;

class HomePage : public QWidget {
    Q_OBJECT

public:
    HomePage(DiagnosticEngine *engine, TestHistory *history, QWidget *parent = nullptr);
    void setDeviceType(DeviceType type);
    void setProfileWarning(const QString &text);
    void refresh();

signals:
    void startCheckRequested();
    void componentsRequested();

private:
    DiagnosticEngine *m_engine = nullptr;
    TestHistory *m_history = nullptr;
    QLabel *m_title = nullptr;
    QLabel *m_subtitle = nullptr;
    QLabel *m_warning = nullptr;
    QLabel *m_lastScan = nullptr;
    QLabel *m_gradedCount = nullptr;
    QVector<StatusBadge *> m_tierBadges;
};

} // namespace lc
