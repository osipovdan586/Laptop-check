#include "UI/widgets/UiCard.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

namespace lc {

UiCard::UiCard(QWidget *parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("Card"));
    setAttribute(Qt::WA_Hover);
    m_root = new QVBoxLayout(this);
    m_root->setContentsMargins(18, 16, 18, 16);
    m_root->setSpacing(12);
    m_body = new QVBoxLayout;
    m_body->setContentsMargins(0, 0, 0, 0);
    m_body->setSpacing(10);
    m_root->addLayout(m_body);
}

void UiCard::setHeader(const QString &title, const QString &subtitle, QWidget *trailing)
{
    if (m_header == nullptr) {
        m_header = new QWidget;
        m_headerRow = new QHBoxLayout(m_header);
        m_headerRow->setContentsMargins(0, 0, 0, 0);
        m_headerRow->setSpacing(8);
        auto *textCol = new QVBoxLayout;
        textCol->setContentsMargins(0, 0, 0, 0);
        textCol->setSpacing(2);
        m_title = new QLabel;
        m_title->setObjectName(QStringLiteral("CardTitle"));
        m_subtitle = new QLabel;
        m_subtitle->setObjectName(QStringLiteral("Muted"));
        m_subtitle->setWordWrap(true);
        textCol->addWidget(m_title);
        textCol->addWidget(m_subtitle);
        m_headerRow->addLayout(textCol, 1);
        m_root->insertWidget(0, m_header);
    }

    m_title->setText(title);
    m_subtitle->setText(subtitle);
    m_subtitle->setVisible(!subtitle.isEmpty());
    if (trailing != nullptr) {
        m_headerRow->addWidget(trailing, 0, Qt::AlignTop);
    }
}

} // namespace lc
