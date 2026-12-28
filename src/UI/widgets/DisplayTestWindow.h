#pragma once

#include <QWidget>
#include <QVector>
#include <QColor>
#include <QString>

namespace lc {

class DisplayTestWindow : public QWidget {
    Q_OBJECT

public:
    explicit DisplayTestWindow(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    void nextColor();
    void previousColor();

    struct ColorStep {
        QColor color;
        QString title;
        QString hint;
    };

    QVector<ColorStep> m_steps;
    int m_index = 0;
};

} // namespace lc
