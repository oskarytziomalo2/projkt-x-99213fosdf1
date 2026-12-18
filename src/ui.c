/* inventory + crafting UI, menus, frame entry */

static void cycleVolume(void); static const char *volLabel(void); static void cycleSfx(void); static const char *sfxLabel(void);
static int catSel = 0, recSel = 0;
static int craftR = -1, craftLeft = 0, craftTotal = 0; static float craftT = 0, craftDone = 0;
typedef struct { float x, y, vx, vy, t; uint32_t c; } UPart;
static UPart uparts[96];
static void clearUiParts(void) { memset(uparts, 0, sizeof uparts); }
static void uburst(float x, float y, uint32_t c, int n) {
    for (int k = 0, i = 0; k < n; k++) {
        for (; i < 96; i++) if (uparts[i].t <= 0) break;
        if (i >= 96) return;
        float a = frand() * 6.283f, v = 40 + frand() * 90;
        uparts[i] = (UPart){x, y, cosf(a) * v, sinf(a) * v - 40, 0.5f + frand() * 0.3f, c};
    }
}

/* ---------- slot geometry ---------- */
#define SLOT_ARMOR 200
#define SLOT_TRASH 201
#define SLOT_CHEST 100
#define SLOT_ACC 202
static int invPage;   /* 0: backpack rows, 1: the extra bag (5.9.6) */
static int slotXY(int id, int *x, int *y) {
    if (id >= 0 && id < 9) { *x = 16 + id * 26; *y = 232; return 1; }
    if (S.bagLevel <= 0) invPage = 0;
    if (id >= 9 && id < 36) { if (invPage) { *x = *y = -999; return 0; } int k = id - 9; *x = 16 + (k % 9) * 26; *y = 140 + (k / 9) * 26; return 1; }
    if (id >= 36 && id < NINV) { if (!invPage) { *x = *y = -999; return 0; } int k = id - 36; *x = 16 + (k % 9) * 26; *y = 140 + (k / 9) * 26; return 1; }
    if (id == SLOT_ARMOR) { *x = 262; *y = 42; return 1; }
    if (id == SLOT_ACC) { *x = 262; *y = 88; return 1; }
    if (id == SLOT_TRASH) { *x = 226; *y = 264; return 1; }
    if (id >= SLOT_CHEST && id < SLOT_CHEST + 18) { int k = id - SLOT_CHEST; *x = 340 + (k % 6) * 30; *y = 76 + (k / 6) * 30; return 1; }
    return 0;
}
static Slot trashSlot;
static Slot *slotPtr(int id) {
    if (id >= 0 && id < NINV) return &INV(id);
    if (id == SLOT_ARMOR) return &S.armor;
    if (id == SLOT_ACC) return &S.acc;
    if (id == SLOT_TRASH) return &trashSlot;
    if (id >= SLOT_CHEST && id < SLOT_CHEST + 18 && openChest >= 0) return &S.chest[openChest].s[id - SLOT_CHEST];
    return 0;
}
static int slotAtMouse(int mx, int my) {
    int ids[NINV_MAX + 32], n = 0;
    for (int i = 0; i < NINV; i++) ids[n++] = i;
    ids[n++] = SLOT_ARMOR; ids[n++] = SLOT_TRASH; ids[n++] = SLOT_ACC;
    if (invTab == 1 && openChest >= 0) for (int i = 0; i < 18; i++) ids[n++] = SLOT_CHEST + i;
    for (int k = 0; k < n; k++) {
        int x, y; if (!slotXY(ids[k], &x, &y)) continue;
        if (mx >= x && mx < x + 24 && my >= y && my < y + 24) return ids[k];
    }
    return -1;
}
static int moveStack(Slot *src, int to0, int to1) { /* quick-move src into range [to0,to1) of slot ids */
    for (int pass = 0; pass < 2 && src->item; pass++) for (int id = to0; id < to1 && src->item; id++) {
        Slot *d = slotPtr(id); if (!d) continue;
        if (pass == 0 && d->item == src->item && IT[d->item].stack > 1 && d->cnt < IT[d->item].stack) {
            int k = IT[d->item].stack - d->cnt; if (k > src->cnt) k = src->cnt; d->cnt += k; src->cnt -= k; if (!src->cnt) src->item = 0;
        } else if (pass == 1 && !d->item) { *d = *src; src->item = 0; src->cnt = 0; }
    }
    return !src->item;
}
static void putBackHeld(void) {
    if (held.item) { int heldItemTmp = held.item, heldDurTmp = held.dur; int left = addItemDur(held.item, held.cnt, held.dur); held.item = 0; held.cnt = 0; if (left) { setMsg("Brak miejsca - część przedmiotów leży na ziemi."); dropItemN(heldItemTmp, left, heldDurTmp, S.px, S.py); } }
}

static void clickSlot(Input *in, int id) {
    Slot *s = slotPtr(id); if (!s) return;
    int shift = in->down[K_SHIFT];
    if (in->lmbp && shift && s->item && !held.item) {
        if (id == SLOT_ARMOR || id == SLOT_ACC) { if (!moveStack(s, 9, NINV)) moveStack(s, 0, 9); return; }
        if (id >= SLOT_CHEST) { moveStack(s, 0, NINV); return; }
        if (invTab == 1 && openChest >= 0) { moveStack(s, SLOT_CHEST, SLOT_CHEST + 18); return; }
        if (IT[s->item].tool == T_ARMOR && !S.armor.item) { S.armor = *s; s->item = 0; s->cnt = 0; return; }
        if (IT[s->item].tool == T_ACC && !S.acc.item) { S.acc = *s; s->item = 0; s->cnt = 0; return; }
        if (id < 9) moveStack(s, 9, NINV); else moveStack(s, 0, 9);
        return;
    }
    if (id == SLOT_TRASH) {
        if (in->lmbp && held.item) { char b[64]; snprintf(b, 64, "Wyrzucono: %s", IT[held.item].name); setMsgC(b, 0xff9060); held.item = 0; held.cnt = 0; uburst(238, 276, 0xa0a0a0, 10); }
        return;
    }
    if (id == SLOT_ARMOR && held.item && IT[held.item].tool != T_ARMOR) { setMsg("Tu można włożyć tylko zbroję."); return; }
    if (id == SLOT_ACC && held.item && IT[held.item].tool != T_ACC) { setMsg("Tu można włożyć tylko amulet."); return; }
    if (in->lmbp) {
        if (held.item && s->item == held.item && IT[s->item].stack > 1) {
            int k = IT[s->item].stack - s->cnt; if (k > held.cnt) k = held.cnt; s->cnt += k; held.cnt -= k; if (!held.cnt) held.item = 0;
        } else { Slot t = *s; *s = held; held = t; }
    } else if (in->rmbp) {
        if (!held.item && s->item) { int k = (s->cnt + 1) / 2; held = *s; held.cnt = k; s->cnt -= k; if (!s->cnt) { s->item = 0; s->dur = 0; } }
        else if (held.item && (!s->item || (s->item == held.item && s->cnt < IT[s->item].stack))) {
            if (!s->item) { s->item = held.item; s->cnt = 0; s->dur = held.dur; s->ench = held.ench; s->lvl = held.lvl; }
            s->cnt++; held.cnt--; if (!held.cnt) held.item = 0;
        }
    }
}

static int uiBtn(Input *in, const char *label, int x, int y, int w, int h, uint32_t base, int enabled) {
    int hov = in->mx >= x && in->mx < x + w && in->my >= y && in->my < y + h;
    uint32_t c = !enabled ? 0x403c38 : hov ? mixc(base, 0xffffff, 50) : base;
    panel(x, y, w, h, c);
    { char t[160]; fitText(label, t, sizeof t, w - 6); textC(t, x + w / 2, y + (h - 9) / 2, 1, enabled ? 0xffffff : 0x908880); }
    if (hov && in->lmbp && enabled) sfx_play(SFX_CLICK, 0.8f, 1);
    return hov && in->lmbp && enabled;
}

