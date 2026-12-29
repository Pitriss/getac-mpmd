#include "mpmd/posture.hpp"

#include <iostream>
#include <string>

namespace {

int show_status() {
    const auto lid = mpmd::read_lid_state();
    const auto tablet = mpmd::read_tablet_mode();
    const auto mode = mpmd::determine_mode(lid, tablet);

    switch (lid) {
        case mpmd::LidState::open:
            std::cout << "Lid: OPEN\n";
            break;
        case mpmd::LidState::closed:
            std::cout << "Lid: CLOSED\n";
            break;
        case mpmd::LidState::unknown:
            std::cout << "Lid: UNKNOWN\n";
            break;
    }

    switch (tablet) {
        case mpmd::TabletModeState::laptop:
            std::cout << "Tablet sensor: 0\n";
            break;
        case mpmd::TabletModeState::tablet:
            std::cout << "Tablet sensor: 1\n";
            break;
        case mpmd::TabletModeState::unknown:
            std::cout << "Tablet sensor: UNKNOWN\n";
            break;
    }

    std::cout << "Mode: " << mpmd::to_string(mode) << '\n';
    return mode == mpmd::DeviceMode::unavailable ? 1 : 0;
}

} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "status")
        return show_status();

    std::cerr << "Usage: mpmd status\n";
    return 2;
}
