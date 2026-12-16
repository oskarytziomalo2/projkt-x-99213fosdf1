/* ================= 6.0 UI: map markers, grave compass, chest names, graphics settings, combat HUD ================= */

/* ---------------- map markers ---------------- */
static const uint32_t MARKC[6] = {0xff5050, 0x50a0ff, 0x60e060, 0xffd040, 0xd070ff, 0xffffff};
static int markEdit = -1; static char markBuf[18];
static int mapToWorld(int mx, int my, int *wx, int *wy) {
    if (mx < mapT.x0 || my < mapT.y0 || mx >= mapT.x0 + mapT.M || my >= mapT.y0 + mapT.M) return 0;
    *wx = mapT.VX0 + (mx - mapT.x0) * mapT.VW / mapT.M; *wy = mapT.Y0 + mapT.VY0 + (my - mapT.y0) * mapT.VW / mapT.M; return 1;
}
static int worldToMap(float wx, float wy, int *mx, int *my) {
    if (layerOf(wy) != layerOf(mapT.Y0 ? CAVE0 : 0)) return 0;
    float lx = wx - mapT.VX0, ly = wy - mapT.Y0 - mapT.VY0;
    if (lx < 0 || ly < 0 || lx >= mapT.VW || ly >= mapT.VW) return 0;
    *mx = mapT.x0 + (int)(lx * mapT.M / mapT.VW); *my = mapT.y0 + (int)(ly * mapT.M / mapT.VW); return 1;
}
static int markAt(int mx, int my) {
    for (int i = 0; i < 16; i++) if (S.marks[i].used) { int x, y; if (worldToMap(S.marks[i].x + 0.5f, S.marks[i].y + 0.5f, &x, &y) && abs(mx - x) <= 4 && my - y <= 2 && y - my <= 9) return i; }
    return -1;
}
static int mapMarkersInput(Input *in) {
    if (markEdit >= 0) {   /* typing a name */
        textEdit(in, markBuf, sizeof markBuf, 0);
        if (in->pressed[K_ENTER]) { snprintf(S.marks[markEdit].name, sizeof S.marks[markEdit].name, "%s", markBuf[0] ? markBuf : "Znacznik"); S.markTrack = markEdit + 1; markEdit = -1; sfx_play(SFX_CLICK, 0.8f, 1.2f); }
        else if (in->pressed[K_ESC]) { if (!S.marks[markEdit].name[0]) S.marks[markEdit].used = 0; markEdit = -1; }
        return 1;
    }
    static int downX, downY;
    if (in->lmbp) { downX = in->mx; downY = in->my; }
    int k = markAt(in->mx, in->my);
    if (in->rmbp) {
        if (k >= 0) { S.marks[k].used = 0; if (S.markTrack == k + 1) S.markTrack = 0; sfx_play(SFX_BREAKPLANT, 0.6f, 1.3f); return 0; }
        int wx, wy; if (!mapToWorld(in->mx, in->my, &wx, &wy)) return 0;
        int slot = -1; for (int i = 0; i < 16; i++) if (!S.marks[i].used) { slot = i; break; }
        if (slot < 0) { setMsg("Masz już 16 znaczników - usuń któryś (PPM na znaczniku)."); return 0; }
        memset(&S.marks[slot], 0, sizeof S.marks[slot]); S.marks[slot].used = 1; S.marks[slot].x = (int16_t)wx; S.marks[slot].y = (int16_t)wy; S.marks[slot].col = (uint8_t)(slot % 6);
        markEdit = slot; markBuf[0] = 0; sfx_play(SFX_CLICK, 0.8f, 1); return 1;
    }
    if (!in->lmb && in->lmbp == 0 && k >= 0 && 0) {}
    static int wasDown; if (wasDown && !in->lmb && abs(in->mx - downX) < 3 && abs(in->my - downY) < 3 && k >= 0) { S.markTrack = S.markTrack == k + 1 ? 0 : k + 1; sfx_play(SFX_CLICK, 0.8f, 1.4f); }
    wasDown = in->lmb;
    return 0;
}
static void drawPin(int x, int y, uint32_t c, int big) {
    int h = big ? 9 : 7;
    for (int j = 0; j < h; j++) { int w = j < 4 ? 3 - (j == 0) : (h - j) / 2; rect(x - w, y - h + j, w * 2 + 1, 1, j < 4 ? c : mixc(c, 0, 80)); }
    px(x, y - h + 1, 0xffffff); rectO(x - 3, y - h, 7, 4, 0x101010);
}
static void mapMarkersDraw(void) {
    for (int i = 0; i < 16; i++) if (S.marks[i].used) {
        int x, y; if (!worldToMap(S.marks[i].x + 0.5f, S.marks[i].y + 0.5f, &x, &y)) continue;
        int tr = S.markTrack == i + 1;
        drawPin(x, y, MARKC[S.marks[i].col % 6], tr);
        if (tr && ((int)(gtime * 3) & 1)) rectO(x - 5, y - 12, 11, 14, 0xffffff);
        if (S.marks[i].name[0]) { int w = textLen(S.marks[i].name); rectA(x - w / 2 - 2, y - 20, w + 4, 9, 0, 150); textC(S.marks[i].name, x, y - 19, 1, MARKC[S.marks[i].col % 6]); }
    }
    if (S.lastGraveOn) { int x, y; if (worldToMap(S.lastGraveX + 0.5f, S.lastGraveY + 0.5f, &x, &y)) { rect(x - 1, y - 5, 3, 9, 0xe0e0e0); rect(x - 3, y - 3, 7, 2, 0xe0e0e0); textC("Twój grób", x, y - 15, 1, 0xffffff); } }
    int bx = mapT.x0, by = mapT.y0 + 4;
    if (markEdit >= 0) {
        rectA(bx, by - 2, mapT.M, 14, 0, 200); rectO(bx, by - 2, mapT.M, 14, 0xffe080);
        char b[64]; snprintf(b, sizeof b, "Nazwa znacznika: %s%s   (Enter - zapisz)", markBuf, ((int)(gtime * 2) & 1) ? "_" : ""); text(b, bx + 4, by + 1, 0xffffff);
    } else { int hm = -1; for (int i = 0; i < 16; i++) if (S.marks[i].used) hm = i; if (hm >= 0) { rectA(bx, by - 2, mapT.M, 11, 0, 120); text("LPM na znaczniku - prowadź   PPM - usuń", bx + 4, by, 0xb0a890); } }
}

