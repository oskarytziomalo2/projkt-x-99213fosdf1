/* ================= v9 (5.3): dungeons, pets & breeding, fruit, fishing 2.0, cooking 2.0, weather, sea ================= */
static void touchTile(int x, int y) { if (inW(x, y)) shadowO[y][x] = 255; }   /* force a tile resend in multiplayer */
static int isFishItem(int it) { return it == I_FISH || it == I_SALMON || it == I_GOLDFISH || it == I_PUFFER || it == I_LEGENDFISH || it == I_COOKFISH; }
static int dgW(void) { return DGN * DRS + 1; }
static void dgOrigin(int k, int *ox, int *oy) { *ox = S.st[k].x - dgW() / 2; *oy = S.st[k].y - dgW() / 2; }
static int inDungeon(int k, float x, float y) { int ox, oy; dgOrigin(k, &ox, &oy); return x >= ox && y >= oy && x < ox + dgW() && y < oy + dgW(); }
static int spikeActive(int x, int y) { return ((int)(gtime * 0.8f + x * 0.37f + y * 0.21f)) % 3 == 0; }

/* players known to this machine (host / singleplayer) */
static int v9Players(float *xs, float *ys, int *ids) {
    int n = 0;
    if (!dedicated && playerDeadT <= 0) { xs[n] = S.px; ys[n] = S.py; ids[n] = myId; n++; }
    if (netMode == NM_HOST) for (int i = 1; i < MAXP; i++) if (NP[i].active && NP[i].hp > 0) { xs[n] = NP[i].x; ys[n] = NP[i].y; ids[n] = i; n++; }
    return n;
}
static void tellPlayer(int pid, const char *t, uint32_t c) {
    if (pid == myId) setMsgC(t, c);
    else if (netMode == NM_HOST) broadcastChat(t, c);
}

/* ---------------- pets & breeding ---------------- */
static int breedFood(int type, int item) {
    switch (type) {
    case M_PIG: return item == I_CARROT || item == I_POTATO || item == I_APPLE;
    case M_COW: case M_SHEEP: case M_CAMEL: return item == I_WHEAT;
    case M_HORSE: return item == I_WHEAT || item == I_APPLE;
    case M_CHICKEN: return item == I_SEEDS || item == I_WHEAT;
    case M_RABBIT: return item == I_CARROT;
    case M_CAT: return isFishItem(item);
    }
    return 0;
}
static int v9CanFeed(Mob *m, int item) {
    if (MI[m->type].kind != K_PASSIVE) return 0;
    if (m->type == M_CAT && !(m->flags & MF_PET)) return isFishItem(item);
    if (m->type == M_PARROT && !(m->flags & MF_PET)) return item == I_SEEDS;
    if (m->flags & MF_BABY) return breedFood(m->type, item);
    return breedFood(m->type, item) && m->t2 <= 0 && !(m->flags & MF_LOVE);
}
static void hearts(float x, float y) { burst(x, y - 0.6f, 0xff6080, 8, 1.5f); popup(x, y - 1.1f, "<3", 0xff6080); }
static void v9Feed(Mob *m, int item, int pid) {
    if (m->type == M_DOG && item == 0) { m->flags ^= MF_SIT; popup(m->x, m->y - 1.1f, m->flags & MF_SIT ? "Siad!" : "Chodź!", 0xffffff); return; }
    if (!m->type || MI[m->type].kind != K_PASSIVE) return;
    if (item == 0) {   /* sit / stand toggle */
        if ((m->flags & MF_PET) && m->pad1 == pid + 1) { m->flags ^= MF_SIT; popup(m->x, m->y - 1.1f, m->flags & MF_SIT ? "Siad!" : "Chodź!", 0xffffff); }
        return;
    }
    if ((m->type == M_CAT && !(m->flags & MF_PET) && isFishItem(item)) || (m->type == M_PARROT && !(m->flags & MF_PET) && item == I_SEEDS)) {
        if (frand() < 0.4f) {
            m->flags |= MF_PET | MF_FARM; m->pad1 = (uint8_t)(pid + 1); m->flags &= ~MF_SIT; hearts(m->x, m->y);
            sfxAt(SFX_TAME, m->x, m->y, 0.8f, m->type == M_CAT ? 1.3f : 1.6f);
            if (pid == myId) S.stat[ST_TAMED]++;
            char b[96]; snprintf(b, sizeof b, m->type == M_CAT ? "Oswojono kota! Będzie za tobą chodził (PPM pustą ręką - siad)." : "Oswojono papugę! Ostrzeże cię przed potworami.");
            tellPlayer(pid, b, 0x90ff90);
        } else burst(m->x, m->y - 0.5f, 0x808080, 6, 1.5f);
        return;
    }
    if (!breedFood(m->type, item)) return;
    if (m->flags & MF_BABY) { m->t2 -= 60; burst(m->x, m->y - 0.4f, 0x90ff90, 6, 1.5f); return; }
    if (m->t2 > 0 || (m->flags & MF_LOVE)) return;
    m->flags |= MF_LOVE | MF_FARM; m->t1 = 30; m->pad2 = (uint8_t)(pid + 1); hearts(m->x, m->y);
    sfxAt(SFX_EAT, m->x, m->y, 0.6f, 1.2f);
}
static void ownerPos(Mob *m, int *ok, float *x, float *y) {
    int o = m->pad1 - 1; *ok = 0;
    if (o < 0) return;
    if (o == myId && !dedicated && playerDeadT <= 0) { *x = S.px; *y = S.py; *ok = 1; return; }
    if (netMode == NM_HOST && o < MAXP && NP[o].active) { *x = NP[o].x; *y = NP[o].y; *ok = 1; }
}
static int v9PassiveMove(Mob *m, float dt, float *mx, float *my, float *sp) {
    if (m->flags & MF_PET) {
        int ok; float ox = 0, oy = 0; ownerPos(m, &ok, &ox, &oy);
        if (!ok || (m->flags & MF_SIT)) { *mx = *my = 0; return 1; }
        float dx = ox - m->x, dy = oy - m->y, l = hypotf(dx, dy) + 0.001f;
        if (l > 25 || layerOf(oy) != layerOf(m->y)) { m->x = ox + (frand() < 0.5f ? -1 : 1); m->y = oy + 0.5f; *mx = *my = 0; return 1; }
        if (l > 2.2f) { *mx = dx / l; *my = dy / l; *sp = l > 7 ? 5.0f : 3.0f; } else { *mx = *my = 0; }
        if (m->type == M_PARROT) { *mx += sinf(gtime * 3 + m->seed) * 0.3f; }
        return 1;
    }
    if (m->flags & MF_LOVE) {
        Mob *best = 0; float bd = 8;
        for (int j = 0; j < MAXMOB; j++) { Mob *o = &S.mob[j]; if (o == m || o->type != m->type || !(o->flags & MF_LOVE)) continue; float d = hypotf(o->x - m->x, o->y - m->y); if (d < bd) { bd = d; best = o; } }
        if (best) { if (bd > 0.9f) { *mx = (best->x - m->x) / bd; *my = (best->y - m->y) / bd; *sp = 2.4f; } else *mx = *my = 0; return 1; }
        return 0;
    }
    if (m->flags & MF_BABY) {
        Mob *best = 0; float bd = 9;
        for (int j = 0; j < MAXMOB; j++) { Mob *o = &S.mob[j]; if (o == m || o->type != m->type || (o->flags & MF_BABY)) continue; float d = hypotf(o->x - m->x, o->y - m->y); if (d < bd) { bd = d; best = o; } }
        if (best && bd > 2.2f) { *mx = (best->x - m->x) / bd; *my = (best->y - m->y) / bd; *sp = 2.6f; return 1; }
    }
    return 0;
}

