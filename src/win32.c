// The Windows side: layered click-through windows, the desktop as EnumWindows
// sees it, the tray icon, waveOut sound and the registry. Everything else is
// shared with the Mac; see plat.h for what each function promises.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>
#include <dwmapi.h>
#include <shellscalingapi.h>
#include <mmsystem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "plat.h"
#include "sound.h"
#include "save.h"
#include "words.h"

#define WM_TRAY (WM_APP + 1)
#define WM_SHOW_DEN (WM_APP + 2)

static HINSTANCE inst;
static HWND msg_win;

// ---- layered windows ------------------------------------------------------

struct PlatWin { HWND hwnd; HDC dc; HBITMAP bmp; u32 *bits; int bw, bh, kind; PlatHandler on; bool tracking; PlatWin *next; };
static PlatWin *all;
static const wchar_t *const cls_name[3] = { L"TomcooneryLayer", L"TomcooneryMenu", L"TomcooneryBurrow" };

static int key_of(WPARAM vk) {
    switch (vk) {
    case VK_ESCAPE: return KEY_ESC;
    case VK_UP: return KEY_UP;
    case VK_DOWN: return KEY_DOWN;
    case VK_LEFT: return KEY_LEFT;
    case VK_RIGHT: return KEY_RIGHT;
    case VK_TAB: return GetKeyState(VK_SHIFT) < 0 ? KEY_BACKTAB : KEY_TAB;
    case VK_RETURN: return KEY_ENTER;
    case VK_SPACE: return KEY_SPACE;
    }
    return 0;
}

static LRESULT CALLBACK pw_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    PlatWin *w = (PlatWin *)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (!w) return DefWindowProcW(h, m, wp, lp);
    PlatEvent e = { 0, (float)GET_X_LPARAM(lp), (float)GET_Y_LPARAM(lp), 0, 0 };
    switch (m) {
    case WM_MOUSEACTIVATE: if (w->kind == PW_PET) return MA_NOACTIVATE; break;   // never take focus from whatever you are doing
    case WM_LBUTTONDOWN: SetCapture(h); e.type = EV_DOWN; w->on(w, &e); return 0;
    case WM_MOUSEMOVE:
        if (!w->tracking) { TRACKMOUSEEVENT te = { sizeof te, TME_LEAVE, h, 0 }; TrackMouseEvent(&te); w->tracking = true; }
        e.type = EV_MOVE; w->on(w, &e); return 0;
    case WM_MOUSELEAVE: w->tracking = false; e.type = EV_LEAVE; w->on(w, &e); return 0;
    case WM_LBUTTONUP:
        e.type = EV_UP; w->on(w, &e);                   // may destroy the window: do not touch w after this
        if (GetCapture() == h) ReleaseCapture();
        return 0;
    case WM_CAPTURECHANGED: if ((HWND)lp != h) { e.type = EV_CANCEL; w->on(w, &e); } return 0;
    case WM_RBUTTONUP: e.type = EV_RUP; w->on(w, &e); return 0;
    case WM_KEYDOWN: if ((e.key = key_of(wp))) { e.type = EV_KEY; w->on(w, &e); } return 0;
    case WM_CHAR: e.type = EV_CHAR; e.ch = (unsigned)wp; w->on(w, &e); return 0;
    case WM_SETCURSOR: {
        e.type = EV_CURSOR; int c = w->on(w, &e);
        SetCursor(LoadCursor(0, c == CUR_HAND ? IDC_HAND : c == CUR_MOVE ? IDC_SIZEALL : IDC_ARROW));
        return TRUE;
    }
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE) { e.type = EV_UNFOCUS; w->on(w, &e); }
        if (w->kind == PW_MENU) return 0;
        break;
    case WM_CLOSE: e.type = EV_CLOSE; w->on(w, &e); return 0;
    case WM_DPICHANGED: return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

