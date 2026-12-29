// SPDX-License-Identifier: AGPL-3.0-or-later
// KICK for Linux, drawn on two 480x272 displays like those of Maschine+.
//
// The application itself is the Windows one: this file includes its sources and
// replaces the window with two display images, the menus and dialogs with pages
// on those displays, and the mouse with the controls of the hardware.
#define wWinMain kickWindowsMain
#include "../src/windows.cpp"
#undef wWinMain
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_WRITE_STATIC
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "vendor/stb_image_write.h"
#pragma GCC diagnostic pop
#include <csignal>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <sstream>
#include <fcntl.h>
#include <linux/fb.h>
#include <poll.h>
#include <pthread.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {
namespace fs = std::filesystem;
using Target = lab::MidiCommandTarget;

// The case of Maschine+ hides the last two rows of each display.
constexpr int ScreenWidth = 480, ScreenHeight = 272, VisibleHeight = 270, SoftHeight = 24;

// Names of the buttons in the control protocol, in MidiCommandTarget order.
const std::array<const char*, lab::MidiCommandCount> buttonNames = {
    "play",      "stop",        "shift",     "push",    "up",       "down",           "left",     "right",
    "page-left", "page-right",  "turn",      "back",    "soft1",    "soft2",          "soft3",    "soft4",
    "soft5",     "soft6",       "soft7",     "soft8",   "group-a",  "group-b",        "group-c",  "group-d",
    "group-e",   "group-f",     "group-g",   "group-h", "pad-mode", "keyboard",       "chords",   "step",
    "restart",   "erase",       "tap",       "follow",  "record",   "fixed-velocity", "scene",    "pattern",
    "events",    "variation",   "duplicate", "select",  "solo",     "mute",           "volume",   "swing",
    "tempo",     "note-repeat", "lock",      "pitch",   "mod",      "perform",        "notes",    "channel",
    "plugin",    "ideas",       "mixer",     "browser", "sampling", "file",           "settings", "auto",
    "macro",     "soft9",       "soft10",    "soft11",  "soft12",   "soft13",         "soft14",   "soft15",
    "soft16",    "slide",       "copy",      "paste"};

struct Control {
    enum Kind {
        Pad,
        Button,
        Knob,
        Turn,
        Wait,
        Shot,
        Print,
        Quit,
        Bad
    } kind = Bad;
    int index = 0, value = 0;
    std::string text;
};

Control parseControl(const std::string& line) {
    std::istringstream in(line);
    std::string word;
    Control c;
    c.text = line;
    in >> word;
    const auto number = [&](int& to, int low, int high) {
        return bool(in >> to) && to >= low && to <= high;
    };
    if (word == "pad") {
        if (number(c.index, 1, 16) && number(c.value, 0, 127)) {
            --c.index;
            c.kind = Control::Pad;
        }
    } else if (word == "knob") {
        if (number(c.index, 1, 8) && number(c.value, -64, 64)) {
            --c.index;
            c.kind = Control::Knob;
        }
    } else if (word == "turn") {
        if (number(c.value, -64, 64))
            c.kind = Control::Turn;
    } else if (word == "button") {
        std::string name;
        in >> name;
        c.value = -1;
        int down;
        if (in >> down)
            c.value = down != 0;
        for (int i = 0; i < lab::MidiCommandCount; ++i)
            if (name == buttonNames[size_t(i)] && i != int(Target::Turn)) {
                c.index = i;
                c.kind = Control::Button;
            }
    } else if (word == "wait") {
        if (number(c.value, 0, 60000))
            c.kind = Control::Wait;
    } else if (word == "shot") {
        std::string path;
        if (in >> path) {
            c.text = path;
            c.kind = Control::Shot;
        }
    } else if (word == "print")
        c.kind = Control::Print;
    else if (word == "quit")
        c.kind = Control::Quit;
    return c;
}

