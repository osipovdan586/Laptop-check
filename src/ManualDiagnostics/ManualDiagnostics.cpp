#include "ManualDiagnostics/ManualDiagnostics.h"

#include <QDir>
#include <QFile>
#include <QStandardPaths>

#include "i18n/I18n.h"

namespace lc {

QVector<ManualTest> ManualDiagnostics::allTests()
{
    QVector<ManualTest> tests;

    ManualTest display;
    display.id = QStringLiteral("display");
    display.title = I18n::t("Screen");
    display.category = I18n::t("Screen and input");
    display.faultSought = I18n::t(
        "Dead or stuck pixels, spots, bands, uneven backlight, panel defects.");
    display.whyImportant = I18n::t(
        "Panel replacement is expensive. Defects are often visible only on solid fills and at different angles.");
    display.steps = {
        I18n::t("Open the screen test (full-screen colour fields)."),
        I18n::t("Look at the image on light and dark backgrounds."),
        I18n::t("Check backlight uniformity."),
        I18n::t("Check for dead pixels."),
        I18n::t("Watch for unusual colour spots."),
        I18n::t("View the screen from different angles."),
        I18n::t("Inspect the screen in normal room lighting for glare and reflections.")
    };
    display.whatYouShouldSee = I18n::t(
        "Even fields of white, black, red, green, blue, and grey without wrong-colour dots or bands.");
    display.normalSigns = I18n::t(
        "GOOD: no dead pixels, bands, or spots. Mild glare on a glossy screen in normal light is not a panel fault.");
    display.problemSigns = I18n::t(
        "MEDIUM: noticeable edge glow or mild unevenness. BAD: dead pixels, bands, spots, flicker.");
    display.extraNote = I18n::t(
        "Do not confuse normal glossy-screen reflections with a panel fault. Judge reflections separately from image defects.");
    display.interactiveKind = QStringLiteral("display");
    tests << display;

    ManualTest keyboard;
    keyboard.id = QStringLiteral("keyboard");
    keyboard.title = I18n::t("Keyboard");
    keyboard.category = I18n::t("Screen and input");
    keyboard.faultSought = I18n::t(
        "Dead, sticking, or double-typing keys; failure when pressing several keys at once.");
    keyboard.whyImportant = I18n::t(
        "On many laptops individual keys cannot be repaired. It is better to find failures before you buy.");
    keyboard.steps = {
        I18n::t("Open the interactive keyboard test."),
        I18n::t("Press each key."),
        I18n::t("Check that every press appears on the layout."),
        I18n::t("Watch for sticking keys."),
        I18n::t("Test several keys at once if the layout supports it.")
    };
    keyboard.whatYouShouldSee = I18n::t(
        "Each press highlights the matching key. A key must not stick or register twice.");
    keyboard.normalSigns = I18n::t("GOOD: all tested keys press once and release.");
    keyboard.problemSigns = I18n::t(
        "MEDIUM: some keys feel stiff. BAD: no response, sticking, false repeats.");
    keyboard.interactiveKind = QStringLiteral("keyboard");
    tests << keyboard;

    ManualTest touchpad;
    touchpad.id = QStringLiteral("touchpad");
    touchpad.title = I18n::t("Touchpad");
    touchpad.category = I18n::t("Screen and input");
    touchpad.faultSought = I18n::t(
        "No movement, cursor jumps, dead clicks, gestures not working.");
    touchpad.whyImportant = I18n::t(
        "A faulty touchpad is awkward without a mouse and is often related to the cable or buttons.");
    touchpad.steps = {
        I18n::t("Move the cursor across the test area."),
        I18n::t("Test clicks (left and right)."),
        I18n::t("Test scroll gestures with the wheel or two fingers."),
        I18n::t("Test multi-touch if supported."),
        I18n::t("Check smoothness and stability.")
    };
    touchpad.whatYouShouldSee = I18n::t(
        "The cursor moves smoothly, clicks work, and scrolling moves content without jumps.");
    touchpad.normalSigns = I18n::t("GOOD: movement, clicks, and scrolling behave predictably.");
    touchpad.problemSigns = I18n::t(
        "MEDIUM: minor cursor jumps. BAD: no movement, clicks fail, erratic jumps.");
    touchpad.interactiveKind = QStringLiteral("touchpad");
    tests << touchpad;

    ManualTest speakers;
    speakers.id = QStringLiteral("speakers");
    speakers.title = I18n::t("Speakers");
    speakers.category = I18n::t("Connectivity");
    speakers.faultSought = I18n::t("Silence, crackling, dropouts, one channel missing.");
    speakers.whyImportant = I18n::t(
        "Speakers are built into the chassis. Crackling or a dead channel is hard to hide with a quick fix.");
    speakers.steps = {
        I18n::t("Play the test sound."),
        I18n::t("Check left and right channels if available."),
        I18n::t("Listen for crackling and dropouts."),
        I18n::t("Judge overall playback quality.")
    };
    speakers.whatYouShouldSee = I18n::t(
        "A clean tone is audible. Left channel on the left, right on the right, without buzzing.");
    speakers.normalSigns = I18n::t("GOOD: both channels audible, no crackle or dropouts.");
    speakers.problemSigns = I18n::t(
        "MEDIUM: one channel quieter or mild noise. BAD: silence, heavy crackle, channel missing.");
    speakers.interactiveKind = QStringLiteral("speakers");
    tests << speakers;

    ManualTest microphone;
    microphone.id = QStringLiteral("microphone");
    microphone.title = I18n::t("Microphone");
    microphone.category = I18n::t("Connectivity");
    microphone.faultSought = I18n::t("No recording, heavy noise, dropouts, muffled sound.");
    microphone.whyImportant = I18n::t(
        "The microphone is needed for calls. Faults are often confused with Windows privacy blocking access.");
    microphone.steps = {
        I18n::t("Start the recording test."),
        I18n::t("Record a short clip (say a few words)."),
        I18n::t("Play it back."),
        I18n::t("Check for background noise and dropouts.")
    };
    microphone.whatYouShouldSee = I18n::t("Your voice is clear in the recording, without constant dropouts.");
    microphone.normalSigns = I18n::t("GOOD: voice is audible; background noise is moderate.");
    microphone.problemSigns = I18n::t("MEDIUM: quiet recording or noticeable noise. BAD: silence, crackle, dropouts.");
    microphone.interactiveKind = QStringLiteral("microphone");
    tests << microphone;

    ManualTest camera;
    camera.id = QStringLiteral("camera");
    camera.title = I18n::t("Web camera");
    camera.category = I18n::t("Connectivity");
    camera.faultSought = I18n::t("No image, banding, frozen picture, severe distortion.");
    camera.whyImportant = I18n::t(
        "The camera may be covered by a shutter or hotkey. Distinguish that from a dead module.");
    camera.steps = {
        I18n::t("Open the camera preview."),
        I18n::t("Confirm there is a picture."),
        I18n::t("Check image stability."),
        I18n::t("Look for unusual distortion.")
    };
    camera.whatYouShouldSee = I18n::t(
        "A live image. Covering the lens with your hand should darken the picture.");
    camera.normalSigns = I18n::t("GOOD: live picture without bands. Shutter, if present, opens.");
    camera.problemSigns = I18n::t(
        "MEDIUM: dark or noisy picture. BAD: no image after checking shutter and permissions.");
    camera.interactiveKind = QStringLiteral("camera");
    tests << camera;

    ManualTest chassis;
    chassis.id = QStringLiteral("chassis");
    chassis.title = I18n::t("Chassis");
    chassis.category = I18n::t("Chassis");
    chassis.faultSought = I18n::t(
        "Cracks, deformation, loose hinges, damaged mounts or ports.");
    chassis.whyImportant = I18n::t(
        "Chassis damage affects hinges, cooling, and safety. Signs of opening are a reason to ask about repair, not an automatic verdict.");
    chassis.steps = {
        I18n::t("Inspect the chassis from all sides."),
        I18n::t("Look for cracks and deformation."),
        I18n::t("Open the lid several times and check hinges."),
        I18n::t("Check fasteners and joints."),
        I18n::t("Note signs of prior opening or repair."),
        I18n::t("Visually inspect external ports.")
    };
    chassis.whatYouShouldSee = I18n::t(
        "The lid opens evenly, hinges are quiet, no cracks. Use marks are not the same as failure.");
    chassis.normalSigns = I18n::t("GOOD: no cracks or play. Light scuffs are acceptable.");
    chassis.problemSigns = I18n::t(
        "MEDIUM: visible wear, disassembly marks without damage. BAD: cracks, broken hinges, deformation.");
    chassis.extraNote = I18n::t(
        "Do not automatically claim the laptop was opened or repaired without solid grounds. "
        "Record screw or sticker evidence in the comment.");
    chassis.interactiveKind = QStringLiteral("chassis");
    tests << chassis;

    ManualTest ports;
    ports.id = QStringLiteral("ports");
    ports.title = I18n::t("USB and other ports");
    ports.category = I18n::t("Chassis");
    ports.faultSought = I18n::t(
        "Dead USB ports, loose power jack, missing HDMI/audio, damaged sockets.");
    ports.whyImportant = I18n::t(
        "Ports fail from looseness and corrosion. Testing with a flash drive and charger takes minutes and avoids costly repair.");
    ports.steps = {
        I18n::t("Test available USB ports (flash drive or mouse)."),
        I18n::t("Test the power jack: charging is detected and the plug fits firmly."),
        I18n::t("Test HDMI and other video outputs if present."),
        I18n::t("Test the audio jack."),
        I18n::t("Test any other ports you can reach.")
    };
    ports.whatYouShouldSee = I18n::t(
        "USB devices appear, charging works, HDMI shows a picture, headphones are audible.");
    ports.normalSigns = I18n::t("GOOD: tested ports work; no excessive looseness.");
    ports.problemSigns = I18n::t(
        "MEDIUM: one port not tested or slight play. BAD: port dead, no charge, broken connector.");
    ports.interactiveKind = QStringLiteral("ports");
    tests << ports;

    return tests;
}

ManualTest ManualDiagnostics::testById(const QString &id)
{
    for (const ManualTest &test : allTests()) {
        if (test.id == id) {
            return test;
        }
    }
    return {};
}

QString ManualDiagnostics::nextId(const QString &currentId)
{
    const auto tests = allTests();
    for (int i = 0; i < tests.size(); ++i) {
        if (tests[i].id == currentId && i + 1 < tests.size()) {
            return tests[i + 1].id;
        }
    }
    return {};
}

QString ManualDiagnostics::previousId(const QString &currentId)
{
    const auto tests = allTests();
    for (int i = 0; i < tests.size(); ++i) {
        if (tests[i].id == currentId && i > 0) {
            return tests[i - 1].id;
        }
    }
    return {};
}

DiagnosticResult ManualDiagnostics::toResult(const ManualTest &test,
                                             const ManualTestResult &grade,
                                             const DiagnosticSnapshot &context)
{
    DiagnosticResult result;
    result.moduleId = test.id;
    result.moduleTitle = test.title;
    result.checkKind = CheckKind::Manual;
    result.userAssessed = true;
    result.interactive = true;
    result.manualGrade = grade.grade;
    result.status = healthStatusFromManualGrade(grade.grade);
    result.userNotes = grade.comment;
    result.metrics = grade.metrics;
    if (result.metrics.isEmpty()) {
        result.metrics = context.metrics;
    }
    result.completedAt = grade.completedAt.isValid() ? grade.completedAt : QDateTime::currentDateTime();
    result.collectionAttempted = true;
    result.collectionSucceeded = grade.grade != ManualGrade::NotTested;
    result.analysisMethod = I18n::t(
        "Manual check by the user following instructions. Subjective rating; does not replace hardware diagnostics.");
    result.details = test.extraNote.isEmpty() ? test.whyImportant : test.extraNote;

    switch (grade.grade) {
    case ManualGrade::Good:
        result.headline = I18n::t("No issues noted on inspection");
        result.summary = I18n::t(
            "User rated GOOD. This is a subjective inspection, not automatic confirmation of good health.");
        break;
    case ManualGrade::Medium:
        result.headline = I18n::t("Inspection notes present");
        result.summary = I18n::t(
            "User rated MEDIUM. Pay attention to this component before you buy.");
        break;
    case ManualGrade::Bad:
        result.headline = I18n::t("User reported a fault");
        result.summary = I18n::t(
            "User rated BAD. This is a reported problem; verify it visually using the comment.");
        break;
    case ManualGrade::NotTested:
        result.headline = I18n::t("Check skipped");
        result.summary = I18n::t(
            "User chose NOT TESTED. Skipping is not a fault and does not lower the overall score as a defect.");
        result.status = HealthStatus::NotChecked;
        break;
    }
    result.statusReason = I18n::t("%1. Comment: %2")
                              .arg(result.headline,
                                   grade.comment.trimmed().isEmpty() ? I18n::t("none") : grade.comment.trimmed());
    if (!grade.comment.trimmed().isEmpty()) {
        result.findings << I18n::t("Comment: %1").arg(grade.comment.trimmed());
    }
    result.findings << I18n::t("Check type: MANUAL. Result source: user rating.");
    return result;
}

QString ManualDiagnostics::persistFilePath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + QStringLiteral("/manual-results.json");
}

void ManualDiagnostics::clearPersistedResults()
{
    QFile::remove(persistFilePath());
}

} // namespace lc