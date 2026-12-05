/* plat_win.c - Windows side of plat.h. Imports kernel32, advapi32, user32,
 * shell32, ws2_32 and the C library (winmm is loaded from System32 at run time).
 * MinGW build (COFLINK_SDK): the official Windows headers. Small build: the
 * same functions and structs declared here by hand, under their official names. */
#include "plat.h"

#ifdef COFLINK_SDK
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <tlhelp32.h>
#include <shellapi.h>
#ifdef COFLINK_STATIC_IMPORTS /* MinGW build: winmm as a normal import */
#include <mmsystem.h>
#endif
#else
#define WINAPI __attribute__((stdcall))
#define IMP __declspec(dllimport)
typedef void *HANDLE, *HWND, *HKEY, *HMONITOR;
typedef int BOOL;
typedef unsigned int UINT;
typedef unsigned long DWORD;
typedef intptr_t LPARAM;
typedef uintptr_t SOCKET;
typedef struct { long left, top, right, bottom; } RECT;

IMP void WINAPI Sleep(DWORD ms);
IMP u64 WINAPI GetTickCount64(void);
IMP DWORD WINAPI GetModuleFileNameA(HANDLE mod, char *buf, DWORD n);
IMP BOOL WINAPI SetCurrentDirectoryA(const char *dir);
IMP HANDLE WINAPI GlobalAlloc(UINT flags, size_t n);
IMP void *WINAPI GlobalLock(HANDLE h);
IMP BOOL WINAPI GlobalUnlock(HANDLE h);
IMP HANDLE WINAPI GlobalFree(HANDLE h);
IMP void *WINAPI LoadLibraryExA(const char *path, void *file, DWORD flags);
IMP void *WINAPI GetProcAddress(void *mod, const char *name);
#define LOAD_LIBRARY_SEARCH_SYSTEM32 0x800
IMP HANDLE WINAPI CreateToolhelp32Snapshot(DWORD flags, DWORD pid);
IMP BOOL WINAPI Process32First(HANDLE snap, void *entry);
IMP BOOL WINAPI Process32Next(HANDLE snap, void *entry);
IMP BOOL WINAPI CloseHandle(HANDLE h);
IMP DWORD WINAPI GetFileAttributesA(const char *path);
IMP BOOL WINAPI SetEnvironmentVariableA(const char *name, const char *value);
IMP DWORD WINAPI GetEnvironmentVariableA(const char *name, char *buf, DWORD n);
IMP int WINAPI MultiByteToWideChar(UINT cp, DWORD flags, const char *s, int n, void *w, int wn);
typedef struct { DWORD cb; char *reserved, *desktop, *title; DWORD x, y, w, h, cx, cy, fill, flags;
                 uint16_t show, reserved2; void *reserved3; HANDLE in, out, err; } STARTUPINFOA; /* 68 bytes */
typedef struct { HANDLE hProcess, hThread; DWORD dwProcessId, dwThreadId; } PROCESS_INFORMATION;
IMP BOOL WINAPI CreateProcessA(const char *app, char *cmd, void *pa, void *ta, BOOL inherit, DWORD flags,
                               void *env, const char *dir, STARTUPINFOA *si, PROCESS_INFORMATION *pi);