// Reads controls as lines of text. A hardware driver, a test script and a
// remote shell can all drive KICK this way.
class ControlInput {
public:
    ~ControlInput() {
        alive = false;
        if (thread.joinable())
            thread.join();
        if (file > 0)
            close(file);
    }
    bool start(const std::string& path) {
        if (path == "-")
            file = 0;
        else {
            struct stat info {};
            if (stat(path.c_str(), &info) != 0 && mkfifo(path.c_str(), 0600) != 0)
                return false;
            // Read and write keeps a FIFO open when a writer goes away.
            file = open(path.c_str(),
                        (stat(path.c_str(), &info) == 0 && S_ISFIFO(info.st_mode) ? O_RDWR : O_RDONLY) |
                            O_CLOEXEC);
            if (file < 0)
                return false;
        }
        alive = true;
        thread = std::thread([this] { run(); });
        return true;
    }
    bool next(Control& out) {
        std::lock_guard lock(mutex);
        if (queue.empty())
            return false;
        out = queue.front();
        queue.pop_front();
        return true;
    }
    bool finished() {
        std::lock_guard lock(mutex);
        return ended && queue.empty();
    }

private:
    int file = -1;
    std::atomic<bool> alive{false};
    std::thread thread;
    std::mutex mutex;
    std::deque<Control> queue;
    bool ended = false;
    void run() {
        std::string pending;
        char data[512];
        while (alive) {
            pollfd p{file, POLLIN, 0};
            if (::poll(&p, 1, 50) <= 0)
                continue;
            const auto n = ::read(file, data, sizeof data);
            if (n <= 0) {
                add(pending);
                {
                    std::lock_guard lock(mutex);
                    ended = true;
                }
                compat::wake();
                return;
            }
            for (ssize_t i = 0; i < n; ++i) {
                if (data[i] != '\n') {
                    pending += data[i];
                    continue;
                }
                add(pending);
                pending.clear();
            }
            compat::wake();
        }
    }
    void add(const std::string& line) {
        if (line.empty() || line[0] == '#')
            return;
        auto control = parseControl(line);
        if (control.kind == Control::Bad) {
            std::fprintf(stderr, "KICK: commande inconnue : %s\n", line.c_str());
            return;
        }
        std::lock_guard lock(mutex);
        queue.push_back(std::move(control));
    }
};

// One Linux framebuffer, 32-bit XRGB.
class Framebuffer {
public:
    ~Framebuffer() {
        if (memory)
            munmap(memory, size);
        if (file >= 0)
            close(file);
    }
    bool open(const std::string& path) {
        file = ::open(path.c_str(), O_RDWR | O_CLOEXEC);
        fb_var_screeninfo variable{};
        fb_fix_screeninfo fixed{};
        if (file < 0 || ioctl(file, FBIOGET_VSCREENINFO, &variable) ||
            ioctl(file, FBIOGET_FSCREENINFO, &fixed)) {
            std::perror(path.c_str());
            return false;
        }
        if (variable.bits_per_pixel != 32) {
            std::fprintf(stderr, "%s : %u bits par pixel, 32 attendus\n", path.c_str(),
                         variable.bits_per_pixel);
            return false;
        }
        width = int(variable.xres);
        height = int(variable.yres);
        stride = fixed.line_length;
        size = size_t(stride) * variable.yres;
        void* mapped = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, file, 0);
        if (mapped == MAP_FAILED) {
            std::perror(path.c_str());
            return false;
        }
        memory = static_cast<char*>(mapped);
        return true;
    }
    int columns() const { return width; }
    void show(const compat::Image& image, int left = 0) {
        for (int y = 0; y < std::min(height, image.height); ++y)
            std::memcpy(memory + size_t(y) * stride + size_t(left) * 4,
                        image.pixels.data() + size_t(y) * image.width,
                        size_t(std::clamp(width - left, 0, image.width)) * 4);
    }

private:
    int file = -1, width = 0, height = 0;
    unsigned stride = 0;
    size_t size = 0;
    char* memory = nullptr;
};

class Machine {
public:
    App app;
    ControlInput input;
    std::vector<std::unique_ptr<Framebuffer>> framebuffers;
    bool stopping = false;
    // Without controls to answer them, menus and dialogs cancel themselves.
    bool interactive = false;

    Machine() {
        auto& pages = compat::pages();
        pages.menu = [this](HMENU menu) {
            return runMenu(menu);
        };
        pages.message = [this](const std::wstring& title, const std::wstring& message, UINT buttons) {
            return runMessage(title, message, buttons);
        };
        pages.file = [this](const compat::FileRequest& request) {
            return runFiles(request);
        };
        pages.name = [this](const std::wstring& title, std::wstring& value) {
            return runName(title, value);
        };
        pages.location = [this](const std::string& path) {
            app.status = L"Dossier : " + wide(path);
        };
    }
    ~Machine() { compat::pages() = {}; }

    bool openFramebuffers(const std::string& list) {
        std::istringstream in(list);
        for (std::string path; std::getline(in, path, ',');) {
            auto screen = std::make_unique<Framebuffer>();
            if (!screen->open(path))
                return false;
            framebuffers.push_back(std::move(screen));
        }
        return !framebuffers.empty();
    }

