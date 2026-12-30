// SPDX-License-Identifier: AGPL-3.0-or-later
// The pads, buttons, encoders, touch strip and lights of Maschine+.
//
// The panel is USB device 17cc:1820. Its HID interface is read and written
// through usbfs, because the developer image has no hidraw. The numbers of the
// controls and of the LEDs are those of the hardware demo that Native
// Instruments ships in that image (ni-maschine-plus-demo).
#pragma once

#include "../src/control_surface.hpp"
#include <array>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include <fcntl.h>
#include <linux/usbdevice_fs.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace panel {
using Target = lab::MidiCommandTarget;

constexpr int Leds = 103, LedSplit = 62, LedStrip = 62, StripLeds = 25, LedPads = 87;
// States of a LED. Colour 0 is off, 31 white; one-colour LEDs take white.
enum State {
    Dim,
    DimFlash,
    Bright,
    Flash
};
constexpr uint8_t White = 31;
constexpr uint8_t led(uint8_t colour, State state) {
    return colour ? uint8_t(colour << 2 | state) : 0;
}
// The palette of the LEDs, as seen by the eye.
struct Colour {
    uint8_t index;
    int r, g, b;
};
constexpr std::array<Colour, 17> Palette = {{{1, 255, 32, 32},
                                             {2, 255, 122, 16},
                                             {3, 255, 160, 64},
                                             {4, 255, 192, 32},
                                             {5, 255, 240, 32},
                                             {6, 160, 255, 32},
                                             {7, 32, 255, 64},
                                             {8, 64, 255, 160},
                                             {9, 32, 255, 255},
                                             {10, 32, 192, 255},
                                             {11, 32, 96, 255},
                                             {12, 128, 96, 255},
                                             {13, 160, 64, 255},
                                             {14, 192, 32, 255},
                                             {15, 255, 32, 255},
                                             {16, 255, 32, 144},
                                             {31, 255, 255, 255}}};
// Nearest colour of the palette, whatever the brightness of the screen colour.
inline uint8_t nearest(int r, int g, int b) {
    const int top = std::max({r, g, b, 1});
    const auto stretch = [&](int c) { // LEDs show pale colours as white
        const int low = std::min({r, g, b});
        return top - low < top / 5 ? 255 : (c - low) * 255 / std::max(1, top - low);
    };
    const int R = stretch(r), G = stretch(g), B = stretch(b);
    long best = 1L << 40;
    uint8_t found = White;
    for (const auto& colour : Palette) {
        const long dr = colour.r - R, dg = colour.g - G, db = colour.b - B, d = dr * dr + dg * dg + db * db;
        if (d < best) {
            best = d;
            found = colour.index;
        }
    }
    return found;
}

struct ButtonInfo {
    int number;
    Target target;
    int led; // -1 without a light
};
constexpr std::array<ButtonInfo, 61> Buttons = {{{56, Target::Channel, 0},
                                                 {53, Target::Plugin, 1},
                                                 {57, Target::Ideas, 2},
                                                 {52, Target::Mixer, 3},
                                                 {58, Target::Browser, 4},
                                                 {51, Target::Sampling, 5},
                                                 {59, Target::ScreenA, 6},
                                                 {50, Target::ScreenB, 7},
                                                 {60, Target::FileSave, 8},
                                                 {49, Target::Settings, 9},
                                                 {61, Target::Auto, 10},
                                                 {48, Target::Macro, 11},
                                                 {64, Target::Soft1, 12},
                                                 {65, Target::Soft2, 13},
                                                 {66, Target::Soft3, 14},
                                                 {67, Target::Soft4, 15},
                                                 {68, Target::Soft5, 16},
                                                 {69, Target::Soft6, 17},
                                                 {70, Target::Soft7, 18},
                                                 {7, Target::Soft8, 19},
                                                 {0, Target::Enter, -1},
                                                 {2, Target::Up, 58},
                                                 {3, Target::Right, 60},
                                                 {4, Target::Down, 61},
                                                 {5, Target::Left, 59},
                                                 {17, Target::Volume, 20},
                                                 {18, Target::Swing, 21},
                                                 {20, Target::NoteRepeat, 22},
                                                 {19, Target::Tempo, 23},
                                                 {21, Target::Lock, 24},
                                                 {38, Target::Pitch, 25},
                                                 {39, Target::Mod, 26},
                                                 {40, Target::Perform, 27},
                                                 {16, Target::Notes, 28},
                                                 {8, Target::GroupA, 29},
                                                 {9, Target::GroupB, 30},
                                                 {10, Target::GroupC, 31},
                                                 {11, Target::GroupD, 32},
                                                 {12, Target::GroupE, 33},
                                                 {13, Target::GroupF, 34},
                                                 {14, Target::GroupG, 35},
                                                 {15, Target::GroupH, 36},
                                                 {41, Target::Restart, 37},
                                                 {42, Target::Erase, 38},
                                                 {43, Target::Tap, 39},
                                                 {44, Target::Follow, 40},
                                                 {45, Target::PlayPause, 41},
                                                 {46, Target::Record, 42},
                                                 {47, Target::Stop, 43},
                                                 {6, Target::Shift, 44},
                                                 {28, Target::FixedVelocity, 45},
                                                 {24, Target::PadMode, 46},
                                                 {25, Target::Keyboard, 47},
                                                 {26, Target::Chords, 48},
                                                 {27, Target::Step, 49},
                                                 {29, Target::Scene, 50},
                                                 {30, Target::Pattern, 51},
                                                 {31, Target::Events, 52},
                                                 {33, Target::Variation, 53},
                                                 {34, Target::Duplicate, 54},
                                                 {35, Target::Select, 55}}};