IMP long WINAPI RegGetValueA(HKEY key, const char *sub, const char *value, DWORD flags, DWORD *type, void *data, DWORD *size);
IMP BOOL WINAPI OpenClipboard(HWND w);
IMP BOOL WINAPI EmptyClipboard(void);
IMP HANDLE WINAPI SetClipboardData(UINT fmt, HANDLE h);
IMP BOOL WINAPI CloseClipboard(void);
IMP HANDLE WINAPI ShellExecuteA(HWND w, const char *op, const char *file, const char *params, const char *dir, int show);
typedef BOOL(WINAPI *WNDENUMPROC)(HWND w, LPARAM l);
IMP BOOL WINAPI EnumWindows(WNDENUMPROC cb, LPARAM l);
IMP DWORD WINAPI GetWindowThreadProcessId(HWND w, DWORD *pid);
IMP BOOL WINAPI IsWindowVisible(HWND w);
IMP HWND WINAPI GetWindow(HWND w, UINT cmd);
IMP long WINAPI GetWindowLongW(HWND w, int i);
IMP long WINAPI SetWindowLongW(HWND w, int i, long v);
IMP BOOL WINAPI GetWindowRect(HWND w, RECT *r);
IMP BOOL WINAPI SetWindowPos(HWND w, HWND after, int x, int y, int cx, int cy, UINT flags);
IMP HMONITOR WINAPI MonitorFromWindow(HWND w, DWORD flags);
typedef struct { DWORD cbSize; RECT rcMonitor, rcWork; DWORD dwFlags; } MONITORINFO;
IMP BOOL WINAPI GetMonitorInfoW(HMONITOR m, MONITORINFO *mi);
/* PROCESSENTRY32 (ANSI, 32-bit): 9 fields of 4 bytes, then the exe name */
typedef struct { DWORD dwSize, cntUsage, th32ProcessID; uintptr_t th32DefaultHeapID; DWORD th32ModuleID, cntThreads,
                 th32ParentProcessID; long pcPriClassBase; DWORD dwFlags; char szExeFile[260]; } PROCESSENTRY32;

IMP int WINAPI WSAStartup(uint16_t ver, void *data);
IMP SOCKET WINAPI socket(int af, int type, int proto);
IMP int WINAPI bind(SOCKET s, const void *addr, int len);
IMP int WINAPI connect(SOCKET s, const void *addr, int len);
IMP int WINAPI send(SOCKET s, const void *p, int n, int flags);
IMP int WINAPI recv(SOCKET s, void *p, int n, int flags);
IMP int WINAPI sendto(SOCKET s, const void *p, int n, int flags, const void *to, int tolen);
IMP int WINAPI recvfrom(SOCKET s, void *p, int n, int flags, void *from, int *fromlen);
IMP int WINAPI select(int nfds, void *r, void *w, void *e, const void *t);
IMP int WINAPI closesocket(SOCKET s);
IMP int WINAPI ioctlsocket(SOCKET s, long cmd, unsigned long *arg);
IMP int WINAPI WSAGetLastError(void);
IMP int WINAPI WSAIoctl(SOCKET s, DWORD code, void *in, DWORD inlen, void *out, DWORD outlen, DWORD *ret, void *ov, void *cb);

char *_ui64toa(u64 v, char *buf, int radix);
u64 _strtoui64(const char *s, char **end, int radix);

#define AF_INET 2
#define SOCK_DGRAM 2
#define IPPROTO_UDP 17
#define FIONBIO ((long)0x8004667E)
#define WSAECONNRESET 10054
#define WSAEMSGSIZE 10040
#endif /* COFLINK_SDK */

/* the same layouts as Windows' sockaddr_in, fd_set (64 sockets) and timeval */
struct sockaddr_in4 { uint16_t family; uint16_t port; uint32_t addr; uint8_t zero[8]; };
typedef struct { UINT count; SOCKET fd[64]; } fd_set_w;
struct timeval_w { long sec; long usec; };
#ifndef SIO_UDP_CONNRESET
#define SIO_UDP_CONNRESET 0x9800000C
#endif
#define LOOPBACK 0x0100007Fu /* 127.0.0.1 in network order on little endian */

volatile int g_quit;
static char g_exe_dir[600];

static uint16_t be16(uint16_t v) { return (uint16_t)((v >> 8) | (v << 8)); }