/* ---------------- mob tick hook (host) ---------------- */
static int v9MobTick(Mob *m, float dt, int npid, float npx, float npy, float dist) {
    (void)npid;
    if (MI[m->type].kind == K_PASSIVE) {
        if (m->flags & MF_BABY) { m->t2 -= dt; if (m->t2 <= 0) { m->flags &= ~MF_BABY; m->t2 = 0; } }
        else if (m->t2 > 0) m->t2 -= dt;
        if (m->flags & MF_LOVE) {
            m->t1 -= dt;
            if (frand() < dt * 2) burst(m->x, m->y - 0.7f, 0xff6080, 1, 1);
            if (m->t1 <= 0) m->flags &= ~MF_LOVE;
            else for (int j = 0; j < MAXMOB; j++) {
                Mob *o = &S.mob[j]; if (o == m || o->type != m->type || !(o->flags & MF_LOVE) || hypotf(o->x - m->x, o->y - m->y) > 1.3f) continue;
                m->flags &= ~MF_LOVE; o->flags &= ~MF_LOVE; m->t2 = o->t2 = 150;
                if (countKind(K_PASSIVE) > 90) { popup(m->x, m->y - 1, "Za dużo zwierząt!", 0xffa0a0); break; }
                Mob *b = spawnMob(m->type, (m->x + o->x) / 2, (m->y + o->y) / 2);
                if (b) {
                    b->flags |= MF_BABY | MF_FARM; b->t2 = 240; b->hp = mobMaxHp(b->type) * 0.5f;
                    if ((m->flags & MF_PET) && m->type == M_CAT) { b->flags |= MF_PET; b->pad1 = m->pad1; }
                    if (m->type == M_HORSE) b->tame = 1;
                    burst(b->x, b->y - 0.5f, 0xff6080, 16, 2.5f); sfxAt(SFX_TAME, b->x, b->y, 0.7f, 1.5f);
                    int feeder = m->pad2 ? m->pad2 - 1 : 0;
                    if (feeder == myId || netMode != NM_HOST) gainXP(5, b->x, b->y); else netGiveXP(feeder, 5, 0);
                }
                break;
            }
        }
        if ((m->flags & MF_PET) && m->type == M_CAT) {
            m->scared += dt;
            if (m->scared > 150 + (m->seed % 60)) {
                m->scared = 0; int ok; float ox, oy; ownerPos(m, &ok, &ox, &oy);
                if (ok && hypotf(ox - m->x, oy - m->y) < 6) {
                    int it = frand() < 0.5f ? I_FISH : frand() < 0.5f ? I_STRING : frand() < 0.7f ? I_FEATHER : I_GOLD;
                    netGive(m->pad1 - 1, it, 1, m->x, m->y - 0.3f); popup(m->x, m->y - 1.1f, "Prezent!", 0xffe080);
                }
            }
        }
        if ((m->flags & MF_PET) && m->type == M_PARROT) {
            m->scared -= dt;
            if (m->scared <= 0) {
                m->scared = 4;
                for (int j = 0; j < MAXMOB; j++) { Mob *o = &S.mob[j]; if (o->type && MI[o->type].kind == K_HOSTILE && hypotf(o->x - m->x, o->y - m->y) < 9) { popup(m->x, m->y - 1.4f, "Uwaga! Potwór!", 0xffa060); sfxAt(SFX_FROG, m->x, m->y, 0.5f, 2.2f); break; } }
            }
        }
        return 0;
    }
    if (m->type == M_WARDEN) {
        m->t1 -= dt; m->t2 -= dt;
        if (m->t1 <= 0 && dist < 12) {
            m->t1 = m->hp < mobMaxHp(M_WARDEN) / 2 ? 2.2f : 3.2f;
            float a0 = atan2f(npy - m->y, npx - m->x);
            for (int k = -2; k <= 2; k++) { float a = a0 + k * 0.22f; enemyShot(m->x, m->y - 0.9f, m->x + cosf(a) * 10, m->y - 0.9f + sinf(a) * 10, 9, 11, PJ_ARROW); }
            sfxAt(SFX_BOW, m->x, m->y, 0.7f, 0.7f);
        }
        if (m->t2 <= 0 && dist < 14) { m->t2 = 14; for (int k = 0; k < 2; k++) { Mob *s = spawnMob(frand() < 0.5f ? M_SKELETON : M_ZOMBIE, m->x + (k ? 1.5f : -1.5f), m->y + 1); if (s) burst(s->x, s->y, 0x8a8a8a, 10, 2); } sfxAt(SFX_ROAR, m->x, m->y, 0.7f, 1.3f); }
    }
    if (m->type == M_PIRATE) {
        m->t1 -= dt;
        if (m->t1 <= 0 && dist < 10 && dist > 2.2f) { m->t1 = 2.2f + frand(); enemyShot(m->x, m->y - 0.5f, npx, npy - 0.3f, 13, 9, PJ_ARROW); sfxAt(SFX_THUNDER, m->x, m->y, 0.25f, 2.6f); burst(m->x + (npx > m->x ? 0.5f : -0.5f), m->y - 0.5f, 0xd0d0d0, 4, 1); }
    }
    return 0;
}

