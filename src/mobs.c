/* effects, collision, mobs AI, spawning, projectiles */

static float pv(void) { return 0.92f + (rand() % 100) / 625.f; }
static void sfxAt(int id, float wx, float wy, float vol, float pitch) {
    float d = hypotf(wx - S.px, wy - S.py), v = vol * clampf(1 - d / 18, 0, 1);
    v *= v > 0 ? (0.4f + 0.6f * v) : 0;
    if (v > 0.02f) sfx_play_pan(id, v, pitch, clampf((wx - S.px) / 9, -0.85f, 0.85f));
}
static void popup(float x, float y, const char *s, uint32_t c) {
    int best = 0; float bt = 99;
    for (int i = 0; i < 32; i++) { if (pops[i].t <= 0) { best = i; break; } if (pops[i].t < bt) { bt = pops[i].t; best = i; } }
    pops[best].x = x; pops[best].y = y; pops[best].t = 1.3f; pops[best].c = c; snprintf(pops[best].s, 40, "%s", s);
}
static void burst(float x, float y, uint32_t c, int n, float sp) {
    int i = 0;
    for (int k = 0; k < n; k++) {
        for (; i < 400; i++) if (parts[i].t <= 0) break;
        if (i >= 400) return;
        float a = frand() * 6.283f, v = sp * (0.3f + frand());
        parts[i].x = x; parts[i].y = y; parts[i].vx = cosf(a) * v; parts[i].vy = sinf(a) * v - 1.5f;
        parts[i].life = parts[i].t = 0.4f + frand() * 0.4f; parts[i].c = c;
    }
}
static void addFlyer(int item, float sx, float sy, int slot) {
    for (int i = 0; i < 24; i++) if (flyers[i].t <= 0) {
        flyers[i] = (Flyer){item, sx, sy, 0, 0, 0.55f, 0.55f, slot}; return;
    }
}
/* add item with a pickup animation from world position */
static int giveItem(int item, int n, float wx, float wy) {
    int left = addItem(item, n);
    if (n - left > 0) {
        char b[48]; snprintf(b, 48, "+%d %s", n - left, IT[item].name);
        popup(wx, wy - 0.6f, b, 0xffffff);
        sfx_play(SFX_PICKUP, 0.55f, pv());
        addFlyer(item, wx * TS - camx - 8, wy * TS - camy - 8, lastSlot);
        if (item == I_WOOD) S.stat[ST_WOOD] += n - left;
        if (item == I_STONE) S.stat[ST_STONE] += n - left;
        if (item == I_DIAMOND) S.stat[ST_DIAMOND] += n - left;
        if (item == I_EMERALD) S.stat[ST_EMERALD] += n - left;
    }
    if (left) { setMsgC("Ekwipunek pełny - reszta leży na ziemi.", 0xff8080); dropItemN(item, left, 0, S.px, S.py); }
    return 0;
}

/* ---------------- collision ---------------- */
static int solidFor(int x, int y, int mob) {
    if (!inW(x, y)) return 1;
    int g = S.ground[y][x];
    if (!walkGround(g)) {
        int ice = iceNow && g == G_WATER && y < SURF;
        if (!ice && !(mob == 0 && canSwimNow && isWaterG(g))) return 1;
    }
    int o = S.obj[y][x];
    return mob ? OB[o].msolid : OB[o].solid;
}
static int boxFree(float x, float y, float r, int m) {
    int x0 = (int)floorf(x - r), x1 = (int)floorf(x + r), y0 = (int)floorf(y - r), y1 = (int)floorf(y + r);
    for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) if (solidFor(i, j, m)) return 0;
    return 1;
}
static void moveBox(float *x, float *y, float dx, float dy, float r, int m) {
    if (boxFree(*x + dx, *y, r, m)) *x += dx;
    if (boxFree(*x, *y + dy, r, m)) *y += dy;
}
/* ---------------- pathfinding: one distance field (Dijkstra) around every player ----------------
   Mobs walk "downhill" in the field, so they go around trees, rocks and water. Player-built walls and doors
   are allowed but expensive, so a mob only goes through a wall (and breaks it) when there is no other way. */