/* tooltips are queued and drawn at the very end of the frame, so no panel can be painted over them */
static int tipItem, tipHas, tipMx, tipMy; static Slot tipSlot;
static void tooltipDraw(int mx, int my, int item, Slot *s);
static void tooltip(Input *in, int item, Slot *s) { if (!item) return; tipItem = item; tipHas = s != 0; if (s) tipSlot = *s; tipMx = in->mx; tipMy = in->my; }
static void tooltipFlush(void) { if (tipItem) tooltipDraw(tipMx, tipMy, tipItem, tipHas ? &tipSlot : 0); tipItem = 0; }
static void tooltipDraw(int mx, int my, int item, Slot *s) {
    if (!item) return;
    const ItemInfo *I = &IT[item];
    char l2[64] = "", l3[64] = "";
    if (I->tool == T_SWORD || I->tool == T_AXE || I->tool == T_PICK) snprintf(l2, 64, "Obrażenia: %d   Materiał: %s", (int)weaponDmg(item), TIERN[I->tier]);
    else if (I->tool == T_ARMOR) snprintf(l2, 64, "Obrona: %d%%  Ciepło: +%d", (int)(armorDef(item) * 100), armorWarm(item));
    else if (I->tool == T_ACC) snprintf(l2, 64, "Załóż w slot amuletu (PPM)");
    else if (I->tool == T_POTION) snprintf(l2, 64, "Wypij: PPM");
    else if (I->food > 0 || I->drink > 0) snprintf(l2, 64, "Głód +%d  Pragnienie +%d%s", (int)I->food, (int)I->drink, I->heal < 0 ? "  (surowe!)" : "");
    else if (I->heal > 0) snprintf(l2, 64, "Leczy +%d zdrowia", (int)I->heal);
    if (s && maxDur(item) && item != I_SKIN_F) snprintf(l3, 64, "Wytrzymałość: %d/%d", s->dur, slotMaxDur(s));
    char l4[96] = "", nm[64]; if (s && s->item) slotName(s, nm, sizeof nm); else snprintf(nm, sizeof nm, "%s", I->name);
    if (s && s->ench) snprintf(l4, sizeof l4, "Zaklęcie: %s %s - %s", ENAME[enchType(s)], ROMAN[enchLvl(s)], EDESC[enchType(s)]);
    if (s && s->lvl && (I->tool == T_SWORD || I->tool == T_SPEAR || I->tool == T_AXE)) snprintf(l2, 64, "Obrażenia: %d (ulepszone)", (int)(weaponDmg(item) * (1 + 0.1f * s->lvl)));
    if (s && I->tool == T_ARMOR) snprintf(l2, 64, "Obrona: %d%%  Ciepło: +%d", (int)(armorDefS(s) * 100), armorWarm(item));
    if (s && item == I_SKIN_F) snprintf(l3, 64, "Łyki: %d/3", s->dur);
    int w = textLen(nm); if (textLen(I->desc) > w) w = textLen(I->desc); if (textLen(l2) > w) w = textLen(l2); if (textLen(l3) > w) w = textLen(l3); if (textLen(l4) > w) w = textLen(l4);
    w += 12; int h = 18 + (l2[0] ? 11 : 0) + (l3[0] ? 11 : 0) + (l4[0] ? 11 : 0) + 11;
    if (w > SW - 4) w = SW - 4;
    int x = mx + 12, y = my + 8; if (x + w > SW - 2) x = mx - w - 6; if (x < 2) x = 2; if (y + h > SH - 2) y = my - h - 4; if (y < 2) y = 2;
    rect(x, y, w, h, 0x0c0a14); rectO(x, y, w, h, 0x6a4ab0); rectO(x + 1, y + 1, w - 2, h - 2, 0x2a1a50);
    text(nm, x + 6, y + 4, s && s->ench ? 0xd0a0ff : 0xffe080);
    int yy = y + 16;
    text(I->desc, x + 6, yy, 0xd0d0d0); yy += 11;
    if (l2[0]) { text(l2, x + 6, yy, 0x90e0ff); yy += 11; }
    if (l3[0]) { text(l3, x + 6, yy, 0xa0ffa0); yy += 11; }
    if (l4[0]) { text(l4, x + 6, yy, 0xd0a0ff); }
}

static int recipesIn(int cat, int *out) { int n = 0; for (int r = 0; r < NRC; r++) if (RC[r].cat == cat && n < 24) out[n++] = r; return n; }

#define GRID_Y 74
#define DET_Y 194
static void craftProgress(float dt, int fx, int fy, int bx, int by) {
    if (craftLeft > 0 && craftR >= 0) {
        const Recipe *C = &RC[craftR];
        if (!canCraft(C)) { craftLeft = 0; craftR = -1; setMsgC("Brakuje składników!", 0xff8080); }
        else {
            craftT += dt * (craftTotal > 1 ? 1.6f : 1);
            if (craftT >= C->time) {
                for (int k = 0; k < 4; k++) if (C->in[k][0]) removeItem(C->in[k][0], C->in[k][1]);
                for (int k = 0; k < 4; k++) if (C->in[k][0] == I_BUCKET_M || C->in[k][0] == I_BUCKET_W) addItem(I_BUCKET, C->in[k][1]);
                int left = addItem(C->out, C->n);
                S.crafted[C->out] = 1; S.stat[ST_CRAFTS]++; gainXP(IT[C->out].tool ? 3 : 1, S.px, S.py);
                int sx, sy;
                if (left) { dropItemN(C->out, left, 0, S.px, S.py); setMsgC("Plecak pełny - przedmiot leży na ziemi.", 0xffb080); }
                else if (fx >= 0 && slotXY(lastSlot, &sx, &sy)) { for (int f = 0; f < 24; f++) if (flyers[f].t <= 0) { flyers[f] = (Flyer){C->out, fx, fy, sx + 4, sy + 4, 0.5f, 0.5f, lastSlot}; break; } }
                uburst(bx, by, 0xffe060, 16); uburst(bx, by, 0x90ff90, 8); sfx_play(SFX_CRAFT, 0.9f, 1);
                craftDone = 0.4f;
                craftLeft--; craftT = 0; if (!craftLeft) craftR = -1;
            }
        }
    }
}
static void drawCrafting(Input *in, float dt) {
    int list[32];
    if (catSelPending >= 0) { catSel = catSelPending; catSelPending = -1; int m = recipesIn(catSel, list); recSel = m ? list[0] : 0; }
    for (int c = 0; c < NCAT; c++) {
        int x = 304 + c * 35, y = 30, sel = c == catSel;
        int hov = in->mx >= x && in->mx < x + 33 && in->my >= y && in->my < y + 24;
        panel(x, y + (sel ? 0 : 2), 33, sel ? 26 : 22, sel ? 0x5a5040 : hov ? 0x4a4438 : 0x34302a);
        itemIcon(CATICON[c], x + 8, y + 4 + (sel ? 0 : 2), 1);
        int n = recipesIn(c, list), ok = 0; for (int k = 0; k < n; k++) if (canCraft(&RC[list[k]])) ok++;
        if (ok) { char b[8]; snprintf(b, 8, "%d", ok); rect(x + 33 - textLen(b) - 5, y + 1, textLen(b) + 4, 10, 0x2a8a2a); textS(b, x + 33 - textLen(b) - 3, y + 1, 1, 0xffffff); }
        if (hov && in->lmbp) { sfx_play(SFX_CLICK, 0.7f, 1.2f); catSel = c; int m = recipesIn(c, list); recSel = m ? list[0] : 0; }
    }
    rect(302, 54, 320, 1, 0x6a6050);
    int ix = 618;
    struct { int st, spr; const char *nm; } STI[4] = {{ST_STOVE, SPR_STOVE, "Kuch."}, {ST_CAULDRON, SPR_CAULDRON, "Kocioł"}, {ST_FURNACE, SPR_FURNACE, "Piec"}, {ST_BENCH, SPR_WORKBENCH, "Stół"}};
    for (int k = 0; k < 4; k++) {   /* station icons only (name in a tooltip) - the category title gets the room */
        int ok = stationOk(STI[k].st); ix -= 20;
        if (ok) rect(ix - 1, 55, 18, 14, 0x2a5a2a);
        dimIcon = !ok; spr(STI[k].spr, ix, 55); dimIcon = 0;
        if (ok) { px(ix + 14, 66, 0x90ff90); px(ix + 15, 65, 0x90ff90); px(ix + 16, 64, 0x90ff90); }
        if (in->mx >= ix && in->mx < ix + 17 && in->my >= 54 && in->my < 70) { char tb[64]; snprintf(tb, sizeof tb, "%s: %s", STNAME[STI[k].st], ok ? "w pobliżu" : "brak w pobliżu"); int w = textLen(tb) + 8; rectA(in->mx - w, in->my + 12, w, 13, 0, 220); text(tb, in->mx - w + 4, in->my + 14, ok ? 0x90ff90 : 0xd0a080); }
    }
    { char t[64]; fitText(CATNAME[catSel], t, sizeof t, ix - 310); text(t, 306, 58, 0xffe080); }
    int n = recipesIn(catSel, list), found = 0;
    for (int k = 0; k < n; k++) if (list[k] == recSel) found = 1;
    if (!found && n) recSel = list[0];
    for (int k = 0; k < n; k++) {
        int r = list[k], x = 304 + (k % 8) * 39, y = GRID_Y + (k / 8) * 39;
        const Recipe *R = &RC[r];
        int mats = hasMats(R), st = stationOk(R->st), ok = mats && st, sel = r == recSel;
        int hov = in->mx >= x && in->mx < x + 36 && in->my >= y && in->my < y + 36;
        uint32_t bg = sel ? 0x6a5a3a : ok ? 0x2e4a2a : 0x2a2824;
        if (hov) bg = mixc(bg, 0xffffff, 30);
        panel(x, y, 36, 36, bg);
        if (ok) { int a = (int)(120 + 80 * sinf(gtime * 4 + k)); rectO(x, y, 36, 36, mixc(0x40a040, 0x90ff90, a)); }
        if (sel) rectO(x - 1, y - 1, 38, 38, 0xffe080);
        dimIcon = !mats; itemIcon(R->out, x + 2, y + 2, 2); dimIcon = 0;
        if (R->n > 1) { char b[8]; snprintf(b, 8, "x%d", R->n); text(b, x + 35 - textLen(b), y + 25, 0xffffff); }
        if (!st) { int ic = R->st == ST_BENCH ? SPR_WORKBENCH : R->st == ST_FURNACE ? SPR_FURNACE : R->st == ST_CAULDRON ? SPR_CAULDRON : R->st == ST_STOVE ? SPR_STOVE : SPR_CAMPFIRE;
                   rect(x + 1, y + 1, 12, 10, 0x201818); const uint8_t *d = SPRDATA + SPROFF[ic];
                   for (int j = 0; j < 16; j += 2) for (int i = 0; i < 16; i += 2) { uint8_t v = d[j * 16 + i]; if (v) px(x + 2 + i / 2, y + 2 + j / 2, SPAL[v]); } }
        if (hov && in->lmbp) {
            sfx_play(SFX_CLICK, 0.6f, 1.1f);
            if (sel && ok && craftLeft == 0) { craftR = r; craftLeft = 1; craftTotal = 1; craftT = 0; }
            recSel = r;
        }
    }
    const Recipe *R = &RC[recSel]; const ItemInfo *I = &IT[R->out];
    panel(304, DET_Y, 318, 150, 0x2e2a24);
    int crafting = craftLeft > 0 && craftR == recSel;
    float bounce = crafting ? fabsf(sinf(gtime * 14)) * 3 : 0;
    panel(310, DET_Y + 6, 44, 44, 0x1e1c18);
    if (craftDone > 0) rectA(311, DET_Y + 7, 42, 42, 0xffffa0, (int)(craftDone * 300));
    itemIcon(R->out, 316, DET_Y + 12 - (int)bounce, 2);
    if (crafting) {
        float a = sinf(gtime * 14);
        sprEx(SPR_HAMMER, 340 + (int)(a * 3), DET_Y - 6 + (int)(fabsf(a) * 6), 1, 0, 0, 0, 0, 0);
        if (frand() < dt * 20) uburst(332, DET_Y + 30, frand() < 0.5f ? 0xffe060 : 0xffffff, 2);
    }
    char b[96];
    if (R->n > 1) snprintf(b, 96, "%s x%d", I->name, R->n); else snprintf(b, 96, "%s", I->name);
    text(b, 360, DET_Y + 6, 0xffe080);
    int ln = textWrap(I->desc, 360, DET_Y + 18, 42, 0xe0e0e0);
    b[0] = 0;
    if (I->tool == T_SWORD || I->tool == T_AXE || I->tool == T_PICK || I->tool == T_SPEAR) snprintf(b, 96, "Obrażenia %d   Wytrzymałość %d", (int)weaponDmg(R->out), maxDur(R->out));
    else if (I->tool == T_ARMOR) snprintf(b, 96, "Obrona %d%%   Ciepło +%d   Wytrzymałość %d", (int)(armorDef(R->out) * 100), armorWarm(R->out), armorDur(R->out));
    else if (I->food > 0) snprintf(b, 96, "Głód +%d   Pragnienie +%d   Zdrowie %+d", (int)I->food, (int)I->drink, (int)I->heal);
    else if (I->heal > 0) snprintf(b, 96, "Leczy +%d zdrowia", (int)I->heal);
    if (b[0]) text(b, 360, DET_Y + 20 + ln * 11, 0x90e0ff);
    for (int k = 0; k < 4; k++) if (R->in[k][0]) {
        int it = R->in[k][0], need = R->in[k][1], have = countItem(it), x = 310 + k * 77, y = DET_Y + 56;
        panel(x, y, 74, 22, have >= need ? 0x2a4024 : 0x40241e);
        itemIcon(it, x + 3, y + 3, 1);
        snprintf(b, 96, "%d/%d", have, need);
        text(b, x + 22, y + 6, have >= need ? 0x90ff90 : 0xff8080);
    }
    int stOk = stationOk(R->st);
    if (R->st == ST_HAND) text("Stacja: niepotrzebna (robisz w rękach)", 310, DET_Y + 82, 0xa0a090);
    else { snprintf(b, 96, "Stacja: %s %s", STNAME[R->st], stOk ? "- OK" : "- podejdź bliżej!"); text(b, 310, DET_Y + 82, stOk ? 0x90ff90 : 0xff8080); }
    int ok = canCraft(R), mx = maxCraft(R);
    int by = DET_Y + 96;
    if (crafting) {
        panel(310, by, 304, 26, 0x2a2620);
        float p = clampf(craftT / R->time, 0, 1);
        rect(313, by + 3, (int)(298 * p), 20, 0x3a8a3a);
        rect(313, by + 3, (int)(298 * p), 2, 0x70d070);
        snprintf(b, 96, "Tworzenie... %d/%d", craftTotal - craftLeft + 1, craftTotal);
        textC(b, 462, by + 8, 1, 0xffffff);
        if (uiBtn(in, "Anuluj", 310, by + 30, 80, 18, 0x6a3a30, 1)) { craftLeft = 0; craftR = -1; }
    } else {
        if (uiBtn(in, "WYTWÓRZ", 310, by, 164, 26, 0x3a7a34, ok)) { craftR = recSel; craftLeft = 1; craftTotal = 1; craftT = 0; }
        if (uiBtn(in, "x5", 480, by, 58, 26, 0x3a6a54, ok && mx >= 2)) { craftR = recSel; craftLeft = mx < 5 ? mx : 5; craftTotal = craftLeft; craftT = 0; }
        if (uiBtn(in, "MAX", 544, by, 70, 26, 0x3a5a6a, ok && mx >= 2)) { craftR = recSel; craftLeft = mx > 50 ? 50 : mx; craftTotal = craftLeft; craftT = 0; }
        if (!ok) text(!hasMats(R) ? "Brakuje składników." : "Podejdź do stacji, aby wytworzyć.", 310, by + 32, 0xff9080);
        else { snprintf(b, 96, "Możesz zrobić: %d", mx); text(b, 310, by + 32, 0x90ff90); }
    }
    craftProgress(dt, 320, DET_Y + 18, 332, DET_Y + 28);
    if (craftDone > 0) craftDone -= dt;
}