/* ---------------- dungeons, pirates, tornado, meteor (host) ---------------- */
static float v9KeepT, v9TrapT, tornDestroyT, shipCd[MAXSTRUCT];
static int protectedObj(int o) { return o == O_BED || isStorage(o) || o == O_GRAVE || o == O_ALTAR || OB[o].wall || o == O_CAVEDOWN || o == O_CAVEUP || o == O_DWALL || o == O_VAULTDOOR; }
static void dungeonKeep(int k, float *px, float *py, int np) {
    int ox, oy; dgOrigin(k, &ox, &oy); int W = dgW();
    int inside = 0; for (int p = 0; p < np; p++) if (inDungeon(k, px[p], py[p])) inside = 1;
    /* levers -> vault */
    int doors = 0, off = 0;
    for (int y = oy; y < oy + W; y++) for (int x = ox; x < ox + W; x++) { int o = S.obj[y][x]; if (o == O_VAULTDOOR) doors++; else if (o == O_LEVER && !S.ohp[y][x]) off++; }
    if (doors && !off) {
        for (int y = oy; y < oy + W; y++) for (int x = ox; x < ox + W; x++) if (S.obj[y][x] == O_VAULTDOOR) { S.obj[y][x] = O_NONE; burst(x + 0.5f, y + 0.5f, 0xb0a070, 10, 2); }
        broadcastChat("Wszystkie dźwignie przestawione - skarbiec lochu się otworzył!", 0xffe080);
        sfxAt(SFX_DISCOVER, S.st[k].x, S.st[k].y, 1, 0.8f);
    }
    if (!inside) return;
    int vx = S.st[k].pad % DGN, vy = S.st[k].pad / DGN;
    float cx = ox + vx * DRS + 4.5f, cy = oy + vy * DRS + 4.5f;
    if (S.st[k].data == 1) { int alive = 0; for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == M_WARDEN && inDungeon(k, S.mob[i].x, S.mob[i].y)) alive = 1; if (!alive) S.st[k].data = 0; }
    if (S.st[k].data == 0) { Mob *w = spawnMob(M_WARDEN, cx, cy); if (w) { w->t1 = 2; w->t2 = 8; S.st[k].data = 1; } }
    int host = 0; for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type && MI[S.mob[i].type].kind == K_HOSTILE && inDungeon(k, S.mob[i].x, S.mob[i].y)) host++;
    if (host < 6 && frand() < 0.35f) {
        for (int t = 0; t < 20; t++) {
            int x = ox + 1 + (int)(rnd() % (W - 2)), y = oy + 1 + (int)(rnd() % (W - 2));
            if (S.obj[y][x] != O_NONE || S.ground[y][x] != G_DUNGEON) continue;
            int nearP = 0; for (int p = 0; p < np; p++) if (hypotf(px[p] - x, py[p] - y) < 7) nearP = 1;
            if (nearP) continue;
            float r = frand(); spawnMob(r < 0.45f ? M_SKELETON : r < 0.8f ? M_ZOMBIE : M_MINER, x + 0.5f, y + 0.5f); break;
        }
    }
}
static void dungeonTraps(int k, float *px, float *py, int np) {
    int ox, oy; dgOrigin(k, &ox, &oy); int W = dgW();
    for (int y = oy; y < oy + W; y++) for (int x = ox; x < ox + W; x++) {
        if (S.obj[y][x] != O_ARROWTRAP) continue;
        if (S.ohp[y][x] > 0) { S.ohp[y][x]--; continue; }
        for (int p = 0; p < np; p++) {
            float dx = px[p] - (x + 0.5f), dy = py[p] - (y + 0.5f);
            int horiz = fabsf(dy) < 0.7f && fabsf(dx) < 9 && fabsf(dx) > 1, vert = fabsf(dx) < 0.7f && fabsf(dy) < 9 && fabsf(dy) > 1;
            if (!horiz && !vert) continue;
            int sx = horiz ? (dx > 0 ? 1 : -1) : 0, sy = vert ? (dy > 0 ? 1 : -1) : 0, n = (int)(horiz ? fabsf(dx) : fabsf(dy)), clear = 1;
            for (int t = 1; t < n && clear; t++) { int o = S.obj[y + sy * t][x + sx * t]; if (OB[o].solid) clear = 0; }
            if (!clear) continue;
            enemyShot(x + 0.5f + sx * 0.7f, y + 0.5f + sy * 0.7f, px[p], py[p] - 0.2f, 11, 9, PJ_ARROW);
            sfxAt(SFX_BOW, x + 0.5f, y + 0.5f, 0.6f, 1.3f);
            S.ohp[y][x] = 9; break;
        }
    }
}
static void shipKeep(int k, float *px, float *py, int np, float dt) {
    int nearP = 0; for (int p = 0; p < np; p++) if (hypotf(px[p] - S.st[k].x, py[p] - S.st[k].y) < 30) nearP = 1;
    if (!nearP) return;
    if (shipCd[k] > 0) { shipCd[k] -= dt; return; }
    int cnt = 0; for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == M_PIRATE && hypotf(S.mob[i].x - S.st[k].x, S.mob[i].y - S.st[k].y) < 14) cnt++;
    if (cnt >= 3) return;
    for (int t = 0; t < 20; t++) {
        int x = S.st[k].x - 6 + (int)(rnd() % 13), y = S.st[k].y - 2 + (int)(rnd() % 5);
        if (!inW(x, y) || S.ground[y][x] != G_FLOOR || S.obj[y][x] != O_NONE) continue;
        Mob *m = spawnMob(M_PIRATE, x + 0.5f, y + 0.5f); if (m) m->t1 = 2;
        break;
    }
    shipCd[k] = S.st[k].data ? 35 : 0.5f;
    if (cnt >= 2) S.st[k].data = 1;
}
static void meteorStart(float *px, float *py, int np) {
    int cand[MAXP + 1], nc = 0; for (int p = 0; p < np; p++) if (py[p] < SURF) cand[nc++] = p;
    if (!nc) return;
    int p = cand[rnd() % nc];
    for (int t = 0; t < 80; t++) {
        float a = frand() * 6.283f, d = 12 + frand() * 20;
        int x = (int)(px[p] + cosf(a) * d), y = (int)(py[p] + sinf(a) * d);
        if (x < 4 || y < 4 || x >= WW - 4 || y >= SURF - 4) continue;
        int ok = 1;
        for (int j = -3; j <= 3 && ok; j++) for (int i = -3; i <= 3 && ok; i++) { int g = S.ground[y + j][x + i], o = S.obj[y + j][x + i]; if (!walkGround(g) || g == G_FLOOR || g == G_CARPET || g == G_FARM || protectedObj(o)) ok = 0; }
        if (!ok) continue;
        meteorX = x + 0.5f; meteorY = y + 0.5f; meteorT = 6; meteorFxT = 6;
        broadcastChat("Na niebie płonie meteoryt! Spadnie gdzieś w pobliżu...", 0xffa040);
        return;
    }
}
static void meteorImpact(float *px, float *py, int *pid, int np) {
    int cx = (int)meteorX, cy = (int)meteorY;
    for (int j = -3; j <= 3; j++) for (int i = -3; i <= 3; i++) {
        int x = cx + i, y = cy + j; float d = sqrtf(i * i + j * j); if (!inW(x, y) || d > 2.8f) continue;
        if (!protectedObj(S.obj[y][x])) S.obj[y][x] = O_NONE;
        if (walkGround(S.ground[y][x]) && S.ground[y][x] != G_FLOOR) S.ground[y][x] = d < 1.6f ? G_STONE : (hash2(x, y, 3) & 1) ? G_STONE : S.ground[y][x];
    }
    S.obj[cy][cx] = O_METEOR; S.ohp[cy][cx] = OB[O_METEOR].hp; addRing(meteorX, meteorY, 6, 1.0f, 0xff8020);
    if (frand() < 0.5f) { int x = cx + (frand() < 0.5f ? 1 : -1), y = cy; if (!protectedObj(S.obj[y][x])) S.obj[y][x] = O_METEOR; }
    for (int p = 0; p < np; p++) { float d = hypotf(px[p] - meteorX, py[p] - meteorY); if (d < 4.5f) netDamage(pid[p], 45 * (1 - d / 4.5f) + 8, meteorX, meteorY, 0); }
    for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type && hypotf(S.mob[i].x - meteorX, S.mob[i].y - meteorY) < 4.5f) hurtMob(&S.mob[i], 80, S.mob[i].x - meteorX, S.mob[i].y - meteorY);
}
static void tornadoTick(float dt, float *px, float *py, int np) {
    if (S.tornT > 0) {
        S.tornT -= dt;
        float a = atan2f(S.tornVY, S.tornVX) + (frand() - 0.5f) * dt * 2.5f, sp = 2.3f;
        S.tornVX = cosf(a) * sp; S.tornVY = sinf(a) * sp;
        S.tornX += S.tornVX * dt; S.tornY += S.tornVY * dt;
        int tx = (int)S.tornX, ty = (int)S.tornY;
        if (!inW(tx, ty) || ty >= SURF - 2 || tx < 2 || tx >= WW - 2 || ty < 2) { S.tornT = 0; return; }
        if (!walkGround(S.ground[ty][tx])) S.tornT -= dt * 2;
        tornDestroyT -= dt;
        if (tornDestroyT <= 0) {
            tornDestroyT = 0.15f;
            for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
                int x = tx + i, y = ty + j; if (!inW(x, y)) continue; int o = S.obj[y][x];
                if (isSoftPlant(o) || isCrop(o) || o == O_SAPLING || o == O_BUSH || o == O_BUSHE || o == O_TORCH || o == O_FENCE || o == O_SPIKES) { S.obj[y][x] = O_NONE; burst(x + 0.5f, y + 0.5f, 0x6a8a40, 6, 3); }
                else if (isFruitTree(o) && S.ohp[y][x] > 60) { S.ohp[y][x] = 0; touchTile(x, y); }
            }
            for (int i = 0; i < MAXMOB; i++) { Mob *m = &S.mob[i]; if (!m->type || isBoss(m->type) || m->type == M_WARDEN) continue; float d = hypotf(m->x - S.tornX, m->y - S.tornY); if (d < 2.4f) { hurtMob(m, 2.5f, (m->x - S.tornX) * 3 + S.tornVY, (m->y - S.tornY) * 3 - S.tornVX); } }
        }
        return;
    }
    if (!S.storm || !S.rain || S.creative || frand() > dt / 150) return;
    int cand[MAXP + 1], nc = 0; for (int p = 0; p < np; p++) if (py[p] < SURF) cand[nc++] = p;
    if (!nc) return;
    int p = cand[rnd() % nc]; float a = frand() * 6.283f;
    float x = px[p] + cosf(a) * 24, y = py[p] + sinf(a) * 24;
    if (!inW((int)x, (int)y) || y >= SURF - 3 || !walkGround(S.ground[(int)y][(int)x])) return;
    S.tornX = x; S.tornY = y; S.tornT = 35 + frand() * 25;
    float l = hypotf(px[p] - x, py[p] - y) + 0.01f; S.tornVX = (px[p] - x) / l * 2.3f; S.tornVY = (py[p] - y) / l * 2.3f;
    broadcastChat("Uwaga! Nadciąga tornado - schowaj się!", 0xd0d0e0);
}
static void v9HostTick(float dt) {
    float px[MAXP + 1], py[MAXP + 1]; int pid[MAXP + 1]; int np = v9Players(px, py, pid);
    v9TrapT -= dt;
    if (v9TrapT <= 0) {
        v9TrapT = 0.25f;
        for (int k = 0; k < S.nst; k++) if (S.st[k].type == SR_DUNGEON) { int in = 0; for (int p = 0; p < np; p++) if (inDungeon(k, px[p], py[p])) in = 1; if (in) dungeonTraps(k, px, py, np); }
    }
    v9KeepT -= dt;
    if (v9KeepT <= 0) {
        v9KeepT = 1;
        for (int k = 0; k < S.nst; k++) {
            if (S.st[k].type == SR_DUNGEON) dungeonKeep(k, px, py, np);
            else if (S.st[k].type == SR_SHIP) shipKeep(k, px, py, np, 1);
        }
        if (meteorT <= 0 && isNight() && np) { S.meteorCd -= 1; if (S.meteorCd <= 0) { S.meteorCd = 240 + frand() * 480; if (frand() < 0.55f) meteorStart(px, py, np); } }
    }
    if (meteorT > 0) { meteorT -= dt; if (meteorT <= 0) meteorImpact(px, py, pid, np); }
    tornadoTick(dt, px, py, np);
}
static void v9OnKill(Mob *m) {
    if (m->type != M_WARDEN) return;
    for (int k = 0; k < S.nst; k++) if (S.st[k].type == SR_DUNGEON && inDungeon(k, m->x, m->y)) S.st[k].data = 2;
    broadcastChat("Strażnik Lochu został pokonany!", 0xffe080);
}