PlatWin *pw_new(int kind, PlatHandler on, const char *title) {
    static const DWORD ex[3] = { WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                                 WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW, WS_EX_LAYERED | WS_EX_APPWINDOW };
    static const DWORD style[3] = { WS_POPUP, WS_POPUP, WS_POPUP | WS_SYSMENU | WS_MINIMIZEBOX };
    PlatWin *w = calloc(1, sizeof *w);
    wchar_t t[80]; MultiByteToWideChar(CP_UTF8, 0, title, -1, t, 80);
    w->kind = kind; w->on = on;
    w->hwnd = CreateWindowExW(ex[kind], cls_name[kind], t, style[kind], 0, 0, 1, 1, 0, 0, inst, 0);
    SetWindowLongPtrW(w->hwnd, GWLP_USERDATA, (LONG_PTR)w);
    w->dc = CreateCompatibleDC(0);
    w->next = all; all = w;
    return w;
}
void pw_free(PlatWin *w) {
    for (PlatWin **p = &all; *p; p = &(*p)->next) if (*p == w) { *p = w->next; break; }
    SetWindowLongPtrW(w->hwnd, GWLP_USERDATA, 0);
    DestroyWindow(w->hwnd);
    if (w->bmp) DeleteObject(w->bmp);
    DeleteDC(w->dc);
    free(w);
}
void pw_show(PlatWin *l, const Canvas *c, Box b, int S, int sx, int sy) {
    int w = (b.x1 - b.x0) * S, h = (b.y1 - b.y0) * S;
    if (w <= 0 || h <= 0) return;
    if (w > l->bw || h > l->bh || !l->bmp) {
        if (l->bmp) DeleteObject(l->bmp);
        BITMAPINFO bi = { { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB, 0, 0, 0, 0, 0 }, { { 0 } } };
        l->bmp = CreateDIBSection(l->dc, &bi, DIB_RGB_COLORS, (void **)&l->bits, 0, 0);
        SelectObject(l->dc, l->bmp);
        l->bw = w; l->bh = h;
    }
    for (int y = 0; y < h; y++) {
        const u32 *src = c->px + (b.y0 + y / S) * c->w + b.x0;
        u32 *dst = l->bits + y * l->bw;
        for (int x = 0; x < w; x++) dst[x] = src[x / S];   // alpha is 0 or 255 (or black), so this is already premultiplied
    }
    POINT at = { sx, sy }, zero = { 0, 0 }; SIZE sz = { w, h };
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    UpdateLayeredWindow(l->hwnd, 0, &at, &sz, l->dc, &zero, 0, &bf, ULW_ALPHA);
    if (!IsWindowVisible(l->hwnd)) ShowWindow(l->hwnd, l->kind == PW_PET ? SW_SHOWNOACTIVATE : SW_SHOW);
}
void pw_move(PlatWin *w, int x, int y) {
    SetWindowPos(w->hwnd, 0, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | (w->kind == PW_PET ? SWP_NOREDRAW : 0));
}
void pw_pos(PlatWin *w, int *x, int *y) { RECT r; GetWindowRect(w->hwnd, &r); *x = r.left; *y = r.top; }
void pw_hide(PlatWin *w) { if (IsWindowVisible(w->hwnd)) ShowWindow(w->hwnd, SW_HIDE); }
bool pw_visible(PlatWin *w) { return IsWindowVisible(w->hwnd); }
void pw_focus(PlatWin *w) { SetForegroundWindow(w->hwnd); SetFocus(w->hwnd); }
bool pw_focused(PlatWin *w) { return GetForegroundWindow() == w->hwnd; }
void pw_raise(PlatWin *w) { SetWindowPos(w->hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); }
void pw_title(PlatWin *w, const char *utf8) { wchar_t t[80]; MultiByteToWideChar(CP_UTF8, 0, utf8, -1, t, 80); SetWindowTextW(w->hwnd, t); }

// ---- the desktop ------------------------------------------------------------

static bool cloaked(HWND h) { int c = 0; DwmGetWindowAttribute(h, DWMWA_CLOAKED, &c, sizeof c); return c != 0; }
static bool ours(HWND h) {
    if (h == msg_win) return true;
    for (PlatWin *w = all; w; w = w->next) if (w->hwnd == h) return true;
    return false;
}
static bool frame(HWND h, RECT *r) {
    if (DwmGetWindowAttribute(h, DWMWA_EXTENDED_FRAME_BOUNDS, r, sizeof *r) != S_OK && !GetWindowRect(h, r)) return false;
    return r->right - r->left > 0 && r->bottom - r->top > 0;
}
static bool usable(HWND h) {
    if (!IsWindowVisible(h) || IsIconic(h) || cloaked(h) || ours(h)) return false;
    LONG ex = GetWindowLongW(h, GWL_EXSTYLE);
    if (ex & WS_EX_TRANSPARENT) return false;          // overlays you cannot touch are not furniture
    wchar_t cls[32]; GetClassNameW(h, cls, 32);
    return wcscmp(cls, L"Progman") && wcscmp(cls, L"WorkerW") && wcscmp(cls, L"Shell_TrayWnd") && wcscmp(cls, L"Shell_SecondaryTrayWnd");
}
static Area area(RECT r) { return (Area){ (float)r.left, (float)r.top, (float)r.right, (float)r.bottom }; }