void plat_init(void)
{
    static uint8_t wsa[512];
    WSAStartup(0x0202, (void *)wsa);
    /* 1 ms timer resolution, so relayed packets are not held for Windows'
       default 15.6 ms tick (that would add lag and hurt sync). MinGW build:
       winmm is a normal import. Small build: loaded from System32 at run time. */
#ifdef COFLINK_STATIC_IMPORTS
    timeBeginPeriod(1);
#else
    void *winmm = LoadLibraryExA("winmm.dll", 0, LOAD_LIBRARY_SEARCH_SYSTEM32);
    UINT(WINAPI * tbp)(UINT) = winmm ? (UINT(WINAPI *)(UINT))(void *)GetProcAddress(winmm, "timeBeginPeriod") : 0;
    if (tbp) tbp(1);
#endif
    DWORD n = GetModuleFileNameA(0, g_exe_dir, sizeof g_exe_dir - 1);
    g_exe_dir[n] = 0;
    for (int i = (int)n - 1; i >= 0; i--)
        if (g_exe_dir[i] == '\\' || g_exe_dir[i] == '/') { g_exe_dir[i] = 0; break; }
    SetCurrentDirectoryA(g_exe_dir); /* steam_appid.txt and steam_api.dll live here */
}

const char *exe_dir(void) { return g_exe_dir; }
u64 now_ms(void) { return GetTickCount64(); }
void sleep_ms(int ms) { Sleep((DWORD)ms); }

static void set_nonblock(SOCKET s)
{
    unsigned long on = 1;
    ioctlsocket(s, FIONBIO, &on);
    /* Without this, an ICMP "port unreachable" (game not started yet) makes
       every later recv on the socket fail with WSAECONNRESET. */
    BOOL off = 0;
    DWORD ret = 0;
    WSAIoctl(s, SIO_UDP_CONNRESET, &off, sizeof off, 0, 0, &ret, 0, 0);
}

sock_t udp_open_local(uint16_t port)
{
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == (SOCKET)~0u) return BADSOCK;
    struct sockaddr_in4 a = { AF_INET, be16(port), LOOPBACK, {0} };
    if (bind(s, (void *)&a, sizeof a) != 0) { closesocket(s); return BADSOCK; }
    set_nonblock(s);
    return (sock_t)s;
}

bool udp_connect_local(sock_t s, uint16_t port)
{
    struct sockaddr_in4 a = { AF_INET, be16(port), LOOPBACK, {0} };
    return connect((SOCKET)s, (void *)&a, sizeof a) == 0;
}

static int recv_result(int r)
{
    if (r >= 0) return r > 0 ? r : 0;
    int e = WSAGetLastError();
    if (e == WSAECONNRESET || e == WSAEMSGSIZE) return 0; /* skip, keep draining */
    return -1;
}

int udp_send(sock_t s, const void *p, int n) { return send((SOCKET)s, p, n, 0); }
int udp_recv(sock_t s, void *p, int n) { return recv_result(recv((SOCKET)s, p, n, 0)); }

int udp_recvfrom(sock_t s, void *p, int n, uint32_t *ip, uint16_t *port)
{
    struct sockaddr_in4 a;
    int len = sizeof a;
    int r = recv_result(recvfrom((SOCKET)s, p, n, 0, (void *)&a, &len));
    if (r > 0) { *ip = a.addr; *port = be16(a.port); }
    return r;
}

int udp_sendto(sock_t s, const void *p, int n, uint32_t ip, uint16_t port)
{
    struct sockaddr_in4 a = { AF_INET, be16(port), ip, {0} };
    return sendto((SOCKET)s, p, n, 0, (void *)&a, sizeof a);
}

void udp_close(sock_t s) { if (s != BADSOCK) closesocket((SOCKET)s); }

void wait_socks(const sock_t *s, int n, int ms)
{
    if (n <= 0) { Sleep((DWORD)ms); return; }
    fd_set_w r;
    r.count = 0;
    for (int i = 0; i < n && i < 64; i++)
        if (s[i] != BADSOCK) r.fd[r.count++] = (SOCKET)s[i];
    struct timeval_w t = { 0, ms * 1000 };
    if (r.count == 0) { Sleep((DWORD)ms); return; }
    select(0, (void *)&r, 0, 0, (void *)&t);
}

