/* ================= v14 (6.4): castles, bandit camps, fishing villages, mini-bosses, faction war,
   combat/biome music, backpack sorting, building in a row ================= */

/* ---------------- new structures ---------------- */
static void s3Box(int x0, int y0, int w, int h, int wallO, int floorG, int doorX, int doorY) {
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
        int x = x0 + i, y = y0 + j, edge = i == 0 || j == 0 || i == w - 1 || j == h - 1;
        setG(x, y, floorG);
        if (edge && !(x == doorX && y == doorY)) setO(x, y, wallO); else setO(x, y, O_NONE);
    }
    if (inW(doorX, doorY)) setO(doorX, doorY, O_DOOR);
}
static int buildStruct3(int t, int x0, int y0) {
    if (t == SR_CASTLE) {
        int W = 17, H = 17, cx = x0 + W / 2;
        for (int j = -1; j <= H; j++) for (int i = -1; i <= W; i++) { setO(x0 + i, y0 + j, O_NONE); setG(x0 + i, y0 + j, G_STONE); }
        for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
            int edge = i == 0 || j == 0 || i == W - 1 || j == H - 1;
            if (edge && !(j == H - 1 && abs(x0 + i - cx) <= 1)) setO(x0 + i, y0 + j, (i + j) % 4 ? O_BRICKW : O_WALLS);
        }
        /* corner towers */
        int TX[4] = {x0 - 1, x0 + W - 2, x0 - 1, x0 + W - 2}, TY[4] = {y0 - 1, y0 - 1, y0 + H - 2, y0 + H - 2};
        for (int k = 0; k < 4; k++) { for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) setO(TX[k] + i, TY[k] + j, O_BRICKW); setO(TX[k] + 1, TY[k] + 1, O_LAMP); }
        /* gate posts with torches */
        setO(cx - 2, y0 + H, O_TORCH); setO(cx + 2, y0 + H, O_TORCH);
        /* the keep */
        int kx = cx - 4, ky = y0 + 2;
        s3Box(kx, ky, 9, 6, O_BRICKW, G_FLOOR, cx, ky + 5);
        placeChest(kx + 1, ky + 1, SR_CASTLE); placeChest(kx + 7, ky + 1, SR_CASTLE);
        setO(kx + 3, ky + 1, O_BOOKSHELF); setO(kx + 4, ky + 1, O_FIREPLACE); setO(kx + 5, ky + 1, O_BOOKSHELF);
        setO(kx + 3, ky + 3, O_TABLE); setO(kx + 2, ky + 3, O_CHAIR); setO(kx + 4, ky + 3, O_CHAIR); setO(kx + 6, ky + 3, O_CANDLE); setO(kx + 1, ky + 4, O_BED);
        /* courtyard: barracks, well, barrels, training spot */
        s3Box(x0 + 2, y0 + 10, 5, 4, O_WALLW, G_FLOOR, x0 + 4, y0 + 10);
        setO(x0 + 3, y0 + 12, O_BED); setO(x0 + 5, y0 + 12, O_BED);
        setO(x0 + W - 4, y0 + 10, O_BARREL); setO(x0 + W - 3, y0 + 10, O_BARREL); setO(x0 + W - 4, y0 + 11, O_BARREL);
        setO(x0 + W - 5, y0 + 13, O_WORKBENCH); setO(x0 + W - 3, y0 + 13, O_FURNACE);
        setO(cx, y0 + 11, O_CAMPFIRE);
        for (int k = 0; k < 4; k++) setO(x0 + 1 + k * 5, y0 + 8, O_TORCH);
        return 8;
    }
    if (t == SR_BANDITS) {
        int W = 13, H = 11, cx = x0 + W / 2, cy = y0 + H / 2;
        for (int j = -1; j <= H; j++) for (int i = -1; i <= W; i++) { setO(x0 + i, y0 + j, O_NONE); if (!walkGround(S.ground[y0 + j][x0 + i])) setG(x0 + i, y0 + j, G_GRASS); }
        for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {   /* palisade with two gaps */
            int edge = i == 0 || j == 0 || i == W - 1 || j == H - 1;
            if (edge && !(j == H - 1 && abs(x0 + i - cx) <= 1) && !(i == 0 && abs(y0 + j - cy) <= 1)) setO(x0 + i, y0 + j, O_FENCE);
            else if (!edge) setG(x0 + i, y0 + j, G_PATH);
        }
        /* tents */
        int TXs[3] = {x0 + 1, x0 + W - 5, x0 + 1}, TYs[3] = {y0 + 1, y0 + 1, y0 + H - 4};
        for (int k = 0; k < 3; k++) { s3Box(TXs[k], TYs[k], 4, 3, O_WALLW, G_FLOOR, TXs[k] + 1, TYs[k] + 2); setO(TXs[k] + 2, TYs[k] + 1, O_BED); }
        placeChest(x0 + W - 3, y0 + H - 3, SR_BANDITS); placeChest(x0 + W - 4, y0 + H - 3, SR_BANDITS);
        setO(cx, cy, O_CAMPFIRE); setO(cx + 2, cy, O_BARREL); setO(cx - 2, cy + 1, O_BARREL); setO(cx + 1, cy + 2, O_BONES);
        setO(x0 + W - 2, cy, O_TORCH); setO(cx, y0 + 1, O_TORCH);
        return 6;
    }
    if (t == SR_FISHVIL) {
        int W = 16, H = 11;
        for (int j = -1; j <= H; j++) for (int i = -1; i <= W; i++) { setO(x0 + i, y0 + j, O_NONE); if (!walkGround(S.ground[y0 + j][x0 + i])) setG(x0 + i, y0 + j, G_SAND); }
        for (int k = 0; k < 3; k++) {
            int hx = x0 + k * 5 + 1, hy = y0 + (k == 1 ? 1 : 2);
            s3Box(hx, hy, 4, 4, O_WALLW, G_FLOOR, hx + 1, hy + 3);
            setO(hx + 1, hy + 1, O_BED); setO(hx + 2, hy + 1, k == 1 ? O_TABLE : O_BARREL);
        }
        placeChest(x0 + 7, y0 + 2, SR_FISHVIL);
        for (int i = 0; i < W; i++) { setG(x0 + i, y0 + 7, G_PATH); if (i % 4 == 0) setO(x0 + i, y0 + 8, O_TORCH); }
        /* a small pond with a jetty */
        for (int j = 0; j < 3; j++) for (int i = 0; i < 6; i++) setG(x0 + 5 + i, y0 + 9 + j, G_WATER);
        for (int j = 0; j < 2; j++) setG(x0 + 7, y0 + 9 + j, G_FLOOR);
        setO(x0 + 3, y0 + 9, O_BARREL); setO(x0 + 12, y0 + 9, O_CAMPFIRE);
        return 5;
    }
    return 3;
}
static int struct3TypeAt(int g, float r) {
    switch (g) {
    case G_GRASS: case G_FOREST: return r < 0.2f ? SR_CASTLE : r < 0.7f ? SR_BANDITS : SR_FISHVIL;
    case G_SAVANNA: case G_DESERT: return r < 0.7f ? SR_BANDITS : -1;
    case G_SNOW: return r < 0.5f ? SR_CASTLE : SR_BANDITS;
    case G_SAND: return SR_FISHVIL;
    }
    return -1;
}
static void genStructs3(uint32_t seed) {
    uint32_t rs = seed ^ 0x6a4u ^ (uint32_t)(RX0 * 31 + RY0 * 17);
    int bx = (int)S.spawnX, by = (int)S.spawnY;
    for (int tries = 0, made = 0; tries < 6000 && made < 2 && S.nst < MAXSTRUCT - 40; tries++) {
        int x = RX0 + 14 + (int)(hash2(tries, 11, rs) % (RS - 34)), y = RY0 + 14 + (int)(hash2(tries, 12, rs) % (RS - 34));
        int g = S.ground[y][x];
        if (!walkGround(g)) continue;
        if (abs(x - bx) + abs(y - by) < 45) continue;
        int ok = 1;
        for (int k = 0; k < S.nst && ok; k++) if (S.st[k].y < SURF && abs(S.st[k].x - x) + abs(S.st[k].y - y) < 40) ok = 0;
        for (int j = -2; j <= 19 && ok; j++) for (int i = -2; i <= 19 && ok; i++) { if (!inW(x + i, y + j)) { ok = 0; break; } int gg = S.ground[y + j][x + i]; if (!walkGround(gg) || gg == G_FLOOR || gg == G_FARM) ok = 0; }
        if (!ok) continue;
        int t = struct3TypeAt(g, (hash2(tries, 13, rs) & 0xffff) / 65535.f);
        if (t < 0) continue;
        int c = buildStruct3(t, x, y);
        memset(&S.st[S.nst], 0, sizeof(Struct)); S.st[S.nst].x = x + c; S.st[S.nst].y = y + c; S.st[S.nst].type = t; S.nst++; made++;
    }
}
/* nicer cabins: a few pieces of furniture inside */
static void cabinFurnish(int x0, int y0) {
    int o[4] = {O_BOOKSHELF, O_PLANTPOT, O_NIGHTSTAND, O_CANDLE};
    for (int k = 0; k < 3; k++) { int x = x0 + 2 + k, y = y0 + 3; if (inW(x, y) && !S.obj[y][x] && frand() < 0.7f) setO(x, y, o[(k + (int)(frand() * 4)) & 3]); }
}

