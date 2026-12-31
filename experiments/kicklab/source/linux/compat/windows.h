// SPDX-License-Identifier: AGPL-3.0-or-later
// The part of the Win32 API that KICK's interface uses, for Linux. It lets the
// same interface sources build for Windows and for Maschine+. Drawing goes to a
// memory image, menus and dialogs go to the pages in kick_linux.cpp.
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#define CALLBACK
#define WINAPI
#define FALSE 0
#define TRUE 1
#define MAX_PATH 4096

using BOOL = int;
using BYTE = uint8_t;
using WORD = uint16_t;
using DWORD = uint32_t;
using UINT = unsigned;
using LONG = int32_t;
using ULONGLONG = unsigned long long;
using INT_PTR = intptr_t;
using UINT_PTR = uintptr_t;
using LONG_PTR = intptr_t;
using ULONG_PTR = uintptr_t;
using DWORD_PTR = uintptr_t;
using WPARAM = uintptr_t;
using LPARAM = intptr_t;
using LRESULT = intptr_t;
using HRESULT = int;
using MMRESULT = UINT;
using COLORREF = uint32_t;
using LPSTR = char*;
using PWSTR = wchar_t*;
using WCHAR = wchar_t;
using HANDLE = void*;
using HINSTANCE = void*;
using HMODULE = void*;
using HCURSOR = void*;
using HICON = void*;
using HDROP = void*;
struct RECT {
    LONG left, top, right, bottom;
};
struct POINT {
    LONG x, y;
};

namespace compat {
struct GdiObject;
struct Dc;
struct Menu;
struct Window;
struct WaveOut;
struct MidiIn;
struct MidiOut;
} // namespace compat
using HDC = compat::Dc*;
using HGDIOBJ = compat::GdiObject*;
using HBRUSH = HGDIOBJ;
using HPEN = HGDIOBJ;
using HFONT = HGDIOBJ;
using HBITMAP = HGDIOBJ;
using HMENU = compat::Menu*;
using HWND = compat::Window*;
using HWAVEOUT = compat::WaveOut*;
using HMIDIIN = compat::MidiIn*;
using HMIDIOUT = compat::MidiOut*;
using LPHMIDIIN = HMIDIIN*;
using HWAVEIN = void*;
using WNDPROC = LRESULT (*)(HWND, UINT, WPARAM, LPARAM);
using DLGPROC = INT_PTR (*)(HWND, UINT, WPARAM, LPARAM);

constexpr COLORREF RGB(int r, int g, int b) {
    return COLORREF((r & 255) | ((g & 255) << 8) | ((b & 255) << 16));
}
constexpr BYTE GetRValue(COLORREF c) {
    return BYTE(c);
}
constexpr BYTE GetGValue(COLORREF c) {
    return BYTE(c >> 8);
}
constexpr BYTE GetBValue(COLORREF c) {
    return BYTE(c >> 16);
}
#define LOWORD(v) (WORD(uintptr_t(v) & 0xffff))
#define HIWORD(v) (WORD((uintptr_t(v) >> 16) & 0xffff))
#define MAKELPARAM(a, b) (LPARAM(uint32_t(WORD(a)) | (uint32_t(WORD(b)) << 16)))
#define GET_X_LPARAM(v) (int(int16_t(LOWORD(v))))
#define GET_Y_LPARAM(v) (int(int16_t(HIWORD(v))))
#define GET_WHEEL_DELTA_WPARAM(v) (int16_t(HIWORD(v)))
#define SUCCEEDED(v) ((v) >= 0)
#define FAILED(v) ((v) < 0)
#define WHEEL_DELTA 120

