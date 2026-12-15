/* ================= 5.9 UI: achievements & statistics screen, cinematic main menu ================= */

/* ---------------- achievements & statistics (Esc -> Osiągnięcia) ---------------- */
static const int ACHICON[] = {
    I_WOOD, I_PICK2, I_COOKED, I_TORCH, I_TREASUREMAP, I_MAP, I_LANTERN, I_RUBY, I_AMETHYST, I_ENCHTABLE,
    I_SWORD4, I_BANNER, I_EMERALD, I_COCONUT, I_SADDLE, I_ICECORE, I_KINGSWORD, I_QUEENEYE, I_DRAGONSCALE, I_POT_STR,
    I_ARMOR3, I_CROWN, I_ICE, I_SWORD3, I_PICK4, I_GOLD, I_POT_HEAL, I_SPEAR, I_WHEAT, I_BOAT,
    I_STARSWORD, I_DRAGONSWORD, I_TOWER, I_WALLS, I_BREAD, I_CAKE, I_SIGN, I_BELL, I_BED, I_ACC_WINGS,
    I_CHEST, I_DIAMOND, I_CLOCK, I_STARMETAL,
};
static int achTab, achScroll;
static void textFit(const char *t, int x, int y, int maxw, uint32_t c) {
    if (textLen(t) <= maxw) { text(t, x, y, c); return; }
    char b[96]; int n = (int)strlen(t); if (n > 90) n = 90;
    while (n > 0) { memcpy(b, t, n); b[n] = 0; while (n > 0 && ((unsigned char)b[n - 1] & 0xC0) == 0x80) b[--n] = 0;   /* keep UTF-8 whole */
        if (n > 0 && ((unsigned char)b[n - 1] & 0xC0) == 0xC0) b[--n] = 0;
        strcat(b, ".."); if (textLen(b) <= maxw) break; n--; }
    text(b, x, y, c);
}
static void fancyPanel(int x, int y, int w, int h) {
    for (int j = 0; j < h; j++) rect(x, y + j, w, 1, mixc(0x241f18, 0x14110c, j * 255 / (h ? h : 1)));
    rectO(x, y, w, h, 0x8a6a30); rectO(x + 1, y + 1, w - 2, h - 2, 0x3a2e1a);
    for (int k = 0; k < 4; k++) { int cx = k & 1 ? x + w - 4 : x, cy = k & 2 ? y + h - 4 : y; rect(cx, cy, 4, 4, 0xd0a040); }
}
static int tabBtn(Input *in, const char *t, int x, int y, int w, int sel) {
    int hov = in->mx >= x && in->mx < x + w && in->my >= y && in->my < y + 16;
    rect(x, y, w, 16, sel ? 0x5a4422 : hov ? 0x3a3020 : 0x2a241a); rectO(x, y, w, 16, sel ? 0xe0b050 : 0x5a4a30);
    if (sel) rect(x + 2, y + 14, w - 4, 1, 0xffd060);
    textC(t, x + w / 2, y + 4, 1, sel ? 0xffe080 : 0xc8b898);
    if (hov && in->lmbp && !sel) { sfx_play(SFX_CLICK, 0.7f, 1.2f); return 1; }
    return 0;
}
static void drawAchScreen(Input *in) {
    rectA(0, 0, SW, SH, 0, 165);
    int X = 36, Y = 12, W = SW - 72, H = SH - 24;
    fancyPanel(X, Y, W, H);
    textC("OSIĄGNIĘCIA I STATYSTYKI", SW / 2 + 1, Y + 9, 2, 0x201408);
    textC("OSIĄGNIĘCIA I STATYSTYKI", SW / 2, Y + 8, 2, 0xffd870);
    if (tabBtn(in, "Osiągnięcia", SW / 2 - 124, Y + 30, 120, achTab == 0)) achTab = 0;
    if (tabBtn(in, "Statystyki", SW / 2 + 4, Y + 30, 120, achTab == 1)) achTab = 1;
    char b[96];
    if (achTab == 0) {
        int have = achCount();
        snprintf(b, sizeof b, "Zdobyte: %d / %d", have, NACH); text(b, X + 16, Y + 54, 0xffe8a0);
        int bx = X + 130, bw = W - 200, f = bw * have / NACH;
        rect(bx, Y + 54, bw, 8, 0x0c0a08); rectO(bx - 1, Y + 53, bw + 2, 10, 0x6a5430);
        for (int i = 0; i < f; i++) rect(bx + i, Y + 55, 1, 6, mixc(0x3a9a30, 0xd0f060, i * 255 / (bw ? bw : 1)));
        if (f > 2) { int sx = bx + (int)fmodf(gtime * 60, (float)f); rectA(sx, Y + 55, 3, 6, 0xffffff, 120); }
        snprintf(b, sizeof b, "%d%%", have * 100 / NACH); textR(b, X + W - 16, Y + 54, 0xffe8a0);
        const int COLS = 3, CW = 180, CH = 32, GAP = 4, ROWS = 6;
        int rowsTotal = (NACH + COLS - 1) / COLS, maxScroll = rowsTotal - ROWS; if (maxScroll < 0) maxScroll = 0;
        if (in->wheel) { achScroll -= in->wheel; }
        if (achScroll < 0) achScroll = 0; if (achScroll > maxScroll) achScroll = maxScroll;
        int gx = X + 14, gy = Y + 70, hovI = -1;
        for (int r = 0; r < ROWS; r++) for (int c = 0; c < COLS; c++) {
            int i = (r + achScroll) * COLS + c; if (i >= NACH) continue;
            int x = gx + c * (CW + GAP), y = gy + r * (CH + GAP), has = achHas(i);
            int hov = in->mx >= x && in->mx < x + CW && in->my >= y && in->my < y + CH; if (hov) hovI = i;
            rect(x, y, CW, CH, has ? (hov ? 0x34482a : 0x2a3a22) : (hov ? 0x2c2a26 : 0x201e1a));
            rectO(x, y, CW, CH, has ? 0x7ab04a : 0x3e3a32);
            rect(x + 3, y + 3, 26, 26, has ? 0x1a2414 : 0x141310); rectO(x + 3, y + 3, 26, 26, has ? 0xc0a040 : 0x3a3630);
            if (i < (int)(sizeof ACHICON / sizeof ACHICON[0])) itemIcon(ACHICON[i], x + 8, y + 8, 1);
            if (!has) { rectA(x + 4, y + 4, 24, 24, 0x101010, 170); rect(x + 13, y + 15, 6, 5, 0x8a8478); rectO(x + 14, y + 11, 4, 5, 0x8a8478); }
            textFit(ACH[i].name, x + 34, y + 6, CW - 38, has ? 0xffffff : 0x9a9488);
            textFit(ACH[i].desc, x + 34, y + 18, CW - 38, has ? 0xa8d090 : 0x7e7a70);
            if (hov && textLen(ACH[i].desc) > CW - 38) hovI = i; else if (hov) hovI = -1;
            if (has && gfxLevel >= 2) {   /* a shine that travels over unlocked cards now and then */
                float ph = fmodf(gtime * 0.5f + i * 0.37f, 3.0f);
                if (ph < 1) { int sx = x + (int)(ph * (CW + 40)) - 20; for (int k = 0; k < 6; k++) for (int yy = 0; yy < CH - 2; yy++) { int xx = sx + k - yy / 3; if (xx > x && xx < x + CW - 1) { int o = (y + 1 + yy) * SW + xx; if ((unsigned)(y + 1 + yy) < SH) FB[o] = mixc(FB[o], 0xffffff, 40); } } }
            }
        }
        if (maxScroll > 0) {   /* scroll bar */
            int sx = X + W - 10, sy = gy, sh = ROWS * (CH + GAP) - GAP;
            rect(sx, sy, 4, sh, 0x141210);
            int th = sh * ROWS / rowsTotal, ty = sy + (sh - th) * achScroll / maxScroll;
            rect(sx, ty, 4, th, 0xc0a050);
            if (in->lmb && in->mx >= sx - 4 && in->mx < sx + 8 && in->my >= sy && in->my < sy + sh) achScroll = (in->my - sy) * (maxScroll + 1) / sh;
            text("Kółko myszy - przewijanie", X + 16, Y + H - 22, 0x8a8070);
        }
        if (hovI >= 0) { int w = textLen(ACH[hovI].desc) + 12, x = in->mx + 10; if (x + w > SW) x = SW - w - 2; rect(x, in->my + 12, w, 16, 0x0c0a08); rectO(x, in->my + 12, w, 16, 0xc0a050); text(ACH[hovI].desc, x + 6, in->my + 16, 0xffe8a0); }
    } else {
        int bossK = S.stat[ST_B_KING] > S.stat[ST_BOSS] ? S.stat[ST_B_KING] : S.stat[ST_BOSS];
        int hrs = (int)(S.playTime / 3600), mins = (int)(S.playTime / 60) % 60;
        struct { int ic; const char *n; int v; } st[] = {
            {I_CLOCK, "Dni przetrwane", S.day}, {I_SWORD3, "Pokonani wrogowie", S.stat[ST_KILLS]}, {I_STARSWORD, "Elitarne potwory", S.stat[ST_ELITES]},
            {I_BONE, "Śmierci", S.stat[ST_DEATHS]}, {I_PICK3, "Wykopane skały i rudy", S.stat[ST_MINED]}, {I_WOOD, "Zebrane drewno", S.stat[ST_WOOD]},
            {I_WORKBENCH, "Wytworzone przedmioty", S.stat[ST_CRAFTS]}, {I_ACC_WINGS, "Przebyty dystans", S.stat[ST_DIST]}, {I_BOAT, "Przepłynięte kratki", S.stat[ST_SAIL]},
            {I_LANTERN, "Wejścia do jaskiń", S.stat[ST_CAVES]}, {I_RUBY, "Wykopane rubiny", S.stat[ST_RUBY]}, {I_AMETHYST, "Wykopane ametysty", S.stat[ST_AMETHYST]},
            {I_ENCHTABLE, "Zaklęte przedmioty", S.stat[ST_ENCHANTS]}, {I_SWORD4, "Ulepszenia u kowala", S.stat[ST_UPGRADES]}, {I_EMERALD, "Zadania mieszkańców", S.stat[ST_VQUESTS]},
            {I_SIGN, "Dostarczone wieści", S.stat[ST_DELIVER]}, {I_BANNER, "Obronione wioski", S.stat[ST_RAIDS]}, {I_TOWER, "Odparte najazdy na bazę", S.stat[ST_BRAIDS]},
            {I_CAKE, "Najlepsza reputacja", S.stat[ST_REPMAX]}, {I_BELL, "Mieszkańcy osady", colonyCount()}, {I_CHEST, "Odkryte budowle", S.stat[ST_STRUCTS]},
            {I_EMERALD, "Zdobyte szmaragdy", S.stat[ST_EMERALD]}, {I_POT_HEAL, "Wypite mikstury", S.stat[ST_POTIONS]}, {I_WHEAT, "Zebrane plony", S.stat[ST_CROPS]},
            {I_FISH, "Złowione ryby", S.stat[ST_FISH]}, {I_SADDLE, "Jazdy konne", S.stat[ST_RIDES]}, {I_SPEAR, "Zwycięstwa PvP", S.stat[ST_PVPKILLS]},
            {I_ICECORE, "Lodowy Golem", S.stat[ST_B_ICE]}, {I_KINGSWORD, "Król Zombie", bossK}, {I_QUEENEYE, "Królowa Pająków", S.stat[ST_B_QUEEN]},
            {I_DRAGONSCALE, "Smok", S.stat[ST_B_DRAGON]}, {I_CROWN, "Poziom postaci", S.level}, {I_CLOCK, "Czas gry (min)", hrs * 60 + mins},
        };
        int n = (int)(sizeof st / sizeof st[0]), per = (n + 2) / 3;
        for (int i = 0; i < n; i++) {
            int col = i / per, row = i % per, x = X + 14 + col * 186, y = Y + 54 + row * 22;
            rect(x, y, 180, 21, (row & 1) ? 0x1e1b16 : 0x24201a);
            itemIcon(st[i].ic, x + 3, y + 3, 1);
            textFit(st[i].n, x + 24, y + 7, 120, 0xd0c4a8);
            snprintf(b, sizeof b, "%d", st[i].v); textR(b, x + 174, y + 7, 0xffffff);
        }
    }
    if (btn(in, "Wróć", SW / 2, Y + H - 16, 120)) mode = MODE_PAUSE;
}

