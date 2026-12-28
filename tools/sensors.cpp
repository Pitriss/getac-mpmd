#include "mpmd/iio_reader.hpp"

#include <iomanip>
#include <iostream>
#include <map>
#include <string>

namespace {
void print_vector(const mpmd::Vec3& v) {
    std::cout << std::fixed << std::setprecision(6)
              << v.x << ", " << v.y << ", " << v.z << " m/s2\n";
}
}

int main(int argc, char** argv) {
    std::filesystem::path root = "/sys/bus/iio/devices";

    if (argc == 3 && std::string(argv[1]) == "--sysfs-root") {
        root = argv[2];
    } else if (argc != 1) {
        std::cerr << "Usage: mpmd-sensors [--sysfs-root PATH]\n";
        return 2;
    }

    const auto result = mpmd::read_accelerometers(root);
    std::map<std::string, mpmd::Vec3> values;

    for (const auto& sensor : result.sensors) {
        values.emplace(sensor.hid_identity, sensor.acceleration_m_s2);

        std::cout << sensor.hid_identity << '\n'
                  << "  sysfs: " << sensor.sysfs_path << '\n'
                  << "  raw:   " << sensor.raw_x << ", "
                  << sensor.raw_y << ", " << sensor.raw_z << '\n'
                  << "  scale: " << std::setprecision(9) << sensor.scale << '\n'
                  << "  m/s2:  ";

        print_vector(sensor.acceleration_m_s2);
    }

    const auto print_pair = [&](const char* title,
                                const char* hid_a,
                                const char* hid_b) {
        std::cout << title << '\n';

        const auto a = values.find(hid_a);
        const auto b = values.find(hid_b);

        if (a == values.end() || b == values.end()) {
            std::cout << "  unavailable: both sensors required\n";
            return;
        }

        const mpmd::Vec3 mean{
            (a->second.x + b->second.x) / 2.0,
            (a->second.y + b->second.y) / 2.0,
            (a->second.z + b->second.z) / 2.0
        };

        std::cout << "  mean: ";
        print_vector(mean);

        const auto unit = mean.normalized();

        if (unit) {
            std::cout << "  unit: "
                      << std::fixed << std::setprecision(6)
                      << unit->x << ", "
                      << unit->y << ", "
                      << unit->z << '\n';
        }
    };

    std::cout << "\nCandidate pair averages "
                 "(physical roles not assigned):\n";

    print_pair("Pair A: HID .20 + HID .29",
               "HID-SENSOR-200073.20.auto",
               "HID-SENSOR-200073.29.auto");

    print_pair("Pair B: HID .21 + HID .30",
               "HID-SENSOR-200073.21.auto",
               "HID-SENSOR-200073.30.auto");

    for (const auto& error : result.errors) {
        std::cerr << "ERROR: " << error << '\n';
    }

    return result.errors.empty() ? 0 : 1;
}
