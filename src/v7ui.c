/* ================= v7 UI: world list, new world, creative inventory, multiplayer browser ================= */

/* ---------------- worlds (save slots) ---------------- */
typedef struct { int exists, ver, creative, diff, day, level, hardcore; float playTime; char name[32]; time_t mtime; } WorldInfo;
static WorldInfo worlds[MAXSLOT];
static int worldHost = 0, delConfirm = -1;
static double lastClickT = 0; static int lastClickRow = -1;
static void scanWorlds(void) {
    memset(worlds, 0, sizeof worlds);
    State *tmp = malloc(sizeof(State));
    for (int k = 0; k < MAXSLOT; k++) {
        char p[80]; slotPath(k, p, sizeof p);
        FILE *f = fopen(p, "rb"); if (!f) continue;
        WorldInfo *w = &worlds[k];
        uint32_t m = 0; size_t got = fread(&m, 4, 1, f);
        if (got == 1 && (m == MAGIC || m == MAGIC8) && tmp) {
            if (readStateFileEx(p, tmp, 1)) {
                w->exists = 1; w->ver = 6; w->creative = tmp->creative; w->diff = tmp->diff; w->day = tmp->day; w->level = tmp->level; w->playTime = tmp->playTime; w->hardcore = tmp->hardcore;
                snprintf(w->name, sizeof w->name, "%s", tmp->worldName[0] ? tmp->worldName : "Mój świat");
            }
        } else if (got == 1 && (m == MAGIC_V5 || m == MAGIC_V4)) {
            StateV5 *o = calloc(1, sizeof(StateV5));
            if (o) { fseek(f, 0, SEEK_SET); if (fread(o, 1, offsetof(StateV5, spawnX), f) > 0) { w->exists = 1; w->ver = 5; w->diff = o->diff; w->day = o->day; snprintf(w->name, sizeof w->name, "Stary świat"); } free(o); }
        }
        fclose(f);
        struct stat st; if (w->exists && stat(p, &st) == 0) w->mtime = st.st_mtime;
    }
    free(tmp);
}
static int freeSlot(void) {   /* never hand out a slot whose file exists, even if we could not read it */
    for (int k = 0; k < MAXSLOT; k++) { if (worlds[k].exists) continue; char p[80]; slotPath(k, p, sizeof p); FILE *f = fopen(p, "rb"); if (f) { fclose(f); continue; } return k; }
    return -1;
}
static void fmtTime(float s, char *b, int n) {
    int m = (int)(s / 60); if (m < 60) snprintf(b, n, "%d min", m); else snprintf(b, n, "%d godz. %d min", m / 60, m % 60);
}
static void startHosting(int newWorld);
static int hostPendingSlot = -1;
static void playWorldNow(int k);
static void playWorld(int k) {
    if (worldHost && worlds[k].hardcore) { setMsgC("Świata Hardcore nie można hostować - gra się w nim samemu.", 0xff9080); return; }
    if (worldHost && hostPendingSlot < 0) { hostPendingSlot = k; loadSrvCfg(); mode = MODE_HOSTSET; return; }
    beginLoading(1, k);
}
static void playWorldNow(int k) {
    slotPath(k, curSave, sizeof curSave);
    if (!loadGame()) { setMsgC("Nie udało się wczytać świata.", 0xff8080); hostPendingSlot = -1; return; }
    hasSave = 1; mode = MODE_PLAY; texSeason = -1;
    if (worldHost) { netHostBegin(); worldHost = 0; hostPendingSlot = -1; char b[96]; snprintf(b, sizeof b, "Serwer \"%s\" działa! Znajomi: Multiplayer -> Dołącz.", srvCfg.name); setMsgC(b, 0x90ff90); }
}
static void drawWorldList(Input *in) {
    drawTitleBg();
    textC(worldHost ? "WYBIERZ ŚWIAT DO HOSTOWANIA" : "TWOJE ŚWIATY", SW / 2, 12, 2, 0x9ae06a);
    char b[128];
    int any = 0;
    for (int k = 0; k < MAXSLOT; k++) {
        WorldInfo *w = &worlds[k]; if (!w->exists) continue;
        int y = 40 + any * 32, x = 70; any++;
        int hov = in->mx >= x && in->mx < x + 500 && in->my >= y && in->my < y + 29;
        panel(x, y, 500, 29, worldSel == k ? 0x5a6a3a : hov ? 0x3e4a32 : 0x2a3022);
        itemIcon(w->creative ? I_DIAMOND : I_PICK2, x + 6, y + 6, 1);
        text(w->name, x + 28, y + 4, 0xffffff);
        snprintf(b, sizeof b, "%s%s%s%s", w->creative ? "Kreatywny" : "Przetrwanie", w->creative ? "" : " - ", w->creative ? "" : DIFF_NAME[w->diff % 3], w->hardcore ? " - HARDCORE" : "");
        text(b, x + 200, y + 4, w->creative ? 0x90e0ff : w->hardcore ? 0xff7070 : 0xffe080);
        char tb[32]; fmtTime(w->playTime, tb, sizeof tb);
        if (w->ver == 5) snprintf(b, sizeof b, "Dzień %d  -  stary zapis, zostanie zaktualizowany do 5.0", w->day);
        else snprintf(b, sizeof b, "Dzień %d   Poziom %d   Czas gry: %s", w->day, w->level < 1 ? 1 : w->level, tb);
        text(b, x + 28, y + 16, 0xc0c8b0);
        struct tm *t = localtime(&w->mtime);
        if (t) { strftime(b, sizeof b, "%d.%m.%Y %H:%M", t); textR(b, x + 494, y + 4, 0x9a9a88); }
        if (hov && in->lmbp) {
            sfx_play(SFX_CLICK, 0.7f, 1);
            if (lastClickRow == k && gtime - lastClickT < 0.4) { playWorld(k); return; }
            worldSel = k; delConfirm = -1; lastClickRow = k; lastClickT = gtime;
        }
    }
    if (!any) textC("Nie masz jeszcze żadnego świata. Stwórz nowy!", SW / 2, 120, 1, 0xe0e0c0);
    int y = 304;
    if (uiBtn(in, worldHost ? "Hostuj" : "Graj", 70, y, 118, 24, 0x3a7a34, worldSel >= 0 && worlds[worldSel].exists)) { playWorld(worldSel); return; }
    if (uiBtn(in, "Nowy świat", 197, y, 118, 24, 0x3a5a7a, 1)) {
        if (freeSlot() < 0) setMsgC("Masz już 8 światów - usuń któryś.", 0xff9080);
        else { newWorldName[0] = 0; snprintf(newWorldName, sizeof newWorldName, "Świat %d", freeSlot() + 1); mode = MODE_NEWWORLD; }
    }
    if (uiBtn(in, delConfirm == worldSel && worldSel >= 0 ? "Na pewno?" : "Usuń", 324, y, 118, 24, 0x7a3a30, worldSel >= 0 && worlds[worldSel].exists)) {
        if (delConfirm == worldSel) {   /* deleted worlds go to the backup folder, not into the void */
            char p[80], d[160]; slotPath(worldSel, p, sizeof p); const char *bn = strrchr(p, '/');
            snprintf(d, sizeof d, DIR_BAK "/usuniety_%ld_%s", (long)time(NULL), bn ? bn + 1 : p);
            if (rename(p, d) != 0) { if (copyFile(p, d)) remove(p); }
            scanWorlds(); worldSel = -1; delConfirm = -1; checkSave(); setMsgC("Świat usunięty (kopia jest w folderze \"Kopie zapasowe\").", 0xffc080); }
        else delConfirm = worldSel;
    }
    if (uiBtn(in, "Wróć", 451, y, 118, 24, 0x5a5040, 1) || in->pressed[K_ESC]) { mode = worldHost ? MODE_MP : MODE_TITLE; worldHost = 0; }
    text("Kliknij dwa razy świat, aby od razu grać.", 70, 338, 0x9aa088);
    if (platformOpenSaves && uiBtn(in, "Folder zapisów", 451, 332, 118, 20, 0x4a4a3a, 1)) platformOpenSaves();
    if (msgT > 0) textC(msg, SW / 2, 288, 1, msgC);
}

