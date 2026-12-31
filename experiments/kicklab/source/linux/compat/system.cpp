// SPDX-License-Identifier: AGPL-3.0-or-later
// Messages, menus, dialogs, audio output and MIDI input for the Linux build.
#include "windows.h"
#include "../../src/workers.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwctype>
#include <deque>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <thread>
#include <dlfcn.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <unistd.h>
#ifdef __SSE__
#include <xmmintrin.h>
#endif
namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;
using Milliseconds = std::chrono::milliseconds;

namespace compat {
struct Window {
    WNDPROC procedure = nullptr;
    LONG_PTR user = 0;
    std::wstring name, value;
    INT_PTR result = 0;
    bool ended = false;
};
struct Menu {
    std::vector<MenuItem> items;
};
namespace {
std::mutex queueMutex;
std::condition_variable queueReady;
std::deque<MSG> messages;
bool woken = false, invalid = true, quitting = false;
int quitCode = 0;
Window* mainWindow = nullptr;
WNDPROC mainProcedure = nullptr;
UINT timerPeriod = 0;
Clock::time_point timerDue;
bool next(MSG& message) {
    std::lock_guard lock(queueMutex);
    if (messages.empty())
        return false;
    message = messages.front();
    messages.pop_front();
    return true;
}
struct Event {
    std::mutex mutex;
    std::condition_variable ready;
    bool set = false;
};
void signal(Event& e) {
    {
        std::lock_guard lock(e.mutex);
        e.set = true;
    }
    e.ready.notify_all();
}
} // namespace
Pages& pages() {
    static Pages instance;
    return instance;
}
const std::vector<MenuItem>& menuItems(HMENU menu) {
    return menu->items;
}
bool takeInvalid() {
    return std::exchange(invalid, false);
}
bool quitRequested(int& code) {
    code = quitCode;
    return quitting;
}
void wake() {
    {
        std::lock_guard lock(queueMutex);
        woken = true;
    }
    queueReady.notify_one();
}
void pump(int milliseconds) {
    const auto until = Clock::now() + Milliseconds(milliseconds);
    {
        auto limit = until;
        if (timerPeriod)
            limit = std::min(limit, timerDue);
        std::unique_lock lock(queueMutex);
        queueReady.wait_until(lock, limit, [] { return woken || !messages.empty(); });
        woken = false;
    }
    for (MSG message; !quitting && next(message);)
        DispatchMessageW(&message);
    if (!quitting && timerPeriod && Clock::now() >= timerDue) {
        timerDue = Clock::now() + Milliseconds(timerPeriod);
        SendMessageW(mainWindow, WM_TIMER, 1, 0);
    }
}
} // namespace compat
using namespace compat;

// Windows and messages -------------------------------------------------------
WORD RegisterClassW(const WNDCLASSW* c) {
    mainProcedure = c->lpfnWndProc;
    return 1;
}
HWND CreateWindowExW(DWORD, const wchar_t*, const wchar_t*, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE,
                     void* parameter) {
    mainWindow = new Window;
    mainWindow->procedure = mainProcedure;
    CREATESTRUCTW create{parameter};
    SendMessageW(mainWindow, WM_NCCREATE, 0, reinterpret_cast<LPARAM>(&create));
    SendMessageW(mainWindow, WM_CREATE, 0, reinterpret_cast<LPARAM>(&create));
    return mainWindow;
}
LONG_PTR GetWindowLongPtrW(HWND h, int) {
    return h->user;
}
LONG_PTR SetWindowLongPtrW(HWND h, int, LONG_PTR value) {
    return std::exchange(h->user, value);
}
LRESULT SendMessageW(HWND h, UINT m, WPARAM w, LPARAM l) {
    return h && h->procedure ? h->procedure(h, m, w, l) : 0;
}
BOOL PostMessageW(HWND h, UINT m, WPARAM w, LPARAM l) {
    {
        std::lock_guard lock(queueMutex);
        messages.push_back({h, m, w, l});
    }
    queueReady.notify_one();
    return TRUE;
}
BOOL PeekMessageW(MSG* out, HWND h, UINT low, UINT high, UINT) {
    std::lock_guard lock(queueMutex);
    const auto it = std::find_if(messages.begin(), messages.end(), [&](const MSG& m) {
        return m.hwnd == h && m.message >= low && m.message <= high;
    });
    if (it == messages.end())
        return FALSE;
    *out = *it;
    messages.erase(it);
    return TRUE;
}
BOOL GetMessageW(MSG* out, HWND, UINT, UINT) {
    return !quitting && next(*out);
}
LRESULT DispatchMessageW(const MSG* m) {
    return SendMessageW(m->hwnd, m->message, m->wParam, m->lParam);
}
void PostQuitMessage(int code) {
    quitting = true;
    quitCode = code;
}
BOOL DestroyWindow(HWND h) {
    SendMessageW(h, WM_DESTROY, 0, 0);
    return TRUE;
}
BOOL InvalidateRect(HWND, const RECT*, BOOL) {
    invalid = true;
    return TRUE;
}
UINT_PTR SetTimer(HWND, UINT_PTR id, UINT period, void*) {
    timerPeriod = std::max(1u, period);
    timerDue = Clock::now() + Milliseconds(timerPeriod);
    return id;
}
BOOL KillTimer(HWND, UINT_PTR) {
    timerPeriod = 0;
    return TRUE;
}
BOOL GetClientRect(HWND, RECT* r) {
    *r = {0, 0, 1600, 900};
    return TRUE;
}

