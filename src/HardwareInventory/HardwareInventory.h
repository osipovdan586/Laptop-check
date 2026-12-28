#pragma once

#include "HardwareTier/HardwareTier.h"
#include "core/Types.h"

namespace lc {

enum class DetectedCategory {
    Cpu,
    Gpu,
    Ram,
    Motherboard,
    Bios,
    Storage,
    Display,
    Keyboard,
    Touchpad,
    Mouse,
    Webcam,
    Microphone,
    AudioOutput,
    AudioController,
    Headphone,
    Wifi,
    Ethernet,
    Bluetooth,
    Battery,
    Cooling,
    UsbController,
    UsbDevice,
    CardReader,
    OpticalDrive,
    Fingerprint,
    Tpm,
    Other
};

struct InventoryCard {
    QString id;
    DetectedCategory category = DetectedCategory::Other;
    QString groupTitle;
    QString categoryTitle;
    QString name;
    QString model;
    QString manufacturer;
    QStringList facts;
    QString source;
    bool detected = true;
    bool ratingApplicable = false;
    MarketTier tier = MarketTier::Unrated;
    ComponentRating rating;
};

class HardwareInventory {
public:
    static QString categoryTitle(DetectedCategory category);
    static QString groupTitle(DetectedCategory category);
    static QVector<InventoryCard> build(const HardwareSnapshot &hardware,
                                        const HardwareTierReport &report = {});
};

} // namespace lc
