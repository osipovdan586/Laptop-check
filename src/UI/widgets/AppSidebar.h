#pragma once

#include <QFrame>

class QPushButton;

namespace lc {

enum class AppNav {
    Overview,
    Scan,
    Specs,
    Components,
    History,
    Settings
};

class AppSidebar : public QFrame {
    Q_OBJECT

public:
    explicit AppSidebar(QWidget *parent = nullptr);
    void setActive(AppNav nav);

signals:
    void navigate(AppNav nav);

private:
    QPushButton *makeNavButton(AppNav nav, const QString &iconName, const QString &text);
    void restyleButtons();

    QPushButton *m_overview = nullptr;
    QPushButton *m_scan = nullptr;
    QPushButton *m_specs = nullptr;
    QPushButton *m_components = nullptr;
    QPushButton *m_history = nullptr;
    QPushButton *m_settings = nullptr;
    AppNav m_active = AppNav::Overview;
};

} // namespace lc
