/* ================= v6 world: caves, villages, islands, save migration ================= */

static int inCaveY(float y) { return y >= CAVE0; }
static int layerOf(float y) { return y >= CAVE0 ? 1 : 0; }
static int isWaterG(int g) { return g == G_WATER || g == G_DEEP; }
static int isBuiltObj(int o) {
    return OB[o].wall || isStorage(o) || (o >= O_BOOKSHELF && o <= O_CLOCK) || o == O_BED || o == O_WORKBENCH || o == O_FURNACE || o == O_CAULDRON || o == O_TORCH || o == O_LAMP ||
           o == O_CAMPFIRE || o == O_ALTAR || o == O_SPIKES || o == O_TOWER || o == O_WELL || o == O_ENCHANT || o == O_TABLE || o == O_CHAIR ||
           o == O_WHEAT || o == O_CARROTS || o == O_POTATOES || o == O_SAPLING || o == O_GRAVE || o == O_CAVEDOWN || o == O_BOULDER;
}
static int regionFree(int x0, int y0, int w, int h, int strict) {
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
        int x = x0 + i, y = y0 + j;
        if (!inW(x, y) || y >= SURF - 2) return 0;
        int g = S.ground[y][x];
        if (!walkGround(g) || g == G_FLOOR || g == G_FARM || g == G_CARPET || g == G_PATH) return 0;
        if (strict && (g == G_SAND || g == G_DESERT || g == G_STONE)) return 0;
        if (isBuiltObj(S.obj[y][x])) return 0;
    }
    return 1;
}

static int nearStruct(int x, int y, int d) {
    for (int k = 0; k < S.nst; k++) if (abs(S.st[k].x - x) + abs(S.st[k].y - y) < d) return 1;
    return 0;
}
static int addStruct(int x, int y, int type) {
    if (S.nst >= MAXSTRUCT) return -1;
    Struct *t = &S.st[S.nst]; memset(t, 0, sizeof *t);
    t->x = x; t->y = y; t->type = type; return S.nst++;
}