enum : UINT {
    WM_CREATE = 1,
    WM_DESTROY = 2,
    WM_SIZE = 5,
    WM_KILLFOCUS = 8,
    WM_PAINT = 15,
    WM_CLOSE = 16,
    WM_ERASEBKGND = 20,
    WM_GETMINMAXINFO = 36,
    WM_NCCREATE = 0x81,
    WM_KEYDOWN = 0x100,
    WM_KEYUP = 0x101,
    WM_INITDIALOG = 0x110,
    WM_COMMAND = 0x111,
    WM_TIMER = 0x113,
    WM_MOUSEMOVE = 0x200,
    WM_LBUTTONDOWN = 0x201,
    WM_LBUTTONUP = 0x202,
    WM_LBUTTONDBLCLK = 0x203,
    WM_RBUTTONDOWN = 0x204,
    WM_RBUTTONUP = 0x205,
    WM_MOUSEWHEEL = 0x20a,
    WM_CAPTURECHANGED = 0x215,
    WM_DROPFILES = 0x233,
    WM_DPICHANGED = 0x2e0,
    MM_WIM_DATA = 0x3c0,
    MM_MIM_DATA = 0x3c3,
    WM_APP = 0x8000,
    MIM_DATA = 0x3c3
};
enum : int {
    VK_TAB = 9,
    VK_RETURN = 13,
    VK_SHIFT = 16,
    VK_CONTROL = 17,
    VK_DELETE = 46,
    VK_ESCAPE = 27,
    VK_SPACE = 32,
    VK_PRIOR = 33,
    VK_NEXT = 34,
    VK_LEFT = 37,
    VK_UP = 38,
    VK_RIGHT = 39,
    VK_DOWN = 40
};
enum : UINT {
    MF_STRING = 0,
    MF_GRAYED = 1,
    MF_CHECKED = 8,
    MF_POPUP = 16,
    MF_SEPARATOR = 0x800,
    MF_BYCOMMAND = 0
};
enum : UINT {
    TPM_RIGHTBUTTON = 2,
    TPM_NONOTIFY = 0x80,
    TPM_RETURNCMD = 0x100
};
enum : UINT {
    DT_TOP = 0,
    DT_LEFT = 0,
    DT_CENTER = 1,
    DT_RIGHT = 2,
    DT_VCENTER = 4,
    DT_WORDBREAK = 16,
    DT_SINGLELINE = 32,
    DT_NOPREFIX = 0x800,
    DT_END_ELLIPSIS = 0x8000
};
enum : int {
    FW_NORMAL = 400,
    FW_SEMIBOLD = 600,
    FW_BOLD = 700
};
enum : UINT {
    MB_OK = 0,
    MB_YESNOCANCEL = 3,
    MB_YESNO = 4,
    MB_ICONERROR = 16,
    MB_ICONQUESTION = 32,
    MB_ICONWARNING = 48,
    MB_ICONINFORMATION = 64,
    MB_DEFBUTTON2 = 256
};
enum : int {
    IDOK = 1,
    IDCANCEL = 2,
    IDYES = 6,
    IDNO = 7
};
enum : DWORD {
    OFN_OVERWRITEPROMPT = 2,
    OFN_NOCHANGEDIR = 8,
    OFN_ALLOWMULTISELECT = 0x200,
    OFN_PATHMUSTEXIST = 0x800,
    OFN_FILEMUSTEXIST = 0x1000,
    OFN_EXPLORER = 0x80000
};
enum : DWORD {
    WS_POPUP = 0x80000000,
    WS_CHILD = 0x40000000,
    WS_VISIBLE = 0x10000000,
    WS_CAPTION = 0xc00000,
    WS_BORDER = 0x800000,
    WS_SYSMENU = 0x80000,
    WS_TABSTOP = 0x10000,
    WS_OVERLAPPEDWINDOW = 0xcf0000,
    DS_SETFONT = 0x40,
    DS_MODALFRAME = 0x80,
    DS_CENTER = 0x800,
    ES_AUTOHSCROLL = 0x80,
    ES_NUMBER = 0x2000,
    BS_PUSHBUTTON = 0,
    BS_DEFPUSHBUTTON = 1,
    CS_DBLCLKS = 8
};
enum : int {
    PS_SOLID = 0,
    TRANSPARENT = 1,
    MM_TEXT = 1,
    MM_ANISOTROPIC = 8,
    SRCCOPY = 0xcc0020,
    DEFAULT_CHARSET = 1,
    OUT_DEFAULT_PRECIS = 0,
    CLIP_DEFAULT_PRECIS = 0,
    CLEARTYPE_QUALITY = 5,
    DEFAULT_PITCH = 0
};
enum : int {
    SW_SHOWNORMAL = 1,
    GWLP_USERDATA = -21,
    DWLP_USER = 16,
    EM_SETSEL = 0xb1,
    EM_LIMITTEXT = 0xc5,
    CP_UTF8 = 65001,
    CSTR_EQUAL = 2,
    CW_USEDEFAULT = 0,
    MK_LBUTTON = 1,
    PM_REMOVE = 1
};
enum : DWORD {
    MOVEFILE_REPLACE_EXISTING = 1,
    MOVEFILE_WRITE_THROUGH = 8,
    SWP_NOZORDER = 4,
    SWP_NOACTIVATE = 16,
    CC_RGBINIT = 1,
    CC_FULLOPEN = 2
};
enum : UINT {
    BIF_RETURNONLYFSDIRS = 1,
    BIF_EDITBOX = 16,
    BIF_NEWDIALOGSTYLE = 64,
    BFFM_INITIALIZED = 1,
    BFFM_SETSELECTIONW = 0x467
};
enum : int {
    COINIT_APARTMENTTHREADED = 2,
    AVRT_PRIORITY_HIGH = 1
};
enum : DWORD {
    MMSYSERR_NOERROR = 0,
    MMSYSERR_ERROR = 1,
    MMSYSERR_BADDEVICEID = 2,
    MMSYSERR_ALLOCATED = 4,
    MMSYSERR_NODRIVER = 6,
    MMSYSERR_NOMEM = 7,
    WAVERR_BADFORMAT = 32,
    WAVE_FORMAT_PCM = 1,
    WAVE_MAPPER = 0xffffffff,
    WHDR_DONE = 1,
    WHDR_PREPARED = 2,
    CALLBACK_NULL = 0,
    CALLBACK_WINDOW = 0x10000,
    CALLBACK_FUNCTION = 0x30000,
    CALLBACK_EVENT = 0x50000
};
#define IDC_ARROW nullptr
#define IDC_WAIT nullptr
#define IDI_APPLICATION nullptr

