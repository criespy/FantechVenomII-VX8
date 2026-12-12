#ifndef MOUSESETTINGS_H
#define MOUSESETTINGS_H

#include <QString>
#include <QStandardPaths>

class MouseSettings
{
public:
    enum StaticRGBColor {
        RED = 0,
        PURPLE = 1,
        BLUE = 2,
        MAGENTA = 3
    };

    static unsigned char normalizeStaticRgbColor(int value) {
        switch(value) {
            case RED:
            case PURPLE:
            case BLUE:
            case MAGENTA:
                return static_cast<unsigned char>(value);
            default:
                return BLUE;
        }
    }

    // Single-colour LED colour is tied to the active DPI profile
    // index in firmware (verified by packet probing, 2026-12-12):
    //   profile 0 = blue, 1 = magenta, 2 = red, 3 = purple.
    // There is no separate static-colour command.
    static int dpiProfileForStaticColor(int color) {
        switch(normalizeStaticRgbColor(color)) {
            case RED:     return 2;
            case PURPLE:  return 3;
            case BLUE:    return 0;
            case MAGENTA: return 1;
            default:      return 0;
        }
    }

    static unsigned char staticColorForDpiProfile(int profile) {
        switch(profile) {
            case 0:  return BLUE;
            case 1:  return MAGENTA;
            case 2:  return RED;
            case 3:  return PURPLE;
            default: return BLUE;
        }
    }

    MouseSettings();

    const QString CONFIG_PATH = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    struct DPIProfile {
        int dpiValue;
        bool enabled;

        int getReadableDPI() const;
    };

    struct MouseButton {
        QString name;
        int buttonHex;
        int bindedAction;
        QKeyCombination keyboardCombo;
        uint16_t multimediaKey = 0;
    };

    enum RGBMode {
        SLOW = 0x10,
        FAST = 0x13,
        FASTER = 0x14,
        VERY_FAST = 0x15,
        STATIC = 0x16,
        OFF = 0x17
    };

    static constexpr char actionMenuIdxToHex[12] = {
        0x01,
        0x02,
        0x03,
        0x04,
        0x05,
        0x06,
        0x07,
        0x08,
        0x09,
        0x0b,
        0x0c,
        0x00
    };

    static const int DPI_PROFILES = 4;
    static const int BUTTONS = 6;
    unsigned char rgbMode = 0x10;
    unsigned char staticRgbColor = BLUE;  // 0=red, 1=purple, 2=blue, 3=magenta
    unsigned char scrollMode = 0x00;
    int fireRate = 4;
    int activeDpi = 0;

    DPIProfile dpiProfiles[DPI_PROFILES] = {
        DPIProfile{3, true},
        DPIProfile{4, true},
        DPIProfile{6, true},
        DPIProfile{12, true}
    };

    MouseButton buttons[BUTTONS] = {
        MouseButton{"LMB", 0x01, 0}, // LMB
        MouseButton{"MMB", 0x02, 1}, // MMB
        MouseButton{"RMB", 0x03, 2}, // RMB
        MouseButton{"SIDE_FWD", 0x05, 3}, // SIDE_FWD
        MouseButton{"SIDE_BWD", 0x04, 4}, // SIDE_BWD
        MouseButton{"MID_DPI", 0x06, 10} // MID_DPI
    };

    void loadFromFile();
    void saveToFile() const;
    DPIProfile getActiveDpiProfile() const;
};

#endif // MOUSESETTINGS_H