/* ---------------- compass arrows on screen (tracked marker + your grave) ---------------- */
static void compassTo(float tx, float ty, const char *name, uint32_t c, int k) {
    int otherLayer = layerOf(ty) != layerOf(S.py);
    float py = S.py, wy = ty; if (otherLayer) { if (ty >= CAVE0) wy -= CAVE0; if (py >= CAVE0) py -= CAVE0; }
    float dx = tx - S.px, dy = wy - py, d = hypotf(dx, dy);
    int sx = (int)(tx * TS - camx), sy = (int)(wy * TS - camy) - (otherLayer ? 0 : 0);
    char b[48];
    if (!otherLayer && sx > 8 && sx < SW - 8 && sy > 20 && sy < SH - 40) {   /* visible: a bobbing pin above it */
        int bob = (int)(sinf(gtime * 4) * 2); drawPin(sx, sy - 14 + bob, c, 1);
        textC(name, sx, sy - 34 + bob, 1, c); return;
    }
    float a = atan2f(dy, dx), ca = cosf(a), sa = sinf(a);
    float ex = SW / 2 + ca * (SW / 2 - 40), ey = SH / 2 + sa * (SH / 2 - 46);
    if (ey < 50) ey = 50; if (ey > SH - 70) ey = SH - 70;
    int x = (int)ex, y = (int)ey + k * 0;
    for (int i = 0; i < 9; i++) { float t = i / 8.f; int w = (int)((1 - t) * 5); int px0 = x + (int)(ca * (i - 4)), py0 = y + (int)(sa * (i - 4));
        for (int q = -w; q <= w; q++) px(px0 + (int)(-sa * q), py0 + (int)(ca * q), i > 6 ? 0xffffff : c); }
    snprintf(b, sizeof b, "%s %dm%s", name, (int)d, otherLayer ? (ty >= CAVE0 ? " (jaskinia)" : " (powierzchnia)") : "");
    int tw = textLen(b), lx = x - (int)(ca * 18) - tw / 2, ly = y - (int)(sa * 14) - 4;
    if (lx < 4) lx = 4; if (lx + tw > SW - 4) lx = SW - 4 - tw;
    rectA(lx - 2, ly - 1, tw + 4, 10, 0, 140); text(b, lx, ly, c);
}
static float graveCheckT;
static void drawChestLabels(void);
static void drawCompass(void) {
    drawChestLabels();
    if (S.lastGraveOn && (graveCheckT -= 1 / 60.f) <= 0) {
        graveCheckT = 1;
        if (!inW(S.lastGraveX, S.lastGraveY) || (S.obj[S.lastGraveY][S.lastGraveX] != O_GRAVE && hypotf(S.lastGraveX - S.px, S.lastGraveY - S.py) < 30)) S.lastGraveOn = 0;
    }
    int k = 0;
    if (S.lastGraveOn) compassTo(S.lastGraveX + 0.5f, S.lastGraveY + 0.5f, "Grób", 0xe8e8e8, k++);
    int m = S.markTrack - 1;
    if (m >= 0 && m < 16 && S.marks[m].used) compassTo(S.marks[m].x + 0.5f, S.marks[m].y + 0.5f, S.marks[m].name[0] ? S.marks[m].name : "Znacznik", MARKC[S.marks[m].col % 6], k++);
}

