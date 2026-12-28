#pragma once

#include "core/Types.h"

#include <QWidget>

class QLabel;

namespace lc {

class HomePage : public QWidget {
    Q_OBJECT

public:
    explicit HomePage(QWidget *parent = nullptr);
    void setDeviceType(DeviceType type);
    void setProfileWarning(const QString &text);

signals:
    void startCheckRequested();
    void hardwareInfoRequested();
    void componentsRequested();
    void historyRequested();
    void settingsRequested();

private:
    QLabel *m_title = nullptr;
    QLabel *m_subtitle = nullptr;
    QLabel *m_warning = nullptr;
};

} // namespace lc