/* ---------------- mini-bosses ---------------- */
#define MF_ANNOUNCED 64
static int isMini(int t) { return t == M_BANDITCHIEF || t == M_SLIMEMOTHER || t == M_GHOSTKNIGHT || t == M_OLDBEAR; }
static float miniMaxHp(Mob *m) { return m->hx > 0 ? m->hx : MI[m->type].hp; }
static Mob *spawnMini(int t, float x, float y) {
    Mob *m = spawnMob(t, x, y); if (!m) return 0;
    m->hx = MI[t].hp * (netMode != NM_NONE ? 1.0f + 0.35f * (netPlayerCount() - 1) : 1.0f); m->hp = m->hx;
    return m;
}
static int countMobNear(int t, float x, float y, float r) { int n = 0; for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == t && hypotf(S.mob[i].x - x, S.mob[i].y - y) < r) n++; return n; }
static int playerNear(float x, float y, float r) {
    if (!dedicated && hypotf(S.px - x, S.py - y) < r && playerDeadT <= 0) return 1;
    if (netMode == NM_HOST) for (int p = 1; p < MAXP; p++) if (NP[p].active && NP[p].hp > 0 && hypotf(NP[p].x - x, NP[p].y - y) < r) return 1;
    return 0;
}
/* guards appear when someone comes close to a castle or a bandit camp (once) */
static void guardsTick(void) {
    if (netMode == NM_CLIENT) return;
    for (int k = 0; k < S.nst; k++) {
        Struct *st = &S.st[k];
        if (st->pad || (st->type != SR_CASTLE && st->type != SR_BANDITS)) continue;
        if (!playerNear(st->x + 0.5f, st->y + 0.5f, 22)) continue;
        st->pad = 1;
        if (st->type == SR_CASTLE) {
            spawnMini(M_GHOSTKNIGHT, st->x + 0.5f, st->y - 2.5f);
            for (int q = 0; q < 3; q++) spawnMob(M_SKELETON, st->x - 4 + q * 4 + 0.5f, st->y + 3.5f);
        } else {
            spawnMini(M_BANDITCHIEF, st->x + 0.5f, st->y + 0.5f);
            for (int q = 0; q < 3; q++) spawnMob(M_PIRATE, st->x - 3 + q * 3 + 0.5f, st->y + 2.5f);
        }
    }
}
/* now and then a mini-boss shows up in the wild */
static void miniSpawnTick(float dt) {
    static float t = 60;
    if (netMode == NM_CLIENT || S.creative || (netMode != NM_NONE && !netCfg.mobs)) return;
    t -= dt; if (t > 0) return; t = 50 + frand() * 40;
    if (frand() > 0.12f) return;
    float px_ = S.px, py_ = S.py;
    if (netMode == NM_HOST) { int c = 0; for (int p = 0; p < MAXP; p++) { if (p == myId ? dedicated : !NP[p].active) continue; float x = p == myId ? S.px : NP[p].x, y = p == myId ? S.py : NP[p].y; if (irand(0, c) == 0) { px_ = x; py_ = y; } c++; } if (!c) return; }
    if (py_ >= SURF) return;
    int g = S.ground[(int)py_][(int)px_], t2 = -1;
    if (g == G_SWAMP || (isNight() && frand() < 0.25f)) t2 = M_SLIMEMOTHER;
    if (g == G_SNOW || (g == G_FOREST && seasonOf(S.day) == 3)) t2 = M_OLDBEAR;
    if (isNight() && frand() < 0.35f) { for (int k = 0; k < S.nst; k++) if (S.st[k].type == SR_GRAVEYARD && hypotf(S.st[k].x - px_, S.st[k].y - py_) < 40) { t2 = M_GHOSTKNIGHT; break; } }
    if (t2 < 0) return;
    for (int i = 0; i < MAXMOB; i++) if (isMini(S.mob[i].type)) return;   /* one at a time */
    for (int k = 0; k < 20; k++) {
        float a = frand() * 6.283f, d = 14 + frand() * 6, x = px_ + cosf(a) * d, y = py_ + sinf(a) * d;
        if (inW((int)x, (int)y) && walkGround(S.ground[(int)y][(int)x]) && !S.obj[(int)y][(int)x]) { spawnMini(t2, x, y); return; }
    }
}
static float miniHurtMod(Mob *m, float dmg) {
    if (m->type == M_GHOSTKNIGHT && m->t2 <= 0) { burst(m->x, m->y - 1, 0x9ab8ff, 4, 1.5f); return dmg * 0.35f; }   /* the shield - hit him while he is dazed after a charge */
    return dmg;
}
static void miniTick(Mob *m, float dt, int npid, float npx, float npy, float dist) {
    if (!isMini(m->type)) return;
    float mh = miniMaxHp(m), dx = npx - m->x, dy = npy - m->y, l = hypotf(dx, dy) + 0.001f;
    if (!(m->flags & MF_ANNOUNCED) && npid >= 0 && dist < 16) {
        m->flags |= MF_ANNOUNCED;
        char b[64]; snprintf(b, sizeof b, "Uwaga: %s!", MI[m->type].name);
        broadcastChat(b, 0xff9040); setMsgC(b, 0xff9040); sfxAt(SFX_ROAR, m->x, m->y, 1, 0.8f);
    }
    if (npid < 0) return;
    switch (m->type) {
    case M_BANDITCHIEF:   /* throws fire bombs, whistles for help */
        m->t1 -= dt; if (m->t1 <= 0 && dist < 10) { m->t1 = 2.6f; for (int k = -1; k <= 1; k++) enemyShot(m->x, m->y - 1, npx + k * 1.2f, npy, 6.0f, 12, PJ_FIRE); sfxAt(SFX_SWING, m->x, m->y, 1, 0.7f); }
        m->wt -= dt; if (m->wt <= 0 && dist < 12) { m->wt = 16; bossSummon(m, M_PIRATE, 2); broadcastChat("Herszt woła bandytów!", 0xff9040); }
        break;
    case M_SLIMEMOTHER:   /* leaps, and splits into small slimes as she gets hurt */
        m->t1 -= dt; if (m->t1 <= 0 && dist < 9 && dist > 2) { m->t1 = 3.2f; m->vx = dx / l * 9; m->vy = dy / l * 9; burst(m->x, m->y, 0x60d060, 10, 2); sfxAt(SFX_SPLASH, m->x, m->y, 1, 0.6f); }
        { int stage = m->hp < mh * 0.25f ? 3 : m->hp < mh * 0.5f ? 2 : m->hp < mh * 0.75f ? 1 : 0;
          while ((int)m->cd < stage) { m->cd += 1; bossSummon(m, M_SLIME, 3); burst(m->x, m->y, 0x60d060, 20, 3); } }
        break;
    case M_GHOSTKNIGHT:   /* charges in a straight line; after a charge he is dazed and open */
        if (m->t2 > 0) { m->t2 -= dt; m->vx *= 0.8f; m->vy *= 0.8f; if (frand() < dt * 10) popup(m->x, m->y - 1.6f, "*", 0xffff80); break; }
        m->t1 -= dt;
        if (m->wt > 0) {   /* charging */
            m->wt -= dt; m->vx = m->wx * 12; m->vy = m->wy * 12;
            if (frand() < dt * 30) burst(m->x, m->y - 0.6f, 0x8aa8ff, 2, 1);
            if (m->wt <= 0 || !boxFree(m->x + m->wx * 0.6f, m->y + m->wy * 0.6f, 0.4f, 1)) { m->wt = 0; m->t2 = 1.8f; shake = 0.25f; sfxAt(SFX_BREAKSTONE, m->x, m->y, 1, 0.7f); }
        } else if (m->t1 <= 0 && dist < 10 && dist > 2.5f) { m->t1 = 5; m->wt = 0.7f; m->wx = dx / l; m->wy = dy / l; sfxAt(SFX_ROAR, m->x, m->y, 1, 1.3f); popup(m->x, m->y - 1.8f, "!", 0xff6060); }
        break;
    case M_OLDBEAR:   /* a roar that slows everyone near */
        m->t1 -= dt;
        if (m->t1 <= 0 && dist < 7) {
            m->t1 = 8; shake = 0.4f; addRing(m->x, m->y, 5, 0.6f, 0xd0b080); sfxAt(SFX_ROAR, m->x, m->y, 1, 0.55f);
            if (hypotf(S.px - m->x, S.py - m->y) < 5 && !dedicated) { S.eff[EF_CHILL] = fmaxf(S.eff[EF_CHILL], 3); setMsgC("Ryk niedźwiedzia cię ogłuszył!", 0xffb080); }
        }
        break;
    }
}
static void drawMiniBar(void) {
    Mob *b = 0; float bd = 16;
    for (int i = 0; i < MAXMOB; i++) { Mob *m = &S.mob[i]; if (!isMini(m->type)) continue; float d = hypotf(m->x - S.px, m->y - S.py); if (d < bd) { bd = d; b = m; } }
    if (!b || anyBoss()) return;
    int w = 200, x = SW / 2 - w / 2, y = 22;
    float f = clampf(b->hp / miniMaxHp(b), 0, 1);
    panel(x - 3, y - 3, w + 6, 18, 0x2a1a14);
    rect(x, y + 6, w, 6, 0x401010); rect(x, y + 6, (int)(w * f), 6, 0xe05030); rect(x, y + 6, (int)(w * f), 2, 0xff9070);
    textC(MI[b->type].name, SW / 2, y - 1, 1, 0xffd080);
}
static void drawMiniTint(Mob *m, uint32_t *tint, int *ta) {
    if (m->type == M_SLIMEMOTHER) { *tint = 0x30c040; *ta = 90; }
    else if (m->type == M_GHOSTKNIGHT) { *tint = m->t2 > 0 ? 0xffff80 : 0x6a8aff; *ta = 140; }
    else if (m->type == M_OLDBEAR) { *tint = 0x504030; *ta = 100; }
    else if (m->type == M_BANDITCHIEF) { *tint = 0x802020; *ta = 90; }
}

