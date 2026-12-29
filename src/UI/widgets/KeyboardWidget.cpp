#include "UI/widgets/KeyboardWidget.h"

#include "KeyboardTests/KeyboardRawInput.h"
#include "i18n/I18n.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QResizeEvent>
#include <QShowEvent>
#include <QSizePolicy>
#include <QVBoxLayout>

#ifdef Q_OS_WIN
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace lc {
namespace {

constexpr qreal kCols = 23.0;
constexpr qreal kRows = 6.8;

} // namespace

KeyboardWidget::KeyboardWidget(QWidget *parent)
    : QWidget(parent)
{
    m_options = KeyboardLayout::optionsForFormat(KeyboardFormat::Laptop);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_InputMethodEnabled, false);
    setAttribute(Qt::WA_KeyCompression, false);
    setMinimumHeight(520);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(8);

    auto *toolbar = new QHBoxLayout;
    toolbar->setSpacing(8);
    m_formatCombo = new QComboBox;
    for (KeyboardFormat fmt : KeyboardLayout::selectableFormats()) {
        m_formatCombo->addItem(KeyboardLayout::formatLabel(fmt), static_cast<int>(fmt));
    }
    m_formatCombo->setCurrentIndex(m_formatCombo->findData(static_cast<int>(m_options.format)));

    m_stdCombo = new QComboBox;
    m_stdCombo->addItem(QStringLiteral("ANSI"), static_cast<int>(KeyboardStd::ANSI));
    m_stdCombo->addItem(QStringLiteral("ISO"), static_cast<int>(KeyboardStd::ISO));

    toolbar->addWidget(new QLabel(I18n::t("Layout")));
    toolbar->addWidget(m_formatCombo, 1);
    toolbar->addWidget(m_stdCombo);

    m_customPanel = new QWidget;
    auto *custom = new QGridLayout(m_customPanel);
    custom->setContentsMargins(0, 0, 0, 0);
    m_fnRow = new QCheckBox(I18n::t("Function row (F1–F12)"));
    m_mainBlock = new QCheckBox(I18n::t("Main block"));
    m_navigation = new QCheckBox(I18n::t("Navigation"));
    m_arrows = new QCheckBox(I18n::t("Arrow cluster"));
    m_numPad = new QCheckBox(I18n::t("NumPad"));
    m_additional = new QCheckBox(I18n::t("Additional keys"));
    custom->addWidget(m_fnRow, 0, 0);
    custom->addWidget(m_mainBlock, 0, 1);
    custom->addWidget(m_navigation, 1, 0);
    custom->addWidget(m_arrows, 1, 1);
    custom->addWidget(m_numPad, 2, 0);
    custom->addWidget(m_additional, 2, 1);
    m_customPanel->setVisible(false);

    m_stats = new QLabel;
    m_stats->setObjectName(QStringLiteral("Muted"));
    m_stats->setWordWrap(true);

    m_status = new QLabel;
    m_status->setWordWrap(true);
    m_status->setObjectName(QStringLiteral("Muted"));

    m_finish = new QPushButton(I18n::t("Finish keyboard test"));
    m_finish->setFocusPolicy(Qt::NoFocus);
    connect(m_finish, &QPushButton::clicked, this, [this]() {
        stopCapture();
        emit finished();
    });

    m_controls = new QWidget;
    auto *controlsLayout = new QVBoxLayout(m_controls);
    controlsLayout->setContentsMargins(8, 0, 8, 8);
    controlsLayout->addLayout(toolbar);
    controlsLayout->addWidget(m_customPanel);
    controlsLayout->addWidget(m_stats);
    controlsLayout->addWidget(m_status);
    controlsLayout->addWidget(m_finish);

    root->addStretch(1);
    root->addWidget(m_controls, 0);

    connect(m_formatCombo, &QComboBox::currentIndexChanged, this, [this]() { rebuildFromOptions(); });
    connect(m_stdCombo, &QComboBox::currentIndexChanged, this, [this]() { rebuildFromOptions(); });
    for (QCheckBox *box : {m_fnRow, m_mainBlock, m_navigation, m_arrows, m_numPad, m_additional}) {
        connect(box, &QCheckBox::toggled, this, [this]() { rebuildFromOptions(); });
    }

    rebuildFromOptions();
}

KeyboardWidget::~KeyboardWidget()
{
    stopCapture();
}

