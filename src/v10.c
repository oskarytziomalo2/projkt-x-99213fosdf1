/* ================= 5.6: mana & magic weapons, building 2.0 (signs, bridges), sign editing ================= */
static int maxMana(void) { int c = S.manaCrystals; if (c > 6) c = 6; return 50 + 25 * c; }
static void manaTick(float dt) {
    if (!S.reserved3[0]) { S.reserved3[0] = 1; S.mana = maxMana(); }      /* first start of 5.6: full mana */
    float regen = 1.2f + 0.3f * S.skill[SK_STR] * 0;                     /* simple, steady regen */
    if (S.eff[EF_BLESS] > 0) regen *= 2;
    S.mana = clampf(S.mana + regen * dt, 0, maxMana());
}

/* ---------------- visual fx: lightning bolts, falling stars ---------------- */
typedef struct { float x0, y0, x1, y1, t; } Bolt;
static Bolt bolts[12];
typedef struct { float x, y, t, dmg; int owner; } Star;
static Star stars[24];
static void addBolt(float x0, float y0, float x1, float y1) { for (int i = 0; i < 12; i++) if (bolts[i].t <= 0) { bolts[i] = (Bolt){x0, y0, x1, y1, 0.25f}; return; } }

/* damage a mob from the local player (client -> host message, host/SP -> direct) */
static void magicHit(Mob *m, float dmg, int burnT, int slowT) {
    if (!m->type) return;
    if (netMode == NM_CLIENT) {
        WBuf b; wb_init(&b, MSG_HIT); wb_u8(&b, (int)(m - S.mob)); wb_f32(&b, dmg); wb_f32(&b, m->x - S.px); wb_f32(&b, m->y - S.py); wb_u8(&b, burnT); wb_u8(&b, slowT); netSendTo(0, &b, 1);
        m->hurt = 0.2f; char bb[16]; snprintf(bb, 16, "%d", (int)ceilf(dmg)); popup(m->x, m->y - 1.0f * MI[m->type].scale, bb, 0xc0a0ff);
    } else {
        if (burnT && m->burn < burnT) m->burn = burnT;
        if (slowT && m->slow < slowT) m->slow = slowT;
        netKiller = myId; hurtMob(m, dmg, m->x - S.px, m->y - S.py); netKiller = 0;
    }
}
static int enemyMob(Mob *m) { int k = MI[m->type].kind; return m->type && (k == K_HOSTILE || k == K_NEUTRAL); }
static float spellPower(void) { return (1 + 0.03f * (S.level < 30 ? S.level : 30)) * (S.eff[EF_STR] > 0 ? 1.3f : 1); }

