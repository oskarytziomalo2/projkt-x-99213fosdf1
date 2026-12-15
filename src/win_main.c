/* Windows platform layer for Mine Survival PC */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include "game.c"
#include "discord.c"
#include "updater.c"

static uint32_t fb[SW * SH];

/* ---------------- audio: waveOut streaming thread ---------------- */
#define ABUFS 4
#define ALEN 1536
static HWAVEOUT hwo; static WAVEHDR whdr[ABUFS]; static int16_t wbuf[ABUFS][ALEN * 2];
static HANDLE aevent; static volatile int audioRun = 1;
static DWORD WINAPI audioThread(LPVOID p) {
    (void)p;
    while (audioRun) {
        WaitForSingleObject(aevent, 100);
        for (int i = 0; i < ABUFS; i++) if (whdr[i].dwFlags & WHDR_DONE) {
            audio_render(wbuf[i], ALEN);
            whdr[i].dwFlags &= ~WHDR_DONE;
            waveOutWrite(hwo, &whdr[i], sizeof(WAVEHDR));
        }
    }
    return 0;
}
static void audioStart(void) {
    WAVEFORMATEX wf = {0};
    wf.wFormatTag = WAVE_FORMAT_PCM; wf.nChannels = 2; wf.nSamplesPerSec = AR; wf.wBitsPerSample = 16;
    wf.nBlockAlign = 4; wf.nAvgBytesPerSec = AR * 4;
    aevent = CreateEvent(NULL, FALSE, FALSE, NULL);
    if (waveOutOpen(&hwo, WAVE_MAPPER, &wf, (DWORD_PTR)aevent, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) return; /* no audio device: play silently */
    for (int i = 0; i < ABUFS; i++) {
        memset(&whdr[i], 0, sizeof(WAVEHDR));
        whdr[i].lpData = (LPSTR)wbuf[i]; whdr[i].dwBufferLength = ALEN * 4;
        waveOutPrepareHeader(hwo, &whdr[i], sizeof(WAVEHDR));
        audio_render(wbuf[i], ALEN);
        waveOutWrite(hwo, &whdr[i], sizeof(WAVEHDR));
    }
    HANDLE th = CreateThread(NULL, 0, audioThread, NULL, 0, NULL);
    if (th) { SetThreadPriority(th, THREAD_PRIORITY_ABOVE_NORMAL); CloseHandle(th); }
}
static void audioStop(void) { audioRun = 0; if (hwo) { waveOutReset(hwo); waveOutClose(hwo); } }
static Input in;
static int running = 1, fullscreen = 0;
static WINDOWPLACEMENT prevPlace = {sizeof(prevPlace)};
static RECT viewRc;

static void computeView(HWND w) {
    RECT r; GetClientRect(w, &r);
    int cw = r.right - r.left, ch = r.bottom - r.top;
    int scale = cw * SH < ch * SW ? cw * 1000 / SW : ch * 1000 / SH; /* fit, keep aspect */
    int vw = SW * scale / 1000, vh = SH * scale / 1000;
    viewRc.left = (cw - vw) / 2; viewRc.top = (ch - vh) / 2; viewRc.right = viewRc.left + vw; viewRc.bottom = viewRc.top + vh;
}

static void toggleFullscreen(HWND w) {
    DWORD st = GetWindowLong(w, GWL_STYLE);
    if (!fullscreen) {
        MONITORINFO mi = {sizeof(mi)};
        if (GetWindowPlacement(w, &prevPlace) && GetMonitorInfo(MonitorFromWindow(w, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            SetWindowLong(w, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW);
            SetWindowPos(w, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left,
                         mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
            fullscreen = 1;
        }
    } else {
        SetWindowLong(w, GWL_STYLE, st | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(w, &prevPlace);
        SetWindowPos(w, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        fullscreen = 0;
    }
}

static void present(HWND w) {
    HDC dc = GetDC(w);
    RECT r; GetClientRect(w, &r);
    BITMAPINFO bi = {0};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = SW; bi.bmiHeader.biHeight = -SH;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
    SetStretchBltMode(dc, COLORONCOLOR);
    HBRUSH black = (HBRUSH)GetStockObject(BLACK_BRUSH);
    RECT bars[4] = {{0, 0, r.right, viewRc.top}, {0, viewRc.bottom, r.right, r.bottom},
                    {0, viewRc.top, viewRc.left, viewRc.bottom}, {viewRc.right, viewRc.top, r.right, viewRc.bottom}};
    for (int i = 0; i < 4; i++) FillRect(dc, &bars[i], black);
    StretchDIBits(dc, viewRc.left, viewRc.top, viewRc.right - viewRc.left, viewRc.bottom - viewRc.top,
                  0, 0, SW, SH, fb, &bi, DIB_RGB_COLORS, SRCCOPY);
    ReleaseDC(w, dc);
}

static void mouseTo(LPARAM lp) {
    int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
    int vw = viewRc.right - viewRc.left, vh = viewRc.bottom - viewRc.top;
    if (vw <= 0 || vh <= 0) return;
    in.mx = (x - viewRc.left) * SW / vw; in.my = (y - viewRc.top) * SH / vh;
}

static LRESULT CALLBACK WndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: game_on_close(); running = 0; DestroyWindow(w); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_SIZE: computeView(w); return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN:
        if (wp == VK_F11 && !(lp & (1 << 30))) { toggleFullscreen(w); fullscreenPref = fullscreen; saveSettings(); return 0; }
        if (wp == VK_F4 && (GetKeyState(VK_MENU) & 0x8000)) break;
        if (wp < 256) { if (!in.down[wp]) in.pressed[wp] = 1; in.down[wp] = 1; }
        if (wp == VK_LSHIFT || wp == VK_RSHIFT) in.down[VK_SHIFT] = 1;
        if (m == WM_SYSKEYDOWN && wp == VK_F10) return 0;
        if (m == WM_SYSKEYDOWN) break;
        return 0;
    case WM_KEYUP: case WM_SYSKEYUP:
        if (wp < 256) in.down[wp] = 0;
        if (m == WM_SYSKEYUP) break;
        return 0;
    case WM_KILLFOCUS: memset(in.down, 0, sizeof in.down); in.lmb = in.rmb = 0; return 0;
    case WM_CHAR: {
        unsigned c = (unsigned)wp;
        if (c >= 32 && c != 127 && in.ntext < 56) {
            if (c < 0x80) in.text[in.ntext++] = (char)c;
            else if (c < 0x800) { in.text[in.ntext++] = (char)(0xC0 | (c >> 6)); in.text[in.ntext++] = (char)(0x80 | (c & 63)); }
            else { in.text[in.ntext++] = (char)(0xE0 | (c >> 12)); in.text[in.ntext++] = (char)(0x80 | ((c >> 6) & 63)); in.text[in.ntext++] = (char)(0x80 | (c & 63)); }
        }
        return 0; }
    case WM_MOUSEMOVE: mouseTo(lp); return 0;
    case WM_LBUTTONDOWN: mouseTo(lp); in.lmb = 1; in.lmbp = 1; SetCapture(w); return 0;
    case WM_LBUTTONUP: in.lmb = 0; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: mouseTo(lp); in.rmb = 1; in.rmbp = 1; return 0;
    case WM_RBUTTONUP: in.rmb = 0; return 0;
    case WM_MOUSEWHEEL: in.wheel += GET_WHEEL_DELTA_WPARAM(wp) > 0 ? 1 : -1; return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: { PAINTSTRUCT ps; BeginPaint(w, &ps); EndPaint(w, &ps); present(w); return 0; }
    }
    return DefWindowProc(w, m, wp, lp);
}

/* 5.9.1: if the game crashes, write what happened to "Raport bledu.txt" in the saves folder and try to save the world */
static volatile LONG crashing;
static LONG WINAPI crashFilter(EXCEPTION_POINTERS *ep) {
    if (InterlockedExchange(&crashing, 1)) return EXCEPTION_EXECUTE_HANDLER;
    FILE *f = fopen("Raport bledu.txt", "a");
    if (f) {
        SYSTEMTIME t; GetLocalTime(&t);
        HMODULE base = GetModuleHandleA(NULL);
        fprintf(f, "Deepwild %s - blad %04d-%02d-%02d %02d:%02d:%02d\n", GAME_VERSION, t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
        fprintf(f, "kod %08lX adres +%llX tryb %d siec %d pozycja %.0f,%.0f dzien %d\n\n", (unsigned long)ep->ExceptionRecord->ExceptionCode,
                (unsigned long long)((char *)ep->ExceptionRecord->ExceptionAddress - (char *)base), mode, netMode, S.px, S.py, S.day);
        fclose(f);
    }
    if (mode == MODE_PLAY || mode == MODE_INV || mode == MODE_PAUSE || mode == MODE_MAP || mode == MODE_ACH) saveGame();
    MessageBoxA(NULL, "Gra napotkala blad i musi sie zamknac.\nSwiat zostal zapisany (jesli sie dalo).\nW folderze zapisow jest plik \"Raport bledu.txt\" - wyslij go tworcy gry.", "Deepwild", MB_ICONERROR);
    return EXCEPTION_EXECUTE_HANDLER;
}
int WINAPI WinMain(HINSTANCE hi, HINSTANCE hp, LPSTR cmd, int show) {
    (void)hp;
    /* save file next to the exe */
    char path[MAX_PATH]; DWORD n = GetModuleFileNameA(NULL, path, MAX_PATH);
    if (n > 0 && n < MAX_PATH) { char *s = strrchr(path, '\\'); if (s) { *s = 0; SetCurrentDirectoryA(path); } }
    updaterStart();   /* saves -> %APPDATA%\Deepwild, start the update check */
    SetUnhandledExceptionFilter(crashFilter);
    SetProcessDPIAware();
    srand(GetTickCount());

    WNDCLASSA wc = {0};
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wc.lpfnWndProc = WndProc; wc.hInstance = hi;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(hi, MAKEINTRESOURCE(1));
    wc.lpszClassName = "MineSurvivalPC";
    RegisterClassA(&wc);

    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
    int scale = 2; while ((scale + 1) * SW <= sw - 80 && (scale + 1) * SH <= sh - 120) scale++;
    RECT r = {0, 0, SW * scale, SH * scale};
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    HWND w = CreateWindowA("MineSurvivalPC", "Deepwild", WS_OVERLAPPEDWINDOW,
                           CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, NULL, NULL, hi, NULL);
    if (!w) return 1;
    ShowWindow(w, show); UpdateWindow(w);
    loadSettings(); if (fullscreenPref) toggleFullscreen(w);
    computeView(w);

    game_init();
    game_cmdline(cmd);
    audioStart();
    discordStart();
    timeBeginPeriod(1);
    LARGE_INTEGER freq, last, now; QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&last);
    while (running) {
        MSG msg;
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) running = 0;
            TranslateMessage(&msg); DispatchMessage(&msg);
        }
        if (!running) break;
        QueryPerformanceCounter(&now);
        float dt = (float)(now.QuadPart - last.QuadPart) / (float)freq.QuadPart;
        last = now;
        if (dt > 0.05f) dt = 0.05f;
        game_frame(&in, dt, fb);
        discordUpdate();
        if (fullscreenReq) { fullscreenReq = 0; if (fullscreen != fullscreenPref) toggleFullscreen(w); }
        memset(in.pressed, 0, sizeof in.pressed); in.lmbp = in.rmbp = 0; in.wheel = 0; in.ntext = 0;
        present(w);
        if (updState == 3) { static float rt = 0; rt += dt; if (rt > 1.2f) { game_on_close(); updaterRestart(); DestroyWindow(w); running = 0; break; } }
        if (game_wants_quit()) { game_on_close(); DestroyWindow(w); running = 0; break; }
        /* ~60 fps */
        LARGE_INTEGER t2; QueryPerformanceCounter(&t2);
        double spent = (double)(t2.QuadPart - now.QuadPart) / freq.QuadPart;
        if (spent < 1.0 / 60) Sleep((DWORD)((1.0 / 60 - spent) * 1000));
    }
    dcRun = 0;
    timeEndPeriod(1);
    audioStop();
    return 0;
}