/* ---------------- player-side (every machine, own player) ---------------- */
static int v9StormKind(void) {
    if (!S.rain || S.py >= SURF) return 0;
    int g = S.ground[(int)S.py][(int)S.px];
    if (g == G_DESERT) return 1;
    if (g == G_SNOW) return 2;
    return 0;
}
static float spikeCd, tornHurtCd, treasureHintT; static int lastStorm;
static void meteorFx(void) {
    float d = hypotf(S.px - meteorX, S.py - meteorY);
    if (d < 60) {
        shake = d < 10 ? 0.7f : 0.35f;
        burst(meteorX, meteorY, 0xff8020, 40, 6); burst(meteorX, meteorY, 0x606060, 30, 4); burst(meteorX, meteorY, 0xffe060, 20, 8);
        sfxAt(SFX_THUNDER, meteorX, meteorY, 1, 0.6f); sfxAt(SFX_BREAKSTONE, meteorX, meteorY, 1, 0.5f);
        if (d < 40) setMsgC("Meteoryt uderzył! Wykop gwiezdny metal (diamentowy kilof).", 0xffa040);
    }
}
/* ---------------- anti-stuck: player inside a rock/tree/wall/water -> move to the nearest safe tile ---------------- */
static float stuckT;
static int safeTile(int x, int y) {
    if (!inW(x, y) || layerOf(y) != layerOf(S.py)) return 0;
    int g = S.ground[y][x];
    if (g == G_LAVA || (!walkGround(g) && !canSwimNow)) return 0;
    return boxFree(x + 0.5f, y + 0.5f, 0.3f, 0);
}
static int unstuckPlayer(void) {
    int cx = (int)floorf(S.px), cy = (int)floorf(S.py);
    for (int r = 0; r <= 60; r++) for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) {
        if (abs(i) != r && abs(j) != r) continue;              /* ring only */
        if (safeTile(cx + i, cy + j)) { S.px = cx + i + 0.5f; S.py = cy + j + 0.5f; return 1; }
    }
    return 0;
}
static void v9Unstuck(float dt) {
    if (sitting) { stuckT = 0; return; }
    if (boxFree(S.px, S.py, 0.3f, 0)) { stuckT = 0; return; }
    stuckT += dt;
    if (stuckT > 0.35f) { stuckT = 0; if (unstuckPlayer()) { popup(S.px, S.py - 1.2f, "Przeniesiono w bezpieczne miejsce", 0x90ff90); burst(S.px, S.py - 0.4f, 0xd0ffd0, 10, 2); } }
}
static void v9PlayerTick(float dt, float *sp) {
    v9Unstuck(dt);
    if (meteorFxT > 0) { meteorFxT -= dt; if (meteorFxT <= 0) meteorFx(); }
    if (S.creative) return;
    int sk = v9StormKind();
    if (sk) {
        *sp *= 0.8f;
        if (sk == 1) S.thirst = clampf(S.thirst - 0.25f * dt, 0, 100);
        if (sk == 2 && S.eff[EF_WARM] <= 0 && S.acc.item != I_ACC_FIRE && !nearObj(O_CAMPFIRE, 4) && !nearObj(O_FIREPLACE, 5)) S.temp = clampf(S.temp - 2.5f * dt, 0, 100);
        if (sk != lastStorm) setMsgC(sk == 1 ? "Burza piaskowa! Szybciej chce ci się pić." : "Zamieć! Robi się bardzo zimno - szukaj ognia.", sk == 1 ? 0xf0c070 : 0xc0e0ff);
    }
    lastStorm = sk;
    int x = (int)S.px, y = (int)S.py;
    if (spikeCd > 0) spikeCd -= dt;
    if (inW(x, y) && S.obj[y][x] == O_SPIKETRAP && spikeActive(x, y) && spikeCd <= 0) { spikeCd = 0.8f; damagePlayer(9 * DIFF_DMG[S.diff], x + 0.5f, y + 0.2f); }
    if (S.tornT > 0 && S.py < SURF) {
        float dx = S.tornX - S.px, dy = S.tornY - S.py, d = hypotf(dx, dy) + 0.01f;
        if (d < 8) {
            float pull = (8 - d) * 0.33f;
            moveBox(&S.px, &S.py, (dx / d * pull - dy / d * pull * 0.8f) * dt, (dy / d * pull + dx / d * pull * 0.8f) * dt, 0.3f, 0);
            if (shake < 0.1f) shake = 0.1f;
            if (tornHurtCd > 0) tornHurtCd -= dt;
            if (d < 1.6f && tornHurtCd <= 0) { tornHurtCd = 0.7f; damagePlayer(4 * DIFF_DMG[S.diff], S.tornX, S.tornY); }
        }
    }
    if (S.hasTreasure) {
        treasureHintT -= dt;
        if (treasureHintT <= 0 && hypotf(S.px - S.treasureX - 0.5f, S.py - S.treasureY - 0.5f) < 5) { treasureHintT = 6; setMsgC("Skarb jest tuż obok! Kop łopatą (PPM) w miejscu X.", 0xffe080); }
    }
}

