/* ================= v13 (6.2): keybinds, rotation, furniture + sitting, hardcore, loading screen, death screen,
   big crafting window, weather, seasons, fishing minigame, pets/horse gear, trader stock, the Abyss and its Lord ================= */

/* ---------------- keybinds ---------------- */
enum { KB_UP, KB_DOWN, KB_LEFT, KB_RIGHT, KB_RUN, KB_DODGE, KB_INV, KB_CRAFT, KB_CHAR, KB_MAP, KB_DROP, KB_TOILET, KB_DISMOUNT, KB_CHAT, KB_MINIMAP, KB_MUTE, KB_LIST, KB_ROTATE, NKB };
static const char *KBNAME[NKB] = {"Ruch w górę", "Ruch w dół", "Ruch w lewo", "Ruch w prawo", "Bieg", "Unik", "Plecak", "Crafting", "Postać i umiejętności", "Mapa",
                                  "Upuść przedmiot", "Toaleta", "Zsiądź z konia", "Czat", "Minimapa", "Wycisz muzykę", "Lista graczy", "Obróć przy stawianiu"};
static const int KBDEF[NKB] = {'W', 'S', 'A', 'D', K_SHIFT, ' ', 'E', 'C', 'K', 'M', 'Q', 'G', 'F', 'T', 'J', 'N', 0xC0, 'R'};
static int kbKey[NKB] = {'W', 'S', 'A', 'D', K_SHIFT, ' ', 'E', 'C', 'K', 'M', 'Q', 'G', 'F', 'T', 'J', 'N', 0xC0, 'R'};
static int kbCapture = -1, kbPanel = 0, kbLoaded = 0;
#define KBFILE DIR_SET "/klawisze.txt"
static void kbSave(void) { FILE *f = fopen(KBFILE, "w"); if (!f) return; for (int a = 0; a < NKB; a++) fprintf(f, "%d\n", kbKey[a]); fclose(f); }
static void kbLoad(void) {
    kbLoaded = 1; FILE *f = fopen(KBFILE, "r"); if (!f) return;
    for (int a = 0; a < NKB; a++) { int v; if (fscanf(f, "%d", &v) != 1) break; if (v > 0 && v < 256 && v != K_ESC) kbKey[a] = v; }
    fclose(f);
}
static const char *keyName(int k) {
    static char b[16];
    if (k >= 'A' && k <= 'Z') { b[0] = (char)k; b[1] = 0; return b; }
    if (k >= '0' && k <= '9') { b[0] = (char)k; b[1] = 0; return b; }
    switch (k) {
    case ' ': return "Spacja"; case K_SHIFT: return "Shift"; case 17: return "Ctrl"; case 18: return "Alt"; case K_TAB: return "Tab";
    case 0xC0: return "`"; case K_LEFT: return "Strzałka w lewo"; case K_RIGHT: return "Strzałka w prawo"; case K_UP: return "Strzałka w górę"; case K_DOWN: return "Strzałka w dół";
    case K_ENTER: return "Enter"; case 8: return "Backspace"; case 20: return "Caps Lock"; case 0xBA: return ";"; case 0xBB: return "="; case 0xBC: return ",";
    case 0xBD: return "-"; case 0xBE: return "."; case 0xBF: return "/"; case 0xDB: return "["; case 0xDD: return "]"; case 0xDE: return "'"; case 0xDC: return "\\";
    case 4: return "Środkowy przycisk"; case 5: return "Boczny przycisk 1"; case 6: return "Boczny przycisk 2";
    }
    if (k >= 0x70 && k <= 0x7B) { snprintf(b, sizeof b, "F%d", k - 0x6F); return b; }
    if (k >= 0x60 && k <= 0x69) { snprintf(b, sizeof b, "Num %d", k - 0x60); return b; }
    snprintf(b, sizeof b, "#%d", k); return b;
}
/* remaps the frame's keys: each action reads its default key, so the rest of the game needs no changes */
static void keybindApply(Input *in) {
    if (!kbLoaded) kbLoad();
    if (kbCapture >= 0) {
        if (in->pressed[K_ESC]) kbCapture = -1;
        else for (int k = 1; k < 256; k++) if (in->pressed[k] && k != K_ESC && k != 1 && k != 2) {
            if (k == K_F1 || k == K_F5 || (k >= '1' && k <= '9')) { setMsgC("Tego klawisza nie można przypisać.", 0xff9080); break; }
            kbKey[kbCapture] = k; kbCapture = -1; kbSave(); sfx_play(SFX_CLICK, 0.8f, 1.3f); break;
        }
        memset(in->pressed, 0, sizeof in->pressed); in->ntext = 0;
        return;
    }
    int same = 1; for (int a = 0; a < NKB; a++) if (kbKey[a] != KBDEF[a]) same = 0;
    if (same) return;
    unsigned char d[256], p[256]; memcpy(d, in->down, 256); memcpy(p, in->pressed, 256);
    for (int a = 0; a < NKB; a++) { in->down[KBDEF[a]] = 0; in->pressed[KBDEF[a]] = 0; }
    for (int a = 0; a < NKB; a++) { in->down[KBDEF[a]] |= d[kbKey[a]]; in->pressed[KBDEF[a]] |= p[kbKey[a]]; }
}
static void fancyPanel(int x, int y, int w, int h);
static void drawKeybindPanel(Input *in) {
    rectA(0, 0, SW, SH, 0, 120);
    int X = 60, Y = 14, W = SW - 120, H = SH - 28;
    fancyPanel(X, Y, W, H);
    textC("STEROWANIE", SW / 2, Y + 8, 2, 0xffd870);
    textC("Kliknij akcję i naciśnij nowy klawisz (Esc - anuluj).", SW / 2, Y + 28, 1, 0xc8c0a8);
    for (int a = 0; a < NKB; a++) {
        int col = a / 9, row = a % 9, x = X + 14 + col * 262, y = Y + 44 + row * 25;
        int dup = 0; for (int b = 0; b < NKB; b++) if (b != a && kbKey[b] == kbKey[a]) dup = 1;
        text(KBNAME[a], x, y + 6, dup ? 0xff9080 : 0xe8e0c8);
        char lb[40]; snprintf(lb, sizeof lb, "%s", kbCapture == a ? "Naciśnij klawisz..." : keyName(kbKey[a]));
        if (uiBtn(in, lb, x + 140, y, 108, 20, kbCapture == a ? 0x7a6a2a : kbKey[a] != KBDEF[a] ? 0x3a6a8a : 0x4a4438, 1)) kbCapture = a;
    }
    int any = 0; for (int a = 0; a < NKB; a++) for (int b = a + 1; b < NKB; b++) if (kbKey[a] == kbKey[b]) any = 1;
    if (any) textC("Uwaga: ten sam klawisz jest przypisany do kilku akcji (na czerwono).", SW / 2, Y + H - 50, 1, 0xff9080);
    textC("Strzałki zawsze też chodzą. 1-9, F1, F5 i Esc są stałe.", SW / 2, Y + H - 38, 1, 0x9a9280);
    if (uiBtn(in, "Przywróć domyślne", SW / 2 - 150, Y + H - 26, 140, 20, 0x6a4a30, 1)) { memcpy(kbKey, KBDEF, sizeof kbKey); kbSave(); kbCapture = -1; }
    if (uiBtn(in, "Gotowe", SW / 2 + 10, Y + H - 26, 140, 20, 0x3a7a34, 1) || (in->pressed[K_ESC] && kbCapture < 0)) { kbPanel = 0; kbCapture = -1; in->pressed[K_ESC] = 0; }
}

/* ---------------- rotation (R while holding something to place) ---------------- */
static int placeRot = 0;
static int newFurn(int o) { return o >= O_BENCH && o <= O_CABINET; }
static int rotatable(int o) {
    return o == O_BED || o == O_TABLE || o == O_CHAIR || o == O_SOFA || o == O_NIGHTSTAND || o == O_STAIRS || o == O_BOOKSHELF ||
           o == O_BENCH || o == O_ARMCHAIR || o == O_STOOL || o == O_DESK || o == O_BATH || o == O_TOILET || o == O_PIANO || o == O_CABINET || o == O_MIRROR;
}
static int rotOf(int tx, int ty) { int o = S.obj[ty][tx]; return rotatable(o) ? ((uint16_t)S.ohp[ty][tx] >> 12) & 3 : 0; }
static int heldPlaceObj(void) { Slot *s = selSlot(); if (!s->item) return 0; int pl = IT[s->item].place; return pl > 0 && pl < O_COUNT ? pl : 0; }

