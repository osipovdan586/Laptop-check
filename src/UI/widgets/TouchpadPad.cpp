#include "UI/widgets/TouchpadPad.h"

#include "i18n/I18n.h"

#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>

namespace lc {

TouchpadPad::TouchpadPad(QWidget *parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setMinimumHeight(220);
}

void TouchpadPad::reset()
{
    m_moved = false;
    m_left = false;
    m_right = false;
    m_scrolled = false;
    update();
    emit stateChanged();
}

void TouchpadPad::paintEvent(QPaintEvent *)
{
    const auto yn = [](bool value) { return value ? I18n::t("yes") : I18n::t("no"); };

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setBrush(QColor("#121722"));
    painter.setPen(QPen(QColor("#334056"), 1.4));
    painter.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 16, 16);

    painter.setPen(QColor("#D5DDEA"));
    painter.drawText(rect().adjusted(20, 20, -20, -20),
                     Qt::AlignTop | Qt::AlignLeft,
                     I18n::t("Touchpad area\nMove the cursor, click, scroll with the wheel or two fingers.\n"
                             "Movement: %1\nLeft click: %2\nRight click: %3\nScroll: %4")
                         .arg(yn(m_moved), yn(m_left), yn(m_right), yn(m_scrolled)));

    if (m_moved) {
        painter.setBrush(QColor("#3D7EFF"));
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(m_lastPos, 8, 8);
    }
}

void TouchpadPad::mouseMoveEvent(QMouseEvent *event)
{
    m_moved = true;
    m_lastPos = event->pos();
    update();
    emit stateChanged();
}

void TouchpadPad::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_left = true;
    } else if (event->button() == Qt::RightButton) {
        m_right = true;
    }
    m_lastPos = event->pos();
    update();
    emit stateChanged();
}

void TouchpadPad::wheelEvent(QWheelEvent *event)
{
    m_scrolled = true;
    update();
    emit stateChanged();
    event->accept();
}

} // namespace lc