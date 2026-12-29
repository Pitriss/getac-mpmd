#include <array>
#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <chrono>
#include <cstring>
#include <iostream>
#include <optional>
#include <poll.h>
#include <string>

#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <unistd.h>

#include "mpmd/iio_reader.hpp"
#include "mpmd/posture.hpp"
#include "mpmd/rotation_control_state.hpp"
#include "mpmd/rotation_filter.hpp"
#include "mpmd/rotation_reader.hpp"
#include "mpmd/screen_rotation.hpp"

namespace {

const char* rotation_name(mpmd::ScreenRotation rotation) {
    switch (rotation) {
    case mpmd::ScreenRotation::landscape: return "LANDSCAPE";
    case mpmd::ScreenRotation::portrait: return "PORTRAIT";
    case mpmd::ScreenRotation::inverted_landscape: return "INVERTED_LANDSCAPE";
    case mpmd::ScreenRotation::inverted_portrait: return "INVERTED_PORTRAIT";
    }
    return "UNKNOWN";
}

volatile std::sig_atomic_t running = 1;

void handle_signal(int) {
    running = 0;
}

struct ClientState {
    int fd{-1};
    std::string command;
    std::string response;
    std::size_t response_offset{0};
    bool complete{false};
};

void reset_client(ClientState& client) {
    if (client.fd >= 0) {
        close(client.fd);
    }
    client = ClientState{};
}

bool apply_display_rotation(const char* rotation) {
    const pid_t child = fork();
    if (child < 0)
        return false;

    if (child == 0) {
        setenv("DISPLAY", ":0", 1);
        execlp("xrandr", "xrandr", "--output", "eDP-1",
               "--rotate", rotation, static_cast<char*>(nullptr));
        _exit(127);
    }

    int status = 0;
    while (waitpid(child, &status, 0) < 0) {
        if (errno != EINTR)
            return false;
    }
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

const char* xrandr_rotation(mpmd::ScreenRotation rotation) {
    switch (rotation) {
    case mpmd::ScreenRotation::landscape: return "normal";
    case mpmd::ScreenRotation::portrait: return "left";
    case mpmd::ScreenRotation::inverted_landscape: return "inverted";
    case mpmd::ScreenRotation::inverted_portrait: return "right";
    }
    return nullptr;
}


std::optional<mpmd::ScreenRotation> read_accelerometer_orientation() {
    const auto result = mpmd::read_accelerometers();
    for (const auto& sensor : result.sensors) {
        if (sensor.hid_identity != "HID-SENSOR-200073.20.auto")
            continue;

        const auto x = sensor.raw_x;
        const auto y = sensor.raw_y;
        if (std::llabs(x) < 100000 && std::llabs(y) < 100000)
            return std::nullopt;

        if (std::llabs(x) > std::llabs(y)) {
            return x > 0 ? mpmd::ScreenRotation::portrait
                         : mpmd::ScreenRotation::inverted_portrait;
        }

        return y < 0 ? mpmd::ScreenRotation::landscape
                     : mpmd::ScreenRotation::inverted_landscape;
    }
    return std::nullopt;
}

} // namespace

int main() {
    const char* runtime_dir = std::getenv("XDG_RUNTIME_DIR");
    if (!runtime_dir || !*runtime_dir) {
        std::cerr << "XDG_RUNTIME_DIR is not set\n";
        return 1;
    }

    struct stat runtime_info {};
    if (stat(runtime_dir, &runtime_info) != 0 ||
        !S_ISDIR(runtime_info.st_mode) ||
        runtime_info.st_uid != getuid() ||
        (runtime_info.st_mode & 0077) != 0) {
        std::cerr << "Invalid runtime directory\n";
        return 1;
    }

    const int server_fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
    if (server_fd < 0) {
        std::cerr << "socket: " << std::strerror(errno) << '\n';
        return 1;
    }

    sockaddr_un address {};
    address.sun_family = AF_UNIX;

    const std::string socket_path =
        std::string(runtime_dir) + "/getac-mpmd.sock";

    if (socket_path.size() >= sizeof(address.sun_path)) {
        std::cerr << "Socket path is too long\n";
        close(server_fd);
        return 1;
    }

    std::memcpy(address.sun_path, socket_path.c_str(),
                socket_path.size() + 1);

    struct sigaction action {};
    action.sa_handler = handle_signal;
    sigemptyset(&action.sa_mask);
    sigaction(SIGINT, &action, nullptr);
    sigaction(SIGTERM, &action, nullptr);

    struct stat socket_info {};
    if (lstat(socket_path.c_str(), &socket_info) == 0) {
        std::cerr << "Socket path already exists; refusing to overwrite it" << std::endl;
        close(server_fd);
        return 1;
    }
    if (errno != ENOENT) {
        std::cerr << "lstat socket failed: " << std::strerror(errno) << std::endl;
        close(server_fd);
        return 1;
    }

    if (bind(server_fd, reinterpret_cast<sockaddr*>(&address),
             sizeof(address)) != 0) {
        std::cerr << "bind: " << std::strerror(errno) << '\n';
        close(server_fd);
        return 1;
    }

    struct stat bound_socket_info {};
    if (lstat(socket_path.c_str(), &bound_socket_info) != 0 ||
        !S_ISSOCK(bound_socket_info.st_mode) ||
        bound_socket_info.st_uid != getuid()) {
        std::cerr << "Cannot verify ownership of bound socket" << std::endl;
        close(server_fd);
        return 1;
    }

    const auto remove_owned_socket = [&]() {
        struct stat current_socket_info {};
        if (lstat(socket_path.c_str(), &current_socket_info) == 0 &&
            current_socket_info.st_dev == bound_socket_info.st_dev &&
            current_socket_info.st_ino == bound_socket_info.st_ino) {
            unlink(socket_path.c_str());
        }
    };

    if (chmod(socket_path.c_str(), 0600) != 0 ||
        listen(server_fd, 4) != 0) {
        std::cerr << "Socket setup: " << std::strerror(errno) << '\n';
        close(server_fd);
        remove_owned_socket();
        return 1;
    }

    std::cout << "Rotation daemon socket: " << socket_path << '\n';

    mpmd::RotationControlState control;
    mpmd::ScreenRotationFilter rotation_filter{
        std::chrono::milliseconds{500},
        std::chrono::milliseconds{1000},
        std::chrono::milliseconds{2000}};
    std::optional<mpmd::ScreenRotation> confirmed_orientation;
    std::string last_applied_rotation;
    bool display_rotation_applied = false;

    std::array<ClientState, 4> clients {};

    while (running) {
        const auto posture = mpmd::determine_mode(
            mpmd::read_lid_state(), mpmd::read_tablet_mode());

        if (control.automatic_enabled(posture)) {
            const auto candidate = read_accelerometer_orientation();
            const auto confirmed = rotation_filter.update(candidate);
            if (confirmed) {
                confirmed_orientation = confirmed;
            }
        } else {
            rotation_filter.update(std::nullopt);
        }

        confirmed_orientation = rotation_filter.current();

        if (control.automatic_enabled(posture) && confirmed_orientation) {
            const char* target = xrandr_rotation(*confirmed_orientation);
            if (target && last_applied_rotation != target) {
                if (apply_display_rotation(target)) {
                    last_applied_rotation = target;
                    display_rotation_applied = true;
                    std::cout << "Display rotation: " << target << '\n';
                } else {
                    std::cerr << "Failed to apply display rotation: "
                              << target << '\n';
                }
            }
        } else if (control.mode() == mpmd::RotationMode::automatic &&
                   posture != mpmd::DeviceMode::tablet &&
                   display_rotation_applied) {
            if (apply_display_rotation("normal")) {
                last_applied_rotation = "normal";
                display_rotation_applied = false;
                std::cout << "Display rotation: normal (automatic rotation disabled)\\n";
            } else {
                std::cerr << "Failed to restore normal display rotation\\n";
            }
        } else if (control.mode() == mpmd::RotationMode::manual) {
            last_applied_rotation.clear();
            display_rotation_applied = false;
        }

        std::array<pollfd, 5> poll_fds {};
        poll_fds[0].fd = server_fd;
        poll_fds[0].events = POLLIN;

        for (std::size_t i = 0; i < clients.size(); ++i) {
            if (clients[i].fd < 0) {
                poll_fds[i + 1].fd = -1;
                continue;
            }
            poll_fds[i + 1].fd = clients[i].fd;
            poll_fds[i + 1].events = clients[i].response.empty()
                ? POLLIN
                : POLLOUT;
        }

        const int poll_result = poll(
            poll_fds.data(), poll_fds.size(), 100);
        if (poll_result < 0) {
            if (errno == EINTR) {
                continue;
            }
            std::cerr << "poll: " << std::strerror(errno) << '\n';
            break;
        }
        if (poll_result == 0) {
            continue;
        }
        if (poll_fds[0].revents & POLLIN) {
            while (true) {
                const int accepted_fd = accept4(
                    server_fd, nullptr, nullptr,
                    SOCK_CLOEXEC | SOCK_NONBLOCK);

                if (accepted_fd < 0) {
                    if (errno == EINTR) {
                        continue;
                    }
                    if (errno != EAGAIN && errno != EWOULDBLOCK) {
                        std::cerr << "accept: "
                                  << std::strerror(errno) << '\n';
                    }
                    break;
                }

                ClientState* free_client = nullptr;
                for (auto& client : clients) {
                    if (client.fd < 0) {
                        free_client = &client;
                        break;
                    }
                }

                if (!free_client) {
                    close(accepted_fd);
                    continue;
                }

                free_client->fd = accepted_fd;
            }
        }

        for (std::size_t slot = 0; slot < clients.size(); ++slot) {
            auto& client = clients[slot];
            const short events = poll_fds[slot + 1].revents;

            if (client.fd < 0 || events == 0) {
                continue;
            }

            if (events & POLLIN) {
                char buffer[128];
                bool disconnected = false;
                bool oversized = false;

                while (!client.complete) {
                    const ssize_t count = recv(
                        client.fd, buffer, sizeof(buffer), 0);
                    if (count < 0) {
                        if (errno == EINTR) {
                            continue;
                        }
                        if (errno == EAGAIN || errno == EWOULDBLOCK) {
                            break;
                        }
                        disconnected = true;
                        break;
                    }
                    if (count == 0) {
                        disconnected = true;
                        break;
                    }

                    for (ssize_t i = 0; i < count; ++i) {
                        const unsigned char ch =
                            static_cast<unsigned char>(buffer[i]);
                        if (ch == 10) {
                            client.complete = true;
                            break;
                        }
                        if (ch != 13) {
                            if (client.command.size() >= 128) {
                                oversized = true;
                                break;
                            }
                            client.command += static_cast<char>(ch);
                        }
                    }

                    if (oversized || client.complete) {
                        break;
                    }
                }

                if (disconnected || oversized) {
                    reset_client(client);
                    continue;
                }

                if (client.complete) {
                    const std::string& command = client.command;
                    if (command == "STATUS") {
                        const auto current_posture = mpmd::determine_mode(
                            mpmd::read_lid_state(), mpmd::read_tablet_mode());
                        const char* mode = "automatic";
                        if (control.mode() == mpmd::RotationMode::manual) {
                            mode = "manual";
                        } else if (control.mode() ==
                                   mpmd::RotationMode::hold_to_rotate) {
                            mode = "hold_to_rotate";
                        }
                        client.response =
                            std::string("posture=") +
                            mpmd::to_string(current_posture) +
                            "\nmode=" + mode +
                            "\nmodifier_held=" +
                            (control.modifier_held() ? "1" : "0") +
                            "\nautomatic_enabled=" +
                            (control.automatic_enabled(current_posture) ? "1" : "0") +
                            "\norientation=" +
                            (confirmed_orientation
                                ? rotation_name(*confirmed_orientation)
                                : "UNKNOWN") +
                            "\n";
                    } else if (command == "SET_MODE automatic") {
                        control.set_mode(mpmd::RotationMode::automatic);
                        client.response = "OK\n";
                    } else if (command == "SET_MODE manual") {
                        control.set_mode(mpmd::RotationMode::manual);
                        client.response = "OK\n";
                    } else if (command == "SET_MODE hold_to_rotate") {
                        control.set_mode(mpmd::RotationMode::hold_to_rotate);
                        client.response = "OK\n";
                    } else if (command == "SET_MODIFIER 1") {
                        control.set_modifier_held(true);
                        client.response = "OK\n";
                    } else if (command == "SET_MODIFIER 0") {
                        control.set_modifier_held(false);
                        client.response = "OK\n";
                    } else {
                        client.response = "ERR unknown command\n";
                    }
                }
            }
        }

        for (std::size_t slot = 0; slot < clients.size(); ++slot) {
            auto& client = clients[slot];
            const short events = poll_fds[slot + 1].revents;

            if (client.fd < 0 || events == 0) {
                continue;
            }

            if (!client.response.empty() && (events & POLLOUT)) {
                const ssize_t count = send(
                    client.fd,
                    client.response.data() + client.response_offset,
                    client.response.size() - client.response_offset,
                    MSG_NOSIGNAL);

                if (count > 0) {
                    client.response_offset += static_cast<std::size_t>(count);
                    if (client.response_offset == client.response.size()) {
                        reset_client(client);
                        continue;
                    }
                } else if (count == 0 ||
                           (errno != EINTR &&
                            errno != EAGAIN &&
                            errno != EWOULDBLOCK)) {
                    reset_client(client);
                    continue;
                }
            }

            if (client.fd >= 0 &&
                (events & (POLLERR | POLLHUP | POLLNVAL))) {
                reset_client(client);
            }
        }

    }

    for (auto& client : clients) {
        reset_client(client);
    }
    close(server_fd);
    remove_owned_socket();
    return 0;
}
