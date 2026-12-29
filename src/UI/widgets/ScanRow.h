#pragma once

#include "TestHistory/TestHistory.h"

#include <QFrame>

class QLabel;
class QPushButton;

namespace lc {

class ScanRow : public QFrame {
    Q_OBJECT

public:
    ScanRow(const HistoryEntry &entry,
            const QString &kindTitle,
            bool highlighted,
            QWidget *parent = nullptr);

    QString scanId() const { return m_id; }

signals:
    void openReportRequested(const QString &scanId);

protected:
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    QString m_id;
};

} // namespace lc
