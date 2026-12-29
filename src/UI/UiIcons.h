#pragma once

#include <QColor>
#include <QIcon>
#include <QPixmap>
#include <QString>

namespace lc {

class UiIcons {
public:
    static QPixmap pixmap(const QString &name, const QColor &color, int px = 18);
    static QIcon icon(const QString &name, const QColor &color, int px = 18);
    static QPixmap logoMark(int px = 36);
};

} // namespace lc