/* furniture is drawn into a tiny 16x16 canvas, then copied out with the rotation */
static uint32_t FC[16][16];
static void fcR(int x, int y, int w, int h, uint32_t c) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) if (i >= 0 && i < 16 && j >= 0 && j < 16) FC[j][i] = c | 0xff000000u; }
static void fcP(int x, int y, uint32_t c) { if (x >= 0 && x < 16 && y >= 0 && y < 16) FC[y][x] = c | 0xff000000u; }
static void furnCanvas(int o) {
    memset(FC, 0, sizeof FC);
    const uint32_t W1 = 0xa8743c, W2 = 0x7a4a24, W3 = 0x5c3a1a, WL = 0xc89060;
    switch (o) {
    case O_BENCH:   fcR(1, 6, 14, 4, W1); fcR(1, 6, 14, 1, WL); fcR(1, 9, 14, 1, W2); fcR(2, 10, 2, 4, W3); fcR(12, 10, 2, 4, W3); fcR(1, 3, 14, 2, W2); fcR(2, 5, 1, 1, W3); fcR(13, 5, 1, 1, W3); break;
    case O_ARMCHAIR: fcR(2, 3, 12, 6, 0x8a2a2a); fcR(2, 3, 12, 1, 0xb04040); fcR(1, 6, 3, 7, 0x7a2222); fcR(12, 6, 3, 7, 0x7a2222); fcR(4, 8, 8, 4, 0xa83a3a); fcR(4, 8, 8, 1, 0xc85050);
                     fcR(2, 13, 2, 2, W3); fcR(12, 13, 2, 2, W3); fcR(1, 6, 3, 1, 0x9a3434); fcR(12, 6, 3, 1, 0x9a3434); break;
    case O_STOOL:   fcR(4, 7, 8, 3, W1); fcR(4, 7, 8, 1, WL); fcR(5, 10, 1, 4, W3); fcR(10, 10, 1, 4, W3); fcR(5, 12, 6, 1, W2); break;
    case O_DESK:    fcR(0, 5, 16, 4, W2); fcR(0, 5, 16, 1, W1); fcR(1, 9, 5, 6, W3); fcR(2, 10, 3, 2, W2); fcP(3, 11, 0xe0c060); fcR(14, 9, 1, 6, W3);
                    fcR(9, 2, 4, 3, 0xf0ece0); fcP(10, 3, 0x404040); fcP(11, 3, 0x404040); fcR(6, 3, 1, 2, 0x3a6ec8); break;
    case O_BATH:    fcR(1, 4, 14, 10, 0xe8eef4); fcR(1, 4, 14, 1, 0xffffff); fcR(2, 5, 12, 7, 0x6ab0e0); fcR(3, 6, 4, 1, 0xa8d8f8); fcR(9, 8, 3, 1, 0xa8d8f8);
                    fcR(1, 13, 14, 1, 0xa8b0b8); fcR(2, 14, 2, 1, 0xc8a040); fcR(12, 14, 2, 1, 0xc8a040); fcR(12, 2, 2, 3, 0xc0c8d0); fcP(13, 2, 0xe8e8f0); break;
    case O_TOILET:  fcR(4, 1, 8, 5, 0xe8eef4); fcR(4, 1, 8, 1, 0xffffff); fcR(3, 6, 10, 6, 0xf0f4f8); fcR(5, 7, 6, 4, 0x9ac8e8); fcR(4, 12, 8, 2, 0xd0d8e0);
                    fcR(10, 2, 2, 1, 0xa0a8b0); break;
    case O_FLOORLAMP: fcR(4, 0, 8, 5, 0xf0d890); fcR(4, 0, 8, 1, 0xfff0c0); fcR(5, 4, 6, 1, 0xc8a050); fcR(7, 5, 2, 9, 0x404048); fcR(5, 14, 6, 2, 0x303038); break;
    case O_CHANDELIER: fcR(7, 0, 2, 4, 0xc8a040); fcR(2, 4, 12, 2, 0xe8c040); fcR(2, 4, 12, 1, 0xfff080); for (int k = 0; k < 4; k++) { fcR(2 + k * 4, 6, 2, 3, 0xf4f0e0); fcP(2 + k * 4, 5, 0xffd060); }
                       fcR(5, 9, 6, 1, 0xc8a040); fcR(7, 10, 2, 2, 0x90e0ff); break;
    case O_PIANO:   fcR(0, 1, 16, 9, 0x2a1a14); fcR(0, 1, 16, 1, 0x4a3024); fcR(1, 8, 14, 3, 0xf4f4f0); for (int k = 1; k < 15; k += 2) fcR(k, 8, 1, 2, 0x202020);
                    fcR(1, 11, 2, 4, 0x1a100c); fcR(13, 11, 2, 4, 0x1a100c); fcR(5, 3, 6, 3, 0xe8d8b0); fcP(6, 4, 0x303030); fcP(8, 4, 0x303030); break;
    case O_MIRROR:  fcR(3, 0, 10, 15, 0xc8a040); fcR(4, 1, 8, 13, 0xb8d8ec); fcR(5, 2, 2, 6, 0xe8f4ff); fcR(9, 8, 2, 3, 0xd8ecfa); fcR(5, 15, 6, 1, 0x8a6a20); break;
    case O_VASE:    fcR(5, 8, 6, 7, 0x3a6ec8); fcR(6, 7, 4, 1, 0x24448a); fcR(5, 10, 6, 1, 0xe8d8a0); fcR(6, 14, 4, 1, 0x24448a);
                    fcR(7, 3, 1, 4, 0x3f9b3a); fcR(9, 4, 1, 3, 0x3f9b3a); fcR(5, 5, 1, 2, 0x3f9b3a); fcR(6, 1, 3, 3, 0xff6080); fcP(7, 2, 0xffe060); fcR(9, 2, 2, 2, 0xf0d040); fcR(4, 4, 2, 2, 0xc080ff); break;
    case O_CABINET: fcR(1, 3, 14, 12, W2); fcR(1, 3, 14, 1, W1); fcR(2, 4, 5, 10, W1); fcR(9, 4, 5, 10, W1); fcR(7, 4, 2, 10, W3); fcP(6, 9, 0xe0c060); fcP(9, 9, 0xe0c060);
                    fcR(1, 14, 14, 1, W3); break;
    }
}
/* copy pixel (i,j) of an unrotated 16x16 picture to its rotated place */
static void rotXY(int rot, int i, int j, int *oi, int *oj) {
    switch (rot & 3) { case 0: *oi = i; *oj = j; break; case 1: *oi = 15 - j; *oj = i; break; case 2: *oi = 15 - i; *oj = 15 - j; break; default: *oi = j; *oj = 15 - i; }
}
static void blitCanvas(int sx, int sy, int rot, int s, int rowMin, int alpha) {
    for (int j = 0; j < 16; j++) for (int i = 0; i < 16; i++) {
        uint32_t c = FC[j][i]; if (!c) continue; c &= 0xffffff;
        int oi, oj; rotXY(rot, i, j, &oi, &oj); if (oj < rowMin) continue;
        /* simple bevel: lighter top-left edge, darker bottom-right */
        int up = j > 0 && FC[j - 1][i], lf = i > 0 && FC[j][i - 1], dn = j < 15 && FC[j + 1][i], rt = i < 15 && FC[j][i + 1];
        if (!up || !lf) c = mixc(c, 0xffffff, 40); else if (!dn || !rt) c = mixc(c, 0, 50);
        if (dimIcon) c = mixc(c, 0x303030, 150);
        if (s == 1) { if (alpha < 255) { int X = sx + oi, Y = sy + oj; if ((unsigned)X < SW && (unsigned)Y < SH) FB[Y * SW + X] = mixc(FB[Y * SW + X], c, alpha); } else px(sx + oi, sy + oj, c); }
        else rect(sx + oi * s, sy + oj * s, s, s, c);
    }
}
static void spriteToCanvas(int id) {
    memset(FC, 0, sizeof FC);
    const uint8_t *d = SPRDATA + SPROFF[id]; int w = SPRW[id], h = SPRH[id];
    for (int j = 0; j < h && j < 16; j++) for (int i = 0; i < w && i < 16; i++) { uint8_t v = d[j * w + i]; if (v) FC[j + (16 - (h < 16 ? h : 16))][i] = SPAL[v] | 0xff000000u; }
}
static int furnIcon(int item, int x, int y, int s) {
    int o = IT[item].place; if (!(o > 0 && o < O_COUNT && newFurn(o))) return 0;
    furnCanvas(o); blitCanvas(x, y, 0, s, 0, 255); return 1;
}
/* world drawing of rotated / new furniture; returns 1 when drawn */
static int drawFurnObj(int o, int tx, int ty, int sx, int sy) {
    int rot = rotOf(tx, ty);
    if (newFurn(o)) {
        if (o == O_CHANDELIER) { furnCanvas(o); blitCanvas(sx, sy - 6, 0, 1, 0, 255); if (((int)(gtime * 3 + tx) & 3) == 0) px(sx + 2 + (int)(hash2(tx, ty, (int)(gtime * 3)) % 12), sy - 2, 0xfff0a0); return 1; }
        if (o == O_FLOORLAMP) { furnCanvas(o); blitCanvas(sx, sy - 4, 0, 1, 0, 255); return 1; }
        ellipseA(sx + 8, sy + 14, 6, 2, 0, 60);
        furnCanvas(o); blitCanvas(sx, sy, rot, 1, 0, 255); return 1;
    }
    if (!rot || !rotatable(o)) return 0;
    int id = OB[o].spr; if (SPRW[id] != 16 || SPRH[id] > 16) return 0;
    spriteToCanvas(id); blitCanvas(sx, sy, rot, 1, 0, 255); return 1;
}
static void drawPlacePreview(int icx, int icy) {
    if (mode != MODE_PLAY || !inW(tgx, tgy)) return;
    int pl = heldPlaceObj(); if (!pl || !rotatable(pl) || S.obj[tgy][tgx]) return;
    int sx = tgx * TS - icx, sy = tgy * TS - icy;
    if (newFurn(pl)) furnCanvas(pl); else { int id = OB[pl].spr; if (SPRW[id] != 16 || SPRH[id] > 16) return; spriteToCanvas(id); }
    blitCanvas(sx, sy, placeRot, 1, 0, 130);
    static const char *RN[4] = {"", " (90°)", " (180°)", " (270°)"};
    char b[48]; snprintf(b, sizeof b, "%s - obróć%s", keyName(kbKey[KB_ROTATE]), RN[placeRot & 3]);
    textC(b, sx + 8, sy - 12, 1, 0xfff0a0);
}
static void rotateTick(Input *in) {
    if (in->pressed['R'] && mode == MODE_PLAY) {
        int pl = heldPlaceObj();
        if (pl && rotatable(pl)) { placeRot = (placeRot + 1) & 3; sfx_play(SFX_CLICK, 0.6f, 1.4f); }
        else if (inW(tgx, tgy) && rotatable(S.obj[tgy][tgx]) && hypotf(tgx + 0.5f - S.px, tgy + 0.5f - S.py) < 2.8f) {   /* R on a placed piece turns it */
            int v = (uint16_t)S.ohp[tgy][tgx], r = ((v >> 12) + 1) & 3; S.ohp[tgy][tgx] = (int16_t)((v & 0x0fff) | (r << 12)); touchTile(tgx, tgy);
            sfx_play(SFX_PLACE_WOOD, 0.5f, 1.3f);
        }
    }
}
static void placedRotation(int tx, int ty, int pl) {
    if (!rotatable(pl)) return;
    S.ohp[ty][tx] = (int16_t)(((uint16_t)S.ohp[ty][tx] & 0x0fff) | ((placeRot & 3) << 12));
}

/* ---------------- sitting ---------------- */
static int sitting = 0, sitTX, sitTY; static float sitOX, sitOY;
static int isSeat(int o) { return o == O_CHAIR || o == O_SOFA || o == O_BENCH || o == O_ARMCHAIR || o == O_STOOL || o == O_TOILET; }
static void standUp(void) {
    if (!sitting) return;
    sitting = 0; S.px = sitOX; S.py = sitOY;
    if (!boxFree(S.px, S.py, 0.3f, 0)) { int x, y; if (freeTileNear(sitTX, sitTY, &x, &y)) { S.px = x + 0.5f; S.py = y + 0.5f; } }
}
static void sitDown(int tx, int ty) {
    if (sitting || S.riding || playerDeadT > 0) return;
    for (int pi = 0; pi < MAXP; pi++) if (pi != myId && NP[pi].active && (NP[pi].pflags & 4) && (int)NP[pi].x == tx && (int)NP[pi].y == ty) { setMsg("Ktoś już tu siedzi."); return; }
    sitting = 1; sitTX = tx; sitTY = ty; sitOX = S.px; sitOY = S.py;
    S.px = tx + 0.5f; S.py = ty + 0.62f;
    int r = rotOf(tx, ty); S.face = r == 0 ? 0 : r == 1 ? 2 : r == 2 ? 1 : 3;
    sfx_play(SFX_PLACE_WOOD, 0.4f, 1.5f);
    if (S.obj[ty][tx] == O_TOILET) {
        if (S.toilet >= 15) { S.toilet = 0; setMsgC("Ulga! (toaleta)", 0xa0e0ff); sfx_play(SFX_SPLASH, 0.5f, 0.8f); } else setMsg("Nie musisz teraz do toalety.");
    } else setMsgC("Siedzisz. Ruszysz się - wstaniesz. Siedząc wolniej głodniejesz i szybciej się leczysz.", 0xd0e0a0);
}
static void sitTick(float dt, float *mx, float *my) {
    if (!sitting) return;
    if (!inW(sitTX, sitTY) || !isSeat(S.obj[sitTY][sitTX]) || playerDeadT > 0 || S.riding) { standUp(); return; }
    if (*mx || *my) { standUp(); *mx = *my = 0; return; }
    S.px = sitTX + 0.5f; S.py = sitTY + 0.62f;
    float MH = maxHp();
    float heal = S.obj[sitTY][sitTX] == O_ARMCHAIR || S.obj[sitTY][sitTX] == O_SOFA ? 1.4f : 0.8f;
    if (S.hunger > 20 && S.thirst > 20) S.hp = clampf(S.hp + heal * dt, 0, MH);
    S.hunger = clampf(S.hunger + 0.05f * dt, 0, 100); S.thirst = clampf(S.thirst + 0.07f * dt, 0, 100);   /* drain is roughly halved */
}
/* the seat's front part is drawn again over the player, so they sit "in" it */
static void drawSeatFront(int icx, int icy) {
    if (!sitting && netMode == NM_NONE) return;
    for (int pi = -1; pi < MAXP; pi++) {
        int tx, ty;
        if (pi < 0) { if (!sitting) continue; tx = sitTX; ty = sitTY; }
        else { if (pi == myId || !NP[pi].active || !(NP[pi].pflags & 4) || layerOf(NP[pi].y) != layerOf(S.py)) continue; tx = (int)NP[pi].x; ty = (int)NP[pi].y; }
        if (!inW(tx, ty)) continue;
        int o = S.obj[ty][tx]; if (!isSeat(o)) continue;
        int sx = tx * TS - icx, sy = ty * TS - icy, rot = rotOf(tx, ty);
        if (newFurn(o)) furnCanvas(o); else { int id = OB[o].spr; if (SPRW[id] != 16 || SPRH[id] > 16) continue; spriteToCanvas(id); }
        blitCanvas(sx, sy, rot, 1, rot == 2 ? 0 : 10, 255);
    }
}