static float castCd;
static void v10Cast(float wx, float wy) {
    if (castCd > 0) return;
    int it = selSlot()->item;
    static const struct { int item, cost; float cd; } SP[5] = {{I_WAND_FIRE, 6, 0.45f}, {I_WAND_ICE, 8, 0.6f}, {I_WAND_BOLT, 14, 0.9f}, {I_STAFF_LIFE, 25, 1.5f}, {I_STAFF_STAR, 30, 1.6f}};
    int k = -1; for (int i = 0; i < 5; i++) if (SP[i].item == it) k = i;
    if (k < 0) return;
    if (!S.creative && S.mana < SP[k].cost) { castCd = 0.4f; popup(S.px, S.py - 1.4f, "Za mało many!", 0x9090ff); sfx_play(SFX_CLICK, 0.6f, 0.6f); return; }
    if (!S.creative) S.mana -= SP[k].cost;
    castCd = SP[k].cd; swingT = 0.2f;
    float sx = S.px, sy = S.py - 0.5f, a0 = atan2f(wy - sy, wx - sx), pw = spellPower();
    if (it == I_WAND_FIRE || it == I_WAND_ICE) {
        int n = it == I_WAND_ICE ? 3 : 1, kind = it == I_WAND_ICE ? PJ_ICE : PJ_FIRE; float dmg = (it == I_WAND_ICE ? 11 : 18) * pw;
        for (int q = 0; q < n; q++) {
            float a = a0 + (q - (n - 1) / 2.f) * 0.16f, tx = sx + cosf(a) * 5, ty = sy + sinf(a) * 5;
            shootArrow(sx, sy, tx, ty, it == I_WAND_ICE ? 15 : 12, dmg, 0); arrows[lastArrow].owner = myId; arrows[lastArrow].kind = kind;
            if (netMode == NM_CLIENT) { arrows[lastArrow].dmg = 0; WBuf b; wb_init(&b, MSG_ARROW); wb_f32(&b, sx); wb_f32(&b, sy); wb_f32(&b, tx); wb_f32(&b, ty); wb_f32(&b, dmg); wb_u8(&b, kind); netSendTo(0, &b, 1); }
        }
        sfx_play(it == I_WAND_ICE ? SFX_CAST_ICE : SFX_CAST_FIRE, 0.8f, 0.9f + frand() * 0.2f);
        burst(sx + cosf(a0) * 0.6f, sy + sinf(a0) * 0.6f, it == I_WAND_ICE ? 0xa0e0ff : 0xff8030, 8, 2);
    } else if (it == I_WAND_BOLT) {
        Mob *hit[3] = {0}; float lx = sx, ly = sy, cx = wx, cy = wy;
        for (int j = 0; j < 3; j++) {
            Mob *best = 0; float bd = j == 0 ? 3.0f : 4.5f;
            for (int i = 0; i < MAXMOB; i++) { Mob *m = &S.mob[i]; if (!enemyMob(m) || m == hit[0] || m == hit[1]) continue; if (hypotf(m->x - S.px, m->y - S.py) > 10) continue; float d = hypotf(m->x - cx, m->y - cy); if (d < bd) { bd = d; best = m; } }
            if (!best) break;
            hit[j] = best; addBolt(lx, ly, best->x, best->y - 0.4f * MI[best->type].scale);
            magicHit(best, 26 * pw * (j ? 0.75f : 1), 0, 1); burst(best->x, best->y - 0.4f, 0xfff080, 10, 3);
            lx = best->x; ly = best->y - 0.4f; cx = best->x; cy = best->y;
        }
        if (!hit[0]) addBolt(sx, sy, sx + cosf(a0) * 4, sy + sinf(a0) * 4);
        sfx_play(SFX_ZAP, 0.9f, 0.9f + frand() * 0.2f); shake = 0.1f;
    } else if (it == I_STAFF_LIFE) {
        S.hp = clampf(S.hp + 30, 0, maxHp()); burst(S.px, S.py - 0.5f, 0x60f080, 24, 3); popup(S.px, S.py - 1.4f, "+30", 0x60f080);
        sfx_play(SFX_HEAL, 0.8f, 1);
    } else if (it == I_STAFF_STAR) {
        int n = 0;
        for (int i = 0; i < 24 && n < 6; i++) if (stars[i].t <= 0) { float a = frand() * 6.283f, r = frand() * 2.2f; stars[i] = (Star){wx + cosf(a) * r, wy + sinf(a) * r, 0.5f + n * 0.12f, 30 * pw, myId}; n++; }
        sfx_play(SFX_CAST_ICE, 0.8f, 0.6f);
    }
}
static void v10Tick(float dt) {
    manaTick(dt);
    if (castCd > 0) castCd -= dt;
    for (int i = 0; i < 12; i++) if (bolts[i].t > 0) bolts[i].t -= dt;
    for (int i = 0; i < 24; i++) if (stars[i].t > 0) {
        stars[i].t -= dt;
        if (stars[i].t <= 0) {
            float x = stars[i].x, y = stars[i].y;
            burst(x, y, 0x80e8ff, 16, 4); burst(x, y, 0xffffff, 8, 3); addRing(x, y, 1.6f, 0.4f, 0x80e8ff); shake = fmaxf(shake, 0.12f);
            sfxAt(SFX_BREAKSTONE, x, y, 0.5f, 1.6f);
            for (int k = 0; k < MAXMOB; k++) { Mob *m = &S.mob[k]; if (enemyMob(m) && hypotf(m->x - x, m->y - y) < 1.6f) magicHit(m, stars[i].dmg, 0, 0); }
        }
    }
}
static void v10DrawFx(int icx, int icy) {
    for (int i = 0; i < 12; i++) if (bolts[i].t > 0) {
        Bolt *b = &bolts[i]; int x0 = (int)(b->x0 * TS) - icx, y0 = (int)(b->y0 * TS) - icy, x1 = (int)(b->x1 * TS) - icx, y1 = (int)(b->y1 * TS) - icy;
        int segs = 7, px0 = x0, py0 = y0; uint32_t h = hash2(i, (int)(gtime * 30), 5);
        for (int s = 1; s <= segs; s++) {
            int nx = x0 + (x1 - x0) * s / segs + (s < segs ? (int)((h >> (s * 3)) % 9) - 4 : 0), ny = y0 + (y1 - y0) * s / segs + (s < segs ? (int)((h >> (s * 2 + 7)) % 9) - 4 : 0);
            drawLine(px0, py0, nx, ny, 0xffffff); drawLine(px0 + 1, py0, nx + 1, ny, 0xfff080); drawLine(px0, py0 + 1, nx, ny + 1, 0x80a0ff);
            px0 = nx; py0 = ny;
        }
        ellipseA(x1, y1, 6, 6, 0xfff080, 90);
    }
    for (int i = 0; i < 24; i++) if (stars[i].t > 0) {
        float f = stars[i].t; int tx = (int)(stars[i].x * TS) - icx, ty = (int)(stars[i].y * TS) - icy;
        ellipseA(tx, ty, 6, 3, 0x80e8ff, 60 + (int)((1 - fminf(f, 1)) * 100));
        int sx = tx + (int)(f * 60), sy = ty - (int)(f * 160);
        for (int k = 8; k > 0; k--) ellipseA(sx + k * 3, sy - k * 7, 1 + k / 3, 1 + k / 3, 0x60b0ff, 150 - k * 15);
        ellipseA(sx, sy, 3, 3, 0xffffff, 255); ellipseA(sx, sy, 5, 5, 0x80e8ff, 120);
    }
}