/* ---------------- caves ---------------- */
static uint8_t caveA[SURF][WW], caveT[SURF][WW];
#define CPAD 8   /* the cave automaton runs on the region plus a margin, so caves line up with the next region */
static int CX0, CY0, CX1, CY1;   /* automaton window */
static int entX[24], entY[24], nEnt;
static void carveC(int x, int y, int r) {
    for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) {
        int xx = x + i, yy = y + j;
        if (xx < 3 || yy < 3 || xx >= WW - 3 || yy >= SURF - 3) continue;
        if (xx < RX0 || yy < RY0 || xx >= RX1 || yy >= RY1) continue;
        if (i * i + j * j <= r * r + 1) { caveA[yy][xx] = 0; caveT[yy][xx] = 1; }
    }
}
static void tunnel(int x0, int y0, int x1, int y1, uint32_t seed) {
    float x = x0, y = y0; int steps = 0;
    while ((fabsf(x - x1) > 1.5f || fabsf(y - y1) > 1.5f) && steps++ < 4000) {
        uint32_t h = hash2(steps, (int)x * 7 + (int)y, seed);
        float a = atan2f(y1 - y, x1 - x);
        if ((h & 255) < 90) a += ((int)((h >> 8) & 255) - 128) / 60.f;
        x += cosf(a); y += sinf(a);
        carveC((int)x, (int)y, (h >> 16) % 7 == 0 ? 2 : 1);
    }
}
static float entDist(int x, int y) {
    float best = 1e9f;
    for (int k = 0; k < nEnt; k++) { float d = hypotf(entX[k] - x, entY[k] - y); if (d < best) best = d; }
    return best;
}
static void placeEntrance(int x, int y) {
    setO(x, y, O_BOULDER);   /* 5.8.1: the way down is hidden under a big boulder - break it with a pickaxe */
    for (int k = 0; k < 6; k++) { int i = (int)(hash2(x, y, k) % 5) - 2, j = (int)(hash2(y, x, k + 9) % 3) - 1; if ((i || j) && j != 1 && inW(x + i, y + j) && walkGround(S.ground[y + j][x + i]) && S.obj[y + j][x + i] == O_NONE) setO(x + i, y + j, O_ROCK); }
    if (!walkGround(S.ground[y + 1][x])) S.ground[y + 1][x] = G_GRASS;
    S.obj[y + 1][x] = O_NONE;
    for (int i = -1; i <= 1; i++) if (inW(x + i, y - 1) && isTree(S.obj[y - 1][x + i])) S.obj[y - 1][x + i] = O_NONE;
    carveC(x, y, 3);
    entX[nEnt] = x; entY[nEnt] = y; nEnt++;
}
static void genCaves(uint32_t seed) {
    /* 1. noise + cellular automaton (1 = rock) */
    CX0 = RX0 - CPAD < 0 ? 0 : RX0 - CPAD; CY0 = RY0 - CPAD < 0 ? 0 : RY0 - CPAD;
    CX1 = RX1 + CPAD > WW ? WW : RX1 + CPAD; CY1 = RY1 + CPAD > SURF ? SURF : RY1 + CPAD;
    for (int y = CY0; y < CY1; y++) for (int x = CX0; x < CX1; x++) {
        caveT[y][x] = 0;
        if (x < 3 || y < 3 || x >= WW - 3 || y >= SURF - 3) { caveA[y][x] = 1; continue; }
        float n = fbm(x / 26.f, y / 26.f, S.worldSeed + 701);
        float r = (hash2(x, y, S.worldSeed + 702) & 0xffff) / 65535.f;
        caveA[y][x] = r < 0.36f + (n - 0.5f) * 0.9f ? 0 : 1;
    }
    for (int it = 0; it < 5; it++) {
        static uint8_t B[SURF][WW];
        for (int y = CY0; y < CY1; y++) for (int x = CX0; x < CX1; x++) {
            if (x < 3 || y < 3 || x >= WW - 3 || y >= SURF - 3) { B[y][x] = 1; continue; }
            if (x <= CX0 || y <= CY0 || x >= CX1 - 1 || y >= CY1 - 1) { B[y][x] = caveA[y][x]; continue; }
            int n = 0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (i || j) n += caveA[y + j][x + i];
            B[y][x] = n >= 5 ? 1 : n <= 3 ? 0 : caveA[y][x];
        }
        for (int y = CY0; y < CY1; y++) memcpy(&caveA[y][CX0], &B[y][CX0], CX1 - CX0);
    }
    /* 2. entrances on the surface, the first one close to spawn */
    nEnt = 0;
    int hasSpawn = S.spawnX >= RX0 && S.spawnX < RX1 && S.spawnY >= RY0 && S.spawnY < RY1;
    for (int tries = 0; tries < 30000 && nEnt < 6; tries++) {
        int x, y;
        if (nEnt == 0 && hasSpawn && tries < 15000) { float a = (hash2(tries, 1, seed + 800) & 0xffff) / 65535.f * 6.283f, d = 26 + (hash2(tries, 2, seed + 800) % 18); x = (int)(S.spawnX + cosf(a) * d); y = (int)(S.spawnY + sinf(a) * d); }
        else { x = RX0 + 15 + (int)(hash2(tries, 3, seed + 801) % (RS - 30)); y = RY0 + 15 + (int)(hash2(tries, 4, seed + 801) % (RS - 30)); }
        if (!inW(x, y) || y < 6 || y > SURF - 8 || x < 6 || x > WW - 7) continue;
        int g = S.ground[y][x];
        if (!(g == G_STONE || g == G_GRASS || g == G_FOREST || g == G_SNOW || g == G_SAVANNA || g == G_DESERT || g == G_JUNGLE || g == G_SWAMP)) continue;
        if (nEnt > 0 && g != G_STONE && (hash2(tries, 5, seed) & 3) == 0) continue;
        int ok = 1;
        for (int j = -1; j <= 2 && ok; j++) for (int i = -1; i <= 1 && ok; i++) { int gg = S.ground[y + j][x + i]; if (!walkGround(gg) || gg == G_FLOOR || gg == G_FARM || gg == G_CARPET || isBuiltObj(S.obj[y + j][x + i])) ok = 0; }
        if (!ok) continue;
        for (int k = 0; k < nEnt; k++) if (hypotf(entX[k] - x, entY[k] - y) < 100) ok = 0;
        if (!ok || nearStruct(x, y, 12)) continue;
        placeEntrance(x, y);
    }
    /* 3. tunnels: chain the entrances and add a few side branches */
    for (int k = 0; k + 1 < nEnt; k++) {
        int best = k + 1; float bd = 1e9f;
        for (int m = k + 1; m < nEnt; m++) { float d = hypotf(entX[m] - entX[k], entY[m] - entY[k]); if (d < bd) { bd = d; best = m; } }
        int tx = entX[best], ty = entY[best]; entX[best] = entX[k + 1]; entY[best] = entY[k + 1]; entX[k + 1] = tx; entY[k + 1] = ty;
        tunnel(entX[k], entY[k], entX[k + 1], entY[k + 1], seed + k);
    }
    for (int k = 0; k < 10; k++) {
        int a = (int)(hash2(k, 9, seed) % (nEnt ? nEnt : 1));
        int tx = RX0 + 20 + (int)(hash2(k, 10, seed) % (RS - 40)), ty = RY0 + 20 + (int)(hash2(k, 11, seed) % (RS - 40));
        if (nEnt) tunnel(entX[a], entY[a], tx, ty, seed + 50 + k);
    }
    /* 4. write into the world */
    for (int y = RY0; y < RY1; y++) for (int x = RX0; x < RX1; x++) {
        int wy = y + CAVE0;
        S.ground[wy][x] = G_CAVE; S.ohp[wy][x] = 0;
        S.obj[wy][x] = caveA[y][x] ? O_CAVEROCK : O_NONE;
    }
    /* lava lakes, moss, pools (not on tunnels, not near entrances) */
    for (int y = (RY0 > 4 ? RY0 : 4); y < (RY1 < SURF - 4 ? RY1 : SURF - 4); y++) for (int x = (RX0 > 4 ? RX0 : 4); x < (RX1 < WW - 4 ? RX1 : WW - 4); x++) {
        if (caveA[y][x]) continue;
        int wy = y + CAVE0; float ed = entDist(x, y);
        float lv = fbm(x / 17.f, y / 17.f, seed + 903), ms = fbm(x / 20.f, y / 20.f, seed + 904), wp = fbm(x / 12.f, y / 12.f, seed + 905);
        if (!caveT[y][x] && ed > 28 && lv > 0.66f) S.ground[wy][x] = G_LAVA;
        else if (!caveT[y][x] && ed > 10 && wp > 0.72f) S.ground[wy][x] = G_WATER;
        else if (ms > 0.58f) S.ground[wy][x] = G_CAVEMOSS;
    }
    /* ores in rock + decorations on floors */
    for (int y = (RY0 > 4 ? RY0 : 4); y < (RY1 < SURF - 4 ? RY1 : SURF - 4); y++) for (int x = (RX0 > 4 ? RX0 : 4); x < (RX1 < WW - 4 ? RX1 : WW - 4); x++) {
        int wy = y + CAVE0; float r = (hash2(x, y, seed + 910) & 0xffff) / 65535.f;
        float ed = entDist(x, y);
        if (caveA[y][x]) {
            int nearLava = 0, nearOpen = 0;
            for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int g2 = S.ground[wy + j][x + i]; if (g2 == G_LAVA) nearLava = 1; if (!caveA[y + j][x + i]) nearOpen = 1; }
            int o = O_CAVEROCK;
            if (nearLava && r < 0.55f) o = O_OBSIDIAN;
            else if (r < 0.030f) o = O_COAL;
            else if (r < 0.052f) o = O_IRON;
            else if (r < 0.062f) o = O_GOLD;
            else if (r < 0.0665f && ed > 25) o = O_DIAMOND;
            else if (r < 0.0695f) o = O_EMERALD;
            else if (r < 0.0775f && nearOpen) o = O_AMETHYST;
            else if (r < 0.0805f && ed > 45) o = O_RUBY;
            S.obj[wy][x] = o;
        } else if (S.ground[wy][x] == G_CAVE || S.ground[wy][x] == G_CAVEMOSS) {
            if (caveT[y][x] && r < 0.7f) continue;
            int moss = S.ground[wy][x] == G_CAVEMOSS;
            if (r < 0.025f) S.obj[wy][x] = O_STALAG;
            else if (r < (moss ? 0.06f : 0.033f)) S.obj[wy][x] = O_SHROOMG;
            else if (r < (moss ? 0.075f : 0.048f)) S.obj[wy][x] = O_WEB;
            else if (r < 0.052f) S.obj[wy][x] = O_BONES;
            else if (moss && r < 0.09f) S.obj[wy][x] = O_MUSHROOM;
        }
    }
    /* ladders back up */
    for (int k = 0; k < nEnt; k++) {
        int x = entX[k], wy = entY[k] + CAVE0;
        for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) { S.obj[wy + j][x + i] = O_NONE; S.ground[wy + j][x + i] = G_CAVE; }
        S.obj[wy][x] = O_CAVEUP;
    }
    /* treasure rooms and spider nests (far from entrances) */
    int rooms = 0, nests = 0;
    for (int tries = 0; tries < 20000 && (rooms < 8 || nests < 2); tries++) {
        int x = RX0 + 20 + (int)(hash2(tries, 21, seed) % (RS - 40)), y = RY0 + 20 + (int)(hash2(tries, 22, seed) % (RS - 40));
        if (caveA[y][x] || entDist(x, y) < 35) continue;
        int wy = y + CAVE0;
        int ok = 1; for (int k = 0; k < S.nst; k++) if (S.st[k].y >= CAVE0 && abs(S.st[k].x - x) + abs(S.st[k].y - wy) < 50) ok = 0;
        if (!ok) continue;
        if (nests < 2 && rooms >= 3) {
            for (int j = -7; j <= 7; j++) for (int i = -7; i <= 7; i++) if (i * i + j * j <= 50) {
                int xx = x + i, yy = wy + j; if (xx < 4 || xx >= WW - 4 || yy >= WH - 4) continue;
                S.ground[yy][xx] = G_CAVE; uint32_t h = hash2(xx, yy, seed + 77) & 255;
                S.obj[yy][xx] = h < 70 ? O_WEB : h < 80 ? O_BONES : O_NONE;
            }
            placeChest(x, wy, SR_NEST); addStruct(x, wy, SR_NEST); nests++;
        } else {
            for (int j = -3; j <= 3; j++) for (int i = -3; i <= 3; i++) {
                int xx = x + i, yy = wy + j; if (xx < 4 || xx >= WW - 4 || yy >= WH - 4) continue;
                int edge = abs(i) == 3 || abs(j) == 3;
                S.ground[yy][xx] = G_FLOOR; S.obj[yy][xx] = edge ? ((i + j) & 1 ? O_WALLS : O_BRICKW) : O_NONE;
            }
            S.obj[wy + 3][x] = O_NONE; S.obj[wy - 3][x] = O_NONE;
            placeChest(x, wy - 1, SR_CAVE); setO(x - 2, wy - 2, O_TORCH); setO(x + 2, wy - 2, O_TORCH); setO(x + 1, wy - 1, O_BONES);
            addStruct(x, wy, SR_CAVE); rooms++;
        }
    }
}

