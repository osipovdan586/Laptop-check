#include "UI/widgets/DisplayTestWindow.h"

#include "i18n/I18n.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>

namespace lc {

DisplayTestWindow::DisplayTestWindow(QWidget *parent)
    : QWidget(parent, Qt::Window)
{
    setWindowTitle(I18n::t("LaptopCheck — display test"));
    setCursor(Qt::BlankCursor);
    m_steps = {
        {Qt::white, I18n::t("White"), I18n::t("Look for dark spots and patches.")},
        {Qt::black, I18n::t("Black"), I18n::t("Look for backlight bleed and bright pixels.")},
        {Qt::red, I18n::t("Red"), I18n::t("Look for pixels of a different color.")},
        {Qt::green, I18n::t("Green"), I18n::t("Look for pixels of a different color.")},
        {Qt::blue, I18n::t("Blue"), I18n::t("Look for pixels of a different color.")},
        {QColor(128, 128, 128), I18n::t("Gray"), I18n::t("Check backlight uniformity.")}
    };
}

void DisplayTestWindow::nextColor()
{
    m_index = (m_index + 1) % m_steps.size();
    update();
}

void DisplayTestWindow::previousColor()
{
    m_index = (m_index - 1 + m_steps.size()) % m_steps.size();
    update();
}

void DisplayTestWindow::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    const ColorStep &step = m_steps.at(m_index);
    painter.fillRect(rect(), step.color);

    const bool darkText = step.color.lightness() > 140;
    painter.setPen(darkText ? QColor(20, 20, 20, 180) : QColor(255, 255, 255, 180));
    QFont font(QStringLiteral("Segoe UI"));
    font.setPixelSize(18);
    painter.setFont(font);
    painter.drawText(rect().adjusted(24, 24, -24, -24),
                     Qt::AlignTop | Qt::AlignLeft,
                     I18n::t("%1  •  %2 / %3\n%4\nSpace or click — next color, Esc — exit")
                         .arg(step.title)
                         .arg(m_index + 1)
                         .arg(m_steps.size())
                         .arg(step.hint));
}

void DisplayTestWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        close();
        return;
    }
    if (event->key() == Qt::Key_Left) {
        previousColor();
        return;
    }
    nextColor();
}

void DisplayTestWindow::mousePressEvent(QMouseEvent *)
{
    nextColor();
}

} // namespace lc