/* ---------------- furniture right-click ---------------- */
static int bathCd;
static int v13RightClickObj(int o, int tx, int ty, int reach) {
    if (!reach) return 0;
    if (isSeat(o) && !(S.obj[ty][tx] == O_TOILET && 0)) { Slot *s = selSlot(); if (!s->item || !isFood(s->item)) { sitDown(tx, ty); return 1; } }
    if (o == O_BATH) { S.eff[EF_REGEN] = fmaxf(S.eff[EF_REGEN], 40); S.eff[EF_BURN] = 0; S.eff[EF_POISON] = 0; sfx_play(SFX_BIGSPLASH, 0.6f, 1.2f); burst(tx + 0.5f, ty + 0.3f, 0xa8d8f8, 14, 2); setMsgC("Kąpiel! Regeneracja na 40 s.", 0xa0e0ff); return 1; }
    if (o == O_PIANO) {
        static int note = 0; static const float NOTES[8] = {1.0f, 1.12f, 1.26f, 1.33f, 1.5f, 1.68f, 1.89f, 2.0f};
        static const int SONG[16] = {0, 2, 4, 0, 0, 2, 4, 0, 4, 5, 7, 7, 4, 5, 7, 7};
        sfx_play(SFX_BELL, 0.5f, NOTES[SONG[note & 15] & 7] * 0.9f); note++;
        popup(tx + 0.5f, ty - 0.4f, "♪", 0xfff0a0); burst(tx + 0.5f, ty, 0xfff0a0, 2, 1); return 1;
    }
    if (o == O_MIRROR) { skinPrev = MODE_PLAY; mode = MODE_SKIN; return 1; }
    return 0;
}

/* ---------------- hardcore ---------------- */
static int nwHardcore = 0, hcDeathDays, hcDeathKills; static char hcCause[48];
static char deathCause[48] = "";
static void setDmgSrc(const char *s) { snprintf(deathCause, sizeof deathCause, "%s", s); }
static int hardcoreDie(void) {
    if (!S.hardcore || netMode != NM_NONE || S.creative) return 0;
    hcDeathDays = S.day; hcDeathKills = S.stat[ST_KILLS]; snprintf(hcCause, sizeof hcCause, "%s", deathCause);
    S.hp = 0; sfx_play(SFX_DEATH, 1.0f, 0.8f); shake = 0.6f;
    /* the world is gone - it goes to the backup folder so nothing is lost by accident */
    char d[200]; const char *bn = strrchr(curSave, '/');
    snprintf(d, sizeof d, DIR_BAK "/hardcore_koniec_%ld_%s", (long)time(NULL), bn ? bn + 1 : curSave);
    if (rename(curSave, d) != 0) { if (copyFile(curSave, d)) remove(curSave); }
    hasSave = 0; checkSave();
    if (mode == MODE_INV) putBackHeld();
    mode = MODE_DEAD;
    return 1;
}
static void drawHardcoreDead(Input *in) {
    drawWorld(); applyLighting();
    for (int i = 0; i < SW * SH; i++) { uint32_t c = FB[i]; uint32_t g = (((c >> 16) & 255) * 3 + ((c >> 8) & 255) * 5 + (c & 255) * 2) / 10; FB[i] = mixc(g * 0x10101, 0x200000, 120); }
    float t = sinf(gtime * 2) * 0.5f + 0.5f;
    textC("KONIEC GRY", SW / 2, 54, 4, mixc(0xff3030, 0xff9090, (int)(t * 120)));
    textC("TRYB HARDCORE - masz tylko jedno życie", SW / 2, 96, 1, 0xffb0b0);
    char b[96];
    if (hcCause[0]) { snprintf(b, sizeof b, "Przyczyna: %s", hcCause); textC(b, SW / 2, 120, 1, 0xffffff); }
    snprintf(b, sizeof b, "Przetrwałeś dni: %d", hcDeathDays); textC(b, SW / 2, 140, 2, 0xffe080);
    snprintf(b, sizeof b, "Pokonani wrogowie: %d   Poziom: %d", hcDeathKills, S.level); textC(b, SW / 2, 166, 1, 0xe0e0e0);
    textC("Ten świat został usunięty (kopia jest w folderze \"Kopie zapasowe\").", SW / 2, 186, 1, 0xa0a0a0);
    if (btn(in, "Nowy świat Hardcore", SW / 2, 214, 200)) { nwHardcore = 1; newWorldName[0] = 0; scanWorlds(); snprintf(newWorldName, sizeof newWorldName, "Hardcore %d", freeSlot() + 1); mode = MODE_NEWWORLD; }
    else if (btn(in, "Menu główne", SW / 2, 244, 200) || in->pressed[K_ESC]) { mode = MODE_TITLE; tcWorldDirty = 1; for (int i = 0; i < MAXMOB; i++) S.mob[i].type = 0; }
}

/* ---------------- loading screen with tips ---------------- */
static const char *TIPS[] = {
    "Pochodnie i ogniska trzymają potwory z daleka od twojej bazy.",
    "Łóżko ustawia punkt odrodzenia - postaw je w bezpiecznym domu.",
    "Wielkie głazy skrywają wejścia do jaskiń. Rozbij taki kilofem!",
    "Siedząc na krześle lub kanapie wolniej głodniejesz i szybciej się leczysz.",
    "R obraca meble przy stawianiu. Działa też na już postawionych.",
    "Zimą woda zamarza, a drzewa nie dają owoców - zrób zapasy jesienią.",
    "W czasie burzy pioruny mogą uderzyć w drzewo i je spalić.",
    "Gdy ryba bierze, kliknij, kiedy wskaźnik jest w zielonym polu.",
    "Oswojony pies broni cię przed potworami. PPM pustą ręką - siad.",
    "Podkowy sprawiają, że koń biega o 25% szybciej.",
    "Wędrowny kupiec ma czasem rzadkie rzeczy - zbieraj szmaragdy!",
    "Spacja to unik - przez chwilę nic cię nie trafi.",
    "Elitarne potwory świecą i mają specjalne moce. Uważaj!",
    "Pokonaj czterech bossów, aby stworzyć Klucz Otchłani.",
    "W Otchłani czeka Władca - najtrudniejszy przeciwnik w grze.",
    "W ustawieniach (Esc - Sterowanie) możesz zmienić klawisze.",
    "Q wyrzuca przedmiot z ręki, Shift+Q cały stos.",
    "Skrzynie można nazwać - kliknij nazwę u góry skrzyni.",
    "Na mapie (M) możesz stawiać własne znaczniki.",
    "Dzwon osady pozwala założyć własną wioskę z mieszkańcami.",
    "Deszcz podlewa pola - uprawy rosną wtedy szybciej.",
    "We mgle widać mniej - potwory mogą podejść bliżej, niż myślisz.",
    "Wanna daje Regenerację, a lustro pozwala zmienić wygląd.",
    "Tryb Hardcore: jedno życie. Śmierć usuwa świat!",
};
#define NTIPS ((int)(sizeof(TIPS) / sizeof(TIPS[0])))
static int loadKind = 0, loadSlot = -1, loadStage = 0, loadTip = 0, loadNW_creative, loadNW_diff, loadNW_hc; static float loadT = 0;
static void playWorldNow(int k);
static void createWorldNow(int k, int creative, int diff, int hc);
static void beginLoading(int kind, int slot) {
    loadKind = kind; loadSlot = slot; loadStage = 0; loadT = 0; loadTip = (int)(rnd() % NTIPS); mode = MODE_LOADING;
}
static void drawLoadingScreen(Input *in, float dt) {
    (void)in;
    loadT += dt;
    /* dark animated background: drifting embers over a deep gradient */
    for (int y = 0; y < SH; y++) { uint32_t c = mixc(0x0c1018, 0x1a2a20, y * 255 / SH); for (int x = 0; x < SW; x++) FB[y * SW + x] = c; }
    for (int k = 0; k < 70; k++) {
        float fx = fmodf(hash2(k, 1, 7) % 640 + gtime * (6 + k % 7) * ((k & 1) ? 1 : -0.6f) + 640, 640), fy = fmodf(hash2(k, 2, 7) % 360 - gtime * (10 + k % 13) + 3600, 360);
        rectA((int)fx, (int)fy, 2, 2, k % 3 ? 0xffb050 : 0x90e070, 90 + (k * 37) % 120);
    }
    textC("DEEPWILD", SW / 2, 70, 4, 0x9ae06a);
    const char *what = loadKind == 2 ? "Tworzenie świata..." : "Wczytywanie świata...";
    textC(what, SW / 2, 140, 1, 0xe0e0d0);
    int bw = 300, bx = SW / 2 - bw / 2, by = 158;
    float p = loadStage >= 2 ? clampf(0.7f + loadT * 0.6f, 0, 1) : clampf(loadT * 1.2f, 0, 0.65f);
    panel(bx - 3, by - 3, bw + 6, 16, 0x201c18);
    rect(bx, by, (int)(bw * p), 10, 0x3a8a3a); rect(bx, by, (int)(bw * p), 2, 0x80e080);
    for (int k = 0; k < 4; k++) { int x = bx + (int)fmodf(gtime * 120 + k * 80, bw * p + 1); rectA(x, by, 6, 10, 0xffffff, 60); }
    panel(SW / 2 - 250, 210, 500, 58, 0x2a3022);
    text("Wskazówka:", SW / 2 - 240, 218, 0xffe080);
    textWrap(TIPS[loadTip], SW / 2 - 240, 232, 78, 0xe8f0d8);
    /* the actual work happens on the second frame, so this screen is visible while it runs */
    if (loadStage == 0) { loadStage = 1; return; }
    if (loadStage == 1) {
        loadStage = 2; float t0 = loadT;
        if (loadKind == 1) playWorldNow(loadSlot); else createWorldNow(loadSlot, loadNW_creative, loadNW_diff, loadNW_hc);
        if (mode == MODE_PLAY) { mode = MODE_LOADING; loadT = t0; } else { loadStage = 0; loadKind = 0; return; }
        return;
    }
    if (loadT > 1.1f) { mode = MODE_PLAY; loadKind = 0; loadStage = 0; }
}

