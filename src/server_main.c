/* MineSurvivalServer - dedicated server: no window, runs the world 24/7, players join with the normal game */
#include "game.c"
#ifdef _WIN32
#include <conio.h>
static double nowSec(void) { LARGE_INTEGER f, c; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&c); return (double)c.QuadPart / f.QuadPart; }
static void sleepMs(int ms) { Sleep(ms); }
static volatile int quitReq = 0, quitDone = 0;
static BOOL WINAPI ctrlHandler(DWORD t) { (void)t; quitReq = 1; for (int i = 0; i < 40 && !quitDone; i++) Sleep(100); return TRUE; }
static int readCmd(char *buf, int max) {
    static char line[200]; static int len = 0;
    while (_kbhit()) {
        int c = _getch();
        if (c == '\r' || c == '\n') { printf("\n"); line[len] = 0; snprintf(buf, max, "%s", line); len = 0; return 1; }
        if (c == 8) { if (len > 0) { len--; printf("\b \b"); } continue; }
        if (c >= 32 && c < 256 && len < 198) { line[len++] = (char)c; putchar(c); }
    }
    return 0;
}
#else
#include <sys/time.h>
static double nowSec(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
static void sleepMs(int ms) { usleep(ms * 1000); }
static volatile int quitReq = 0, quitDone = 0;
#include <signal.h>
static void sigh(int s) { (void)s; quitReq = 1; }
static int readCmd(char *buf, int max) {
    fd_set rf; FD_ZERO(&rf); FD_SET(0, &rf); struct timeval tv = {0, 0};
    if (select(1, &rf, 0, 0, &tv) <= 0) return 0;
    if (!fgets(buf, max, stdin)) { buf[0] = 0; return 0; }
    buf[strcspn(buf, "\r\n")] = 0; return 1;
}
#endif

static void ask(const char *q, char *out, int n, const char *def) {
    printf("%s [%s]: ", q, def); fflush(stdout);
    char b[128]; if (!fgets(b, sizeof b, stdin)) b[0] = 0;
    b[strcspn(b, "\r\n")] = 0; snprintf(out, n, "%s", b[0] ? b : def);
}
static int askYes(const char *q, int def) { char b[16]; ask(q, b, sizeof b, def ? "t" : "n"); return b[0] == 't' || b[0] == 'T' || b[0] == 'y'; }
static void wizard(void) {
    printf("\n=== Pierwsze uruchomienie - ustawienia serwera ===\n(Enter = wartość w nawiasie)\n\n");
    char b[80];
    ask("Nazwa serwera", srvCfg.name, sizeof srvCfg.name, "SERWER PUBLIC #1");
    ask("Wiadomość powitalna", srvCfg.motd, sizeof srvCfg.motd, "Witaj na serwerze!");
    ask("Tryb (p = przetrwanie, k = kreatywny)", b, sizeof b, "p"); srvCfg.creative = b[0] == 'k';
    if (!srvCfg.creative) { ask("Trudność (1 łatwy, 2 normalny, 3 trudny)", b, sizeof b, "2"); srvCfg.diff = b[0] == '1' ? 0 : b[0] == '3' ? 2 : 1; }
    ask("Maksymalnie graczy (2-8)", b, sizeof b, "8"); int m = atoi(b); srvCfg.maxPlayers = m < 2 ? 2 : m > MAXP ? MAXP : m;
    srvCfg.pvp = askYes("PvP - gracze mogą się atakować? (t/n)", 0);
    srvCfg.mapMarkers = askYes("Znaczniki graczy na mapie i minimapie? (t/n)", 1);
    srvCfg.farPlayers = askYes("Strzałki do graczy, którzy są daleko? (t/n)", 1);
    srvCfg.keepInv = askYes("Zachowaj ekwipunek po śmierci (bez grobów)? (t/n)", 0);
    srvCfg.mobs = askYes("Potwory się pojawiają? (t/n)", 1);
    saveSrvCfg();
    printf("\nZapisano do %s - możesz to później zmienić w Notatniku.\n\n", SRVCFGFILE);
}
static int httpGet(const char *host, const char *path, char *out, int max) {
    tcpInit();
    struct addrinfo hints, *res = 0; memset(&hints, 0, sizeof hints); hints.ai_family = AF_INET; hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, "80", &hints, &res) != 0 || !res) return 0;
    sock_t s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); if (s == SOCK_BAD) { freeaddrinfo(res); return 0; }
#ifdef _WIN32
    DWORD to = 4000; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&to, sizeof to);
#else
    struct timeval to = {4, 0}; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&to, sizeof to);
