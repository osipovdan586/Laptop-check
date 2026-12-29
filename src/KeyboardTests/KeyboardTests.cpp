#include "KeyboardTests/KeyboardTests.h"

#include "i18n/I18n.h"

namespace lc {

DiagnosticGuide KeyboardTests::guide() const
{
    DiagnosticGuide guide;
    guide.whatTitle = I18n::t("Keyboard");
    guide.whatBody = I18n::t(
        "The keyboard is used for typing and system control. Sticky, silent, or phantom keys make the laptop hard to use.");
    guide.whyBody = I18n::t(
        "Replacing a laptop keyboard is often expensive. Check every important key before buying.");
    guide.howSteps = {
        I18n::t("Choose the keyboard layout that matches this computer (Full Size, TKL, Laptop, Custom, etc.)."),
        I18n::t("Press keys on the physical keyboard. RU or EN layout should not prevent highlighting."),
        I18n::t("Green — automatic detection. Blue — USER_REPORTED (left click on a key). Red — problematic (right click)."),
        I18n::t("Check letters, numbers, F1–F12, left and right modifiers, arrows, and navigation for your layout."),
        I18n::t("Keys not on the selected layout are not required. Numpad only counts when that layout includes it."),
        I18n::t("Press \"Finish check\" when done. Large untested areas mean the keyboard cannot be rated GOOD.")
    };
    guide.criteria = {
        {I18n::t("Main keys respond"), I18n::t("Good interactive check result."), HealthStatus::Good},
        {I18n::t("Only part of keys checked"), I18n::t("Insufficient data for unchecked keys."), HealthStatus::Attention},
        {I18n::t("Key does not press or sticks"), I18n::t("Keyboard problem."), HealthStatus::Problem}
    };
    guide.criteriaNote = I18n::t(
        "Percent is based on main keys on the on-screen layout. Numpad is optional. "
        "Fn and some system keys may not be reported to the app.");
    guide.limitations = I18n::t(
        "Win, Print Screen, and Pause are often intercepted by the system. Mark them manually (USER_REPORTED). "
        "No numpad on a laptop is not a defect. "
        "An unchecked key is not considered working.");
    guide.autoCollectHint = I18n::t("The app opens an interactive keyboard and listens for physical presses while you are on this screen.");
    guide.manualHint = I18n::t("A key that did not highlight can be marked with the mouse. That is USER_REPORTED, not AUTOMATICALLY_DETECTED.");
    return guide;
}

DiagnosticSnapshot KeyboardTests::collectAutomatic()
{
    DiagnosticSnapshot snapshot;
    snapshot.automaticAttempted = true;
    snapshot.automaticSucceeded = true;
    snapshot.mode = CollectionMode::Interactive;
    snapshot.automaticMessage = I18n::t("Interactive keyboard ready. Press physical keys.");
    snapshot.metrics << metric(QStringLiteral("progress"),
                               I18n::t("Keys checked"),
                               QStringLiteral("0"),
                               QStringLiteral("%"),
                               QStringLiteral("interactive"));
    return snapshot;
}

DiagnosticResult KeyboardTests::analyze(const DiagnosticSnapshot &snapshot) const
{
    const auto progress = findMetric(snapshot, QStringLiteral("progress"));
    const auto complete = findMetric(snapshot, QStringLiteral("complete"));
    const auto userReported = findMetric(snapshot, QStringLiteral("userReported"));
    const auto problematic = findMetric(snapshot, QStringLiteral("problematic"));
    const auto notTested = findMetric(snapshot, QStringLiteral("notTested"));
    const int percent = progress ? progress->value.toInt() : 0;
    const bool requiredDone = complete && (complete->value.compare(I18n::t("Yes"), Qt::CaseInsensitive) == 0
                                           || complete->value.compare(QStringLiteral("Yes"), Qt::CaseInsensitive) == 0
                                           || complete->value == QStringLiteral("Да"));
    const int manualMarks = userReported ? userReported->value.toInt() : 0;
    const int badKeys = problematic ? problematic->value.toInt() : 0;
    const int untested = notTested ? notTested->value.toInt() : 0;
    const QString notes = snapshot.userNotes.toLower() + snapshot.manualSummary.toLower();

    if (badKeys > 0 || notes.contains(QStringLiteral("не работ")) || notes.contains(QStringLiteral("залип"))
        || notes.contains(QStringLiteral("не нажим"))) {
        return makeResult(HealthStatus::Problem,
                          I18n::t("Keyboard issues noted"),
                          badKeys > 0
                              ? I18n::t("%1 key(s) marked problematic during the interactive test.").arg(badKeys)
                              : I18n::t("Notes mention keys that do not work or stick."),
                          snapshot);
    }

    QString extra;
    if (manualMarks > 0) {
        extra = I18n::t(" Some keys were marked manually (USER_REPORTED), not AUTOMATICALLY_DETECTED.");
    }
    if (untested > 0) {
        extra += I18n::t(" %1 keys on this layout were not tested.").arg(untested);
    }

    if ((requiredDone || percent >= 92) && untested <= 2 && badKeys == 0) {
        auto result = makeResult(HealthStatus::Good,
                                 I18n::t("Main keys responded"),
                                 I18n::t("Checked %1% of required keys for the selected layout.").arg(percent)
                                     + extra,
                                 snapshot);
        result.recommendations << I18n::t("Windows may intercept Win, Print Screen, and Pause. If present, test them separately or mark manually.");
        return result;
    }
    if (percent >= 50) {
        return makeResult(HealthStatus::Attention,
                          I18n::t("Keyboard checked partially"),
                          I18n::t("Checked %1% of required keys for this layout. Untested keys are not considered working.")
                              .arg(percent)
                              + extra,
                          snapshot);
    }
    return makeResult(HealthStatus::InsufficientData,
                      I18n::t("Keys barely checked"),
                      I18n::t("Checked %1% of main keys. Unchecked keys are not considered working.").arg(percent) + extra,
                      snapshot);
}

DiagnosticGuide TouchpadModule::guide() const
{
    DiagnosticGuide guide;
    guide.whatTitle = I18n::t("Touchpad");
    guide.whatBody = I18n::t(
        "The touchpad replaces a mouse. Cursor movement, left and right click, scroll, and gestures matter.");
    guide.whyBody = I18n::t(
        "A faulty touchpad makes the laptop awkward. Sometimes the driver, sometimes the panel.");
    guide.howSteps = {
        I18n::t("Disconnect an external mouse if connected."),
        I18n::t("Move your finger across the touchpad: the cursor should move smoothly."),
        I18n::t("Press left and right zones or tap lightly."),
        I18n::t("Test two-finger scroll."),
        I18n::t("On the LaptopCheck test area move the cursor and click mouse buttons."),
        I18n::t("Note dead zones, false clicks, and cursor jumps.")
    };
    guide.criteria = {
        {I18n::t("Cursor and clicks work across the surface"), I18n::t("Good manual check result."), HealthStatus::Good},
        {I18n::t("Gestures work partly"), I18n::t("May be settings or driver — clarify."), HealthStatus::Attention},
        {I18n::t("Dead zones, false clicks, cursor stuck"), I18n::t("Touchpad problem."), HealthStatus::Problem}
    };
    guide.criteriaNote = I18n::t("The touchpad is checked by hand. The app records movement and clicks but does not replace inspection.");
    guide.limitations = I18n::t("Some gestures depend on the vendor driver and Windows settings.");
    guide.autoCollectHint = I18n::t("The app opens an area to test cursor movement and clicks.");
    guide.manualHint = I18n::t("Mark the touchpad check result.");
    return guide;
}

DiagnosticSnapshot TouchpadModule::collectAutomatic()
{
    DiagnosticSnapshot snapshot;
    snapshot.automaticAttempted = true;
    snapshot.automaticSucceeded = true;
    snapshot.mode = CollectionMode::Interactive;
    snapshot.automaticMessage = I18n::t("Touchpad test area ready. Move your finger and click.");
    snapshot.metrics << metric(QStringLiteral("moved"), I18n::t("Cursor moved"), I18n::t("No"), {}, QStringLiteral("interactive"));
    snapshot.metrics << metric(QStringLiteral("left"), I18n::t("Left click"), I18n::t("No"), {}, QStringLiteral("interactive"));
    snapshot.metrics << metric(QStringLiteral("right"), I18n::t("Right click"), I18n::t("No"), {}, QStringLiteral("interactive"));
    return snapshot;
}

DiagnosticResult TouchpadModule::analyze(const DiagnosticSnapshot &snapshot) const
{
    const auto moved = findMetric(snapshot, QStringLiteral("moved"));
    const auto left = findMetric(snapshot, QStringLiteral("left"));
    const auto right = findMetric(snapshot, QStringLiteral("right"));
    auto isYes = [](const std::optional<Metric> &item) {
        if (!item.has_value()) {
            return false;
        }
        return item->value.compare(I18n::t("Yes"), Qt::CaseInsensitive) == 0
            || item->value.compare(QStringLiteral("Yes"), Qt::CaseInsensitive) == 0
            || item->value == QStringLiteral("Да");
    };
    const bool movedOk = isYes(moved);
    const bool leftOk = isYes(left);
    const bool rightOk = isYes(right);

    const QString notes = (snapshot.userNotes + snapshot.manualSummary).toLower();
    if (notes.contains(QStringLiteral("не работ")) || notes.contains(QStringLiteral("мёртв"))
        || notes.contains(QStringLiteral("мертв"))) {
        return makeResult(HealthStatus::Problem,
                          I18n::t("Touchpad has errors"),
                          I18n::t("Notes mention dead zones or touchpad failure."),
                          snapshot);
    }

    if (movedOk && leftOk && rightOk) {
        return makeResult(HealthStatus::Good,
                          I18n::t("Basic touchpad actions completed"),
                          I18n::t("Cursor moved; left and right click recorded. Still test gestures separately."),
                          snapshot);
    }
    if (movedOk || leftOk || rightOk) {
        return makeResult(HealthStatus::Attention,
                          I18n::t("Touchpad checked partially"),
                          I18n::t("Some actions recorded, some not. Unchecked actions are not considered working."),
                          snapshot);
    }
    return makeResult(HealthStatus::InsufficientData,
                      I18n::t("Touchpad not checked"),
                      I18n::t("Movement and clicks were not recorded."),
                      snapshot);
}

} // namespace lc