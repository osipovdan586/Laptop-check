#pragma once

#include <QWidget>

namespace lc {

class TouchpadPad : public QWidget {
    Q_OBJECT

public:
    explicit TouchpadPad(QWidget *parent = nullptr);

    bool moved() const { return m_moved; }
    bool leftClicked() const { return m_left; }
    bool rightClicked() const { return m_right; }
    bool scrolled() const { return m_scrolled; }
    void reset();

signals:
    void stateChanged();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    bool m_moved = false;
    bool m_left = false;
    bool m_right = false;
    bool m_scrolled = false;
    QPoint m_lastPos;
};

} // namespace lc