/* ---------------- death screen (while waiting to respawn) ---------------- */
static int lifeKills0 = 0; static float lifeT = 0, deathLifeT = 0; static int deathLifeKills = 0, deathGraveX, deathGraveY;
static void onDeathStats(void) {
    deathLifeT = lifeT; deathLifeKills = S.stat[ST_KILLS] - lifeKills0; deathGraveX = S.lastGraveX; deathGraveY = S.lastGraveY;
}
static void onRespawnStats(void) { lifeT = 0; lifeKills0 = S.stat[ST_KILLS]; deathCause[0] = 0; }
static void drawDeathScreen(Input *in) {
    for (int i = 0; i < SW * SH; i++) { uint32_t c = FB[i]; uint32_t g = (((c >> 16) & 255) * 3 + ((c >> 8) & 255) * 5 + (c & 255) * 2) / 10; FB[i] = mixc(g * 0x10101, 0x400000, 70); }
    float pulse = sinf(gtime * 3) * 0.5f + 0.5f;
    textC("ZGINĄŁEŚ", SW / 2, 54, 4, mixc(0xff3030, 0xff8080, (int)(pulse * 100)));
    char b[128];
    int y = 100;
    if (deathCause[0]) { snprintf(b, sizeof b, "Przyczyna: %s", deathCause); textC(b, SW / 2, y, 1, 0xffffff); y += 16; }
    panel(SW / 2 - 150, y, 300, 62, 0x2a1414);
    int m = (int)(deathLifeT / 60), s = (int)deathLifeT % 60;
    snprintf(b, sizeof b, "Przeżyłeś: %d min %d s", m, s); text(b, SW / 2 - 140, y + 6, 0xffe080);
    snprintf(b, sizeof b, "Pokonani wrogowie w tym życiu: %d", deathLifeKills); text(b, SW / 2 - 140, y + 18, 0xe0d0c0);
    snprintf(b, sizeof b, "Śmierci łącznie: %d   Dzień: %d", S.stat[ST_DEATHS], S.day); text(b, SW / 2 - 140, y + 30, 0xc0b0a0);
    if (S.lastGraveOn) { int d = (int)hypotf(deathGraveX + 0.5f - (S.hasBed ? S.bedX : S.spawnX), deathGraveY + 0.5f - (S.hasBed ? S.bedY : S.spawnY)); snprintf(b, sizeof b, "Grób z rzeczami: %d kratek od miejsca odrodzenia", d); text(b, SW / 2 - 140, y + 42, 0xa0c0ff); }
    y += 72;
    if (playerDeadT > 0.05f) {
        snprintf(b, sizeof b, "Odrodzenie za %d s - %s", (int)ceilf(playerDeadT), S.hasBed ? "przy twoim łóżku" : "na spawnie"); textC(b, SW / 2, y, 1, 0xffffff);
        if (deathBoss && countMob(M_BOSS)) textC("Trwa walka z Królem Zombie - musisz poczekać.", SW / 2, y + 14, 1, 0xff9060);
    }
    if (netMode != NM_NONE) { int alive = 0; for (int i = 0; i < MAXP; i++) if (i != myId && NP[i].active && NP[i].hp > 0) alive++; snprintf(b, sizeof b, "Żywi koledzy: %d", alive); textC(b, SW / 2, y + 30, 1, 0x90c0ff); }
    textC("Wskazówka: kompas pokazuje drogę do twojego grobu.", SW / 2, SH - 30, 1, 0x9a9080);
    (void)in;
}