static void drawChestTab(Input *in) {
    chestNameUI(in);
    text("Shift+LPM - szybkie przenoszenie", 306, 50, 0xa0a090);
    panel(332, 68, 6 * 30 + 10, 3 * 30 + 10, 0x241f18);
    if (uiBtn(in, "Weź wszystko", 332, 172, 120, 22, 0x3a6a54, 1)) for (int i = 0; i < 18; i++) moveStack(&S.chest[openChest].s[i], 0, NINV);
    if (uiBtn(in, "Włóż wszystko", 460, 172, 120, 22, 0x6a5a3a, 1)) for (int i = 9; i < NINV; i++) moveStack(&INV(i), SLOT_CHEST, SLOT_CHEST + 18);
    if (uiBtn(in, "Wrzuć pasujące", 332, 198, 248, 22, 0x4a5a7a, 1)) chestDepositMatching();
    textWrap("Wrzuć pasujące: przenosi z plecaka (bez paska 1-9) wszystko, czego ta skrzynia już trochę ma.", 306, 230, 50, 0xb0a890);
}

static void traderOffers(int seed, int *out) {
    uint32_t h = (uint32_t)seed * 2654435761u + 12345;
    int n = 0;
    while (n < 7) {
        h = h * 1103515245u + 12345u;
        int o = (int)((h >> 16) % (NOFFERS - NRARE)), dup = 0;
        for (int k = 0; k < n; k++) if (out[k] == o) dup = 1;
        int buys = OFFERS[o].give != I_EMERALD, nb = 0;
        for (int k = 0; k < n; k++) if (OFFERS[out[k]].give != I_EMERALD) nb++;
        if (!dup && (buys ? nb < 3 : n - nb < 5)) out[n++] = o;
    }
    out[7] = NOFFERS - NRARE + (int)(((uint32_t)seed * 2246822519u >> 7) % NRARE);   /* 6.2: one rare offer */
}
static void drawTradeTab(Input *in) {
    Mob *m = tradeMob >= 0 ? &S.mob[tradeMob] : 0;
    if (!m || m->type != M_TRADER) { text("Kupiec odszedł.", 306, 40, 0xff9080); return; }
    sprEx(SPR_TRADER, 306, 30, 2, 0, 0, 0, 0, 0);
    text("Wędrowny kupiec", 344, 34, 0xd0a0ff);
    char b[96]; snprintf(b, 96, "Odejdzie za %d s.  Masz szmaragdów: %d", (int)m->atk, countItem(I_EMERALD));
    text(b, 344, 48, 0xc0b8a0);
    int offs[8]; traderOffers(m->seed, offs);
    for (int k = 0; k < 8; k++) {
        const Offer *O = &OFFERS[offs[k]];
        int y = 72 + k * 33, can = countItem(O->give) >= O->gn;
        panel(304, y, 316, 30, can ? 0x2e3a2a : 0x2a2824);
        if (k == 7) { rectO(304, y, 316, 30, 0xe0b040); textR("RZADKIE", 616, y + 2, 0xffd060); }
        itemIcon(O->give, 310, y + 7, 1); snprintf(b, 96, "%d x %s", O->gn, IT[O->give].name); text(b, 330, y + 10, can ? 0xffffff : 0x908880);
        text("->", 452, y + 10, 0xffe080);
        itemIcon(O->get, 468, y + 7, 1); snprintf(b, 96, "%d", O->n); text(b, 487, y + 10, 0xffffff);
        if (uiBtn(in, "Wymień", 548, y + 4, 66, 22, 0x3a7a34, can)) {
            removeItem(O->give, O->gn);
            int left = addItem(O->get, O->n);
            if (left) setMsgC("Ekwipunek pełny!", 0xff8080);
            S.stat[ST_TRADES]++; if (O->get == I_EMERALD) S.stat[ST_EMERALD] += O->n;
            sfx_play(SFX_COIN, 0.9f, 1); uburst(580, y + 15, 0x60ff90, 12);
        }
        if (in->mx >= 468 && in->mx < 484 && in->my >= y + 7 && in->my < y + 23 && !held.item) tooltip(in, O->get, 0);
    }
}

