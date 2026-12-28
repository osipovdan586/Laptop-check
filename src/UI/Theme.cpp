#include "UI/Theme.h"

#include <QApplication>
#include <QFont>
#include <QFontDatabase>

namespace lc {

void Theme::applyApplicationFont()
{
    QFont font(QStringLiteral("Segoe UI"));
    font.setPixelSize(15);
    qApp->setFont(font);
}

QString Theme::styleSheet()
{
    return QStringLiteral(R"(
        * { outline: none; }
        QWidget {
            background: #10141B;
            color: #E8EDF5;
            font-family: "Segoe UI";
        }
        QMainWindow, QDialog { background: #10141B; }
        QFormLayout, QScrollArea { background: transparent; }
        QLabel { background: transparent; }
        QLabel#HeroTitle {
            font-size: 32px;
            font-weight: 650;
            color: #F4F7FB;
        }
        QLabel#HeroSubtitle {
            font-size: 16px;
            color: #9AA6B8;
        }
        QLabel#PageTitle {
            font-size: 26px;
            font-weight: 650;
        }
        QLabel#Muted { color: #93A0B3; }
        QLabel#ProfileWarning {
            background: #2A2416;
            color: #F5D48A;
            border: 1px solid #6A5424;
            border-radius: 12px;
            padding: 10px 14px;
        }
        QFrame#DeviceCard {
            background: #181D27;
            border: 2px solid #2A3344;
            border-radius: 22px;
        }
        QFrame#DeviceCard[hovered="true"] {
            background: #1C2432;
            border-color: #4C8DFF;
        }
        QFrame#DeviceCard[selected="true"] {
            border-color: #3D7EFF;
            background: #1A2436;
        }
        QLabel#DevicePhoto {
            background: #0C1016;
            border-radius: 14px;
        }
        QLabel#DemoBanner {
            background: #2A2416;
            color: #F5D48A;
            border: 1px solid #6A5424;
            border-radius: 12px;
            padding: 10px 14px;
        }
        QFrame#Card, QWidget#Card {
            background: #181D27;
            border: 1px solid #2A3344;
            border-radius: 18px;
        }
        QFrame#Sidebar {
            background: #0C1016;
            border-right: 1px solid #232B3A;
        }
        QPushButton {
            background: #222A38;
            color: #E8EDF5;
            border: 1px solid #334056;
            border-radius: 12px;
            padding: 10px 16px;
            font-weight: 600;
        }
        QPushButton:hover { background: #2B3547; border-color: #4C8DFF; }
        QPushButton:pressed { background: #1B2330; }
        QPushButton:disabled { color: #6D788A; background: #1A202B; }
        QPushButton#Primary {
            background: #3D7EFF;
            border: 1px solid #3D7EFF;
            color: white;
            padding: 12px 18px;
        }
        QPushButton#Primary:hover { background: #5B91FF; }
        QPushButton#GradeGood, QPushButton#GradeMedium, QPushButton#GradeBad, QPushButton#GradeSkip {
            min-height: 58px;
            font-size: 14px;
            font-weight: 700;
        }
        QPushButton#GradeGood {
            background: #1B7A52;
            border: 1px solid #2ECC8A;
            color: #F4F7FB;
        }
        QPushButton#GradeGood:hover, QPushButton#GradeGood:checked { background: #249567; }
        QPushButton#GradeMedium {
            background: #8A6B18;
            border: 1px solid #F5C15A;
            color: #F4F7FB;
        }
        QPushButton#GradeMedium:hover, QPushButton#GradeMedium:checked { background: #A37F1C; }
        QPushButton#GradeBad {
            background: #8A2438;
            border: 1px solid #FF7A90;
            color: #F4F7FB;
        }
        QPushButton#GradeBad:hover, QPushButton#GradeBad:checked { background: #A52C44; }
        QPushButton#GradeSkip {
            background: #222A38;
            border: 1px solid #334056;
        }
        QPushButton#GradeSkip:hover, QPushButton#GradeSkip:checked { border-color: #8CB4FF; }
        QPushButton#Ghost {
            background: transparent;
            border: 1px solid #334056;
        }
        QPushButton#Nav {
            text-align: left;
            padding: 12px 14px;
            background: transparent;
            border: none;
            border-radius: 12px;
            font-weight: 600;
        }
        QPushButton#Nav:hover { background: #1A2130; }
        QPushButton#Nav[active="true"] {
            background: #1C2740;
            color: #8CB4FF;
        }
        QLineEdit, QTextEdit, QPlainTextEdit, QComboBox, QSpinBox {
            background: #121722;
            border: 1px solid #313B4E;
            border-radius: 10px;
            padding: 8px 10px;
            selection-background-color: #3D7EFF;
        }
        QScrollArea { border: none; background: transparent; }
        QScrollBar:vertical {
            background: transparent;
            width: 10px;
            margin: 4px;
        }
        QScrollBar::handle:vertical {
            background: #334056;
            border-radius: 5px;
            min-height: 30px;
        }
        QCheckBox { spacing: 8px; background: transparent; }
        QToolButton {
            background: transparent;
            color: #8CB4FF;
            border: none;
            font-weight: 650;
            padding: 4px 0;
            text-align: left;
        }
        QToolButton:hover { color: #B9D0FF; }
        QProgressBar {
            background: #121722;
            border: 1px solid #313B4E;
            border-radius: 8px;
            text-align: center;
            height: 16px;
        }
        QProgressBar::chunk {
            background: #3D7EFF;
            border-radius: 7px;
        }
        QTextBrowser {
            background: #10141B;
            color: #E8EDF5;
            border: 1px solid #2A3344;
            border-radius: 14px;
            padding: 12px;
        }
        QListWidget {
            background: #181D27;
            border: 1px solid #2A3344;
            border-radius: 14px;
            padding: 6px;
        }
        QListWidget::item { padding: 10px; border-radius: 10px; }
        QListWidget::item:selected { background: #243656; }
    )");
}

} // namespace lc
