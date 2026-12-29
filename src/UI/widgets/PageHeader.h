#pragma once

#include <QWidget>

class QLabel;
class QHBoxLayout;

namespace lc {

class PageHeader : public QWidget {
    Q_OBJECT

public:
    explicit PageHeader(QWidget *parent = nullptr);

    void setTitle(const QString &title);
    void setSubtitle(const QString &subtitle);
    void addTrailing(QWidget *widget);

signals:
    void backRequested();

private:
    QLabel *m_title = nullptr;
    QLabel *m_subtitle = nullptr;
    QHBoxLayout *m_trailing = nullptr;
};

} // namespace lc