/* ---------------- food buffs ---------------- */
static void v9FoodBuff(int item) {
    const char *b = 0;
    switch (item) {
    case I_FISHSOUP: S.eff[EF_WARM] = 120; S.eff[EF_REGEN] = fmaxf(S.eff[EF_REGEN], 20); b = "Ciepło + Regeneracja"; break;
    case I_PIZZA: S.eff[EF_STR] = fmaxf(S.eff[EF_STR], 90); b = "Siła (90 s)"; break;
    case I_APPLEPIE: S.eff[EF_REGEN] = fmaxf(S.eff[EF_REGEN], 60); b = "Regeneracja (60 s)"; break;
    case I_CHERRYPIE: S.eff[EF_BLESS] = fmaxf(S.eff[EF_BLESS], 120); b = "Błogosławieństwo (2 min)"; break;
    case I_FRUITSALAD: S.eff[EF_SPEED] = fmaxf(S.eff[EF_SPEED], 120); b = "Szybkość (2 min)"; break;
    case I_GRAPEJUICE: S.eff[EF_NIGHT] = fmaxf(S.eff[EF_NIGHT], 120); b = "Nocne widzenie (2 min)"; break;
    case I_SUSHI: S.eff[EF_SPEED] = fmaxf(S.eff[EF_SPEED], 45); S.eff[EF_REGEN] = fmaxf(S.eff[EF_REGEN], 45); b = "Szybkość + Regeneracja"; break;
    case I_STEW: S.eff[EF_WARM] = fmaxf(S.eff[EF_WARM], 60); b = "Ciepło (60 s)"; break;
    case I_CAKE: S.eff[EF_BLESS] = fmaxf(S.eff[EF_BLESS], 40); b = "Błogosławieństwo (40 s)"; break;
    case I_PUFFER: S.eff[EF_POISON] = 12; setMsgC("Rozdymka była trująca!", 0x80e060); return;
    }
    if (b) { char t[64]; snprintf(t, sizeof t, "Bonus: %s", b); popup(S.px, S.py - 1.6f, t, 0x90ffb0); }
}