/* ---------------- new world ---------------- */
static int nwCreative = 0, nwDiff = 1;
static void createWorldNow(int k, int creative, int diff, int hc) {
    slotPath(k, curSave, sizeof curSave);
    newGame(creative ? 1 : diff);
    S.creative = creative; S.stoneThinned = 1; snprintf(S.worldName, sizeof S.worldName, "%s", newWorldName);
    S.hardcore = hc && !creative; hcDeathDays = 0; hcCause[0] = 0;
    texSeason = -1;
    if (creative) setMsgC("Tryb kreatywny: E - wszystkie przedmioty. Bloki niszczysz od razu.", 0x90e0ff);
    else if (S.hardcore) setMsgC("HARDCORE: masz tylko jedno życie. Powodzenia!", 0xff8080);
    saveGame(); hasSave = 1;
    if (worldHost) { scanWorlds(); hostPendingSlot = -1; playWorldNow(k); }
    mode = MODE_PLAY;
}
static void drawNewWorld(Input *in) {
    drawTitleBg();
    textC("NOWY ŚWIAT", SW / 2, 20, 2, 0x9ae06a);
    text("Nazwa świata:", 170, 64, 0xffe080);
    textEdit(in, newWorldName, sizeof newWorldName, 0);
    panel(170, 78, 300, 24, 0x101010);
    char b[96]; snprintf(b, sizeof b, "%s%s", newWorldName, ((int)(gtime * 2) & 1) ? "_" : ""); text(b, 178, 85, 0xffffff);
    text("Tryb gry:", 170, 116, 0xffe080);
    if (uiBtn(in, "Przetrwanie", 170, 130, 146, 24, nwCreative ? 0x3a3630 : 0x3a7a34, 1)) nwCreative = 0;
    if (uiBtn(in, "Kreatywny", 324, 130, 146, 24, nwCreative ? 0x3a5a9a : 0x3a3630, 1)) nwCreative = 1;
    textWrap(nwCreative ? "Wszystkie przedmioty za darmo, brak głodu i obrażeń, potwory cię nie atakują, bloki niszczysz od razu. Idealny do budowania."
                        : "Klasyczna gra: zbieraj surowce, craftuj, jedz, pij i przetrwaj noce. Pokonaj wszystkich bossów!", 170, 160, 50, 0xd0d8c0);
    if (!nwCreative) {
        text("Poziom trudności:", 170, 196, 0xffe080);
        for (int k = 0; k < 3; k++) if (uiBtn(in, DIFF_NAME[k], 170 + k * 100, 210, 96, 22, nwDiff == k ? 0x3a7a34 : 0x3a3630, 1)) nwDiff = k;
        if (uiBtn(in, nwHardcore ? "HARDCORE: WŁĄCZONY - po śmierci świat znika!" : "Hardcore: wyłączony (jedno życie)", 170, 236, 296, 16, nwHardcore ? 0x8a2020 : 0x3a3630, 1)) nwHardcore = !nwHardcore;
    } else nwHardcore = 0;
    int k = freeSlot();
    if (uiBtn(in, "STWÓRZ ŚWIAT", 170, 256, 196, 28, 0x3a8a3a, k >= 0 && newWorldName[0]) || (in->pressed[K_ENTER] && k >= 0 && newWorldName[0])) {
        if (worldHost && nwHardcore) { setMsgC("Świata Hardcore nie można hostować.", 0xff9080); nwHardcore = 0; return; }
        loadNW_creative = nwCreative; loadNW_diff = nwDiff; loadNW_hc = nwHardcore; nwHardcore = 0;
        beginLoading(2, k);
        return;
    }
    if (uiBtn(in, "Anuluj", 374, 256, 96, 28, 0x5a5040, 1) || in->pressed[K_ESC]) mode = MODE_SPLIST;
}

