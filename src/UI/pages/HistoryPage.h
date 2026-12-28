#pragma once

#include "TestHistory/TestHistory.h"

#include <QWidget>

class QListWidget;

namespace lc {

class HistoryPage : public QWidget {
    Q_OBJECT

public:
    explicit HistoryPage(TestHistory *history, QWidget *parent = nullptr);
    void refresh();

signals:
    void backRequested();

private:
    TestHistory *m_history = nullptr;
    QListWidget *m_list = nullptr;
};

} // namespace lc
