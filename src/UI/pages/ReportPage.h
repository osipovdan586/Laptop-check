#pragma once

#include "DiagnosticEngine/DiagnosticEngine.h"
#include "ReportGenerator/ReportGenerator.h"
#include "Settings/AppSettings.h"

#include <QWidget>

class QLabel;
class QScrollArea;
class QVBoxLayout;

namespace lc {

class ReportPage : public QWidget {
    Q_OBJECT

public:
    ReportPage(DiagnosticEngine *engine, AppSettings *settings, QWidget *parent = nullptr);
    void refresh();

signals:
    void backRequested();
    void rescanRequested();
    void sectionsRequested();

private:
    void savePdf();
    void saveHtml();
    QWidget *makeCard(const QString &title, const QString &body, const QString &accent = {});

    DiagnosticEngine *m_engine = nullptr;
    AppSettings *m_settings = nullptr;
    QVBoxLayout *m_content = nullptr;
    QWidget *m_issuesAnchor = nullptr;
    QScrollArea *m_scroll = nullptr;
    ReportGenerator m_generator;
};

} // namespace lc