/* ---------------- cinematic main menu ---------------- */
/* Four scenes loop behind the menu: a village at golden hour, a dive through a cave entrance into the depths,
   a rise into the sea at dusk, a blizzard into the snowy taiga - then back to the village. */
#define TC_SCENE 11.0f
enum { TC_VILLAGE, TC_CAVE, TC_SEA, TC_SNOW, TC_N };
typedef struct { float x0, y0, x1, y1, time; } TcShot;
static TcShot tcShot[TC_N];
static int tcReady, tcWorldDirty;
static float tcEx, tcEy;   /* cave entrance used for the dive */
static uint8_t *tcVig;
static const char *TCNAME[TC_N] = {"Kraina lasów", "Głębiny jaskiń", "Morze o zmierzchu", "Mroźna tajga"};
static int tcFindGround(int g, int cx, int cy, int R, int *ox, int *oy, int cave) {
    float bd = 1e9f; int found = 0;
    for (int y = cy - R; y < cy + R; y += 3) for (int x = cx - R; x < cx + R; x += 3) {
        int yy = cave ? y + CAVE0 : y; if (!inW(x, yy) || x < 2 * RS + 24 || x > 3 * RS - 24 || y < 2 * RS + 24 || y > 3 * RS - 24) continue;
        if (S.ground[yy][x] != g) continue;
        int n = 0; for (int j = -3; j <= 3; j += 3) for (int i = -3; i <= 3; i += 3) n += inW(x + i, yy + j) && S.ground[yy + j][x + i] == g;
        if (n < 7) continue;
        float d = hypotf(x - cx, y - cy); if (d < bd) { bd = d; *ox = x; *oy = y; found = 1; }
    }
    return found;
}
static void tcSetup(void) {
    if (tcWorldDirty) {   /* back from a game: build the menu world again so the scenes are always the same */
        tcWorldDirty = 0; for (int i = 0; i < MAXMOB; i++) S.mob[i].type = 0;
        S.rng = 0xC0FFEE; genWorld(4242);
    }
    int cx = WW / 2, cy = SURF / 2, vx = cx, vy = cy;
    float bd = 1e9f;
    for (int k = 0; k < S.nst; k++) if (S.st[k].type == SR_VILLAGE && S.st[k].y < SURF) { float d = hypotf(S.st[k].x - cx, S.st[k].y - cy); if (d < bd && d < 180) { bd = d; vx = S.st[k].x; vy = S.st[k].y; } }
    /* nearest entrance to the village */
    int ex = vx + 20, ey = vy; bd = 1e9f;
    for (int y = 2 * RS + 10; y < 3 * RS - 10; y++) for (int x = 2 * RS + 10; x < 3 * RS - 10; x++) {
        int o = S.obj[y][x]; if (o != O_BOULDER && o != O_CAVEDOWN) continue;
        float d = hypotf(x - vx, y - vy); if (d < bd) { bd = d; ex = x; ey = y; }
    }
    if (S.obj[ey][ex] == O_BOULDER) S.obj[ey][ex] = O_CAVEDOWN;   /* the menu shows the open hole */
    tcEx = ex + 0.5f; tcEy = ey + 0.5f;
    tcShot[TC_VILLAGE] = (TcShot){vx - 14.f, vy + 6.f, (vx + ex) * 0.5f, (vy + ey) * 0.5f, 0.58f};
    /* cave: from the ladder towards lava or the open depths */
    /* the most spectacular spot of the caves near the entrance: open space, lava, crystals */
    int lx = ex, ly = ey; int best = -1;
    for (int y = ey - 70; y <= ey + 70; y += 6) for (int x = ex - 90; x <= ex + 90; x += 6) {
        if (x < 2 * RS + 25 || x > 3 * RS - 25 || y < 2 * RS + 15 || y > 3 * RS - 15) continue;
        int sc = 0;
        for (int j = -10; j <= 10; j += 2) for (int i = -18; i <= 18; i += 2) {
            int yy = CAVE0 + y + j, xx = x + i, o = S.obj[yy][xx], g = S.ground[yy][xx];
            if (o != O_CAVEROCK) sc += 2; if (g == G_LAVA) sc += 9; if (g == G_CAVEMOSS) sc += 2; if (o == O_AMETHYST || o == O_RUBY || o == O_TORCH) sc += 12;
        }
        if (sc > best) { best = sc; lx = x; ly = y; }
    }
    tcShot[TC_CAVE] = (TcShot){lx - 12.f, CAVE0 + ly + 2.f, lx + 12.f, CAVE0 + ly - 2.f, 0.4f};
    /* sea: a ship if there is one, else open water */
    int sx = cx + 120, sy = cy; int ship = 0; bd = 1e9f;
    for (int k = 0; k < S.nst; k++) if ((S.st[k].type == SR_SHIP || S.st[k].type == SR_WRECK) && S.st[k].x >= 2 * RS && S.st[k].x < 3 * RS && S.st[k].y >= 2 * RS && S.st[k].y < 3 * RS) {
        float d = hypotf(S.st[k].x - cx, S.st[k].y - cy); if (d < bd) { bd = d; sx = S.st[k].x; sy = S.st[k].y; ship = 1; } }
    if (!ship) tcFindGround(G_DEEP, cx, cy, 190, &sx, &sy, 0) || tcFindGround(G_WATER, cx, cy, 190, &sx, &sy, 0);
    tcShot[TC_SEA] = (TcShot){sx - 16.f, sy + 4.f, sx + 10.f, sy - 3.f, 0.665f};
    int nx = cx - 100, ny = cy - 60;
    if (!tcFindGround(G_SNOW, cx, cy, 190, &nx, &ny, 0)) tcFindGround(G_FOREST, cx, cy, 190, &nx, &ny, 0);
    tcShot[TC_SNOW] = (TcShot){nx + 0.f, ny + 10.f, nx + 16.f, ny - 6.f, 0.33f};
    if (!tcVig) {
        tcVig = malloc(SW * SH);
        for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) {
            float u = (x - SW / 2) / (float)(SW / 2), v = (y - SH / 2) / (float)(SH / 2), d = u * u * 0.7f + v * v;
            float a = d < 0.45f ? 0 : (d - 0.45f) / 0.9f; if (a > 1) a = 1;
            tcVig[y * SW + x] = (uint8_t)(a * a * 200);
        }
    }
    tcReady = 1;
}
static float ease(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }
static void tcIris(int cx, int cy, float r) {   /* black everywhere outside a circle */
    float r2 = r * r, ro = (r + 6) * (r + 6);
    for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) {
        float d2 = (float)(x - cx) * (x - cx) + (float)(y - cy) * (y - cy);
        if (d2 <= r2) continue;
        uint32_t *p = &FB[y * SW + x];
        *p = d2 >= ro ? 0 : mixc(*p, 0, (int)(255 * (d2 - r2) / (ro - r2)));
    }
}
static void tcFill(uint32_t c, int a) { if (a <= 0) return; if (a > 255) a = 255; for (int i = 0; i < SW * SH; i++) FB[i] = mixc(FB[i], c, a); }
static void tcParticles(int scene, float t, float amount) {
    for (int k = 0; k < 90; k++) {
        uint32_t h = hash2(k, scene, 4711);
        float fx = (h & 1023) / 1023.f, fy = ((h >> 10) & 1023) / 1023.f, sp = 0.4f + ((h >> 20) & 255) / 255.f;
        int x, y; uint32_t c; int a = (int)(200 * amount);
        if (scene == TC_SNOW) {   /* snowflakes in three depths */
            float depth = (k % 3 + 1) / 3.f;
            x = (int)(fmodf(fx * SW + t * 18 * depth + sinf(t * 1.3f + k) * 8 * depth, SW)); y = (int)fmodf(fy * SH + t * 40 * depth * sp, SH);
            c = 0xffffff; a = (int)(a * (0.5f + depth * 0.5f));
            if (depth > 0.9f) { rectA(x, y, 2, 2, c, a); continue; }
        } else if (scene == TC_CAVE) {   /* rising embers */
            x = (int)fmodf(fx * SW + sinf(t * 0.8f + k) * 10, SW); y = SH - 1 - (int)fmodf(fy * SH + t * 22 * sp, SH);
            c = (k & 1) ? 0xff9030 : 0xffd060; a = (int)(a * (0.5f + 0.5f * sinf(t * 6 + k)));
        } else if (scene == TC_SEA) {    /* fireflies and sparkles */
            x = (int)(fx * SW + sinf(t * 0.7f + k * 1.3f) * 14); y = (int)(fy * SH + cosf(t * 0.6f + k) * 10);
            c = (k & 3) ? 0xd0ff80 : 0xffffff; a = (int)(a * (0.5f + 0.5f * sinf(t * 3 + k * 2.1f)));
        } else {                         /* pollen and leaves drifting in the wind */
            x = (int)fmodf(fx * SW + t * 14 * sp, SW); y = (int)(fy * SH + sinf(t * 1.1f + k) * 8);
            c = (k % 3 == 0) ? 0x9ad050 : 0xfff0a0;
        }
        if (a > 0) px(x, y, mixc(FB[(y < 0 ? 0 : y >= SH ? SH - 1 : y) * SW + (x < 0 ? 0 : x >= SW ? SW - 1 : x)], c, a > 255 ? 255 : a));
    }
}
static void titleCinematic(void) {
    if (!tcReady || tcWorldDirty) tcSetup();
    float T = fmodf(gtime, TC_SCENE * TC_N);
    int sc = (int)(T / TC_SCENE); float t = T - sc * TC_SCENE, u = t / TC_SCENE;
    TcShot *s = &tcShot[sc];
    float cx = s->x0 + (s->x1 - s->x0) * ease(u), cy = s->y0 + (s->y1 - s->y0) * ease(u);
    /* village: the camera glides to the cave entrance before the dive */
    if (sc == TC_VILLAGE && t > TC_SCENE - 3.2f) { float k = ease((t - (TC_SCENE - 3.2f)) / 2.0f); cx += (tcEx - cx) * k; cy += (tcEy - cy) * k; }
    /* cave: ends at the way up (the ladder above the entrance) */
    S.px = cx; S.py = cy; S.time = s->time; S.rain = 0; S.storm = 0;
    drawWorld();
    if (sc == TC_SEA) applyLighting();
    if (sc == TC_CAVE) {   /* torch-lit look: cool darkness with warm light in the middle */
        for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) {
            float dx = (x - SW / 2) / 260.f, dy = (y - SH / 2) / 170.f, d = dx * dx + dy * dy; int a = (int)(70 + d * 140); if (a > 215) a = 215;
            uint32_t *p = &FB[y * SW + x]; *p = mixc(*p, 0x06080e, a); if (d < 0.5f) *p = mixc(*p, 0xffa040, (int)((0.5f - d) * 50));
        }
    }
    /* colour grading per scene */
    if (sc == TC_VILLAGE) tcFill(0xffb050, 34); else if (sc == TC_SNOW) tcFill(0xd0e8ff, 40); else if (sc == TC_SEA) tcFill(0x402060, 30);
    tcParticles(sc, gtime, 1);
    /* vignette */
    for (int i = 0; i < SW * SH; i++) if (tcVig[i]) FB[i] = mixc(FB[i], 0x040604, tcVig[i]);
    /* transitions */
    int hx = (int)(tcEx * TS - camx), hy = (int)(tcEy * TS - camy);
    if (sc == TC_VILLAGE && t > TC_SCENE - 1.2f) tcIris(hx, hy, 420 * (1 - ease((t - (TC_SCENE - 1.2f)) / 1.2f)));      /* dive into the hole */
    if (sc == TC_CAVE && t < 1.2f) {
        tcIris(SW / 2, SH / 2, 420 * ease(t / 1.2f));
        for (int k = 0; k < 40; k++) { uint32_t h = hash2(k, 3, 99); int x = (int)(h % SW), y = (int)fmodf((h >> 9) % SH + t * 160, SH); rectA(x, y, 1, 3, 0xc0a080, (int)(160 * (1 - t / 1.2f))); }
    }
    if (sc == TC_CAVE && t > TC_SCENE - 1.0f) tcFill(0xffffff, (int)(255 * ease((t - (TC_SCENE - 1.0f)) / 1.0f)));       /* climb into the light */
    if (sc == TC_SEA && t < 1.3f) tcFill(0xffffff, (int)(255 * (1 - ease(t / 1.3f))));
    if (sc == TC_SEA && t > TC_SCENE - 1.4f) { float k = ease((t - (TC_SCENE - 1.4f)) / 1.4f); tcParticles(TC_SNOW, gtime, k * 3); tcFill(0xf0f6ff, (int)(240 * k)); }   /* blizzard */
    if (sc == TC_SNOW && t < 1.4f) { float k = 1 - ease(t / 1.4f); tcFill(0xf0f6ff, (int)(240 * k)); }
    if (sc == TC_SNOW && t > TC_SCENE - 1.0f) tcFill(0, (int)(255 * ease((t - (TC_SCENE - 1.0f)) / 1.0f)));
    if (sc == TC_VILLAGE && t < 1.0f) tcFill(0, (int)(255 * (1 - ease(t / 1.0f))));
    /* scene caption, bottom left */
    float ca = t < 1.5f ? 0 : t < 2.5f ? t - 1.5f : t < TC_SCENE - 2.5f ? 1 : (TC_SCENE - 1.5f - t); ca = clampf(ca, 0, 1);
    if (ca > 0) { int a = (int)(ca * 255); rectA(10, SH - 40, textLen(TCNAME[sc]) * 2 + 16, 1, 0xffe080, a / 2);
        int w = textLen(TCNAME[sc]) * 2; (void)w; char b[48]; snprintf(b, sizeof b, "%s", TCNAME[sc]);
        textS(b, 14, SH - 36, 2, mixc(0x101010, 0xfff0c0, a)); }
}

