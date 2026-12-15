/* ================= v6 UI: skills, achievements, enchanting, blacksmith, village trade, appearance ================= */

static void drawInvTabs(Input *in) {
    static const char *T[3] = {"Kreatywny", "Crafting", "Postać (K)"};
    static const int ID[3] = {7, 0, 3};
    int k0 = S.creative ? 0 : 1, wd = S.creative ? 104 : 156;
    for (int k = k0; k < 3; k++) {
        int x = 304 + (k - k0) * wd, sel = invTab == ID[k];
        int hov = in->mx >= x && in->mx < x + wd - 4 && in->my >= 10 && in->my < 25;
        panel(x, 10, wd - 4, 15, sel ? 0x6a5a3a : hov ? 0x4a4438 : 0x34302a);
        char b[32]; snprintf(b, sizeof b, "%s%s", T[k], k == 2 && S.skillPts > 0 ? " +" : "");
        textC(b, x + (wd - 4) / 2, 13, 1, sel ? 0xffe080 : 0xd0c8b0);
        if (hov && in->lmbp && !sel) { invTab = ID[k]; sfx_play(SFX_CLICK, 0.7f, 1.2f); }
    }
}

/* ---------- skills ---------- */
static void drawSkillsTab(Input *in) {
    char b[96];
    text("Rozwój postaci", 306, 32, 0xffe080);
    snprintf(b, sizeof b, "Poziom %d   XP %d/%d   Punkty do wydania: %d", S.level, S.xp, xpNeed(S.level), S.skillPts);
    text(b, 306, 46, S.skillPts ? 0x90ff60 : 0xd0d0c0);
    rect(306, 59, 312, 6, 0x101010); rect(307, 60, (int)(310 * clampf(S.xp / (float)xpNeed(S.level), 0, 1)), 4, 0x60d040);
    for (int k = 0; k < NSK; k++) {
        int y = 72 + k * 40;
        panel(304, y, 316, 37, 0x2e2a24);
        rect(310, y + 6, 6, 24, SKCOL[k]);
        text(SKNAME[k], 322, y + 5, SKCOL[k]);
        { char t[96]; fitText(SKDESC[k], t, sizeof t, 220); text(t, 322, y + 20, 0xd0d0c0); }
        for (int p = 0; p < 5; p++) { int px0 = 470 + p * 14; rect(px0, y + 6, 11, 9, 0x101010); if (p < S.skill[k]) rect(px0 + 1, y + 7, 9, 7, SKCOL[k]); }
        int can = S.skillPts > 0 && S.skill[k] < 5;
        if (uiBtn(in, S.skill[k] >= 5 ? "MAX" : "+", 548, y + 6, 64, 24, 0x3a7a34, can)) {
            S.skill[k]++; S.skillPts--; sfx_play(SFX_QUEST, 0.7f, 1.4f); uburst(580, y + 18, SKCOL[k], 14);
            if (k == SK_HP) S.hp += 10;
        }
    }
    text("Punkt za każdy poziom (co 5. poziom: 2 punkty).", 306, 314, 0xa0a090);
}

