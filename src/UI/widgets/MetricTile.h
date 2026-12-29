#pragma once

#include <QFrame>

class QLabel;

namespace lc {

class MetricTile : public QFrame {
    Q_OBJECT

public:
    explicit MetricTile(QWidget *parent = nullptr);
    MetricTile(const QString &caption, const QString &value, QWidget *parent = nullptr);

    void setCaption(const QString &caption);
    void setValue(const QString &value);

private:
    QLabel *m_caption = nullptr;
    QLabel *m_value = nullptr;
};

} // namespace lc