/* ---------------- chest names and quick deposit ---------------- */
static int chestNaming; static char chestNameBuf[14];
static void chestNameSend(int c) {
    if (netMode == NM_NONE || c < 0) return;
    WBuf b; wb_init(&b, MSG_CHESTNAME); wb_u16(&b, S.chest[c].x); wb_u16(&b, S.chest[c].y); wb_put(&b, S.chestName[c], 14);
    if (netMode == NM_HOST) netBroadcast(&b, 1, -1); else netSendTo(0, &b, 1);
}
static void netRecvChestName(RBuf *r, int from) {
    int x = rb_u16(r), y = rb_u16(r); char nm[14]; rb_get(r, nm, 14); nm[13] = 0;
    int c = chestAt(x, y); if (c < 0 && netMode == NM_CLIENT) { c = chestNew(x, y); if (c >= 0) S.chest[c].looted = 1; } if (c < 0) return;
    memcpy(S.chestName[c], nm, 14);
    if (netMode == NM_HOST) { WBuf b; wb_init(&b, MSG_CHESTNAME); wb_u16(&b, x); wb_u16(&b, y); wb_put(&b, nm, 14); netBroadcast(&b, 1, from); }
}
static void chestNameUI(Input *in) {
    int c = openChest; if (c < 0) { chestNaming = 0; return; }
    if (chestNaming) {
        textEdit(in, chestNameBuf, sizeof chestNameBuf, 0);
        rect(306, 30, 220, 14, 0x101010); rectO(306, 30, 220, 14, 0xffe080);
        char b[40]; snprintf(b, sizeof b, "%s%s", chestNameBuf, ((int)(gtime * 2) & 1) ? "_" : ""); text(b, 310, 33, 0xffffff);
        if (uiBtn(in, "OK", 530, 29, 40, 16, 0x3a7a34, 1) || in->pressed[K_ENTER]) { memcpy(S.chestName[c], chestNameBuf, 14); S.chestName[c][13] = 0; chestNaming = 0; chestNameSend(c); sfx_play(SFX_CLICK, 0.8f, 1.2f); }
        if (in->pressed[K_ESC]) chestNaming = 0;   /* Esc: cancel the name, the chest stays open */
        in->pressed[K_ESC] = in->pressed['E'] = in->pressed[K_TAB] = in->pressed['C'] = in->pressed['K'] = 0;   /* typing must not close the chest */
        return;
    }
    text(S.chestName[c][0] ? S.chestName[c] : "Skrzynia", 306, 34, 0xffe080);
    if (uiBtn(in, S.chestName[c][0] ? "Zmień nazwę" : "Nazwij", 470, 30, 100, 16, 0x4a4a5a, 1)) { chestNaming = 1; memcpy(chestNameBuf, S.chestName[c], 14); }
}
static void chestDepositMatching(void) {
    int c = openChest; if (c < 0) return;
    int moved = 0;
    for (int i = 9; i < NINV; i++) {
        Slot *s = &INV(i); if (!s->item) continue;
        int has = 0; for (int k = 0; k < 18; k++) if (S.chest[c].s[k].item == s->item) has = 1;
        if (!has) continue;
        int before = s->cnt; moveStack(s, SLOT_CHEST, SLOT_CHEST + 18); moved += before - (s->item ? s->cnt : 0);
    }
    char b[64]; if (moved) snprintf(b, sizeof b, "Przeniesiono %d przedmiotów do skrzyni.", moved); else snprintf(b, sizeof b, "Nic nie pasuje do tej skrzyni.");
    setMsgC(b, moved ? 0x90ff90 : 0xc0b8a0); if (moved) sfx_play(SFX_BAG, 0.7f, 1.1f);
}
/* names float above chests close by */
static void drawChestLabels(void) {
    int icx = (int)floorf(camx), icy = (int)floorf(camy);
    for (int c = 0; c < MAXCHEST; c++) {
        if (!S.chest[c].used || !S.chestName[c][0]) continue;
        float dx = S.chest[c].x + 0.5f - S.px, dy = S.chest[c].y + 0.5f - S.py; if (dx * dx + dy * dy > 36) continue;
        int x = S.chest[c].x * TS - icx + 8, y = S.chest[c].y * TS - icy - 8, w = textLen(S.chestName[c]);
        rectA(x - w / 2 - 2, y - 1, w + 4, 10, 0, 150); textC(S.chestName[c], x, y, 1, 0xffe8a0);
    }
}