/* ---------------- creative inventory (sorted into categories) ---------------- */
enum { CC_TOOLS, CC_WEAP, CC_ARMOR, CC_BUILD, CC_FURN, CC_PLANT, CC_FOOD, CC_POT, CC_MAT, CC_BOSS, CC_N };
static const char *CCNAME[CC_N] = {"Narzędzia", "Broń", "Zbroje i amulety", "Budowanie", "Meble i dom", "Rośliny i nasiona", "Jedzenie", "Mikstury", "Surowce", "Bossowie i jaja"};
static const int CCICON[CC_N] = {I_PICK3, I_SWORD3, I_ARMOR3, I_BRICKW, I_BED, I_SAPLING, I_BREAD, I_POT_HEAL, I_DIAMOND, I_SEGG_DRAGON};
static int creativeCat(int it) {
    const ItemInfo *I = &IT[it]; int t = I->tool, pl = I->place;
    if ((it >= I_SEGG_ZKING && it <= I_SEGG_ZOMBIE) || it == I_EGG || it == I_SPIDEREGG || it == I_DRAGONEGG || it == I_TOTEMICE || it == I_BAIT ||
        it == I_ICECORE || it == I_QUEENEYE || it == I_DRAGONSCALE || it == I_CROWN || it == I_GOLEMCORE || it == I_ALTAR || it == I_CRYSTAL) return CC_BOSS;
    if (t == T_POTION || isPotion(it) || it == I_BANDAGE || it == I_MEDKIT || it == I_POT_MANA || it == I_MANADUST || it == I_MANACRYSTAL) return CC_POT;
    if (t == T_SWORD || t == T_SPEAR || t == T_BOW || t == T_WAND || it == I_ARROW) return CC_WEAP;
    if (it == I_BRIDGE || it == I_STAIRS) return CC_BUILD;
    if (t == T_ARMOR || t == T_ACC || it == I_SKIN_E || it == I_SKIN_F) return CC_ARMOR;
    if (t == T_PICK || t == T_AXE || t == T_HOE || t == T_ROD || t == T_SHOVEL || t == T_SHEARS || t == T_BUCKET || it == I_MAP || it == I_BOAT || it == I_SHIP ||
        it == I_SADDLE || (it >= I_BAG1 && it <= I_BAG3) || it == I_TREASUREMAP || it == I_WORM || it == I_LANTERN || it == I_SEACHEST) return CC_TOOLS;
    if (pl > 0 && pl < O_COUNT) {
        if (isCrop(pl) || isFruitTree(pl) || pl == O_SAPLING || it == I_SEEDS || it == I_SAPLING) return CC_PLANT;
        if (OB[pl].wall || it == I_DOOR || it == I_FENCE || it == I_FLOOR || it == I_CARPET || it == I_TORCH || it == I_SPIKES || it == I_TOWER || it == I_WALLW || it == I_WALLS || it == I_BRICKW || it == I_GLASSW) return CC_BUILD;
        return CC_FURN;
    }
    if (it == I_SEEDS || it == I_SAPLING || it == I_APPLESAP || it == I_CHERRYSAP || it == I_GRAPESEED) return CC_PLANT;
    if ((I->food > 0 || I->drink > 0) && it != I_GOLDFISH && it != I_LEGENDFISH) return CC_FOOD;
    if (it == I_GOLDFISH || it == I_LEGENDFISH) return CC_FOOD;
    return CC_MAT;
}
static void drawCreativeTab(Input *in) {
    static int cat = -1, scroll, lastCat = -2;
    /* category buttons */
    for (int c = -1; c < CC_N; c++) {
        int x = 304 + (c + 1) * 28, y = 30; int sel = c == cat, hov = in->mx >= x && in->mx < x + 26 && in->my >= y && in->my < y + 22;
        panel(x, y, 26, 22, sel ? 0x6a5a30 : hov ? 0x4a4438 : 0x2e2a24);
        if (c < 0) textC("ALL", x + 13, y + 7, 1, sel ? 0xffe080 : 0xc0b8a0); else itemIcon(CCICON[c], x + 5, y + 3, 1);
        if (hov) { const char *nm = c < 0 ? "Wszystko (posortowane)" : CCNAME[c]; int w = textLen(nm) + 8; rectA(in->mx - w / 2, y + 25, w, 13, 0, 220); text(nm, in->mx - w / 2 + 4, y + 27, 0xffe080); }
        if (hov && in->lmbp) { cat = c; sfx_play(SFX_CLICK, 0.7f, 1.2f); }
    }
    if (cat != lastCat) { scroll = 0; lastCat = cat; }
    /* build the sorted list: by category, then by enum order */
    static int list[256]; int nl = 0;
    for (int c = 0; c < CC_N; c++) { if (cat >= 0 && c != cat) continue; for (int it = 1; it < I_COUNT; it++) if (creativeCat(it) == c) list[nl++] = it; }
    const int COLS = 13, VIS = 10, Y0 = 58; int rows = (nl + COLS - 1) / COLS;
    if (in->wheel && in->mx >= 300) scroll -= in->wheel > 0 ? 1 : -1;
    if (scroll > rows - VIS) scroll = rows - VIS; if (scroll < 0) scroll = 0;
    if (rows > VIS) { int bh = 240 * VIS / rows, by = Y0 + (240 - bh) * scroll / (rows - VIS); rect(617, Y0, 4, 240, 0x1e1a16); rect(617, by, 4, bh, 0x9a8a60); }
    int prevC = -1;
    for (int n = 0; n < nl; n++) {
        int it = list[n], col = n % COLS, row = n / COLS - scroll, x = 304 + col * 24, y = Y0 + row * 24;
        int c = creativeCat(it); int newSec = c != prevC; prevC = c;
        if (row < 0) continue;
        if (row >= VIS) break;
        int hov = in->mx >= x && in->mx < x + 23 && in->my >= y && in->my < y + 23;
        rect(x, y, 23, 23, hov ? 0x5a5650 : (c & 1) ? 0x2a2620 : 0x322e27);
        if (newSec && cat < 0) { rect(x, y, 2, 23, 0xffe080); }
        itemIcon(it, x + 3, y + 3, 1);
        if (hov) {
            if (in->lmbp && !held.item) {
                if (in->down[K_SHIFT]) addItem(it, IT[it].stack);
                else { memset(&held, 0, sizeof held); held.item = it; held.cnt = IT[it].stack; held.dur = maxDur(it); }
                sfx_play(SFX_PICKUP, 0.5f, 1.2f);
            } else if (in->lmbp && held.item) { held.item = 0; held.cnt = 0; }
            if (!held.item) tooltip(in, it, 0);
        }
    }
    { char b[64]; snprintf(b, sizeof b, "%s  (%d)   LPM: weź  Shift: do plecaka", cat < 0 ? "Wszystko" : CCNAME[cat], nl); char t[80]; fitText(b, t, sizeof t, 310); text(t, 306, Y0 + VIS * 24 + 2, 0x90e0ff); }
}

