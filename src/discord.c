/* ================= Discord Rich Presence over the local Discord IPC pipe (no SDK needed) =================
   Discord shows "Gra w Deepwild" with details. The Application ID comes from discord_id.txt next to the exe
   (or DISCORD_APP_ID below). A background thread talks to Discord so the game never stalls. */
#ifndef DISCORD_APP_ID
#define DISCORD_APP_ID "1582007173494476924"
#endif
static CRITICAL_SECTION dcLock;
static char dcDetails[128], dcState[128], dcAppId[32];
static int dcPSize, dcPMax, dcDirty = 1, dcRun = 1;
static long long dcStart;
static volatile int dcStat = 0;   /* 0 no id, 1 waiting for Discord, 2 connected, 3 wrong id */
static const char *discordStatusText(void) {
    switch (dcStat) { case 0: return "Discord: brak pliku discord_id.txt"; case 1: return "Discord: czekam na aplikację Discord..."; case 2: return "Discord: status widoczny"; default: return "Discord: zły numer w discord_id.txt"; }
}

static void dcJsonEsc(const char *s, char *o, int n) {
    int k = 0;
    for (; *s && k < n - 2; s++) { if (*s == '"' || *s == '\\') { if (k > n - 3) break; o[k++] = '\\'; } if ((unsigned char)*s >= 32) o[k++] = *s; }
    o[k] = 0;
}
static int dcSend(HANDLE p, int op, const char *json) {
    int len = (int)strlen(json); char hdr[8]; memcpy(hdr, &op, 4); memcpy(hdr + 4, &len, 4);
    DWORD w; if (!WriteFile(p, hdr, 8, &w, NULL) || w != 8) return 0;
    if (!WriteFile(p, json, len, &w, NULL) || (int)w != len) return 0;
    return 1;
}
static int dcDrain(HANDLE p) {   /* read and drop whatever Discord answered; 0 = pipe broken */
    char buf[2048]; DWORD avail = 0;
    while (PeekNamedPipe(p, NULL, 0, NULL, &avail, NULL)) { if (!avail) return 1; DWORD r; if (!ReadFile(p, buf, avail > sizeof buf ? sizeof buf : avail, &r, NULL)) return 0; }
    return 0;
}
static HANDLE dcConnect(void) {
    for (int i = 0; i < 10; i++) {
        char name[64]; snprintf(name, sizeof name, "\\\\.\\pipe\\discord-ipc-%d", i);
        HANDLE p = CreateFileA(name, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        if (p == INVALID_HANDLE_VALUE) continue;
        char hs[128]; snprintf(hs, sizeof hs, "{\"v\":1,\"client_id\":\"%s\"}", dcAppId);
        if (dcSend(p, 0, hs)) {
            char buf[4096]; int got = 0;
            for (int t = 0; t < 30 && got < 8; t++) { DWORD av = 0; if (!PeekNamedPipe(p, NULL, 0, NULL, &av, NULL)) break; if (av) { DWORD r; if (!ReadFile(p, buf + got, av > sizeof buf - 1 - got ? sizeof buf - 1 - got : av, &r, NULL)) break; got += r; } else Sleep(100); }
            buf[got] = 0;
            if (got > 8 && strstr(buf + 8, "READY")) { dcStat = 2; return p; }
            if (got > 8) dcStat = 3;
        }
        CloseHandle(p); return INVALID_HANDLE_VALUE;
    }
    return INVALID_HANDLE_VALUE;
}
static DWORD WINAPI dcThread(LPVOID arg) {
    (void)arg; HANDLE p = INVALID_HANDLE_VALUE; int nonce = 0; DWORD lastTry = 0, lastSend = 0;
    while (dcRun) {
        Sleep(500);
        if (p == INVALID_HANDLE_VALUE) {
            if (GetTickCount() - lastTry < 15000 && lastTry) continue;
            lastTry = GetTickCount(); p = dcConnect(); if (p == INVALID_HANDLE_VALUE) continue;
            EnterCriticalSection(&dcLock); dcDirty = 1; LeaveCriticalSection(&dcLock);
        }
        if (!dcDrain(p)) { CloseHandle(p); p = INVALID_HANDLE_VALUE; if (dcStat == 2) dcStat = 1; continue; }
        EnterCriticalSection(&dcLock);
        int send = dcDirty && GetTickCount() - lastSend > 4000;
        char det[260], st[260]; int ps = dcPSize, pm = dcPMax;
        dcJsonEsc(dcDetails, det, sizeof det); dcJsonEsc(dcState, st, sizeof st);
        if (send) dcDirty = 0;
        LeaveCriticalSection(&dcLock);
        if (!send) continue;
        char party[96] = ""; if (ps > 0 && pm >= ps) snprintf(party, sizeof party, ",\"party\":{\"id\":\"deepwild-%lu\",\"size\":[%d,%d]}", (unsigned long)GetCurrentProcessId(), ps, pm);
        char js[1200];
        snprintf(js, sizeof js, "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":%lu,\"activity\":{\"details\":\"%s\"%s%s%s,\"timestamps\":{\"start\":%lld},"
                 "\"assets\":{\"large_image\":\"logo\",\"large_text\":\"Deepwild\"}%s}},\"nonce\":\"%d\"}",
                 (unsigned long)GetCurrentProcessId(), det, st[0] ? ",\"state\":\"" : "", st, st[0] ? "\"" : "", dcStart, party, ++nonce);
        if (!dcSend(p, 1, js)) { CloseHandle(p); p = INVALID_HANDLE_VALUE; continue; }
        lastSend = GetTickCount();
    }
    if (p != INVALID_HANDLE_VALUE) { dcSend(p, 2, "{}"); CloseHandle(p); }
    return 0;
}
static void discordStart(void) {
    snprintf(dcAppId, sizeof dcAppId, "%s", DISCORD_APP_ID);
    platformDiscordStatus = discordStatusText;
    FILE *f = fopen("discord_id.txt", "r"); if (!f) f = fopen("discord_id.txt.txt", "r"); if (!f) f = fopen("discord_id", "r");
    if (f) { char b[64] = ""; if (fgets(b, sizeof b, f)) { int k = 0; for (char *c = b; *c && k < 30; c++) if (*c >= '0' && *c <= '9') dcAppId[k++] = *c; if (k >= 15) dcAppId[k] = 0; } fclose(f); }
    if (strlen(dcAppId) < 15) return;   /* no Application ID -> Discord stays off */
    dcStat = 1; InitializeCriticalSection(&dcLock); dcStart = (long long)time(NULL);
    CreateThread(NULL, 0, dcThread, NULL, 0, NULL);
}
static void discordUpdate(void) {   /* call from the game loop; cheap */
    static DWORD last; if (strlen(dcAppId) < 15 || GetTickCount() - last < 1000) return; last = GetTickCount();
    char d[128], s[128]; int ps, pm; game_presence(d, sizeof d, s, sizeof s, &ps, &pm);
    EnterCriticalSection(&dcLock);
    if (strcmp(d, dcDetails) || strcmp(s, dcState) || ps != dcPSize || pm != dcPMax) { snprintf(dcDetails, sizeof dcDetails, "%s", d); snprintf(dcState, sizeof dcState, "%s", s); dcPSize = ps; dcPMax = pm; dcDirty = 1; }
    LeaveCriticalSection(&dcLock);
}