struct MSG {
    HWND hwnd;
    UINT message;
    WPARAM wParam;
    LPARAM lParam;
};
struct PAINTSTRUCT {
    HDC hdc;
};
struct CREATESTRUCTW {
    void* lpCreateParams;
};
struct MINMAXINFO {
    POINT ptMinTrackSize;
};
struct WNDCLASSW {
    UINT style;
    WNDPROC lpfnWndProc;
    HINSTANCE hInstance;
    HCURSOR hCursor;
    HICON hIcon;
    const wchar_t* lpszClassName;
};
struct DLGTEMPLATE {
    DWORD style;
};
struct OPENFILENAMEW {
    DWORD lStructSize;
    HWND hwndOwner;
    const wchar_t* lpstrFilter;
    wchar_t* lpstrFile;
    DWORD nMaxFile;
    const wchar_t* lpstrInitialDir;
    const wchar_t* lpstrTitle;
    DWORD Flags;
    const wchar_t* lpstrDefExt;
};
struct CHOOSECOLORW {
    DWORD lStructSize;
    HWND hwndOwner;
    COLORREF rgbResult;
    COLORREF* lpCustColors;
    DWORD Flags;
};
struct BROWSEINFOW {
    HWND hwndOwner;
    const wchar_t* lpszTitle;
    UINT ulFlags;
    int (*lpfn)(HWND, UINT, LPARAM, LPARAM);
    LPARAM lParam;
};
struct WAVEFORMATEX {
    WORD wFormatTag, nChannels;
    DWORD nSamplesPerSec, nAvgBytesPerSec;
    WORD nBlockAlign, wBitsPerSample, cbSize;
};
struct WAVEHDR {
    LPSTR lpData;
    DWORD dwBufferLength, dwBytesRecorded;
    DWORD_PTR dwUser;
    DWORD dwFlags, dwLoops;
};
struct WAVEOUTCAPSW {
    wchar_t szPname[128];
};
struct WAVEINCAPSW {
    wchar_t szPname[128];
};
struct MIDIINCAPSW {
    wchar_t szPname[128];
};
using LPMIDIINCAPSW = MIDIINCAPSW*;
struct MIDIOUTCAPSW {
    wchar_t szPname[128];
};