/* ---------------- multiplayer browser ---------------- */
typedef struct { char name[32], ip[64]; } ServerEntry;
static ServerEntry servers[10]; static int nServers = 0, serversLoaded = 0;
static char srvName[32] = "", srvIp[64] = ""; static int srvField = 0;
#define SRVFILE DIR_SET "/minesurvival_servers.txt"
static void loadServers(void) {
    serversLoaded = 1; nServers = 0;
    FILE *f = fopen(SRVFILE, "r"); if (!f) return;
    char line[128];
    while (nServers < 10 && fgets(line, sizeof line, f)) {
        char *t = strchr(line, '\t'); if (!t) continue; *t = 0;
        char *ip = t + 1; ip[strcspn(ip, "\r\n")] = 0; if (!ip[0]) continue;
        snprintf(servers[nServers].name, 32, "%s", line); snprintf(servers[nServers].ip, 64, "%s", ip); nServers++;
    }
    fclose(f);
}
static void saveServers(void) {
    FILE *f = fopen(SRVFILE, "w"); if (!f) return;
    for (int i = 0; i < nServers; i++) fprintf(f, "%s\t%s\n", servers[i].name, servers[i].ip);
    fclose(f);
}
static float friendsT = 0;
static SrvQuery sq[11], pq[6]; static float sqT = 0; static char pubAddr[96], pubCand[6][96]; static int nPub = 0;
static int hideJoinAddr = 0;
static void statusText(SrvQuery *q, int x, int y) {
    char b[64];
    if (q->state == 3 && q->ver != NET_VER) { textS("INNA WERSJA", x, y, 1, 0xffb060); return; }
    if (q->state == 3) { rect(x, y + 1, 7, 7, 0x40e040); snprintf(b, sizeof b, "ON  %d/%d  %dms", q->players, q->maxp, (int)q->ping); textS(b, x + 10, y, 1, 0x90ff90); }
    else if (q->state == 4) { rect(x, y + 1, 7, 7, 0xe04040); textS("OFF", x + 10, y, 1, 0xff8080); }
    else textS("sprawdzam...", x, y, 1, 0xa0a0a0);
}
static void joinAddr(const char *a) {
    static char addr[96]; snprintf(addr, sizeof addr, "%s", a); netError[0] = 0;
    mode = MODE_NETWAIT; netConnecting = 1; if (!netJoinTcp(addr)) mode = MODE_MP;
}
static void drawMPBrowser(Input *in) {
    if (!serversLoaded) loadServers();
    sqT -= 1.0f / 60;
    if (sqT <= 0) { sqT = 5; nPub = publicServerAddrs(pubCand, 6); for (int k = 0; k < nPub; k++) query_start(&pq[k], pubCand[k], gtime); for (int i = 0; i < nServers && i < 10; i++) query_start(&sq[i + 1], servers[i].ip, gtime); }
    for (int i = 1; i <= nServers && i < 11; i++) query_poll(&sq[i], gtime);
    {   /* public server: first address that answers wins (this PC, LAN, then internet) */
        int best = -1, pending = 0;
        for (int k = 0; k < nPub; k++) { query_poll(&pq[k], gtime); if (pq[k].state == 3 && best < 0) best = k; if (pq[k].state == 1 || pq[k].state == 2) pending = 1; }
        if (best >= 0) { sq[0] = pq[best]; snprintf(pubAddr, sizeof pubAddr, "%s", pubCand[best]); }
        else { memset(&sq[0], 0, sizeof sq[0]); sq[0].state = pending ? 1 : 4; }
    }
    drawTitleBg();
    textC("MULTIPLAYER", SW / 2, 8, 2, 0x9ae06a);
    char b[128]; snprintf(b, sizeof b, "Grasz jako: %s     %s", myName, steamStatus); textC(b, SW / 2, 30, 1, steamOk ? 0x90ff90 : 0xffb080);
    if (netError[0]) textC(netError, SW / 2, 42, 1, 0xff8080);
    /* ---- servers ---- */
    panel(14, 54, 302, 244, 0x24281e);
    text("Serwery (IP)", 22, 59, 0xffe080);
    {   /* the public server */
        int y = 74; SrvQuery *q = &sq[0];
        panel(20, y, 290, 28, q->state == 3 ? 0x4a4420 : 0x3a3424);
        text(q->state == 3 && q->name[0] ? q->name : "SERWER PUBLIC #1", 26, y + 3, 0xffe060);
        statusText(q, 26, y + 15);
        if (uiBtn(in, "Dołącz", 236, y + 5, 68, 18, 0x3a7a34, q->state == 3 && q->ver == NET_VER)) { joinAddr(pubAddr); hideJoinAddr = 1; return; }
    }
    if (!nServers) textWrap("Dodaj serwer kolegi przyciskiem niżej, wpisując jego IP.", 22, 108, 46, 0xb0b8a0);
    for (int i = 0; i < nServers && i < 6; i++) {
        int y = 106 + i * 27;
        panel(20, y, 290, 26, 0x323a2a);
        { char t[48]; fitText(servers[i].name, t, sizeof t, 164); text(t, 26, y + 3, 0xffffff); } statusText(&sq[i + 1], 26, y + 14);
        if (uiBtn(in, "Dołącz", 196, y + 4, 64, 18, 0x3a7a34, sq[i + 1].state != 4)) { joinAddr(servers[i].ip); return; }
        if (uiBtn(in, "X", 266, y + 4, 38, 18, 0x7a3a30, 1)) { for (int k = i; k < nServers - 1; k++) servers[k] = servers[k + 1]; nServers--; saveServers(); return; }
    }
    if (uiBtn(in, "+ Dodaj serwer", 20, 270, 140, 22, 0x3a5a7a, nServers < 6)) { srvName[0] = 0; srvIp[0] = 0; srvField = 0; mode = MODE_ADDSERVER; }
    if (uiBtn(in, "Szybkie połączenie", 166, 270, 144, 22, 0x4a4a5a, 1)) { netError[0] = 0; mode = MODE_MPIP; }
    /* ---- steam friends ---- */
    panel(324, 54, 302, 244, 0x1e2430);
    text("Znajomi ze Steam", 332, 59, 0x90c0ff);
    friendsT -= 1.0f / 60; if (friendsT <= 0) { friendsT = 3; steam_list_friends(); }
    if (!steamOk) textWrap("Steam jest niedostępny. Dodaj grę do Steam jako grę spoza Steam i uruchom ją przez Steam, żeby widzieć znajomych.", 332, 80, 46, 0xc0b0a0);
    else if (!steamFriendCount) textC("Nikt z twoich znajomych nie jest online.", 475, 90, 1, 0xa0a8b8);
    for (int i = 0; i < steamFriendCount && i < 7; i++) {
        int y = 74 + i * 26, pl = steamFriendState[i] == 2;
        panel(330, y, 290, 24, pl ? 0x2a3a50 : 0x262a32);
        text(steamFriendName[i], 336, y + 2, 0xffffff);
        textS(pl ? (steamFriendLobby[i] ? "gra w Deepwild - można dołączyć" : "w grze (Spacewar)") : "online", 336, y + 13, 1, pl ? 0x90ff90 : 0x9aa0b0);
        if (pl && steamFriendLobby[i] && uiBtn(in, "Dołącz", 548, y + 3, 66, 18, 0x3a7a34, 1)) { netError[0] = 0; steam_join_lobby(steamFriendLobby[i]); mode = MODE_NETWAIT; netConnecting = 1; return; }
    }
    if (uiBtn(in, "Otwarte gry na Steam", 330, 270, 160, 22, 0x3a4a6a, steamOk)) { netError[0] = 0; steam_request_lobbies(); mode = MODE_MPLIST; }
    if (uiBtn(in, "Odśwież", 496, 270, 124, 22, 0x4a4a5a, steamOk)) friendsT = 0;
    /* ---- bottom ---- */
    if (btn(in, "Hostuj swój świat", SW / 2 - 160, 306, 150)) { netError[0] = 0; worldHost = 1; worldSel = -1; scanWorlds(); mode = MODE_SPLIST; }
    if (btn(in, "Wygląd postaci", SW / 2, 306, 150)) { skinPrev = MODE_MP; mode = MODE_SKIN; }
    if (btn(in, "Wróć", SW / 2 + 160, 306, 150) || in->pressed[K_ESC]) mode = MODE_TITLE;
    textC("Bez Steam przez internet: otwarty port 27015 albo VPN (np. Radmin).", SW / 2, 340, 1, 0x8a9a80);
}
static void drawAddServer(Input *in) {
    drawTitleBg();
    textC("DODAJ SERWER", SW / 2, 30, 2, 0x9ae06a);
    if (in->pressed[K_TAB]) srvField ^= 1;
    text("Nazwa (np. Serwer Kuby):", 170, 76, 0xffe080);
    text("Adres IP (np. 192.168.1.15 albo 26.x.x.x z Radmina):", 170, 130, 0xffe080);
    for (int f = 0; f < 2; f++) {
        int y = f ? 144 : 90;
        int hov = in->mx >= 170 && in->mx < 470 && in->my >= y && in->my < y + 24;
        if (hov && in->lmbp) srvField = f;
        panel(170, y, 300, 24, srvField == f ? 0x202838 : 0x101010);
        char *buf = f ? srvIp : srvName;
        char b[96]; snprintf(b, sizeof b, "%s%s", buf, srvField == f && ((int)(gtime * 2) & 1) ? "_" : ""); text(b, 178, y + 7, 0xffffff);
    }
    if (srvField == 0) textEdit(in, srvName, sizeof srvName, 0); else textEdit(in, srvIp, sizeof srvIp, 1);
    if (in->pressed[K_ENTER] && srvField == 0) srvField = 1;
    else if (uiBtn(in, "Zapisz", 170, 190, 146, 26, 0x3a7a34, srvIp[0] != 0) || (in->pressed[K_ENTER] && srvIp[0])) {
        if (nServers < 10) { snprintf(servers[nServers].name, 32, "%s", srvName[0] ? srvName : srvIp); snprintf(servers[nServers].ip, 64, "%s", srvIp); nServers++; saveServers(); }
        mode = MODE_MP; return;
    }
    if (uiBtn(in, "Anuluj", 324, 190, 146, 26, 0x5a5040, 1) || in->pressed[K_ESC]) mode = MODE_MP;
    textC("Tab - przełącz pole", SW / 2, 230, 1, 0x9aa088);
}