/* ---------------- fishing 2.0 ---------------- */
static int rodLvl(void) { int it = selSlot()->item; return it == I_ROD3 ? 2 : it == I_ROD2 ? 1 : 0; }
static float v9FishSpeed(void) {
    float f = rodLvl() == 2 ? 0.5f : rodLvl() == 1 ? 0.72f : 1;
    if (countItem(I_WORM) > 0) f *= 0.65f;
    if (S.rain) f *= 0.85f;
    return f;
}
static int v9FishLoot(float fx, float fy) {
    int r = rodLvl(), bait = countItem(I_WORM) > 0, deep = inW((int)fx, (int)fy) && S.ground[(int)fy][(int)fx] == G_DEEP;
    if (bait) removeItem(I_WORM, 1);
    float luck = (S.acc.item == I_ACC_SEA ? 0.04f : 0) + r * 0.03f + bait * 0.02f + (luckRoll() ? 0.03f : 0);
    float q = frand();
    if (r == 2 && q < 0.012f + (isNight() ? 0.01f : 0) + luck * 0.2f) { setMsgC("LEGENDARNA RYBA! Niesamowite!", 0x60e0ff); gainXP(40, fx, fy); sfx_play(SFX_QUEST, 0.9f, 1.2f); return I_LEGENDFISH; }
    q = frand();
    if (q < 0.04f + luck) { setMsgC("Wyłowiono skrzynię z dna!", 0xffe080); return I_SEACHEST; }
    q = frand();
    if (q < 0.10f - r * 0.03f) { float j = frand(); return j < 0.4f ? I_BONE : j < 0.7f ? I_LEATHER : j < 0.9f ? I_STRING : I_SHELL; }
    q = frand();
    if (q < 0.03f + luck * 0.5f) return frand() < 0.6f ? I_EMERALD : I_GOLD;
    q = frand();
    if (q < 0.06f + r * 0.02f) { setMsgC("Złota rybka! Wpuść ją do akwarium.", 0xffd040); return I_GOLDFISH; }
    if (q < 0.12f + r * 0.02f) return I_PUFFER;
    if (q < (deep ? 0.45f : 0.28f) + r * 0.04f) return I_SALMON;
    return I_FISH;
}

