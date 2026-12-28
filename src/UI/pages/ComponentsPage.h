#pragma once

#include "DiagnosticEngine/DiagnosticEngine.h"
#include "HardwareInventory/HardwareInventory.h"
#include "HardwareTier/HardwareTier.h"
#include "HardwareTier/HardwareTierUpdater.h"

#include <QWidget>

class QLabel;
class QVBoxLayout;

namespace lc {

class ComponentsPage : public QWidget {
    Q_OBJECT

public:
    explicit ComponentsPage(DiagnosticEngine *engine, QWidget *parent = nullptr);
    void start();
    void refreshFromSession();

signals:
    void backRequested();

private:
    void rebuild();
    void showDetails(const InventoryCard &card);
    void requestHardware();
    void updateCatalog();

    DiagnosticEngine *m_engine = nullptr;
    HardwareTierUpdater m_updater;
    HardwareTierCatalog m_catalog;
    HardwareTierReport m_report;
    QVector<InventoryCard> m_cards;
    QString m_catalogWarning;
    QLabel *m_status = nullptr;
    QLabel *m_dateLabel = nullptr;
    QVBoxLayout *m_board = nullptr;
};

} // namespace lc