#define FLD 76
#define FINF 0x3fffffff
typedef struct { int valid, x0, y0, cx, cy; float t; int d[FLD * FLD]; } Field;
static Field fields[MAXP];
static int pathPass(int x, int y) { return inW(x, y) && !solidFor(x, y, 1); }
static int pathWall(int x, int y) { if (!inW(x, y)) return 0; int o = S.obj[y][x]; return OB[o].wall && walkGround(S.ground[y][x]); }
static void buildField(Field *F, float px_, float py_) {
    static int heap[FLD * FLD * 4], hn;
    int cx = (int)px_, cy = (int)py_;
    F->x0 = cx - FLD / 2; F->y0 = cy - FLD / 2; F->cx = cx; F->cy = cy; F->valid = 1;
    for (int i = 0; i < FLD * FLD; i++) F->d[i] = FINF;
    int s = (FLD / 2) * FLD + FLD / 2; F->d[s] = 0; hn = 0; heap[hn++] = s;
    static const int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1}, DY[8] = {0, 0, 1, -1, 1, -1, 1, -1};
    while (hn) {
        /* pop min */
        int u = heap[0]; heap[0] = heap[--hn];
        for (int i = 0;;) { int l = i * 2 + 1, r = l + 1, b = i; if (l < hn && F->d[heap[l]] < F->d[heap[b]]) b = l; if (r < hn && F->d[heap[r]] < F->d[heap[b]]) b = r; if (b == i) break; int t = heap[i]; heap[i] = heap[b]; heap[b] = t; i = b; }
        int ux = u % FLD, uy = u / FLD, du = F->d[u];
        int wx = ux + F->x0, wy = uy + F->y0;
        for (int k = 0; k < 8; k++) {
            int nx = ux + DX[k], ny = uy + DY[k]; if (nx < 0 || ny < 0 || nx >= FLD || ny >= FLD) continue;
            int gx = wx + DX[k], gy = wy + DY[k]; if (!inW(gx, gy) || layerOf(gy) != layerOf(cy)) continue;
            int cost;
            if (pathPass(gx, gy)) cost = k < 4 ? 10 : 14;
            else if (k < 4 && pathWall(gx, gy)) cost = 150;
            else continue;
            if (k >= 4 && (!pathPass(wx + DX[k], wy) || !pathPass(wx, wy + DY[k]))) continue;   /* no corner cutting */
            int v = ny * FLD + nx, nd = du + cost;
            if (nd < F->d[v] && hn < FLD * FLD * 4) {
                F->d[v] = nd; heap[hn] = v;
                for (int i = hn++; i > 0;) { int p = (i - 1) / 2; if (F->d[heap[p]] <= F->d[heap[i]]) break; int t = heap[i]; heap[i] = heap[p]; heap[p] = t; i = p; }
            }
        }
    }
}
static void updateFields(float dt) {
    for (int p = 0; p < MAXP; p++) {
        Field *F = &fields[p]; float px_, py_; int alive;
        if (p == myId) { px_ = S.px; py_ = S.py; alive = playerDeadT <= 0 && !dedicated; }
        else { px_ = NP[p].x; py_ = NP[p].y; alive = netMode == NM_HOST && NP[p].active && NP[p].hp > 0; }
        if (!alive) { F->valid = 0; continue; }
        F->t -= dt;
        if (F->t <= 0 || !F->valid || abs((int)px_ - F->cx) + abs((int)py_ - F->cy) >= 2) { F->t = 0.35f; buildField(F, px_, py_); }
    }
}
/* direction along the field for a mob chasing player pid; 0 = no path known (use the old straight walk) */
static int flowDir(int pid, Mob *m, float *ox, float *oy) {
    if (pid < 0 || pid >= MAXP) return 0;
    Field *F = &fields[pid]; if (!F->valid) return 0;
    int tx = (int)m->x, ty = (int)m->y, lx = tx - F->x0, ly = ty - F->y0;
    if (lx < 1 || ly < 1 || lx >= FLD - 1 || ly >= FLD - 1) return 0;
    int d = F->d[ly * FLD + lx]; if (d >= FINF) return 0;
    static const int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1}, DY[8] = {0, 0, 1, -1, 1, -1, 1, -1};
    int best = d, bx = -1, by = -1;
    for (int k = 0; k < 8; k++) {
        int nx = lx + DX[k], ny = ly + DY[k], nd = F->d[ny * FLD + nx];
        if (k >= 4 && (!pathPass(tx + DX[k], ty) || !pathPass(tx, ty + DY[k]))) continue;
        if (nd < best) { best = nd; bx = tx + DX[k]; by = ty + DY[k]; }
    }
    if (bx < 0) return 0;
    float dx = bx + 0.5f - m->x, dy = by + 0.5f - m->y, l = hypotf(dx, dy) + 0.0001f;
    *ox = dx / l; *oy = dy / l; return 1;
}

static int countMob(int type) { int n = 0; for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == type) n++; return n; }
static int countKind(int kind) { int n = 0; for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type && MI[S.mob[i].type].kind == kind) n++; return n; }
static float mobMaxHp(int type) {
    float hp = MI[type].hp;
    if (MI[type].kind == K_HOSTILE && !isBoss(type)) hp *= 1 + (S.day < 15 ? S.day : 15) * 0.06f;
    return hp;
}
static Mob *spawnMob(int type, float x, float y) {
    for (int i = 0; i < MAXMOB; i++) if (!S.mob[i].type) {
        Mob *m = &S.mob[i]; memset(m, 0, sizeof *m); m->type = type; m->x = x; m->y = y; m->hx = x; m->hy = y;
        m->hp = mobMaxHp(type); m->anim = frand() * 4; return m;
    }
    return 0;
}
static int findSpawn(float dmin, float dmax, int gmask, float *ox, float *oy) {
    for (int tries = 0; tries < 40; tries++) {
        float a = frand() * 6.283f, d = dmin + frand() * (dmax - dmin);
        int x = (int)(S.px + cosf(a) * d), y = (int)(S.py + sinf(a) * d);
        if (!inW(x, y) || layerOf(y) != layerOf(S.py) || !walkGround(S.ground[y][x]) || S.obj[y][x] != O_NONE) continue;
        if (S.ground[y][x] == G_FLOOR || S.ground[y][x] == G_FARM || S.ground[y][x] == G_PATH || S.ground[y][x] == G_CARPET) continue;
        if (gmask && !(gmask & (1 << S.ground[y][x]))) continue;
        *ox = x + 0.5f; *oy = y + 0.5f; return 1;
    }
    return 0;
}

/* ---------------- time / light ---------------- */
static float lightLevel(void) {
    float t = S.time;
    if (t < 0.62f) return 1.f;
    if (t < 0.72f) return 1.f - (t - 0.62f) / 0.10f * 0.86f;
    if (t < 0.93f) return 0.14f;
    return 0.14f + (t - 0.93f) / 0.07f * 0.86f;
}
static int isNight(void) { return S.time > 0.68f && S.time < 0.96f; }