/* ---------------- villages ---------------- */
static void villageHouse(int x0, int y0, int doorBottom, int kind) {
    int W = 7, H = 6, cx = x0 + 3;
    int wall = kind == 1 ? O_WALLS : kind == 2 ? O_BRICKW : O_WALLW;
    for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
        int edge = i == 0 || j == 0 || i == W - 1 || j == H - 1;
        setG(x0 + i, y0 + j, kind == 2 ? G_CARPET : G_FLOOR); S.obj[y0 + j][x0 + i] = O_NONE;
        if (edge) setO(x0 + i, y0 + j, (j == 2 && (i == 0 || i == W - 1)) ? O_GLASSW : wall);
    }
    int dy = doorBottom ? y0 + H - 1 : y0;
    setO(cx, dy, O_DOOR);
    int iy = doorBottom ? y0 + 1 : y0 + H - 2;
    if (kind == 1) { setO(x0 + 1, iy, O_FURNACE); setO(x0 + 2, iy, O_WORKBENCH); placeChest(x0 + 5, iy, SR_VILLAGE); setO(x0 + 5, doorBottom ? y0 + 4 : y0 + 1, O_TORCH); }
    else if (kind == 2) { setO(x0 + 3, iy, O_ALTAR); setO(x0 + 1, iy, O_TORCH); setO(x0 + 5, iy, O_TORCH); }
    else { setO(x0 + 1, iy, O_BED); setO(x0 + 5, iy, O_TABLE); setO(x0 + 4, iy, O_CHAIR); setO(x0 + 1, doorBottom ? y0 + 4 : y0 + 1, O_TORCH); if (kind == 3) placeChest(x0 + 5, doorBottom ? y0 + 4 : y0 + 1, SR_CABIN); }
}
static void buildVillage(int x0, int y0) {
    for (int j = -1; j <= 26; j++) for (int i = -1; i <= 30; i++) if (inW(x0 + i, y0 + j)) S.obj[y0 + j][x0 + i] = O_NONE;
    for (int i = 0; i < 30; i++) for (int k = 0; k < 2; k++) setG(x0 + i, y0 + 12 + k, G_PATH);
    for (int j = 0; j < 26; j++) for (int k = 0; k < 2; k++) setG(x0 + 14 + k, y0 + j, G_PATH);
    setO(x0 + 17, y0 + 10, O_WELL);
    villageHouse(x0 + 2, y0 + 2, 1, 0);
    villageHouse(x0 + 21, y0 + 2, 1, 1);
    villageHouse(x0 + 2, y0 + 17, 0, 3);
    villageHouse(x0 + 21, y0 + 17, 0, 2);
    /* fields with ripe crops */
    for (int i = 0; i < 9; i++) for (int j = 0; j < 2; j++) {
        setG(x0 + 2 + i, y0 + 9 + j, G_FARM); S.obj[y0 + 9 + j][x0 + 2 + i] = (i % 3 == 0) ? O_CARROTS : O_WHEAT; S.ohp[y0 + 9 + j][x0 + 2 + i] = 200;
        setG(x0 + 19 + i, y0 + 15 + j, G_FARM); S.obj[y0 + 15 + j][x0 + 19 + i] = (i % 3 == 1) ? O_POTATOES : O_WHEAT; S.ohp[y0 + 15 + j][x0 + 19 + i] = 200;
    }
    setO(x0 + 11, y0 + 9, O_HAY); setO(x0 + 11, y0 + 10, O_HAY); setO(x0 + 28, y0 + 15, O_HAY);
    setO(x0 + 6, y0 + 11, O_TORCH); setO(x0 + 24, y0 + 11, O_TORCH); setO(x0 + 13, y0 + 4, O_TORCH); setO(x0 + 16, y0 + 21, O_TORCH);
    for (int i = 0; i < 30; i++) if (i < 12 || i > 17) { if ((i & 3) != 1) { setO(x0 + i, y0 - 1 >= 0 ? y0 - 1 : y0, O_FENCE); } }
    int id = addStruct(x0 + 15, y0 + 12, SR_VILLAGE);
    if (id >= 0) S.st[id].t = 0;
}
static int genVillages(uint32_t seed, int want) {
    int made = 0;
    for (int tries = 0; tries < 20000 && made < want; tries++) {
        int x = RX0 + 10 + (int)(hash2(tries, 31, seed + 950) % (RS - 50)), y = RY0 + 10 + (int)(hash2(tries, 32, seed + 950) % (RS - 50));
        int g = S.ground[y + 12][x + 15];
        if (!(g == G_GRASS || g == G_SAVANNA || g == G_FOREST || g == G_SNOW)) continue;
        if (hypotf(x + 15 - S.spawnX, y + 12 - S.spawnY) < 45) continue;
        if (hypotf(x + 15 - S.px, y + 12 - S.py) < 30) continue;
        int ok = 1;
        for (int k = 0; k < S.nst && ok; k++) if (S.st[k].y < SURF && abs(S.st[k].x - (x + 15)) + abs(S.st[k].y - (y + 12)) < (S.st[k].type == SR_VILLAGE ? 110 : 30)) ok = 0;
        if (!ok || !regionFree(x - 1, y - 2, 32, 29, 1)) continue;
        int bad = 0; for (int k = 0; k < nEnt; k++) if (entX[k] >= x - 3 && entX[k] <= x + 32 && entY[k] >= y - 3 && entY[k] <= y + 29) bad = 1;
        if (bad) continue;
        buildVillage(x, y); made++;
    }
    return made;
}

