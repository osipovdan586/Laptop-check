#pragma once

#include "KeyboardTests/KeyboardLayout.h"
#include "KeyboardTests/KeyboardMap.h"

#include <QHash>
#include <QSet>
#include <QWidget>
#include <QVector>

class QCheckBox;
class QComboBox;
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
    int notTestedCount() const;
    int problematicCount() const;
    bool requiredComplete() const;
    QString layoutSummary() const;
    KeyboardLayoutOptions layoutOptions() const { return m_options; }

    void reset();
    void startCapture();
    void stopCapture();
    bool handlePhysicalKey(quint32 scanCode, bool extended, quint32 virtualKey, int qtKey = 0);
    bool markKeyManually(const QString &id);
    bool markKeyProblematic(const QString &id);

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
        bool layoutRequired = false;
    };

    void buildLayout();
    void addCap(const QString &id, qreal x, qreal y, qreal w = 1, qreal h = 1);
    QRectF keyRect(const KeyCap &cap) const;
    QRect keyboardArea() const;
    int indexById(const QString &id) const;
    bool markKey(const QString &id, KeyTestSource source);
    void ingestPhysical(quint32 scanCode, bool extended, quint32 virtualKey, int qtKey, bool down);
    void handleQtKey(QKeyEvent *event, bool down);
    void updateStatus();
    void layoutChrome();
    void rebuildFromOptions();
    void ingestWindowsMessage(void *message);
    bool isLayoutKey(const QString &id) const;
    bool isRequiredKey(const QString &id) const;

    QVector<KeyCap> m_keys;
    QHash<QString, int> m_index;
    QSet<QString> m_layoutIds;
    QStringList m_requiredIds;
    KeyboardLayoutOptions m_options;
    bool m_captureActive = false;
    bool m_filterInstalled = false;
    quint32 m_lastAutoToken = 0;
    qint64 m_lastAutoMs = 0;

    QLabel *m_status = nullptr;
    QLabel *m_stats = nullptr;
    QComboBox *m_formatCombo = nullptr;
    QComboBox *m_stdCombo = nullptr;
    QCheckBox *m_fnRow = nullptr;
    QCheckBox *m_mainBlock = nullptr;
    QCheckBox *m_navigation = nullptr;
    QCheckBox *m_arrows = nullptr;
    QCheckBox *m_numPad = nullptr;
    QCheckBox *m_additional = nullptr;
    QWidget *m_customPanel = nullptr;
    QWidget *m_controls = nullptr;
    QPushButton *m_finish = nullptr;
};

} // namespace lc