/* ---------------- 6.0: player list (hold Tab in multiplayer) ---------------- */
static void drawPlayerList(void) {
    int ids[MAXP], n = 0;
    for (int i = 0; i < MAXP; i++) if (NP[i].active || i == myId) { if (i == 0 && netMode == NM_CLIENT && !NP[0].active) continue; if (i == 0 && netHostDedicated) continue; ids[n++] = i; }
    int W = 300, H = 46 + n * 20, x = SW / 2 - W / 2, y = 40;
    rectA(x, y, W, H, 0x0c0a08, 215); rectO(x, y, W, H, 0x8a6a30);
    char b[64]; snprintf(b, sizeof b, "Gracze  %d/%d", n, netCfg.maxPlayers > 0 ? netCfg.maxPlayers : MAXP);
    textC(b, SW / 2, y + 6, 1, 0xffd870);
    text("Gracz", x + 12, y + 22, 0x9a9080); textR("Poziom", x + 200, y + 22, 0x9a9080); textR("Ping", x + W - 12, y + 22, 0x9a9080);
    rect(x + 8, y + 33, W - 16, 1, 0x4a3a24);
    for (int k = 0; k < n; k++) {
        int i = ids[k], yy = y + 40 + k * 20, me = i == myId;
        if (me) rectA(x + 6, yy - 3, W - 12, 18, 0xffe080, 25);
        rect(x + 12, yy + 2, 8, 8, PCOL[i]);
        const char *nm = me ? myName : NP[i].name;
        snprintf(b, sizeof b, "%s%s", nm, i == 0 && !netHostDedicated ? "  (gospodarz)" : "");
        text(b, x + 26, yy + 2, me ? 0xffffff : 0xd8d0c0);
        int lv = me ? S.level : NP[i].level; snprintf(b, sizeof b, "%d", lv < 1 ? 1 : lv); textR(b, x + 200, yy + 2, 0xc0e0ff);
        int hp = me ? (int)(S.hp * 100 / maxHp()) : NP[i].hp; rect(x + 206, yy + 4, 30, 4, 0x200808); rect(x + 206, yy + 4, (int)(30 * clampf(hp / 100.f, 0, 1)), 4, hp > 0 ? 0x50d050 : 0x606060);
        int hostRow = i == 0 && !netHostDedicated, pg = hostRow ? 0 : me ? myPing : NP[i].ping;
        if (hostRow) snprintf(b, sizeof b, "-"); else snprintf(b, sizeof b, "%d ms", pg);
        uint32_t pc = hostRow ? 0xa0a0a0 : pg < 80 ? 0x70e070 : pg < 200 ? 0xe0d060 : 0xff7060;
        textR(b, x + W - 12, yy + 2, pc);
        for (int s = 0; s < 4; s++) { int on = pg < 60 ? 4 : pg < 120 ? 3 : pg < 250 ? 2 : 1; rect(x + W - 70 + s * 4, yy + 9 - s * 2, 3, 2 + s * 2, hostRow || s < on ? pc : 0x303030); }
    }
}
