#include "UI/widgets/MetricTile.h"

#include "UI/Theme.h"

#include <QLabel>
#include <QVBoxLayout>

namespace lc {

MetricTile::MetricTile(QWidget *parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("MetricTile"));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(4);
    m_caption = new QLabel;
    m_caption->setObjectName(QStringLiteral("Muted"));
    m_value = new QLabel(QStringLiteral("—"));
    m_value->setObjectName(QStringLiteral("MetricValue"));
    m_value->setWordWrap(true);
    Theme::applyTabularNums(m_value);
    layout->addWidget(m_caption);
    layout->addWidget(m_value);
}

MetricTile::MetricTile(const QString &caption, const QString &value, QWidget *parent)
    : MetricTile(parent)
{
    setCaption(caption);
    setValue(value);
}

void MetricTile::setCaption(const QString &caption)
{
    m_caption->setText(caption);
}

void MetricTile::setValue(const QString &value)
{
    m_value->setText(value.isEmpty() ? QStringLiteral("—") : value);
}

} // namespace lc
