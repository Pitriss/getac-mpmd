#include "mpmd/posture.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>

namespace {

void write_file(const std::filesystem::path& path, const char* value) {
    std::ofstream output(path);
    assert(output);
    output << value;
}

}

int main() {
    using namespace mpmd;
    namespace fs = std::filesystem;

    const auto root = fs::temp_directory_path() / "mpmd-posture-test";
    fs::remove_all(root);
    fs::create_directories(root / "ACPI0000:00");

    const auto attribute = root / "ACPI0000:00" / "tablet_mode";

    write_file(attribute, "0\n");
    assert(read_tablet_mode(root) == TabletModeState::laptop);

    write_file(attribute, "1\n");
    assert(read_tablet_mode(root) == TabletModeState::tablet);

    write_file(attribute, "2\n");
    assert(read_tablet_mode(root) == TabletModeState::unknown);

    write_file(attribute, "1 extra\n");
    assert(read_tablet_mode(root) == TabletModeState::unknown);

    write_file(attribute, "1\n");
    fs::create_directories(root / "ACPI0001:00");
    write_file(root / "ACPI0001:00" / "tablet_mode", "0\n");
    assert(read_tablet_mode(root) == TabletModeState::unknown);

    fs::remove_all(root / "ACPI0001:00");
    fs::remove(attribute);
    assert(read_tablet_mode(root) == TabletModeState::unknown);

    const auto lid_file = root / "lid-state";
    write_file(lid_file, "state:      open\n");
    assert(read_lid_state(lid_file) == LidState::open);

    write_file(lid_file, "state:      closed\n");
    assert(read_lid_state(lid_file) == LidState::closed);

    write_file(lid_file, "state:      unknown\n");
    assert(read_lid_state(lid_file) == LidState::unknown);

    assert(determine_mode(LidState::open, TabletModeState::tablet)
           == DeviceMode::tablet);
    assert(determine_mode(LidState::open, TabletModeState::laptop)
           == DeviceMode::laptop);
    assert(determine_mode(LidState::closed, TabletModeState::tablet)
           == DeviceMode::closed_laptop);
    assert(determine_mode(LidState::closed, TabletModeState::unknown)
           == DeviceMode::closed_laptop);
    assert(determine_mode(LidState::unknown, TabletModeState::tablet)
           == DeviceMode::unavailable);
    assert(determine_mode(LidState::open, TabletModeState::unknown)
           == DeviceMode::unavailable);

    fs::remove_all(root);
    return 0;
}
