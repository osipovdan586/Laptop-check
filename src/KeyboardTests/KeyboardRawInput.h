#pragma once

#include <QWidget>

namespace lc {

class KeyboardRawInput {
public:
    static void registerDevice(QWidget *window);
    static void unregisterDevice(QWidget *window);
    static bool handleWindowMessage(void *message,
                                    quint32 &scanCode,
                                    bool &extended,
                                    quint32 &virtualKey,
                                    bool &keyDown);
};

} // namespace lc