bool plat_window_rect(intptr_t id, Area *out) {
    HWND h = (HWND)id; RECT r;
    if (!IsWindow(h) || !IsWindowVisible(h) || IsIconic(h) || cloaked(h) || !frame(h, &r)) return false;
    *out = area(r);
    return true;
}

typedef struct { PlatWindow *out; int n, max; } Found;
static BOOL CALLBACK on_window(HWND h, LPARAM lp) {
    Found *f = (Found *)lp; RECT r;
    if (f->n < f->max && usable(h) && frame(h, &r)) f->out[f->n++] = (PlatWindow){ area(r), (intptr_t)h };
    return TRUE;
}
int plat_windows(PlatWindow *out, int max) { Found f = { out, 0, max }; EnumWindows(on_window, (LPARAM)&f); return f.n; }

typedef struct { Area *out; int n, max; } Mons;
static BOOL CALLBACK on_monitor(HMONITOR mon, HDC dc, LPRECT rc, LPARAM lp) {
    (void)dc; (void)rc;
    Mons *m = (Mons *)lp; MONITORINFO mi = { sizeof mi };
    if (m->n < m->max && GetMonitorInfoW(mon, &mi)) m->out[m->n++] = area(mi.rcWork);
    return TRUE;
}
int plat_monitors(Area *work, int max) { Mons m = { work, 0, max }; EnumDisplayMonitors(0, 0, on_monitor, (LPARAM)&m); return m.n; }

static HMONITOR monitor_near(float x, float y) { POINT pt = { (LONG)x, (LONG)y }; return MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST); }
float plat_scale_at(float x, float y) {
    UINT dx = 96, dy = 96;
    GetDpiForMonitor(monitor_near(x, y), MDT_EFFECTIVE_DPI, &dx, &dy);
    return dx / 96.f;
}
Area plat_work_at(float x, float y) { MONITORINFO mi = { sizeof mi }; GetMonitorInfoW(monitor_near(x, y), &mi); return area(mi.rcWork); }

// Full-screen games, videos and slideshows: the foreground window covers its
// whole monitor (QUNS_BUSY alone is too eager; some apps hold it all day).
bool plat_presenting(void) {
    QUERY_USER_NOTIFICATION_STATE s;
    if (SHQueryUserNotificationState(&s) == S_OK && (s == QUNS_RUNNING_D3D_FULL_SCREEN || s == QUNS_PRESENTATION_MODE)) return true;
    HWND h = GetForegroundWindow(); RECT r;
    if (!h || ours(h) || !GetWindowRect(h, &r)) return false;
    wchar_t cls[32]; GetClassNameW(h, cls, 32);
    if (!wcscmp(cls, L"Progman") || !wcscmp(cls, L"WorkerW")) return false;
    MONITORINFO mi = { sizeof mi };
    if (!GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &mi)) return false;
    RECT m = mi.rcMonitor;
    return r.left <= m.left && r.top <= m.top && r.right >= m.right && r.bottom >= m.bottom && !(GetWindowLongW(h, GWL_STYLE) & WS_CAPTION);
}

void plat_cursor(float *x, float *y) { POINT p; GetCursorPos(&p); *x = (float)p.x; *y = (float)p.y; }
int plat_hour(void) { SYSTEMTIME st; GetLocalTime(&st); return st.wHour; }
double plat_now(void) { static LARGE_INTEGER f; LARGE_INTEGER c; if (!f.QuadPart) QueryPerformanceFrequency(&f); QueryPerformanceCounter(&c); return (double)c.QuadPart / f.QuadPart; }
unsigned plat_ms(void) { return GetTickCount(); }
int lang_guess(void) { return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_SPANISH; }

// ---- tray -----------------------------------------------------------------