// Menus and dialogs ----------------------------------------------------------
HMENU CreatePopupMenu() {
    return new Menu;
}
BOOL AppendMenuW(HMENU menu, UINT flags, UINT_PTR id, const wchar_t* label) {
    MenuItem item{flags, id, label ? label : L"", nullptr};
    if (flags & MF_POPUP)
        item.submenu = reinterpret_cast<HMENU>(id);
    menu->items.push_back(std::move(item));
    return TRUE;
}
BOOL DestroyMenu(HMENU menu) {
    for (auto& item : menu->items)
        if (item.submenu)
            DestroyMenu(item.submenu);
    delete menu;
    return TRUE;
}
int GetMenuItemCount(HMENU menu) {
    return int(menu->items.size());
}
UINT GetMenuItemID(HMENU menu, int at) {
    return at >= 0 && at < GetMenuItemCount(menu) ? UINT(menu->items[size_t(at)].id) : UINT(-1);
}
UINT GetMenuState(HMENU menu, UINT id, UINT) {
    for (const auto& item : menu->items)
        if (!(item.flags & MF_SEPARATOR) && item.id == id)
            return item.flags;
    return UINT(-1);
}
int TrackPopupMenu(HMENU menu, UINT, int, int, int, HWND, const RECT*) {
    return pages().menu ? pages().menu(menu) : 0;
}
int MessageBoxW(HWND, const wchar_t* message, const wchar_t* title, UINT flags) {
    const UINT buttons = flags & 15;
    return pages().message       ? pages().message(title, message, buttons)
           : buttons == MB_OK    ? IDOK
           : buttons == MB_YESNO ? IDNO
                                 : IDCANCEL;
}
static BOOL chooseFile(OPENFILENAMEW& dialog, bool save) {
    FileRequest request;
    request.save = save;
    request.title = dialog.lpstrTitle ? dialog.lpstrTitle : save ? L"Enregistrer" : L"Ouvrir";
    request.suggested = dialog.lpstrFile;
    if (dialog.lpstrInitialDir)
        request.directory = fs::path(dialog.lpstrInitialDir).string();
    if (dialog.lpstrDefExt)
        request.defaultExtension = std::wstring(L".") + dialog.lpstrDefExt;
    if (dialog.lpstrFilter) {
        // Pairs of label and patterns, such as "*.png;*.jpg". Use the first.
        std::wstring patterns = dialog.lpstrFilter + std::wcslen(dialog.lpstrFilter) + 1;
        for (size_t at = 0; at < patterns.size();) {
            const auto end = std::min(patterns.find(L';', at), patterns.size());
            const auto one = patterns.substr(at, end - at);
            if (one.size() > 1 && one != L"*.*")
                request.extensions.push_back(one.substr(1));
            at = end + 1;
        }
    }
    const auto chosen = pages().file ? fs::path(pages().file(request)).wstring() : std::wstring();
    if (chosen.empty() || chosen.size() + 2 > dialog.nMaxFile)
        return FALSE;
    std::copy(chosen.begin(), chosen.end(), dialog.lpstrFile);
    dialog.lpstrFile[chosen.size()] = dialog.lpstrFile[chosen.size() + 1] = 0;
    return TRUE;
}
BOOL GetOpenFileNameW(OPENFILENAMEW* d) {
    return chooseFile(*d, false);
}
BOOL GetSaveFileNameW(OPENFILENAMEW* d) {
    return chooseFile(*d, true);
}
void* SHBrowseForFolderW(BROWSEINFOW* dialog) {
    FileRequest request;
    request.folder = true;
    request.title = dialog->lpszTitle ? dialog->lpszTitle : L"Dossier";
    // The caller passes path::c_str(), which is a narrow string on Linux.
    if (dialog->lParam)
        request.directory = reinterpret_cast<const char*>(dialog->lParam);
    const auto chosen = pages().file ? pages().file(request) : std::string();
    return chosen.empty() ? nullptr : new std::wstring(fs::path(chosen).wstring());
}
BOOL SHGetPathFromIDListW(void* item, wchar_t* out) {
    const auto& path = *static_cast<std::wstring*>(item);
    if (path.size() >= MAX_PATH)
        return FALSE;
    std::copy_n(path.c_str(), path.size() + 1, out);
    return TRUE;
}
void CoTaskMemFree(void* item) {
    delete static_cast<std::wstring*>(item);
}
BOOL ChooseColorW(CHOOSECOLORW* dialog) {
    static const std::array<std::pair<const wchar_t*, COLORREF>, 10> colors = {
        {{L"Noir", RGB(0, 0, 0)},
         {L"Nuit", RGB(14, 17, 23)},
         {L"Ardoise", RGB(28, 34, 45)},
         {L"Bleu", RGB(40, 70, 130)},
         {L"Lavande", RGB(132, 161, 250)},
         {L"Vert d'eau", RGB(76, 217, 184)},
         {L"Forêt", RGB(28, 72, 58)},
         {L"Ambre", RGB(241, 184, 88)},
         {L"Corail", RGB(255, 133, 103)},
         {L"Prune", RGB(80, 40, 90)}}};
    Menu menu;
    UINT_PTR id = 0;
    for (const auto& c : colors)
        menu.items.push_back(
            {c.second == dialog->rgbResult ? UINT(MF_CHECKED) : UINT(MF_STRING), ++id, c.first, nullptr});
    const int choice = TrackPopupMenu(&menu, 0, 0, 0, 0, nullptr, nullptr);
    if (!choice)
        return FALSE;
    dialog->rgbResult = colors[size_t(choice) - 1].second;
    return TRUE;
}
HINSTANCE ShellExecuteW(HWND, const wchar_t*, const char* path, const wchar_t*, const wchar_t*, int) {
    if (pages().location)
        pages().location(path);
    return nullptr;
}
HINSTANCE ShellExecuteW(HWND h, const wchar_t* verb, const wchar_t* path, const wchar_t* a, const wchar_t* b,
                        int show) {
    return ShellExecuteW(h, verb, fs::path(path).c_str(), a, b, show);
}
INT_PTR DialogBoxIndirectParamW(HINSTANCE, const DLGTEMPLATE* layout, HWND, DLGPROC procedure,
                                LPARAM parameter) {
    // KICK has one kind of dialog: a title, one text field, OK and Cancel.
    // The title follows eleven words of layout data.
    std::wstring title;
    for (const auto* word = reinterpret_cast<const WORD*>(layout) + 11; *word; ++word)
        title += wchar_t(*word);
    Window dialog;
    procedure(&dialog, WM_INITDIALOG, 0, parameter);
    while (!dialog.ended) {
        const bool accepted = pages().name && pages().name(title, dialog.value);
        procedure(&dialog, WM_COMMAND, WPARAM(accepted ? IDOK : IDCANCEL), 0);
    }
    return dialog.result;
}
BOOL EndDialog(HWND h, INT_PTR result) {
    h->result = result;
    h->ended = true;
    return TRUE;
}
BOOL SetDlgItemTextW(HWND h, int, const wchar_t* text) {
    h->value = text;
    return TRUE;
}
UINT GetDlgItemTextW(HWND h, int, wchar_t* out, int size) {
    const auto n = std::min(h->value.size(), size_t(std::max(1, size) - 1));
    std::copy_n(h->value.c_str(), n, out);
    out[n] = 0;
    return UINT(n);
}