static void damagePlayer(float d, float fromx, float fromy) {
    if (S.creative) return;
    if (dodgeT > 0) { popup(S.px, S.py - 1.2f, "Unik!", 0xa0e0ff); return; }   /* 6.0: dodging makes you untouchable for a moment */
    if ((mode != MODE_PLAY && !(netMode != NM_NONE && (mode == MODE_INV || mode == MODE_PAUSE || mode == MODE_MAP || mode == MODE_ACH))) || sleepFade > 0) return;
    if (S.armor.item) {
        d *= 1 - armorDefS(&S.armor);
        if (S.armor.dur > 0) S.armor.dur--;
        if (!S.armor.dur) { setMsgC("Twoja zbroja się rozpadła!", 0xff8080); S.armor.item = 0; }
    }
    if (S.riding && d > 0) d *= S.horseArmor ? 0.65f : 0.9f;
    if (S.armor.item == I_ABYSSARMOR) S.eff[EF_BURN] = 0;
    S.hp -= d; hurtFlash = 0.35f; shake = 0.25f;
    sfx_play(SFX_HURT, 0.9f, pv());
    float dx = S.px - fromx, dy = S.py - fromy, l = sqrtf(dx * dx + dy * dy) + 0.001f;
    moveBox(&S.px, &S.py, dx / l * 0.35f, dy / l * 0.35f, 0.3f, 0);
    burst(S.px, S.py - 0.3f, 0xc02020, 6, 3);
    char b[16]; snprintf(b, 16, "-%d", (int)ceilf(d)); popup(S.px, S.py - 1.0f, b, 0xff5050);
}

static void killMob(Mob *m) {
    const MobInfo *I = &MI[m->type];
    int luck = S.acc.item == I_ACC_SEA || (netKiller == myId && luckRoll());
    for (int k = 0; k < 3; k++) if (I->drop[k][0] && irand(1, 100) <= I->drop[k][3] + (luck ? 15 : 0)) {
        int n = irand(I->drop[k][1], I->drop[k][2]) + (luck && frand() < 0.4f && !isBoss(m->type) ? 1 : 0);
        if (n > 0) netGive(netKiller, I->drop[k][0], n, m->x, m->y - 0.3f * k);
    }
    onMobKilled(m);
    if (MI[m->type].kind == K_VILLAGER && isColonist(m)) colonistDied(m);
    else if (MI[m->type].kind == K_VILLAGER && m->home) { int vk = mobVillage(m); if (vk >= 0) S.st[vk].t = 90; if (hypotf(m->x - S.px, m->y - S.py) < 30) setMsgC("Mieszkaniec wioski zginął!", 0xff8060); }
    v11EliteKilled(m);
    if (m->type == M_ABYSSLORD) abyssLordKilled(m);
    if (isBoss(m->type)) {
        char b[96]; snprintf(b, sizeof b, "POKONANO: %s! Sprawdź łupy!", I->name);
        setMsgC(b, 0xffe060); shake = 0.8f; sfx_play(SFX_ROAR, 1.0f, 0.7f); sfx_play(SFX_QUEST, 0.9f, 1);
        if (netMode == NM_HOST) { WBuf c; wb_init(&c, MSG_CHAT); wb_u8(&c, 255); wb_put(&c, b, (int)strlen(b) + 1); netBroadcast(&c, 1, -1); }
        netGive(netKiller, I_EMERALD, m->type == M_DRAGON ? irand(12, 18) : irand(5, 9), m->x, m->y - 1);
        for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type && MI[S.mob[i].type].kind == K_HOSTILE && !isBoss(S.mob[i].type) && hypotf(S.mob[i].x - m->x, S.mob[i].y - m->y) < 20) { burst(S.mob[i].x, S.mob[i].y, 0x555555, 8, 2); S.mob[i].type = 0; }
    }
    else if (m->type == M_GOLEM) sfxAt(SFX_BREAKSTONE, m->x, m->y, 0.8f, 0.8f);
    else if (I->undead) sfxAt(m->type == M_SKELETON ? SFX_RATTLE : SFX_GROAN, m->x, m->y, 0.8f, m->type == M_SKELETON ? 0.8f : 1.25f);
    uint32_t c = I->undead ? 0x3f6b3a : 0xc02020; if (m->type == M_SKELETON) c = 0xe0e0e0; if (m->type == M_GOLEM) c = 0xc0c8d0;
    burst(m->x, m->y - 0.3f, c, isBoss(m->type) ? 80 : 14, 4);
    m->type = 0;
}
static void hurtMob(Mob *m, float dmg, float kx, float ky) {
    dmg = miniHurtMod(m, dmg);
    if (!m->type) return;
    dmg *= v11EliteTaken(m);
    m->hp -= dmg; m->hurt = 0.2f;
    sfxAt(SFX_HIT, m->x, m->y, 0.8f, (MI[m->type].scale > 1 ? 0.7f : 1.0f) * pv());
    float l = hypotf(kx, ky) + 0.001f, kb = MI[m->type].scale > 1 ? 2.5f : 7;
    m->vx = kx / l * kb; m->vy = ky / l * kb;
    char b[16]; snprintf(b, 16, "%d", (int)ceilf(dmg)); popup(m->x, m->y - 1.0f * MI[m->type].scale, b, 0xffd060);
    burst(m->x, m->y - 0.4f, MI[m->type].undead ? 0x3f6b3a : 0xc02020, 4, 3);
    if (MI[m->type].kind == K_PASSIVE) m->scared = 4;
    if (MI[m->type].kind == K_NEUTRAL) m->atk = 20; /* angry */
    if (m->hp <= 0) killMob(m);
}

static void shootArrow(float x, float y, float tx, float ty, float speed, float dmg, int enemy) {
    for (int a = 0; a < 96; a++) if (arrows[a].t <= 0) {
        float dx = tx - x, dy = ty - y, l = hypotf(dx, dy) + 0.001f;
        arrows[a] = (Arrow){x, y, dx / l * speed, dy / l * speed, 1.2f, dmg, enemy, 0}; lastArrow = a; return;
    }
}