void clipboard_set(const char *text)
{
    /* As Unicode, so names in any language survive; Windows makes the plain
       text version (what Cry of Fear's console pastes) from it. */
    int wn = MultiByteToWideChar(65001 /* UTF-8 */, 0, text, -1, 0, 0);
    if (wn <= 0) return;
    HANDLE h = GlobalAlloc(2 /* GMEM_MOVEABLE */, (size_t)wn * 2);
    if (!h) return;
    void *p = GlobalLock(h);
    if (!p) { GlobalFree(h); return; }
    MultiByteToWideChar(65001, 0, text, -1, p, wn);
    GlobalUnlock(h);
    if (!OpenClipboard(0)) { GlobalFree(h); return; }
    EmptyClipboard();
    if (!SetClipboardData(13 /* CF_UNICODETEXT */, h)) GlobalFree(h); /* on success Windows owns it */
    CloseClipboard();
}

static char lower(char c) { return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c; }

bool process_running(const char *exe_name)
{
    HANDLE snap = CreateToolhelp32Snapshot(2 /* TH32CS_SNAPPROCESS */, 0);
    if (snap == (HANDLE)(intptr_t)-1) return false;
    PROCESSENTRY32 e;
    memset(&e, 0, sizeof e);
    e.dwSize = sizeof e;
    bool found = false;
    for (BOOL ok = Process32First(snap, &e); ok && !found; ok = Process32Next(snap, &e)) {
        int i = 0;
        while (e.szExeFile[i] && exe_name[i] && lower(e.szExeFile[i]) == lower(exe_name[i])) i++;
        found = !e.szExeFile[i] && !exe_name[i];
    }
    CloseHandle(snap);
    return found;
}


bool file_exists(const char *path)
{
    DWORD a = GetFileAttributesA(path);
    return a != 0xFFFFFFFFu && !(a & 0x10 /* directory */);
}

/* The compatibility settings Windows already keeps for this exe (Properties ->
   Compatibility), from HKCU then HKLM, as one list; DPI ones are left out
   (the caller adds its own). Kept so starting the game with a setting of
   CoFLink's doesn't drop one the player chose (like "Windows 7" mode). */
static void saved_layers(const char *exe, char *out, int n)
{
    char path[700];
    int i = 0;
    for (; exe[i] && i < (int)sizeof path - 1; i++) path[i] = exe[i] == '/' ? '\\' : exe[i];
    path[i] = 0;
    out[0] = 0;
    int o = 0;
    static const uintptr_t roots[2] = { 0x80000001u /* HKCU */, 0x80000002u /* HKLM */ };
    for (int r = 0; r < 2; r++) {
        char v[512];
        DWORD size = sizeof v;
        if (RegGetValueA((HKEY)roots[r], "Software\\Microsoft\\Windows NT\\CurrentVersion\\AppCompatFlags\\Layers",
                         path, 2 /* RRF_RT_REG_SZ */, 0, v, &size) != 0)
            continue;
        v[sizeof v - 1] = 0;
        for (char *t = v; *t; ) { /* each word */
            while (*t == ' ') t++;
            char *e = t;
            while (*e && *e != ' ') e++;
            int len = (int)(e - t);
            char word[64];
            if (len > 0 && len < (int)sizeof word) {
                memcpy(word, t, (size_t)len);
                word[len] = 0;
                for (int k = 0; k < len; k++) if (word[k] >= 'a' && word[k] <= 'z') word[k] = (char)(word[k] - 32);
                bool skip = !strcmp(word, "~") || !strcmp(word, "HIGHDPIAWARE") || !strcmp(word, "DPIUNAWARE") ||
                            !strcmp(word, "GDIDPISCALING") || strstr(out, word);
                if (!skip && o + len + 2 < n) { if (o) out[o++] = ' '; memcpy(out + o, word, (size_t)len); o += len; out[o] = 0; }
            }
            t = e;
        }
    }
}