/* ---------- achievements & statistics ---------- */
static int achPage = 0;
static void drawAchTab(Input *in) {
    char b[96];
    if (uiBtn(in, achPage ? "Osiągnięcia" : "Statystyki", 520, 30, 98, 18, 0x4a5a6a, 1)) achPage ^= 1;
    if (!achPage) {
        snprintf(b, sizeof b, "Osiągnięcia: %d/%d", achCount(), NACH); text(b, 306, 33, 0xffe080);
        int hovI = -1;
        for (int i = 0; i < NACH; i++) {
            int col = i / 15, row = i % 15, x = 304 + col * 158, y = 54 + row * 19;
            int has = achHas(i);
            panel(x, y, 155, 17, has ? 0x2e4a2a : 0x2a2824);
            if (has) textS("v", x + 4, y + 3, 1, 0x90ff60); else rect(x + 5, y + 6, 4, 4, 0x605848);
            text(ACH[i].name, x + 14, y + 3, has ? 0xffffff : 0x908880);
            if (in->mx >= x && in->mx < x + 155 && in->my >= y && in->my < y + 17) hovI = i;
        }
        if (hovI >= 0) { int w = textLen(ACH[hovI].desc) + 12; int x = in->mx + 10; if (x + w > SW) x = SW - w - 2; rect(x, in->my + 10, w, 16, 0x0c0a14); rectO(x, in->my + 10, w, 16, 0x6a4ab0); text(ACH[hovI].desc, x + 6, in->my + 13, 0xffe080); }
        return;
    }
    text("Statystyki", 306, 33, 0xffe080);
    struct { const char *n; int v; } st[] = {
        {"Dni przetrwane", S.day}, {"Pokonani wrogowie", S.stat[ST_KILLS]}, {"Śmierci", S.stat[ST_DEATHS]}, {"Wykopane skały i rudy", S.stat[ST_MINED]},
        {"Zebrane drewno", S.stat[ST_WOOD]}, {"Wytworzone przedmioty", S.stat[ST_CRAFTS]}, {"Przebyty dystans", S.stat[ST_DIST]}, {"Przepłynięte kratki", S.stat[ST_SAIL]},
        {"Wejścia do jaskiń", S.stat[ST_CAVES]}, {"Wykopane rubiny", S.stat[ST_RUBY]}, {"Wykopane ametysty", S.stat[ST_AMETHYST]}, {"Zaklęte przedmioty", S.stat[ST_ENCHANTS]},
        {"Ulepszenia u kowala", S.stat[ST_UPGRADES]}, {"Zadania mieszkańców", S.stat[ST_VQUESTS]}, {"Obronione napady", S.stat[ST_RAIDS]}, {"Odkryte budowle", S.stat[ST_STRUCTS]},
        {"Zdobyte szmaragdy", S.stat[ST_EMERALD]}, {"Wypite mikstury", S.stat[ST_POTIONS]}, {"Zebrane plony", S.stat[ST_CROPS]}, {"Złowione ryby", S.stat[ST_FISH]},
        {"Lodowy Golem", S.stat[ST_B_ICE]}, {"Król Zombie", S.stat[ST_B_KING] > S.stat[ST_BOSS] ? S.stat[ST_B_KING] : S.stat[ST_BOSS]}, {"Królowa Pająków", S.stat[ST_B_QUEEN]}, {"Smok", S.stat[ST_B_DRAGON]},
        {"Zwycięstwa PvP", S.stat[ST_PVPKILLS]}, {"Jazdy konne", S.stat[ST_RIDES]},
    };
    int n = (int)(sizeof st / sizeof st[0]);
    for (int i = 0; i < n; i++) {
        int col = i / 13, row = i % 13, x = 306 + col * 158, y = 54 + row * 21;
        text(st[i].n, x, y, 0xc0b8a0); snprintf(b, sizeof b, "%d", st[i].v); textR(b, x + 150, y + 10, 0xffffff);
        rect(x, y + 19, 150, 1, 0x4a4438);
    }
}