static int isHostileTo(int a, int b) { /* does mob type a attack mob type b */
    int ka = MI[a].kind, kb = MI[b].kind;
    if (ka == K_HOSTILE) return kb == K_ALLY || kb == K_VILLAGER;
    if (ka == K_ALLY) return kb == K_HOSTILE || (kb == K_NEUTRAL && b != M_CROC);
    return 0;
}

static void updateArrows(float dt) {
    for (int a = 0; a < 96; a++) if (arrows[a].t > 0) {
        Arrow *r = &arrows[a]; r->t -= dt; r->x += r->vx * dt; r->y += r->vy * dt;
        int ax = (int)r->x, ay = (int)r->y;
        if (!inW(ax, ay) || (r->owner != NK_WORLD && OB[S.obj[ay][ax]].solid && S.obj[ay][ax] != O_TOWER && S.obj[ay][ax] != O_BUSH && S.obj[ay][ax] != O_BUSHE)) { r->t = 0; sfxAt(SFX_ARROWHIT, r->x, r->y, 0.6f, 1); burst(r->x, r->y, 0x8a5a2b, 2, 1); fxImpact(r->kind, r->x - r->vx * 0.02f, r->y - r->vy * 0.02f); continue; }
        float hr = r->kind == PJ_FIRE ? 0.6f : 0.45f;
        if (r->enemy) {
            if (r->owner == 255) { if (playerDeadT <= 0 && hypotf(S.px - r->x, S.py - 0.3f - r->y) < hr) r->t = 0; continue; }   /* visual copy on clients */
            if (playerDeadT <= 0 && hypotf(S.px - r->x, S.py - 0.3f - r->y) < hr) { netDamage(myId, r->dmg, r->x - r->vx, r->y - r->vy, projEff(r->kind)); fxImpact(r->kind, r->x, r->y); r->t = 0; continue; }
            if (netMode == NM_HOST) { int hit = 0; for (int p = 1; p < MAXP; p++) if (NP[p].active && NP[p].hp > 0 && hypotf(NP[p].x - r->x, NP[p].y - 0.3f - r->y) < hr) { netDamage(p, r->dmg, r->x - r->vx, r->y - r->vy, projEff(r->kind)); hit = 1; break; } if (hit) { r->t = 0; continue; } }
            for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type && (MI[S.mob[i].type].kind == K_ALLY || MI[S.mob[i].type].kind == K_VILLAGER) && hypotf(S.mob[i].x - r->x, S.mob[i].y - 0.3f - r->y) < 0.5f) { hurtMob(&S.mob[i], r->dmg, r->vx, r->vy); r->t = 0; break; }
        } else {
            int hitM = 0;
            for (int i = 0; i < MAXMOB; i++) {
                Mob *m = &S.mob[i]; if (!m->type || MI[m->type].kind == K_ALLY || MI[m->type].kind == K_VILLAGER || MI[m->type].kind == K_TRADER) continue;
                if (hypotf(m->x - r->x, m->y - 0.3f * MI[m->type].scale - r->y) < 0.5f * MI[m->type].scale) {
                    sfxAt(SFX_ARROWHIT, r->x, r->y, 0.6f, 1.2f);
                    if (netMode != NM_CLIENT) { netKiller = r->owner; if (r->kind == PJ_FIREARROW) m->burn = 4; if (r->kind == PJ_POISON) { m->burn = 3; m->slow = 2; } if (r->kind == PJ_FIRE) m->burn = 5; if (r->kind == PJ_ICE) m->slow = 3; hurtMob(m, r->dmg, r->vx, r->vy); netKiller = 0; }
                    fxImpact(r->kind, r->x, r->y); r->t = 0; hitM = 1; break; }
            }
            /* PvP arrows (host decides) */
            if (!hitM && S.pvp && netMode != NM_CLIENT && r->dmg > 0) {
                if (r->owner != myId && playerDeadT <= 0 && hypotf(S.px - r->x, S.py - 0.3f - r->y) < 0.45f) { netAttacker = r->owner; netDamage(myId, r->dmg * 0.6f, r->x - r->vx, r->y - r->vy, 0); netAttacker = 255; r->t = 0; continue; }
                if (netMode == NM_HOST) for (int p = 1; p < MAXP; p++) if (p != r->owner && NP[p].active && NP[p].hp > 0 && hypotf(NP[p].x - r->x, NP[p].y - 0.3f - r->y) < 0.45f) { netAttacker = r->owner; netDamage(p, r->dmg * 0.6f, r->x - r->vx, r->y - r->vy, 0); netAttacker = 255; r->t = 0; break; }
            }
        }
    }

}

