#include "UI/widgets/KeyboardWidget.h"

#include "i18n/I18n.h"

#include <QApplication>
#include <QEvent>
#include <QHideEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QResizeEvent>
#include <QShowEvent>
#include <QSizePolicy>

#ifdef Q_OS_WIN
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace lc {

KeyboardWidget::KeyboardWidget(QWidget *parent)
    : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_InputMethodEnabled, false);
    setAttribute(Qt::WA_KeyCompression, false);
    setMinimumHeight(420);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    buildLayout();

    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    m_status->setObjectName(QStringLiteral("Muted"));
    m_status->setFocusPolicy(Qt::NoFocus);

    m_finish = new QPushButton(I18n::t("Finish keyboard test"), this);
    m_finish->setFocusPolicy(Qt::NoFocus);
    connect(m_finish, &QPushButton::clicked, this, [this]() {
        stopCapture();
        emit finished();
    });
    updateStatus();
}

KeyboardWidget::~KeyboardWidget()
{
    stopCapture();
}

void KeyboardWidget::reset()
{
    for (KeyCap &cap : m_keys) {
        cap.source = KeyTestSource::None;
    }
    emit progressChanged(progressPercent());
    updateStatus();
    update();
}

int KeyboardWidget::testedCount() const
{
    int count = 0;
    for (const KeyCap &cap : m_keys) {
        if (cap.source != KeyTestSource::None) {
            ++count;
        }
    }
    return count;
}

int KeyboardWidget::totalCount() const
{
    return m_keys.size();
}

int KeyboardWidget::requiredCount() const
{
    int count = 0;
    for (const KeyCap &cap : m_keys) {
        if (cap.spec.required) {
            ++count;
        }
    }
    return count;
}

int KeyboardWidget::requiredTestedCount() const
{
    int count = 0;
    for (const KeyCap &cap : m_keys) {
        if (cap.spec.required && cap.source != KeyTestSource::None) {
            ++count;
        }
    }
    return count;
}

int KeyboardWidget::automaticCount() const
{
    int count = 0;
    for (const KeyCap &cap : m_keys) {
        if (cap.source == KeyTestSource::AutomaticallyDetected) {
            ++count;
        }
    }
    return count;
}

int KeyboardWidget::userReportedCount() const
{
    int count = 0;
    for (const KeyCap &cap : m_keys) {
        if (cap.source == KeyTestSource::UserReported) {
            ++count;
        }
    }
    return count;
}

bool KeyboardWidget::requiredComplete() const
{
    return requiredCount() > 0 && requiredTestedCount() >= requiredCount();
}

int KeyboardWidget::progressPercent() const
{
    const int total = requiredCount();
    if (total <= 0) {
        return 0;
    }
    return static_cast<int>((100.0 * requiredTestedCount()) / total);
}

void KeyboardWidget::addCap(const QString &id, qreal x, qreal y, qreal w, qreal h)
{
    for (const KeyboardPhysicalKey &spec : KeyboardMap::allKeys()) {
        if (spec.id == id) {
            KeyCap cap;
            cap.spec = spec;
            cap.x = x;
            cap.y = y;
            cap.w = w;
            cap.h = h;
            m_index.insert(id, m_keys.size());
            m_keys.push_back(cap);
            return;
        }
    }
}

