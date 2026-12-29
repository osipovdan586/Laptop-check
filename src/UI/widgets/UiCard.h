#pragma once

#include <QFrame>

class QLabel;
class QVBoxLayout;
class QHBoxLayout;

namespace lc {

class UiCard : public QFrame {
    Q_OBJECT

public:
    explicit UiCard(QWidget *parent = nullptr);

    void setHeader(const QString &title,
                   const QString &subtitle = {},
                   QWidget *trailing = nullptr);

    QVBoxLayout *body() const { return m_body; }

private:
    QVBoxLayout *m_root = nullptr;
    QWidget *m_header = nullptr;
    QLabel *m_title = nullptr;
    QLabel *m_subtitle = nullptr;
    QHBoxLayout *m_headerRow = nullptr;
    QVBoxLayout *m_body = nullptr;
};

} // namespace lc