/* ---------------- hosting settings (in-game server) ---------------- */
static int hsField = 0;
static void drawHostSettings(Input *in) {
    drawTitleBg();
    textC("USTAWIENIA SERWERA", SW / 2, 12, 2, 0x9ae06a);
    text("Nazwa serwera:", 120, 46, 0xffe080);
    int hov = in->mx >= 120 && in->mx < 420 && in->my >= 58 && in->my < 80; if (hov && in->lmbp) hsField = 0;
    panel(120, 58, 300, 22, hsField == 0 ? 0x202838 : 0x101010);
    char b[96]; snprintf(b, sizeof b, "%s%s", srvCfg.name, hsField == 0 && ((int)(gtime * 2) & 1) ? "_" : ""); text(b, 126, 64, 0xffffff);
    text("Wiadomość powitalna:", 120, 86, 0xffe080);
    hov = in->mx >= 120 && in->mx < 520 && in->my >= 98 && in->my < 120; if (hov && in->lmbp) hsField = 1;
    panel(120, 98, 400, 22, hsField == 1 ? 0x202838 : 0x101010);
    snprintf(b, sizeof b, "%s%s", srvCfg.motd, hsField == 1 && ((int)(gtime * 2) & 1) ? "_" : ""); text(b, 126, 104, 0xffffff);
    if (hsField == 0) textEdit(in, srvCfg.name, sizeof srvCfg.name, 0); else textEdit(in, srvCfg.motd, sizeof srvCfg.motd, 0);
    struct { const char *n; int *v; } opt[] = {
        {"PvP - gracze mogą się atakować", &srvCfg.pvp}, {"Znaczniki graczy na mapie i minimapie", &srvCfg.mapMarkers},
        {"Strzałki do graczy, którzy są daleko", &srvCfg.farPlayers}, {"Zachowaj ekwipunek po śmierci (bez grobów)", &srvCfg.keepInv},
        {"Potwory się pojawiają", &srvCfg.mobs}, {"Wojna frakcji: Czerwoni kontra Niebiescy", &srvCfg.factions}};
    for (int k = 0; k < 6; k++) {
        int y = 128 + k * 24;
        text(opt[k].n, 120, y + 5, 0xe0e0d0);
        if (uiBtn(in, *opt[k].v ? "TAK (true)" : "NIE (false)", 420, y, 100, 22, *opt[k].v ? 0x3a7a34 : 0x6a3a30, 1)) *opt[k].v ^= 1;
    }
    int y = 128 + 6 * 24;
    snprintf(b, sizeof b, "Maks. graczy: %d", srvCfg.maxPlayers); text(b, 120, y + 5, 0xe0e0d0);
    if (uiBtn(in, "-", 420, y, 46, 22, 0x4a4a5a, srvCfg.maxPlayers > 2)) srvCfg.maxPlayers--;
    if (uiBtn(in, "+", 474, y, 46, 22, 0x4a4a5a, srvCfg.maxPlayers < MAXP)) srvCfg.maxPlayers++;
    if (uiBtn(in, "URUCHOM SERWER", 120, 300, 200, 28, 0x3a8a3a, srvCfg.name[0] != 0)) {
        saveSrvCfg(); int k = hostPendingSlot; worldHost = 1; playWorld(k); return;
    }
    if (uiBtn(in, "Wróć", 330, 300, 100, 28, 0x5a5040, 1) || in->pressed[K_ESC]) { hostPendingSlot = -1; mode = MODE_SPLIST; }
    textC("Ustawienia zapisują się w pliku serwer_ustawienia.txt.", SW / 2, 340, 1, 0x8a9a80);
}