    void step(int milliseconds) {
        compat::pump(milliseconds);
        for (Control control; !stopping && wait() && input.next(control);)
            apply(control);
        if (compat::takeInvalid())
            render();
    }
    bool finished() { return stopping || (input.finished() && wait()); }
    void render() {
        if (app.paintSnapshotDirty || !app.engine.refreshRuntimeSnapshot(*app.paintSnapshot)) {
            app.engine.snapshotInto(*app.paintSnapshot);
            app.paintSnapshotDirty = false;
        }
        const auto& snapshot = *app.paintSnapshot;
        app.padGroup = snapshot.group;
        for (int display = 0; display < 2; ++display) {
            auto* dc = compat::createDc(screens[size_t(display)]);
            app.fill(dc, {0, 0, ScreenWidth, ScreenHeight}, app.themeBackground);
            if (page.open && page.display == display)
                paintPage(dc);
            else if (app.tab == 1)
                paintSampleEditor(dc, display, snapshot);
            else
                paintDisplay(dc, display, snapshot);
            compat::destroyDc(dc);
        }
        paintStatus();
        if (framebuffers.size() == 1 && framebuffers[0]->columns() >= 2 * ScreenWidth) {
            framebuffers[0]->show(screens[0]);
            framebuffers[0]->show(screens[1], ScreenWidth);
        } else
            for (size_t i = 0; i < std::min<size_t>(2, framebuffers.size()); ++i)
                framebuffers[i]->show(screens[i]);
    }
    bool shot(const std::string& path) {
        render();
        // Both displays side by side, with a gap.
        compat::Image image(2 * ScreenWidth + 16, ScreenHeight);
        std::fill(image.pixels.begin(), image.pixels.end(), 0xff000000u);
        for (int display = 0; display < 2; ++display)
            for (int y = 0; y < ScreenHeight; ++y)
                std::copy_n(screens[size_t(display)].pixels.begin() + size_t(y) * ScreenWidth, ScreenWidth,
                            image.pixels.begin() + size_t(y) * image.width +
                                size_t(display) * (ScreenWidth + 16));
        return writePng(image, path);
    }
    bool shotDesktop(const std::string& path) {
        compat::Image image(DesignWidth, DesignHeight);
        auto* dc = compat::createDc(image);
        app.width = DesignWidth;
        app.height = DesignHeight;
        app.paintSnapshotDirty = true;
        app.paint(dc);
        compat::destroyDc(dc);
        return writePng(image, path);
    }

private:
    // A menu, a message, a folder or a name being edited. It covers one display.
    struct Page {
        bool open = false, editing = false;
        int display = 0, selected = 0, scroll = 0, cursor = 0;
        std::wstring title, message, edited;
        std::vector<std::wstring> rows;
        std::vector<bool> enabled;
        std::array<std::wstring, 4> soft{};
    } page;
    std::array<compat::Image, 2> screens{compat::Image(ScreenWidth, ScreenHeight),
                                         compat::Image(ScreenWidth, ScreenHeight)};
    std::wstring shownStatus;
    ULONGLONG statusUntil = 0, waitUntil = 0;
    static constexpr int Rows = 8;

    bool wait() const { return GetTickCount64() >= waitUntil; }
    static bool writePng(const compat::Image& image, const std::string& path) {
        std::vector<unsigned char> bytes;
        bytes.reserve(image.pixels.size() * 3);
        for (auto p : image.pixels) {
            bytes.push_back(static_cast<unsigned char>(p >> 16));
            bytes.push_back(static_cast<unsigned char>(p >> 8));
            bytes.push_back(static_cast<unsigned char>(p));
        }
        return stbi_write_png(path.c_str(), image.width, image.height, 3, bytes.data(), image.width * 3) != 0;
    }

