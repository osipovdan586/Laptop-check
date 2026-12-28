#pragma once

#include "core/Types.h"

namespace lc {

class ManualDiagnostics {
public:
    static QVector<ManualTest> allTests();
    static ManualTest testById(const QString &id);
    static QString nextId(const QString &currentId);
    static QString previousId(const QString &currentId);

    static DiagnosticResult toResult(const ManualTest &test,
                                     const ManualTestResult &grade,
                                     const DiagnosticSnapshot &context = {});

    static QString persistFilePath();
    static void clearPersistedResults();
};

} // namespace lc