/* ---------- enchanting table ---------- */
static int encTarget = 0;   /* 0 = item in hand, 1 = armour */
static Slot *targetSlot(void) { return encTarget ? &S.armor : selSlot(); }
static void drawTargetPick(Input *in, int y) {
    if (uiBtn(in, "W ręce", 304, y, 80, 18, encTarget == 0 ? 0x6a5a3a : 0x3a3630, 1)) encTarget = 0;
    if (uiBtn(in, "Zbroja", 388, y, 80, 18, encTarget == 1 ? 0x6a5a3a : 0x3a3630, 1)) encTarget = 1;
}
static void drawTargetItem(Slot *s, int y) {
    char b[96];
    panel(304, y, 316, 34, 0x24201a);
    if (!s->item) { text("Brak przedmiotu.", 344, y + 12, 0x908880); return; }
    itemIcon(s->item, 310, y + 9, 1);
    slotName(s, b, sizeof b); text(b, 332, y + 5, 0xffe080);
    if (s->ench) snprintf(b, sizeof b, "Zaklęcie: %s %s", ENAME[enchType(s)], ROMAN[enchLvl(s)]); else snprintf(b, sizeof b, "Bez zaklęcia");
    text(b, 332, y + 18, s->ench ? 0xd0a0ff : 0x908880);
}
static void drawEnchantTab(Input *in) {
    char b[128];
    sprEx(SPR_ENCHANT, 306, 26, 2, 0, 0, 0, 0, 0);
    text("Stół zaklęć", 344, 32, 0xd0a0ff);
    snprintf(b, sizeof b, "Ametysty: %d   Szmaragdy: %d   Poziom: %d", countItem(I_AMETHYST), countItem(I_EMERALD), S.level); text(b, 344, 46, 0xc0b8a0);
    int nearT = nearObj(O_ENCHANT, 3.5f);
    drawTargetPick(in, 64);
    Slot *s = targetSlot();
    drawTargetItem(s, 86);
    int cat = s->item ? enchCat(s->item) : 0;
    if (!nearT) { text("Podejdź bliżej stołu zaklęć!", 306, 130, 0xff8080); return; }
    if (!cat) { textWrap("Tego przedmiotu nie da się zakląć. Weź do ręki broń, łuk albo narzędzie, lub wybierz zbroję.", 306, 130, 52, 0xffb080); return; }
    static const int AM[4] = {0, 2, 4, 7}, EM[4] = {0, 1, 3, 5}, LV[4] = {0, 2, 6, 12};
    for (int k = 0; k < 4; k++) {
        int e = ECAT[cat][k], y = 126 + k * 50;
        panel(304, y, 316, 47, 0x2a2434);
        text(ENAME[e], 310, y + 4, 0xd0a0ff); text(EDESC[e], 310, y + 17, 0xc0c0c0);
        for (int l = 1; l <= 3; l++) {
            int can = countItem(I_AMETHYST) >= AM[l] && countItem(I_EMERALD) >= EM[l] && S.level >= LV[l] && !(enchType(s) == e && enchLvl(s) >= l);
            char lb[8]; snprintf(lb, 8, "%s", ROMAN[l]);
            int bx = 310 + (l - 1) * 104;
            if (uiBtn(in, lb, bx, y + 29, 30, 15, 0x6a3a9a, can)) {
                removeItem(I_AMETHYST, AM[l]); removeItem(I_EMERALD, EM[l]); setEnch(s, e, l);
                S.stat[ST_ENCHANTS]++; gainXP(8 * l, S.px, S.py); sfx_play(SFX_POTION, 0.9f, 0.7f); sfx_play(SFX_DISCOVER, 0.6f, 1.5f);
                uburst(460, y + 20, 0xd0a0ff, 24); snprintf(b, sizeof b, "Zaklęto: %s %s!", ENAME[e], ROMAN[l]); setMsgC(b, 0xd0a0ff);
            }
            snprintf(b, sizeof b, "%dA %dS p%d", AM[l], EM[l], LV[l]); textS(b, bx + 33, y + 33, 1, can ? 0xd0d0ff : 0x706878);
        }
    }
    text("A = ametysty, S = szmaragdy, p = wymagany poziom", 306, 328, 0x8a8270);
}

