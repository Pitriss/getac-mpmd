#include "mpmd/posture.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <string>
#include <system_error>
#include <vector>

namespace mpmd {

LidState read_lid_state(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) return LidState::unknown;

    std::string line;
    while (std::getline(input, line)) {
        const auto marker = line.find("state:");
        if (marker == std::string::npos) continue;

        std::string value = line.substr(marker + 6);
        const auto first = value.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) return LidState::unknown;
        value.erase(0, first);

        const auto last = value.find_last_not_of(" \t\r\n");
        value.erase(last + 1);

        std::transform(value.begin(), value.end(), value.begin(),
                       [](unsigned char c) {
                           return static_cast<char>(std::tolower(c));
                       });

        if (value == "open") return LidState::open;
        if (value == "closed") return LidState::closed;
        return LidState::unknown;
    }

    return LidState::unknown;
}

TabletModeState read_tablet_mode(const std::filesystem::path& root) {
    std::error_code ec;
    std::vector<std::filesystem::path> matches;

    std::filesystem::directory_iterator it(root, ec);
    if (ec) return TabletModeState::unknown;

    const std::filesystem::directory_iterator end;
    for (; it != end; it.increment(ec)) {
        if (ec) return TabletModeState::unknown;

        std::error_code entry_ec;
        if (!it->is_directory(entry_ec) || entry_ec) continue;

        const auto attribute = it->path() / "tablet_mode";
        if (std::filesystem::exists(attribute, entry_ec) && !entry_ec)
            matches.push_back(attribute);
    }

    if (ec || matches.size() != 1)
        return TabletModeState::unknown;

    std::ifstream input(matches.front());
    if (!input) return TabletModeState::unknown;

    std::string value;
    std::string extra;
    if (!(input >> value) || (input >> extra))
        return TabletModeState::unknown;

    if (value == "0") return TabletModeState::laptop;
    if (value == "1") return TabletModeState::tablet;
    return TabletModeState::unknown;
}

DeviceMode determine_mode(LidState lid, TabletModeState tablet_mode) {
    if (lid == LidState::closed)
        return DeviceMode::closed_laptop;

    if (lid != LidState::open || tablet_mode == TabletModeState::unknown)
        return DeviceMode::unavailable;

    return tablet_mode == TabletModeState::tablet
        ? DeviceMode::tablet
        : DeviceMode::laptop;
}

const char* to_string(DeviceMode mode) {
    switch (mode) {
        case DeviceMode::laptop: return "LAPTOP";
        case DeviceMode::tablet: return "TABLET";
        case DeviceMode::closed_laptop: return "CLOSED_LAPTOP";
        case DeviceMode::unavailable: return "UNAVAILABLE";
    }
    return "UNAVAILABLE";
}

} // namespace mpmd