/* ---------------- signs ---------------- */
static int signEditIdx = -1;
static int signFind(int x, int y, int create) {
    for (int i = 0; i < 48; i++) if (S.signs[i].x == x && S.signs[i].y == y && (S.signs[i].t[0] || create)) return i;
    if (!create) return -1;
    for (int i = 0; i < 48; i++) { int sx = S.signs[i].x, sy = S.signs[i].y; if (!S.signs[i].t[0] || !inW(sx, sy) || S.obj[sy][sx] != O_SIGN) { S.signs[i].x = (int16_t)x; S.signs[i].y = (int16_t)y; S.signs[i].t[0] = 0; return i; } }
    return -1;
}
static void netSendSign(int i) {
    if (netMode == NM_NONE || i < 0) return;
    WBuf b; wb_init(&b, MSG_SIGN); wb_u16(&b, S.signs[i].x); wb_u16(&b, S.signs[i].y);
    for (int k = 0; k < 28; k++) wb_u8(&b, (uint8_t)S.signs[i].t[k]);
    if (netMode == NM_HOST) netBroadcast(&b, 0, -1); else netSendTo(0, &b, 1);
}
static void netRecvSign(RBuf *r, int from) {
    int x = rb_u16(r), y = rb_u16(r); char t[28]; for (int k = 0; k < 28; k++) t[k] = (char)rb_u8(r); t[27] = 0;
    int i = signFind(x, y, 1); if (i < 0) return; memcpy(S.signs[i].t, t, 28);
    if (netMode == NM_HOST) { WBuf b; wb_init(&b, MSG_SIGN); wb_u16(&b, x); wb_u16(&b, y); for (int k = 0; k < 28; k++) wb_u8(&b, (uint8_t)t[k]); netBroadcast(&b, 0, from); }
}
static void v10SignText(int tx, int ty, int sx, int sy) {
    if (hypotf(tx + 0.5f - S.px, ty + 0.5f - S.py) > 7) return;
    int i = signFind(tx, ty, 0); const char *t = i >= 0 ? S.signs[i].t : "";
    if (!t[0]) { if (hypotf(tx + 0.5f - S.px, ty + 0.5f - S.py) < 2.5f) textC("PPM - napisz", sx + 8, sy - 10, 1, 0xa09080); return; }
    int w = textLen(t) + 8; rectA(sx + 8 - w / 2, sy - 13, w, 12, 0x1a140c, 200); rect(sx + 8 - w / 2, sy - 13, w, 1, 0x8a6a3a);
    textC(t, sx + 8, sy - 11, 1, 0xfff0d0);
}
/* sign editor overlay (called from MODE_PLAY); returns 1 while editing */
static int v10SignEditor(Input *in) {
    if (signEditIdx < 0) return 0;
    char *t = S.signs[signEditIdx].t;
    textEdit(in, t, 28, 0);
    panel(SW / 2 - 130, SH / 2 - 36, 260, 72, 0x3a2a1a);
    textC("Napis na znaku", SW / 2, SH / 2 - 28, 1, 0xffe080);
    rect(SW / 2 - 118, SH / 2 - 12, 236, 16, 0x101010);
    char b[40]; snprintf(b, sizeof b, "%s%s", t, ((int)(gtime * 2) & 1) ? "_" : ""); text(b, SW / 2 - 114, SH / 2 - 8, 0xffffff);
    textC("Enter - zapisz   Esc - anuluj", SW / 2, SH / 2 + 14, 1, 0xa09080);
    if (in->pressed[K_ENTER]) { netSendSign(signEditIdx); signEditIdx = -1; sfx_play(SFX_PLACE_WOOD, 0.6f, 1.3f); }
    else if (in->pressed[K_ESC]) { signEditIdx = -1; }
    return 1;
}

