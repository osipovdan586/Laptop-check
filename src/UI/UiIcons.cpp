#include "UI/UiIcons.h"

#include <QApplication>
#include <QPainter>
#include <QSvgRenderer>

namespace lc {
namespace {

QString svgInner(const QString &name)
{
    if (name == QLatin1String("overview")) {
        return QStringLiteral(
            "<rect width='7' height='9' x='3' y='3' rx='1'/>"
            "<rect width='7' height='5' x='14' y='3' rx='1'/>"
            "<rect width='7' height='9' x='14' y='12' rx='1'/>"
            "<rect width='7' height='5' x='3' y='16' rx='1'/>");
    }
    if (name == QLatin1String("scan")) {
        return QStringLiteral(
            "<path d='M8 6h13'/><path d='M8 12h13'/><path d='M8 18h13'/>"
            "<path d='M3 6h.01'/><path d='M3 12h.01'/><path d='M3 18h.01'/>");
    }
    if (name == QLatin1String("specs") || name == QLatin1String("laptop")) {
        return QStringLiteral(
            "<path d='M20 16V7a2 2 0 0 0-2-2H6a2 2 0 0 0-2 2v9m16 0H4m16 0 "
            "1.28 2.55a1 1 0 0 1-.9 1.45H3.62a1 1 0 0 1-.9-1.45L4 16'/>");
    }
    if (name == QLatin1String("components")) {
        return QStringLiteral(
            "<path d='m12.83 2.18a2 2 0 0 0-1.66 0L2.6 6.08a1 1 0 0 0 0 1.83l8.58 3.91a2 2 0 0 0 1.66 0l8.58-3.9a1 1 0 0 0 0-1.83Z'/>"
            "<path d='m22 12.57-8.58 3.91a2 2 0 0 1-1.66 0L3.18 12.57'/>"
            "<path d='m22 17.57-8.58 3.91a2 2 0 0 1-1.66 0L3.18 17.57'/>");
    }
    if (name == QLatin1String("history") || name == QLatin1String("clock")) {
        return QStringLiteral(
            "<circle cx='12' cy='12' r='10'/><polyline points='12 6 12 12 16 14'/>");
    }
    if (name == QLatin1String("settings")) {
        return QStringLiteral(
            "<path d='M12.22 2h-.44a2 2 0 0 0-2 2v.18a2 2 0 0 1-1 1.73l-.43.25a2 2 0 0 1-2 0l-.15-.08a2 2 0 0 0-2.73.73l-.22.38a2 2 0 0 0 .73 2.73l.15.1a2 2 0 0 1 1 1.72v.51a2 2 0 0 1-1 1.74l-.15.09a2 2 0 0 0-.73 2.73l.22.38a2 2 0 0 0 2.73.73l.15-.08a2 2 0 0 1 2 0l.43.25a2 2 0 0 1 1 1.73V20a2 2 0 0 0 2 2h.44a2 2 0 0 0 2-2v-.18a2 2 0 0 1 1-1.73l.43-.25a2 2 0 0 1 2 0l.15.08a2 2 0 0 0 2.73-.73l.22-.39a2 2 0 0 0-.73-2.73l-.15-.08a2 2 0 0 1-1-1.74v-.5a2 2 0 0 1 1-1.74l.15-.09a2 2 0 0 0 .73-2.73l-.22-.38a2 2 0 0 0-2.73-.73l-.15.08a2 2 0 0 1-2 0l-.43-.25a2 2 0 0 1-1-1.73V4a2 2 0 0 0-2-2z'/>"
            "<circle cx='12' cy='12' r='3'/>");
    }
    if (name == QLatin1String("play")) {
        return QStringLiteral("<polygon points='6 3 20 12 6 21 6 3'/>");
    }
    if (name == QLatin1String("screen") || name == QLatin1String("monitor")) {
        return QStringLiteral(
            "<rect width='20' height='14' x='2' y='3' rx='2'/>"
            "<path d='M8 21h8'/><path d='M12 17v4'/>");
    }
    if (name == QLatin1String("keyboard")) {
        return QStringLiteral(
            "<rect width='20' height='16' x='2' y='4' rx='2'/>"
            "<path d='M6 8h.01'/><path d='M10 8h.01'/><path d='M14 8h.01'/><path d='M18 8h.01'/>"
            "<path d='M8 12h.01'/><path d='M12 12h.01'/><path d='M16 12h.01'/>"
            "<path d='M7 16h10'/>");
    }
    if (name == QLatin1String("audio")) {
        return QStringLiteral(
            "<polygon points='11 5 6 9 2 9 2 15 6 15 11 19 11 5'/>"
            "<path d='M15.54 8.46a5 5 0 0 1 0 7.07'/>"
            "<path d='M19.07 4.93a10 10 0 0 1 0 14.14'/>");
    }
    if (name == QLatin1String("camera")) {
        return QStringLiteral(
            "<path d='M14.5 4h-5L7 7H4a2 2 0 0 0-2 2v9a2 2 0 0 0 2 2h16a2 2 0 0 0 2-2V9a2 2 0 0 0-2-2h-3l-2.5-3z'/>"
            "<circle cx='12' cy='13' r='3'/>");
    }
    if (name == QLatin1String("ports")) {
        return QStringLiteral(
            "<path d='M12 22v-5'/><path d='M9 8V2'/><path d='M15 8V2'/>"
            "<path d='M18 8v5a6 6 0 0 1-12 0V8Z'/>");
    }
    if (name == QLatin1String("chassis")) {
        return QStringLiteral(
            "<path d='M21 8a2 2 0 0 0-1-1.73l-7-4a2 2 0 0 0-2 0l-7 4A2 2 0 0 0 3 8v8a2 2 0 0 0 1 1.73l7 4a2 2 0 0 0 2 0l7-4A2 2 0 0 0 21 16Z'/>"
            "<path d='m3.3 7 8.7 5 8.7-5'/><path d='M12 22V12'/>");
    }
    if (name == QLatin1String("checks")) {
        return QStringLiteral(
            "<path d='m3 17 2 2 4-4'/><path d='m3 7 2 2 4-4'/>"
            "<path d='M13 6h8'/><path d='M13 12h8'/><path d='M13 18h8'/>");
    }
    if (name == QLatin1String("shield")) {
        return QStringLiteral(
            "<path d='M20 13c0 5-3.5 7.5-8 10-4.5-2.5-8-5-8-10V6l8-3 8 3Z'/>"
            "<path d='m9 12 2 2 4-4'/>");
    }
    if (name == QLatin1String("file")) {
        return QStringLiteral(
            "<path d='M15 2H6a2 2 0 0 0-2 2v16a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V7Z'/>"
            "<path d='M14 2v4a2 2 0 0 0 2 2h4'/>"
            "<path d='M10 9H8'/><path d='M16 13H8'/><path d='M16 17H8'/>");
    }
    if (name == QLatin1String("cpu")) {
        return QStringLiteral(
            "<rect width='16' height='16' x='4' y='4' rx='2'/>"
            "<rect width='6' height='6' x='9' y='9'/>"
            "<path d='M15 2v2'/><path d='M15 20v2'/><path d='M2 15h2'/><path d='M2 9h2'/>"
            "<path d='M20 15h2'/><path d='M20 9h2'/><path d='M9 2v2'/><path d='M9 20v2'/>");
    }
    if (name == QLatin1String("memory")) {
        return QStringLiteral(
            "<path d='M6 19v-3'/><path d='M10 19v-3'/><path d='M14 19v-3'/><path d='M18 19v-3'/>"
            "<path d='M2 15h20'/><rect width='20' height='10' x='2' y='5' rx='2'/>");
    }
    if (name == QLatin1String("storage")) {
        return QStringLiteral(
            "<path d='M6 2h12v6H6z'/><path d='M6 16h12v6H6z'/>"
            "<path d='M6 8h12v8H6z'/><path d='M9 5h.01'/><path d='M9 19h.01'/>");
    }
    if (name == QLatin1String("battery")) {
        return QStringLiteral(
            "<rect width='16' height='10' x='2' y='7' rx='2'/>"
            "<path d='M22 11v2'/><path d='M6 11v2'/><path d='M10 11v2'/>");
    }
    if (name == QLatin1String("copy")) {
        return QStringLiteral(
            "<rect width='14' height='14' x='8' y='8' rx='2'/>"
            "<path d='M4 16c-1.1 0-2-.9-2-2V4c0-1.1.9-2 2-2h10c1.1 0 2 .9 2 2'/>");
    }
    if (name == QLatin1String("search")) {
        return QStringLiteral(
            "<circle cx='11' cy='11' r='8'/><path d='m21 21-4.3-4.3'/>");
    }
    if (name == QLatin1String("back")) {
        return QStringLiteral("<path d='m15 18-6-6 6-6'/>");
    }
    if (name == QLatin1String("more")) {
        return QStringLiteral(
            "<circle cx='12' cy='12' r='1'/><circle cx='19' cy='12' r='1'/><circle cx='5' cy='12' r='1'/>");
    }
    if (name == QLatin1String("refresh")) {
        return QStringLiteral(
            "<path d='M21 12a9 9 0 1 1-9-9c2.52 0 4.93 1 6.74 2.74L21 8'/>"
            "<path d='M21 3v5h-5'/>");
    }
    if (name == QLatin1String("check")) {
        return QStringLiteral("<path d='M20 6 9 17l-5-5'/>");
    }
    if (name == QLatin1String("dot")) {
        return QStringLiteral("<circle cx='12' cy='12' r='4' fill='currentColor' stroke='none'/>");
    }
    return QStringLiteral("<circle cx='12' cy='12' r='9'/>");
}

} // namespace

QPixmap UiIcons::pixmap(const QString &name, const QColor &color, int px)
{
    const qreal dpr = qApp ? qApp->devicePixelRatio() : 1.0;
    QPixmap pm(qRound(px * dpr), qRound(px * dpr));
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);