// Drawing
HBRUSH CreateSolidBrush(COLORREF);
HPEN CreatePen(int, int, COLORREF);
HFONT CreateFontW(int, int, int, int, int, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD,
                  const wchar_t*);
HGDIOBJ SelectObject(HDC, HGDIOBJ);
BOOL DeleteObject(HGDIOBJ);
BOOL FillRect(HDC, const RECT*, HBRUSH);
BOOL RoundRect(HDC, int, int, int, int, int, int);
BOOL Ellipse(HDC, int, int, int, int);
BOOL Arc(HDC, int, int, int, int, int, int, int, int);
BOOL MoveToEx(HDC, int, int, POINT*);
BOOL LineTo(HDC, int, int);
BOOL Polyline(HDC, const POINT*, int);
BOOL Polygon(HDC, const POINT*, int);
COLORREF SetTextColor(HDC, COLORREF);
int SetBkMode(HDC, int);
int DrawTextW(HDC, const wchar_t*, int, RECT*, UINT);
int SaveDC(HDC);
BOOL RestoreDC(HDC, int);
int SetMapMode(HDC, int);
BOOL SetWindowOrgEx(HDC, int, int, POINT*);
BOOL SetWindowExtEx(HDC, int, int, void*);
BOOL SetViewportExtEx(HDC, int, int, void*);
BOOL SetViewportOrgEx(HDC, int, int, POINT*);
// Window-only calls: the Linux loop draws each image itself.
inline HDC BeginPaint(HWND, PAINTSTRUCT*) {
    return nullptr;
}
inline BOOL EndPaint(HWND, const PAINTSTRUCT*) {
    return TRUE;
}
inline HDC CreateCompatibleDC(HDC) {
    return nullptr;
}
inline HBITMAP CreateCompatibleBitmap(HDC, int, int) {
    return nullptr;
}
inline BOOL DeleteDC(HDC) {
    return TRUE;
}
inline BOOL BitBlt(HDC, int, int, int, int, HDC, int, int, DWORD) {
    return TRUE;
}

// Windows and messages
HWND CreateWindowExW(DWORD, const wchar_t*, const wchar_t*, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE,
                     void*);
WORD RegisterClassW(const WNDCLASSW*);
LONG_PTR GetWindowLongPtrW(HWND, int);
LONG_PTR SetWindowLongPtrW(HWND, int, LONG_PTR);
LRESULT SendMessageW(HWND, UINT, WPARAM, LPARAM);
BOOL PostMessageW(HWND, UINT, WPARAM, LPARAM);
BOOL PeekMessageW(MSG*, HWND, UINT, UINT, UINT);
BOOL GetMessageW(MSG*, HWND, UINT, UINT);
LRESULT DispatchMessageW(const MSG*);
void PostQuitMessage(int);
BOOL DestroyWindow(HWND);
BOOL InvalidateRect(HWND, const RECT*, BOOL);
UINT_PTR SetTimer(HWND, UINT_PTR, UINT, void*);
BOOL KillTimer(HWND, UINT_PTR);
BOOL GetClientRect(HWND, RECT*);
inline LRESULT DefWindowProcW(HWND, UINT, WPARAM, LPARAM) {
    return 1;
}
inline BOOL TranslateMessage(const MSG*) {
    return TRUE;
}
inline BOOL ShowWindow(HWND, int) {
    return TRUE;
}
inline BOOL UpdateWindow(HWND) {
    return TRUE;
}
inline BOOL SetWindowTextW(HWND, const wchar_t*) {
    return TRUE;
}
inline BOOL SetWindowPos(HWND, HWND, int, int, int, int, UINT) {
    return TRUE;
}
inline BOOL AdjustWindowRect(RECT*, DWORD, BOOL) {
    return TRUE;
}
inline HWND SetCapture(HWND h) {
    return h;
}
inline BOOL ReleaseCapture() {
    return TRUE;
}
inline HWND SetFocus(HWND h) {
    return h;
}
inline HCURSOR SetCursor(HCURSOR) {
    return nullptr;
}
inline HCURSOR LoadCursor(HINSTANCE, const void*) {
    return nullptr;
}
inline HICON LoadIcon(HINSTANCE, const void*) {
    return nullptr;
}
inline BOOL GetCursorPos(POINT* p) {
    *p = {0, 0};
    return TRUE;
}
inline BOOL ClientToScreen(HWND, POINT*) {
    return TRUE;
}
inline BOOL ScreenToClient(HWND, POINT*) {
    return TRUE;
}
inline BOOL SetProcessDPIAware() {
    return TRUE;
}
inline HMODULE GetModuleHandleW(const wchar_t*) {
    return nullptr;
}
inline void* GetProcAddress(HMODULE, const char*) {
    return nullptr;
}
inline void DragAcceptFiles(HWND, BOOL) {}
inline BOOL DragQueryPoint(HDROP, POINT*) {
    return FALSE;
}
inline UINT DragQueryFileW(HDROP, UINT, wchar_t*, UINT) {
    return 0;
}
inline void DragFinish(HDROP) {}

