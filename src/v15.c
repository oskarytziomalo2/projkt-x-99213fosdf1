/* ================= v15 (6.4.3): crystal caves, F3 coordinates, public IP for hosts ================= */
static void crystalCaves(int rx, int ry, uint32_t seed) {
    int x0 = rx * RS, y0 = CAVE0 + ry * RS;
    for (int y = y0 + 1; y < y0 + RS - 1; y++) for (int x = x0 + 1; x < x0 + RS - 1; x++) {
        if (!inW(x, y) || S.ground[y][x] != G_CAVE) continue;
        float n = fbm(x / 45.f, y / 45.f, seed + 4242);
        if (n < 0.77f) continue;
        S.ground[y][x] = G_CRYSTAL;
        int o = S.obj[y][x]; uint32_t h = hash2(x, y, seed + 31) % 1000;
        if (o == O_NONE) { if (h < 12) S.obj[y][x] = O_AMETHYST; else if (h < 20) S.obj[y][x] = O_STALAG; else if (h < 34) S.obj[y][x] = O_DIAMOND; }
        else if (h < 25 && o != O_CAVEDOWN && o != O_CAVEUP && !isStorage(o)) S.obj[y][x] = O_AMETHYST;
    }
}
static int showCoords = 0;
static void drawCoords(void) {
    if (!showCoords) return;
    int cave = S.py >= CAVE0, x = (int)S.px, y = (int)(cave ? S.py - CAVE0 : S.py);
    char b[3][64];
    snprintf(b[0], 64, "X: %d   Y: %d%s", x, y, cave ? "   (jaskinia)" : "");
    snprintf(b[1], 64, "Biom: %s   Region: %d,%d", GNAME[biomeAtPlayer()], x / RS, y / RS);
    { static float acc = 0, fps = 60; static int fr = 0; static float t0 = 0; fr++; if (gtime - t0 >= 1) { fps = fr / (gtime - t0); fr = 0; t0 = gtime; } (void)acc;
      snprintf(b[2], 64, "Dzień %d   Kl./s: %d   Potwory: %d", S.day, (int)(fps + 0.5f), countKind(K_HOSTILE)); }
    int w = 0; for (int k = 0; k < 3; k++) if (textLen(b[k]) > w) w = textLen(b[k]);
    int X = 4, Y = SH - 78;
    rectA(X, Y, w + 10, 38, 0, 150);
    for (int k = 0; k < 3; k++) text(b[k], X + 5, Y + 4 + k * 11, k ? 0xd0d0c0 : 0xffffff);
}
/* public IP (what friends outside your home network type) - fetched once in the background */
static char pubIP[64]; static volatile int pubIPState = 0;   /* 0 none, 1 working, 2 done, 3 failed */
static int httpGetIP(char *out, int max) {
    tcpInit();
    struct addrinfo hints, *res = 0; memset(&hints, 0, sizeof hints); hints.ai_family = AF_INET; hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo("api.ipify.org", "80", &hints, &res) != 0 || !res) return 0;
    sock_t s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); if (s == SOCK_BAD) { freeaddrinfo(res); return 0; }
#ifdef _WIN32
    DWORD to = 4000; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&to, sizeof to);
#else
    struct timeval to = {4, 0}; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&to, sizeof to);
#endif
    if (connect(s, res->ai_addr, (int)res->ai_addrlen) != 0) { closesock(s); freeaddrinfo(res); return 0; }
    freeaddrinfo(res);
    const char *req = "GET / HTTP/1.0\r\nHost: api.ipify.org\r\nUser-Agent: Deepwild\r\n\r\n";
    send(s, req, (int)strlen(req), 0);
    char buf[1024]; int n = 0, r; while (n < (int)sizeof buf - 1 && (r = (int)recv(s, buf + n, sizeof buf - 1 - n, 0)) > 0) n += r;
    buf[n] = 0; closesock(s);
    char *body = strstr(buf, "\r\n\r\n"); if (!body) return 0; body += 4; body[strcspn(body, "\r\n ")] = 0;
    if (!body[0] || strlen(body) > 40) return 0;
    snprintf(out, max, "%s", body); return 1;
}
#ifdef _WIN32
static char upnpWhy[128];
static DWORD WINAPI pubIPThread(LPVOID p) { (void)p; if (netMode == NM_HOST) upnpOpen(netCfg.port ? netCfg.port : 27015, upnpWhy, sizeof upnpWhy); pubIPState = httpGetIP(pubIP, sizeof pubIP) ? 2 : 3; return 0; }
static void pubIPFetch(void) { if (pubIPState) return; pubIPState = 1; HANDLE h = CreateThread(NULL, 0, pubIPThread, NULL, 0, NULL); if (h) CloseHandle(h); else pubIPState = 3; }
#else
#include <pthread.h>
static char upnpWhy[128];
static void *pubIPThread(void *p) { (void)p; if (netMode == NM_HOST) upnpOpen(netCfg.port ? netCfg.port : 27015, upnpWhy, sizeof upnpWhy); pubIPState = httpGetIP(pubIP, sizeof pubIP) ? 2 : 3; return 0; }
static void pubIPFetch(void) { if (pubIPState) return; pubIPState = 1; pthread_t t; if (pthread_create(&t, 0, pubIPThread, 0) == 0) pthread_detach(t); else pubIPState = 3; }
#endif
static void drawHostIPs(int y) {
    static char loc[128]; static int locDone = 0; if (!locDone) { netLocalIP(loc, sizeof loc); locDone = 1; }
    pubIPFetch();
    char b[160]; int port = netCfg.port ? netCfg.port : 27015;
    snprintf(b, sizeof b, "Dla graczy w tej samej sieci (Wi-Fi): %s", loc); textC(b, SW / 2, y, 1, 0xc0d0ff);
    if (pubIPState == 2 && upnpCgnat(pubIP)) snprintf(b, sizeof b, "Z internetu: %s - ale twój dostawca internetu blokuje serwery (CGNAT)", pubIP);
    else if (pubIPState == 2 && upnpOK) snprintf(b, sizeof b, "Dla graczy z internetu: %s  (port %d otwarty automatycznie)", pubIP, port);
    else if (pubIPState == 2) snprintf(b, sizeof b, "Z internetu: %s - %s", pubIP, upnpWhy[0] ? upnpWhy : "przekieruj port w routerze");
    else if (pubIPState == 1) snprintf(b, sizeof b, "Sprawdzam publiczne IP...");
    else snprintf(b, sizeof b, "Nie udało się sprawdzić publicznego IP (brak internetu?)");
    textC(b, SW / 2, y + 11, 1, pubIPState == 2 && upnpOK && !upnpCgnat(pubIP) ? 0x90ff90 : 0xffb080);
}
