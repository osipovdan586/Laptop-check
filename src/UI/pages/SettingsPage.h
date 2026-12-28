#pragma once

#include "Settings/AppSettings.h"

#include <QWidget>

namespace lc {

class SettingsPage : public QWidget {
    Q_OBJECT

public:
    explicit SettingsPage(AppSettings *settings, QWidget *parent = nullptr);

signals:
    void backRequested();

private:
    AppSettings *m_settings = nullptr;
};

} // namespace lc