/* ---------------- graphics settings ---------------- */
static void saveSettings(void);
static void applyBrightness(void) {
    if (optBright == 100) return;
    static uint8_t lut[256]; static int lutFor = -1;
    if (lutFor != optBright) { lutFor = optBright; float g = optBright / 100.f; for (int v = 0; v < 256; v++) { float x = powf(v / 255.f, 1 / g) * (0.85f + 0.15f * g); lut[v] = (uint8_t)(clampf(x, 0, 1) * 255); } }
    for (int i = 0; i < SW * SH; i++) { uint32_t c = FB[i]; FB[i] = (uint32_t)lut[(c >> 16) & 255] << 16 | (uint32_t)lut[(c >> 8) & 255] << 8 | lut[c & 255]; }
}
static int toggleRow(Input *in, const char *label, const char *desc, int *v, int x, int y) {
    text(label, x, y + 4, 0xffffff); text(desc, x, y + 15, 0x8a8478);
    int bx = x + 250, hv = in->mx >= bx && in->mx < bx + 70 && in->my >= y && in->my < y + 20;
    rect(bx, y + 2, 70, 18, *v ? (hv ? 0x3a8a3a : 0x2e6e2e) : (hv ? 0x5a3a3a : 0x4a2e2e)); rectO(bx, y + 2, 70, 18, *v ? 0x80e080 : 0xa06060);
    textC(*v ? "WŁĄCZONE" : "wyłączone", bx + 35, y + 7, 1, 0xffffff);
    if (hv && in->lmbp) { *v = !*v; saveSettings(); sfx_play(SFX_CLICK, 0.8f, 1); return 1; }
    return 0;
}
static void drawGfxPanel(Input *in) {
    rectA(0, 0, SW, SH, 0, 120);
    int X = 120, Y = 18, W = SW - 240, H = SH - 36;
    fancyPanel(X, Y, W, H);
    textC("USTAWIENIA GRAFIKI", SW / 2, Y + 8, 2, 0xffd870);
    int x = X + 18, y = Y + 34;
    /* quality */
    text("Jakość grafiki", x, y + 4, 0xffffff); text("szybkość lub wygląd", x, y + 15, 0x8a8478);
    for (int k = 0; k < 4; k++) { int bx = x + 180 + k * 54, sel = gfxLevel == k, hv = in->mx >= bx && in->mx < bx + 50 && in->my >= y && in->my < y + 20;
        rect(bx, y + 2, 50, 18, sel ? 0x6a5426 : hv ? 0x3a3020 : 0x2a241a); rectO(bx, y + 2, 50, 18, sel ? 0xffd060 : 0x5a4a30);
        textC(GFXNAME[k], bx + 25, y + 7, 1, sel ? 0xffe080 : 0xc8b898);
        if (hv && in->lmbp && !sel) { gfxLevel = k; saveSettings(); sfx_play(SFX_CLICK, 0.8f, 1); } }
    y += 30;
    /* brightness slider */
    text("Jasność", x, y + 4, 0xffffff); char b[16]; snprintf(b, sizeof b, "%d%%", optBright); text(b, x + 70, y + 4, 0xffe080);
    { int sx = x + 180, sw = 210, sy = y + 8; rect(sx, sy, sw, 4, 0x141210); rectO(sx - 1, sy - 1, sw + 2, 6, 0x5a4a30);
      int kx = sx + (optBright - 50) * sw / 100; rect(sx, sy, kx - sx, 4, 0xc0a050); rect(kx - 3, sy - 5, 7, 14, 0xffe080); rectO(kx - 3, sy - 5, 7, 14, 0x403010);
      static int drag; if (in->lmbp && in->mx >= sx - 6 && in->mx <= sx + sw + 6 && in->my >= sy - 8 && in->my <= sy + 12) drag = 1; if (!in->lmb) { if (drag) saveSettings(); drag = 0; }
      if (drag) { int v = 50 + (in->mx - sx) * 100 / sw; optBright = v < 50 ? 50 : v > 150 ? 150 : v; }
      if (uiBtn(in, "100%", sx + sw + 8, y + 1, 40, 16, 0x4a4a5a, 1)) { optBright = 100; saveSettings(); } }
    y += 30;
    rect(x, y, W - 36, 1, 0x4a3a24); y += 6;
    toggleRow(in, "Pyłki i spadające liście", "drobinki w powietrzu (Wysoka i Ultra)", &optPollen, x, y); y += 30;
    toggleRow(in, "Mgła", "poranna mgła i mgła w deszczu", &optFog, x, y); y += 30;
    toggleRow(in, "Cienie chmur", "chmury przesuwające się po ziemi", &optClouds, x, y); y += 30;
    toggleRow(in, "Świecenie magii", "blask czarów, bossów i iskier", &optGlow, x, y); y += 30;
    toggleRow(in, "Opady i burze piaskowe", "deszcz, śnieg i piasek na ekranie", &optRainFx, x, y); y += 30;
    text("Słaby komputer? Ustaw Niską jakość i wyłącz efekty powyżej.", x, y + 4, 0x9a9488);
    if (btn(in, "Gotowe", SW / 2, Y + H - 18, 140) || in->pressed[K_ESC]) { gfxPanel = 0; saveSettings(); in->pressed[K_ESC] = 0; }
}

