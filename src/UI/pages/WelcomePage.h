#pragma once

#include "core/Types.h"

#include <QWidget>

namespace lc {

class WelcomePage : public QWidget {
    Q_OBJECT

public:
    explicit WelcomePage(QWidget *parent = nullptr);

signals:
    void deviceTypeChosen(DeviceType type);
};

} // namespace lc