static void updateMobs(float dt) {
    float light = lightLevel();
    v9HostTick(dt);
    updateFields(dt);
    for (int i = 0; i < MAXMOB; i++) {
        Mob *m = &S.mob[i]; if (!m->type) continue;
        const MobInfo *I = &MI[m->type];
        float npx = S.px, npy = S.py; int npid = netMode == NM_HOST ? nearestPlayer(m->x, m->y, &npx, &npy) : (playerDeadT > 0 ? -1 : myId);
        if (npid >= 0 && layerOf(npy) != layerOf(m->y) && m->type != M_DOG) { npid = -1; npx = m->x + 999; }
        float dx = npx - m->x, dy = npy - m->y, dist = sqrtf(dx * dx + dy * dy) + 0.0001f;
        float ml = m->y >= CAVE0 ? 0.0f : light;
        if (dist > 60 && I->kind != K_ALLY && !isBoss(m->type) && !(m->flags & (MF_PET | MF_FARM))) { m->type = 0; continue; }
        if (m->type == M_TRADER) { m->atk -= dt; if (m->atk <= 0) { burst(m->x, m->y - 0.5f, 0xb050d0, 16, 3); m->type = 0; setMsgC("Kupiec odszedł.", 0xc0a0e0); continue; } }
        if (I->kind == K_PASSIVE && m->tame && (m->atk -= dt) <= 0) m->tame = 0;     /* sheep wool regrows */
        if (m->hurt > 0) m->hurt -= dt;
        if (m->cd > 0) m->cd -= dt;
        if (m->slow > 0) m->slow -= dt;
        if (m->burn > 0) {
            m->burn -= dt; m->hp -= 5 * dt;
            if (rnd() % 3 == 0) burst(m->x + frand() * 0.6f - 0.3f, m->y - 0.5f * I->scale, frand() < 0.5f ? 0xff7020 : 0xffd040, 1, 1.5f);
            if (m->hp <= 0) { netKiller = NK_WORLD; killMob(m); netKiller = 0; continue; }
        }
        if (v9MobTick(m, dt, npid, npx, npy, dist) || !m->type) continue;
        miniTick(m, dt, npid, npx, npy, dist);
        if (m->atk > 0 && I->kind == K_NEUTRAL) m->atk -= dt;
        if (m->atk > 0 && I->kind == K_PASSIVE && !m->tame) m->atk -= dt;
        moveBox(&m->x, &m->y, m->vx * dt, m->vy * dt, 0.3f, 1);
        float damp = powf(0.002f, dt); m->vx *= damp; m->vy *= damp;
        float sp = I->speed, mx = 0, my = 0;
        int zx = (int)m->x, zy = (int)m->y;
        /* spikes hurt anything hostile */
        if ((I->kind == K_HOSTILE || I->kind == K_NEUTRAL) && inW(zx, zy) && S.obj[zy][zx] == O_SPIKES) {
            sp *= 0.35f; m->hp -= 12 * dt; if (m->hurt <= 0) m->hurt = 0.05f;
            if (frand() < dt * 3 && --S.ohp[zy][zx] <= 0) { S.obj[zy][zx] = O_NONE; burst(zx + 0.5f, zy + 0.5f, 0x8c8c8c, 8, 2); }
            if (m->hp <= 0) { netKiller = NK_WORLD; killMob(m); netKiller = 0; continue; }
        }
        /* undead burn in daylight */
        if (I->undead && ml > 0.8f) {
            m->hp -= 6 * dt;
            if (rnd() % 5 == 0) burst(m->x, m->y - 0.5f, 0xf08020, 1, 1.5f);
            if (m->hp <= 0) { burst(m->x, m->y, 0x555555, 10, 2); m->type = 0; continue; }
        }
        /* ambient monster sounds */
        if (I->kind == K_HOSTILE && frand() < dt * 0.08f) {
            if (m->type == M_SPIDER) sfxAt(SFX_HISS, m->x, m->y, 0.5f, 1);
            else if (m->type == M_SKELETON) sfxAt(SFX_RATTLE, m->x, m->y, 0.6f, 1);
            else if (m->type == M_BOSS) sfxAt(SFX_ROAR, m->x, m->y, 0.8f, 1);
            else if (m->type == M_SLIME) sfxAt(SFX_SLIME, m->x, m->y, 0.6f, 1);
            else if (m->type == M_SCORPION) sfxAt(SFX_RATTLE, m->x, m->y, 0.5f, 1.5f);
            else sfxAt(SFX_GROAN, m->x, m->y, 0.7f, m->type == M_BRUTE ? 0.65f : m->type == M_RUNNER ? 1.35f : 0.9f + (rand() % 30) / 100.f);
        }
        /* pick a target */
        float tx = 0, ty = 0, td = 1e9f; Mob *tm = 0; int tPlayer = 0;
        if (I->kind == K_NEUTRAL && m->atk > 0 && frand() < dt * 0.25f) sfxAt(SFX_GROWL, m->x, m->y, 0.7f, m->type == M_BEAR || m->type == M_CROC ? 0.7f : 1.15f);
        if (m->type == M_FROG && frand() < dt * 0.15f) sfxAt(SFX_FROG, m->x, m->y, 0.5f, 0.9f + frand() * 0.3f);
        int aggressive = (npid < 0 || S.creative) ? 0 : I->kind == K_HOSTILE || (I->kind == K_NEUTRAL && (m->atk > 0 || dist < ((m->type == M_WOLF || m->type == M_PANTHER) && isNight() ? 6 : m->type == M_CROC ? 2.8f : 3.5f)));
        /* 6.4.3: hostiles only notice you up close (further at night); once they have seen you they follow until you get far away */
        if (aggressive && I->kind == K_HOSTILE && !isBoss(m->type)) {
            float sight = (isNight() || layerOf(m->y) == 1 ? 11 : 8);
            if (dist < sight || m->hurt > 0) m->flags |= 128; else if (dist > 20) m->flags &= ~128;
            if (!(m->flags & 128) && !isMini(m->type) && !(m->flags & MF_RAID)) aggressive = 0;
        }
        if (aggressive && (mode == MODE_PLAY || netMode == NM_HOST) && sleepFade <= 0) { tx = npx; ty = npy; td = dist; tPlayer = 1; }
        if (I->kind == K_HOSTILE || I->kind == K_ALLY) {
            float range = I->kind == K_ALLY ? 9 : 12;
            for (int j = 0; j < MAXMOB; j++) {
                Mob *o = &S.mob[j]; if (!o->type || o == m || !isHostileTo(m->type, o->type)) continue;
                float d = hypotf(o->x - m->x, o->y - m->y);
                if (I->kind == K_ALLY && hypotf(o->x - (m->type == M_GOLEM ? m->hx : S.px), o->y - (m->type == M_GOLEM ? m->hy : S.py)) > range) continue;
                if (d < td && d < range) { td = d; tx = o->x; ty = o->y; tm = o; tPlayer = 0; }
            }
        }
        int hasTarget = td < 1e8f && td < (isBoss(m->type) ? 60 : 24);
        if (I->kind == K_VILLAGER) {
            Mob *th = 0; float tdd = 7;
            for (int j = 0; j < MAXMOB; j++) { Mob *o = &S.mob[j]; if (o->type && MI[o->type].kind == K_HOSTILE) { float d = hypotf(o->x - m->x, o->y - m->y); if (d < tdd) { tdd = d; th = o; } } }
            if (th) { sp = 2.6f; float l = tdd + 0.001f; mx = (m->x - th->x) / l; my = (m->y - th->y) / l; if (frand() < dt * 0.5f) popup(m->x, m->y - 1.2f, "Pomocy!", 0xffa0a0); }
            else {
                m->wt -= dt;
                float range = isNight() ? 4 : 9;
                if (m->wt <= 0) { m->wt = 1.5f + frand() * 3; float a = frand() * 6.283f; m->wx = frand() < 0.4f ? 0 : cosf(a) * 0.6f; m->wy = m->wx ? sinf(a) * 0.6f : 0;
                    if (hypotf(m->x - m->hx, m->y - m->hy) > range) { float l = hypotf(m->hx - m->x, m->hy - m->y) + 0.01f; m->wx = (m->hx - m->x) / l * 0.8f; m->wy = (m->hy - m->y) / l * 0.8f; }
                    if (dist < 2.5f) m->wx = m->wy = 0; }
                mx = m->wx; my = m->wy;
            }
        } else if (I->kind == K_TRADER) {
            m->wt -= dt;
            if (m->wt <= 0) { m->wt = 1.5f + frand() * 3; float a = frand() * 6.283f; m->wx = cosf(a) * 0.6f; m->wy = sinf(a) * 0.6f; if (hypotf(m->x - m->hx, m->y - m->hy) > 4) { m->wx = (m->hx - m->x) * 0.2f; m->wy = (m->hy - m->y) * 0.2f; } if (dist < 3) { m->wx = m->wy = 0; } }
            mx = m->wx; my = m->wy;
        } else if (I->kind == K_PASSIVE) {
            if (v9PassiveMove(m, dt, &mx, &my, &sp)) {}
            else if (m->scared > 0) { m->scared -= dt; sp = m->type == M_RABBIT || m->type == M_DEER ? 5.0f : 3.4f; mx = -dx / dist; my = -dy / dist; }
            else {
                if ((m->type == M_RABBIT || m->type == M_DEER) && dist < 4) m->scared = 2;
                m->wt -= dt;
                if (m->wt <= 0) { m->wt = 1 + frand() * 3; if (frand() < 0.4f) { m->wx = 0; m->wy = 0; } else { float a = frand() * 6.283f; m->wx = cosf(a); m->wy = sinf(a); } }
                mx = m->wx; my = m->wy;
            }
        } else if (hasTarget) {
            float ddx = tx - m->x, ddy = ty - m->y, l = hypotf(ddx, ddy) + 0.0001f;
            float fdx, fdy; int flow = tPlayer && m->type != M_DRAGON && l > 1.2f && flowDir(npid, m, &fdx, &fdy);
            if (m->type == M_SKELETON) {
                if (l > 6) { mx = flow ? fdx : ddx / l; my = flow ? fdy : ddy / l; } else if (l < 4) { mx = -ddx / l; my = -ddy / l; }
                if (m->cd <= 0 && l < 9) { m->cd = 1.9f; sfxAt(SFX_BOW, m->x, m->y, 0.5f, 1.1f); shootArrow(m->x, m->y - 0.4f, tx, ty - 0.3f, 9, MI[M_SKELETON].dmg * DIFF_DMG[S.diff], 1); }
            } else if (flow) { mx = fdx; my = fdy; }
            else { mx = ddx / l; my = ddy / l; }
            if (m->wt > 0 && !isBoss(m->type) && !flow) { m->wt -= dt; mx = m->wx; my = m->wy; }
            if (m->type == M_BAT) { mx += sinf(gtime * 7 + i) * 0.8f; my += cosf(gtime * 5 + i * 3) * 0.8f; }
            float reach = 0.8f * I->scale + (tm && MI[tm->type].scale > 1 ? 0.6f : 0) + (isBoss(m->type) ? 0.7f : 0);
            if (m->type != M_SKELETON && m->type != M_DRAGON && l < reach && m->cd <= 0) {
                m->cd = isBoss(m->type) ? 1.2f : 1.0f;
                float dmg = I->dmg * (1 + (I->kind == K_HOSTILE ? (S.day < 14 ? S.day : 14) * 0.04f : 0)) * v11EliteDmg(m);
                if (tPlayer) {
                    int eff = (m->type == M_SCORPION || m->type == M_SPIDER || m->type == M_CAVESPIDER || m->type == M_SPIDERQ) ? 1 : (m->type == M_ICEZOMBIE || m->type == M_ICEGOLEM) ? 2 : 0;
                    eff |= v11EliteEff(m);
                    if (npid == myId) setDmgSrc(MI[m->type].name);
                    netDamage(npid, dmg * (I->kind == K_ALLY ? 0 : DIFF_DMG[S.diff]), m->x, m->y, eff);
                    armorReact(m, npid, dmg);
                }
                else if (tm) hurtMob(tm, dmg, tm->x - m->x, tm->y - m->y);
                mx = my = 0;
            }
        } else if (I->kind == K_ALLY) {
            float hx = m->type == M_GOLEM ? m->hx : S.px, hy = m->type == M_GOLEM ? m->hy : S.py;
            if (m->type == M_DOG && netMode == NM_HOST) { hx = npx; hy = npy; }
            float ddx = hx - m->x, ddy = hy - m->y, l = hypotf(ddx, ddy) + 0.0001f;
            if (l > (m->type == M_DOG ? 2.5f : 4)) { mx = ddx / l; my = ddy / l; if (m->type == M_DOG && l > 8) sp *= 1.4f; }
            if (m->type == M_DOG && l > 30 && !(m->flags & MF_SIT)) { m->x = S.px + 1; m->y = S.py; }
            if (m->type == M_DOG && (m->flags & MF_SIT)) mx = my = 0;
        } else if (m->flags & MF_RAID) {   /* raiders march on their target (hx,hy: village centre or the base) */
            float ddx = m->hx - m->x, ddy = m->hy - m->y, l = hypotf(ddx, ddy) + 0.001f;
            if (l > 2) { mx = ddx / l; my = ddy / l; }
        } else {
            /* idle wander */
            m->wt -= dt;
            if (m->wt <= 0) { m->wt = 1 + frand() * 3; if (frand() < 0.5f) { m->wx = 0; m->wy = 0; } else { float a = frand() * 6.283f; m->wx = cosf(a); m->wy = sinf(a); } }
            mx = m->wx * 0.5f; my = m->wy * 0.5f;
        }
        int bossMoved = 0;
        if (isBoss(m->type)) bossMoved = bossTick(m, dt, npid, npx, npy, dist, &mx, &my, &sp);
        sp *= v11EliteTick(m, dt, hasTarget, tx, ty);
        if (m->slow > 0) sp *= 0.5f;
        if (bossMoved || !m->type) continue;
        float ox = m->x, oy = m->y;
        float r = I->scale > 1 ? 0.45f : 0.3f;
        moveBox(&m->x, &m->y, mx * sp * dt, my * sp * dt, r, 1);
        if (mx) m->face = mx < 0;
        float moved = fabsf(m->x - ox) + fabsf(m->y - oy);
        if (moved > 0.001f) m->anim += moved * 3;
        if ((mx || my) && moved < sp * dt * 0.3f) {
            m->stuck += dt;
            int bx = (int)floorf(m->x + mx * 0.7f), by = (int)floorf(m->y + my * 0.7f);
            int breaker = I->kind == K_HOSTILE || m->type == M_BEAR;
            if (breaker && hasTarget && inW(bx, by) && OB[S.obj[by][bx]].wall) {
                if (m->cd <= 0) {
                    m->cd = 0.8f;
                    int wd = m->type == M_BRUTE ? 30 : isBoss(m->type) ? 50 : 6;
                    S.ohp[by][bx] -= wd;
                    sfxAt(S.obj[by][bx] == O_WALLS || S.obj[by][bx] == O_TOWER ? SFX_MINE : SFX_CHOP, bx + 0.5f, by + 0.5f, 0.6f, pv());
                    burst(bx + 0.5f, by + 0.5f, S.obj[by][bx] == O_WALLS ? 0x888888 : 0x8a5a2b, 3, 2);
                    if (S.ohp[by][bx] <= 0) { S.obj[by][bx] = O_NONE; burst(bx + 0.5f, by + 0.5f, 0x8a5a2b, 10, 3); }
                }
            } else if (m->stuck > 0.5f && m->wt <= 0 && !isBoss(m->type)) {
                float side = (rnd() & 1) ? 1 : -1;
                m->wx = -my * side; m->wy = mx * side; m->wt = 0.7f; m->stuck = 0;
                if (I->kind == K_PASSIVE) m->wt = 0;
            }
        } else m->stuck = 0;
    }

    /* tower + arrows */
    towerT -= dt;
    if (towerT <= 0) {
        towerT = 0.9f;
        int ptx = (int)S.px, pty = (int)S.py;
        for (int ty = pty - 24; ty <= pty + 24; ty++) for (int tx = ptx - 32; tx <= ptx + 32; tx++) if (inW(tx, ty) && S.obj[ty][tx] == O_TOWER) {
            Mob *best = 0; float bd = 7.5f;
            for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type && MI[S.mob[i].type].kind == K_HOSTILE) {
                float d = hypotf(S.mob[i].x - tx - 0.5f, S.mob[i].y - ty - 0.5f); if (d < bd) { bd = d; best = &S.mob[i]; }
            }
            if (best) { sfxAt(SFX_BOW, tx + 0.5f, ty + 0.5f, 0.4f, 1.25f); shootArrow(tx + 0.5f, ty + 0.1f, best->x, best->y - 0.3f, 14, 10, 0); arrows[lastArrow].owner = NK_WORLD; arrows[lastArrow].t = 1.0f; }
        }
    }
    updateArrows(dt);
    /* spawning (around a random player in multiplayer) */
    float savePx = S.px, savePy = S.py;
    if (netMode == NM_HOST) { int cand[MAXP], nc = 0; for (int i = 0; i < MAXP; i++) if ((i == 0 && !dedicated) || (i > 0 && NP[i].active)) cand[nc++] = i;
        if (!nc) { villageKeeper(dt); raidTick(dt); v11Tick(dt); return; }
        int pk = cand[rnd() % nc]; if (pk != 0) { S.px = NP[pk].x; S.py = NP[pk].y; } }
    int mobsOn = netMode == NM_NONE || netCfg.mobs;
    S.spawnT -= dt; S.animalT -= dt; S.traderT -= dt;
    int hostCap = (int)((4 + S.day * 2) * DIFF_CAP[S.diff]); if (hostCap > 34) hostCap = 34;
    int caveP = S.py >= CAVE0;
    if (!mobsOn) S.spawnT = 5;
    if (S.spawnT <= 0 && caveP) {
        S.spawnT = 3.0f; float x, y;
        if (countKind(K_HOSTILE) < hostCap * 7 / 10 + 3 && findSpawn(23, 30, 0, &x, &y)) {
            float r = frand(); int t = r < 0.33f ? M_CAVESPIDER : r < 0.58f ? M_MINER : r < 0.78f ? M_BAT : r < 0.9f ? M_ZOMBIE : M_SLIME;
            t = abyssSpawnType(x, y, t);
            for (int k = 0; k < S.nst; k++) if (S.st[k].type == SR_NEST && hypotf(S.st[k].x - x, S.st[k].y - y) < 25 && frand() < 0.7f) t = M_CAVESPIDER;
            v11MaybeElite(spawnMob(t, x, y));
        }
    }
    if (S.spawnT <= 0) {
        S.spawnT = isNight() ? 2.6f : 6.0f;
        float x, y;
        if (countKind(K_HOSTILE) < (isNight() ? hostCap : hostCap / 3 + 2) && findSpawn(25, 33, 0, &x, &y)) {
            int g = S.ground[(int)y][(int)x], t = 0; float r = frand();
            if (g == G_MYCEL) t = 0;                                   /* mushroom groves are safe */
            else if (!isNight()) { if (g == G_DESERT && r < 0.5f) t = M_SCORPION; else if (g == G_SWAMP && r < 0.6f) t = M_SLIME; }
            else if (g == G_DESERT) t = r < 0.35f ? M_MUMMY : r < 0.6f ? M_SKELETON : r < 0.8f ? M_SCORPION : M_ZOMBIE;
            else if (g == G_SNOW) t = r < 0.55f ? M_ICEZOMBIE : r < 0.75f ? M_SKELETON : M_ZOMBIE;
            else if (g == G_SWAMP) t = r < 0.45f ? M_SLIME : r < 0.75f ? M_ZOMBIE : M_SPIDER;
            else {
                t = M_ZOMBIE;
                if (S.day >= 5 && r < 0.10f) t = M_BRUTE;
                else if (S.day >= 3 && r < 0.30f) t = M_RUNNER;
                else if (S.day >= 2 && r < 0.45f) t = M_SKELETON;
                else if (S.day >= 2 && r < ((g == G_FOREST || g == G_JUNGLE) ? 0.75f : 0.55f)) t = M_SPIDER;
            }
            if (t) v11MaybeElite(spawnMob(t, x, y));
        }
    }
    if (S.animalT <= 0 && !caveP) {
        S.animalT = 3.5f; float x, y;
        if (countKind(K_PASSIVE) + countKind(K_NEUTRAL) < 46 && findSpawn(20, 34, 0, &x, &y)) {
            int g = S.ground[(int)y][(int)x], t = 0; float r = frand();
            switch (g) {
            case G_GRASS: t = r < 0.26f ? M_PIG : r < 0.48f ? M_COW : r < 0.7f ? M_SHEEP : r < 0.88f ? M_CHICKEN : M_HORSE; break;
            case G_FOREST: t = r < 0.3f ? M_PIG : r < 0.6f ? M_RABBIT : r < 0.8f ? M_WOLF : M_DEER; break;
            case G_SNOW: t = r < 0.3f ? M_RABBIT : r < 0.5f ? M_DEER : r < 0.7f ? M_WOLF : r < 0.82f ? M_BEAR : M_PENGUIN; break;
            case G_SAND: t = S.ground[(int)y][(int)x] == G_SAND && r < 0.3f ? M_PENGUIN : 0; break;
            case G_DESERT: t = r < 0.5f ? M_CAMEL : r < 0.8f ? M_RABBIT : 0; break;
            case G_SWAMP: t = r < 0.65f ? M_FROG : M_CROC; break;
            case G_JUNGLE: t = r < 0.5f ? M_PARROT : r < 0.75f ? M_PIG : M_PANTHER; break;
            case G_SAVANNA: t = r < 0.3f ? M_COW : r < 0.5f ? M_CAMEL : r < 0.65f ? M_RABBIT : r < 0.75f ? M_CHICKEN : M_HORSE; break;
            case G_STONE: t = r < 0.25f ? M_BEAR : r < 0.5f ? M_DEER : 0; break;
            case G_MYCEL: t = r < 0.5f ? M_RABBIT : 0; break;
            }
            if (t == M_PENGUIN && S.ground[(int)y][(int)x] == G_SAND) { /* penguins only on cold beaches */
                int cold = 0; for (int j = -6; j <= 6 && !cold; j++) for (int i = -6; i <= 6; i++) if (inW((int)x + i, (int)y + j) && S.ground[(int)y + j][(int)x + i] == G_SNOW) { cold = 1; break; }
                if (!cold) t = 0;
            }
            if (t) { spawnMob(t, x, y); if (MI[t].kind == K_PASSIVE && boxFree(x + 1, y, 0.3f, 1)) spawnMob(t, x + 1, y); }
        }
    }
    /* wandering trader */
    if (S.traderT <= 0) {
        S.traderT = 160 + frand() * 160;   /* 6.2: comes more often */ float x, y;
        if (!isNight() && !caveP && !countMob(M_TRADER) && findSpawn(7, 12, 0, &x, &y)) {
            Mob *t = spawnMob(M_TRADER, x, y);
            if (t) { t->atk = 260; t->seed = (uint8_t)(rnd() & 255); setMsgC("Wędrowny kupiec przybył! (PPM na niego, aby handlować)", 0xd0a0ff); sfx_play(SFX_TRADER, 0.9f, 1); }
        }
    }
    S.px = savePx; S.py = savePy;
    villageKeeper(dt);
    raidTick(dt); v11Tick(dt);
}