void KeyboardWidget::rebuildFromOptions()
{
    const auto fmt = static_cast<KeyboardFormat>(m_formatCombo->currentData().toInt());
    m_options = KeyboardLayout::optionsForFormat(fmt);
    m_options.format = fmt;
    m_options.standard = static_cast<KeyboardStd>(m_stdCombo->currentData().toInt());
    m_customPanel->setVisible(fmt == KeyboardFormat::Custom);
    if (fmt == KeyboardFormat::Custom) {
        m_options.functionRow = m_fnRow->isChecked();
        m_options.mainBlock = m_mainBlock->isChecked();
        m_options.navigation = m_navigation->isChecked();
        m_options.arrows = m_arrows->isChecked();
        m_options.numPad = m_numPad->isChecked();
        m_options.additional = m_additional->isChecked();
    } else {
        m_fnRow->setChecked(m_options.functionRow);
        m_mainBlock->setChecked(m_options.mainBlock);
        m_navigation->setChecked(m_options.navigation);
        m_arrows->setChecked(m_options.arrows);
        m_numPad->setChecked(m_options.numPad);
        m_additional->setChecked(m_options.additional);
    }

    m_layoutIds.clear();
    for (const QString &id : KeyboardLayout::visibleKeyIds(m_options)) {
        m_layoutIds.insert(id);
    }
    m_requiredIds = KeyboardLayout::requiredKeyIds(m_options);
    buildLayout();
    updateStatus();
    update();
}

