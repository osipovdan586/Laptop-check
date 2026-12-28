#pragma once

#include "DiagnosticEngine/GuidedModule.h"
#include "i18n/I18n.h"

namespace lc {

class AudioTests : public GuidedModule {
public:
    QString id() const override { return QStringLiteral("audio"); }
    QString title() const override { return I18n::t("Speakers and microphone"); }
    QString shortDescription() const override
    {
        return I18n::t("Sound check, crackle, channel balance, and microphone recording.");
    }
    QString category() const override { return I18n::t("Connectivity"); }
    DiagnosticGuide guide() const override;
    CollectionMode preferredMode() const override { return CollectionMode::Mixed; }
    CheckKind checkKind() const override { return CheckKind::Manual; }
    bool isDemonstration() const override { return false; }

    DiagnosticSnapshot collectAutomatic() override;
    DiagnosticSnapshot collectFromHardware(const HardwareSnapshot &hardware) override;
    DiagnosticResult analyze(const DiagnosticSnapshot &snapshot) const override;
};

class CameraModule : public GuidedModule {
public:
    QString id() const override { return QStringLiteral("camera"); }
    QString title() const override { return I18n::t("Webcam"); }
    QString shortDescription() const override
    {
        return I18n::t("Camera image, shutter, and Windows access.");
    }
    QString category() const override { return I18n::t("Connectivity"); }
    DiagnosticGuide guide() const override;
    CollectionMode preferredMode() const override { return CollectionMode::Mixed; }
    CheckKind checkKind() const override { return CheckKind::Manual; }
    bool isDemonstration() const override { return false; }

    DiagnosticSnapshot collectAutomatic() override;
    DiagnosticSnapshot collectFromHardware(const HardwareSnapshot &hardware) override;
    DiagnosticResult analyze(const DiagnosticSnapshot &snapshot) const override;
};

} // namespace lc