bool run_program(const char *exe, const char *args, const char *dir, const char *layer, uint32_t *pid)
{
    static char cmd[1400];
    sfmt(cmd, sizeof cmd, "\"%s\" %s", exe, args);
    STARTUPINFOA si;
    memset(&si, 0, sizeof si);
    si.cb = sizeof si;
    PROCESS_INFORMATION pi;
    memset(&pi, 0, sizeof pi);
    /* A compatibility setting just for this start: the __COMPAT_LAYER
       environment variable, which the new process takes from CoFLink. Nothing
       is written to the registry. */
    static char old[600], layers[600];
    bool had_old = false;
    if (layer) {
        had_old = GetEnvironmentVariableA("__COMPAT_LAYER", old, sizeof old) > 0;
        saved_layers(exe, layers, sizeof layers);
        size_t n = strlen(layers);
        sfmt(layers + n, (int)(sizeof layers - n), "%s%s", n ? " " : "", layer);
        SetEnvironmentVariableA("__COMPAT_LAYER", layers);
    }
    BOOL ok = CreateProcessA(exe, cmd, 0, 0, 0, 0, 0, dir, &si, &pi);
    if (layer) SetEnvironmentVariableA("__COMPAT_LAYER", had_old ? old : 0);
    if (!ok) return false;
    *pid = (uint32_t)pi.dwProcessId;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
}

/* the biggest visible top-level window of that process: the game's own window */
typedef struct { DWORD pid; HWND w; long area; } FindWin;
static BOOL WINAPI find_win(HWND w, LPARAM l)
{
    FindWin *f = (FindWin *)l;
    DWORD p = 0;
    GetWindowThreadProcessId(w, &p);
    if (p != f->pid || !IsWindowVisible(w) || GetWindow(w, 4 /* GW_OWNER */)) return 1;
    RECT r;
    if (!GetWindowRect(w, &r)) return 1;
    long area = (r.right - r.left) * (r.bottom - r.top);
    if (area > f->area) { f->area = area; f->w = w; }
    return 1;
}

int window_make_borderless(uint32_t pid)
{
    FindWin f = { pid, 0, 0 };
    EnumWindows(find_win, (LPARAM)&f);
    if (!f.w) return 0;
    const long frame = 0xC00000L /* caption + border */ | 0x40000L /* sizing */ | 0x80000L /* system menu */ |
                       0x20000L | 0x10000L /* min/max buttons */;
    const long exframe = 0x1L | 0x100L | 0x200L | 0x20000L; /* dialog, window, client and static edges */
    long st = GetWindowLongW(f.w, -16 /* GWL_STYLE */), ex = GetWindowLongW(f.w, -20 /* GWL_EXSTYLE */);
    MONITORINFO mi;
    memset(&mi, 0, sizeof mi);
    mi.cbSize = sizeof mi;
    if (!GetMonitorInfoW(MonitorFromWindow(f.w, 2 /* nearest */), &mi)) return 0;
    RECT r;
    GetWindowRect(f.w, &r);
    bool fits = r.left == mi.rcMonitor.left && r.top == mi.rcMonitor.top && r.right == mi.rcMonitor.right &&
                r.bottom == mi.rcMonitor.bottom;
    if (!(st & frame) && !(ex & exframe) && fits) return 2;
    SetWindowLongW(f.w, -16, st & ~frame);
    SetWindowLongW(f.w, -20, ex & ~exframe);
    SetWindowPos(f.w, 0, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left,
                 mi.rcMonitor.bottom - mi.rcMonitor.top,
                 0x20 /* frame changed */ | 0x4 /* keep z-order */ | 0x200 /* no owner z-order */ | 0x40 /* show */);
    return 1;
}

bool steam_install_path(char *out, int n)
{
    DWORD size = (DWORD)n;
    /* HKEY_CURRENT_USER\Software\Valve\Steam  SteamPath  (REG_SZ) */
    if (RegGetValueA((HKEY)(uintptr_t)0x80000001u, "Software\\Valve\\Steam", "SteamPath", 2 /* RRF_RT_REG_SZ */,
                     0, out, &size) != 0)
        return false;
    out[n - 1] = 0;
    return out[0] != 0;
}

void open_url(const char *url) { ShellExecuteA(0, "open", url, 0, 0, 1); }
void u64_to_str(u64 v, char out[24]) { _ui64toa(v, out, 10); }
u64 str_to_u64(const char *s) { return _strtoui64(s, 0, 10); }

bool file_write_text(const char *path, const char *text)
{
    FILE *f = fopen(path, "wb");
    if (!f) return false;
    fwrite(text, 1, strlen(text), f);
    fclose(f);
    return true;
}