static void drawInventory(Input *in, float dt) {
    if (invTab == 8) { drawCraftBig(in, dt); if (msgT > 0) {} return; }
    rectA(0, 0, SW, SH, 0, 150);
    panel(8, 8, 624, 344, 0x3a352c);
    rect(298, 14, 1, 334, 0x1a1810); rect(299, 14, 1, 334, 0x5a5444);
    text("Ekwipunek", 16, 13, 0xffe080);
    if (uiBtn(in, "Sortuj plecak", 16, 262, 84, 14, 0x3a5a6a, 1)) sortBackpack();
    panel(16, 28, 72, 98, 0x24201a);
    rectA(18, 30, 68, 94, 0x405070, 60);
    int bob = ((int)(gtime * 2)) & 1;
    sprEx(SPR_P_DOWN, 20, 40 - bob, 4, 0, 0, 0, 0, 0);
    if (S.armor.item) { uint32_t ac = itemHead(S.armor.item); for (int j = 6; j <= 10; j++) rectA(20 + 4 * 4, 40 - bob + j * 4, 8 * 4, 4, ac, j == 6 ? 200 : 140); }
    if (S.acc.item) itemIcon(S.acc.item, 44, 60 - bob, 1);
    Slot *cs = selSlot();
    if (cs->item) itemIcon(cs->item, 62, 70 - bob, 1);
    char b[96]; int y = 30;
    snprintf(b, 96, "Zdrowie: %d/%d  Poz. %d", (int)S.hp, (int)maxHp(), S.level); text(b, 94, y, 0xff8080); y += 12;
    snprintf(b, 96, "Głód: %d  Picie: %d", (int)S.hunger, (int)S.thirst); text(b, 94, y, 0xe0c080); y += 12;
    snprintf(b, 96, "Ciepło: %d  Toaleta: %d%%", (int)S.temp, (int)S.toilet); text(b, 94, y, 0xc0d0ff); y += 12;
    snprintf(b, 96, "Atak: %d%s", (int)meleeDmg(), S.eff[EF_STR] > 0 ? " (siła!)" : ""); text(b, 94, y, 0xffc060); y += 12;
    snprintf(b, 96, "Obrona: %d%%", (int)(armorDefS(&S.armor) * 100)); text(b, 94, y, 0x90e0ff); y += 12;
    snprintf(b, 96, "Dzień %d  %s  %s", S.day, SEASON[seasonOf(S.day)], DIFF_NAME[S.diff]); text(b, 94, y, 0xc0c0b0); y += 12;
    snprintf(b, 96, "Pokonani: %d  Odkryto: %d", S.stat[ST_KILLS], S.stat[ST_STRUCTS]); text(b, 94, y, 0xc0c0b0);
    text("Zbroja", 256, 30, 0xc0b8a0);
    text("Amulet", 256, 76, 0xc0b8a0);
    if (S.bagLevel > 0) {   /* tabs: backpack rows / extra bag */
        static const char *BN[4] = {"", "Mały plecak", "Średni plecak", "Duży plecak"};
        for (int t = 0; t < 2; t++) {
            int x = 16 + t * 118, w = 114, sel = invPage == t, hv = in->mx >= x && in->mx < x + w && in->my >= 124 && in->my < 138;
            rect(x, 124, w, 14, sel ? 0x5a4422 : hv ? 0x3a3020 : 0x2a241a); rectO(x, 124, w, 14, sel ? 0xe0b050 : 0x5a4a30);
            char b[40]; snprintf(b, sizeof b, t ? "%s (+%d)" : "Ekwipunek", BN[S.bagLevel], S.bagLevel * 9);
            textC(b, x + w / 2, 127, 1, sel ? 0xffe080 : 0xc8b898);
            if (hv && in->lmbp && !sel) { invPage = t; sfx_play(SFX_CLICK, 0.7f, 1.2f); }
        }
    } else text("Plecak", 16, 128, 0xc0b8a0);
    text("Pasek szybkiego wyboru (1-9)", 16, 220, 0xc0b8a0);
    if (uiBtn(in, "Sortuj", 16, 264, 64, 22, 0x4a5a6a, 1)) sortInventory();
    text("Kosz", 194, 270, 0xc0b8a0);
    int hov = slotAtMouse(in->mx, in->my);
    for (int i = 0; i < NINV; i++) { int x, yy; if (!slotXY(i, &x, &yy)) continue; drawSlot(x, yy, 24, &INV(i), i == S.sel, hov == i); if (slotFlash[i] > 0) rectA(x, yy, 24, 24, 0xffffff, (int)(slotFlash[i] * 400)); }
    { int x, yy; slotXY(SLOT_ARMOR, &x, &yy); drawSlot(x, yy, 24, &S.armor, 0, hov == SLOT_ARMOR); if (!S.armor.item) { dimIcon = 1; itemIcon(I_ARMOR3, x + 4, yy + 4, 1); dimIcon = 0; } }
    { int x, yy; slotXY(SLOT_ACC, &x, &yy); drawSlot(x, yy, 24, &S.acc, 0, hov == SLOT_ACC); if (!S.acc.item) { dimIcon = 1; itemIcon(I_ACC_WIND, x + 4, yy + 4, 1); dimIcon = 0; } }
    { int x, yy; slotXY(SLOT_TRASH, &x, &yy); drawSlot(x, yy, 24, &trashSlot, 0, hov == SLOT_TRASH); spr(SPR_SKULL, x + 4, yy + 5); }
    textWrap("LPM: weź/połóż  PPM: połowa/jeden  Shift+LPM: przenieś  Najedź i 1-9: na pasek", 16, 296, 45, 0x9a9280);
    if (invTab == 1 && openChest >= 0) {
        drawChestTab(in);
        for (int i = 0; i < 18; i++) { int x, yy; slotXY(SLOT_CHEST + i, &x, &yy); drawSlot(x, yy, 24, &S.chest[openChest].s[i], 0, hov == SLOT_CHEST + i); }
    } else if (invTab == 2) { if (!drawVillageTrade(in)) drawTradeTab(in); }
    else if (invTab == 5) drawEnchantTab(in);
    else if (invTab == 6) drawSmithTab(in);
    else {
        drawInvTabs(in);
        if (invTab == 3) drawSkillsTab(in); else if (invTab == 4) drawAchTab(in); else if (invTab == 7) drawCreativeTab(in); else drawCrafting(in, dt);
    }
    if (hov >= 0 && (in->lmbp || in->rmbp)) { clickSlot(in, hov); sfx_play(SFX_CLICK, 0.6f, 0.7f); }
    if (hov >= 0 && hov < NINV && !held.item && !chestNaming) for (int k = 0; k < 9; k++) if (in->pressed['1' + k] && hov != k) { Slot t = INV(k); INV(k) = INV(hov); INV(hov) = t; }
    for (int i = 0; i < 96; i++) if (uparts[i].t > 0) {
        UPart *p = &uparts[i]; p->t -= dt; p->x += p->vx * dt; p->y += p->vy * dt; p->vy += 200 * dt;
        rect((int)p->x, (int)p->y, 2, 2, p->c);
    }
    if (msgT > 0) text(msg, 16, 330, msgC);
    textR("E / Esc - zamknij", 622, 340, 0x8a8270);
    if (held.item) { itemIcon(held.item, in->mx - 8, in->my - 8, 1); if (held.cnt > 1) { snprintf(b, 8, "%d", held.cnt); text(b, in->mx + 4, in->my + 2, 0xffffff); } }
    else if (hov >= 0) { Slot *s = slotPtr(hov); if (s && s->item) tooltip(in, s->item, s); }
    else if (invTab == 0) {
        int list[32], n = recipesIn(catSel, list);
        for (int k = 0; k < n; k++) { int x = 304 + (k % 8) * 39, yy = GRID_Y + (k / 8) * 39; if (in->mx >= x && in->mx < x + 36 && in->my >= yy && in->my < yy + 36) tooltip(in, RC[list[k]].out, 0); }
        for (int k = 0; k < 4; k++) if (RC[recSel].in[k][0]) { int x = 310 + k * 77; if (in->mx >= x && in->mx < x + 74 && in->my >= DET_Y + 56 && in->my < DET_Y + 78) tooltip(in, RC[recSel].in[k][0], 0); }
    }
}

/* ---------------- menus ---------------- */
/* copy s into o, shortened with "..." so it fits in maxw pixels */
static void fitText(const char *s, char *o, int n, int maxw) {
    snprintf(o, n, "%s", s); if (textLen(o) <= maxw) return;
    int len = (int)strlen(o);
    while (len > 0) { len--; while (len > 0 && ((unsigned char)o[len] & 0xC0) == 0x80) len--; o[len] = 0; char t[160]; snprintf(t, sizeof t, "%s...", o); if (textLen(t) <= maxw || len == 0) { snprintf(o, n, "%s", t); return; } }
}
static int btn(Input *in, const char *label, int cx, int y, int w) {
    int x = cx - w / 2, h = 24;
    int hov = in->mx >= x && in->mx < x + w && in->my >= y && in->my < y + h;
    panel(x, y, w, h, hov ? 0x6a8a4a : 0x4a5a3a);
    { char t[160]; fitText(label, t, sizeof t, w - 8); textC(t, cx, y + 7, 1, 0xffffff); }
    if (hov && in->lmbp) sfx_play(SFX_CLICK, 0.8f, 1);
    return hov && in->lmbp;
}

static const char *HELP[] = {
    "STEROWANIE",
    "WASD - ruch   Shift - bieg   LPM (przytrzymaj) - ścinaj, kop, atakuj, pij",
    "PPM - jedz, pij mikstury, stawiaj, używaj, handluj, strzyż, doj krowy",
    "1-9 / kółko - wybór   E - plecak   C - crafting   K - postać   M - mapa   F - zsiądź z konia",
    "Q - wyrzuć przedmiot (Shift+Q - cały stos)   G - toaleta   T - czat   ` - lista graczy",
    "F5 - zapis   F11 - pełny ekran   N - muzyka wł./wył.   Esc - pauza",
    "",
    "JAK GRAĆ",
    "1. Zetnij drzewa, zrób STÓŁ WARSZTATOWY (C), potem kilof i siekierę.",
    "2. Zbuduj PIEC: rudy na sztabki, piasek na szkło, glina na cegły.",
    "3. KOCIOŁ ALCHEMICZNY: mikstury (leczenie, szybkość, siła, widzenie...)",
    "   i magiczne AMULETY - załóż je w slot amuletu w plecaku.",
    "4. Biomy: łąka, las, tajga, pustynia, góry, bagno, dżungla, sawanna,",
    "   grzybowy las (bezpieczny w nocy). Każdy ma własne zwierzęta i łupy.",
    "5. Jedyna MAPA leży w skrzyni w budowli. Łóżko (PPM) = punkt odrodzenia.",
    "6. JASKINIE: zejście (v) prowadzi pod ziemię - tam rubiny, ametysty, lawa.",
    "7. WIOSKI: zadania mieszkańców, kowal (ulepszenia), rolnik, kapłan, napady.",
    "8. Stół zaklęć + ametysty = zaklęcia. XP daje poziomy i umiejętności (K).",
    "9. Bossowie po kolei: Lodowy Golem (tajga) -> Król Zombie (ołtarz) ->",
    "   Królowa Pająków (jaskinia) -> Smok (góry, noc). Każdy daje część do kolejnego.",
    "10. Łódka w plecaku = pływanie. Siodło = jazda na koniu. Zimą woda zamarza.",
};
static void drawHelp(void) {
    rectA(0, 0, SW, SH, 0, 170);
    panel(24, 20, SW - 48, SH - 40, 0x2a2e24);
    int y = 32;
    for (unsigned i = 0; i < sizeof HELP / sizeof *HELP; i++) {
        int head = HELP[i][0] != 0 && strpbrk(HELP[i], "abcdefghijklmnopqrstuvwxyz") == 0;
        text(HELP[i], 38, y, head ? 0xffe080 : 0xe8e8e8); y += head ? 15 : 14;
    }
    textC("F1 lub Esc - powrót", SW / 2, SH - 34, 1, 0xa0c080);
}

