#pragma once

// Pinedra's default button list ends at Start. Query only the additional
// controls on the physical gamepad. MiSTer keeps ownership of the event stream.
#include <array>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace Mdk::Engine::Platform {
class PadExtras {
public:
    struct State {
        bool l2 = false, r2 = false, l3 = false, r3 = false;
    };

    PadExtras() = default;
    PadExtras(const PadExtras&) = delete;
    PadExtras& operator=(const PadExtras&) = delete;
    ~PadExtras() { disconnect(); }

    State sample() {
        using Clock = std::chrono::steady_clock;
        const auto now = Clock::now();
        if (now >= nextScan) {
            nextScan = now + std::chrono::seconds(2);
            const int event = singleGamepad();
            if (event != current) {
                disconnect();
                if (event >= 0) connect(event);
            }
        }
        if (fd < 0) return {};
        Keys keys{};
        if (ioctl(fd, EVIOCGKEY(sizeof keys), keys.data()) < 0) {
            disconnect();
            return {};
        }
        return {trigger(ABS_Z, key(keys, BTN_TL2)), trigger(ABS_RZ, key(keys, BTN_TR2)),
                key(keys, BTN_THUMBL), key(keys, BTN_THUMBR)};
    }

    bool connected() const { return fd >= 0; }

    static bool pulled(const input_absinfo& a, bool digital) {
        if (a.minimum < 0 || a.maximum <= a.minimum) return digital;
        return a.value > a.minimum + (a.maximum - a.minimum) / 2;
    }

private:
    using Keys = std::array<unsigned char, (KEY_CNT + 7) / 8>;
    int fd = -1, current = -1;
    bool analog = false;
    std::chrono::steady_clock::time_point nextScan{};

    static bool key(const Keys& keys, int code) {
        return (keys[code / 8] & (1u << (code % 8))) != 0;
    }

    // Only joystick devices with a hardware parent. A software pad (e.g.
    // Zaparoo) has none. With several physical pads we cannot identify
    // MiSTer's player one, so keep its normal SDL mapping exclusively.
    static int singleGamepad() {
        DIR* inputs = opendir("/sys/class/input");
        if (!inputs) return -1;
        int result = -1;
        while (const auto* entry = readdir(inputs)) {
            int js;
            if (std::sscanf(entry->d_name, "js%d", &js) != 1) continue;
            char path[96];
            std::snprintf(path, sizeof path, "/sys/class/input/js%d/device", js);
            DIR* pad = opendir(path);
            if (!pad) continue;
            int event = -1;
            if (faccessat(dirfd(pad), "device", F_OK, 0) == 0) {
                while (const auto* node = readdir(pad))
                    if (std::sscanf(node->d_name, "event%d", &event) == 1) break;
            }
            closedir(pad);
            if (event < 0) continue;
            if (result >= 0) {
                result = -1;
                break;
            }
            result = event;
        }
        closedir(inputs);
        return result;
    }

    void connect(int event) {
        char path[64];
        std::snprintf(path, sizeof path, "/dev/input/event%d", event);
        fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) return;
        Keys keys{};
        if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keys), keys.data()) < 0 ||
            !key(keys, BTN_SOUTH) || !key(keys, BTN_EAST)) {
            disconnect();
            return;
        }
        // Some pads use Z/RZ for the right stick. Require separate RX/RY.
        input_absinfo a{};
        analog = ioctl(fd, EVIOCGABS(ABS_RX), &a) == 0 && ioctl(fd, EVIOCGABS(ABS_RY), &a) == 0 &&
                 ioctl(fd, EVIOCGABS(ABS_Z), &a) == 0 && ioctl(fd, EVIOCGABS(ABS_RZ), &a) == 0;
        current = event;
    }

    bool trigger(int axis, bool digital) const {
        input_absinfo a{};
        return analog && ioctl(fd, EVIOCGABS(axis), &a) == 0 ? pulled(a, digital) : digital;
    }

    void disconnect() {
        if (fd >= 0) close(fd);
        fd = current = -1;
    }
};
}