constexpr std::array<ButtonInfo, 2> MoreButtons = {{{36, Target::Solo, 56}, {37, Target::Mute, 57}}};
inline int ledOf(Target target) {
    for (const auto& button : Buttons)
        if (button.target == target)
            return button.led;
    for (const auto& button : MoreButtons)
        if (button.target == target)
            return button.led;
    return -1;
}
// The panel counts pads from the top left; LABS ONE from the bottom left.
constexpr int padIndex(int id) {
    return (3 - id / 4) * 4 + id % 4;
}

struct Event {
    enum Kind {
        Pad,      // index, value 1..127, 0 on release
        Button,   // index: a Target, value 0 or 1
        Knob,     // index, value: thousandths of a turn
        Encoder,  // value: steps
        Touch,    // index, value 0 or 1
        Strip     // value 0..1000, -1 when the finger leaves
    } kind;
    int index = 0, value = 0;
};

// Turns the input reports of the panel into events.
class Decoder {
public:
    explicit Decoder(std::function<void(const Event&)> handler) : send(std::move(handler)) {}
    void report(const uint8_t* data, size_t size) {
        if (size >= 42 && data[0] == 0x01)
            controls(data + 1);
        else if (size > 1 && data[0] == 0x02)
            pads(data + 1, size - 1);
    }

private:
    std::function<void(const Event&)> send;
    std::array<bool, 80> pressed{};
    std::array<int, 8> knobs{};
    std::array<bool, 16> held{};
    int encoder = 0, stripTop = 1023;
    bool known = false, fingerDown = false;
    static int u16(const uint8_t* p) { return p[0] | p[1] << 8; }
    // Positions wrap around; a very large change is a wrap.
    static int movement(int now, int before, int period) {
        int delta = now - before;
        if (delta > period / 2)
            delta -= period;
        else if (delta < -period / 2)
            delta += period;
        return delta;
    }
    void controls(const uint8_t* d) {
        const auto change = [&](int number, auto&& event) {
            const bool down = d[number / 8] >> (number % 8) & 1;
            if (down == pressed[size_t(number)])
                return;
            pressed[size_t(number)] = down;
            // What is held while LABS ONE starts is not a command.
            if (known)
                event(down);
        };
        const auto button = [&](const ButtonInfo& info) {
            change(info.number, [&](bool down) { send({Event::Button, int(info.target), down}); });
        };
        for (const auto& info : Buttons)
            button(info);
        for (const auto& info : MoreButtons)
            button(info);
        for (int knob = 0; knob < 8; ++knob)
            change(79 - knob, [&](bool down) { send({Event::Touch, knob, down}); });
        const int position = d[10] & 15;
        if (known && position != encoder)
            send({Event::Encoder, 0, movement(position, encoder, 16)});
        encoder = position;
        for (int knob = 0; knob < 8; ++knob) {
            const int value = u16(d + 11 + knob * 2);
            if (known && value != knobs[size_t(knob)])
                send({Event::Knob, knob, movement(value, knobs[size_t(knob)], 1000)});
            knobs[size_t(knob)] = value;
        }
        // 0 is no finger. The largest position is learned, as in NI's demo.
        const int finger = u16(d + 29);
        stripTop = std::max(stripTop, finger);
        if (known && finger)
            send({Event::Strip, 0, finger * 1000 / stripTop});
        else if (known && fingerDown)
            send({Event::Strip, 0, -1}); // the finger is gone
        fingerDown = finger != 0;
        known = true;
    }
    void pads(const uint8_t* d, size_t size) {
        for (size_t i = 0; i + 2 < size && i < 63; i += 3) {
            if (!d[i] && !d[i + 1] && !d[i + 2])
                return;
            if (d[i] > 15)
                continue;
            const int pad = padIndex(d[i]), type = d[i + 1] >> 4, value = (d[i + 1] & 15) << 8 | d[i + 2];
            if (type == 1) {
                held[size_t(pad)] = true;
                send({Event::Pad, pad, std::clamp(1 + value * 127 / 4096, 1, 127)});
            } else if ((type == 2 || type == 3) && held[size_t(pad)]) {
                held[size_t(pad)] = false;
                send({Event::Pad, pad, 0});
            }
        }
    }
};

