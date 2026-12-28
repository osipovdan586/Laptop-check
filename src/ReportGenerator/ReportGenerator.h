#pragma once

#include "DiagnosticEngine/DiagnosticSession.h"

#include <QString>

namespace lc {

class ReportGenerator {
public:
    QString buildHtml(const DiagnosticSession &session, const QStringList &moduleOrder) const;
    bool savePdf(const QString &filePath, const DiagnosticSession &session, const QStringList &moduleOrder, QString *error) const;
};

} // namespace lc