/* ---------------- loot helpers ---------------- */
static void giveRandEnch(int item, float x, float y) { Slot s; memset(&s, 0, sizeof s); s.item = (uint8_t)item; s.cnt = 1; s.dur = (uint16_t)maxDur(item); lootEnchant(&s); giveSlotLocal(&s, x, y); }
static void openSeaChest(void) {
    float x = S.px, y = S.py - 0.6f;
    giveItem(I_GOLD, irand(2, 5), x, y); giveItem(I_EMERALD, irand(1, 4), x, y);
    if (frand() < 0.5f) giveItem(I_SHELL, irand(1, 3), x, y);
    if (frand() < 0.15f) giveItem(I_DIAMOND, irand(1, 2), x, y);
    if (frand() < 0.25f) giveItem(I_TREASUREMAP, 1, x, y);
    if (frand() < 0.08f) giveRandEnch(I_ROD2, x, y);
    if (frand() < 0.3f) giveItem(I_WORM, irand(3, 6), x, y);
    sfx_play(SFX_DISCOVER, 0.8f, 1.1f); burst(S.px, S.py - 0.5f, 0xffe080, 16, 2.5f);
}
static void readTreasureMap(Slot *s) {
    if (S.hasTreasure) { setMsgC("Najpierw wykop skarb z poprzedniej mapy (czerwony X na mapie).", 0xffc080); return; }
    for (int t = 0; t < 400; t++) {
        float a = frand() * 6.283f, d = 50 + frand() * 110;
        int x = (int)(S.px + cosf(a) * d), y = (int)((S.py >= SURF ? S.py - CAVE0 : S.py) + sinf(a) * d);
        if (x < 4 || y < 4 || x >= WW - 4 || y >= SURF - 4) continue;
        int g = S.ground[y][x]; if (!walkGround(g) || g == G_FLOOR || g == G_CARPET || g == G_FARM || S.obj[y][x] != O_NONE) continue;
        S.treasureX = x; S.treasureY = y; S.hasTreasure = 1; useOne(s);
        exploreAround(x, y, 4);
        setMsgC("Mapa skarbów: na wielkiej mapie (M) pojawił się czerwony X!", 0xffe080); sfx_play(SFX_DISCOVER, 0.8f, 1);
        return;
    }
    setMsg("Ta mapa jest nieczytelna...");
}
static void digTreasure(void) {
    float x = S.treasureX + 0.5f, y = S.treasureY + 0.5f;
    S.hasTreasure = 0; S.stat[ST_LOOT]++;
    giveItem(I_GOLD, irand(6, 12), x, y); giveItem(I_EMERALD, irand(5, 10), x, y); giveItem(I_DIAMOND, irand(2, 4), x, y);
    if (frand() < 0.5f) giveItem(I_RUBY, irand(1, 2), x, y);
    if (frand() < 0.35f) giveItem(I_STARMETAL, 1, x, y);
    { static const int W[5] = {I_SWORD4, I_BOW, I_PICK4, I_ARMOR4, I_ROD2}; giveRandEnch(W[rnd() % 5], x, y); }
    if (frand() < 0.2f) giveItem(I_TREASUREMAP, 1, x, y);
    gainXP(30, x, y); burst(x, y, 0xffe060, 30, 4); shake = 0.2f;
    sfx_play(SFX_QUEST, 0.9f, 1); setMsgC("Wykopano skarb!", 0xffe080);
}

