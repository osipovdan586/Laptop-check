#include "KeyboardTests/KeyboardRawInput.h"

#ifdef Q_OS_WIN
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include <QWidget>

namespace lc {
namespace {

#ifdef Q_OS_WIN
const UINT_PTR kRawInputMagic = 0x4C430001u;

bool parseHidKeyboard(const RAWINPUT &raw,
                      quint32 &scanCode,
                      bool &extended,
                      quint32 &virtualKey,
                      bool &keyDown)
{
    if (raw.header.dwType != RIM_TYPEKEYBOARD) {
        return false;
    }
    const RAWKEYBOARD &kb = raw.data.keyboard;
    keyDown = (kb.Flags & RI_KEY_BREAK) == 0;
    virtualKey = static_cast<quint32>(kb.VKey);
    scanCode = static_cast<quint32>(kb.MakeCode & 0xFFu);
    extended = (kb.Flags & RI_KEY_E0) != 0 || (kb.Flags & RI_KEY_E1) != 0;
    return true;
}
#endif

} // namespace

void KeyboardRawInput::registerDevice(QWidget *window)
{
#ifdef Q_OS_WIN
    if (window == nullptr) {
        return;
    }
    const HWND hwnd = reinterpret_cast<HWND>(window->winId());
    RAWINPUTDEVICE devices[1];
    devices[0].usUsagePage = 0x01;
    devices[0].usUsage = 0x06;
    devices[0].dwFlags = RIDEV_INPUTSINK;
    devices[0].hwndTarget = hwnd;
    RegisterRawInputDevices(devices, 1, sizeof(RAWINPUTDEVICE));
#else
    Q_UNUSED(window);
#endif
}

void KeyboardRawInput::unregisterDevice(QWidget *window)
{
#ifdef Q_OS_WIN
    if (window == nullptr) {
        return;
    }
    const HWND hwnd = reinterpret_cast<HWND>(window->winId());
    RAWINPUTDEVICE devices[1];
    devices[0].usUsagePage = 0x01;
    devices[0].usUsage = 0x06;
    devices[0].dwFlags = RIDEV_REMOVE;
    devices[0].hwndTarget = hwnd;
    RegisterRawInputDevices(devices, 1, sizeof(RAWINPUTDEVICE));
#else
    Q_UNUSED(window);
#endif
}

bool KeyboardRawInput::handleWindowMessage(void *message,
                                           quint32 &scanCode,
                                           bool &extended,
                                           quint32 &virtualKey,
                                           bool &keyDown)
{
#ifdef Q_OS_WIN
    const MSG *msg = static_cast<MSG *>(message);
    if (msg == nullptr || msg->message != WM_INPUT) {
        return false;
    }
    if (msg->wParam != RIM_INPUT && msg->wParam != kRawInputMagic) {
        // RIM_INPUT = 0
    }
    UINT size = 0;
    if (GetRawInputData(const_cast<HRAWINPUT>(reinterpret_cast<HRAWINPUT>(msg->lParam)),
                        RID_INPUT, nullptr, &size, sizeof(RAWINPUTHEADER))
            == static_cast<UINT>(-1)
        || size == 0) {
        return false;
    }
    QByteArray buffer(int(size), Qt::Uninitialized);
    if (GetRawInputData(const_cast<HRAWINPUT>(reinterpret_cast<HRAWINPUT>(msg->lParam)),
                        RID_INPUT, buffer.data(), &size, sizeof(RAWINPUTHEADER))
        != size) {
        return false;
    }
  const RAWINPUT *raw = reinterpret_cast<const RAWINPUT *>(buffer.constData());
    return parseHidKeyboard(*raw, scanCode, extended, virtualKey, keyDown);
#else
    Q_UNUSED(message);
    Q_UNUSED(scanCode);
    Q_UNUSED(extended);
    Q_UNUSED(virtualKey);
    Q_UNUSED(keyDown);
    return false;
#endif
}

} // namespace lc