/* ---------------- big crafting window (C) ---------------- */
static char craftSearch[24]; static int craftSearchOn = 0, craftScroll = 0, craftCat = -1;   /* -1 everything, -2 what I can make */
static int lowerEq(const char *hay, const char *needle) {   /* ascii case-insensitive substring */
    if (!needle[0]) return 1;
    for (const char *h = hay; *h; h++) {
        const char *a = h, *b = needle;
        while (*a && *b && tolower((unsigned char)*a) == tolower((unsigned char)*b)) { a++; b++; }
        if (!*b) return 1;
    }
    return 0;
}
static int craftList(int *out, int max) {
    int n = 0;
    for (int r = 0; r < NRC && n < max; r++) {
        const Recipe *R = &RC[r];
        if (craftCat >= 0 && R->cat != craftCat) continue;
        if (craftCat == -2 && !canCraft(R)) continue;
        if (craftSearch[0] && !lowerEq(IT[R->out].name, craftSearch)) continue;
        out[n++] = r;
    }
    return n;
}
static void drawCraftBig(Input *in, float dt) {
    if (catSelPending >= 0) { craftCat = catSelPending; catSelPending = -1; craftScroll = 0; }
    rectA(0, 0, SW, SH, 0, 160);
    panel(4, 4, SW - 8, SH - 8, 0x3a352c);
    textC("CRAFTING", SW / 2, 10, 2, 0xffe080);
    textR("C / Esc - zamknij", SW - 12, 12, 0x9a9280);
    if (uiBtn(in, "Plecak (E)", 10, 8, 76, 18, 0x4a5a6a, 1)) { invTab = 0; craftSearchOn = 0; return; }
    /* ---- left: search + categories ---- */
    int lx = 10, ly = 34;
    { int hov = in->mx >= lx && in->mx < lx + 116 && in->my >= ly && in->my < ly + 18;
      panel(lx, ly, 116, 18, craftSearchOn ? 0x1a2a1a : 0x161410); rectO(lx, ly, 116, 18, craftSearchOn ? 0x90e070 : 0x5a5040);
      if (craftSearchOn) { textEdit(in, craftSearch, sizeof craftSearch, 0); if (in->pressed[K_ENTER]) craftSearchOn = 0; }
      char b[48]; if (craftSearch[0] || craftSearchOn) snprintf(b, sizeof b, "%s%s", craftSearch, craftSearchOn && ((int)(gtime * 2) & 1) ? "_" : ""); else snprintf(b, sizeof b, "Szukaj...");
      text(b, lx + 4, ly + 5, craftSearch[0] || craftSearchOn ? 0xffffff : 0x8a8270);
      if (in->lmbp) { if (hov) { craftSearchOn = 1; craftScroll = 0; } else if (craftSearchOn && !(in->mx < 128)) craftSearchOn = 0; }
      if (craftSearch[0] && !craftSearchOn && uiBtn(in, "x", lx + 100, ly + 2, 14, 14, 0x6a3a30, 1)) { craftSearch[0] = 0; craftScroll = 0; } }
    ly += 24;
    for (int c = -1; c < NCAT; c++) {
        int k = c + 1, y = ly + k * 22, sel = craftCat == c;
        int hov = in->mx >= lx && in->mx < lx + 116 && in->my >= y && in->my < y + 20;
        panel(lx, y, 116, 20, sel ? 0x5a5040 : hov ? 0x4a4438 : 0x2e2a24);
        if (sel) rectO(lx, y, 116, 20, 0xffe080);
        int ic = c < 0 ? I_WORKBENCH : CATICON[c]; itemIcon(ic, lx + 2, y + 2, 1);
        char t[40]; fitText(c < 0 ? "Wszystko" : CATNAME[c], t, sizeof t, 92); text(t, lx + 21, y + 6, sel ? 0xffe080 : 0xe0d8c0);
        int list[NRC + 1], save = craftCat; craftCat = c; int n = craftList(list, NRC), ok = 0; craftCat = save;
        for (int q = 0; q < n; q++) if (canCraft(&RC[list[q]])) ok++;
        if (ok) { char b[8]; snprintf(b, 8, "%d", ok); rect(lx + 114 - textLen(b) - 4, y + 1, textLen(b) + 3, 9, 0x2a8a2a); textS(b, lx + 114 - textLen(b) - 2, y + 1, 1, 0xffffff); }
        if (hov && in->lmbp) { craftCat = c; craftScroll = 0; sfx_play(SFX_CLICK, 0.7f, 1.2f); }
    }
    { int y = ly + (NCAT + 1) * 22, sel = craftCat == -2, hov = in->mx >= lx && in->mx < lx + 116 && in->my >= y && in->my < y + 20;
      panel(lx, y, 116, 20, sel ? 0x3a6a34 : hov ? 0x3a5a30 : 0x2a3a24); if (sel) rectO(lx, y, 116, 20, 0x90ff90);
      text("Mogę zrobić", lx + 21, y + 6, 0xc0ffb0); itemIcon(I_EMERALD, lx + 2, y + 2, 1);
      if (hov && in->lmbp) { craftCat = -2; craftScroll = 0; sfx_play(SFX_CLICK, 0.7f, 1.2f); } }
    /* stations nearby */
    { struct { int st, spr; } STI[4] = {{ST_BENCH, SPR_WORKBENCH}, {ST_FURNACE, SPR_FURNACE}, {ST_CAULDRON, SPR_CAULDRON}, {ST_STOVE, SPR_STOVE}};
      int y = SH - 32; text("Stacje obok:", lx, y - 12, 0xc0b8a0);
      for (int k = 0; k < 4; k++) { int ok = stationOk(STI[k].st), x = lx + k * 29;
          panel(x, y, 26, 22, ok ? 0x2a5a2a : 0x2a2420); dimIcon = !ok; spr(STI[k].spr, x + 5, y + 3); dimIcon = 0;
          if (in->mx >= x && in->mx < x + 26 && in->my >= y && in->my < y + 22) { char tb[64]; snprintf(tb, sizeof tb, "%s: %s", STNAME[STI[k].st], ok ? "w pobliżu" : "brak w pobliżu"); int w = textLen(tb) + 8; rectA(in->mx + 6, in->my - 16, w, 13, 0, 220); text(tb, in->mx + 10, in->my - 14, ok ? 0x90ff90 : 0xd0a080); } } }
    /* ---- middle: recipe grid ---- */
    int list[NRC + 1], n = craftList(list, NRC);
    int gx = 134, gy = 34, COLS = 8, CELL = 38, ROWS = 8;
    int rows = (n + COLS - 1) / COLS, maxScroll = rows > ROWS ? rows - ROWS : 0;
    if (in->wheel && in->mx >= gx && in->mx < gx + COLS * CELL) { craftScroll -= in->wheel; in->wheel = 0; }
    if (craftScroll > maxScroll) craftScroll = maxScroll; if (craftScroll < 0) craftScroll = 0;
    panel(gx - 4, gy - 4, COLS * CELL + 6, ROWS * CELL + 6, 0x24201a);
    int found = 0; for (int k = 0; k < n; k++) if (list[k] == recSel) found = 1;
    if (!found && n) recSel = list[0];
    if (!n) textC(craftSearch[0] ? "Nic nie pasuje do wyszukiwania." : "Na razie nic tu nie zrobisz.", gx + COLS * CELL / 2, gy + 60, 1, 0xa09880);
    int hoverR = -1;
    for (int k = craftScroll * COLS; k < n && k < (craftScroll + ROWS) * COLS; k++) {
        int r = list[k], q = k - craftScroll * COLS, x = gx + (q % COLS) * CELL, y = gy + (q / COLS) * CELL;
        const Recipe *R = &RC[r]; int mats = hasMats(R), st = stationOk(R->st), ok = mats && st, sel = r == recSel;
        int hov = in->mx >= x && in->mx < x + 36 && in->my >= y && in->my < y + 36;
        uint32_t bg = sel ? 0x6a5a3a : ok ? 0x2e4a2a : 0x2a2824; if (hov) bg = mixc(bg, 0xffffff, 30);
        panel(x, y, 36, 36, bg);
        if (ok) { int a = (int)(120 + 80 * sinf(gtime * 4 + k)); rectO(x, y, 36, 36, mixc(0x40a040, 0x90ff90, a)); }
        if (sel) rectO(x - 1, y - 1, 38, 38, 0xffe080);
        dimIcon = !mats; itemIcon(R->out, x + 2, y + 2, 2); dimIcon = 0;
        if (R->n > 1) { char b[8]; snprintf(b, 8, "x%d", R->n); text(b, x + 35 - textLen(b), y + 25, 0xffffff); }
        if (!S.crafted[R->out] && ok) { rect(x + 27, y + 2, 7, 7, 0xffd040); textS("!", x + 29, y + 1, 1, 0x402000); }
        if (hov) { hoverR = r; if (in->lmbp) { sfx_play(SFX_CLICK, 0.6f, 1.1f); if (sel && ok && craftLeft == 0) { craftR = r; craftLeft = 1; craftTotal = 1; craftT = 0; } recSel = r; } }
    }
    if (maxScroll > 0) {   /* scroll bar */
        int bx = gx + COLS * CELL + 1, bh = ROWS * CELL - 2, th = bh * ROWS / rows, ty = gy + (bh - th) * craftScroll / maxScroll;
        rect(bx, gy, 3, bh, 0x1a1810); rect(bx, ty, 3, th, 0xa09070);
    }
    /* ---- right: details ---- */
    int dx = 446, dy = 34, dw = SW - dx - 10;
    panel(dx, dy, dw, SH - dy - 10, 0x2e2a24);
    if (n || recSel < NRC) {
        const Recipe *R = &RC[recSel]; const ItemInfo *I = &IT[R->out];
        int crafting = craftLeft > 0 && craftR == recSel;
        float bounce = crafting ? fabsf(sinf(gtime * 14)) * 3 : 0;
        panel(dx + 6, dy + 6, 44, 44, 0x1e1c18);
        if (craftDone > 0) rectA(dx + 7, dy + 7, 42, 42, 0xffffa0, (int)(craftDone * 300));
        itemIcon(R->out, dx + 12, dy + 12 - (int)bounce, 2);
        char b[96]; if (R->n > 1) snprintf(b, sizeof b, "%s x%d", I->name, R->n); else snprintf(b, sizeof b, "%s", I->name);
        char t[96]; fitText(b, t, sizeof t, dw - 64); text(t, dx + 56, dy + 8, 0xffe080);
        int ln = textWrap(I->desc, dx + 56, dy + 20, 21, 0xe0e0e0);
        int y = dy + 56; if (dy + 20 + ln * 11 > y) y = dy + 20 + ln * 11 + 2;
        b[0] = 0;
        if (I->tool == T_SWORD || I->tool == T_AXE || I->tool == T_PICK || I->tool == T_SPEAR) snprintf(b, sizeof b, "Obrażenia %d  Wytrzym. %d", (int)weaponDmg(R->out), maxDur(R->out));
        else if (I->tool == T_ARMOR) snprintf(b, sizeof b, "Obrona %d%%  Ciepło +%d", (int)(armorDef(R->out) * 100), armorWarm(R->out));
        else if (I->food > 0) snprintf(b, sizeof b, "Głód +%d  Picie +%d  Zdrowie %+d", (int)I->food, (int)I->drink, (int)I->heal);
        else if (I->heal > 0) snprintf(b, sizeof b, "Leczy +%d zdrowia", (int)I->heal);
        if (b[0]) { text(b, dx + 6, y, 0x90e0ff); y += 14; }
        text("Składniki:", dx + 6, y, 0xc0b8a0); y += 12;
        for (int k = 0; k < 4; k++) if (R->in[k][0]) {
            int it = R->in[k][0], need = R->in[k][1], have = countItem(it);
            panel(dx + 6, y, dw - 12, 20, have >= need ? 0x2a4024 : 0x40241e);
            itemIcon(it, dx + 8, y + 2, 1);
            char nm[48]; fitText(IT[it].name, nm, sizeof nm, dw - 80); text(nm, dx + 28, y + 6, 0xe8e0d0);
            snprintf(b, sizeof b, "%d/%d", have, need); textR(b, dx + dw - 10, y + 6, have >= need ? 0x90ff90 : 0xff8080);
            if (in->mx >= dx + 6 && in->mx < dx + dw - 6 && in->my >= y && in->my < y + 20) tooltip(in, it, 0);
            y += 22;
        }
        int stOk = stationOk(R->st);
        if (R->st == ST_HAND) text("Robisz w rękach", dx + 6, y + 2, 0xa0a090);
        else { snprintf(b, sizeof b, "%s %s", STNAME[R->st], stOk ? "- OK" : "- podejdź!"); fitText(b, t, sizeof t, dw - 12); text(t, dx + 6, y + 2, stOk ? 0x90ff90 : 0xff8080); }
        int ok = canCraft(R), mx = maxCraft(R), by = SH - 70;
        if (crafting) {
            panel(dx + 6, by, dw - 12, 24, 0x2a2620);
            float p = clampf(craftT / R->time, 0, 1);
            rect(dx + 9, by + 3, (int)((dw - 18) * p), 18, 0x3a8a3a); rect(dx + 9, by + 3, (int)((dw - 18) * p), 2, 0x70d070);
            snprintf(b, sizeof b, "Tworzenie... %d/%d", craftTotal - craftLeft + 1, craftTotal); textC(b, dx + dw / 2, by + 8, 1, 0xffffff);
            if (uiBtn(in, "Anuluj", dx + 6, by + 28, 70, 18, 0x6a3a30, 1)) { craftLeft = 0; craftR = -1; }
        } else {
            int bw = (dw - 20) / 3;
            if (uiBtn(in, "ZRÓB", dx + 6, by, bw + 10, 24, 0x3a7a34, ok)) { craftR = recSel; craftLeft = 1; craftTotal = 1; craftT = 0; }
            if (uiBtn(in, "x5", dx + 20 + bw, by, bw - 6, 24, 0x3a6a54, ok && mx >= 2)) { craftR = recSel; craftLeft = mx < 5 ? mx : 5; craftTotal = craftLeft; craftT = 0; }
            if (uiBtn(in, "MAX", dx + 18 + bw * 2, by, bw - 2, 24, 0x3a5a6a, ok && mx >= 2)) { craftR = recSel; craftLeft = mx > 50 ? 50 : mx; craftTotal = craftLeft; craftT = 0; }
            if (!ok) text(!hasMats(R) ? "Brakuje składników." : "Podejdź do stacji.", dx + 6, by + 30, 0xff9080);
            else { snprintf(b, sizeof b, "Możesz zrobić: %d", mx); text(b, dx + 6, by + 30, 0x90ff90); }
        }
        craftProgress(dt, -1, 0, dx + 28, dy + 28);
    }
    if (craftDone > 0) craftDone -= dt;
    if (msgT > 0) text(msg, 134, SH - 22, msgC);
    if (hoverR >= 0) tooltip(in, RC[hoverR].out, 0);
    for (int i = 0; i < 96; i++) if (uparts[i].t > 0) { UPart *p = &uparts[i]; p->t -= dt; p->x += p->vx * dt; p->y += p->vy * dt; p->vy += 200 * dt; rect((int)p->x, (int)p->y, 2, 2, p->c); }
}