static NOTIFYICONDATAW tray; static bool tray_on; static wchar_t tray_tip[64];
static void tray_add(void) {
    tray = (NOTIFYICONDATAW){ .cbSize = sizeof tray, .hWnd = msg_win, .uID = 1, .uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP, .uCallbackMessage = WM_TRAY };
    tray.hIcon = LoadImageW(inst, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
    memcpy(tray.szTip, tray_tip, sizeof tray_tip);
    Shell_NotifyIconW(NIM_ADD, &tray);
    tray_on = true;
}
void plat_tray_tip(const char *utf8) {
    MultiByteToWideChar(CP_UTF8, 0, utf8, -1, tray_tip, 64);
    if (!tray_on) { tray_add(); return; }
    memcpy(tray.szTip, tray_tip, sizeof tray_tip); tray.uFlags = NIF_TIP; Shell_NotifyIconW(NIM_MODIFY, &tray);
}

static UINT taskbar_created;
static LRESULT CALLBACK msg_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_TRAY) {
        if (LOWORD(lp) == WM_LBUTTONUP || LOWORD(lp) == NIN_SELECT || LOWORD(lp) == WM_LBUTTONDBLCLK) app_tray_click();
        else if (LOWORD(lp) == WM_RBUTTONUP || LOWORD(lp) == WM_CONTEXTMENU) app_tray_menu();
        return 0;
    }
    if (m == WM_SHOW_DEN) { app_tray_click(); return 0; }
    if (m == taskbar_created && taskbar_created) { tray_add(); return 0; }
    if (m == WM_DISPLAYCHANGE || m == WM_SETTINGCHANGE) { app_desktop_changed(); return 0; }
    if (m == WM_QUERYENDSESSION) { app_save(); return TRUE; }
    return DefWindowProcW(h, m, wp, lp);
}

// ---- sound ------------------------------------------------------------------

// Windows mixes open devices for us, so a voice is simply a device that closes
// itself when it is done. Nothing stays open while he is quiet.
static struct { HWAVEOUT dev; WAVEHDR hdr; int16_t *pcm; } voice[4];

static void hush(int i) {
    waveOutReset(voice[i].dev);
    waveOutUnprepareHeader(voice[i].dev, &voice[i].hdr, sizeof(WAVEHDR));
    waveOutClose(voice[i].dev);
    free(voice[i].pcm);
    voice[i].dev = 0;
}
void sound_tick(void) { for (int i = 0; i < 4; i++) if (voice[i].dev && voice[i].hdr.dwFlags & WHDR_DONE) hush(i); }
void sound_stop(void) { for (int i = 0; i < 4; i++) if (voice[i].dev) hush(i); }