// Menus and dialogs
HMENU CreatePopupMenu();
BOOL AppendMenuW(HMENU, UINT, UINT_PTR, const wchar_t*);
BOOL DestroyMenu(HMENU);
inline short GetKeyState(int) {
    return 0;
}
int GetMenuItemCount(HMENU);
UINT GetMenuItemID(HMENU, int);
UINT GetMenuState(HMENU, UINT, UINT);
int TrackPopupMenu(HMENU, UINT, int, int, int, HWND, const RECT*);
int MessageBoxW(HWND, const wchar_t*, const wchar_t*, UINT);
BOOL GetOpenFileNameW(OPENFILENAMEW*);
BOOL GetSaveFileNameW(OPENFILENAMEW*);
BOOL ChooseColorW(CHOOSECOLORW*);
void* SHBrowseForFolderW(BROWSEINFOW*);
BOOL SHGetPathFromIDListW(void*, wchar_t*);
void CoTaskMemFree(void*);
inline HRESULT CoInitializeEx(void*, DWORD) {
    return 0;
}
inline void CoUninitialize() {}
HINSTANCE ShellExecuteW(HWND, const wchar_t*, const wchar_t*, const wchar_t*, const wchar_t*, int);
HINSTANCE ShellExecuteW(HWND, const wchar_t*, const char*, const wchar_t*, const wchar_t*, int);
INT_PTR DialogBoxIndirectParamW(HINSTANCE, const DLGTEMPLATE*, HWND, DLGPROC, LPARAM);
BOOL EndDialog(HWND, INT_PTR);
BOOL SetDlgItemTextW(HWND, int, const wchar_t*);
UINT GetDlgItemTextW(HWND, int, wchar_t*, int);
UINT GetDlgItemInt(HWND, int, BOOL*, BOOL);
inline HWND GetDlgItem(HWND h, int) {
    return h;
}
inline LRESULT SendDlgItemMessageW(HWND, int, UINT, WPARAM, LPARAM) {
    return 0;
}

// System
ULONGLONG GetTickCount64();
inline DWORD GetTickCount() {
    return DWORD(GetTickCount64());
}
void Sleep(DWORD);
int MultiByteToWideChar(UINT, DWORD, const char*, int, wchar_t*, int);
int WideCharToMultiByte(UINT, DWORD, const wchar_t*, int, char*, int, const char*, BOOL*);
int CompareStringOrdinal(const wchar_t*, int, const wchar_t*, int, BOOL);
inline int _wcsicmp(const wchar_t* a, const wchar_t* b) {
    return CompareStringOrdinal(a, -1, b, -1, TRUE) - CSTR_EQUAL;
}
int _wcsicmp(const char*, const wchar_t*);
DWORD GetModuleFileNameW(HMODULE, wchar_t*, DWORD);
inline DWORD GetEnvironmentVariableW(const wchar_t*, wchar_t*, DWORD) {
    return 0;
}
BOOL SetCurrentDirectoryW(const char*);
BOOL MoveFileExW(const char*, const char*, DWORD);
BOOL CopyFileW(const char*, const char*, BOOL);
DWORD GetFileAttributesW(const char*);
HANDLE CreateEventW(void*, BOOL, BOOL, const wchar_t*);
DWORD WaitForSingleObject(HANDLE, DWORD);
BOOL CloseHandle(HANDLE);
HANDLE AvSetMmThreadCharacteristicsW(const wchar_t*, DWORD*);
inline BOOL AvSetMmThreadPriority(HANDLE, int) {
    return TRUE;
}
inline BOOL AvRevertMmThreadCharacteristics(HANDLE) {
    return TRUE;
}