#endif
    if (connect(s, res->ai_addr, (int)res->ai_addrlen) != 0) { closesock(s); freeaddrinfo(res); return 0; }
    freeaddrinfo(res);
    char req[256]; snprintf(req, sizeof req, "GET %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: DeepwildServer\r\n\r\n", path, host);
    send(s, req, (int)strlen(req), 0);
    int n = 0, r; while (n < max - 1 && (r = (int)recv(s, out + n, max - 1 - n, 0)) > 0) n += r;
    out[n] = 0; closesock(s);
    char *body = strstr(out, "\r\n\r\n"); if (!body) return 0;
    memmove(out, body + 4, strlen(body + 4) + 1); out[strcspn(out, "\r\n ")] = 0;
    return out[0] != 0;
}
static void serverStatus(void) {
    int n = 0; for (int i = 1; i < MAXP; i++) if (NP[i].active) n++;
    printf("Graczy: %d/%d  |  Dzień %d  |  %s  |  PvP: %s\n", n, srvCfg.maxPlayers, S.day, S.creative ? "kreatywny" : DIFF_NAME[S.diff], S.pvp ? "tak" : "nie");
    for (int i = 1; i < MAXP; i++) if (NP[i].active) printf("  #%d %s  (poz. %d, %s)\n", i, NP[i].name, NP[i].level, NP[i].y >= CAVE0 ? "w jaskini" : "na powierzchni");
}
static void serverCommand(const char *c) {
    if (!c[0]) return;
    if (!strcmp(c, "pomoc") || !strcmp(c, "help")) {
        printf("Komendy: gracze, zapisz, stop, pvp on|off, potwory on|off, say <tekst>, kick <nr>, dzien, noc\n"); return; }
    if (!strcmp(c, "gracze") || !strcmp(c, "status")) { serverStatus(); return; }
    if (!strcmp(c, "zapisz")) { saveGame(); printf("Świat zapisany.\n"); return; }
    if (!strcmp(c, "stop")) { quitReq = 1; return; }
    if (!strncmp(c, "pvp ", 4)) { S.pvp = netCfg.pvp = srvCfg.pvp = !strcmp(c + 4, "on"); saveSrvCfg(); netSendCfg(-1); broadcastChat(S.pvp ? "Serwer: PvP włączone!" : "Serwer: PvP wyłączone.", 0xffa060); return; }
    if (!strncmp(c, "potwory ", 8)) { netCfg.mobs = srvCfg.mobs = !strcmp(c + 8, "on"); saveSrvCfg(); netSendCfg(-1); printf("Potwory: %s\n", netCfg.mobs ? "tak" : "nie"); return; }
    if (!strncmp(c, "say ", 4)) { char b[100]; snprintf(b, sizeof b, "[Serwer] %s", c + 4); broadcastChat(b, 0xffe080); return; }
    if (!strncmp(c, "kick ", 5)) { int p = atoi(c + 5); if (p > 0 && p < MAXP && NP[p].active) { WBuf b; wb_init(&b, MSG_BYE); netSendTo(p, &b, 1); char l[64]; snprintf(l, sizeof l, "%s został wyrzucony.", NP[p].name); NP[p].active = 0; if (NP[p].kind == PK_TCP) tcp_close(NP[p].conn); netSendPInfo(); broadcastChat(l, 0xffa060); } else printf("Nie ma gracza #%d\n", p); return; }
    if (!strcmp(c, "dzien")) { S.time = 0.05f; printf("Ustawiono dzień.\n"); return; }
    if (!strcmp(c, "noc")) { S.time = 0.72f; printf("Ustawiono noc.\n"); return; }
    printf("Nieznana komenda. Wpisz: pomoc\n");
}
int main(int argc, char **argv) {
#ifdef _WIN32
    SetConsoleOutputCP(65001); SetConsoleCP(65001); SetConsoleCtrlHandler(ctrlHandler, TRUE);
    SetConsoleTitleA("Deepwild - SERWER");
#else
    signal(SIGINT, sigh); signal(SIGTERM, sigh);
#endif
    int autoMode = argc > 1 && !strcmp(argv[1], "--auto");
    printf("==============================================\n  DEEPWILD - SERWER (wersja 5.3)\n==============================================\n");
    if (!loadSrvCfg()) { if (autoMode) { snprintf(srvCfg.name, sizeof srvCfg.name, "SERWER PUBLIC #1"); saveSrvCfg(); } else wizard(); }
    dedicated = 1; srand((unsigned)time(0));
    snprintf(myName, sizeof myName, "Serwer");
    snprintf(curSave, sizeof curSave, "%s", srvCfg.world);
    if (loadGame()) printf("Wczytano świat: %s (dzień %d)\n", srvCfg.world, S.day);
    else {
        printf("Tworzę nowy świat... "); fflush(stdout);
        newGame(srvCfg.creative ? 1 : srvCfg.diff); S.stoneThinned = 1;
        snprintf(S.worldName, sizeof S.worldName, "%s", srvCfg.name); saveGame(); printf("gotowe.\n");
    }
    S.creative = srvCfg.creative; mode = MODE_PLAY; playerDeadT = 1e9f; S.px = S.spawnX; S.py = S.spawnY;
    for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type && MI[S.mob[i].type].kind != K_ALLY) S.mob[i].type = 0;
    netHostBegin();
    char lan[128]; netLocalIP(lan, sizeof lan);
    printf("\nSerwer \"%s\" działa na porcie %d.\n", srvCfg.name, srvCfg.port);
    printf("  Ten komputer:      127.0.0.1\n  Ta sama sieć Wi-Fi: %s\n", lan);
    char pub[256], plain[512] = "", portS[16] = "";
    if (srvCfg.port != 27015) snprintf(portS, sizeof portS, ":%d", srvCfg.port);
    { char tmp[128]; snprintf(tmp, sizeof tmp, "%s", lan); for (char *p = strtok(tmp, ", "); p; p = strtok(0, ", ")) { if (!strcmp(p, "127.0.0.1")) continue; int l = (int)strlen(plain); snprintf(plain + l, sizeof plain - l, "%s%s%s", plain[0] ? ";" : "", p, portS); } }
    printf("  Otwieram port %d w routerze (UPnP)... ", srvCfg.port); fflush(stdout);
    char why[128]; int up = upnpOpen(srvCfg.port, why, sizeof why);
    printf(up ? "gotowe!\n" : "nie udało się: %s\n", why);
    if (httpGet("api.ipify.org", "/", pub, sizeof pub)) {
        int cg = upnpCgnat(pub);
        printf("\n  ===================================================\n");
        printf("   IP DLA KOLEGÓW Z INTERNETU:  %s%s\n", pub, portS);
        printf("  ===================================================\n");
        if (up && !cg) printf("  Port otwarty automatycznie - koledzy wpisują to IP w grze i grają, bez VPN.\n");
        else if (cg) printf("  UWAGA: twój dostawca internetu używa CGNAT - z internetu nikt się nie połączy.\n  Rozwiązanie: poproś dostawcę o publiczne IP albo użyj VPN (np. Radmin).\n");
        else printf("  UWAGA: port nie jest otwarty. Włącz UPnP w ustawieniach routera albo przekieruj port %d (TCP) na %s.\n", srvCfg.port, lan);
        int l = (int)strlen(plain); snprintf(plain + l, sizeof plain - l, "%s%s%s", plain[0] ? ";" : "", pub, portS);
    } else printf("  (Nie udało się sprawdzić publicznego IP.)\n");
    { char enc[1200]; pubEncode(plain, enc, sizeof enc); FILE *f = fopen(PUBFILE, "w"); if (f) { fprintf(f, "%s\n", enc); fclose(f); }
      printf("  Zapisano ZASZYFROWANE adresy do %s - dołącz ten plik do gry dla znajomych.\n", PUBFILE); }
    printf("\nWpisz \"pomoc\", żeby zobaczyć komendy. Zamknięcie okna lub \"stop\" zapisuje świat.\n\n");
    double last = nowSec(), saveT = 0, statusT = 0; int rot = 0;
    char cmd[200];
    while (!quitReq) {
        double now = nowSec(); float dt = (float)(now - last); last = now; if (dt > 0.1f) dt = 0.1f;
        gtime += dt; netTick(dt); dropsTick(dt);
        int any = 0; for (int i = 1; i < MAXP; i++) if (NP[i].active) any++;
        S.time += dt / DAYLEN; if (S.time >= 1) { S.time -= 1; S.day++; char b[48]; snprintf(b, sizeof b, "Nastał dzień %d.", S.day); chatAdd(b, 0xffffff); }
        iceNow = seasonOf(S.day) == 3;
        simulateWorld(dt);
        if (any) {
            for (int k = 0; k < MAXP; k++) { rot = (rot + 1) % MAXP; if (rot > 0 && NP[rot].active) break; }
            if (rot > 0 && NP[rot].active) { S.px = NP[rot].x; S.py = NP[rot].y; }
            updateMobs(dt);
        }
        bossAllDeadCheck();
        saveT += dt; if (saveT > 30) { saveT = 0; saveGame(); }
        statusT += dt; (void)statusT;
        if (readCmd(cmd, sizeof cmd)) serverCommand(cmd);
        if (autoMode && argc > 2 && gtime > atof(argv[2])) quitReq = 1;
        sleepMs(any ? 8 : 25);
    }
    printf("\nZapisuję świat i wyłączam serwer...\n");
    { WBuf b; wb_init(&b, MSG_BYE); netBroadcast(&b, 1, -1); netTick(0.01f); }
    saveGame(); tcp_shutdown(); quitDone = 1;
    printf("Gotowe. Do zobaczenia!\n");
    return 0;
}