/* ---------------- 6.0.4: beginner tasks (a short guide before the main quests make sense) ---------------- */
/* S.tutDone bits: 1 finished/skipped, 2 opened the backpack, 4 drank, 8 ate */
typedef struct { const char *title, *hint; int reward, rn; } TutStep;
static const TutStep TUT[] = {
    {"Rozejrzyj się", "Chodź klawiszami W A S D. Shift - bieg.", I_APPLE, 2},
    {"Zetnij drzewo", "Podejdź do drzewa i przytrzymaj LPM.", I_APPLE, 2},
    {"Otwórz plecak", "Naciśnij E albo Tab, żeby zobaczyć plecak.", I_TORCH, 2},
    {"Zrób stół warsztatowy", "Naciśnij C (crafting) i zrób Stół warsztatowy.", I_WOOD, 6},
    {"Napij się wody", "Kliknij LPM na wodzie, gdy stoisz obok.", I_BREAD, 1},
    {"Zjedz coś", "Weź jedzenie do ręki (1-9) i kliknij PPM.", I_COOKED, 2},
    {"Zrób pochodnię", "Drewno + węgiel. Pochodnie odstraszają ciemność.", I_COAL, 4},
    {"Postaw łóżko", "Łóżko (PPM) to twój punkt odrodzenia i sen w nocy.", I_EMERALD, 2},
    {"Pokonaj potwora", "LPM - atak. Spacja - unik. Szybkie ciosy mieczem to combo!", I_EMERALD, 3},
};
#define NTUT ((int)(sizeof TUT / sizeof TUT[0]))
static const char *TUT_TOUCH[] = {"Przesuń palcem po lewej stronie ekranu. Daleko - bieg.", "Stań przy drzewie i przytrzymaj przycisk Atak.", "Stuknij przycisk Plecak.",
    "Stuknij Craft i zrób Stół warsztatowy.", "Stań przy wodzie i stuknij wodę.", "Wybierz jedzenie na pasku i stuknij je jeszcze raz.", "Drewno + węgiel. Pochodnie odstraszają ciemność.",
    "Postaw łóżko (Użyj). To twój punkt odrodzenia.", "Atak - bij. Unik - odskok. Szybkie ciosy mieczem to combo!"};
