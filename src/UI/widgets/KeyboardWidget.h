#pragma once

#include "KeyboardTests/KeyboardMap.h"

#include <QHash>
#include <QWidget>
#include <QVector>

class QKeyEvent;
class QLabel;
class QPushButton;

namespace lc {

class KeyboardWidget : public QWidget {
    Q_OBJECT

public:
    explicit KeyboardWidget(QWidget *parent = nullptr);
    ~KeyboardWidget() override;

    int progressPercent() const;
    int testedCount() const;
    int totalCount() const;
    int requiredCount() const;
    int requiredTestedCount() const;
    int automaticCount() const;
    int userReportedCount() const;
    bool requiredComplete() const;
    void reset();
    void startCapture();
    void stopCapture();
    bool handlePhysicalKey(quint32 scanCode, bool extended, quint32 virtualKey, int qtKey);
    bool markKeyManually(const QString &id);

signals:
    void progressChanged(int percent);
    void finished();

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    bool nativeEvent(const QByteArray &eventType, void *message, qintptr *result) override;
    bool event(QEvent *event) override;

private:
    struct KeyCap {
        KeyboardPhysicalKey spec;
        qreal x = 0;
        qreal y = 0;
        qreal w = 1;
        qreal h = 1;
        KeyTestSource source = KeyTestSource::None;
    };

    void buildLayout();
    void addCap(const QString &id, qreal x, qreal y, qreal w = 1, qreal h = 1);
    QRectF keyRect(const KeyCap &cap) const;
    QRect keyboardArea() const;
    int indexById(const QString &id) const;
    bool markKey(const QString &id, KeyTestSource source);
    void handleQtKey(QKeyEvent *event, bool down);
    void updateStatus();
    void layoutChrome();
    void ingestWindowsMessage(void *message);

    QVector<KeyCap> m_keys;
    QHash<QString, int> m_index;
    bool m_captureActive = false;
    bool m_filterInstalled = false;
    QLabel *m_status = nullptr;
    QPushButton *m_finish = nullptr;
};

} // namespace lc
