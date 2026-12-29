#include "UI/Theme.h"

#include <QApplication>
#include <QFont>
#include <QFontDatabase>
#include <QWidget>

namespace lc {

void Theme::applyApplicationFont()
{
    QFont font;
    const QStringList preferred = {
        QStringLiteral("Inter"),
        QStringLiteral("Segoe UI Variable"),
        QStringLiteral("Segoe UI"),
        QStringLiteral("Arial")
    };
    for (const QString &family : preferred) {
        if (QFontDatabase::hasFamily(family)) {
            font.setFamily(family);
            break;
        }
    }
    font.setPixelSize(14);
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
    font.setFeature(QFont::Tag("tnum"), 1);
#endif
    qApp->setFont(font);
}

void Theme::applyTabularNums(QWidget *widget)
{
    if (widget == nullptr) {
        return;
    }
    QFont font = widget->font();
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
    font.setFeature(QFont::Tag("tnum"), 1);
#endif
    font.setStyleHint(QFont::SansSerif);
    widget->setFont(font);
}

QString Theme::styleSheet()
{
    return QStringLiteral(R"(
        * { outline: none; }
        QWidget {
            background: #0B0D12;
            color: #F3F4F6;
            font-family: "Inter", "Segoe UI", sans-serif;
        }
        QMainWindow, QDialog { background: #0B0D12; }
        QLabel { background: transparent; }
        QLabel#HeroTitle {
            font-size: 30px;
            font-weight: 650;
            color: #F3F4F6;
        }
        QLabel#HeroSubtitle {
            font-size: 14px;
            color: #9CA3AF;
        }
        QLabel#PageTitle {
            font-size: 26px;
            font-weight: 650;
            color: #F3F4F6;
        }
        QLabel#CardTitle {
            font-size: 16px;
            font-weight: 650;
            color: #F3F4F6;
        }
        QLabel#Eyebrow {
            color: #3B82F6;
            letter-spacing: 1.4px;
            font-size: 11px;
            font-weight: 700;
        }
        QLabel#Muted { color: #9CA3AF; background: transparent; }
        QLabel#Dim { color: #6B7280; background: transparent; }
        QLabel#MetricValue {
            font-size: 20px;
            font-weight: 650;
            color: #F3F4F6;
        }
        QLabel#Serial {
            font-family: "Cascadia Mono", "Consolas", "Segoe UI", monospace;
            font-size: 13px;
            color: #E5E7EB;
            background: #0D1118;
            border: 1px solid rgba(255, 255, 255, 0.08);
            border-radius: 8px;
            padding: 8px 10px;
        }
        QLabel#SoftBadge {
            background: #0D1118;
            color: #9CA3AF;
            border: 1px solid rgba(255, 255, 255, 0.08);
            border-radius: 8px;
            padding: 4px 8px;
            font-size: 12px;
        }
        QLabel#Pill {
            background: #12161F;
            color: #9CA3AF;
            border: 1px solid rgba(255, 255, 255, 0.08);
            border-radius: 999px;
            padding: 7px 12px;
            font-size: 12px;
        }
        QLabel#ProfileWarning {
            background: #1A1710;
            color: #F5D48A;
            border: 1px solid rgba(245, 158, 11, 0.35);
            border-radius: 12px;
            padding: 10px 14px;
        }
        QFrame#DeviceCard {
            background: #10141C;
            border: 1px solid rgba(255, 255, 255, 0.08);
            border-radius: 22px;
        }
        QFrame#DeviceCard[hovered="true"] {
            background: #12161F;
            border-color: rgba(59, 130, 246, 0.7);
        }
        QFrame#DeviceCard[selected="true"] {
            border-color: #3B82F6;
            background: #12161F;
        }
        QLabel#DevicePhoto {
            background: #0D1118;
            border-radius: 14px;
        }
        QLabel#DemoBanner {
            background: #1A1710;
            color: #F5D48A;
            border: 1px solid rgba(245, 158, 11, 0.35);
            border-radius: 12px;
            padding: 10px 14px;
        }
        QFrame#Card, QWidget#Card {
            background: #10141C;
            border: 1px solid rgba(255, 255, 255, 0.08);
            border-radius: 16px;
        }
        QFrame#Inner, QFrame#MetricTile, QFrame#SoftChip {
            background: #0D1118;
            border: 1px solid rgba(255, 255, 255, 0.06);
            border-radius: 12px;
        }
        QFrame#Sidebar {
            background: #10141C;
            border-right: 1px solid rgba(255, 255, 255, 0.08);
        }
        QFrame#LocalCard {
            background: #0D1118;
            border: 1px solid rgba(255, 255, 255, 0.08);
            border-radius: 12px;
        }
        QFrame#ListPanel {
            background: #10141C;
            border: 1px solid rgba(255, 255, 255, 0.08);
            border-radius: 16px;
        }
        QFrame#ScanRow {
            background: transparent;
            border: none;
            border-radius: 12px;
        }
        QFrame#ScanRow[active="true"] {
            background: #182033;
        }
        QFrame#ScanRow[hovered="true"] {
            background: #151A24;
        }
        QFrame#TierRow {
            background: transparent;
            border: none;
        }
        QFrame#VLine {
            background: rgba(255, 255, 255, 0.08);
            border: none;
        }
        QPushButton {
            background: #12161F;
            color: #F3F4F6;
            border: 1px solid rgba(255, 255, 255, 0.08);
            border-radius: 10px;
            padding: 8px 14px;
            font-weight: 600;
        }
        QPushButton:hover { border-color: rgba(255, 255, 255, 0.16); background: #171C27; }
        QPushButton:pressed { background: #0D1118; }
        QPushButton:disabled { color: #6B7280; background: #10141C; }
        QPushButton#Primary {
            background: #3B82F6;
            border: 1px solid #3B82F6;
            color: white;
            padding: 9px 16px;
            border-radius: 10px;
        }
        QPushButton#Primary:hover { background: #4F8FF7; }
        QPushButton#GradeGood, QPushButton#GradeMedium, QPushButton#GradeBad, QPushButton#GradeSkip {
            min-height: 58px;
            font-size: 14px;
            font-weight: 700;
        }
        QPushButton#GradeGood {
            background: #0F3D30;
            border: 1px solid #10B981;
            color: #F3F4F6;
        }
        QPushButton#GradeGood:hover, QPushButton#GradeGood:checked { background: #145C45; }
        QPushButton#GradeMedium {
            background: #3F2E10;
            border: 1px solid #F59E0B;
            color: #F3F4F6;
        }
        QPushButton#GradeMedium:hover, QPushButton#GradeMedium:checked { background: #5A4214; }
        QPushButton#GradeBad {
            background: #3F1518;
            border: 1px solid #EF4444;
            color: #F3F4F6;
        }
        QPushButton#GradeBad:hover, QPushButton#GradeBad:checked { background: #5A1C22; }
        QPushButton#GradeSkip {
            background: #12161F;
            border: 1px solid rgba(255, 255, 255, 0.08);
        }
        QPushButton#Ghost {
            background: transparent;
            border: 1px solid rgba(255, 255, 255, 0.08);
        }
        QPushButton#Back {
            background: transparent;
            border: none;
            color: #9CA3AF;
            font-weight: 600;
            padding: 6px 8px;
        }
        QPushButton#Back:hover { color: #F3F4F6; background: #151A24; }
        QPushButton#Link {
            background: transparent;
            border: none;
            color: #3B82F6;
            font-weight: 650;
            padding: 4px 0;
        }
        QPushButton#Link:hover { color: #60A5FA; }
        QPushButton#Nav {
            text-align: left;
            padding: 9px 12px;
            background: transparent;
            border: none;
            border-radius: 10px;
            font-weight: 600;
            color: #9CA3AF;
        }
        QPushButton#Nav:hover { background: #151A24; color: #F3F4F6; }
        QPushButton#Nav[active="true"] {
            background: #182033;
            color: #3B82F6;
        }
        QPushButton#Segment {
            background: #0D1118;
            border: 1px solid rgba(255, 255, 255, 0.08);
            border-radius: 9px;
            padding: 7px 12px;
            font-weight: 600;
            color: #9CA3AF;
        }
        QPushButton#Segment:checked, QPushButton#Segment[active="true"] {
            background: #182033;
            color: #F3F4F6;
            border-color: rgba(59, 130, 246, 0.45);
        }
        QPushButton#IconBtn {
            background: #0D1118;
            border: 1px solid rgba(255, 255, 255, 0.08);
            border-radius: 8px;
            padding: 6px;
            min-width: 32px;
        }
        QPushButton#RowAction {
            background: transparent;
            border: 1px solid rgba(255, 255, 255, 0.08);
            color: #9CA3AF;
            padding: 6px 10px;
            font-weight: 600;
        }
        QPushButton#RowAction[primary="true"] {
            background: #3B82F6;
            border: 1px solid #3B82F6;
            color: white;
        }
        QLineEdit, QTextEdit, QPlainTextEdit, QComboBox, QSpinBox {
            background: #0D1118;
            border: 1px solid rgba(255, 255, 255, 0.08);
            border-radius: 10px;
            padding: 8px 12px;
            selection-background-color: #3B82F6;
            color: #F3F4F6;
        }
        QLineEdit#Search { padding-left: 34px; }
        QComboBox::drop-down { border: none; width: 22px; }
        QComboBox QAbstractItemView {
            background: #10141C;
            border: 1px solid rgba(255, 255, 255, 0.08);
            selection-background-color: #182033;
        }
        QScrollArea { border: none; background: transparent; }
        QScrollBar:vertical {
            background: transparent;
            width: 10px;
            margin: 4px;
        }
        QScrollBar::handle:vertical {
            background: rgba(255, 255, 255, 0.12);
            border-radius: 5px;
            min-height: 30px;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QCheckBox { spacing: 8px; background: transparent; }
        QToolButton {
            background: transparent;
            color: #3B82F6;
            border: none;
            font-weight: 650;
            padding: 4px 0;
        }
        QToolButton:hover { color: #60A5FA; }
        QProgressBar {
            background: #0D1118;
            border: 1px solid rgba(255, 255, 255, 0.08);
            border-radius: 8px;
            text-align: center;
            height: 16px;
        }
        QProgressBar::chunk {
            background: #3B82F6;
            border-radius: 7px;
        }
        QProgressBar#Thin {
            max-height: 6px;
            min-height: 6px;
            border: none;
            background: #0D1118;
            border-radius: 3px;
            text-align: left;
        }
        QProgressBar#Thin::chunk {
            background: #3B82F6;
            border-radius: 3px;
        }
        QTextBrowser {
            background: #0B0D12;
            color: #F3F4F6;
            border: 1px solid rgba(255, 255, 255, 0.08);
            border-radius: 14px;
            padding: 12px;
        }
        QListWidget {
            background: #10141C;
            border: 1px solid rgba(255, 255, 255, 0.08);
            border-radius: 14px;
            padding: 6px;
        }
        QListWidget::item { padding: 10px; border-radius: 10px; }
        QListWidget::item:selected { background: #182033; }
        QMenu {
            background: #10141C;
            border: 1px solid rgba(255, 255, 255, 0.08);
            color: #F3F4F6;
        }
        QMenu::item:selected { background: #182033; }
    )");
}

} // namespace lc
