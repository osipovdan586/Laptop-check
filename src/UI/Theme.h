#pragma once

#include <QString>

class QWidget;

namespace lc {

class Theme {
public:
    static QString styleSheet();
    static void applyApplicationFont();
    static void applyTabularNums(QWidget *widget);
};

} // namespace lc