// KICK looks for MIDI profiles in Windows user folders and recycle bins. Linux
// has neither, so these calls find nothing.
enum : DWORD {
    INVALID_FILE_ATTRIBUTES = 0xffffffff,
    FILE_ATTRIBUTE_DIRECTORY = 16,
    FILE_ATTRIBUTE_REPARSE_POINT = 1024,
    KF_FLAG_DONT_VERIFY = 0x4000,
    TOKEN_QUERY = 8
};
enum : UINT {
    DRIVE_REMOVABLE = 2,
    DRIVE_FIXED = 3
};
enum TOKEN_INFORMATION_CLASS {
    TokenUser = 1
};
struct TOKEN_USER {
    struct {
        void* Sid;
    } User;
};
using REFKNOWNFOLDERID = int;
constexpr int FOLDERID_Downloads = 1, FOLDERID_Desktop = 2;
inline HRESULT SHGetKnownFolderPath(REFKNOWNFOLDERID, DWORD, HANDLE, wchar_t**) {
    return -1;
}
inline DWORD GetLogicalDriveStringsW(DWORD, wchar_t*) {
    return 0;
}
inline UINT GetDriveTypeW(const wchar_t*) {
    return 0;
}
inline HANDLE GetCurrentProcess() {
    return nullptr;
}
inline BOOL OpenProcessToken(HANDLE, DWORD, HANDLE*) {
    return FALSE;
}
inline BOOL GetTokenInformation(HANDLE, TOKEN_INFORMATION_CLASS, void*, DWORD, DWORD*) {
    return FALSE;
}
inline BOOL ConvertSidToStringSidW(void*, wchar_t**) {
    return FALSE;
}
inline void* LocalFree(void*) {
    return nullptr;
}

// Audio and MIDI
UINT waveOutGetNumDevs();
MMRESULT waveOutGetDevCapsW(UINT_PTR, WAVEOUTCAPSW*, UINT);
MMRESULT waveOutOpen(HWAVEOUT*, UINT, const WAVEFORMATEX*, DWORD_PTR, DWORD_PTR, DWORD);
MMRESULT waveOutPrepareHeader(HWAVEOUT, WAVEHDR*, UINT);
MMRESULT waveOutUnprepareHeader(HWAVEOUT, WAVEHDR*, UINT);
MMRESULT waveOutWrite(HWAVEOUT, WAVEHDR*, UINT);
MMRESULT waveOutPause(HWAVEOUT);
MMRESULT waveOutRestart(HWAVEOUT);
MMRESULT waveOutReset(HWAVEOUT);
MMRESULT waveOutClose(HWAVEOUT);
UINT midiInGetNumDevs();
MMRESULT midiInGetDevCapsW(UINT_PTR, MIDIINCAPSW*, UINT);
MMRESULT midiInOpen(HMIDIIN*, UINT, DWORD_PTR, DWORD_PTR, DWORD);
MMRESULT midiInStart(HMIDIIN);
MMRESULT midiInStop(HMIDIIN);
inline MMRESULT midiInReset(HMIDIIN) {
    return MMSYSERR_NOERROR;
}
MMRESULT midiInClose(HMIDIIN);
inline MMRESULT midiInGetErrorTextW(MMRESULT, wchar_t* out, UINT size) {
    if (size)
        *out = 0;
    return MMSYSERR_ERROR;
}
UINT midiOutGetNumDevs();
MMRESULT midiOutGetDevCapsW(UINT_PTR, MIDIOUTCAPSW*, UINT);
MMRESULT midiOutOpen(HMIDIOUT*, UINT, DWORD_PTR, DWORD_PTR, DWORD);
MMRESULT midiOutShortMsg(HMIDIOUT, DWORD);
MMRESULT midiOutReset(HMIDIOUT);
MMRESULT midiOutClose(HMIDIOUT);
// Audio capture is not available on Linux yet: opening an input reports it.
inline UINT waveInGetNumDevs() {
    return 0;
}
inline MMRESULT waveInGetDevCapsW(UINT_PTR, WAVEINCAPSW*, UINT) {
    return MMSYSERR_NODRIVER;
}
inline MMRESULT waveInOpen(HWAVEIN*, UINT, const WAVEFORMATEX*, DWORD_PTR, DWORD_PTR, DWORD) {
    return MMSYSERR_NODRIVER;
}
inline MMRESULT waveInPrepareHeader(HWAVEIN, WAVEHDR*, UINT) {
    return MMSYSERR_NODRIVER;
}
inline MMRESULT waveInUnprepareHeader(HWAVEIN, WAVEHDR*, UINT) {
    return MMSYSERR_NODRIVER;
}
inline MMRESULT waveInAddBuffer(HWAVEIN, WAVEHDR*, UINT) {
    return MMSYSERR_NODRIVER;
}
inline MMRESULT waveInStart(HWAVEIN) {
    return MMSYSERR_NODRIVER;
}
inline MMRESULT waveInReset(HWAVEIN) {
    return MMSYSERR_NODRIVER;
}
inline MMRESULT waveInGetErrorTextW(MMRESULT, wchar_t* out, UINT size) {
    if (size)
        *out = 0;
    return MMSYSERR_NODRIVER;
}
inline MMRESULT waveInClose(HWAVEIN) {
    return MMSYSERR_NODRIVER;
}