    const bool filled = (name == QLatin1String("play") || name == QLatin1String("dot"));
    const QString svg = QStringLiteral(
                            "<svg xmlns='http://www.w3.org/2000/svg' width='%1' height='%1' viewBox='0 0 24 24' "
                            "fill='%2' stroke='%3' stroke-width='1.8' stroke-linecap='round' stroke-linejoin='round'>"
                            "%4</svg>")
                            .arg(px)
                            .arg(filled ? color.name(QColor::HexRgb) : QStringLiteral("none"),
                                 color.name(QColor::HexRgb),
                                 svgInner(name));
    QSvgRenderer renderer(svg.toUtf8());
    QPainter painter(&pm);
    painter.setRenderHint(QPainter::Antialiasing);
    renderer.render(&painter);
    return pm;
}

QIcon UiIcons::icon(const QString &name, const QColor &color, int px)
{
    return QIcon(pixmap(name, color, px));
}

QPixmap UiIcons::logoMark(int px)
{
    const qreal dpr = qApp ? qApp->devicePixelRatio() : 1.0;
    QPixmap pm(qRound(px * dpr), qRound(px * dpr));
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);

    QPainter painter(&pm);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(QStringLiteral("#3B82F6")));
    painter.drawRoundedRect(QRectF(0, 0, px, px), px * 0.28, px * 0.28);

    const QPixmap glyph = pixmap(QStringLiteral("laptop"), QColor(Qt::white), qRound(px * 0.58));
    const qreal glyphSize = px * 0.58;
    painter.drawPixmap(QRectF((px - glyphSize) / 2.0, (px - glyphSize) / 2.0, glyphSize, glyphSize),
                       glyph,
                       glyph.rect());
    return pm;
}

} // namespace lc