UINT GetDlgItemInt(HWND h, int, BOOL* valid, BOOL) {
    const auto& text = h->value;
    const bool ok = !text.empty() && text.size() < 10 &&
                    std::all_of(text.begin(), text.end(), [](wchar_t c) { return c >= '0' && c <= '9'; });
    if (valid)
        *valid = ok;
    return ok ? UINT(std::stoul(text)) : 0;
}

// System ---------------------------------------------------------------------
ULONGLONG GetTickCount64() {
    return ULONGLONG(std::chrono::duration_cast<Milliseconds>(Clock::now().time_since_epoch()).count());
}
void Sleep(DWORD ms) {
    std::this_thread::sleep_for(Milliseconds(ms));
}
int MultiByteToWideChar(UINT, DWORD, const char* in, int size, wchar_t* out, int capacity) {
    int count = 0;
    for (int i = 0; i < size;) {
        const auto c = static_cast<unsigned char>(in[i]);
        int extra = c < 0x80 ? 0 : c >= 0xf0 && c < 0xf5 ? 3 : c >= 0xe0 ? 2 : c >= 0xc2 ? 1 : -1;
        uint32_t value = extra == 0 ? c : extra == 1 ? c & 31 : extra == 2 ? c & 15 : c & 7;
        bool valid = extra >= 0 && i + extra < size;
        for (int k = 1; valid && k <= extra; ++k) {
            const auto n = static_cast<unsigned char>(in[i + k]);
            valid = (n & 0xc0) == 0x80;
            value = value << 6 | (n & 63);
        }
        if (!valid) {
            value = 0xfffd;
            extra = 0;
        }
        if (out && count < capacity)
            out[count] = wchar_t(value);
        ++count;
        i += extra + 1;
    }
    return count;
}
int WideCharToMultiByte(UINT, DWORD, const wchar_t* in, int size, char* out, int capacity, const char*,
                        BOOL*) {
    int count = 0;
    const auto put = [&](uint32_t b) {
        if (out && count < capacity)
            out[count] = char(b);
        ++count;
    };
    for (int i = 0; i < size; ++i) {
        const auto c = uint32_t(in[i]);
        if (c < 0x80)
            put(c);
        else if (c < 0x800) {
            put(0xc0 | c >> 6);
            put(0x80 | (c & 63));
        } else if (c < 0x10000) {
            put(0xe0 | c >> 12);
            put(0x80 | (c >> 6 & 63));
            put(0x80 | (c & 63));
        } else {
            put(0xf0 | c >> 18);
            put(0x80 | (c >> 12 & 63));
            put(0x80 | (c >> 6 & 63));
            put(0x80 | (c & 63));
        }
    }
    return count;
}
int CompareStringOrdinal(const wchar_t* a, int, const wchar_t* b, int, BOOL ignoreCase) {
    for (;; ++a, ++b) {
        const auto x = ignoreCase ? std::towupper(wint_t(*a)) : wint_t(*a),
                   y = ignoreCase ? std::towupper(wint_t(*b)) : wint_t(*b);
        if (x != y)
            return x < y ? 1 : 3;
        if (!x)
            return CSTR_EQUAL;
    }
}
int _wcsicmp(const char* a, const wchar_t* b) {
    return _wcsicmp(fs::path(a).wstring().c_str(), b);
}
DWORD GetModuleFileNameW(HMODULE, wchar_t* out, DWORD size) {
    // LABS_HOME holds the user's samples, kits and settings. It defaults to
    // the program's own folder, as in the portable Windows version.
    const char* home = std::getenv("LABS_HOME");
    std::error_code ec;
    const auto path =
        home && *home ? fs::absolute(home, ec) / "KickLab" : fs::read_symlink("/proc/self/exe", ec);
    const auto text = path.wstring();
    const auto n = std::min<size_t>(text.size(), size - 1);
    std::copy_n(text.c_str(), n, out);
    out[n] = 0;
    return DWORD(n);
}
BOOL SetCurrentDirectoryW(const char* path) {
    std::error_code ec;
    fs::current_path(path, ec);
    return !ec;
}
BOOL MoveFileExW(const char* from, const char* to, DWORD) {
    return std::rename(from, to) == 0;
}
BOOL CopyFileW(const char* from, const char* to, BOOL keep) {
    std::error_code ec;
    return fs::copy_file(from, to, keep ? fs::copy_options::none : fs::copy_options::overwrite_existing,
                         ec) &&
           !ec;
}
DWORD GetFileAttributesW(const char* path) {
    std::error_code ec;
    const auto status = fs::symlink_status(path, ec);
    if (ec || !fs::exists(status))
        return INVALID_FILE_ATTRIBUTES;
    return fs::is_symlink(status)     ? DWORD(FILE_ATTRIBUTE_REPARSE_POINT)
           : fs::is_directory(status) ? DWORD(FILE_ATTRIBUTE_DIRECTORY)
                                      : 0;
}
HANDLE CreateEventW(void*, BOOL, BOOL, const wchar_t*) {
    return new Event;
}
DWORD WaitForSingleObject(HANDLE h, DWORD ms) {
    auto& e = *static_cast<Event*>(h);
    std::unique_lock lock(e.mutex);
    const bool ready = e.ready.wait_for(lock, Milliseconds(ms), [&] { return e.set; });
    e.set = false;
    return ready ? 0 : 258;
}
BOOL CloseHandle(HANDLE h) {
    delete static_cast<Event*>(h);
    return TRUE;
}
HANDLE AvSetMmThreadCharacteristicsW(const wchar_t*, DWORD*) {
    lab::Workers::settle(0);
    sched_param priority{};
    priority.sched_priority = 60;
    const bool realtime = pthread_setschedparam(pthread_self(), SCHED_FIFO, &priority) == 0;
#ifdef __SSE__
    _mm_setcsr(_mm_getcsr() | 0x8040); // Fading tails must not slow down the CPU.
#endif
    static int token;
    return realtime ? &token : nullptr;
}

