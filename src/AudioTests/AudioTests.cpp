#include "AudioTests/AudioTests.h"
#include "HardwareInfo/HardwareInfo.h"

#include "i18n/I18n.h"

namespace lc {

DiagnosticGuide AudioTests::guide() const
{
    DiagnosticGuide guide;
    guide.whatTitle = I18n::t("Speakers and microphone");
    guide.whatBody = I18n::t(
        "Speakers play sound; the microphone records voice. Crackle, a quiet channel, or a dead mic are often noticed too late.");
    guide.whyBody = I18n::t(
        "Sound matters for calls and media. Speaker repair on a laptop is awkward and not always possible.");
    guide.howSteps = {
        I18n::t("Unplug headphones to test built-in speakers."),
        I18n::t("Open Windows sound settings: right-click the speaker icon → Sound settings."),
        I18n::t("Press Test on the output device and listen to left and right channels."),
        I18n::t("Raise volume gradually. There should be no crackling, buzz, or heavy distortion."),
        I18n::t("Open Voice Recorder or microphone settings and say a few phrases."),
        I18n::t("Play back the recording: speech should be clear without constant hiss.")
    };
    guide.criteria = {
        {I18n::t("Both channels clean, microphone records speech"), I18n::t("Good manual check result."), HealthStatus::Good},
        {I18n::t("Quiet sound, light noise"), I18n::t("Needs attention: settings, driver, or wear."), HealthStatus::Attention},
        {I18n::t("No sound, crackle, silent mic"), I18n::t("Audio system problem."), HealthStatus::Problem}
    };
    guide.criteriaNote = I18n::t(
        "Detecting a device does not replace listening. The app cannot hear crackle or a dead channel.");
    guide.limitations = I18n::t(
        "Only audio device presence is checked automatically. Playback and recording require you.");
    guide.autoCollectHint = I18n::t("Windows audio devices will be read.");
    guide.manualHint = I18n::t("Describe how speakers and microphone sound.");
    return guide;
}

DiagnosticSnapshot AudioTests::collectAutomatic()
{
    return collectFromHardware(HardwareInfo().collectSystem());
}

DiagnosticSnapshot AudioTests::collectFromHardware(const HardwareSnapshot &hardware)
{
    DiagnosticSnapshot snapshot;
    snapshot.automaticAttempted = true;
    snapshot.mode = CollectionMode::Mixed;
    if (hardware.audioDevices.isEmpty()) {
        snapshot.metrics << missingMetric(QStringLiteral("count"),
                                          I18n::t("Audio devices"),
                                          I18n::t("Not found"));
        snapshot.automaticSucceeded = false;
        snapshot.automaticMessage = I18n::t("Windows did not return Win32_SoundDevice.");
        return snapshot;
    }
    snapshot.automaticSucceeded = true;
    snapshot.metrics << metric(QStringLiteral("count"),
                               I18n::t("Audio devices"),
                               QString::number(hardware.audioDevices.size()));
    bool anyError = false;
    int index = 1;
    const QString yes = I18n::t("yes");
    const QString no = I18n::t("no");
    for (const AudioDeviceSnapshot &device : hardware.audioDevices) {
        snapshot.metrics << metric(QStringLiteral("aud%1").arg(index),
                                   I18n::t("Device %1", QString::number(index)),
                                   device.name);
        if (!device.status.isEmpty()) {
            snapshot.metrics << metric(QStringLiteral("aud%1st").arg(index),
                                       I18n::t("Device %1: status", QString::number(index)),
                                       device.status);
        }
        if (device.configErrorCode.value_or(0) != 0) {
            anyError = true;
            snapshot.metrics << metric(QStringLiteral("aud%1err").arg(index),
                                       I18n::t("Device %1: code", QString::number(index)),
                                       QString::number(*device.configErrorCode));
        }
        ++index;
    }
    snapshot.metrics << metric(QStringLiteral("anyError"),
                               I18n::t("Device error"),
                               anyError ? yes : no);
    snapshot.automaticMessage = I18n::t(
        "Devices detected. Sound quality must be checked by ear — the app does not substitute listening.");
    return snapshot;
}

DiagnosticResult AudioTests::analyze(const DiagnosticSnapshot &snapshot) const
{
    const QString notes = (snapshot.manualSummary + snapshot.userNotes).toLower();
    if (notes.contains(QStringLiteral("хрип")) || notes.contains(QStringLiteral("нет звука"))
        || notes.contains(QStringLiteral("микрофон молч"))) {
        return makeResult(HealthStatus::Problem,
                          I18n::t("Sound problem noted"),
                          I18n::t("Auto-detection does not override a defect you heard."),
                          snapshot);
    }
    const auto count = findMetric(snapshot, QStringLiteral("count"));
    if (!count || !count->available) {
        return makeResult(HealthStatus::InsufficientData,
                          I18n::t("No audio devices found"),
                          I18n::t("Audio cannot be considered healthy without devices and listening."),
                          snapshot);
    }
    const auto anyError = findMetric(snapshot, QStringLiteral("anyError"));
    if (anyError && anyError->value == I18n::t("yes")) {
        return makeResult(HealthStatus::Problem,
                          I18n::t("Audio device error"),
                          I18n::t("Device Manager reports an error code."),
                          snapshot);
    }
    if (notes.contains(QStringLiteral("хорош")) || notes.contains(QStringLiteral("чист"))) {
        return makeResult(HealthStatus::Good,
                          I18n::t("Sound OK by listening"),
                          I18n::t("Devices found; you noted normal sound. This is a manual assessment."),
                          snapshot);
    }
    return makeResult(HealthStatus::ManualCheckRequired,
                      I18n::t("Audio devices found, listening not done"),
                      I18n::t("Devices found: %1. Crackle, channel balance, and microphone were not checked automatically.",
                              count->value),
                      snapshot);
}

DiagnosticGuide CameraModule::guide() const
{
    DiagnosticGuide guide;
    guide.whatTitle = I18n::t("Webcam");
    guide.whatBody = I18n::t(
        "The camera is used for video calls. Check image, focus, shutter, and Windows camera access.");
    guide.whyBody = I18n::t(
        "A dead camera is often the shutter, disable key, or driver. Sort this out before buying.");
    guide.howSteps = {
        I18n::t("Open the camera shutter if there is one."),
        I18n::t("Press Win, type Camera, and open the app."),
        I18n::t("Allow access if Windows asks."),
        I18n::t("Confirm the image is live, not oddly flipped, and without strong bands."),
        I18n::t("Cover the camera with your palm and confirm the picture darkens."),
        I18n::t("If the camera will not open, check Device Manager and the camera disable key.")
    };
    guide.criteria = {
        {I18n::t("Camera shows live image"), I18n::t("Good manual check result."), HealthStatus::Good},
        {I18n::t("Dark image or access denied"), I18n::t("First check shutter, permissions, and camera key."), HealthStatus::Attention},
        {I18n::t("Camera not detected"), I18n::t("A problem if the seller claimed a working camera."), HealthStatus::Problem}
    };
    guide.criteriaNote = I18n::t(
        "Detecting a camera in Windows does not prove a live image. Open the Camera app.");
    guide.limitations = I18n::t("LaptopCheck does not capture a frame or judge sharpness automatically.");
    guide.autoCollectHint = I18n::t("Camera/Image class devices will be read if Windows exposes them.");
    guide.manualHint = I18n::t("Describe whether the camera opened and what the image looked like.");
    return guide;
}

DiagnosticSnapshot CameraModule::collectAutomatic()
{
    return collectFromHardware(HardwareInfo().collectSystem());
}

DiagnosticSnapshot CameraModule::collectFromHardware(const HardwareSnapshot &hardware)
{
    DiagnosticSnapshot snapshot;
    snapshot.automaticAttempted = true;
    snapshot.mode = CollectionMode::Mixed;
    if (hardware.imagingDevices.isEmpty()) {
        snapshot.metrics << missingMetric(QStringLiteral("camera"),
                                          I18n::t("Camera"),
                                          I18n::t("Not found in PnP"));
        snapshot.automaticSucceeded = false;
        snapshot.automaticMessage = I18n::t("No camera device found. Shutter, driver, or missing module.");
        return snapshot;
    }
    snapshot.automaticSucceeded = true;
    snapshot.metrics << metric(QStringLiteral("count"),
                               I18n::t("Cameras found"),
                               QString::number(hardware.imagingDevices.size()));
    int index = 1;
    for (const QString &name : hardware.imagingDevices) {
        snapshot.metrics << metric(QStringLiteral("cam%1").arg(index),
                                   I18n::t("Camera %1", QString::number(index)),
                                   name);
        ++index;
    }
    snapshot.automaticMessage = I18n::t("Camera detected by the system. Live image must be checked manually.");
    return snapshot;
}

DiagnosticResult CameraModule::analyze(const DiagnosticSnapshot &snapshot) const
{
    const QString notes = (snapshot.manualSummary + snapshot.userNotes).toLower();
    if (notes.contains(QStringLiteral("не открыв")) || notes.contains(QStringLiteral("нет изображ"))) {
        return makeResult(HealthStatus::Problem,
                          I18n::t("Camera showed no image"),
                          I18n::t("Your entry says the camera does not work even if a device exists."),
                          snapshot);
    }
    const auto count = findMetric(snapshot, QStringLiteral("count"));
    if (!count || !count->available) {
        return makeResult(HealthStatus::InsufficientData,
                          I18n::t("Camera not identified"),
                          I18n::t("Windows did not show a camera device. Health cannot be claimed."),
                          snapshot);
    }
    if (notes.contains(QStringLiteral("хорош")) || notes.contains(QStringLiteral("изображен"))) {
        return makeResult(HealthStatus::Good,
                          I18n::t("Camera shows image by inspection"),
                          I18n::t("Device found; you confirmed picture. Sensor quality was not measured automatically."),
                          snapshot);
    }
    return makeResult(HealthStatus::ManualCheckRequired,
                      I18n::t("Camera found, picture not verified"),
                      I18n::t("Devices detected: %1. Open the Camera app.", count->value),
                      snapshot);
}

} // namespace lc