/* ---------------- right click ---------------- */
static int aqCount(int v) { int n = 0; while (n < 4 && ((v >> (n * 3)) & 7)) n++; return n; }
static const int AQFISH[6] = {0, I_FISH, I_SALMON, I_GOLDFISH, I_PUFFER, I_LEGENDFISH};
static const int SEGGT[7] = {M_BOSS, M_ICEGOLEM, M_SPIDERQ, M_DRAGON, M_WARDEN, M_PIRATE, M_ZOMBIE};
static void v9SpawnEgg(int type, float x, float y) {
    if (type <= 0 || type >= M_COUNT) return;
    Mob *m = isBoss(type) ? spawnBossT(type, x, y) : spawnMob(type, x, y);
    if (!m) return;
    if (type == M_WARDEN) { m->t1 = 2; m->t2 = 8; }
    burst(x, y, bossColor(type), 40, 4); addRing(x, y, 4, 0.9f, bossColor(type)); shake = 0.4f;
    sfxAt(isBoss(type) ? SFX_BOSSAPPEAR : SFX_ROAR, x, y, 0.9f, 1);
}
static int v9RightClick(int tx, int ty, int reach, float wx, float wy) {
    Slot *s = selSlot(); int item = s->item;
    if (v10RightClick(tx, ty, reach, wx, wy)) return 1;
    if (item >= I_SEGG_ZKING && item <= I_SEGG_ZOMBIE) {
        int type = SEGGT[item - I_SEGG_ZKING];
        float x = wx, y = wy; if (hypotf(x - S.px, y - S.py) > 8 || !boxFree(x, y, 0.45f, 1)) { x = S.px + 4; y = S.py; if (!boxFree(x, y, 0.45f, 1)) x = S.px - 4; }
        if (netMode == NM_CLIENT) netMobAct(MA_SPAWN, type, x, y); else v9SpawnEgg(type, x, y);
        if (!S.creative) useOne(s);
        return 1;
    }
    int o = reach ? S.obj[ty][tx] : -1, g = reach ? S.ground[ty][tx] : -1;
    Mob *mm = mobAtMouse(wx, wy);
    if (mm && hypotf(mm->x - S.px, mm->y - S.py) < 2.8f && MI[mm->type].kind == K_PASSIVE) {
        int idx = (int)(mm - S.mob);
        if (!item && (mm->flags & MF_PET)) { if (netMode == NM_CLIENT) netMobAct(MA_FEED, idx, 0, 0); else v9Feed(mm, 0, myId); return 1; }
        if (item && v9CanFeed(mm, item)) {
            if (!S.creative) useOne(s);
            if (netMode == NM_CLIENT) { netMobAct(MA_FEED, idx, (float)item, 0); burst(mm->x, mm->y - 0.5f, 0xff6080, 5, 1.5f); }
            else v9Feed(mm, item, myId);
            return 1;
        }
    }
    if (reach) {
        if (o == O_LEVER) {
            if (S.ohp[ty][tx]) { setMsg("Ta dźwignia jest już przestawiona."); return 1; }
            S.ohp[ty][tx] = 1; touchTile(tx, ty); sfx_play(SFX_CLICK, 0.9f, 0.6f); sfx_play(SFX_PLACE_STONE, 0.6f, 0.8f); shake = 0.1f;
            int k = dungeonAt(tx, ty), left = 0;
            if (k >= 0) { int ox, oy; dgOrigin(k, &ox, &oy); for (int y = oy; y < oy + dgW(); y++) for (int x = ox; x < ox + dgW(); x++) if (S.obj[y][x] == O_LEVER && !S.ohp[y][x]) left++;
                if (left) { char b[64]; snprintf(b, sizeof b, "Coś zgrzytnęło w murach... (zostało dźwigni: %d)", left); setMsgC(b, 0xe0d0a0); }
                else if (netMode != NM_CLIENT) { float px[MAXP + 1], py[MAXP + 1]; int pid[MAXP + 1]; int np = v9Players(px, py, pid); dungeonKeep(k, px, py, np); }
                else setMsgC("Słychać otwierającą się kratę skarbca!", 0xffe080); }
            return 1;
        }
        if (isFruitTree(o)) {
            if (S.ohp[ty][tx] >= FRUIT_RIPE) {
                int fr = o == O_APPLETREE ? I_APPLE : o == O_CHERRYTREE ? I_CHERRY : I_GRAPES;
                giveItem(fr, irand(2, 4) + (luckRoll() ? 1 : 0), tx + 0.5f, ty);
                S.ohp[ty][tx] = 0; touchTile(tx, ty); sfx_play(SFX_BREAKPLANT, 0.7f, 1.3f); burst(tx + 0.5f, ty, 0x50a030, 8, 2); S.stat[ST_CROPS]++;
            } else setMsg(S.ohp[ty][tx] < 0 ? "To jeszcze sadzonka - musi urosnąć." : seasonOf(S.day) == 3 ? "Zimą owoce nie rosną (chyba że obok jest piecyk szklarniowy)." : "Owoce jeszcze nie dojrzały.");
            return 1;
        }
        if (o == O_AQUARIUM) {
            int v = (uint16_t)S.ohp[ty][tx], n = aqCount(v);
            if (isFishItem(item) && item != I_COOKFISH) {
                if (n >= 4) { setMsg("Akwarium jest pełne (4 ryby)."); return 1; }
                int code = item == I_FISH ? 1 : item == I_SALMON ? 2 : item == I_GOLDFISH ? 3 : item == I_PUFFER ? 4 : 5;
                v |= code << (n * 3); S.ohp[ty][tx] = (int16_t)v; useOne(s); touchTile(tx, ty);
                sfx_play(SFX_SPLASH, 0.6f, 1.4f); burst(tx + 0.5f, ty + 0.3f, 0x9ad8f8, 6, 1.5f); return 1;
            }
            if (!item && n > 0) { int code = (v >> ((n - 1) * 3)) & 7; v &= ~(7 << ((n - 1) * 3)); S.ohp[ty][tx] = (int16_t)v; touchTile(tx, ty); if (code > 0 && code < 6) giveItem(AQFISH[code], 1, tx + 0.5f, ty); return 1; }
            setMsg(n ? "PPM rybą - dodaj rybę, pustą ręką - wyjmij." : "PPM rybą, aby wpuścić ją do akwarium."); return 1;
        }
        if (o == O_STOVE) { catSelPending = C_FOOD; openInventory(0); sfx_play(SFX_PLACE_STONE, 0.4f, 1.5f); return 1; }
        if (o == O_GREENHOUSE && !item) { setMsgC("Piecyk szklarniowy: rośliny w promieniu 5 kratek rosną także zimą.", 0x90ff90); return 1; }
        if (o == O_DWALL || o == O_VAULTDOOR) { if (o == O_VAULTDOOR) setMsg("Krata skarbca. Znajdź i przestaw wszystkie dźwignie w lochu."); return 1; }
    }
    if (item == I_SEACHEST) { useOne(s); openSeaChest(); return 1; }
    if (item == I_TREASUREMAP) { readTreasureMap(s); return 1; }
    if (S.hasTreasure && IT[item].tool == T_SHOVEL && hypotf(S.px - S.treasureX - 0.5f, S.py - S.treasureY - 0.5f) < 2.6f && S.py < SURF) { digTreasure(); wearTool(); return 1; }
    int pl = IT[item].place;
    if (reach && pl && pl < O_COUNT && isFruitTree(pl)) {
        if (o != O_NONE && !isSoftPlant(o)) return 1;
        if (!walkGround(g) || g == G_FARM || g == G_FLOOR || g == G_CARPET || g == G_DUNGEON || g == G_CAVE || g == G_STONE) { setMsg("Posadź na trawie lub ziemi."); return 1; }
        if (playerOnTile(tx, ty) || mobOnTile(tx, ty)) return 1;
        S.obj[ty][tx] = pl; S.ohp[ty][tx] = pl == O_GRAPEVINE ? -200 : -300; touchTile(tx, ty);
        if (!S.creative) useOne(s); sfx_play(SFX_BREAKPLANT, 0.6f, 1.2f); return 1;
    }
    return 0;
}