void sound_play(int id, int volume) {
    if (!volume) return;
    sound_tick();
    for (int i = 0; i < 4; i++) if (!voice[i].dev) {
        int n = 0;
        int16_t *pcm = sound_render(id, &n);
        if (!pcm) return;
        if (volume == 1) for (int k = 0; k < n; k++) pcm[k] = (int16_t)(pcm[k] * 3 / 10);
        WAVEFORMATEX f = { WAVE_FORMAT_PCM, 1, RATE, RATE * 2, 2, 16, 0 };
        if (waveOutOpen(&voice[i].dev, WAVE_MAPPER, &f, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) { voice[i].dev = 0; free(pcm); return; }
        voice[i].pcm = pcm;
        voice[i].hdr = (WAVEHDR){ .lpData = (LPSTR)pcm, .dwBufferLength = (DWORD)n * 2 };
        waveOutPrepareHeader(voice[i].dev, &voice[i].hdr, sizeof(WAVEHDR));
        waveOutWrite(voice[i].dev, &voice[i].hdr, sizeof(WAVEHDR));
        return;
    }
}

// ---- files and the registry -----------------------------------------------------

bool plat_save_path(char *out, size_t n, bool make) {
    wchar_t *base = 0, p[MAX_PATH];
    if (SHGetKnownFolderPath(&FOLDERID_RoamingAppData, 0, 0, &base) != S_OK) return false;
    swprintf(p, MAX_PATH, L"%ls\\Tomcoonery", base);
    CoTaskMemFree(base);
    if (make) CreateDirectoryW(p, 0);
    wcscat(p, L"\\raccoon.ini");
    return WideCharToMultiByte(CP_UTF8, 0, p, -1, out, (int)n, 0, 0) > 0;
}
FILE *plat_fopen(const char *utf8, const char *mode) {
    wchar_t p[MAX_PATH], m[8];
    MultiByteToWideChar(CP_UTF8, 0, utf8, -1, p, MAX_PATH); MultiByteToWideChar(CP_UTF8, 0, mode, -1, m, 8);
    return _wfopen(p, m);
}
void plat_replace(const char *from, const char *to) {
    wchar_t a[MAX_PATH], b[MAX_PATH];
    MultiByteToWideChar(CP_UTF8, 0, from, -1, a, MAX_PATH); MultiByteToWideChar(CP_UTF8, 0, to, -1, b, MAX_PATH);
    MoveFileExW(a, b, MOVEFILE_REPLACE_EXISTING);
}

#define RUN_KEY L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
bool autostart_get(void) {
    HKEY k; bool on = false;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, RUN_KEY, 0, KEY_READ, &k) == ERROR_SUCCESS) {
        on = RegQueryValueExW(k, L"Tomcoonery", 0, 0, 0, 0) == ERROR_SUCCESS;
        RegCloseKey(k);
    }
    return on;
}
void autostart_set(bool on) {
    HKEY k;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, RUN_KEY, 0, 0, 0, KEY_SET_VALUE, 0, &k, 0) != ERROR_SUCCESS) return;   // a fresh profile may not have it yet
    if (on) {
        wchar_t exe[MAX_PATH], cmd[MAX_PATH + 4];
        GetModuleFileNameW(0, exe, MAX_PATH);
        swprintf(cmd, MAX_PATH + 4, L"\"%ls\"", exe);
        RegSetValueExW(k, L"Tomcoonery", 0, REG_SZ, (const BYTE *)cmd, (DWORD)(wcslen(cmd) + 1) * 2);
    } else RegDeleteValueW(k, L"Tomcoonery");
    RegCloseKey(k);
}

// ---- main -------------------------------------------------------------------

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE prev, PWSTR cmd, int show_cmd) {
    (void)prev; (void)show_cmd; (void)cmd;
    inst = hi;
    HANDLE one = CreateMutexW(0, TRUE, L"Local\\Tomcoonery.one");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {        // already running: just open the burrow
        HWND other = FindWindowW(L"TomcooneryMsg", 0);
        if (other) PostMessageW(other, WM_SHOW_DEN, 0, 0);
        return 0;
    }
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    WNDCLASSW wc = { .lpfnWndProc = msg_proc, .hInstance = inst, .lpszClassName = L"TomcooneryMsg" };
    RegisterClassW(&wc);
    msg_win = CreateWindowExW(WS_EX_TOOLWINDOW, wc.lpszClassName, L"Tomcoonery", WS_POPUP, 0, 0, 0, 0, 0, 0, inst, 0);
    taskbar_created = RegisterWindowMessageW(L"TaskbarCreated");
    static const LPCWSTR cursor[3] = { IDC_HAND, IDC_ARROW, IDC_ARROW };
    for (int i = 0; i < 3; i++) {
        WNDCLASSW pc = { .lpfnWndProc = pw_proc, .hInstance = inst, .lpszClassName = cls_name[i], .hCursor = LoadCursor(0, cursor[i]),
                         .hIcon = i == PW_DEN ? LoadIconW(inst, MAKEINTRESOURCEW(1)) : 0 };
        RegisterClassW(&pc);
    }

    app_start();

    HANDLE timer = CreateWaitableTimerExW(0, 0, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    if (!timer) timer = CreateWaitableTimerW(0, FALSE, 0);
    bool quit = false;
    while (app_running() && !quit) {
        MSG m;
        while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) {
            if (m.message == WM_QUIT) quit = true;
            TranslateMessage(&m); DispatchMessageW(&m);
        }
        double wait = app_tick();
        LARGE_INTEGER due = { .QuadPart = -(LONGLONG)(wait * 1e7) };
        SetWaitableTimer(timer, &due, 0, 0, 0, FALSE);
        MsgWaitForMultipleObjectsEx(1, &timer, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
    }
    app_end();
    Shell_NotifyIconW(NIM_DELETE, &tray);
    ReleaseMutex(one);
    return 0;
}