void KeyboardWidget::buildLayout()
{
    m_keys.clear();
    m_index.clear();

    addCap(QStringLiteral("Escape"), 0, 0);
    const char *fkeys[] = {"F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12"};
    for (int i = 0; i < 12; ++i) {
        addCap(QString::fromLatin1(fkeys[i]), 1.2 + i, 0);
    }
    addCap(QStringLiteral("PrintScreen"), 13.6, 0, 1.1);
    addCap(QStringLiteral("ScrollLock"), 14.8, 0, 1.1);
    addCap(QStringLiteral("Pause"), 16.0, 0, 1.2);

    const char *row1[] = {"Grave", "Digit1", "Digit2", "Digit3", "Digit4", "Digit5", "Digit6",
                          "Digit7", "Digit8", "Digit9", "Digit0", "Minus", "Equal"};
    for (int i = 0; i < 13; ++i) {
        addCap(QString::fromLatin1(row1[i]), i, 1.3);
    }
    addCap(QStringLiteral("Backspace"), 13, 1.3, 2.0);
    addCap(QStringLiteral("Insert"), 15.4, 1.3, 0.9);
    addCap(QStringLiteral("Home"), 16.4, 1.3, 0.9);
    addCap(QStringLiteral("PageUp"), 17.4, 1.3, 0.9);

    addCap(QStringLiteral("Tab"), 0, 2.4, 1.5);
    const char *row2[] = {"KeyQ", "KeyW", "KeyE", "KeyR", "KeyT", "KeyY", "KeyU", "KeyI",
                          "KeyO", "KeyP", "BracketLeft", "BracketRight"};
    for (int i = 0; i < 12; ++i) {
        addCap(QString::fromLatin1(row2[i]), 1.5 + i, 2.4);
    }
    addCap(QStringLiteral("Backslash"), 13.5, 2.4, 1.5);
    addCap(QStringLiteral("Delete"), 15.4, 2.4, 0.9);
    addCap(QStringLiteral("End"), 16.4, 2.4, 0.9);
    addCap(QStringLiteral("PageDown"), 17.4, 2.4, 0.9);

    addCap(QStringLiteral("CapsLock"), 0, 3.5, 1.8);
    const char *row3[] = {"KeyA", "KeyS", "KeyD", "KeyF", "KeyG", "KeyH", "KeyJ", "KeyK",
                          "KeyL", "Semicolon", "Apostrophe"};
    for (int i = 0; i < 11; ++i) {
        addCap(QString::fromLatin1(row3[i]), 1.8 + i, 3.5);
    }
    addCap(QStringLiteral("Enter"), 12.8, 3.5, 2.2);

    addCap(QStringLiteral("ShiftLeft"), 0, 4.6, 2.2);
    const char *row4[] = {"KeyZ", "KeyX", "KeyC", "KeyV", "KeyB", "KeyN", "KeyM",
                          "Comma", "Period", "Slash"};
    for (int i = 0; i < 10; ++i) {
        addCap(QString::fromLatin1(row4[i]), 2.2 + i, 4.6);
    }
    addCap(QStringLiteral("ShiftRight"), 12.2, 4.6, 2.8);

    addCap(QStringLiteral("CtrlLeft"), 0, 5.7, 1.4);
    addCap(QStringLiteral("WinLeft"), 1.4, 5.7, 1.3);
    addCap(QStringLiteral("AltLeft"), 2.7, 5.7, 1.3);
    addCap(QStringLiteral("Space"), 4.0, 5.7, 6.2);
    addCap(QStringLiteral("AltRight"), 10.2, 5.7, 1.3);
    addCap(QStringLiteral("CtrlRight"), 11.5, 5.7, 1.5);
    addCap(QStringLiteral("Left"), 13.2, 5.7, 0.9);
    addCap(QStringLiteral("Up"), 14.2, 5.15, 0.9);
    addCap(QStringLiteral("Down"), 14.2, 5.7, 0.9);
    addCap(QStringLiteral("Right"), 15.2, 5.7, 0.9);

    addCap(QStringLiteral("NumLock"), 18.6, 1.3, 0.9);
    addCap(QStringLiteral("NumDiv"), 19.6, 1.3, 0.9);
    addCap(QStringLiteral("NumMul"), 20.6, 1.3, 0.9);
    addCap(QStringLiteral("NumSub"), 21.6, 1.3, 0.9);
    addCap(QStringLiteral("Num7"), 18.6, 2.4, 0.9);
    addCap(QStringLiteral("Num8"), 19.6, 2.4, 0.9);
    addCap(QStringLiteral("Num9"), 20.6, 2.4, 0.9);
    addCap(QStringLiteral("NumAdd"), 21.6, 2.4, 0.9, 2.1);
    addCap(QStringLiteral("Num4"), 18.6, 3.5, 0.9);
    addCap(QStringLiteral("Num5"), 19.6, 3.5, 0.9);
    addCap(QStringLiteral("Num6"), 20.6, 3.5, 0.9);
    addCap(QStringLiteral("Num1"), 18.6, 4.6, 0.9);
    addCap(QStringLiteral("Num2"), 19.6, 4.6, 0.9);
    addCap(QStringLiteral("Num3"), 20.6, 4.6, 0.9);
    addCap(QStringLiteral("NumEnter"), 21.6, 4.6, 0.9, 2.1);
    addCap(QStringLiteral("Num0"), 18.6, 5.7, 1.9);
    addCap(QStringLiteral("NumDecimal"), 20.6, 5.7, 0.9);
}

QRect KeyboardWidget::keyboardArea() const
{
    const int chrome = 88;
    return QRect(0, 0, width(), qMax(120, height() - chrome));
}