/* ---------------- weather: fog, wind, blizzard, lightning strikes ---------------- */
static int isBlizzard(void) { return S.rain && S.storm && seasonOf(S.day) == 3; }
static void v13WeatherRoll(void) {   /* host / singleplayer: called whenever the rain roll happens */
    int ss = seasonOf(S.day);
    S.fog = !S.rain && frand() < (ss == 2 ? 0.25f : ss == 0 ? 0.15f : 0.08f); S.fogLeft = 45 + frand() * 45;   /* short: 45-90 s */
    S.wind = frand() < (S.storm ? 0.9f : ss == 2 ? 0.5f : 0.25f);
    S.windDir = (S.day & 1) ? 1 : -1;
}
static float v13TempMod(void) {
    if (S.py >= CAVE0) return 0;
    float t = 0;
    if (isBlizzard()) t -= 18;
    if (S.wind) t -= 5;
    if (S.fog) t -= 3;
    return t;
}
static void lightningStrike(float x, float y) {
    int tx = (int)x, ty = (int)y; if (!inW(tx, ty)) return;
    lightningT = 0.5f; thunderDelay = 0.15f; shake = 0.5f;
    fxBolt(x + (frand() - 0.5f) * 3, y - 14, x, y);
    burst(x, y, 0xfff8c0, 30, 5); burst(x, y, 0xff9030, 16, 3); addRing(x, y, 2.5f, 0.6f, 0xfff0a0);
    sfxAt(SFX_THUNDER, x, y, 1.0f, 1.2f);
    int o = S.obj[ty][tx];
    if (isTree(o) || isFruitTree(o)) {   /* the tree burns down to a charred stump */
        S.obj[ty][tx] = O_DEADBUSH; S.ohp[ty][tx] = 0; touchTile(tx, ty);
        dropItemN(I_COAL, irand(1, 3), 0, x, y); dropItemN(I_WOOD, irand(1, 2), 0, x + 0.3f, y);
        burst(x, y - 0.8f, 0x303030, 20, 2);
    }
    for (int i = 0; i < MAXMOB; i++) { Mob *m = &S.mob[i]; if (m->type && hypotf(m->x - x, m->y - y) < 1.8f && !isBoss(m->type)) { m->burn = 4; netKiller = NK_WORLD; hurtMob(m, 25, m->x - x, m->y - y); netKiller = 0; } }
    if (playerDeadT <= 0 && hypotf(S.px - x, S.py - y) < 1.8f) { setDmgSrc("Piorun"); damagePlayer(18, x, y); S.eff[EF_BURN] = fmaxf(S.eff[EF_BURN], 2); }
    if (netMode == NM_HOST) for (int p = 1; p < MAXP; p++) if (NP[p].active && NP[p].hp > 0 && hypotf(NP[p].x - x, NP[p].y - y) < 1.8f) netDamage(p, 18, x, y, 0);
}
static void v13WeatherTick(float dt) {
    if (netMode == NM_CLIENT) return;
    if (S.fog) { S.fogLeft -= dt; if (S.fogLeft <= 0) S.fog = 0; }
    if (!(S.rain && S.storm) || seasonOf(S.day) == 3) { S.strikeT = 6; return; }
    S.strikeT -= dt;
    if (S.strikeT > 0) return;
    S.strikeT = 7 + frand() * 12;
    /* pick a player on the surface, strike somewhere around them (rarely right next to them) */
    float px_ = S.px, py_ = S.py; int cand = 0;
    for (int p = 0; p < MAXP; p++) {
        float x = p == myId || (netMode == NM_NONE && p == 0) ? S.px : NP[p].x, y = p == myId || (netMode == NM_NONE && p == 0) ? S.py : NP[p].y;
        if ((netMode == NM_NONE && p) || (netMode != NM_NONE && p != myId && !NP[p].active) || y >= SURF) continue;
        if (dedicated && p == myId) continue;
        if (irand(0, cand) == 0) { px_ = x; py_ = y; } cand++;
    }
    if (!cand) return;
    float a = frand() * 6.283f, d = 4 + frand() * 14;
    float x = px_ + cosf(a) * d, y = py_ + sinf(a) * d;
    /* trees attract lightning: look for one nearby */
    for (int k = 0; k < 12; k++) { int tx = (int)x + irand(-3, 3), ty = (int)y + irand(-3, 3); if (inW(tx, ty) && isTree(S.obj[ty][tx])) { x = tx + 0.5f; y = ty + 0.5f; break; } }
    if (y < SURF && inW((int)x, (int)y)) lightningStrike(x, y);
}
static void drawWeatherExtra(void) {
    if (S.py >= CAVE0 || !optRainFx) return;
    int icx = (int)camx;
    if (isBlizzard()) {   /* heavy slanted snow + white-out */
        for (int i = 0; i < 380; i++) {
            uint32_t h = hash2(i, 3, 777); float sp = 70 + (h % 50);
            int x = (int)((h % (SW + 120)) + gtime * sp * 1.6f * (S.windDir < 0 ? -1 : 1) - icx * 0.2f) % (SW + 120); x = (x + SW + 120) % (SW + 120) - 60;
            int y = (int)((h >> 8) % SH + gtime * sp) % SH;
            px(x, y, 0xffffff); px(x + 1, y, 0xe8f0ff); if (h & 1) px(x, y + 1, 0xdfe8f4);
        }
        rectA(0, 0, SW, SH, 0xe8f0f8, 70);
    }
    if (S.wind && gfxLevel > 0) {   /* streaks and flying leaves */
        int ssn = seasonOf(S.day);
        for (int i = 0; i < 40; i++) {
            uint32_t h = hash2(i, 9, 4321); float sp = 120 + (h % 90);
            int x = (int)fmodf((h % (SW + 100)) + gtime * sp * S.windDir + 10000.f * (SW + 100), SW + 100) - 50;
            int y = (int)((h >> 8) % SH + sinf(gtime * 2 + i) * 8);
            if (i < 26) { for (int k = 0; k < 10; k++) { int X = x - (int)(k * S.windDir); if ((unsigned)X < SW && (unsigned)y < SH) FB[y * SW + X] = mixc(FB[y * SW + X], 0xffffff, 40 - k * 4); } }
            else { uint32_t c = ssn == 2 ? ((h >> 4) & 1 ? 0xd86a20 : 0xe0b030) : ssn == 3 ? 0xffffff : ((h >> 4) & 1 ? 0x6cc24a : 0x3f9b3a); rect(x, y, 2, 1, c); px(x + (int)S.windDir, y + 1, mixc(c, 0, 60)); }
        }
    }
    /* fog: soft drifting banks that fade in and out, thin near the player */
    static float fogAmt = 0; fogAmt += ((S.fog ? 1.f : 0.f) - fogAmt) * clampf(0.4f * (1.0f / 60), 0, 1);
    if (fogAmt > 0.02f && optFog) {
        float L = lightLevel(); uint32_t fc = mixc(0x40464e, 0xd8dce0, (int)(L * 255));
        int cx = (int)(S.px * TS - camx), cy = (int)(S.py * TS - camy) - 6;
        enum { G = 8 }; static uint8_t A[SH / G + 2][SW / G + 2];
        float wx0 = camx / TS, wy0 = camy / TS, drift = gtime * 0.25f * (S.windDir ? S.windDir : 1);
        for (int j = 0; j <= SH / G + 1; j++) for (int i = 0; i <= SW / G + 1; i++) {
            float x = i * G, y = j * G, dx = (x - cx) * 0.8f, dy = y - cy, d = sqrtf(dx * dx + dy * dy);
            float n = fbm((wx0 + x / TS) * 0.09f + drift, (wy0 + y / TS) * 0.09f, 4242);   /* banks of fog */
            float a = clampf((d - 55) / 170, 0, 1) * (0.45f + n * 0.75f);
            A[j][i] = (uint8_t)(clampf(a, 0, 1) * 150 * fogAmt);
        }
        for (int y = 0; y < SH; y++) { int j = y / G; float fy = (y % G) / (float)G;
            for (int x = 0; x < SW; x++) { int i = x / G; float fx = (x % G) / (float)G;
                float a = (A[j][i] * (1 - fx) + A[j][i + 1] * fx) * (1 - fy) + (A[j + 1][i] * (1 - fx) + A[j + 1][i + 1] * fx) * fy;
                if (a >= 1) FB[y * SW + x] = mixc(FB[y * SW + x], fc, (int)a); } }
    }
}
static const char *weatherLabel(void) {
    if (S.py >= CAVE0) return 0;
    if (isBlizzard()) return "Śnieżyca";
    if (S.fog) return "Mgła";
    if (S.wind && !S.rain) return "Wiatr";
    return 0;
}

/* ---------------- fishing minigame + records ---------------- */
static const int FISHREC[5] = {I_FISH, I_SALMON, I_GOLDFISH, I_PUFFER, I_LEGENDFISH};
static const float FISHKG[5] = {1.2f, 3.0f, 0.3f, 0.8f, 12.0f};
static void fishGameStart(float x, float y) {
    int it = v9FishLoot(x, y);
    if (!isFishItem(it)) { giveItem(it, 1, x, y); wearTool(); return; }   /* junk and treasure come up without a fight */
    fg.on = 1; fg.item = it; fg.x = x; fg.y = y; fg.t = 5; fg.needle = 0; fg.dir = 1;
    int tier = IT[selSlot()->item].tier;
    fg.speed = it == I_LEGENDFISH ? 1.9f : (it == I_GOLDFISH || it == I_PUFFER) ? 1.35f : it == I_SALMON ? 1.05f : 0.8f;
    fg.zw = (it == I_LEGENDFISH ? 0.12f : (it == I_GOLDFISH || it == I_PUFFER) ? 0.18f : it == I_SALMON ? 0.24f : 0.3f) + 0.04f * (tier - 1) + (countItem(I_WORM) ? 0.03f : 0);
    fg.zc = 0.25f + frand() * 0.5f;
    sfx_play(SFX_SPLASH, 0.8f, 1.2f);
}
static void fishGameTick(Input *in, float dt) {
    if (!fg.on) return;
    Slot *cur = selSlot();
    if (!cur->item || IT[cur->item].tool != T_ROD || playerDeadT > 0) { fg.on = 0; return; }
    fg.t -= dt;
    fg.needle += fg.dir * fg.speed * dt * (1 + 0.3f * sinf(gtime * 5));
    if (fg.needle > 1) { fg.needle = 1; fg.dir = -1; } if (fg.needle < 0) { fg.needle = 0; fg.dir = 1; }
    if (frand() < dt * 8) burst(fg.x, fg.y, 0xd8f0ff, 1, 1.5f);
    if (in->lmbp) {
        in->lmbp = 0;
        if (fabsf(fg.needle - fg.zc) <= fg.zw / 2) {
            int it = fg.item; giveItem(it, 1, fg.x, fg.y); S.stat[ST_FISH]++; gainXP(it == I_FISH ? 1 : 3, fg.x, fg.y); wearTool();
            int k = -1; for (int q = 0; q < 5; q++) if (FISHREC[q] == it) k = q;
            if (k >= 0) {
                float r = frand(), kg = FISHKG[k] * (0.5f + r * r * 1.6f);
                char b[96];
                if (kg > S.fishRec[k]) { S.fishRec[k] = kg; snprintf(b, sizeof b, "NOWY REKORD! %s: %.1f kg", IT[it].name, kg); setMsgC(b, 0xffd040); sfx_play(SFX_QUEST, 0.7f, 1.3f); }
                else { snprintf(b, sizeof b, "%s: %.1f kg (rekord %.1f kg)", IT[it].name, kg, S.fishRec[k]); setMsgC(b, 0xa0e0ff); }
            }
            burst(fg.x, fg.y, 0xffffff, 12, 2.5f); sfx_play(SFX_BIGSPLASH, 0.7f, 1.2f);
        } else { setMsgC("Ryba się zerwała!", 0xff9080); sfx_play(SFX_SPLASH, 0.6f, 0.7f); }
        fg.on = 0; return;
    }
    if (fg.t <= 0) { setMsgC("Ryba uciekła - za długo czekałeś!", 0xff9080); fg.on = 0; }
}
static void drawFishGame(void) {
    if (!fg.on) return;
    int w = 140, x = SW / 2 - w / 2, y = SH / 2 + 34;
    panel(x - 6, y - 16, w + 12, 36, 0x1a2430);
    textC("Kliknij, gdy wskaźnik jest w zielonym!", SW / 2, y - 12, 1, 0xe0f0ff);
    rect(x, y, w, 10, 0x203040);
    int zx = x + (int)((fg.zc - fg.zw / 2) * w), zw = (int)(fg.zw * w);
    rect(zx, y, zw, 10, 0x3aa040); rect(zx, y, zw, 2, 0x80f080);
    int nx = x + (int)(fg.needle * w);
    rect(nx - 1, y - 3, 3, 16, 0xffffff); rect(nx, y - 3, 1, 16, 0xffe080);
    rect(x, y + 13, (int)(w * clampf(fg.t / 5, 0, 1)), 2, fg.t < 1.5f ? 0xff6040 : 0x80c0ff);
    itemIcon(fg.item == I_LEGENDFISH ? I_LEGENDFISH : I_FISH, x + w + 10, y - 4, 1);
}