/* ---------------- islands ---------------- */
static int genIslands(uint32_t seed, int want) {
    int made = 0;
    for (int tries = 0; tries < 40000 && made < want; tries++) {
        int x = RX0 + 12 + (int)(hash2(tries, 41, seed + 960) % (RS - 24)), y = RY0 + 12 + (int)(hash2(tries, 42, seed + 960) % (RS - 24));
        int ok = 1;
        for (int j = -9; j <= 9 && ok; j++) for (int i = -9; i <= 9 && ok; i++) if (!inW(x + i, y + j) || S.ground[y + j][x + i] != G_DEEP) ok = 0;
        for (int k = 0; k < S.nst && ok; k++) if (S.st[k].type == SR_ISLAND && abs(S.st[k].x - x) + abs(S.st[k].y - y) < 70) ok = 0;
        if (!ok) continue;
        float r = 4 + (hash2(tries, 43, seed) % 3);
        for (int j = -7; j <= 7; j++) for (int i = -7; i <= 7; i++) {
            float d = hypotf(i, j) + ((hash2(x + i, y + j, seed + 44) & 255) / 255.f - 0.5f) * 1.2f;
            if (d <= r) { S.ground[y + j][x + i] = d <= r - 1.6f ? G_GRASS : G_SAND; S.obj[y + j][x + i] = O_NONE; }
            else if (d <= r + 1.5f) S.ground[y + j][x + i] = G_WATER;
        }
        for (int j = -5; j <= 5; j++) for (int i = -5; i <= 5; i++) {
            if (!inW(x + i, y + j) || (i == 0 && j == 0)) continue;
            uint32_t h = hash2(x + i, y + j, seed + 45) & 255; int g = S.ground[y + j][x + i];
            if (g == G_SAND && h < 40) S.obj[y + j][x + i] = O_PALM;
            else if (g == G_SAND && h < 52) S.obj[y + j][x + i] = O_SHELL;
            else if (g == G_GRASS && h < 30) S.obj[y + j][x + i] = O_BUSH;
            else if (g == G_GRASS && h < 70) S.obj[y + j][x + i] = O_FLOWER;
        }
        S.obj[y + 1][x] = O_NONE; S.obj[y][x + 1] = O_NONE;
        placeChest(x, y, SR_ISLAND); setO(x - 1, y, O_TORCH);
        addStruct(x, y, SR_ISLAND); made++;
    }
    return made;
}