QRectF KeyboardWidget::keyRect(const KeyCap &cap) const
{
    const QRect area = keyboardArea();
    const qreal margin = 10;
    const qreal gap = 4;
    const qreal cols = 22.8;
    const qreal rows = 7.0;
    const qreal unitW = (area.width() - margin * 2 - gap * (cols - 1)) / cols;
    const qreal unitH = (area.height() - margin * 2 - gap * (rows - 1)) / rows;
    return QRectF(margin + cap.x * (unitW + gap),
                  margin + cap.y * (unitH + gap),
                  cap.w * unitW + (cap.w - 1) * gap,
                  cap.h * unitH + (cap.h - 1) * gap);
}

void KeyboardWidget::layoutChrome()
{
    const int buttonH = 34;
    const int statusH = 40;
    const int margin = 10;
    if (m_status != nullptr) {
        m_status->setGeometry(margin, height() - buttonH - statusH - 12, width() - margin * 2, statusH);
    }
    if (m_finish != nullptr) {
        m_finish->setGeometry(margin, height() - buttonH - 6, width() - margin * 2, buttonH);
    }
}

void KeyboardWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    layoutChrome();
}

void KeyboardWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), QColor("#121722"));

    for (const KeyCap &cap : m_keys) {
        const QRectF rect = keyRect(cap);
        const bool tested = cap.source != KeyTestSource::None;
        const bool user = cap.source == KeyTestSource::UserReported;
        QColor border = tested ? QColor("#3DDC97") : QColor("#334056");
        QColor fill = tested ? QColor("#1B3A2C") : QColor("#1C2330");
        if (user) {
            border = QColor("#F5C15A");
            fill = QColor("#3A3220");
        }
        if (!cap.spec.required && !tested) {
            fill = QColor("#161B24");
            border = QColor("#2A3344");
        }
        painter.setPen(QPen(border, 1.2));
        painter.setBrush(fill);
        painter.drawRoundedRect(rect, 6, 6);
        painter.setPen(tested ? (user ? QColor("#FFE7B0") : QColor("#D9FFE9")) : QColor("#D5DDEA"));
        QFont font = painter.font();
        font.setPixelSize(qMax(9, int(rect.height() * 0.32)));
        painter.setFont(font);
        painter.drawText(rect, Qt::AlignCenter, cap.spec.label);
    }
}

int KeyboardWidget::indexById(const QString &id) const
{
    return m_index.value(id, -1);
}

bool KeyboardWidget::markKey(const QString &id, KeyTestSource source)
{
    const int index = indexById(id);
    if (index < 0) {
        return false;
    }
    KeyCap &cap = m_keys[index];
    if (cap.source == KeyTestSource::AutomaticallyDetected) {
        return false;
    }
    if (cap.source == KeyTestSource::UserReported && source == KeyTestSource::UserReported) {
        return false;
    }
    cap.source = source;
    emit progressChanged(progressPercent());
    updateStatus();
    update();
    return true;
}

bool KeyboardWidget::handlePhysicalKey(quint32 scanCode, bool extended, quint32 virtualKey, int qtKey)
{
    const auto resolved = KeyboardMap::resolve(scanCode, extended, virtualKey, qtKey);
    if (!resolved.has_value()) {
        return false;
    }
    return markKey(resolved->id, KeyTestSource::AutomaticallyDetected);
}

bool KeyboardWidget::markKeyManually(const QString &id)
{
    return markKey(id, KeyTestSource::UserReported);
}

void KeyboardWidget::handleQtKey(QKeyEvent *event, bool down)
{
    if (!down || event->isAutoRepeat()) {
        return;
    }
    const quint32 scan = event->nativeScanCode();
    const bool extended = (scan & 0x100u) != 0;
    handlePhysicalKey(scan, extended, event->nativeVirtualKey(), event->key());
}

void KeyboardWidget::keyPressEvent(QKeyEvent *event)
{
    handleQtKey(event, true);
    event->accept();
}

void KeyboardWidget::keyReleaseEvent(QKeyEvent *event)
{
    if (!event->isAutoRepeat()) {
        const int key = event->key();
        if (key == Qt::Key_Print || key == Qt::Key_Pause || key == Qt::Key_Meta) {
            handleQtKey(event, true);
        }
    }
    event->accept();
}

void KeyboardWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        return;
    }
    for (const KeyCap &cap : m_keys) {
        if (keyRect(cap).contains(event->position())) {
            if (cap.source == KeyTestSource::None) {
                markKeyManually(cap.spec.id);
            }
            return;
        }
    }
    setFocus(Qt::MouseFocusReason);
}