static void drawTitleBg(void) {
    titleCinematic();   /* 5.9: animated scenes, see v11ui.c */
    if (mode != MODE_TITLE) { rectA(0, 0, SW, SH, 0x0a1408, 90); return; }
    for (int x = SW / 2 - 110; x < SW / 2 + 110; x++) { int d = abs(x - SW / 2); rectA(x, 104, 1, 220, 0x060a06, d < 80 ? 70 : 70 - (d - 80) * 2); }
}
/* DEEPWILD logo: thick outline, green-to-teal gradient, highlight line and a few hanging vines */
static void drawLogo(int cx, int y) {
    const char *T = "DEEPWILD"; const int sc = 6; uint32_t key = 0x01fe01;
    for (int dy = -2; dy <= 3; dy++) for (int dx = -2; dx <= 2; dx++) if (dx || dy) textC(T, cx + dx, y + dy, sc, dy == 3 ? 0x020604 : 0x0a2216);
    textC(T, cx, y, sc, key);
    int w = textLen(T) * sc, x0 = cx - w / 2 - 4, x1 = cx + w / 2 + 4, h = 10 * sc;
    for (int yy = y; yy < y + h; yy++) for (int xx = x0; xx < x1; xx++) {
        if ((unsigned)xx >= SW || (unsigned)yy >= SH || FB[yy * SW + xx] != key) continue;
        float t = (yy - y) / (float)(7 * sc); if (t > 1) t = 1;
        uint32_t c = mixc(0xc8f878, 0x1f8a6a, (int)(t * 256));
        if (yy - y < sc) c = mixc(c, 0xffffff, 110);                                   /* top highlight */
        if (((xx * 7 + yy * 3) % 23) == 0) c = mixc(c, 0x0a3a20, 90);                   /* texture */
        { float sw = fmodf(gtime * 0.45f, 2.2f) * (x1 - x0 + 120) - 60, dd = (xx - x0) - sw - (yy - y) * 0.7f;   /* light sweep */
          if (dd > -6 && dd < 6) c = mixc(c, 0xffffff, (int)(150 * (1 - fabsf(dd) / 6))); }
        FB[yy * SW + xx] = c;
    }
    for (int k = 0; k < 9; k++) {   /* vines */
        int vx = x0 + 10 + (int)(hash2(k, 1, 77) % (unsigned)(x1 - x0 - 20)), len = 6 + (int)(hash2(k, 2, 77) % 14);
        for (int j = 0; j < len; j++) { int sx = vx + (int)(sinf(gtime * 1.5f + j * 0.5f + k) * 1.2f); px(sx, y + 7 * sc + j, j & 1 ? 0x2e8a3a : 0x4ab84a); if (j % 4 == 2) px(sx + 1, y + 7 * sc + j, 0x7ad86a); }
    }
}
static void drawTitle(Input *in) {
    if (gfxPanel) { drawTitleBg(); drawGfxPanel(in); return; }
    drawTitleBg();
    { int ly = 34 + (int)lroundf(sinf(gtime * 1.3f) * 2);   /* logo glow pulse */
      float p = 0.5f + 0.5f * sinf(gtime * 2.1f);
      for (int k = 0; k < 3; k++) ellipseA(SW / 2, ly + 28, 150 + k * 24, 26 + k * 8, 0x60ff90, (int)(14 * p) + 6);
      drawLogo(SW / 2, ly); }
    int fr = ((int)(gtime * 2)) & 1, bob = (int)lroundf(sinf(gtime * 2.6f));
    drawChar(fr ? SPR_P_DOWN2 : SPR_P_DOWN, SW / 2 - 150, 150 + bob, 3, 0, skinShirt, skinHair, skinSkin, 0, 0);
    if (netError[0]) textC(netError, SW / 2, 342, 1, 0xff8080);
    sprEx(fr ? SPR_DOG2 : SPR_DOG, SW / 2 - 190, 174, 2, 0, 0, 0, 0, 0);
    sprEx(fr ? SPR_ZOMBIE2 : SPR_ZOMBIE, SW / 2 + 100, 150 - bob, 3, 0, 0, 0, 0, 0);
    sprEx(fr ? SPR_SKELETON : SPR_SKELETON2, SW / 2 + 150, 170 + bob, 2, 0, 0, 0, 0, 0);
    int y = hasSave ? 118 : 130;
    if (hasSave) { if (btn(in, "Kontynuuj", SW / 2, y, 150)) { if (loadGame()) { mode = MODE_PLAY; texSeason = -1; } } y += 28; }
    if (btn(in, "Jeden gracz", SW / 2, y, 150)) { scanWorlds(); worldSel = -1; mode = MODE_SPLIST; } y += 28;
    if (btn(in, "Multiplayer", SW / 2, y, 150)) { netError[0] = 0; mode = MODE_MP; } y += 28;
    if (btn(in, "Wygląd postaci", SW / 2, y, 150)) { skinPrev = MODE_TITLE; mode = MODE_SKIN; } y += 28;
    if (btn(in, "Jak grać (F1)", SW / 2, y, 150)) { prevMode = MODE_TITLE; mode = MODE_HELP; } y += 28;
    if (btn(in, volLabel(), SW / 2 - 78, y, 150)) cycleVolume();
    if (btn(in, sfxLabel(), SW / 2 + 78, y, 150)) cycleSfx(); y += 28;
    if (btn(in, gfxLabel(), SW / 2 - 78, y, 150)) gfxPanel = 1;
    if (btn(in, fsLabel(), SW / 2 + 78, y, 150)) toggleFs(); y += 28;
    if (btn(in, "Wyjście", SW / 2, y, 150)) wantQuit = 1;
    if (mode != MODE_HELP) textC("Deepwild " GAME_VERSION, SW / 2, SH - 16, 1, 0x90a080);
    if (updState && mode == MODE_TITLE) {   /* update banner (top-left) */
        char b[96]; panel(6, 6, 178, updState == 3 ? 30 : 50, 0x2a3a2a);
        if (updState == 1 || updState == 4) {
            snprintf(b, sizeof b, updState == 1 ? "Nowa wersja: %s" : "Błąd pobierania %s", updVer); text(b, 12, 11, updState == 1 ? 0x90ff90 : 0xff9080);
            if (uiBtn(in, updState == 1 ? "Aktualizuj teraz" : "Spróbuj ponownie", 12, 26, 166, 22, 0x3a7a34, 1) && platformUpdate) platformUpdate();
        } else if (updState == 2) {
            text("Pobieram aktualizację...", 12, 11, 0xffe080);
            rect(12, 30, 166, 10, 0x101010); rect(13, 31, (int)(164 * updProg), 8, 0x60d040);
            textC("Zapisy są bezpieczne", 95, 44, 1, 0xa0b0a0);
        } else text("Gotowe! Uruchamiam ponownie...", 12, 16, 0x90ff90);
    }
}

