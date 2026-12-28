#include "mpmd/iio_reader.hpp"
#include "mpmd/posture.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace fs = std::filesystem;

namespace {

constexpr const char* hid20 = "HID-SENSOR-200073.20.auto";
constexpr const char* hid21 = "HID-SENSOR-200073.21.auto";
constexpr const char* hid29 = "HID-SENSOR-200073.29.auto";
constexpr const char* hid30 = "HID-SENSOR-200073.30.auto";

fs::path config_path() {
    const char* xdg = std::getenv("XDG_CONFIG_HOME");
    if (xdg && *xdg) return fs::path(xdg) / "getac-mpmd/tablet-reference.conf";

    const char* home = std::getenv("HOME");
    if (!home || !*home) return {};
    return fs::path(home) / ".config/getac-mpmd/tablet-reference.conf";
}

std::optional<mpmd::Vec3> pair_mean(
    const mpmd::SensorReadResult& result,
    const char* first, const char* second) {

    std::map<std::string, mpmd::Vec3> found;
    for (const auto& sensor : result.sensors)
        found[sensor.hid_identity] = sensor.acceleration_m_s2;

    const auto a = found.find(first);
    const auto b = found.find(second);
    if (a == found.end() || b == found.end()) return std::nullopt;

    return mpmd::Vec3{
        (a->second.x + b->second.x) / 2.0,
        (a->second.y + b->second.y) / 2.0,
        (a->second.z + b->second.z) / 2.0
    };
}

std::optional<double> read_angle() {
    const auto result = mpmd::read_accelerometers();
    if (!result.errors.empty()) {
        for (const auto& error : result.errors)
            std::cerr << "Sensor error: " << error << '\n';
        return std::nullopt;
    }

    const auto a = pair_mean(result, hid20, hid29);
    const auto b = pair_mean(result, hid21, hid30);
    if (!a || !b) {
        std::cerr << "Required accelerometer pair is incomplete.\n";
        return std::nullopt;
    }

    const auto angle = mpmd::tablet_position_angle(*a, *b);
    if (!std::isfinite(angle)) {
        std::cerr << "Could not calculate a valid sensor angle.\n";
        return std::nullopt;
    }
    return angle;
}

std::optional<mpmd::TabletCalibration> load_calibration() {
    const auto path = config_path();
    if (path.empty()) return std::nullopt;

    std::ifstream input(path);
    if (!input) return std::nullopt;

    mpmd::TabletCalibration calibration;
    bool have_reference = false;
    std::string key;
    while (input >> key) {
        if (key == "reference_angle_deg") {
            input >> calibration.reference_angle_deg;
            have_reference = static_cast<bool>(input);
        } else if (key == "enter_tolerance_deg") {
            input >> calibration.enter_tolerance_deg;
        } else if (key == "exit_tolerance_deg") {
            input >> calibration.exit_tolerance_deg;
        } else if (key == "confirmations") {
            input >> calibration.confirmations;
        } else {
            std::string ignored;
            std::getline(input, ignored);
        }
        if (!input) return std::nullopt;
    }

    if (!have_reference ||
        !std::isfinite(calibration.reference_angle_deg) ||
        calibration.reference_angle_deg < 0.0 ||
        calibration.reference_angle_deg > 180.0 ||
        !std::isfinite(calibration.enter_tolerance_deg) ||
        !std::isfinite(calibration.exit_tolerance_deg) ||
        calibration.enter_tolerance_deg < 0.0 ||
        calibration.exit_tolerance_deg < calibration.enter_tolerance_deg ||
        calibration.exit_tolerance_deg > 180.0 ||
        calibration.confirmations == 0) {
        return std::nullopt;
    }
    return calibration;
}

bool save_calibration(const mpmd::TabletCalibration& calibration) {
    const auto path = config_path();
    if (path.empty()) {
        std::cerr << "HOME and XDG_CONFIG_HOME are both unavailable.\n";
        return false;
    }

    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    if (ec) {
        std::cerr << "Cannot create configuration directory: "
                  << ec.message() << '\n';
        return false;
    }

    const auto temporary = path.string() + ".tmp";
    {
        std::ofstream output(temporary, std::ios::trunc);
        if (!output) {
            std::cerr << "Cannot write calibration file: " << temporary << '\n';
            return false;
        }
        output << std::setprecision(12)
               << "reference_angle_deg " << calibration.reference_angle_deg << '\n'
               << "enter_tolerance_deg " << calibration.enter_tolerance_deg << '\n'
               << "exit_tolerance_deg " << calibration.exit_tolerance_deg << '\n'
               << "confirmations " << calibration.confirmations << '\n';
        if (!output) {
            std::cerr << "Failed while writing calibration file.\n";
            return false;
        }
    }

    fs::rename(temporary, path, ec);
    if (ec) {
        fs::remove(temporary);
        std::cerr << "Cannot install calibration file: " << ec.message() << '\n';
        return false;
    }
    return true;
}

double median(std::vector<double> values) {
    std::sort(values.begin(), values.end());
    const auto middle = values.size() / 2;
    if (values.size() % 2) return values[middle];
    return (values[middle - 1] + values[middle]) / 2.0;
}

int calibrate_tablet(int count) {
    if (count < 5 || count > 100) {
        std::cerr << "Sample count must be between 5 and 100.\n";
        return 2;
    }

    std::cout << "Fold the device into its tablet position and keep it still.\n"
              << "Capturing " << count << " samples, one second apart...\n";

    std::vector<double> samples;
    for (int i = 0; i < count; ++i) {
        const auto angle = read_angle();
        if (!angle) {
            std::cerr << "Calibration aborted. No settings were saved.\n";
            return 1;
        }
        samples.push_back(*angle);
        std::cout << "Sample " << (i + 1) << '/' << count
                  << ": " << std::fixed << std::setprecision(2)
                  << *angle << " degrees\n";
        if (i + 1 < count)
            std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    const double reference = median(samples);
    const auto bounds = std::minmax_element(samples.begin(), samples.end());
    const double spread = *bounds.second - *bounds.first;

    mpmd::TabletCalibration calibration;
    calibration.reference_angle_deg = reference;
    calibration.enter_tolerance_deg = 8.0;
    calibration.exit_tolerance_deg = 12.0;
    calibration.confirmations = 3;

    if (!save_calibration(calibration)) return 1;

    std::cout << "\nCalibration saved to: " << config_path() << '\n'
              << "Reference angle: " << reference << " degrees\n"
              << "Sample spread: " << spread << " degrees\n"
              << "Enter tolerance: " << calibration.enter_tolerance_deg << " degrees\n"
              << "Exit tolerance: " << calibration.exit_tolerance_deg << " degrees\n"
              << "Confirmations: " << calibration.confirmations << '\n';

    if (spread > 5.0)
        std::cout << "Warning: sample spread exceeded 5 degrees. "
                     "Repeat calibration with the device stationary.\n";
    return 0;
}

int show_status() {
    const auto lid = mpmd::read_lid_state();

    if (lid == mpmd::LidState::closed) {
        std::cout << "Lid: CLOSED\nMode: "
                  << mpmd::to_string(mpmd::DeviceMode::closed_laptop) << '\n';
        return 0;
    }

    if (lid == mpmd::LidState::unknown) {
        std::cout << "Lid: UNKNOWN\nMode: "
                  << mpmd::to_string(mpmd::DeviceMode::unavailable) << '\n';
        return 1;
    }

    const auto calibration = load_calibration();
    if (!calibration) {
        std::cout << "Lid: OPEN\nCalibration: NOT FOUND OR INVALID\nMode: "
                  << mpmd::to_string(mpmd::DeviceMode::unavailable) << '\n';
        return 1;
    }

    mpmd::TabletDetector detector(*calibration);
    std::cout << "Lid: OPEN\n";

    for (unsigned i = 0; i < calibration->confirmations; ++i) {
        const auto angle = read_angle();
        if (!angle) {
            std::cout << "Mode: "
                      << mpmd::to_string(mpmd::DeviceMode::unavailable) << '\n';
            return 1;
        }

        std::cout << "Angle: " << std::fixed << std::setprecision(2)
                  << *angle << " degrees\n";
        detector.update(*angle);

        if (i + 1 < calibration->confirmations)
            std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    const auto mode = mpmd::determine_mode(lid, detector.is_tablet());
    std::cout << "Mode: " << mpmd::to_string(mode) << '\n';
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    if (argc >= 2 && std::string(argv[1]) == "calibrate-tablet") {
        int count = 10;
        if (argc == 4 && std::string(argv[2]) == "--samples") {
            try {
                count = std::stoi(argv[3]);
            } catch (...) {
                std::cerr << "Invalid sample count.\n";
                return 2;
            }
        } else if (argc != 2) {
            std::cerr << "Usage: mpmd calibrate-tablet [--samples COUNT]\n";
            return 2;
        }
        return calibrate_tablet(count);
    }

    if (argc == 2 && std::string(argv[1]) == "status")
        return show_status();

    std::cerr << "Usage:\n"
              << "  mpmd calibrate-tablet [--samples COUNT]\n"
              << "  mpmd status\n";
    return 2;
}