QString KeyboardWidget::layoutSummary() const
{
    return QStringLiteral("%1 (%2)")
        .arg(KeyboardLayout::formatLabel(m_options.format),
             m_options.standard == KeyboardStd::ISO ? QStringLiteral("ISO") : QStringLiteral("ANSI"));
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
        if (cap.source != KeyTestSource::None && cap.source != KeyTestSource::Problematic) {
            ++count;
        }
        if (cap.source == KeyTestSource::Problematic) {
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
    return m_requiredIds.size();
}

bool KeyboardWidget::isLayoutKey(const QString &id) const
{
    return m_layoutIds.contains(id);
}

bool KeyboardWidget::isRequiredKey(const QString &id) const
{
    return m_requiredIds.contains(id);
}

int KeyboardWidget::requiredTestedCount() const
{
    int count = 0;
    for (const QString &id : m_requiredIds) {
        const int idx = indexById(id);
        if (idx < 0) {
            continue;
        }
        const KeyCap &cap = m_keys[idx];
        if (cap.source != KeyTestSource::None) {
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

int KeyboardWidget::notTestedCount() const
{
    int count = 0;
    for (const KeyCap &cap : m_keys) {
        if (cap.source == KeyTestSource::None) {
            ++count;
        }
    }
    return count;
}

int KeyboardWidget::problematicCount() const
{
    int count = 0;
    for (const KeyCap &cap : m_keys) {
        if (cap.source == KeyTestSource::Problematic) {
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
    if (!isLayoutKey(id)) {
        return;
    }
    for (const KeyboardPhysicalKey &spec : KeyboardMap::allKeys()) {
        if (spec.id != id) {
            continue;
        }
        KeyCap cap;
        cap.spec = spec;
        cap.x = x;
        cap.y = y;
        cap.w = w;
        cap.h = h;
        cap.layoutRequired = isRequiredKey(id);
        m_index.insert(id, m_keys.size());
        m_keys.push_back(cap);
        return;
    }
}

void KeyboardWidget::buildLayout()
{
    m_keys.clear();
    m_index.clear();

    if (!m_options.numPad) {
        addCap(QStringLiteral("Escape"), 0, 0);
        const char *fkeys[] = {"F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12"};
        for (int i = 0; i < 12; ++i) {
            addCap(QString::fromLatin1(fkeys[i]), 1.15 + i, 0);
        }
        addCap(QStringLiteral("PrintScreen"), 13.6, 0, 1.0);
        addCap(QStringLiteral("ScrollLock"), 14.7, 0, 1.0);
        addCap(QStringLiteral("Pause"), 15.8, 0, 1.1);
    } else {
        addCap(QStringLiteral("Escape"), 0, 0);
        const char *fkeys[] = {"F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12"};
        for (int i = 0; i < 12; ++i) {
            addCap(QString::fromLatin1(fkeys[i]), 1.2 + i, 0);
        }
    }

    const char *row1[] = {"Grave", "Digit1", "Digit2", "Digit3", "Digit4", "Digit5", "Digit6",
                          "Digit7", "Digit8", "Digit9", "Digit0", "Minus", "Equal"};
    for (int i = 0; i < 13; ++i) {
        addCap(QString::fromLatin1(row1[i]), i, 1.15);
    }
    addCap(QStringLiteral("Backspace"), 13, 1.15, 2.0);
    addCap(QStringLiteral("Insert"), 15.5, 1.15, 0.95);
    addCap(QStringLiteral("Home"), 16.55, 1.15, 0.95);
    addCap(QStringLiteral("PageUp"), 17.6, 1.15, 0.95);

    addCap(QStringLiteral("Tab"), 0, 2.2, 1.5);
    const char *row2[] = {"KeyQ", "KeyW", "KeyE", "KeyR", "KeyT", "KeyY", "KeyU", "KeyI",
                          "KeyO", "KeyP", "BracketLeft", "BracketRight"};
    for (int i = 0; i < 12; ++i) {
        addCap(QString::fromLatin1(row2[i]), 1.55 + i, 2.2);
    }
    addCap(QStringLiteral("Backslash"), 13.55, 2.2, 1.45);
    addCap(QStringLiteral("IntlBackslash"), 1.2, 4.35, 0.8);
    addCap(QStringLiteral("Delete"), 15.5, 2.2, 0.95);
    addCap(QStringLiteral("End"), 16.55, 2.2, 0.95);
    addCap(QStringLiteral("PageDown"), 17.6, 2.2, 0.95);

    addCap(QStringLiteral("CapsLock"), 0, 3.25, 1.8);
    const char *row3[] = {"KeyA", "KeyS", "KeyD", "KeyF", "KeyG", "KeyH", "KeyJ", "KeyK",
                          "KeyL", "Semicolon", "Apostrophe"};
    for (int i = 0; i < 11; ++i) {
        addCap(QString::fromLatin1(row3[i]), 1.85 + i, 3.25);
    }
    addCap(QStringLiteral("Enter"), 12.85, 3.25, 2.15);

    addCap(QStringLiteral("ShiftLeft"), 0, 4.35, 2.15);
    const char *row4[] = {"KeyZ", "KeyX", "KeyC", "KeyV", "KeyB", "KeyN", "KeyM",
                          "Comma", "Period", "Slash"};
    for (int i = 0; i < 10; ++i) {
        addCap(QString::fromLatin1(row4[i]), 2.2 + i, 4.35);
    }
    addCap(QStringLiteral("ShiftRight"), 12.2, 4.35, 2.8);

    addCap(QStringLiteral("CtrlLeft"), 0, 5.45, 1.35);
    addCap(QStringLiteral("WinLeft"), 1.4, 5.45, 1.2);
    addCap(QStringLiteral("AltLeft"), 2.65, 5.45, 1.2);
    addCap(QStringLiteral("Space"), 3.9, 5.45, 6.0);
    addCap(QStringLiteral("AltRight"), 10.0, 5.45, 1.2);
    addCap(QStringLiteral("WinRight"), 11.25, 5.45, 1.2);
    addCap(QStringLiteral("Menu"), 12.5, 5.45, 1.0);
    addCap(QStringLiteral("CtrlRight"), 13.55, 5.45, 1.35);

    addCap(QStringLiteral("Up"), 16.55, 4.85, 0.95);
    addCap(QStringLiteral("Left"), 15.55, 5.45, 0.95);
    addCap(QStringLiteral("Down"), 16.55, 5.45, 0.95);
    addCap(QStringLiteral("Right"), 17.6, 5.45, 0.95);

    if (m_options.numPad) {
        addCap(QStringLiteral("NumLock"), 19.0, 1.15, 0.95);
        addCap(QStringLiteral("NumDiv"), 20.0, 1.15, 0.95);
        addCap(QStringLiteral("NumMul"), 21.0, 1.15, 0.95);
        addCap(QStringLiteral("NumSub"), 22.0, 1.15, 0.95);
        addCap(QStringLiteral("Num7"), 19.0, 2.2, 0.95);
        addCap(QStringLiteral("Num8"), 20.0, 2.2, 0.95);
        addCap(QStringLiteral("Num9"), 21.0, 2.2, 0.95);
        addCap(QStringLiteral("NumAdd"), 22.0, 2.2, 0.95, 2.0);
        addCap(QStringLiteral("Num4"), 19.0, 3.25, 0.95);
        addCap(QStringLiteral("Num5"), 20.0, 3.25, 0.95);
        addCap(QStringLiteral("Num6"), 21.0, 3.25, 0.95);
        addCap(QStringLiteral("Num1"), 19.0, 4.35, 0.95);
        addCap(QStringLiteral("Num2"), 20.0, 4.35, 0.95);
        addCap(QStringLiteral("Num3"), 21.0, 4.35, 0.95);
        addCap(QStringLiteral("NumEnter"), 22.0, 4.35, 0.95, 2.05);
        addCap(QStringLiteral("Num0"), 19.0, 5.45, 1.95);
        addCap(QStringLiteral("NumDecimal"), 21.0, 5.45, 0.95);
    }
}

QRect KeyboardWidget::keyboardArea() const
{
    const int bottom = m_controls != nullptr ? m_controls->height() : 180;
    return QRect(0, 0, width(), qMax(220, height() - bottom - 8));
}

QRectF KeyboardWidget::keyRect(const KeyCap &cap) const
{
    const QRect area = keyboardArea();
    const qreal margin = 8;
    const qreal gap = 3;
    const qreal cols = m_options.numPad ? kCols : 18.8;
    const qreal rows = kRows;
    const qreal unitW = (area.width() - margin * 2 - gap * (cols - 1)) / cols;
    const qreal unitH = (area.height() - margin * 2 - gap * (rows - 1)) / rows;
    return QRectF(margin + cap.x * (unitW + gap),
                  margin + cap.y * (unitH + gap),
                  cap.w * unitW + (cap.w - 1) * gap,
                  cap.h * unitH + (cap.h - 1) * gap);
}

void KeyboardWidget::layoutChrome()
{
    m_finish->setMaximumWidth(width());
}

void KeyboardWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    layoutChrome();
    update();
}

void KeyboardWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QRect area = keyboardArea();
    painter.fillRect(area, QColor(QStringLiteral("#0B0D12")));

    painter.setPen(QColor(QStringLiteral("#374151")));
    painter.drawText(area.adjusted(12, 6, -12, -6),
                     Qt::AlignTop | Qt::AlignLeft,
                     I18n::t("Function Row"));
    painter.drawText(area.adjusted(12, area.height() * 0.16, -area.width() * 0.24, -6),
                     Qt::AlignTop | Qt::AlignLeft,
                     I18n::t("Main Block"));
    painter.drawText(area.adjusted(area.width() * 0.7, area.height() * 0.16, -12, -area.height() * 0.35),
                     Qt::AlignTop | Qt::AlignLeft,
                     I18n::t("Navigation"));
    painter.drawText(area.adjusted(area.width() * 0.7, area.height() * 0.62, -12, -6),
                     Qt::AlignTop | Qt::AlignLeft,
                     I18n::t("Arrow Cluster"));
    if (m_options.numPad) {
        painter.drawText(area.adjusted(area.width() * 0.78, 6, -6, -6),
                         Qt::AlignTop | Qt::AlignLeft,
                         I18n::t("NumPad"));
    }

    for (const KeyCap &cap : m_keys) {
        const QRectF rect = keyRect(cap);
        QColor border(QStringLiteral("#3A4454"));
        QColor fill(QStringLiteral("#151A24"));
        QColor text(QStringLiteral("#9CA3AF"));
        switch (cap.source) {
        case KeyTestSource::AutomaticallyDetected:
            border = QColor(QStringLiteral("#10B981"));
            fill = QColor(QStringLiteral("#0F2A22"));
            text = QColor(QStringLiteral("#D1FAE5"));
            break;
        case KeyTestSource::UserReported:
            border = QColor(QStringLiteral("#3B82F6"));
            fill = QColor(QStringLiteral("#16243D"));
            text = QColor(QStringLiteral("#DBEAFE"));
            break;
        case KeyTestSource::Problematic:
            border = QColor(QStringLiteral("#EF4444"));
            fill = QColor(QStringLiteral("#2D1518"));
            text = QColor(QStringLiteral("#FECDD3"));
            break;
        case KeyTestSource::None:
            break;
        }
        if (!cap.layoutRequired && cap.source == KeyTestSource::None) {
            fill = QColor(QStringLiteral("#10141C"));
            border = QColor(QStringLiteral("#2A3344"));
            text = QColor(QStringLiteral("#6B7280"));
        }
        painter.setPen(QPen(border, 1.2));
        painter.setBrush(fill);
        painter.drawRoundedRect(rect, 5, 5);
        QFont font = painter.font();
        font.setPixelSize(qMax(8, int(rect.height() * 0.28)));
        painter.setFont(font);
        painter.setPen(text);
        painter.drawText(rect, Qt::AlignCenter, cap.spec.label);
    }
}

int KeyboardWidget::indexById(const QString &id) const
{
    return m_index.value(id, -1);
}

bool KeyboardWidget::markKey(const QString &id, KeyTestSource source)
{
    if (!isLayoutKey(id)) {
        return false;
    }
    const int index = indexById(id);
    if (index < 0) {
        return false;
    }
    KeyCap &cap = m_keys[index];
    if (source == KeyTestSource::UserReported) {
        cap.source = KeyTestSource::UserReported;
    } else if (source == KeyTestSource::Problematic) {
        cap.source = KeyTestSource::Problematic;
    } else if (source == KeyTestSource::AutomaticallyDetected) {
        if (cap.source == KeyTestSource::UserReported || cap.source == KeyTestSource::Problematic) {
            return false;
        }
        if (cap.source == KeyTestSource::AutomaticallyDetected) {
            return false;
        }
        cap.source = KeyTestSource::AutomaticallyDetected;
    }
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

bool KeyboardWidget::markKeyProblematic(const QString &id)
{
    return markKey(id, KeyTestSource::Problematic);
}

void KeyboardWidget::ingestPhysical(quint32 scanCode, bool extended, quint32 virtualKey, int qtKey, bool down)
{
    if (!down || !m_captureActive) {
        return;
    }
    quint8 scan = 0;
    bool ext = extended;
    if (scanCode <= 0xFFu) {
        scan = static_cast<quint8>(scanCode);
    } else {
        KeyboardMap::decodeScanCode(scanCode, scan, ext);
    }
    const quint32 token = KeyboardMap::physicalKeyToken(scan, ext);
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (token == m_lastAutoToken && now - m_lastAutoMs < 35) {
        return;
    }
    if (handlePhysicalKey(scanCode, ext, virtualKey, qtKey)) {
        m_lastAutoToken = token;
        m_lastAutoMs = now;
    }
}

void KeyboardWidget::handleQtKey(QKeyEvent *event, bool down)
{
    if (!down || event->isAutoRepeat()) {
        return;
    }
    quint8 scan = 0;
    bool extended = false;
    KeyboardMap::decodeScanCode(event->nativeScanCode(), scan, extended);
    ingestPhysical(scan, extended, event->nativeVirtualKey(), event->key(), true);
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
    for (const KeyCap &cap : m_keys) {
        if (!keyRect(cap).contains(event->position())) {
            continue;
        }
        if (event->button() == Qt::RightButton) {
            markKeyProblematic(cap.spec.id);
        } else if (event->button() == Qt::LeftButton) {
            markKeyManually(cap.spec.id);
        }
        return;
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
    KeyboardRawInput::registerDevice(window());
    grabKeyboard();
    setFocus(Qt::OtherFocusReason);
}

void KeyboardWidget::stopCapture()
{
    KeyboardRawInput::unregisterDevice(window());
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
    Q_UNUSED(watched);
    if (!m_captureActive) {
        return QWidget::eventFilter(watched, event);
    }
    if (event->type() == QEvent::ShortcutOverride) {
        event->accept();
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
        ingestPhysical(scan, extended, vk, 0, down || vk == VK_SNAPSHOT || vk == VK_PAUSE);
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
        quint32 scan = 0;
        bool extended = false;
        quint32 vk = 0;
        bool down = false;
        if (KeyboardRawInput::handleWindowMessage(message, scan, extended, vk, down)) {
            ingestPhysical(scan, extended, vk, 0, down);
            if (result != nullptr) {
                *result = 0;
            }
            return false;
        }
        const MSG *msg = static_cast<MSG *>(message);
        if (msg != nullptr
            && (msg->message == WM_KEYDOWN || msg->message == WM_SYSKEYDOWN
                || msg->message == WM_KEYUP || msg->message == WM_SYSKEYUP)) {
            ingestWindowsMessage(message);
            if (result != nullptr) {
                *result = 0;
            }
            return false;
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
    if (m_stats != nullptr) {
        m_stats->setText(I18n::t("Total keys: %1 · AUTOMATIC: %2 · USER_REPORTED: %3 · NOT TESTED: %4%5")
                             .arg(totalCount())
                             .arg(automaticCount())
                             .arg(userReportedCount())
                             .arg(notTestedCount())
                             .arg(problematicCount() > 0
                                      ? I18n::t(" · PROBLEMATIC: %1", QString::number(problematicCount()))
                                      : QString()));
    }
    if (m_status == nullptr) {
        return;
    }
    QString text = I18n::t("Layout: %1. Required keys: %2 of %3.%4")
                       .arg(layoutSummary())
                       .arg(requiredTestedCount())
                       .arg(requiredCount())
                       .arg(problematicCount() > 0
                                ? QLatin1Char(' ')
                                      + I18n::t("Some keys are marked problematic (right click on the layout).")
                                : QString());
    if (requiredComplete()) {
        text += QLatin1Char(' ') + I18n::t("Required keys for this layout are covered.");
    } else {
        text += QLatin1Char(' ') + I18n::t(
            "Left click marks USER_REPORTED. Physical presses are AUTOMATIC. Missing keys on this layout do not fail the test.");
    }
    m_status->setText(text);
}

} // namespace lc