class Link {
public:
    virtual ~Link() = default;
    // Bytes received, 0 after the time limit, -1 when the panel is gone.
    virtual int read(uint8_t* data, int size, int milliseconds) = 0;
    virtual bool write(const std::vector<uint8_t>& report) = 0;
};

class UsbLink final : public Link {
public:
    static std::unique_ptr<UsbLink> open(std::string& error) {
        namespace fs = std::filesystem;
        std::error_code ec;
        for (const auto& device : fs::directory_iterator("/sys/bus/usb/devices", ec)) {
            if (text(device.path() / "idVendor") != "17cc" || text(device.path() / "idProduct") != "1820")
                continue;
            for (const auto& part : fs::directory_iterator(device.path(), ec)) {
                if (text(part.path() / "bInterfaceClass") != "03")
                    continue;
                auto link = std::unique_ptr<UsbLink>(new UsbLink);
                link->interface = unsigned(std::stoul("0" + text(part.path() / "bInterfaceNumber"), nullptr, 16));
                for (const auto& endpoint : fs::directory_iterator(part.path(), ec)) {
                    if (endpoint.path().filename().string().rfind("ep_", 0) != 0 ||
                        text(endpoint.path() / "type") != "Interrupt")
                        continue;
                    const auto address = unsigned(std::stoul("0" + text(endpoint.path() / "bEndpointAddress"), nullptr, 16));
                    (address & 0x80 ? link->input : link->output) = address;
                }
                char path[64];
                std::snprintf(path, sizeof path, "/dev/bus/usb/%03d/%03d", std::atoi(text(device.path() / "busnum").c_str()),
                              std::atoi(text(device.path() / "devnum").c_str()));
                link->file = ::open(path, O_RDWR | O_CLOEXEC);
                if (link->file < 0) {
                    error = std::string(path) + " : " + std::strerror(errno);
                    return nullptr;
                }
                // Takes the interface from the kernel, but never from another program.
                usbdevfs_disconnect_claim claim{};
                claim.interface = link->interface;
                claim.flags = USBDEVFS_DISCONNECT_CLAIM_EXCEPT_DRIVER;
                std::strcpy(claim.driver, "usbfs");
                if (ioctl(link->file, USBDEVFS_DISCONNECT_CLAIM, &claim) < 0) {
                    error = errno == EBUSY ? "la surface est utilisée par un autre programme (la démo NI ?)"
                                           : std::strerror(errno);
                    return nullptr;
                }
                link->claimed = true;
                return link;
            }
        }
        error = "surface de Maschine+ introuvable";
        return nullptr;
    }
    ~UsbLink() override {
        if (claimed) {
            ioctl(file, USBDEVFS_RELEASEINTERFACE, &interface);
            usbdevfs_ioctl connect{int(interface), USBDEVFS_CONNECT, nullptr};
            ioctl(file, USBDEVFS_IOCTL, &connect);
        }
        if (file >= 0)
            close(file);
    }
    int read(uint8_t* data, int size, int milliseconds) override {
        usbdevfs_bulktransfer transfer{input, unsigned(size), unsigned(milliseconds), data};
        const int count = ioctl(file, USBDEVFS_BULK, &transfer);
        return count >= 0 ? count : errno == ETIMEDOUT || errno == EINTR ? 0 : -1;
    }
    bool write(const std::vector<uint8_t>& report) override {
        auto copy = report;
        usbdevfs_bulktransfer transfer{output, unsigned(copy.size()), 1000, copy.data()};
        return ioctl(file, USBDEVFS_BULK, &transfer) >= 0;
    }

private:
    int file = -1;
    unsigned interface = 0, input = 0x81, output = 0x01;
    bool claimed = false;
    static std::string text(const std::filesystem::path& path) {
        std::ifstream in(path);
        std::string value;
        in >> value;
        return value;
    }
};