#include "v9world.c"
/* everything after the terrain for the region at RX0,RY0; each region gets its own random stream */
static void genExtrasRegion(uint32_t seed) {
    uint32_t rs = seed ^ (uint32_t)(RX0 * 2654435761u + RY0 * 40503u);
    genCaves(rs);
    genVillages(rs, 4);
    genIslands(rs, 6);
    genV9(rs);
}

/* ---------------- save migration from v5 (game version 4.x) ---------------- */
typedef struct { uint8_t item, cnt; uint16_t dur; } SlotV5;
typedef struct { uint8_t type, face, tame, seed; float x, y, vx, vy, hp, cd, wt, wx, wy, hurt, stuck, scared, hx, hy, anim, atk; } MobV5;
typedef struct { int16_t x, y; uint8_t used, looted; SlotV5 s[18]; } ChestV5;
typedef struct { int16_t x, y; uint8_t type, found; } StructV5;
typedef struct { int16_t x, y; uint8_t used, pad; char owner[16]; SlotV5 s[40]; } GraveV5;
typedef struct {
    uint32_t magic; uint8_t ground[400][400], obj[400][400]; int16_t ohp[400][400];
    float px, py, hp, hunger, thirst, temp, toilet, time;
    int face, day, sel, diff, quest, rain, storm;
    SlotV5 inv[36]; SlotV5 armor, acc; MobV5 mob[180]; ChestV5 chest[128]; StructV5 st[48]; int nst;
    uint32_t rng; float spawnT, animalT, growT, weatherT, traderT; float eff[7]; int stat[16]; uint8_t crafted[124];
    float spawnX, spawnY, bedX, bedY; int hasBed; uint8_t explored[400][50]; GraveV5 graves[16];
} StateV5;
static Slot slotV5(SlotV5 s) { Slot o; memset(&o, 0, sizeof o); o.item = s.item < I_COUNT ? s.item : 0; o.cnt = s.cnt; o.dur = s.dur; return o; }
static void gainXPQuiet(int n);
static void convertV5(StateV5 *o, int v4, StateV7 *T) {
    memset(T, 0, sizeof *T);
    T->magic = MAGIC;
    for (int y = 0; y < 400; y++) { memcpy(T->ground[y], o->ground[y], 400); memcpy(T->obj[y], o->obj[y], 400); memcpy(T->ohp[y], o->ohp[y], 800); }
    T->px = o->px; T->py = o->py; T->hp = o->hp; T->hunger = o->hunger; T->thirst = o->thirst; T->temp = o->temp; T->toilet = o->toilet; T->time = o->time;
    T->face = o->face; T->day = o->day; T->sel = o->sel; T->diff = o->diff; T->rain = o->rain; T->storm = o->storm;
    int q = o->quest; T->quest = q <= 16 ? q : q <= 19 ? q + 1 : 21;
    for (int i = 0; i < 36; i++) T->inv[i] = slotV5(o->inv[i]);
    T->armor = slotV5(o->armor); T->acc = slotV5(o->acc);
    for (int i = 0; i < 180; i++) {
        MobV5 *m = &o->mob[i]; if (!m->type || m->type >= M_TRADER) continue;
        if (MI[m->type].kind != K_ALLY && !(MI[m->type].kind == K_PASSIVE && m->tame)) continue;
        Mob *n = &T->mob[i]; n->type = m->type; n->face = m->face; n->tame = m->tame; n->seed = m->seed; n->x = m->x; n->y = m->y; n->hp = m->hp; n->hx = m->hx; n->hy = m->hy;
    }
    for (int c = 0; c < 128; c++) { ChestV5 *k = &o->chest[c]; T->chest[c].x = k->x; T->chest[c].y = k->y; T->chest[c].used = k->used; T->chest[c].looted = k->looted; for (int i = 0; i < 18; i++) T->chest[c].s[i] = slotV5(k->s[i]); }
    T->nst = o->nst > 48 ? 48 : o->nst;
    for (int k = 0; k < T->nst; k++) { T->st[k].x = o->st[k].x; T->st[k].y = o->st[k].y; T->st[k].type = o->st[k].type; T->st[k].found = o->st[k].found; }
    T->rng = o->rng ? o->rng : 0x1234567; T->spawnT = o->spawnT; T->animalT = o->animalT; T->growT = o->growT; T->weatherT = o->weatherT; T->traderT = o->traderT;
    for (int e = 0; e < 7; e++) T->eff[e] = o->eff[e];
    for (int k = 0; k < 16; k++) T->stat[k] = o->stat[k];
    memcpy(T->crafted, o->crafted, 124);
    if (v4) { T->spawnX = T->px; T->spawnY = T->py; }
    else {
        T->spawnX = o->spawnX; T->spawnY = o->spawnY; T->bedX = o->bedX; T->bedY = o->bedY; T->hasBed = o->hasBed;
        for (int y = 0; y < 400; y++) memcpy(T->explored[y], o->explored[y], 50);
        for (int g = 0; g < 16; g++) { GraveV5 *G = &o->graves[g]; T->graves[g].x = G->x; T->graves[g].y = G->y; T->graves[g].used = G->used; memcpy(T->graves[g].owner, G->owner, 16); for (int i = 0; i < 40; i++) T->graves[g].s[i] = slotV5(G->s[i]); }
    }
    T->level = 1; T->stoneThinned = 0;
    T->v9done = 0; T->reserved[0] = 0x4D355635;   /* marker: needs caves, villages and islands after conversion */
}