    // Drawing ----------------------------------------------------------------
    // Maps a part of KICK's 1600x900 surface to a part of a display.
    static void map(HDC dc, Box from, Box to) {
        SetMapMode(dc, MM_ANISOTROPIC);
        SetWindowOrgEx(dc, from.x, from.y, nullptr);
        SetWindowExtEx(dc, from.w, from.h, nullptr);
        SetViewportOrgEx(dc, to.x, to.y, nullptr);
        SetViewportExtEx(dc, to.w, to.h, nullptr);
    }
    void paintDisplay(HDC dc, int display, const lab::Snapshot& snapshot) {
        const auto box = app.surfaceDisplayBox(display);
        const int saved = SaveDC(dc);
        compat::setMinimumTextSize(dc, 11.5f);
        map(dc, {box.x, box.y, box.w, box.h}, {0, SoftHeight, ScreenWidth, VisibleHeight - SoftHeight});
        app.paintSurfaceDisplay(dc, display, snapshot);
        // The surface draws its frame above the page, where the labels go.
        RestoreDC(dc, saved);
        app.fill(dc, {0, 0, ScreenWidth, SoftHeight}, app.themeBackground);
        for (int soft = 0; soft < 4; ++soft)
            app.button(dc, softBox(soft), app.surfaceSoftLabel(display, soft, snapshot));
    }
    // The sample editor is one wide page. Each display shows half of it.
    void paintSampleEditor(HDC dc, int display, const lab::Snapshot& snapshot) {
        const int saved = SaveDC(dc);
        compat::setMinimumTextSize(dc, 10);
        map(dc, {display * 600, 90, 600, 720}, {0, 0, ScreenWidth, VisibleHeight});
        app.paintEditor(dc, snapshot);
        RestoreDC(dc, saved);
    }
    static Box softBox(int soft) { return {2 + soft * 120, 1, 116, SoftHeight - 2}; }
    void paintPage(HDC dc) {
        compat::setMinimumTextSize(dc, 0);
        for (int i = 0; i < 4; ++i)
            if (!page.soft[size_t(i)].empty())
                app.button(dc, softBox(i), page.soft[size_t(i)]);
        app.text(dc, {10, 27, 460, 24}, page.title, 15, accent, FW_SEMIBOLD);
        app.fill(dc, {10, 52, 460, 1}, line);
        if (!page.message.empty())
            app.text(dc, {10, 62, 460, 200}, page.message, 16, ink, FW_NORMAL, DT_LEFT | DT_WORDBREAK);
        if (page.editing)
            paintName(dc);
        for (int row = 0; row < Rows && page.scroll + row < int(page.rows.size()); ++row) {
            const int index = page.scroll + row;
            const Box b{6, 56 + row * 26, 462, 25};
            const bool current = index == page.selected;
            if (current)
                app.round(dc, b, accent, accent);
            app.text(dc, {b.x + 8, b.y, b.w - 16, b.h}, page.rows[size_t(index)], 15,
                     current                       ? bg
                     : page.enabled[size_t(index)] ? ink
                                                   : muted,
                     current ? FW_SEMIBOLD : FW_NORMAL);
        }
        if (int(page.rows.size()) > Rows) {
            const int track = Rows * 26, height = std::max(12, track * Rows / int(page.rows.size()));
            app.fill(dc,
                     {473, 56 + (track - height) * page.scroll / std::max(1, int(page.rows.size()) - Rows), 4,
                      height},
                     muted);
        }
    }
    void paintName(HDC dc) {
        // Shows the characters around the cursor.
        constexpr int Cells = 18;
        const int first =
            std::clamp(page.cursor - Cells / 2, 0, std::max(0, int(page.edited.size()) + 1 - Cells));
        for (int i = 0; i < Cells; ++i) {
            const int at = first + i;
            const Box cell{15 + i * 25, 90, 24, 40};
            const bool current = at == page.cursor;
            app.round(dc, cell, current ? accent : panel, current ? accent : line);
            if (at < int(page.edited.size()))
                app.text(dc, cell, std::wstring(1, page.edited[size_t(at)]), 20, current ? bg : ink,
                         FW_SEMIBOLD, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        app.text(
            dc, {10, 150, 460, 60},
            L"Tourne pour choisir le caractère. Gauche et droite déplacent le curseur. Appuie sur l’encodeur pour valider.",
            14, muted, FW_NORMAL, DT_LEFT | DT_WORDBREAK);
    }
    void paintStatus() {
        const auto error = app.audio.error.load();
        const auto text = error ? L"Audio indisponible. Ouvre SETTINGS pour choisir une sortie." : app.status;
        if (text != shownStatus) {
            shownStatus = text;
            statusUntil = GetTickCount64() + 2500;
        }
        if ((!error && GetTickCount64() > statusUntil) || text.empty() || page.open)
            return;
        auto* dc = compat::createDc(screens[size_t(app.surface.focusedDisplay)]);
        compat::setMinimumTextSize(dc, 0);
        app.round(dc, {4, VisibleHeight - 42, 472, 40}, RGB(38, 49, 63), error ? RGB(255, 133, 103) : accent);
        app.text(dc, {12, VisibleHeight - 40, 456, 36}, text, 12, ink, FW_SEMIBOLD, DT_LEFT | DT_WORDBREAK);
        compat::destroyDc(dc);
    }

    // Controls ---------------------------------------------------------------
    void apply(const Control& c) {
        app.paintSnapshotDirty = true;
        try {
            switch (c.kind) {
                case Control::Pad:
                    app.dispatch({lab::SurfaceAction::PadPress, c.index, c.value, 0, c.value > 0});
                    break;
                case Control::Knob:
                    app.dispatch({lab::SurfaceAction::QLinkTurn, c.index % 4, c.value, c.index / 4});
                    break;
                case Control::Turn:
                    app.dispatch({lab::SurfaceAction::CenterTurn, 0, c.value});
                    break;
                case Control::Button:
                    if (app.tab == 1 && c.value != 0 && c.index == int(Target::Back)) {
                        app.tab = 0;
                        break;
                    }
                    if (c.value != 0)
                        app.dispatchMidiCommand(c.index, true);
                    if (c.value <= 0)
                        app.dispatchMidiCommand(c.index, false);
                    break;
                default:
                    common(c);
            }
        } catch (const std::exception& e) {
            app.status = L"Erreur de commande : " + wide(e.what());
        }
        InvalidateRect(app.window, nullptr, FALSE);
    }
    void common(const Control& c) {
        if (c.kind == Control::Wait)
            waitUntil = GetTickCount64() + ULONGLONG(c.value);
        else if (c.kind == Control::Shot) {
            if (!shot(c.text))
                std::fprintf(stderr, "KICK: image non écrite : %s\n", c.text.c_str());
        } else if (c.kind == Control::Print)
            print();
        else if (c.kind == Control::Quit)
            stopping = true;
    }
    void print() {
        const auto s = app.engine.snapshot();
        std::printf("tab=%d page=%d pad=%d A=%d B=%d playing=%d tempo=%g sequence=%d status=%s\n", app.tab,
                    page.open ? 1 : 0, app.selected + 1, int(app.surface.displays[0].module),
                    int(app.surface.displays[1].module), s.playing ? 1 : 0, s.tempo, s.sequence + 1,
                    utf8(app.status).c_str());
        std::fflush(stdout);
    }

    // Pages ------------------------------------------------------------------
    enum Answer {
        None,
        Cancel,
        Accept,
        Previous,
        Next,
        Soft2,
        Soft3
    };
    void openPage(const std::wstring& title, std::array<std::wstring, 4> soft) {
        page = {};
        page.open = true;
        page.display = app.surface.focusedDisplay;
        page.title = title;
        page.soft = std::move(soft);
    }
    void setRows(std::vector<std::wstring> rows, std::vector<bool> enabled = {}) {
        page.rows = std::move(rows);
        page.enabled = enabled.empty() ? std::vector<bool>(page.rows.size(), true) : std::move(enabled);
        page.selected = page.scroll = 0;
        move(0);
    }
    void move(int delta) {
        const int count = int(page.rows.size());
        if (!count)
            return;
        int at = std::clamp(page.selected + delta, 0, count - 1);
        const int way = delta < 0 ? -1 : 1;
        while (at >= 0 && at < count && !page.enabled[size_t(at)])
            at += way;
        if (at >= 0 && at < count)
            page.selected = at;
        else if (!page.enabled[size_t(page.selected)])
            for (int i = 0; i < count; ++i)
                if (page.enabled[size_t(i)]) {
                    page.selected = i;
                    break;
                }
        page.scroll = std::clamp(page.scroll, std::max(0, page.selected - Rows + 1), page.selected);
    }
    // Waits for one control while the page is open. The sound keeps running.
    bool pageControl(Control& c) {
        for (;;) {
            render();
            while (wait() && input.next(c)) {
                if (c.kind == Control::Pad || c.kind == Control::Button || c.kind == Control::Knob ||
                    c.kind == Control::Turn) {
                    if (c.kind == Control::Pad) {
                        if (!c.value)
                            app.dispatch({lab::SurfaceAction::PadPress, c.index, 0, 0, false});
                        continue;
                    }
                    // A tap has no separate release. Shift stays usable.
                    if (c.kind == Control::Button && c.value == 0) {
                        if (c.index == int(Target::Shift))
                            app.dispatchMidiCommand(c.index, false);
                        continue;
                    }
                    return true;
                }
                common(c);
            }
            int code;
            if (finished() || compat::quitRequested(code))
                return false;
            compat::pump(33);
        }
    }
    Answer answer(const Control& c) {
        if (c.kind == Control::Turn || c.kind == Control::Knob) {
            move(c.value);
            return None;
        }
        const int soft = page.display * 4 + int(Target::Soft1);
        switch (static_cast<Target>(c.index)) {
            case Target::Up:
                move(-1);
                return None;
            case Target::Down:
                move(1);
                return None;
            case Target::Left:
                return Previous;
            case Target::Right:
                return Next;
            case Target::Enter:
                return Accept;
            case Target::Back:
                return Cancel;
            case Target::PlayPause:
            case Target::Stop:
                app.dispatchMidiCommand(c.index, true);
                return None;
            default:
                break;
        }
        if (c.index == soft)
            return Cancel;
        if (c.index == soft + 1)
            return Soft2;
        if (c.index == soft + 2)
            return Soft3;
        if (c.index == soft + 3)
            return Accept;
        return None;
    }
    struct Closer {
        Page& page;
        Page before;
        explicit Closer(Page& p) : page(p), before(p) {}
        ~Closer() { page = before; }
    };

    int runMenu(HMENU menu) {
        if (!interactive)
            return 0;
        Closer closer(page);
        std::vector<HMENU> path{menu};
        int chosen = 0;
        const auto show = [&](int selected) {
            openPage(L"MENU", {L"RETOUR", L"", L"", L"OK"});
            std::vector<std::wstring> rows;
            std::vector<bool> enabled;
            for (const auto& item : compat::menuItems(path.back())) {
                const bool separator = item.flags & MF_SEPARATOR;
                rows.push_back(separator ? L""
                                         : (item.flags & MF_CHECKED ? L"• " : L"") + item.label +
                                               (item.submenu ? L"  ›" : L""));
                enabled.push_back(!separator && !(item.flags & MF_GRAYED));
            }
            setRows(std::move(rows), std::move(enabled));
            move(selected);
        };
        show(0);
        for (Control c; pageControl(c);) {
            const auto a = answer(c);
            if (a == Cancel || a == Previous) {
                if (path.size() == 1) {
                    if (a == Cancel)
                        return 0;
                    continue;
                }
                path.pop_back();
                show(0);
            } else if (a == Accept || a == Next) {
                const auto& items = compat::menuItems(path.back());
                if (items.empty() || !page.enabled[size_t(page.selected)])
                    continue;
                const auto& item = items[size_t(page.selected)];
                if (item.submenu) {
                    path.push_back(item.submenu);
                    show(0);
                } else if (a == Accept) {
                    chosen = int(item.id);
                    break;
                }
            }
        }
        return chosen;
    }
    int runMessage(const std::wstring& title, const std::wstring& message, UINT buttons) {
        const int refusal = buttons == MB_OK ? IDOK : buttons == MB_YESNO ? IDNO : IDCANCEL;
        if (!interactive) {
            std::fprintf(stderr, "KICK: %s : %s\n", utf8(title).c_str(), utf8(message).c_str());
            return refusal;
        }
        Closer closer(page);
        openPage(title, buttons == MB_OK      ? std::array<std::wstring, 4>{L"", L"", L"", L"OK"}
                        : buttons == MB_YESNO ? std::array<std::wstring, 4>{L"NON", L"", L"", L"OUI"}
                                              : std::array<std::wstring, 4>{L"ANNULER", L"", L"NON", L"OUI"});
        page.message = message;
        for (Control c; pageControl(c);) {
            const auto a = answer(c);
            // Pressing the encoder must not confirm a question by accident.
            if (a == Accept && (buttons == MB_OK || c.index != int(Target::Enter)))
                return buttons == MB_OK ? IDOK : IDYES;
            if (a == Cancel)
                return refusal;
            if (a == Soft3 && buttons == MB_YESNOCANCEL)
                return IDNO;
        }
        return refusal;
    }
    bool runName(const std::wstring& title, std::wstring& value) {
        if (!interactive)
            return false;
        static const std::wstring letters =
            L" ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_().éèàç";
        Closer closer(page);
        openPage(title, {L"ANNULER", L"EFFACER", L"INSÉRER", L"OK"});
        page.editing = true;
        page.edited = value;
        page.cursor = int(value.size());
        // A field that holds a number is turned as a whole.
        const bool numeric =
            !value.empty() && value.size() < 7 &&
            std::all_of(value.begin(), value.end(), [](wchar_t c) { return c >= '0' && c <= '9'; });
        for (Control c; pageControl(c);) {
            auto& text = page.edited;
            if (c.kind == Control::Turn || c.kind == Control::Knob) {
                if (numeric) {
                    text = number(std::max(1, (text.empty() ? 0 : std::stoi(text)) + c.value));
                    page.cursor = int(text.size());
                    continue;
                }
                if (page.cursor == int(text.size())) {
                    if (text.size() >= 80)
                        continue;
                    text += L' ';
                }
                auto at = int(letters.find(text[size_t(page.cursor)]));
                if (at < 0)
                    at = 0;
                const int count = int(letters.size());
                text[size_t(page.cursor)] = letters[size_t(((at + c.value) % count + count) % count)];
                continue;
            }
            const auto a = answer(c);
            if (a == Previous)
                page.cursor = std::max(0, page.cursor - 1);
            else if (a == Next)
                page.cursor = std::min(int(text.size()), page.cursor + 1);
            else if (a == Soft2 && !text.empty()) {
                if (page.cursor == int(text.size()))
                    --page.cursor;
                text.erase(size_t(page.cursor), 1);
            } else if (a == Soft3 && text.size() < 80)
                text.insert(size_t(page.cursor), 1, L' ');
            else if (a == Cancel)
                return false;
            else if (a == Accept) {
                if (numeric && (text.empty() || text.find_first_not_of(L"0123456789") != std::wstring::npos))
                    continue;
                const auto first = text.find_first_not_of(L' ');
                if (first == std::wstring::npos)
                    continue;
                value = text.substr(first, text.find_last_not_of(L' ') - first + 1);
                return true;
            }
        }
        return false;
    }
    std::string runFiles(const compat::FileRequest& request) {
        if (!interactive)
            return {};
        std::error_code ec;
        fs::path folder = request.directory;
        if (folder.empty() || !fs::is_directory(folder, ec)) {
            // Samples have their own folder. Projects are saved beside it.
            const bool wave = std::find(request.extensions.begin(), request.extensions.end(), L".wav") !=
                              request.extensions.end();
            folder = (wave && !request.save) || request.folder ? app.library : app.base;
        }
        if (request.save) {
            auto name = fs::path(request.suggested).filename().stem().wstring();
            if (name.empty()) {
                const auto now = std::time(nullptr);
                std::tm local{};
                localtime_r(&now, &local);
                wchar_t text[32];
                std::wcsftime(text, 32, L"KICK %Y-%m-%d %Hh%M", &local);
                name = text;
            }
            for (;;) {
                if (!runName(request.title, name))
                    return {};
                if (!lab::validLibraryName(fs::path(name))) {
                    runMessage(request.title, L"Ce nom ne convient pas à un fichier.", MB_OK);
                    continue;
                }
                auto path = folder / (name + request.defaultExtension);
                if (!fs::exists(path, ec) ||
                    runMessage(request.title,
                               L"« " + path.filename().wstring() + L" » existe déjà. Le remplacer ?",
                               MB_YESNO) == IDYES)
                    return path.string();
            }
        }
        Closer closer(page);
        std::vector<fs::path> paths;
        fs::path previous;
        for (;;) {
            openPage(request.title, {L"ANNULER", L"PARENT", request.folder ? L"CHOISIR" : L"", L"OUVRIR"});
            std::vector<std::pair<bool, fs::path>> found;
            for (fs::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
                std::error_code one;
                const auto& path = it->path();
                const auto name = path.filename().wstring();
                if (name.empty() || name[0] == L'.')
                    continue;
                if (it->is_directory(one)) {
                    found.push_back({false, path});
                    continue;
                }
                auto extension = path.extension().wstring();
                std::transform(extension.begin(), extension.end(), extension.begin(),
                               [](wchar_t c) { return wchar_t(std::towlower(wint_t(c))); });
                if (!request.folder && it->is_regular_file(one) &&
                    (request.extensions.empty() ||
                     std::find(request.extensions.begin(), request.extensions.end(), extension) !=
                         request.extensions.end()))
                    found.push_back({true, path});
            }
            std::sort(found.begin(), found.end());
            paths.clear();
            std::vector<std::wstring> rows;
            int selected = 0;
            for (const auto& [file, path] : found) {
                if (path == previous)
                    selected = int(paths.size());
                paths.push_back(path);
                rows.push_back(path.filename().wstring() + (file ? L"" : L"  ›"));
            }
            if (rows.empty())
                page.message =
                    request.folder ? L"Aucun sous-dossier." : L"Aucun fichier de ce type dans ce dossier.";
            page.title = request.title + L" · " + folder.filename().wstring();
            setRows(std::move(rows));
            move(selected);
            for (;;) {
                Control c;
                if (!pageControl(c))
                    return {};
                const auto a = answer(c);
                if (a == Cancel)
                    return {};
                if (a == Soft3 && request.folder)
                    return folder.string();
                if ((a == Previous || a == Soft2) && folder.has_parent_path() &&
                    folder != folder.root_path()) {
                    previous = folder;
                    folder = folder.parent_path();
                    break;
                }
                if ((a == Accept || a == Next) && !paths.empty()) {
                    const auto path = paths[size_t(page.selected)];
                    if (fs::is_directory(path, ec)) {
                        previous.clear();
                        folder = path;
                        break;
                    }
                    if (a == Accept)
                        return path.string();
                }
            }
        }
    }
};

std::atomic<bool> interrupted{false};
int usage() {
    std::puts(
        "KickLab-Linux [options]\n"
        "  --framebuffer A,B   affiche les deux écrans, par exemple /dev/fb0,/dev/fb1\n"
        "  --control FICHIER   lit les commandes dans un tube nommé, ou - pour l'entrée standard\n"
        "  --shot FICHIER.png  enregistre l'image des deux écrans puis quitte\n"
        "  --shot-desktop F    enregistre la surface complète puis quitte\n"
        "  --smoke-test        lance le test d'interaction puis quitte\n"
        "  --list-buttons      donne le nom des boutons\n"
        "Variables : KICK_HOME (dossier des données), KICK_AUDIO (périphérique ALSA, none ou raw:FICHIER)");
    return 2;
}
} // namespace

static int run(int argc, char** argv) {
    std::string framebuffer, control, shot, desktop;
    bool smoke = false;
    for (int i = 1; i < argc; ++i) {
        const std::string option = argv[i];
        const auto value = [&](std::string& to) {
            if (i + 1 < argc)
                to = argv[++i];
            return !to.empty();
        };
        if (option == "--smoke-test")
            smoke = true;
        else if (option == "--list-buttons") {
            for (const auto* name : buttonNames)
                if (std::string(name) != "turn")
                    std::puts(name);
            return 0;
        } else if (!(option == "--framebuffer" && value(framebuffer)) &&
                   !(option == "--control" && value(control)) && !(option == "--shot" && value(shot)) &&
                   !(option == "--shot-desktop" && value(desktop)))
            return usage();
    }
    if (framebuffer.empty() && control.empty() && shot.empty() && desktop.empty() && !smoke)
        return usage();
    for (int s : {SIGINT, SIGTERM})
        std::signal(s, [](int) { interrupted = true; });
    std::signal(SIGPIPE, SIG_IGN);
    try {
        auto machine = std::make_unique<Machine>();
        auto& app = machine->app;
        app.smoke = smoke;
        if (smoke)
            app.smokeDeadline = GetTickCount64() + 8000;
        if (!framebuffer.empty() && !machine->openFramebuffers(framebuffer))
            return 1;
        if (!control.empty()) {
            if (!machine->input.start(control)) {
                std::perror(control.c_str());
                return 1;
            }
            machine->interactive = true;
        }
        WNDCLASSW c{};
        c.lpfnWndProc = procedure;
        RegisterClassW(&c);
        CreateWindowExW(0, nullptr, nullptr, 0, 0, 0, 0, 0, nullptr, nullptr, nullptr, &app);
        int code = 0;
        if (!shot.empty() || !desktop.empty()) {
            const bool written =
                (shot.empty() || machine->shot(shot)) && (desktop.empty() || machine->shotDesktop(desktop));
            code = written ? 0 : 1;
            DestroyWindow(app.window);
            return code;
        }
        while (!compat::quitRequested(code) && !interrupted) {
            machine->step(33);
            if (!control.empty() && machine->finished())
                break;
        }
        if (!compat::quitRequested(code))
            DestroyWindow(app.window);
        return code;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "KICK: %s\n", e.what());
        return 1;
    }
}

int main(int argc, char** argv) {
    // The interface keeps whole project snapshots on its stack, as on Windows.
    struct Start {
        int argc;
        char** argv;
        int code;
    } start{argc, argv, 1};
    pthread_attr_t attributes;
    pthread_t thread;
    pthread_attr_init(&attributes);
    pthread_attr_setstacksize(&attributes, 64u << 20);
    if (pthread_create(
            &thread, &attributes,
            [](void* p) -> void* {
                auto& s = *static_cast<Start*>(p);
                s.code = run(s.argc, s.argv);
                return nullptr;
            },
            &start))
        return 1;
    pthread_join(thread, nullptr);
    return start.code;
}