// For the tests: input reports as lines of hexadecimal, "wait N" between them.
// The output reports go to FILE.out.
class FileLink final : public Link {
public:
    explicit FileLink(const std::string& path) : in(path), out(path + ".out") {}
    int read(uint8_t* data, int size, int milliseconds) override {
        std::string line;
        if (!std::getline(in, line)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
            return 0;
        }
        std::istringstream words(line);
        std::string word;
        int count = 0;
        while (words >> word) {
            if (word == "wait") {
                int time = 0;
                words >> time;
                std::this_thread::sleep_for(std::chrono::milliseconds(time));
                return 0;
            }
            if (count < size)
                data[count++] = uint8_t(std::stoi(word, nullptr, 16));
        }
        return count;
    }
    bool write(const std::vector<uint8_t>& report) override {
        std::lock_guard lock(mutex);
        for (auto byte : report)
            out << std::hex << int(byte) << ' ';
        out << std::endl;
        return bool(out);
    }

private:
    std::ifstream in;
    std::ofstream out;
    std::mutex mutex;
};

class Panel {
public:
    Panel(std::unique_ptr<Link> connection, std::function<void(const Event&)> handler)
        : link(std::move(connection)), decoder(std::move(handler)) {
        // Standalone mode, as the Maschine application sets it.
        std::vector<uint8_t> command(33, 0);
        command[0] = 0xf4;
        command[1] = 0x01;
        command[2] = 0x40;
        command[3] = 0x02;
        link->write(command);
        reader = std::thread([this] { read(); });
        writer = std::thread([this] { light(); });
    }
    ~Panel() {
        alive = false;
        changed.notify_all();
        reader.join();
        writer.join();
        if (!lost)
            sendLights({}, true);
    }
    void setLights(const std::array<uint8_t, Leds>& next) {
        {
            std::lock_guard lock(mutex);
            if (wanted == next)
                return;
            wanted = next;
        }
        changed.notify_all();
    }
    bool gone() const { return lost; }

private:
    std::unique_ptr<Link> link;
    Decoder decoder;
    std::atomic<bool> alive{true}, lost{false};
    std::mutex mutex;
    std::condition_variable changed;
    std::array<uint8_t, Leds> wanted{}, sent{};
    std::thread reader, writer;
    void read() {
        pthread_setname_np(pthread_self(), "surface");
        uint8_t data[64];
        while (alive && !lost) {
            const int count = link->read(data, sizeof data, 200);
            if (count < 0) {
                lost = true;
                std::fprintf(stderr, "LABS ONE : la surface ne répond plus\n");
            } else if (count)
                decoder.report(data, size_t(count));
        }
    }
    void sendLights(const std::array<uint8_t, Leds>& next, bool all) {
        const std::array<std::array<int, 3>, 2> reports = {{{0x80, 0, LedSplit}, {0x81, LedSplit, Leds}}};
        for (const auto& [id, first, last] : reports) {
            if (!all && std::equal(next.begin() + first, next.begin() + last, sent.begin() + first))
                continue;
            std::vector<uint8_t> report{uint8_t(id)};
            report.insert(report.end(), next.begin() + first, next.begin() + last);
            if (!link->write(report))
                lost = true;
        }
        sent = next;
    }
    void light() {
        bool first = true;
        while (alive && !lost) {
            std::array<uint8_t, Leds> next;
            {
                std::unique_lock lock(mutex);
                changed.wait_for(lock, std::chrono::milliseconds(200), [&] { return !alive || wanted != sent; });
                next = wanted;
            }
            sendLights(next, std::exchange(first, false));
        }
    }
};
} // namespace panel
