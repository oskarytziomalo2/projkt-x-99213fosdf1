/* ================= server settings file (shared by the game and MineSurvivalServer) ================= */
#define SRVCFGFILE "serwer_ustawienia.txt"
#define PUBFILE "serwer_publiczny.txt"
static int cfgBool(const char *v) { return !strcmp(v, "true") || !strcmp(v, "tak") || !strcmp(v, "1") || !strcmp(v, "on"); }
static int loadSrvCfg(void) {
    FILE *f = fopen(SRVCFGFILE, "r"); if (!f) return 0;
    char line[256];
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (line[0] == '#' || !line[0]) continue;
        char *eq = strchr(line, '='); if (!eq) continue; *eq = 0; char *k = line, *v = eq + 1;
        if (!strcmp(k, "nazwa")) snprintf(srvCfg.name, sizeof srvCfg.name, "%s", v);
        else if (!strcmp(k, "powitanie")) snprintf(srvCfg.motd, sizeof srvCfg.motd, "%s", v);
        else if (!strcmp(k, "swiat")) snprintf(srvCfg.world, sizeof srvCfg.world, "%s", v);
        else if (!strcmp(k, "maks_graczy")) { int n = atoi(v); srvCfg.maxPlayers = n < 2 ? 2 : n > MAXP ? MAXP : n; }
        else if (!strcmp(k, "tryb")) srvCfg.creative = !strcmp(v, "kreatywny");
        else if (!strcmp(k, "trudnosc")) srvCfg.diff = !strcmp(v, "latwy") ? 0 : !strcmp(v, "trudny") ? 2 : 1;
        else if (!strcmp(k, "pvp")) srvCfg.pvp = cfgBool(v);
        else if (!strcmp(k, "znaczniki_na_mapie")) srvCfg.mapMarkers = cfgBool(v);
        else if (!strcmp(k, "gracze_daleko")) srvCfg.farPlayers = cfgBool(v);
        else if (!strcmp(k, "zachowaj_ekwipunek")) srvCfg.keepInv = cfgBool(v);
        else if (!strcmp(k, "potwory")) srvCfg.mobs = cfgBool(v);
        else if (!strcmp(k, "wojna_frakcji")) srvCfg.factions = cfgBool(v);
        else if (!strcmp(k, "port")) { int p = atoi(v); if (p > 0 && p < 65536) srvCfg.port = p; }
    }
    fclose(f); return 1;
}
static void saveSrvCfg(void) {
    FILE *f = fopen(SRVCFGFILE, "w"); if (!f) return;
    const char *TF[2] = {"false", "true"};
    fprintf(f, "# Ustawienia serwera Deepwild (true = włączone, false = wyłączone)\n");
    fprintf(f, "nazwa=%s\npowitanie=%s\nswiat=%s\nmaks_graczy=%d\ntryb=%s\ntrudnosc=%s\n", srvCfg.name, srvCfg.motd, srvCfg.world, srvCfg.maxPlayers,
            srvCfg.creative ? "kreatywny" : "przetrwanie", srvCfg.diff == 0 ? "latwy" : srvCfg.diff == 2 ? "trudny" : "normalny");
    fprintf(f, "pvp=%s\nznaczniki_na_mapie=%s\ngracze_daleko=%s\nzachowaj_ekwipunek=%s\npotwory=%s\nport=%d\n",
            TF[srvCfg.pvp & 1], TF[srvCfg.mapMarkers & 1], TF[srvCfg.farPlayers & 1], TF[srvCfg.keepInv & 1], TF[srvCfg.mobs & 1], srvCfg.port);
    fprintf(f, "wojna_frakcji=%s\n", TF[srvCfg.factions & 1]);
    fclose(f);
}
static void publicServerAddr(char *out, int n) {
    snprintf(out, n, "127.0.0.1");
    FILE *f = fopen(PUBFILE, "r"); if (!f) return;
    char line[128]; if (fgets(line, sizeof line, f)) { line[strcspn(line, "\r\n ")] = 0; if (line[0]) snprintf(out, n, "%s", line); }
    fclose(f);
}
/* ---------- obfuscated address file: "MSP2:<hex>" (nonce + xor keystream), so the IP is not readable ---------- */
static uint32_t pubKs(uint32_t *s) { uint32_t x = *s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return *s = x ? x : 0x9e3779b9u; }
static void pubEncode(const char *plain, char *out, int n) {
    uint32_t nonce = (uint32_t)time(0) * 2654435761u ^ (uint32_t)rand() * 40503u; if (!nonce) nonce = 7;
    uint32_t s = nonce ^ 0x5A17C0DEu; for (int k = 0; k < 7; k++) pubKs(&s);
    int L = (int)strlen(plain), o = snprintf(out, n, "MSP2:%08x", nonce);
    for (int i = 0; i < L && o + 3 < n; i++) o += snprintf(out + o, n - o, "%02x", (uint8_t)plain[i] ^ (uint8_t)(pubKs(&s) >> 11));
}
static int pubDecode(const char *in, char *out, int n) {
    if (strncmp(in, "MSP2:", 5) || strlen(in) < 13) return 0;
    uint32_t nonce = (uint32_t)strtoul((char[9]){in[5], in[6], in[7], in[8], in[9], in[10], in[11], in[12], 0}, 0, 16);
    uint32_t s = nonce ^ 0x5A17C0DEu; for (int k = 0; k < 7; k++) pubKs(&s);
    const char *h = in + 13; int o = 0;
    while (h[0] && h[1] && o < n - 1) { char t[3] = {h[0], h[1], 0}; out[o++] = (char)((uint8_t)strtoul(t, 0, 16) ^ (uint8_t)(pubKs(&s) >> 11)); h += 2; }
    out[o] = 0; return 1;
}
/* candidate addresses of the public server: this PC first, then the LAN and internet addresses from the file */
static int publicServerAddrs(char out[][96], int max) {
    int n = 0; snprintf(out[n++], 96, "127.0.0.1");
    FILE *f = fopen(PUBFILE, "r"); if (!f) return n;
    char line[512] = "", plain[512] = ""; if (fgets(line, sizeof line, f)) line[strcspn(line, "\r\n ")] = 0; fclose(f);
    if (!pubDecode(line, plain, sizeof plain)) snprintf(plain, sizeof plain, "%s", line);
    char *p = plain;
    while (*p && n < max) {
        char *e = strchr(p, ';'); if (e) *e = 0;
        if (*p) { int dup = 0; for (int k = 0; k < n; k++) if (!strcmp(out[k], p)) dup = 1; if (!dup) snprintf(out[n++], 96, "%s", p); }
        if (!e) break; p = e + 1;
    }
    return n;
}