/* ---------- blacksmith ---------- */
static void upgradeCost(int l, int *iron, int *gold, int *em, int *dia) { *iron = 3 * (l + 1); *gold = l + 1; *em = 2 * (l + 1); *dia = l >= 3 ? l - 2 : 0; }
static void drawSmithTab(Input *in) {
    char b[128];
    Mob *m = tradeMob >= 0 ? &S.mob[tradeMob] : 0;
    if (!m || m->type != M_SMITH || hypotf(m->x - S.px, m->y - S.py) > 6) { text("Kowal jest za daleko.", 306, 40, 0xff9080); return; }
    sprEx(SPR_SMITH, 306, 26, 2, 0, 0, 0, 0, 0);
    text("Kowal", 344, 32, 0xffe080);
    text("Ulepszę twoją broń, narzędzia i zbroję (max +5).", 344, 46, 0xc0b8a0);
    drawTargetPick(in, 64);
    Slot *s = targetSlot();
    drawTargetItem(s, 86);
    if (!s->item || !upgradeable(s->item)) { textWrap("Weź do ręki broń, łuk albo narzędzie, lub wybierz zbroję.", 306, 130, 52, 0xffb080); return; }
    int l = s->lvl, iron, gold, em, dia; upgradeCost(l, &iron, &gold, &em, &dia);
    panel(304, 126, 316, 96, 0x2e2a24);
    if (l >= 5) text("Ten przedmiot jest już ulepszony do maksimum!", 310, 132, 0x90ff90);
    else {
        snprintf(b, sizeof b, "Ulepszenie: +%d -> +%d", l, l + 1); text(b, 310, 132, 0xffe080);
        text(IT[s->item].tool == T_ARMOR ? "+3% obrony, +20% wytrzymałości" : "+10% obrażeń/szybkości, +20% wytrzymałości", 310, 145, 0xc0c0c0);
        int items[4] = {I_IRON, I_GOLD, I_EMERALD, I_DIAMOND}, need[4] = {iron, gold, em, dia}, ok = 1;
        for (int k = 0; k < 4; k++) { if (!need[k]) continue; int have = countItem(items[k]); if (have < need[k]) ok = 0;
            int x = 310 + k * 76; itemIcon(items[k], x, 160, 1); snprintf(b, sizeof b, "%d/%d", have, need[k]); text(b, x + 18, 164, have >= need[k] ? 0x90ff90 : 0xff8080); }
        if (uiBtn(in, "ULEPSZ", 310, 188, 150, 26, 0x3a7a34, ok)) {
            for (int k = 0; k < 4; k++) if (need[k]) removeItem(items[k], need[k]);
            s->lvl++; s->dur = slotMaxDur(s); S.stat[ST_UPGRADES]++; if (s->lvl > S.stat[ST_MAXUPG]) S.stat[ST_MAXUPG] = s->lvl;
            gainXP(10 + 5 * s->lvl, S.px, S.py); sfx_play(SFX_MINE, 1.0f, 1.3f); sfx_play(SFX_CRAFT, 0.8f, 1); uburst(385, 200, 0xffe060, 20);
            snprintf(b, sizeof b, "Kowal ulepszył przedmiot do +%d!", s->lvl); setMsgC(b, 0x90ff90);
        }
    }
    int md = slotMaxDur(s);
    if (md) {
        panel(304, 228, 316, 44, 0x2e2a24);
        snprintf(b, sizeof b, "Naprawa: %d/%d wytrzymałości  (2 żelaza + 1 szmaragd)", s->dur, md); text(b, 310, 233, 0xc0c0c0);
        int ok = s->dur < md && countItem(I_IRON) >= 2 && countItem(I_EMERALD) >= 1;
        if (uiBtn(in, "NAPRAW", 310, 247, 120, 20, 0x3a5a7a, ok)) { removeItem(I_IRON, 2); removeItem(I_EMERALD, 1); s->dur = md; sfx_play(SFX_MINE, 0.9f, 1.1f); setMsgC("Naprawiono!", 0x90ff90); }
    }
}

/* ---------- village traders ---------- */
static const Offer FARMER_OFF[8] = {
    {I_EMERALD, 1, I_BREAD, 4}, {I_EMERALD, 1, I_CARROT, 6}, {I_EMERALD, 1, I_BAKEDPOTATO, 5}, {I_EMERALD, 2, I_PIE, 2},
    {I_EMERALD, 1, I_SEEDS, 10}, {I_EMERALD, 3, I_SADDLE, 1}, {I_WHEAT, 12, I_EMERALD, 1}, {I_PUMPKIN, 3, I_EMERALD, 1}};
static const Offer PRIEST_OFF[8] = {
    {I_EMERALD, 3, I_AMETHYST, 2}, {I_EMERALD, 3, I_POT_HEAL, 2}, {I_EMERALD, 4, I_POT_REGEN, 1}, {I_EMERALD, 4, I_POT_NIGHT, 1},
    {I_EMERALD, 2, I_BOTTLE, 6}, {I_EMERALD, 12, I_ACC_LIFE, 1}, {I_BONE, 10, I_EMERALD, 1}, {I_SPIDEREGG, 1, I_EMERALD, 2}};