/* ---------------- faction war (multiplayer) ---------------- */
static int factOn = 0, fTeam[MAXP], fScore[2], fWinT = 0; static float fPx[3], fPy[3], fProg[3]; static int fOwner[3] = {-1, -1, -1};
static const uint32_t TEAMC[2] = {0xe04040, 0x4070ff};
static const char *TEAMN[2] = {"Czerwoni", "Niebiescy"};
#define FWIN 300
static void factionSetTeam(int pid, int t) { if (pid >= 0 && pid < MAXP) fTeam[pid] = t & 1; }
static void factionInit(void) {
    factOn = 1; fScore[0] = fScore[1] = 0;
    for (int k = 0; k < 3; k++) {
        float a = k * 2.094f + 0.5f, x = S.spawnX + cosf(a) * 32, y = S.spawnY + sinf(a) * 32;
        int tx = (int)x, ty = (int)y; for (int q = 0; q < 40 && !(inW(tx, ty) && walkGround(S.ground[ty][tx]) && !S.obj[ty][tx]); q++) { tx += irand(-2, 2); ty += irand(-2, 2); }
        fPx[k] = tx + 0.5f; fPy[k] = ty + 0.5f; fProg[k] = 0; fOwner[k] = -1;
        if (inW(tx, ty)) { setO(tx, ty, O_BANNER); touchTile(tx, ty); }
    }
    int n[2] = {0, 0};
    for (int p = 0; p < MAXP; p++) { if (p == myId ? dedicated : !NP[p].active) continue; fTeam[p] = n[0] <= n[1] ? 0 : 1; n[fTeam[p]]++; }
    broadcastChat("WOJNA FRAKCJI! Zajmujcie sztandary na mapie. Kto pierwszy zdobędzie 300 punktów - wygrywa!", 0xffd040);
}
static void factionJoin(int pid) {
    if (!factOn) return;
    int n[2] = {0, 0}; for (int p = 0; p < MAXP; p++) if (p != pid && ((p == myId && !dedicated) || (p != myId && NP[p].active))) n[fTeam[p]]++;
    fTeam[pid] = n[0] <= n[1] ? 0 : 1;
    char b[80]; snprintf(b, sizeof b, "%s dołącza do drużyny: %s", NP[pid].name, TEAMN[fTeam[pid]]); broadcastChat(b, TEAMC[fTeam[pid]]);
}
static void factionSend(void) {
    WBuf b; wb_init(&b, MSG_FACTION);
    wb_u8(&b, factOn); wb_i32(&b, fScore[0]); wb_i32(&b, fScore[1]);
    for (int k = 0; k < 3; k++) { wb_f32(&b, fPx[k]); wb_f32(&b, fPy[k]); wb_f32(&b, fProg[k]); wb_u8(&b, (uint8_t)(fOwner[k] + 1)); }
    for (int p = 0; p < MAXP; p++) wb_u8(&b, (uint8_t)fTeam[p]);
    netBroadcast(&b, 1, -1);
}
static void factionRecv(RBuf *r) {
    factOn = rb_u8(r); fScore[0] = rb_i32(r); fScore[1] = rb_i32(r);
    for (int k = 0; k < 3; k++) { fPx[k] = rb_f32(r); fPy[k] = rb_f32(r); fProg[k] = rb_f32(r); fOwner[k] = (int)rb_u8(r) - 1; }
    for (int p = 0; p < MAXP; p++) fTeam[p] = rb_u8(r) & 1;
}
static void factionTick(float dt) {
    if (netMode != NM_HOST) { if (netMode == NM_NONE) factOn = 0; return; }
    if (!netCfg.factions) { if (factOn) { factOn = 0; factionSend(); } return; }
    if (!factOn) factionInit();
    if (fWinT > 0) { fWinT -= (int)(dt * 1000); if (fWinT <= 0) { fScore[0] = fScore[1] = 0; for (int k = 0; k < 3; k++) { fProg[k] = 0; fOwner[k] = -1; } broadcastChat("Nowa runda wojny frakcji!", 0xffd040); } }
    else {
        for (int k = 0; k < 3; k++) {
            int c[2] = {0, 0};
            for (int p = 0; p < MAXP; p++) {
                float x, y, hp; if (p == myId) { if (dedicated) continue; x = S.px; y = S.py; hp = playerDeadT > 0 ? 0 : S.hp; } else { if (!NP[p].active) continue; x = NP[p].x; y = NP[p].y; hp = NP[p].hp; }
                if (hp > 0 && hypotf(x - fPx[k], y - fPy[k]) < 3.5f) c[fTeam[p]]++;
            }
            if (c[0] && !c[1]) fProg[k] -= dt * 0.12f * (c[0] > 3 ? 3 : c[0]);
            else if (c[1] && !c[0]) fProg[k] += dt * 0.12f * (c[1] > 3 ? 3 : c[1]);
            fProg[k] = clampf(fProg[k], -1, 1);
            int was = fOwner[k];
            if (fProg[k] <= -1) fOwner[k] = 0; else if (fProg[k] >= 1) fOwner[k] = 1; else if ((was == 0 && fProg[k] > 0) || (was == 1 && fProg[k] < 0)) fOwner[k] = -1;
            if (fOwner[k] != was && fOwner[k] >= 0) { char b[64]; snprintf(b, sizeof b, "%s zajęli sztandar %c!", TEAMN[fOwner[k]], 'A' + k); broadcastChat(b, TEAMC[fOwner[k]]); }
        }
        static float acc = 0; acc += dt;
        while (acc >= 1) { acc -= 1; for (int k = 0; k < 3; k++) if (fOwner[k] >= 0) fScore[fOwner[k]]++; }
        for (int t = 0; t < 2; t++) if (fScore[t] >= FWIN) {
            char b[64]; snprintf(b, sizeof b, "WYGRYWAJĄ %s! Nowa runda za 15 s.", t ? "NIEBIESCY" : "CZERWONI"); broadcastChat(b, TEAMC[t]);
            if (fTeam[myId] == t && !dedicated) { addItem(I_EMERALD, 5); setMsgC("Twoja drużyna wygrała! +5 szmaragdów", 0xffd040); }
            fWinT = 15000;
        }
    }
    static float st = 0; st += dt; if (st > 0.5f) { st = 0; factionSend(); }
}
static int factionSameTeam(int a, int b) { return factOn && a >= 0 && b >= 0 && a < MAXP && b < MAXP && fTeam[a] == fTeam[b]; }
static void drawFactionWorld(int icx, int icy) {
    if (!factOn) return;
    for (int k = 0; k < 3; k++) {
        int cx = (int)(fPx[k] * TS) - icx, cy = (int)(fPy[k] * TS) - icy;
        if (cx < -80 || cy < -80 || cx > SW + 80 || cy > SH + 80) continue;
        uint32_t c = fOwner[k] >= 0 ? TEAMC[fOwner[k]] : 0xc0c0c0;
        int R = (int)(3.5f * TS);
        for (int q = 0; q < 72; q++) { float a = q * 0.0873f; px(cx + (int)(cosf(a) * R), cy + (int)(sinf(a) * R * 0.6f), c); }
        float p = fabsf(fProg[k]); uint32_t pc = fProg[k] < 0 ? TEAMC[0] : TEAMC[1];
        for (int q = 0; q < (int)(72 * p); q++) { float a = -1.5708f + q * 0.0873f; px(cx + (int)(cosf(a) * (R - 2)), cy + (int)(sinf(a) * (R - 2) * 0.6f), pc); }
        char b[8]; snprintf(b, sizeof b, "%c", 'A' + k); textC(b, cx, cy - 34, 2, c);
    }
}
static void drawFactionHud(void) {
    if (!factOn || netMode == NM_NONE) return;
    int y = SH - 58; char b[64];
    panel(SW / 2 - 110, y, 220, 22, 0x1a1a1a);
    snprintf(b, sizeof b, "%d", fScore[0]); textR(b, SW / 2 - 40, y + 4, 0xff8080);
    snprintf(b, sizeof b, "%d", fScore[1]); text(b, SW / 2 + 40, y + 4, 0x90b0ff);
    text("Czerwoni", SW / 2 - 104, y + 4, 0xff8080); textR("Niebiescy", SW / 2 + 104, y + 4, 0x90b0ff);
    for (int k = 0; k < 3; k++) { uint32_t c = fOwner[k] >= 0 ? TEAMC[fOwner[k]] : 0x707070; rect(SW / 2 - 25 + k * 18, y + 3, 14, 10, c); snprintf(b, sizeof b, "%c", 'A' + k); textC(b, SW / 2 - 18 + k * 18, y + 4, 1, 0xffffff); }
    rect(SW / 2 - 105, y + 16, (int)(100 * fminf(1, fScore[0] / (float)FWIN)), 3, TEAMC[0]); rect(SW / 2 + 5, y + 16, (int)(100 * fminf(1, fScore[1] / (float)FWIN)), 3, TEAMC[1]);
    snprintf(b, sizeof b, "Twoja drużyna: %s", TEAMN[fTeam[myId] & 1]); textC(b, SW / 2, y - 10, 1, TEAMC[fTeam[myId] & 1]);
    /* arrows to the banners that are off screen */
    int icx = (int)floorf(camx), icy = (int)floorf(camy);
    for (int k = 0; k < 3; k++) {
        float dx = fPx[k] * TS - icx - SW / 2, dy = fPy[k] * TS - icy - SH / 2;
        if (fabsf(dx) < SW / 2 - 10 && fabsf(dy) < SH / 2 - 10) continue;
        float l = hypotf(dx, dy) + 0.01f; int ax = SW / 2 + (int)(dx / l * (SH / 2 - 40)), ay = SH / 2 + (int)(dy / l * (SH / 2 - 40));
        uint32_t c = fOwner[k] >= 0 ? TEAMC[fOwner[k]] : 0xc0c0c0;
        rect(ax - 6, ay - 6, 13, 13, 0x101010); rect(ax - 5, ay - 5, 11, 11, c); snprintf(b, sizeof b, "%c", 'A' + k); textC(b, ax, ay - 3, 1, 0xffffff);
    }
}
static void drawTeamMarks(int icx, int icy) {
    if (!factOn) return;
    for (int id = 0; id < MAXP; id++) if (id != myId && NP[id].active && NP[id].hp > 0 && layerOf(NP[id].y) == layerOf(S.py)) {
        int sx = (int)(NP[id].x * TS) - icx, sy = (int)(NP[id].y * TS) - icy;
        ellipseA(sx, sy + 1, 7, 3, TEAMC[fTeam[id] & 1], 160);
    }
    if (!dedicated) { int sx = (int)(S.px * TS) - icx, sy = (int)(S.py * TS) - icy; ellipseA(sx, sy + 1, 7, 3, TEAMC[fTeam[myId] & 1], 160); }
}