/* ---------------- pet names, dog sit, horse gear ---------------- */
static const char *petName(const Mob *m) {
    static const char *DOG[10] = {"Burek", "Azor", "Reksio", "Szarik", "Łatek", "Kropek", "Max", "Luna", "Kajtek", "Pikuś"};
    static const char *CAT[8] = {"Mruczek", "Filemon", "Puszek", "Kicia", "Tygrys", "Miś", "Bonifacy", "Sierściuch"};
    static const char *HORSE[6] = {"Iskra", "Wicher", "Kasztan", "Grom", "Bursztyn", "Płotka"};
    int s = m->seed + (int)(m - S.mob) * 0;
    if (m->type == M_DOG) return DOG[s % 10];
    (void)CAT;   /* cats already get a name tag from v9MobTag */
    if (m->type == M_HORSE && m->tame) return HORSE[s % 6];
    return 0;
}
static void drawPetTags(int icx, int icy) {
    for (int i = 0; i < MAXMOB; i++) {
        Mob *m = &S.mob[i]; if (!m->type) continue;
        const char *n = petName(m); if (!n || hypotf(m->x - S.px, m->y - S.py) > 7 || layerOf(m->y) != layerOf(S.py)) continue;
        char b[40]; snprintf(b, sizeof b, "%s%s", n, (m->flags & MF_SIT) ? " (siad)" : "");
        int sx = (int)(m->x * TS) - icx, sy = (int)(m->y * TS) - icy - 24;
        int w = textLen(b); rectA(sx - w / 2 - 2, sy - 1, w + 4, 10, 0, 110); textS(b, sx - w / 2, sy, 1, 0xffe0f0);
    }
}
static int v13RightClick(int tx, int ty, int reach, float wx, float wy) {
    Slot *s = selSlot(); int item = s->item;
    if (S.riding && (item == I_HORSESHOE || item == I_HORSEARMOR)) {
        int *f = item == I_HORSESHOE ? &S.horseShoe : &S.horseArmor;
        if (*f) { setMsg(item == I_HORSESHOE ? "Twój koń ma już podkowy." : "Twój koń ma już zbroję."); return 1; }
        *f = 1; if (!S.creative) useOne(s); sfx_play(SFX_PLACE_STONE, 0.7f, 1.3f); burst(S.px, S.py, 0xc0c8d0, 12, 2);
        setMsgC(item == I_HORSESHOE ? "Podkowy założone! Koń biega szybciej." : "Zbroja założona! Mniej obrażeń w czasie jazdy.", 0x90ff90); return 1;
    }
    if (item == I_HORSESHOE || item == I_HORSEARMOR) { setMsg("Wsiądź na konia, a potem użyj (PPM)."); return 1; }
    if (item == I_ABYSSKEY) { abyssUseKey(); return 1; }
    Mob *mm = mobAtMouse(wx, wy);
    if (mm && mm->type == M_DOG && !item && hypotf(mm->x - S.px, mm->y - S.py) < 2.8f) {
        int idx = (int)(mm - S.mob);
        if (netMode == NM_CLIENT) { netMobAct(MA_FEED, idx, 0, 0); popup(mm->x, mm->y - 1.1f, "Siad / Chodź!", 0xffffff); } else v9Feed(mm, 0, myId);
        return 1;
    }
    if (!reach || !inW(tx, ty)) return 0;
    int o = S.obj[ty][tx];
    if (o == O_ABYSSALTAR) { abyssAltar(tx, ty); return 1; }
    if (o == O_ABYSSPORTAL) { abyssLeave(); return 1; }
    return v13RightClickObj(o, tx, ty, reach);
}

/* ---------------- the Abyss: a sealed pocket in the caves of region (0,0) ---------------- */
#define AB_X0 30
#define AB_Y0 (CAVE0 + 30)
#define AB_W 160
static int inAbyss(float x, float y) { return x >= AB_X0 && x < AB_X0 + AB_W && y >= AB_Y0 && y < AB_Y0 + AB_W; }
static void abyssEntry(float *x, float *y) { *x = AB_X0 + 14.5f; *y = AB_Y0 + AB_W / 2 + 0.5f; }
static void abyssArena(int *x, int *y) { *x = AB_X0 + 112; *y = AB_Y0 + AB_W / 2; }
static void carveAbyss(void) {
    uint32_t seed = S.worldSeed ^ 0xAB155u;
    int ax, ay; abyssArena(&ax, &ay); float ex, ey; abyssEntry(&ex, &ey);
    for (int y = AB_Y0 - 3; y < AB_Y0 + AB_W + 3; y++) for (int x = AB_X0 - 3; x < AB_X0 + AB_W + 3; x++) {
        if (!inW(x, y)) continue;
        S.ohp[y][x] = 0;
        if (!inAbyss(x, y)) { S.ground[y][x] = G_CAVE; S.obj[y][x] = O_BEDROCK; continue; }
        int lx = x - AB_X0, ly = y - AB_Y0;
        float n = fbm(x * 0.07f, y * 0.07f, seed), m = fbm(x * 0.12f, y * 0.12f, seed + 99);
        float da = hypotf(x - ax, (y - ay) * 1.0f), de = hypotf(x - ex, y - ey);
        float path = fabsf((y - ay) + sinf(x * 0.08f) * 6);   /* a winding path from the entry to the arena */
        S.ground[y][x] = G_CAVE; S.obj[y][x] = O_NONE;
        if (lx < 2 || ly < 2 || lx >= AB_W - 2 || ly >= AB_W - 2) { S.obj[y][x] = O_BEDROCK; continue; }
        if (da < 17) {   /* the arena */
            S.ground[y][x] = da < 15.5f ? G_DUNGEON : G_CAVE;
            if (da > 13 && da < 14.2f && ((int)(atan2f(y - ay, x - ax) * 6 / 3.1416f + 12) % 2 == 0) && fabsf(y - ay) > 2.5f) S.obj[y][x] = O_OBSIDIAN;
            continue;
        }
        if (de < 6) { S.ground[y][x] = G_DUNGEON; continue; }
        if (path < 2.2f) { S.ground[y][x] = G_CAVEMOSS; continue; }
        if (n > 0.66f) { S.ground[y][x] = G_LAVA; continue; }
        if (n > 0.6f) { S.obj[y][x] = O_OBSIDIAN; continue; }
        if (m > 0.62f) { S.obj[y][x] = O_CAVEROCK; continue; }
        uint32_t h = hash2(x, y, seed);
        if (h % 100 < 3) S.obj[y][x] = O_ABYSSORE;
        else if (h % 400 < 3) S.obj[y][x] = O_RUBY;
        else if (h % 100 < 6) S.obj[y][x] = O_STALAG;
        else if (h % 300 < 2) S.obj[y][x] = O_BONES;
    }
    /* anything the region generator put here (a dungeon, chests) is swallowed by the Abyss */
    for (int k = 0; k < S.nst; k++) if (S.st[k].x >= AB_X0 - 24 && S.st[k].x < AB_X0 + AB_W + 24 && S.st[k].y >= AB_Y0 - 24 && S.st[k].y < AB_Y0 + AB_W + 24) { S.st[k].type = SR_RUINS; S.st[k].found = 1; }
    for (int i = 0; i < MAXCHEST; i++) if (S.chest[i].used && inAbyss(S.chest[i].x, S.chest[i].y)) S.chest[i].used = 0;
    S.obj[ay][ax] = O_ABYSSALTAR;
    S.obj[(int)ey][(int)ex - 4] = O_ABYSSPORTAL;
    for (int k = 0; k < 4; k++) S.obj[(int)ey - 3 + k * 2][(int)ex - 2] = O_TORCH;
    S.abyssGen = 1;
}
static void abyssEnsure(void) {   /* host: older worlds get the Abyss once */
    if (netMode == NM_CLIENT || S.abyssGen) return;
    if (!S.regionGen[0][0]) return;   /* genRegion carves it when (0,0) is made */
    carveAbyss();
    if (netMode == NM_HOST) netRegionGenerated(0, 0);
}
static void abyssUseKey(void) {
    if (S.py < CAVE0) { setMsgC("Klucz działa tylko głęboko w jaskini.", 0xffb080); return; }
    if (inAbyss(S.px, S.py)) { setMsg("Już jesteś w Otchłani."); return; }
    if (netMode != NM_CLIENT) { if (!S.regionGen[0][0]) genRegion(0, 0); abyssEnsure(); if (netMode == NM_HOST) netRegionGenerated(0, 0); }
    float x, y; abyssEntry(&x, &y);
    burst(S.px, S.py, 0x8020c0, 30, 4); sfx_play(SFX_BOSSAPPEAR, 0.7f, 0.6f);
    standUp(); S.px = x; S.py = y; S.caveCd = 2; shake = 0.4f;
    burst(S.px, S.py, 0xff4020, 30, 4);
    setMsgC("OTCHŁAŃ. Idź na wschód do ołtarza... jeśli się odważysz.", 0xff6040);
    if (netMode != NM_NONE) netChatSend("wkroczył do Otchłani!");
}
static void abyssLeave(void) {
    float x = S.hasBed ? S.bedX + 0.5f : S.spawnX, y = S.hasBed ? S.bedY + 1.5f : S.spawnY;
    if (!boxFree(x, y, 0.3f, 0)) { int tx, ty; if (freeTileNear((int)x, (int)y, &tx, &ty)) { x = tx + 0.5f; y = ty + 0.5f; } }
    burst(S.px, S.py, 0x8020c0, 24, 3); S.px = x; S.py = y; S.caveCd = 2; sfx_play(SFX_TAME, 0.7f, 0.7f);
    setMsgC("Portal przeniósł cię do domu.", 0x90e0ff);
}
static void abyssAltar(int tx, int ty) {
    if (countMob(M_ABYSSLORD)) { setMsg("Władca Otchłani już tu jest!"); return; }
    if (anyBoss()) { setMsg("Najpierw pokonaj innego bossa."); return; }
    if (netMode == NM_CLIENT) { netMobAct(MA_BOSS, M_ABYSSLORD, tx + 0.5f, ty - 5.5f); return; }
    Mob *b = spawnBossT(M_ABYSSLORD, tx + 0.5f, ty - 5.5f);
    if (b) { sfx_play(SFX_BOSSAPPEAR, 1, 0.6f); shake = 1.0f; broadcastChat("WŁADCA OTCHŁANI SIĘ BUDZI!", 0xff4020); setMsgC("WŁADCA OTCHŁANI SIĘ BUDZI!", 0xff4020); addRing(tx + 0.5f, ty, 8, 1.2f, 0xff3010); }
}
static int abyssSpawnType(float x, float y, int t) {
    if (!inAbyss(x, y)) return t;
    float r = frand();
    return r < 0.45f ? M_DEMON : r < 0.8f ? M_SHADE : M_CAVESPIDER;
}
static void abyssDarkness(void) {   /* a red glow over everything while inside */
    if (!inAbyss(S.px, S.py)) return;
    float p = sinf(gtime * 1.3f) * 0.5f + 0.5f;
    rectA(0, 0, SW, SH, 0x400808, 40 + (int)(p * 20));
    for (int k = 0; k < 26; k++) { uint32_t h = hash2(k, 77, 5); int x = (int)fmodf((h % SW) + sinf(gtime * 0.7f + k) * 12, SW), y = (int)fmodf((h >> 8) % SH - gtime * (10 + h % 12) + 10 * SH, SH); rect(x, y, 1 + (h & 1), 1 + (h & 1), k & 1 ? 0xff7020 : 0xffc040); }
}

