#include "DisplayTests/DisplayTests.h"
#include "HardwareInfo/HardwareInfo.h"

#include "i18n/I18n.h"

namespace lc {

DiagnosticGuide DisplayTests::guide() const
{
    DiagnosticGuide guide;
    guide.whatTitle = I18n::t("Laptop display");
    guide.whatBody = I18n::t(
        "The display is what you use every day. Panel defects, backlight bleed, and dead pixels are often visible only on solid fills.");
    guide.whyBody = I18n::t(
        "Panel replacement is expensive. Find spots, bands, and dead pixels before buying, in calm lighting.");
    guide.howSteps = {
        I18n::t("Reduce bright light from behind and the sides; do not rely on full darkness only to spot dust."),
        I18n::t("Press \"Open color tests\". The screen will fill with color."),
        I18n::t("Use left/right or space to switch white, black, red, green, blue, and gray."),
        I18n::t("On white and color fields look for dots of another color — possible dead or stuck pixels."),
        I18n::t("On black at normal brightness look for bright edge patches — backlight bleed."),
        I18n::t("On gray check uniformity: no dark zones, bands, or patches."),
        I18n::t("Press Esc to exit, then mark any defects found.")
    };
    guide.criteria = {
        {I18n::t("No dead pixels, bands, or patches"), I18n::t("Good visual result after careful inspection."), HealthStatus::Good},
        {I18n::t("Minor backlight quirks"), I18n::t("Sometimes normal; record and discuss with the seller."), HealthStatus::Attention},
        {I18n::t("Bands, patches, several dead pixels, flicker"), I18n::t("Display problem. Consider walking away or negotiating."), HealthStatus::Problem}
    };
    guide.criteriaNote = I18n::t(
        "Display assessment is visual. The app shows colors but cannot see a dead pixel without a camera and calibration.");
    guide.limitations = I18n::t(
        "Automatically only resolution and refresh rate are read. "
        "A \"good\" conclusion is possible only after your manual inspection.");
    guide.autoCollectHint = I18n::t("Resolution and refresh rate of the current display will be read.");
    guide.manualHint = I18n::t("After color tests, mark what you saw.");
    return guide;
}

DiagnosticSnapshot DisplayTests::collectAutomatic()
{
    return collectFromHardware(HardwareInfo().collect());
}

DiagnosticSnapshot DisplayTests::collectFromHardware(const HardwareSnapshot &hardware)
{
    DiagnosticSnapshot snapshot;
    snapshot.automaticAttempted = true;
    snapshot.mode = CollectionMode::Interactive;

    if (!hardware.displays.isEmpty()) {
        const DisplaySnapshot &display = hardware.displays.first();
        snapshot.metrics << metric(QStringLiteral("resolution"),
                                   I18n::t("Resolution"),
                                   QStringLiteral("%1 × %2").arg(display.width).arg(display.height));
        snapshot.metrics << metric(QStringLiteral("refresh"),
                                   I18n::t("Refresh rate"),
                                   QString::number(display.refreshHz, 'f', 0),
                                   QStringLiteral("Hz"));
        snapshot.automaticSucceeded = true;
        snapshot.automaticMessage = I18n::t("Display parameters were read. Panel defects are assessed visually.");
    } else {
        snapshot.automaticSucceeded = false;
        snapshot.automaticMessage = I18n::t("Could not read display parameters.");
    }
    return snapshot;
}

DiagnosticResult DisplayTests::analyze(const DiagnosticSnapshot &snapshot) const
{
    const QString verdict = snapshot.manualSummary.trimmed().toLower();
    if (verdict.contains(QStringLiteral("проблем")) || verdict.contains(QStringLiteral("problem"))
        || verdict.contains(QStringLiteral("биты")) || verdict.contains(QStringLiteral("dead"))
        || verdict.contains(QStringLiteral("полос")) || verdict.contains(QStringLiteral("band"))
        || verdict.contains(QStringLiteral("пятн")) || verdict.contains(QStringLiteral("spot"))) {
        auto result = makeResult(HealthStatus::Problem,
                                 I18n::t("Display defects noted"),
                                 I18n::t("Your entry reports visual problems. Show them to the seller in daylight."),
                                 snapshot);
        result.recommendations << I18n::t("Photograph the defect on a solid fill if the seller agrees.");
        return result;
    }
    if (verdict.contains(QStringLiteral("вниман")) || verdict.contains(QStringLiteral("attention"))
        || verdict.contains(QStringLiteral("засвет")) || verdict.contains(QStringLiteral("bleed"))) {
        return makeResult(HealthStatus::Attention,
                          I18n::t("Display needs attention"),
                          I18n::t("You noted backlight quirks or other remarks. Not always a defect, but worth considering."),
                          snapshot);
    }
    if (verdict.contains(QStringLiteral("хорош")) || verdict.contains(QStringLiteral("good"))
        || verdict.contains(QStringLiteral("дефектов нет")) || verdict.contains(QStringLiteral("no defects"))) {
        return makeResult(HealthStatus::Good,
                          I18n::t("No visual defects noted"),
                          I18n::t("Your inspection found no obvious issues. This is a manual check, not lab panel measurement."),
                          snapshot);
    }

    return makeResult(HealthStatus::InsufficientData,
                      I18n::t("Display inspection not finished"),
                      I18n::t("Resolution can be read automatically, but panel condition is not determined without your inspection."),
                      snapshot);
}

} // namespace lc