/* ---------------- music: fights and biome changes ---------------- */
static int musicBiomeWant = 0;
static float combatT = 0;
static int combatMusic(void) {
    int n = 0, mini = 0;
    for (int i = 0; i < MAXMOB; i++) { Mob *m = &S.mob[i]; if (!m->type || MI[m->type].kind != K_HOSTILE) continue; float d = hypotf(m->x - S.px, m->y - S.py); if (d < 8) n++; if (isMini(m->type) && d < 18) mini = 1; }
    if (mini || n >= 3 || (factOn && fScore[0] + fScore[1] > 0 && 0)) combatT = gtime + 8;
    return gtime < combatT;
}
static void musicBiomeTick(void) {   /* the biome must stay the same for a few seconds before the music follows */
    static int cand = -1; static float since = 0;
    if (musicBiomeWant == musicBiome) { cand = -1; return; }
    if (musicBiomeWant != cand) { cand = musicBiomeWant; since = gtime; }
    if (gtime - since > (musicBiomeWant == 3 || musicBiome == 3 ? 0.5f : 6)) musicBiome = musicBiomeWant;
}

/* ---------------- backpack sorting ---------------- */
static int sortKey(const Slot *s) {
    int it = s->item; const ItemInfo *I = &IT[it];
    int cat = I->tool ? 0 : I->food > 0 || I->drink > 0 ? 2 : I->place > 0 ? 3 : 4;
    if (I->tool == T_ARMOR) cat = 1;
    return cat * 1000 + it;
}
static void sortBackpack(void) {
    Slot tmp[NINV]; int n = 0;
    int last = S.bagLevel > 0 ? NINV : 36;
    for (int i = 9; i < last; i++) if (INV(i).item) tmp[n++] = INV(i);
    /* merge stacks */
    for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) {
        Slot *A = &tmp[a], *B = &tmp[b];
        if (!A->item || A->item != B->item || A->ench != B->ench || A->lvl != B->lvl || A->dur != B->dur) continue;
        int st = IT[A->item].stack; if (st <= 1 || A->cnt >= st) continue;
        int mv = st - A->cnt < B->cnt ? st - A->cnt : B->cnt; A->cnt += mv; B->cnt -= mv; if (!B->cnt) B->item = 0;
    }
    int m = 0; for (int a = 0; a < n; a++) if (tmp[a].item) tmp[m++] = tmp[a]; n = m;
    for (int a = 1; a < n; a++) { Slot x = tmp[a]; int k = sortKey(&x), b = a - 1; while (b >= 0 && sortKey(&tmp[b]) > k) { tmp[b + 1] = tmp[b]; b--; } tmp[b + 1] = x; }
    for (int i = 9; i < last; i++) { Slot z = {0}; INV(i) = i - 9 < n ? tmp[i - 9] : z; }
    sfx_play(SFX_CLICK, 0.8f, 1.1f); setMsgC("Plecak posortowany.", 0x90e0ff);
}