/* ---------------- the Abyss Lord ---------------- */
static struct { float x, y, t; } metr[6];
static int abyssLordTick(Mob *m, float dt, int npid, float npx, float npy, float dist, float *mx, float *my, float *sp) {
    (void)mx; (void)my;
    float maxhp = m->hx > 0 ? m->hx : MI[m->type].hp; int p2 = m->hp < maxhp * 0.5f, p3 = m->hp < maxhp * 0.2f;
    float dx = npx - m->x, dy = npy - m->y;
    if (p2) *sp *= 1.25f;
    if (frand() < dt * (p2 ? 20 : 8)) burst(m->x + frand() * 3 - 1.5f, m->y - frand() * 3, frand() < 0.5f ? 0xff5010 : 0x8020c0, 1, 1.5f);
    /* fireball fan */
    m->t1 -= dt;
    if (m->t1 <= 0 && dist < 16) {
        m->t1 = p3 ? 1.3f : p2 ? 1.8f : 2.4f; float a0 = atan2f(dy, dx); int n = p2 ? 7 : 5;
        for (int k = 0; k < n; k++) { float a = a0 + (k - (n - 1) / 2.f) * 0.16f; enemyShot(m->x, m->y - 1.6f, m->x + cosf(a), m->y - 1.6f + sinf(a), 8.5f, 16, PJ_FIRE); }
        sfxAt(SFX_CAST_FIRE, m->x, m->y, 1.0f, 0.6f);
    }
    /* meteors: marked circles that explode a moment later */
    m->t2 -= dt;
    if (m->t2 <= 0 && dist < 18) {
        m->t2 = p2 ? 4.5f : 7.0f; int n = p2 ? 5 : 3;
        for (int k = 0; k < n; k++) for (int q = 0; q < 6; q++) if (metr[q].t <= 0) { metr[q].x = npx + (k ? (frand() - 0.5f) * 7 : 0); metr[q].y = npy + (k ? (frand() - 0.5f) * 7 : 0); metr[q].t = 1.4f + k * 0.15f; break; }
        sfxAt(SFX_ROAR, m->x, m->y, 1.0f, 0.45f);
    }
    for (int q = 0; q < 6; q++) if (metr[q].t > 0) {
        metr[q].t -= dt;
        if (metr[q].t <= 0) {
            float x = metr[q].x, y = metr[q].y;
            burst(x, y, 0xff6010, 26, 5); burst(x, y, 0x401010, 12, 3); addRing(x, y, 2.4f, 0.5f, 0xff8030); shake = 0.35f; sfxAt(SFX_BREAKSTONE, x, y, 1.0f, 0.5f);
            if (playerDeadT <= 0 && hypotf(S.px - x, S.py - y) < 2.2f) { setDmgSrc("Meteor Władcy Otchłani"); netDamage(myId, 26 * DIFF_DMG[S.diff], x, y, 4); }
            if (netMode == NM_HOST) for (int p = 1; p < MAXP; p++) if (NP[p].active && NP[p].hp > 0 && hypotf(NP[p].x - x, NP[p].y - y) < 2.2f) netDamage(p, 26 * DIFF_DMG[S.diff], x, y, 4);
        }
    }
    /* fire nova (phase 2) */
    if (p2) { m->scared -= dt; if (m->scared <= 0) { m->scared = p3 ? 3.5f : 5.5f; int n = 22; float off = frand();
        for (int k = 0; k < n; k++) { float a = off + k * 6.283f / n; enemyShot(m->x, m->y - 1.2f, m->x + cosf(a), m->y - 1.2f + sinf(a), 6.0f, 14, (k & 1) ? PJ_FIRE : PJ_POISON); }
        shake = 0.5f; sfxAt(SFX_CAST_FIRE, m->x, m->y, 1.0f, 0.4f); } }
    /* blink behind the target */
    m->wt -= dt;
    if (m->wt <= 0 && dist > 5) {
        m->wt = p2 ? 7 : 11;
        float a = frand() * 6.283f, nx = npx + cosf(a) * 4, ny = npy + sinf(a) * 4;
        if (inAbyss(nx, ny) && boxFree(nx, ny, 0.8f, 1)) { burst(m->x, m->y - 1, 0x6010a0, 30, 4); m->x = nx; m->y = ny; burst(m->x, m->y - 1, 0x6010a0, 30, 4); sfxAt(SFX_ZAP, m->x, m->y, 1, 0.5f); }
    }
    /* minions */
    m->cd -= 0; if (frand() < dt / (p2 ? 7 : 11)) bossSummon(m, frand() < 0.6f ? M_DEMON : M_SHADE, p2 ? 2 : 1);
    (void)npid;
    return 0;   /* normal walking + melee also apply */
}
static void abyssLordKilled(Mob *m) {
    (void)m;
    S.abyssBoss = 1;
    broadcastChat("WŁADCA OTCHŁANI POKONANY! Deepwild ukończone!", 0xffd040);
    setMsgC("WŁADCA OTCHŁANI POKONANY! Ukończyłeś Deepwild!", 0xffd040);
    sfx_play(SFX_QUEST, 1, 0.8f); sfx_play(SFX_DISCOVER, 1, 1);
    for (int q = 0; q < 6; q++) metr[q].t = 0;
}
static void drawMeteorMarks(int icx, int icy) {
    for (int q = 0; q < 6; q++) if (metr[q].t > 0) {
        int cx = (int)(metr[q].x * TS) - icx, cy = (int)(metr[q].y * TS) - icy; float f = 1 - clampf(metr[q].t / 1.4f, 0, 1);
        int R = (int)(2.2f * TS);
        ellipseA(cx, cy, (int)(R * f), (int)(R * f * 0.6f), 0xff3010, 70);
        for (int k = 0; k < 48; k++) { float a = k * 0.1309f; px(cx + (int)(cosf(a) * R), cy + (int)(sinf(a) * R * 0.6f), 0xff5020); }
        int my = cy - (int)((1 - f) * 120); rect(cx - 3, my - 3, 7, 7, 0xff8020); rect(cx - 2, my - 2, 5, 5, 0xffe080);   /* the falling rock */
    }
}
/* procedural drawing - big horned demon with wings, burning eyes and a flaming aura */
static int drawAbyssLord(Mob *m, int icx, int icy) {
    if (m->type != M_ABYSSLORD) return 0;
    int cx = (int)(m->x * TS) - icx, by = (int)(m->y * TS) - icy + 4;
    float maxhp = m->hx > 0 ? m->hx : MI[m->type].hp; int p2 = m->hp < maxhp * 0.5f;
    float t = gtime, pu = sinf(t * (p2 ? 7 : 3.5f)) * 0.5f + 0.5f, fl = sinf(t * 4) ;
    int hurt = m->hurt > 0;
    ellipseA(cx, by - 2, 26, 7, 0, 130);
    ellipseA(cx, by - 26, 34 + (int)(pu * 6), 30 + (int)(pu * 4), p2 ? 0xff2010 : 0x8020c0, 35 + (int)(pu * 30));
    int top = by - 64 + (int)(sinf(t * 2) * 2);
    /* wings */
    for (int side = -1; side <= 1; side += 2) {
        for (int k = 0; k < 30; k++) {
            int wx = cx + side * (10 + k), wy0 = top + 18 - k / 2 - (int)(fl * k / 5), wy1 = top + 22 + k / 3;
            for (int y = wy0; y < wy1 + (30 - k) / 2; y++) px(wx, y, mixc(0x2a0a18, 0x601020, (k * 255) / 30));
            if (k % 7 == 0) for (int y = wy0; y < wy1 + (30 - k) / 2; y++) px(wx, y, 0x180410);
        }
    }
    uint32_t body = hurt ? 0xffffff : p2 ? 0x5a1418 : 0x3a1028, dark = hurt ? 0xe0e0e0 : 0x1a0610, hi = hurt ? 0xffffff : p2 ? 0x8a2a20 : 0x5a2048;
    /* legs */
    rect(cx - 12, by - 18, 8, 16, dark); rect(cx + 4, by - 18, 8, 16, dark); rect(cx - 14, by - 4, 11, 4, 0x100408); rect(cx + 3, by - 4, 11, 4, 0x100408);
    /* body */
    ellipseA(cx, top + 34, 17, 20, body, 255); ellipseA(cx - 5, top + 28, 9, 11, hi, 120); ellipseA(cx + 6, top + 40, 10, 12, dark, 120);
    /* glowing chest rune */
    { uint32_t rc = mixc(0xff6010, 0xffe080, (int)(pu * 255)); rect(cx - 1, top + 26, 3, 12, rc); rect(cx - 5, top + 30, 11, 3, rc); ellipseA(cx, top + 31, 7, 7, rc, 50); }
    /* arms + claws */
    int sw = (int)(sinf(t * 3) * 3);
    rect(cx - 24, top + 22 + sw, 8, 22, body); rect(cx + 16, top + 22 - sw, 8, 22, body);
    for (int k = 0; k < 3; k++) { rect(cx - 25 + k * 3, top + 44 + sw, 2, 4, 0xe8e0d0); rect(cx + 16 + k * 3, top + 44 - sw, 2, 4, 0xe8e0d0); }
    /* flaming sword in the right hand */
    for (int k = 0; k < 30; k++) { int x = cx + 22 + k / 4, y = top + 44 - sw - k; rect(x, y, 3, 1, mixc(0x404050, 0xa0a8b8, k * 8)); if (hash2(k, (int)(t * 12), 3) % 3 == 0) px(x + 1 + (int)(hash2(k, (int)(t * 9), 5) % 5) - 2, y - 1, k & 1 ? 0xff8020 : 0xffe060); }
    rect(cx + 18, top + 42 - sw, 12, 3, 0x8a6a20);
    /* head + horns */
    ellipseA(cx, top + 10, 11, 10, body, 255); ellipseA(cx - 3, top + 7, 5, 4, hi, 120);
    for (int k = 0; k < 14; k++) { int hx = k < 7 ? k : 7 + (k - 7) / 2; px(cx - 8 - hx, top + 4 - k, 0xd8ccb0); px(cx - 7 - hx, top + 4 - k, 0xb8a888); px(cx + 8 + hx, top + 4 - k, 0xd8ccb0); px(cx + 7 + hx, top + 4 - k, 0xb8a888); }
    /* burning eyes */
    uint32_t ec = p2 ? 0xffffff : 0xffb020; rect(cx - 6, top + 9, 4, 2, ec); rect(cx + 3, top + 9, 4, 2, ec);
    ellipseA(cx - 4, top + 10, 4, 3, 0xff6010, 80); ellipseA(cx + 5, top + 10, 4, 3, 0xff6010, 80);
    rect(cx - 4, top + 15, 9, 2, 0x100408); for (int k = 0; k < 4; k++) px(cx - 3 + k * 2, top + 15, 0xf0e8d8);
    /* fire crown in phase 2 */
    if (p2) for (int k = 0; k < 9; k++) { int x = cx - 8 + k * 2, h = 3 + (int)(hash2(k, (int)(t * 10), 9) % 6); for (int y = 0; y < h; y++) px(x, top - 1 - y, y < h / 2 ? 0xff6010 : 0xffd040); }
    return 1;
}