static void tradeRow(Input *in, const Offer *O, int y) {
    char b[96]; int can = countItem(O->give) >= O->gn;
    panel(304, y, 316, 30, can ? 0x2e3a2a : 0x2a2824);
    itemIcon(O->give, 310, y + 7, 1); snprintf(b, 96, "%d x %s", O->gn, IT[O->give].name); text(b, 330, y + 10, can ? 0xffffff : 0x908880);
    text("->", 452, y + 10, 0xffe080);
    itemIcon(O->get, 468, y + 7, 1); snprintf(b, 96, "%d", O->n); text(b, 487, y + 10, 0xffffff);
    if (uiBtn(in, "Wymień", 548, y + 4, 66, 22, 0x3a7a34, can)) {
        removeItem(O->give, O->gn);
        if (addItem(O->get, O->n)) setMsgC("Ekwipunek pełny!", 0xff8080);
        S.stat[ST_TRADES]++; if (tradeMob >= 0 && frand() < 0.5f) repGain(mobVillage(&S.mob[tradeMob]), 1); if (O->get == I_EMERALD) S.stat[ST_EMERALD] += O->n;
        sfx_play(SFX_COIN, 0.9f, 1); uburst(580, y + 15, 0x60ff90, 12);
    }
    if (in->mx >= 468 && in->mx < 484 && in->my >= y + 7 && in->my < y + 23 && !held.item) tooltip(in, O->get, 0);
}
static int drawVillageTrade(Input *in) {
    Mob *m = tradeMob >= 0 ? &S.mob[tradeMob] : 0;
    if (!m || (m->type != M_FARMER && m->type != M_PRIEST)) return 0;
    char b[96];
    sprEx(MI[m->type].spr, 306, 30, 2, 0, 0, 0, 0, 0);
    text(MI[m->type].name, 344, 34, 0xffe080);
    snprintf(b, sizeof b, "Masz szmaragdów: %d", countItem(I_EMERALD)); text(b, 344, 48, 0xc0b8a0);
    const Offer *L = m->type == M_FARMER ? FARMER_OFF : PRIEST_OFF;
    int n = m->type == M_PRIEST ? 7 : 8;
    for (int k = 0; k < n; k++) tradeRow(in, &L[k], 66 + k * 33);
    if (m->type == M_PRIEST) {
        int y = 66 + 7 * 33, can = countItem(I_EMERALD) >= 5;
        panel(304, y, 316, 30, 0x3a3420);
        text("Błogosławieństwo (5 min): leczenie + szczęście", 310, y + 10, 0xffe080);
        if (uiBtn(in, "5 szm.", 548, y + 4, 66, 22, 0x8a7a30, can)) { removeItem(I_EMERALD, 5); S.eff[EF_BLESS] = 300; sfx_play(SFX_POTION, 0.9f, 1.2f); uburst(580, y + 15, 0xffe080, 20); setMsgC("Kapłan cię pobłogosławił!", 0xffe080); }
    }
    return 1;
}

/* ---------- character appearance ---------- */
static void saveSettings(void);
static void drawSkinMenu(Input *in) {
    if (skinPrev == MODE_TITLE || skinPrev >= MODE_MP) drawTitleBg(); else { drawWorld(); applyLighting(); rectA(0, 0, SW, SH, 0, 140); }
    textC("WYGLĄD POSTACI", SW / 2, 26, 3, 0x9ae06a);
    panel(SW / 2 - 200, 64, 130, 170, 0x24201a);
    int fr = ((int)(gtime * 3)) & 1, dir = ((int)(gtime / 2)) % 3;
    int id = dir == 0 ? (fr ? SPR_P_DOWN2 : SPR_P_DOWN) : dir == 1 ? (fr ? SPR_P_SIDE2 : SPR_P_SIDE) : (fr ? SPR_P_UP2 : SPR_P_UP);
    drawChar(id, SW / 2 - 199, 80, 8, 0, skinShirt, skinHair, skinSkin, 0, 0);
    const char *lab[3] = {"Koszulka", "Włosy", "Skóra"};
    int *val[3] = {&skinShirt, &skinHair, &skinSkin}, mx[3] = {10, 8, 4};
    const uint32_t *pal[3] = {SHIRTC, HAIRC, SKINC};
    for (int k = 0; k < 3; k++) {
        int y = 84 + k * 46;
        text(lab[k], SW / 2 - 40, y, 0xffe080);
        for (int c = 0; c < mx[k]; c++) {
            int x = SW / 2 - 40 + c * 24, yy = y + 14, sel = *val[k] == c;
            int hov = in->mx >= x && in->mx < x + 20 && in->my >= yy && in->my < yy + 20;
            rect(x - 2, yy - 2, 24, 24, sel ? 0xffffff : hov ? 0x909090 : 0x101010);
            rect(x, yy, 20, 20, pal[k][c]);
            if (hov && in->lmbp) { *val[k] = c; sfx_play(SFX_CLICK, 0.8f, 1); saveSettings(); }
        }
    }
    textWrap("Twój wygląd widzą znajomi w trybie wieloosobowym. Ustawienia zapisują się automatycznie.", SW / 2 - 40, 226, 40, 0xc0c8b0);
    if (btn(in, "Gotowe", SW / 2, 290, 180) || in->pressed[K_ESC]) mode = skinPrev;
}
