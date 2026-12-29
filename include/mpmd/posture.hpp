#pragma once

#include <filesystem>

namespace mpmd {

enum class LidState {
    open,
    closed,
    unknown
};

enum class TabletModeState {
    laptop,
    tablet,
    unknown
};

enum class DeviceMode {
    laptop,
    tablet,
    closed_laptop,
    unavailable
};

LidState read_lid_state(
    const std::filesystem::path& path =
        "/proc/acpi/button/lid/LID0/state");

TabletModeState read_tablet_mode(
    const std::filesystem::path& root =
        "/sys/bus/acpi/devices");

DeviceMode determine_mode(
    LidState lid,
    TabletModeState tablet_mode);

const char* to_string(DeviceMode mode);

}