/* ---------------- building in a row (hold right button and drag) ---------------- */
static int rowArmed = 0, rowX = -1, rowY = -1, rowItem = 0;
static int rowPlaceable(void) {
    Slot *s = selSlot(); if (!s->item) return 0; int pl = IT[s->item].place;
    if (pl >= 200) return 1;   /* floors, carpets */
    return pl > 0 && pl < O_COUNT && (OB[pl].wall || pl == O_FENCE || pl == O_TORCH);
}
static void rowTick(Input *in, int tx, int ty, int reach, float wx, float wy) {
    if (in->rmbp) { rowArmed = rowPlaceable(); rowX = tx; rowY = ty; rowItem = selSlot()->item; return; }
    if (!in->rmb || !rowArmed) { rowArmed = 0; return; }
    if (selSlot()->item != rowItem || !rowPlaceable()) { rowArmed = 0; return; }
    if (tx == rowX && ty == rowY) return;
    rowX = tx; rowY = ty;
    rightClick(tx, ty, reach, wx, wy);
}

/* ---------------- hooks called from the main loop ---------------- */
static void hostIPAnnounce(void) {
    static int done = 0; if (netMode != NM_HOST || done) return; pubIPFetch();
    if (pubIPState >= 2) { done = 1; char loc[128]; netLocalIP(loc, sizeof loc); char b[200];
        snprintf(b, sizeof b, "Serwer działa! W twojej sieci: %s%s%s", loc, pubIPState == 2 ? ", z internetu: " : "", pubIPState == 2 ? pubIP : ""); chatAdd(b, 0x90e0ff);
        if (pubIPState == 2 && upnpOK && !upnpCgnat(pubIP)) chatAdd("Port otwarty automatycznie - koledzy wpisują to IP i grają (bez VPN).", 0x90ff90);
        else if (pubIPState == 2) chatAdd(upnpCgnat(pubIP) ? "Twój internet (CGNAT) nie pozwala na serwery - potrzebny VPN albo publiczne IP od dostawcy." : "Nie udało się otworzyć portu automatycznie - włącz UPnP w routerze.", 0xffb080); }
}
static void v14Tick(float dt) { hostIPAnnounce(); guardsTick(); miniSpawnTick(dt); factionTick(dt); musicBiomeTick(); }