// Audio output ---------------------------------------------------------------
namespace {
// ALSA is loaded at run time, so the program builds and starts without it.
struct Alsa {
    int (*open)(void**, const char*, int, int) = nullptr;
    int (*setup)(void*, int, int, unsigned, unsigned, int, unsigned) = nullptr;
    long (*write)(void*, const void*, unsigned long) = nullptr;
    long (*read)(void*, void*, unsigned long) = nullptr;
    int (*recover)(void*, int, int) = nullptr;
    int (*drop)(void*) = nullptr;
    int (*close)(void*) = nullptr;
    bool ready = false;
    Alsa() {
        void* library = dlopen("libasound.so.2", RTLD_NOW);
        if (!library)
            return;
        const auto load = [&](auto& f, const char* name) {
            f = reinterpret_cast<std::remove_reference_t<decltype(f)>>(dlsym(library, name));
            return f != nullptr;
        };
        ready = load(open, "snd_pcm_open") && load(setup, "snd_pcm_set_params") &&
                load(write, "snd_pcm_writei") && load(read, "snd_pcm_readi") && load(recover, "snd_pcm_recover") &&
                load(drop, "snd_pcm_drop") && load(close, "snd_pcm_close");
    }
};
Alsa& alsa() {
    static Alsa instance;
    return instance;
}
std::string audioDevice() {
    const char* name = std::getenv("LABS_AUDIO");
    return name && *name ? name : "default";
}
} // namespace
struct compat::WaveOut {
    Event* done = nullptr;
    void* pcm = nullptr;
    std::FILE* file = nullptr;
    int rate = 48000, frameBytes = 4;
    std::mutex mutex;
    std::condition_variable changed;
    std::deque<WAVEHDR*> queue;
    bool paused = false, closing = false;
    std::thread thread;
    void run() {
        AvSetMmThreadCharacteristicsW(nullptr, nullptr);
        auto due = Clock::now();
        for (;;) {
            WAVEHDR* header = nullptr;
            {
                std::unique_lock lock(mutex);
                changed.wait(lock, [&] { return closing || (!paused && !queue.empty()); });
                if (closing)
                    return;
                header = queue.front();
                queue.pop_front();
            }
            const auto* data = header->lpData;
            unsigned long left = header->dwBufferLength / unsigned(frameBytes);
            if (pcm)
                while (left) {
                    const long written = alsa().write(pcm, data, left);
                    if (written < 0) {
                        if (alsa().recover(pcm, int(written), 1) < 0)
                            break;
                        continue;
                    }
                    data += written * frameBytes;
                    left -= unsigned(written);
                }
            else {
                // Without a sound card, keep real time so the sequencer runs.
                if (file)
                    std::fwrite(data, size_t(frameBytes), left, file);
                due = std::max(due, Clock::now() - Milliseconds(50)) +
                      std::chrono::microseconds(left * 1000000 / unsigned(rate));
                std::this_thread::sleep_until(due);
            }
            __atomic_fetch_or(&header->dwFlags, DWORD(WHDR_DONE), __ATOMIC_RELEASE);
            signal(*done);
        }
    }
    void stop() {
        {
            std::lock_guard lock(mutex);
            closing = true;
        }
        changed.notify_all();
        if (pcm)
            alsa().drop(pcm);
        if (thread.joinable())
            thread.join();
    }
};
// LABS_INPUT names another ALSA device than LABS_AUDIO.
namespace {
struct Capture {
    std::thread thread;
    std::atomic<bool> closing{false}, running{false};
};
Capture& capture() {
    static Capture instance;
    return instance;
}
} // namespace
void compat::startCapture(std::function<void(const float*, int)> job) {
    stopCapture();
    const char* wanted = std::getenv("LABS_INPUT");
    const std::string name = wanted && *wanted ? wanted : audioDevice();
    if (name == "none" || name.rfind("raw:", 0) == 0 || !alsa().ready)
        return;
    auto& now = capture();
    now.closing = false;
    now.thread = std::thread([&now, name, job = std::move(job)] {
        AvSetMmThreadCharacteristicsW(nullptr, nullptr);
        constexpr int Frames = 256;
        std::array<int32_t, Frames * 2> wide{};
        std::array<int16_t, Frames * 2> narrow{};
        std::array<float, Frames * 2> sound{};
        while (!now.closing) {
            void* pcm = nullptr;
            bool deep = true;
            // Formats of ALSA: 10 is S32_LE, 2 is S16_LE. A little more delay than the output is harmless here.
            if (alsa().open(&pcm, name.c_str(), 1, 0) >= 0 && alsa().setup(pcm, 10, 3, 2, 48000, 1, 20000) < 0) {
                deep = false;
                if (alsa().setup(pcm, 2, 3, 2, 48000, 1, 20000) < 0) {
                    alsa().close(pcm);
                    pcm = nullptr;
                }
            }
            now.running = pcm != nullptr;
            int failures = 0;
            while (pcm && !now.closing && failures < 20) {
                const long read = alsa().read(pcm, deep ? static_cast<void*>(wide.data()) : narrow.data(), Frames);
                if (read < 0) {
                    ++failures;
                    if (alsa().recover(pcm, int(read), 1) < 0)
                        break;
                    continue;
                }
                failures = 0;
                for (long n = 0; n < read * 2; ++n)
                    sound[size_t(n)] = deep ? float(wide[size_t(n)] / 2147483648.) : float(narrow[size_t(n)] / 32768.f);
                job(sound.data(), int(read));
            }
            now.running = false;
            if (pcm)
                alsa().close(pcm);
            for (int wait = 0; wait < 20 && !now.closing; ++wait) // the card was unplugged, or another program holds it
                std::this_thread::sleep_for(Milliseconds(100));
        }
    });
}
void compat::stopCapture() {
    auto& now = capture();
    now.closing = true;
    if (now.thread.joinable())
        now.thread.join();
}
std::string compat::captureState() {
    return capture().running ? "En marche" : "Aucune entrée";
}
UINT waveOutGetNumDevs() {
    return 1;
}
MMRESULT waveOutGetDevCapsW(UINT_PTR, WAVEOUTCAPSW* caps, UINT) {
    const auto name = fs::path("ALSA · " + audioDevice()).wstring();
    const auto n = std::min(name.size(), std::size(caps->szPname) - 1);
    std::copy_n(name.c_str(), n, caps->szPname);
    caps->szPname[n] = 0;
    return MMSYSERR_NOERROR;
}
// LABS_AUDIO names an ALSA device. "none" runs silently, "raw:<file>" records.
MMRESULT waveOutOpen(HWAVEOUT* out, UINT, const WAVEFORMATEX* format, DWORD_PTR event, DWORD_PTR, DWORD) {
    const auto name = audioDevice();
    auto device = std::make_unique<WaveOut>();
    device->done = reinterpret_cast<Event*>(event);
    device->rate = int(format->nSamplesPerSec);
    device->frameBytes = format->nBlockAlign;
    if (name.rfind("raw:", 0) == 0) { // KICK reopens its output when a project changes: keep one recording.
        static bool started = false;
        device->file = std::fopen(name.c_str() + 4, std::exchange(started, true) ? "ab" : "wb");
        if (!device->file)
            return MMSYSERR_NODRIVER;
    } else if (name != "none") {
        if (!alsa().ready || alsa().open(&device->pcm, name.c_str(), 0, 0) < 0)
            return MMSYSERR_NODRIVER;
        if (alsa().setup(device->pcm, 2, 3, format->nChannels, format->nSamplesPerSec, 1, 12000) < 0) {
            alsa().close(device->pcm);
            return WAVERR_BADFORMAT;
        }
    }
    auto* raw = device.release();
    raw->thread = std::thread([raw] { raw->run(); });
    *out = raw;
    return MMSYSERR_NOERROR;
}
MMRESULT waveOutPrepareHeader(HWAVEOUT, WAVEHDR* h, UINT) {
    h->dwFlags = WHDR_PREPARED;
    return MMSYSERR_NOERROR;
}
MMRESULT waveOutUnprepareHeader(HWAVEOUT, WAVEHDR* h, UINT) {
    h->dwFlags = 0;
    return MMSYSERR_NOERROR;
}
MMRESULT waveOutWrite(HWAVEOUT d, WAVEHDR* h, UINT) {
    __atomic_fetch_and(&h->dwFlags, ~DWORD(WHDR_DONE), __ATOMIC_RELEASE);
    {
        std::lock_guard lock(d->mutex);
        d->queue.push_back(h);
    }
    d->changed.notify_all();
    return MMSYSERR_NOERROR;
}
MMRESULT waveOutPause(HWAVEOUT d) {
    std::lock_guard lock(d->mutex);
    d->paused = true;
    return MMSYSERR_NOERROR;
}
MMRESULT waveOutRestart(HWAVEOUT d) {
    {
        std::lock_guard lock(d->mutex);
        d->paused = false;
    }
    d->changed.notify_all();
    return MMSYSERR_NOERROR;
}
MMRESULT waveOutReset(HWAVEOUT d) {
    d->stop();
    return MMSYSERR_NOERROR;
}
MMRESULT waveOutClose(HWAVEOUT d) {
    d->stop();
    if (d->pcm)
        alsa().close(d->pcm);
    if (d->file)
        std::fclose(d->file);
    delete d;
    return MMSYSERR_NOERROR;
}