/* ---------------- right click: mana items, bridge, signs ---------------- */
static int v10RightClick(int tx, int ty, int reach) {
    Slot *s = selSlot(); int item = s->item;
    if (item == I_POT_MANA) { S.mana = clampf(S.mana + 60, 0, maxMana()); useOne(s); giveItem(I_BOTTLE, 1, S.px, S.py); sfx_play(SFX_MANA, 0.8f, 1); burst(S.px, S.py - 0.5f, 0x8a80ff, 16, 2.5f); popup(S.px, S.py - 1.4f, "+60 many", 0xa0a0ff); return 1; }
    if (item == I_MANACRYSTAL) {
        if (S.manaCrystals >= 6) { setMsg("Masz już maksymalną manę (200)."); return 1; }
        S.manaCrystals++; S.mana = maxMana(); useOne(s); sfx_play(SFX_MANA, 0.9f, 0.8f); burst(S.px, S.py - 0.5f, 0xb080ff, 30, 3.5f);
        char b[64]; snprintf(b, sizeof b, "Maksymalna mana: %d", maxMana()); setMsgC(b, 0xb0a0ff); return 1;
    }
    if (!reach) return 0;
    int g = S.ground[ty][tx], o = S.obj[ty][tx];
    if (item == I_BRIDGE && (g == G_WATER || g == G_DEEP) && !o) {
        S.ground[ty][tx] = G_BRIDGE; touchTile(tx, ty); if (!S.creative) useOne(s); sfx_play(SFX_PLACE_WOOD, 0.8f, 1); burst(tx + 0.5f, ty + 0.5f, 0x9a7040, 6, 2); return 1;
    }
    if (g == G_BRIDGE && IT[item].tool == T_AXE && !o) { S.ground[ty][tx] = G_WATER; touchTile(tx, ty); giveItem(I_BRIDGE, 1, tx + 0.5f, ty + 0.5f); sfx_play(SFX_BREAKWOOD, 0.7f, 1.2f); return 1; }
    if (o == O_SIGN) { int i = signFind(tx, ty, 1); if (i >= 0) { signEditIdx = i; } return 1; }
    return 0;
}