// Wallpapers are a Windows-only decoration.
namespace Gdiplus {
enum Status {
    Ok = 0,
    GenericError = 1
};
enum {
    InterpolationModeHighQualityBicubic = 7
};
struct GdiplusStartupInput {};
inline Status GdiplusStartup(ULONG_PTR* token, const GdiplusStartupInput*, void*) {
    *token = 0;
    return Ok;
}
inline void GdiplusShutdown(ULONG_PTR) {}
struct Image {
    template <class Path> explicit Image(const Path*, BOOL = FALSE) {}
    Status GetLastStatus() const { return GenericError; }
    UINT GetWidth() const { return 0; }
    UINT GetHeight() const { return 0; }
};
struct Color {
    Color(int, int, int, int) {}
};
struct SolidBrush {
    explicit SolidBrush(const Color&) {}
};
struct Graphics {
    explicit Graphics(HDC) {}
    void SetInterpolationMode(int) {}
    Status DrawImage(Image*, int, int, int, int) { return Ok; }
    Status FillRectangle(const SolidBrush*, int, int, int, int) { return Ok; }
};
} // namespace Gdiplus

// What the Linux application provides and uses directly.
namespace compat {
struct Image {
    int width = 0, height = 0;
    std::vector<uint32_t> pixels;
    Image(int w, int h) : width(w), height(h), pixels(size_t(w) * h, 0) {}
};
HDC createDc(Image&);
void destroyDc(HDC);
// Text smaller than this grows up to it wherever its box leaves room.
void setMinimumTextSize(HDC, float pixels);
struct MenuItem {
    UINT flags = 0;
    UINT_PTR id = 0;
    std::wstring label;
    HMENU submenu = nullptr;
};
const std::vector<MenuItem>& menuItems(HMENU);
struct FileRequest {
    std::wstring title;
    std::string directory;
    std::wstring suggested;
    std::vector<std::wstring> extensions;
    std::wstring defaultExtension;
    bool save = false, folder = false;
};
struct Pages {
    std::function<int(HMENU)> menu;
    std::function<int(const std::wstring& title, const std::wstring& message, UINT buttons)> message;
    std::function<std::string(const FileRequest&)> file;
    std::function<bool(const std::wstring& title, std::wstring& value)> name;
    std::function<void(const std::string&)> location;
    std::function<void()> draw; // at once, before a long job
};
Pages& pages();
// The inputs of the sound card, stereo at 48 kHz, on a thread of their own.
void startCapture(std::function<void(const float*, int)> job);
void stopCapture();
std::string captureState();
bool takeInvalid();
bool quitRequested(int& code);
// Handles queued messages and the timer, then waits for up to the given time.
void pump(int milliseconds);
void wake();
} // namespace compat