// MIDI input, from the kernel's raw MIDI files --------------------------------
struct compat::MidiIn {
    int file = -1;
    std::atomic<bool> alive{false};
    std::thread thread;
    void (*callback)(HMIDIIN, UINT, DWORD_PTR, DWORD_PTR, DWORD_PTR) = nullptr;
    DWORD_PTR instance = 0;
    void run() {
        unsigned status = 0, first = 0;
        int have = 0;
        while (alive) {
            pollfd p{file, POLLIN, 0};
            if (poll(&p, 1, 50) <= 0)
                continue;
            unsigned char data[256];
            const auto n = read(file, data, sizeof data);
            if (n <= 0) {
                if (n < 0 && (errno == EAGAIN || errno == EINTR))
                    continue;
                return;
            }
            for (ssize_t i = 0; i < n; ++i) {
                const unsigned b = data[i];
                if (b >= 0xf8)
                    continue; // Clock and other real-time bytes
                if (b >= 0xf0) {
                    status = 0;
                    continue;
                } // System messages end running status
                if (b & 0x80) {
                    status = b;
                    have = 0;
                    continue;
                }
                if (!status)
                    continue;
                const bool one = (status & 0xf0) == 0xc0 || (status & 0xf0) == 0xd0;
                if (!one && have == 0) {
                    first = b;
                    have = 1;
                    continue;
                }
                have = 0;
                callback(this, MIM_DATA, instance, one ? status | b << 8 : status | first << 8 | b << 16, 0);
            }
        }
    }
};
static std::vector<fs::path> midiFiles() {
    std::vector<fs::path> files;
    std::error_code ec;
    for (fs::directory_iterator it("/dev/snd", ec), end; !ec && it != end; it.increment(ec))
        if (it->path().filename().string().rfind("midiC", 0) == 0)
            files.push_back(it->path());
    std::sort(files.begin(), files.end());
    return files;
}
UINT midiInGetNumDevs() {
    return UINT(midiFiles().size());
}
static std::wstring midiName(UINT_PTR id) {
    const auto files = midiFiles();
    if (id >= files.size())
        return {};
    const auto port = files[id].filename().string();
    const auto card = port.substr(5, port.find('D') - 5);
    std::ifstream in("/sys/class/sound/card" + card + "/id");
    std::string name;
    std::getline(in, name);
    return fs::path((name.empty() ? "MIDI" : name) + " " + port.substr(4)).wstring().substr(0, 127);
}
template <class Caps> static MMRESULT midiCaps(UINT_PTR id, Caps* caps) {
    const auto name = midiName(id);
    if (name.empty())
        return MMSYSERR_NODRIVER;
    std::copy_n(name.c_str(), name.size() + 1, caps->szPname);
    return MMSYSERR_NOERROR;
}
MMRESULT midiInGetDevCapsW(UINT_PTR id, MIDIINCAPSW* caps, UINT) {
    return midiCaps(id, caps);
}
MMRESULT midiInOpen(HMIDIIN* out, UINT id, DWORD_PTR callback, DWORD_PTR instance, DWORD mode) {
    if (mode != CALLBACK_FUNCTION)
        return MMSYSERR_ERROR;
    const auto files = midiFiles();
    if (id >= files.size())
        return MMSYSERR_NODRIVER;
    const int file = open(files[id].c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (file < 0)
        return MMSYSERR_ALLOCATED;
    auto* device = new MidiIn;
    device->file = file;
    device->callback = reinterpret_cast<decltype(device->callback)>(callback);
    device->instance = instance;
    *out = device;
    return MMSYSERR_NOERROR;
}
MMRESULT midiInStart(HMIDIIN d) {
    d->alive = true;
    d->thread = std::thread([d] { d->run(); });
    return MMSYSERR_NOERROR;
}
MMRESULT midiInStop(HMIDIIN d) {
    d->alive = false;
    if (d->thread.joinable())
        d->thread.join();
    return MMSYSERR_NOERROR;
}
MMRESULT midiInClose(HMIDIIN d) {
    midiInStop(d);
    close(d->file);
    delete d;
    return MMSYSERR_NOERROR;
}

struct compat::MidiOut {
    int file = -1;
};
UINT midiOutGetNumDevs() {
    return midiInGetNumDevs();
}
MMRESULT midiOutGetDevCapsW(UINT_PTR id, MIDIOUTCAPSW* caps, UINT) {
    return midiCaps(id, caps);
}
MMRESULT midiOutOpen(HMIDIOUT* out, UINT id, DWORD_PTR, DWORD_PTR, DWORD) {
    const auto files = midiFiles();
    if (id >= files.size())
        return MMSYSERR_NODRIVER;
    const int file = open(files[id].c_str(), O_WRONLY | O_NONBLOCK | O_CLOEXEC);
    if (file < 0)
        return MMSYSERR_ALLOCATED;
    *out = new MidiOut{file};
    return MMSYSERR_NOERROR;
}
MMRESULT midiOutShortMsg(HMIDIOUT d, DWORD message) {
    const unsigned char bytes[] = {static_cast<unsigned char>(message),
                                   static_cast<unsigned char>(message >> 8),
                                   static_cast<unsigned char>(message >> 16)};
    const unsigned type = bytes[0] & 0xf0;
    const size_t size = bytes[0] >= 0xf4                                                       ? 1
                        : type == 0xc0 || type == 0xd0 || bytes[0] == 0xf1 || bytes[0] == 0xf3 ? 2
                                                                                               : 3;
    // A full buffer loses this message. An unplugged port is an error.
    return write(d->file, bytes, size) >= 0 || errno == EAGAIN ? MMSYSERR_NOERROR : MMSYSERR_NODRIVER;
}
MMRESULT midiOutReset(HMIDIOUT d) {
    for (DWORD channel = 0; channel < 16; ++channel)
        midiOutShortMsg(d, 0xb0 | channel | 123 << 8);
    return MMSYSERR_NOERROR;
}
MMRESULT midiOutClose(HMIDIOUT d) {
    close(d->file);
    delete d;
    return MMSYSERR_NOERROR;
}