/* ---------------- multiplayer menus ---------------- */
static int mpWantNew = 0;
static void textEdit(Input *in, char *buf, int max, int ipOnly) {
    textWanted = 1;
    int L = (int)strlen(buf);
    for (int i = 0; i < in->ntext; i++) {
        unsigned char ch = (unsigned char)in->text[i];
        if (ipOnly && !((ch >= '0' && ch <= '9') || ch == '.' || ch == '-' || ch == ':' || (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z'))) continue;
        if (ch < 32 && ch < 0x80) continue;
        if (L < max - 1) { buf[L++] = (char)ch; buf[L] = 0; }
    }
    if (in->pressed[8] && L > 0) { do { L--; } while (L > 0 && ((unsigned char)buf[L] & 0xC0) == 0x80); buf[L] = 0; }
}
static void netLocalIP(char *out, int max) {
    snprintf(out, max, "?");
    tcpInit();
    char hn[256]; if (gethostname(hn, sizeof hn) != 0) return;
    struct addrinfo hints, *res = 0, *p; memset(&hints, 0, sizeof hints); hints.ai_family = AF_INET;
    if (getaddrinfo(hn, 0, &hints, &res) != 0) return;
    out[0] = 0;
    for (p = res; p; p = p->ai_next) {
        struct sockaddr_in *a = (struct sockaddr_in *)p->ai_addr; unsigned char *b = (unsigned char *)&a->sin_addr;
        if (b[0] == 127) continue;
        char one[32]; snprintf(one, sizeof one, "%s%d.%d.%d.%d", out[0] ? ", " : "", b[0], b[1], b[2], b[3]);
        if ((int)(strlen(out) + strlen(one)) < max - 1) strcat(out, one);
    }
    if (!out[0]) snprintf(out, max, "127.0.0.1");
    freeaddrinfo(res);
}
static void startHosting(int newWorld) {
    if (newWorld || !hasSave || !loadGame()) newGame(1);
    else { mode = MODE_PLAY; msgT = 0; }
    netHostBegin();
}
static void drawMPMenu(Input *in) {
    drawTitleBg();
    textC("MULTIPLAYER", SW / 2, 24, 3, 0x9ae06a);
    textC(steamStatus, SW / 2, 62, 1, steamOk ? 0x90ff90 : 0xffb080);
    char b[96]; snprintf(b, sizeof b, "Twoje imię: %s", myName); textC(b, SW / 2, 76, 1, 0xe0e0e0);
    if (netError[0]) textC(netError, SW / 2, 90, 1, 0xff8080);
    int y = 108;
    if (btn(in, hasSave ? "Hostuj grę - mój zapisany świat" : "Hostuj grę - nowy świat", SW / 2, y, 270)) { netError[0] = 0; startHosting(0); } y += 30;
    if (hasSave && btn(in, "Hostuj grę - nowy świat", SW / 2, y, 270)) { netError[0] = 0; startHosting(1); } if (hasSave) y += 30;
    if (btn(in, steamOk ? "Dołącz - gry znajomych (Steam)" : "Dołącz przez Steam (niedostępne)", SW / 2, y, 270) && steamOk) { netError[0] = 0; steam_request_lobbies(); mode = MODE_MPLIST; } y += 30;
    if (btn(in, "Dołącz przez IP", SW / 2, y, 270)) { netError[0] = 0; mode = MODE_MPIP; } y += 30;
    if (btn(in, "Wygląd postaci", SW / 2, y, 270)) { skinPrev = MODE_MP; mode = MODE_SKIN; } y += 30;
    if (btn(in, "Wróć", SW / 2, y, 270) || in->pressed[K_ESC]) mode = MODE_TITLE;
    y += 6; textWrap("Steam: dodaj grę do Steam jako grę spoza Steam i uruchamiaj ją ze Steam. Znajomi zobaczą, że grasz w Spacewar. Gospodarz klika Hostuj, potem w pauzie Zaproś znajomych. Zaproszony klika zaproszenie w czacie Steam albo wybiera grę z listy.", 70, y + 24, 84, 0xc0c8b0);
}
static void drawMPList(Input *in) {
    drawTitleBg();
    textC("Gry znajomych i otwarte światy (Steam)", SW / 2, 30, 1, 0xffe080);
    if (steamBusy) textC("Szukam gier...", SW / 2, 60, 1, 0xc0c0c0);
    else if (!steamLobbyCount) textC("Brak otwartych gier. Poproś znajomego o zaproszenie (Shift+Tab -> Zaproś).", SW / 2, 60, 1, 0xc0c0c0);
    for (int i = 0; i < steamLobbyCount && i < 8; i++) {
        int y = 80 + i * 28; char b[96];
        panel(120, y, 400, 24, 0x2e3a2a);
        snprintf(b, sizeof b, "%s   (%d/%d)", steamLobbyNames[i], steamLobbyMembers[i], MAXP); text(b, 130, y + 7, 0xffffff);
        if (uiBtn(in, "Dołącz", 440, y + 2, 74, 20, 0x3a7a34, steamLobbyMembers[i] < MAXP)) { steam_join_lobby(steamLobbies[i]); mode = MODE_NETWAIT; netConnecting = 1; }
    }
    if (btn(in, "Odśwież", SW / 2 - 80, 320, 140)) steam_request_lobbies();
    if (btn(in, "Wróć", SW / 2 + 80, 320, 140) || in->pressed[K_ESC]) mode = MODE_MP;
}
static void drawMPIP(Input *in) {
    drawTitleBg();
    textC("Dołącz przez IP", SW / 2, 40, 2, 0xffe080);
    textC("Wpisz adres IP gospodarza (port 27015, TCP):", SW / 2, 86, 1, 0xe0e0e0);
    textEdit(in, netIpBuf, sizeof netIpBuf, 1);
    panel(SW / 2 - 140, 104, 280, 24, 0x101010);
    char b[96]; snprintf(b, sizeof b, "%s%s", netIpBuf, ((int)(gtime * 2) & 1) ? "_" : ""); textC(b, SW / 2, 111, 1, 0xffffff);
    if (btn(in, "Połącz", SW / 2, 146, 200) || in->pressed[K_ENTER]) {
        mode = MODE_NETWAIT; netConnecting = 1;
        if (!netJoinTcp(netIpBuf)) mode = MODE_MPIP;
    }
    if (netError[0]) textC(netError, SW / 2, 180, 1, 0xff8080);
    if (btn(in, "Wróć", SW / 2, 210, 200) || in->pressed[K_ESC]) mode = MODE_MP;
    textWrap("W tej samej sieci (LAN) użyj lokalnego IP gospodarza. Przez internet gospodarz musi otworzyć port 27015 TCP albo użyjcie programu typu Radmin VPN / Hamachi. Najprościej jest grać przez Steam.", 90, 250, 76, 0xc0c8b0);
}
static void drawNetWait(Input *in) {
    drawTitleBg();
    textC("Łączenie z gospodarzem...", SW / 2, 120, 2, 0xffffff);
    if (netWorldLen > 0) {
        char b[64]; int p = (int)(100.0 * netWorldGot / netWorldLen); snprintf(b, sizeof b, "Pobieranie świata: %d%%", p);
        textC(b, SW / 2, 160, 1, 0x90ff90); rect(SW / 2 - 100, 176, 200, 8, 0x202020); rect(SW / 2 - 100, 176, p * 2, 8, 0x60c060);
    } else if (netHostKind == PK_NONE) textC("Dołączanie do lobby Steam...", SW / 2, 160, 1, 0xc0c0c0);
    if (netError[0]) textC(netError, SW / 2, 200, 1, 0xff8080);
    if (btn(in, "Anuluj", SW / 2, 240, 160) || in->pressed[K_ESC]) { netStop(1); mode = MODE_MP; }
    if (netMode == NM_NONE && !steamBusy && netError[0]) { /* failed */ }
}

/* ---------------- settings / music ---------------- */
#define SETFILE DIR_SET "/minesurvival_settings.txt"
static int volBeforeMute = 6;
static void saveSettings(void) { FILE *f = fopen(SETFILE, "w"); if (f) { fprintf(f, "muzyka %d\ndzwieki %d\nkoszulka %d\nwlosy %d\nskora %d\ngrafika %d\npelny_ekran %d\nminimapa %d\njasnosc %d\npylki %d\nmgla %d\nchmury %d\nswiecenie %d\nopady %d\n", musicVol, sfxVol, skinShirt, skinHair, skinSkin, gfxLevel, fullscreenPref, minimapOn, optBright, optPollen, optFog, optClouds, optGlow, optRainFx); fclose(f); } }
static void loadSettings(void) {
    FILE *f = fopen(SETFILE, "r"); int v;
    if (f) { if (fscanf(f, " muzyka %d", &v) == 1 && v >= 0 && v <= 10) musicVol = v; if (fscanf(f, " dzwieki %d", &v) == 1 && v >= 0 && v <= 10) sfxVol = v;
        if (fscanf(f, " koszulka %d", &v) == 1 && v >= 0 && v < 10) skinShirt = v; if (fscanf(f, " wlosy %d", &v) == 1 && v >= 0 && v < 8) skinHair = v; if (fscanf(f, " skora %d", &v) == 1 && v >= 0 && v < 4) skinSkin = v;
        if (fscanf(f, " grafika %d", &v) == 1 && v >= 0 && v <= 3) gfxLevel = v;
        if (fscanf(f, " pelny_ekran %d", &v) == 1 && v >= 0 && v <= 1) fullscreenPref = v;
        if (fscanf(f, " minimapa %d", &v) == 1 && v >= 0 && v <= 1) minimapOn = v;
        if (fscanf(f, " jasnosc %d", &v) == 1 && v >= 50 && v <= 150) optBright = v;
        if (fscanf(f, " pylki %d", &v) == 1) optPollen = v != 0; if (fscanf(f, " mgla %d", &v) == 1) optFog = v != 0; if (fscanf(f, " chmury %d", &v) == 1) optClouds = v != 0;
        if (fscanf(f, " swiecenie %d", &v) == 1) optGlow = v != 0; if (fscanf(f, " opady %d", &v) == 1) optRainFx = v != 0;
        fclose(f); }
}
static void cycleSfx(void) { sfxVol = sfxVol >= 10 ? 0 : sfxVol + 2; if (sfxVol > 10) sfxVol = 10; saveSettings(); sfx_play(SFX_PICKUP, 0.8f, 1); }
static const char *sfxLabel(void) { static char b[32]; if (sfxVol == 0) snprintf(b, 32, "Dźwięki: wyłączone"); else snprintf(b, 32, "Dźwięki: %d%%", sfxVol * 10); return b; }
static void toggleFs(void) { fullscreenPref = !fullscreenPref; fullscreenReq = 1; saveSettings(); sfx_play(SFX_CLICK, 0.8f, 1); }
static const char *fsLabel(void) { return fullscreenPref ? "Ekran: pełny (F11)" : "Ekran: okno (F11)"; }
static void cycleGfx(void) { gfxLevel = (gfxLevel + 1) & 3; saveSettings(); sfx_play(SFX_CLICK, 0.8f, 1); }
static const char *gfxLabel(void) { static char b[40]; snprintf(b, sizeof b, "Grafika: %s", GFXNAME[gfxLevel]); return b; }
static void cycleVolume(void) { musicVol = musicVol >= 10 ? 0 : musicVol + 2; if (musicVol > 10) musicVol = 10; saveSettings(); }
static const char *volLabel(void) { static char b[32]; if (musicVol == 0) snprintf(b, 32, "Muzyka: wyłączona"); else snprintf(b, 32, "Muzyka: %d%%", musicVol * 10); return b; }
static void updateMusicMood(void) {
    int m = 1;
    if (mode == MODE_TITLE || mode == MODE_NEWGAME || mode >= MODE_MP || (mode == MODE_HELP && prevMode == MODE_TITLE)) m = 0;
    else if (anyBoss() || S.raidOn || S.braidOn || combatMusic()) m = 3;
    else if (isNight()) m = 2;
    musicMood = m;
    if (m == 0) { for (int k = 0; k < 10; k++) ambTarget[k] = 0; ambTarget[0] = 0.5f; }
    if (mode == MODE_DEAD) { for (int k = 0; k < 10; k++) ambTarget[k] = 0; }
}

/* ---------------- main entry points ---------------- */
void game_init(void) {
    setupFolders();
    loadSettings(); loadSrvCfg(); uidInit(); kbLoad();
    audio_init();
    if (steam_init()) snprintf(myName, sizeof myName, "%.23s", steamMyName);
    genTextures();
    S.rng = 0xC0FFEE;
    genWorld(4242);
    S.time = 0.3f;
    checkSave();
}
void game_cmdline(const char *cmd) {
    const char *p = cmd ? strstr(cmd, "+connect_lobby") : 0;
    if (p && steamOk) { unsigned long long id = strtoull(p + 14, 0, 10); if (id) { steam_join_lobby((uint64_t)id); mode = MODE_NETWAIT; netConnecting = 1; } }
}
void game_on_close(void) {
    if (mode == MODE_PLAY || mode == MODE_INV || mode == MODE_PAUSE || mode == MODE_MAP || mode == MODE_ACH) { putBackHeld(); saveGame(); }
    netStop(1); steam_shutdown();
}
int game_wants_quit(void) { return wantQuit; }

void game_frame(Input *in, float dt, uint32_t *fb) {
    FB = fb; gtime += dt;
    textWanted = 0;
    touchApply(in, dt);
    keybindApply(in);
    if (msgT > 0) msgT -= dt;
    if (hurtFlash > 0) hurtFlash -= dt;
    if (shake > 0) shake -= dt;
    if (questFlash > 0) questFlash -= dt;
    if (dlgT > 0) dlgT -= dt;
    if (achBannerT > 0) achBannerT -= dt;
    if (levelFlash > 0) levelFlash -= dt;
    if (mode == MODE_TITLE || mode == MODE_PLAY) seasonTick();
    for (int i = 0; i < 32; i++) if (pops[i].t > 0) pops[i].t -= dt;
    for (int i = 0; i < 400; i++) if (parts[i].t > 0) {
        parts[i].t -= dt; parts[i].x += parts[i].vx * dt; parts[i].y += parts[i].vy * dt; parts[i].vy += 6 * dt;
    }

    netTick(dt);
    tabDown = in->down[0xC0] && netMode != NM_NONE && mode == MODE_PLAY && !chatOpen;   /* ` (key above Tab) - player list */
    if (mode != MODE_TITLE && mode < MODE_MP) { fxTick(dt); dropsTick(dt); if (mode == MODE_PLAY) { v11Sanity(); tutorialTick(); } }
    bossAllDeadCheck();
    if ((mode == MODE_INV || mode == MODE_MAP || mode == MODE_PAUSE || mode == MODE_ACH) && S.hp <= 0 && playerDeadT <= 0) die();
    if (netMode == NM_HOST && (mode == MODE_INV || mode == MODE_PAUSE || mode == MODE_MAP || mode == MODE_HELP || mode == MODE_ACH)) {
        S.time += dt / DAYLEN; if (S.time >= 1) { S.time -= 1; S.day++; }
        simulateWorld(dt); updateMobs(dt);
    }
    if (netMode == NM_CLIENT && (mode == MODE_INV || mode == MODE_PAUSE || mode == MODE_MAP || mode == MODE_ACH)) updateArrows(dt);
    updateMusicMood();
    if (in->pressed['N'] && mode != MODE_INV && markEdit < 0 && !chatOpen) {
        if (musicVol) { volBeforeMute = musicVol; musicVol = 0; } else musicVol = volBeforeMute ? volBeforeMute : 6;
        saveSettings(); setMsgC(volLabel(), 0xa0e0ff);
    }
    switch (mode) {
    case MODE_TITLE:
        if (in->pressed[K_F1]) { prevMode = MODE_TITLE; mode = MODE_HELP; }
        else if (in->pressed[K_ENTER]) { if (hasSave && loadGame()) mode = MODE_PLAY; else { scanWorlds(); mode = MODE_SPLIST; } }
        drawTitle(in);
        break;
    case MODE_NEWGAME:
        scanWorlds(); mode = MODE_SPLIST; break;
        drawTitleBg();
        textC("Wybierz poziom trudności", SW / 2, 60, 2, 0xffffff);
        if (btn(in, "Łatwy - mniej potworów, wolniejszy głód", SW / 2, 110, 290)) newGame(0);
        else if (btn(in, "Normalny", SW / 2, 142, 290)) newGame(1);
        else if (btn(in, "Trudny - silne potwory, szybki głód", SW / 2, 174, 290)) newGame(2);
        else if (btn(in, "Wróć", SW / 2, 224, 290) || in->pressed[K_ESC]) mode = MODE_TITLE;
        break;
    case MODE_PLAY:
        if (signEditIdx >= 0) {
            Input z; memset(&z, 0, sizeof z); z.mx = in->mx; z.my = in->my;
            updatePlay(&z, dt);
            drawWorld(); drawAmbientFx(); applyLighting(); drawFireflies(); if (optRainFx) drawWeather(); drawRemoteTags();
            if (mode == MODE_PLAY) drawHUD(in);
            v10SignEditor(in);
            break;
        }
        if (chatOpen) {
            textEdit(in, chatBuf, sizeof chatBuf, 0);
            if (in->pressed[K_ENTER]) { if (chatBuf[0]) netChatSend(chatBuf); chatBuf[0] = 0; chatOpen = 0; }
            else if (in->pressed[K_ESC]) { chatOpen = 0; chatBuf[0] = 0; }
            Input z; memset(&z, 0, sizeof z); z.mx = in->mx; z.my = in->my;
            updatePlay(&z, dt);
            drawWorld(); drawAmbientFx(); applyLighting(); drawFireflies(); if (optRainFx) drawWeather(); drawRemoteTags();
            if (mode == MODE_PLAY) drawHUD(in);
            drawFlyers(dt);
            break;
        }
        if (in->pressed['T'] && netMode != NM_NONE) { chatOpen = 1; chatBuf[0] = 0; break; }
        if (playerDeadT <= 0 && in->pressed['K']) { openInventory(3); break; }
        if (in->pressed[K_ESC]) { mode = MODE_PAUSE; break; }
        if (playerDeadT <= 0 && (in->pressed['E'] || in->pressed[K_TAB])) { openInventory(0); break; }
        if (playerDeadT <= 0 && in->pressed['C']) { openInventory(8); break; }
        if (in->pressed['M']) { if (countItem(I_MAP) > 0) mode = MODE_MAP; else setMsgC("Nie masz mapy! Jedyna mapa świata leży w skrzyni w jednej z budowli.", 0xffb080); break; }
        if (in->pressed[K_F1]) { prevMode = MODE_PLAY; mode = MODE_HELP; break; }
        if (in->pressed['J']) { minimapOn = !minimapOn; saveSettings(); setMsg(minimapOn ? "Minimapa włączona (J)" : "Minimapa wyłączona (J)"); }
        if (in->pressed[K_F5]) { saveGame(); setMsg("Gra zapisana."); }
        if (in->pressed[0x72]) showCoords = !showCoords;
        rotateTick(in); musicBiomeTick(); if (playerDeadT <= 0) lifeT += dt;
        updatePlay(in, dt);
        drawWorld(); drawAmbientFx(); applyLighting(); abyssDarkness(); drawFireflies(); if (optRainFx) drawWeather(); drawWeatherExtra(); drawRemoteTags();
        if (lightningT > 0) { rectA(0, 0, SW, SH, 0xf0f4ff, (int)(lightningT * 500)); lightningT -= dt; }
        if (playerDeadT > 0) { drawDeathScreen(in); }
        if (0) {
            textC("ZGINĄŁEŚ", SW / 2, 90, 4, 0xff5050);
            char b[96]; snprintf(b, sizeof b, "Odrodzenie za %d s - %s", (int)ceilf(playerDeadT), S.hasBed ? "przy twoim łóżku" : "na spawnie");
            textC(b, SW / 2, 150, 1, 0xffffff);
            textC("Twoje rzeczy leżą w grobie w miejscu śmierci (PPM na grób).", SW / 2, 166, 1, 0xd0d0d0);
            if (deathBoss && countMob(M_BOSS)) textC("Trwa walka z Królem Zombie - musisz poczekać 30 sekund.", SW / 2, 186, 1, 0xff9060);
            if (netMode != NM_NONE) { int alive = 0; for (int i = 0; i < MAXP; i++) if (i != myId && NP[i].active && NP[i].hp > 0) alive++; snprintf(b, sizeof b, "Żywi koledzy: %d", alive); textC(b, SW / 2, 202, 1, 0x90c0ff); }
        }
        if (mode == MODE_PLAY && playerDeadT <= 0) { drawHUD(in); drawCoords(); drawMiniBar(); drawFactionHud(); drawFishGame(); touchDraw(); }
        drawFlyers(dt);
        break;
    case MODE_INV:
        drawWorld(); applyLighting();
        if (craftSearchOn && in->pressed[K_ESC]) { craftSearchOn = 0; in->pressed[K_ESC] = 0; }
        if (!chestNaming && !craftSearchOn && (in->pressed[K_ESC] || (in->pressed['E'] && invTab != 8) || in->pressed[K_TAB] || (in->pressed['C'] && (invTab == 0 || invTab == 8)) || (in->pressed['K'] && invTab == 3))) {
            putBackHeld();
            if (netMode == NM_CLIENT && invTab == 1 && openChest >= 0) netChestSync(1);
            mode = MODE_PLAY; openChest = -1; craftLeft = 0; tradeMob = -1; break;
        }
        drawInventory(in, dt);
        if (netMode == NM_CLIENT && invTab == 1 && openChest >= 0) netChestSync(0);
        drawFlyers(dt);
        break;
    case MODE_MAP:
        if (in->wheel) { mapZoom -= in->wheel; if (mapZoom < 0) mapZoom = 0; if (mapZoom > 2) mapZoom = 2; }
        { int editing = mapMarkersInput(in);
        if (!editing && in->lmb && mapDragging) { mapPanX -= (in->mx - mapLastMX) * mapScale(); mapPanY -= (in->my - mapLastMY) * mapScale(); }
        mapDragging = in->lmb; mapLastMX = in->mx; mapLastMY = in->my;
        if (!editing && in->pressed[' ']) mapPanX = mapPanY = 0;
        drawWorld(); applyLighting(); drawBigMap();
        if (!editing && (in->pressed['M'] || in->pressed[K_ESC])) { mode = MODE_PLAY; mapPanX = mapPanY = 0; } }
        break;
    case MODE_PAUSE:
        drawWorld(); applyLighting();
        rectA(0, 0, SW, SH, 0, 170);
        if (gfxPanel) { drawGfxPanel(in); break; }
        if (kbPanel) { drawKeybindPanel(in); break; }
        textC("PAUZA", SW / 2, 30, 3, 0xffffff);
        if (netMode != NM_NONE) {
            char ip[128]; static char ipCache[128]; static int ipDone = 0; if (!ipDone) { netLocalIP(ipCache, sizeof ipCache); ipDone = 1; } snprintf(ip, sizeof ip, "Twoje IP: %s (port 27015)", ipCache);
            if (netMode == NM_HOST) drawHostIPs(54); (void)ip;
            int y = 86;
            if (netMode == NM_HOST) {
                if (btn(in, steamOk && steamLobby ? "Zaproś znajomych (Steam)" : "Zaproś (Steam niedostępny)", SW / 2, y, 236) && steamOk) steam_invite(); y += 26;
                if (btn(in, S.pvp ? "PvP: WŁĄCZONE" : "PvP: wyłączone", SW / 2, y, 236)) { S.pvp = !S.pvp; broadcastChat(S.pvp ? "Gospodarz włączył PvP - gracze mogą się atakować!" : "Gospodarz wyłączył PvP.", S.pvp ? 0xff8060 : 0x90ff90); } y += 26;
            } else { textC(S.pvp ? "PvP jest włączone przez gospodarza" : "PvP wyłączone", SW / 2, y - 4, 1, S.pvp ? 0xff8060 : 0xa0c0a0); y += 18; }
            if (btn(in, "Wróć do gry", SW / 2 - 60, y, 116) || in->pressed[K_ESC]) mode = MODE_PLAY;
            if (btn(in, "Osiągnięcia", SW / 2 + 60, y, 116)) { mode = MODE_ACH; break; } y += 26;
            if (btn(in, "Wygląd postaci", SW / 2 - 60, y, 116)) { skinPrev = MODE_PAUSE; mode = MODE_SKIN; break; }
            if (btn(in, minimapOn ? "Minimapa: wł." : "Minimapa: wył.", SW / 2 + 60, y, 116)) { minimapOn = !minimapOn; saveSettings(); } y += 26;
            if (btn(in, volLabel(), SW / 2 - 60, y, 116)) cycleVolume();
            if (btn(in, sfxLabel(), SW / 2 + 60, y, 116)) cycleSfx(); y += 26;
            if (btn(in, gfxLabel(), SW / 2 - 60, y, 116)) gfxPanel = 1;
            if (btn(in, fullscreenPref ? "Pełny ekran" : "Okno", SW / 2 + 60, y, 116)) toggleFs(); y += 26;
            if (btn(in, "Sterowanie (klawisze)", SW / 2, y, 236)) { kbPanel = 1; break; } y += 26;
            if (btn(in, netMode == NM_HOST ? "Zapisz i zakończ serwer" : "Rozłącz się", SW / 2, y, 236)) {
                saveGame(); netStop(1); mode = MODE_TITLE; tcWorldDirty = 1; for (int i = 0; i < MAXMOB; i++) S.mob[i].type = 0; checkSave();
            }
            y += 24;
            textC("Gracze na serwerze:", SW / 2, y, 1, 0xffe080); y += 14;
            int n = 0;
            for (int i = 0; i < MAXP; i++) if (NP[i].active || i == myId) { int col = n % 2, row = n / 2; textC(i == myId ? myName : NP[i].name, SW / 2 - 60 + col * 120, y + row * 12, 1, PCOL[i] | 0x404040); n++; }
            break;
        }
        if (btn(in, "Wróć do gry", SW / 2, 84, 236) || in->pressed[K_ESC]) mode = MODE_PLAY;
        else if (btn(in, "Zapisz grę", SW / 2, 112, 236)) { saveGame(); setMsg("Gra zapisana."); mode = MODE_PLAY; }
        else if (btn(in, "Osiągnięcia i statystyki", SW / 2, 140, 236)) { mode = MODE_ACH; }
        else if (btn(in, "Wygląd postaci", SW / 2 - 60, 168, 116)) { skinPrev = MODE_PAUSE; mode = MODE_SKIN; }
        else if (btn(in, "Sterowanie", SW / 2 + 60, 168, 116)) { kbPanel = 1; }
        else if (btn(in, "Jak grać", SW / 2 - 60, 196, 116)) { prevMode = MODE_PAUSE; mode = MODE_HELP; }
        else if (btn(in, minimapOn ? "Minimapa: wł." : "Minimapa: wył.", SW / 2 + 60, 196, 116)) { minimapOn = !minimapOn; saveSettings(); }
        else if (btn(in, volLabel(), SW / 2 - 60, 224, 116)) cycleVolume();
        else if (btn(in, sfxLabel(), SW / 2 + 60, 224, 116)) cycleSfx();
        else if (btn(in, gfxLabel(), SW / 2 - 60, 252, 116)) gfxPanel = 1;
        else if (btn(in, fullscreenPref ? "Pełny ekran" : "Okno", SW / 2 + 60, 252, 116)) toggleFs();
        else if (btn(in, "Zapisz i wyjdź do menu", SW / 2, 284, 236)) { saveGame(); mode = MODE_TITLE; tcWorldDirty = 1; for (int i = 0; i < MAXMOB; i++) S.mob[i].type = 0; }
        break;
    case MODE_ACH:
        drawWorld(); applyLighting(); drawAchScreen(in);
        if (in->pressed[K_ESC]) mode = MODE_PAUSE;
        break;
    case MODE_HELP:
        if (prevMode == MODE_TITLE) { Input z; memset(&z, 0, sizeof z); drawTitle(&z); } else { drawWorld(); applyLighting(); }
        drawHelp();
        if (in->pressed[K_ESC] || in->pressed[K_F1]) mode = prevMode;
        break;
    case MODE_MP: drawMPBrowser(in); break;
    case MODE_SPLIST: drawWorldList(in); break;
    case MODE_NEWWORLD: drawNewWorld(in); break;
    case MODE_ADDSERVER: drawAddServer(in); break;
    case MODE_HOSTSET: drawHostSettings(in); break;
    case MODE_SKIN: drawSkinMenu(in); if (mode != MODE_SKIN && netMode != NM_NONE) netSendPInfoSkin(); break;
    case MODE_MPLIST: drawMPList(in); break;
    case MODE_MPIP: drawMPIP(in); break;
    case MODE_NETWAIT: drawNetWait(in); if (netMode == NM_NONE && !steamBusy && netError[0]) mode = MODE_MP; break;
    case MODE_LOADING: drawLoadingScreen(in, dt); break;
    case MODE_DEAD: {
        if (hcDeathDays || hcCause[0] || S.hardcore) { drawHardcoreDead(in); break; }
        drawWorld(); applyLighting();
        rectA(0, 0, SW, SH, 0x400000, 150);
        textC("NIE ŻYJESZ", SW / 2, 70, 4, 0xff6060);
        char b[64]; snprintf(b, 64, "Przetrwałeś dni: %d", deathDays); textC(b, SW / 2, 130, 2, 0xffffff);
        snprintf(b, 64, "Pokonani wrogowie: %d", deathKills); textC(b, SW / 2, 156, 1, 0xe0e0e0);
        if (btn(in, "Zagraj ponownie (R)", SW / 2, 190, 180) || in->pressed['R']) newGame(S.diff);
        else if (btn(in, "Menu główne", SW / 2, 220, 180) || in->pressed[K_ESC]) { mode = MODE_TITLE; tcWorldDirty = 1; }
        break; }
    }
    applyBrightness();
    if (openChest >= 0 && mode != MODE_INV) { if (netMode == NM_CLIENT) netChestSync(1); openChest = -1; }
    tooltipFlush();
    touchDrawClose();
}

/* ---------------- Discord Rich Presence text (platform layer sends it) ---------------- */
static int netPlayerCount(void);
void game_presence(char *details, int dn, char *state, int sn, int *psize, int *pmax) {
    *psize = *pmax = 0;
    if (mode != MODE_PLAY && mode != MODE_INV && mode != MODE_PAUSE && mode != MODE_MAP && mode != MODE_ACH && mode != MODE_DEAD && mode != MODE_HELP) {
        snprintf(details, dn, "W menu głównym"); state[0] = 0; return;
    }
    if (mode == MODE_HELP && prevMode == MODE_TITLE) { snprintf(details, dn, "W menu głównym"); state[0] = 0; return; }
    int b = anyBoss(), x = (int)S.px, y = (int)S.py;
    const char *where = !inW(x, y) ? "" : S.ground[y][x] == G_DUNGEON ? "w lochu" : y >= CAVE0 ? "w jaskini" : playerOnWater() ? "na morzu" : 0;
    char wb[48]; if (!where) { snprintf(wb, sizeof wb, "%s", GNAME[S.ground[y][x]]); where = wb; }
    if (mode == MODE_DEAD || playerDeadT > 0) snprintf(details, dn, "Zginął... (dzień %d)", S.day);
    else if (b) snprintf(details, dn, "Walczy z bossem: %s", MI[b].name);
    else snprintf(details, dn, "Dzień %d · Poziom %d · %s", S.day, S.level, where);
    if (netMode != NM_NONE) {
        *psize = netMode == NM_HOST ? netPlayerCount() + (dedicated ? 0 : 1) : 0; *pmax = netCfg.maxPlayers > 0 ? netCfg.maxPlayers : MAXP;
        if (netMode == NM_CLIENT) { int n = 1; for (int i = 0; i < MAXP; i++) if (i != myId && NP[i].active) n++; *psize = n; }
        snprintf(state, sn, "%s", netHostDedicated ? "Na serwerze" : "Multiplayer");
    } else snprintf(state, sn, "%s", S.creative ? "Tryb kreatywny" : "Gra jednoosobowa");
}
