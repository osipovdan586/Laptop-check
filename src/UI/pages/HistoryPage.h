#pragma once

#include "TestHistory/TestHistory.h"
#include "core/Types.h"

#include <QWidget>

class QLineEdit;
class QComboBox;
class QPushButton;
class QVBoxLayout;

namespace lc {

class HistoryPage : public QWidget {
    Q_OBJECT

public:
    explicit HistoryPage(TestHistory *history, QWidget *parent = nullptr);
    void refresh();
    void setDeviceType(DeviceType type);

signals:
    void backRequested();
    void newScanRequested();
    void openReportRequested(const QString &scanId);

private:
    enum class Filter { All, Today, Week };

    QVector<HistoryEntry> filteredEntries() const;
    void rebuildList();
    void setFilter(Filter filter);

    TestHistory *m_history = nullptr;
    DeviceType m_deviceType = DeviceType::Laptop;
    Filter m_filter = Filter::All;
    QLineEdit *m_search = nullptr;
    QComboBox *m_sort = nullptr;
    QPushButton *m_all = nullptr;
    QPushButton *m_today = nullptr;
    QPushButton *m_week = nullptr;
    QVBoxLayout *m_list = nullptr;
};

} // namespace lc