static const char *tutHint(int k) { return touchUsed ? TUT_TOUCH[k] : TUT[k].hint; }
static float tutStartX, tutStartY; static int tutStartSet;
static int tutCheck(int k) {
    switch (k) {
    case 0: if (!tutStartSet) { tutStartSet = 1; tutStartX = S.px; tutStartY = S.py; } return hypotf(S.px - tutStartX, S.py - tutStartY) > 6;
    case 1: return S.stat[ST_WOOD] >= 1;
    case 2: return (S.tutDone & 2) != 0;
    case 3: return S.crafted[I_WORKBENCH] || countItem(I_WORKBENCH) > 0;
    case 4: return (S.tutDone & 4) != 0;
    case 5: return (S.tutDone & 8) != 0;
    case 6: return S.crafted[I_TORCH] || countItem(I_TORCH) > 2;
    case 7: return S.hasBed;
    case 8: return S.stat[ST_KILLS] >= 1;
    }
    return 1;
}
static float tutFlash;
static void tutorialTick(void) {
    if (S.creative || (S.tutDone & 1)) return;
    if (S.tutStep == 0 && (S.level >= 4 || S.day > 3) && !(S.tutDone & 16)) { S.tutDone |= 1; return; }   /* experienced player: no guide */
    S.tutDone |= 16;
    if (tutFlash > 0) tutFlash -= 1 / 60.f;
    if (S.tutStep < 0 || S.tutStep >= NTUT) { S.tutDone |= 1; return; }
    if (tutCheck(S.tutStep)) {
        const TutStep *t = &TUT[S.tutStep];
        giveItem(t->reward, t->rn, S.px, S.py - 0.5f); gainXP(8, S.px, S.py);
        sfx_play(SFX_QUEST, 0.7f, 1.3f); tutFlash = 1;
        S.tutStep++;
        if (S.tutStep >= NTUT) { S.tutDone |= 1; setMsgC("Poradnik ukończony! Dalej prowadzą cię zwykłe zadania.", 0x90ff90); giveItem(I_EMERALD, 3, S.px, S.py - 0.8f); }
    }
}
static int drawTutorial(Input *in, int x, int y) {
    if (S.creative || (S.tutDone & 1) || S.tutStep < 0 || S.tutStep >= NTUT) return 0;
    const TutStep *t = &TUT[S.tutStep];
    char b[64]; snprintf(b, sizeof b, "Poradnik %d/%d: %s", S.tutStep + 1, NTUT, t->title);
    const char *hint = tutHint(S.tutStep);
    int w = textLen(hint) + 12; if (textLen(b) + 12 > w) w = textLen(b) + 12; if (w < 150) w = 150;
    uint32_t bg = tutFlash > 0 && ((int)(tutFlash * 8) & 1) ? 0x406030 : 0x24302a;
    panel(x, y, w, 40, bg);
    text(b, x + 6, y + 4, 0x90ffb0); text(hint, x + 6, y + 16, 0xe8e8e0);
    int sx = x + w - 34, sy = y + 28;
    int hv = in->mx >= sx && in->mx < sx + 30 && in->my >= sy && in->my < sy + 10;
    text("Pomiń", sx, sy, hv ? 0xffffff : 0x8a8478);
    if (hv && in->lmbp) { S.tutDone |= 1; setMsg("Poradnik pominięty."); }
    /* a little arrow to the nearest tree or water when that is the task */
    if (S.tutStep == 1 || S.tutStep == 4) {
        float bd = 1e9f; int bx = 0, by = 0;
        for (int j = -14; j <= 14; j++) for (int i = -20; i <= 20; i++) { int tx = (int)S.px + i, ty = (int)S.py + j; if (!inW(tx, ty)) continue;
            int ok = S.tutStep == 1 ? isTree(S.obj[ty][tx]) : (S.ground[ty][tx] == G_WATER); if (!ok) continue;
            float d = (float)(i * i + j * j); if (d < bd) { bd = d; bx = tx; by = ty; } }
        if (bd < 1e9f) { int ax = (int)(bx * TS - camx) + 8, ay = (int)(by * TS - camy) - 14 + (int)(sinf(gtime * 5) * 3);
            for (int q = 0; q < 5; q++) rect(ax - 4 + q, ay + q, 9 - q * 2, 1, 0x90ffb0); }
    }
    return 44;
}