void KeyboardWidget::startCapture()
{
    if (m_captureActive) {
        grabKeyboard();
        setFocus(Qt::OtherFocusReason);
        return;
    }
    m_captureActive = true;
    if (!m_filterInstalled) {
        qApp->installEventFilter(this);
        m_filterInstalled = true;
    }
    grabKeyboard();
    setFocus(Qt::OtherFocusReason);
}

void KeyboardWidget::stopCapture()
{
    if (m_filterInstalled) {
        qApp->removeEventFilter(this);
        m_filterInstalled = false;
    }
    if (m_captureActive) {
        releaseKeyboard();
    }
    m_captureActive = false;
}

void KeyboardWidget::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    layoutChrome();
    startCapture();
}

void KeyboardWidget::hideEvent(QHideEvent *event)
{
    stopCapture();
    QWidget::hideEvent(event);
}

void KeyboardWidget::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (!m_captureActive) {
        return;
    }
    if (event->type() == QEvent::ActivationChange && isActiveWindow()) {
        grabKeyboard();
        setFocus(Qt::OtherFocusReason);
    }
}

bool KeyboardWidget::event(QEvent *event)
{
    if (m_captureActive && event->type() == QEvent::ShortcutOverride) {
        event->accept();
        return true;
    }
    return QWidget::event(event);
}

bool KeyboardWidget::eventFilter(QObject *watched, QEvent *event)
{
    if (!m_captureActive) {
        return QWidget::eventFilter(watched, event);
    }
    if (event->type() == QEvent::ShortcutOverride) {
        event->accept();
        return true;
    }
    if (event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        const bool down = event->type() == QEvent::KeyPress;
        if (down) {
            handleQtKey(keyEvent, true);
        } else {
            const int key = keyEvent->key();
            if (key == Qt::Key_Print || key == Qt::Key_Pause || key == Qt::Key_Meta) {
                handleQtKey(keyEvent, true);
            }
        }
        return true;
    }
    return QWidget::eventFilter(watched, event);
}

void KeyboardWidget::ingestWindowsMessage(void *message)
{
#ifdef Q_OS_WIN
    const MSG *msg = static_cast<MSG *>(message);
    if (msg == nullptr) {
        return;
    }
    if (msg->message != WM_KEYDOWN && msg->message != WM_SYSKEYDOWN
        && msg->message != WM_KEYUP && msg->message != WM_SYSKEYUP) {
        return;
    }
    const bool down = msg->message == WM_KEYDOWN || msg->message == WM_SYSKEYDOWN;
    const bool wasDown = (msg->lParam & (1 << 30)) != 0;
    if (down && wasDown) {
        return;
    }
    const quint32 scan = (static_cast<quint32>(msg->lParam) >> 16) & 0xFFu;
    const bool extended = (msg->lParam & (1 << 24)) != 0;
    const quint32 vk = static_cast<quint32>(msg->wParam);
    if (down || vk == VK_SNAPSHOT || vk == VK_PAUSE || vk == VK_LWIN || vk == VK_RWIN) {
        handlePhysicalKey(scan, extended, vk, 0);
    }
#else
    Q_UNUSED(message);
#endif
}

bool KeyboardWidget::nativeEvent(const QByteArray &eventType, void *message, qintptr *result)
{
#ifdef Q_OS_WIN
    if (m_captureActive
        && (eventType == QByteArrayLiteral("windows_generic_MSG")
            || eventType == QByteArrayLiteral("windows_dispatcher_MSG"))) {
        const MSG *msg = static_cast<MSG *>(message);
        if (msg != nullptr
            && (msg->message == WM_KEYDOWN || msg->message == WM_SYSKEYDOWN
                || msg->message == WM_KEYUP || msg->message == WM_SYSKEYUP)) {
            ingestWindowsMessage(message);
            if (result != nullptr) {
                *result = 1;
            }
            return true;
        }
    }
#else
    Q_UNUSED(eventType);
    Q_UNUSED(message);
    Q_UNUSED(result);
#endif
    return QWidget::nativeEvent(eventType, message, result);
}

void KeyboardWidget::updateStatus()
{
    if (m_status == nullptr) {
        return;
    }
    QString text = I18n::t("Main keys: %1 of %2. AUTOMATIC: %3. USER_REPORTED: %4.")
                       .arg(requiredTestedCount())
                       .arg(requiredCount())
                       .arg(automaticCount())
                       .arg(userReportedCount());
    if (requiredComplete()) {
        text += QLatin1Char(' ') + I18n::t("Main key check complete.");
    } else {
        text += QLatin1Char(' ') + I18n::t(
            "If a key was pressed but did not light up, click it on the layout — that is USER_REPORTED.");
    }
    m_status->setText(text);
}

} // namespace lc
