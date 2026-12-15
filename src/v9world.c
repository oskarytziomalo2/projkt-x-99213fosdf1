/* ================= v9 world: fruit trees, dungeons, pirate ships, wrecks, sea caves ================= */
static int isFruitTree(int o) { return o == O_APPLETREE || o == O_CHERRYTREE || o == O_GRAPEVINE; }
#define FRUIT_RIPE 180
/* greenhouse heaters: list rebuilt during every growth tick (one tick of lag is fine) */
static int16_t ghX[64], ghY[64], ghN, ghNextX[64], ghNextY[64], ghNextN;
static int nearGreenhouse(int x, int y) { for (int k = 0; k < ghN; k++) if (abs(ghX[k] - x) <= 5 && abs(ghY[k] - y) <= 5) return 1; return 0; }
static void ghNote(int x, int y) { if (ghNextN < 64) { ghNextX[ghNextN] = (int16_t)x; ghNextY[ghNextN] = (int16_t)y; ghNextN++; } }
static void ghSwap(void) { memcpy(ghX, ghNextX, sizeof ghX); memcpy(ghY, ghNextY, sizeof ghY); ghN = ghNextN; ghNextN = 0; }
static void growFruit(int x, int y, int inc, float sg) {
    int16_t *h = &S.ohp[y][x];
    if (y < SURF && sg < 1 && !nearGreenhouse(x, y) && frand() > sg * 0.5f) return;   /* winter: almost no growth outside a greenhouse */
    if (*h < 0) { *h += inc; if (*h > 0) *h = 0; return; }       /* sapling stage */
    if (*h < FRUIT_RIPE) *h += inc;
}

static void genFruitTrees(uint32_t seed) {
    for (int y = (RY0 > 3 ? RY0 : 3); y < (RY1 < SURF - 3 ? RY1 : SURF - 3); y++) for (int x = (RX0 > 3 ? RX0 : 3); x < (RX1 < WW - 3 ? RX1 : WW - 3); x++) {
        if (S.obj[y][x] != O_NONE) continue;
        int g = S.ground[y][x]; uint32_t h = hash2(x, y, seed + 1201) & 0xffff;
        if ((g == G_GRASS || g == G_FOREST) && h < 200) S.obj[y][x] = O_APPLETREE;
        else if (g == G_GRASS && h < 320) S.obj[y][x] = O_CHERRYTREE;
        else if ((g == G_SAVANNA || g == G_GRASS) && h > 0xff60) S.obj[y][x] = O_GRAPEVINE;
        else continue;
        S.ohp[y][x] = (int16_t)(hash2(x, y, 9) % 180);
    }
}

/* carve directly in the cave layer (after genCaves has written the world) */
static void caveCarve(int x, int y, int r) {
    for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) {
        int xx = x + i, yy = y + j;
        if (xx < 3 || yy < CAVE0 + 3 || xx >= WW - 3 || yy >= WH - 3) continue;
        int o = S.obj[yy][xx];
        if (o == O_DWALL || o == O_VAULTDOOR || o == O_ARROWTRAP || o == O_CAVEUP) continue;
        if (S.ground[yy][xx] == G_LAVA || S.ground[yy][xx] == G_DUNGEON) continue;
        if (o == O_CAVEROCK || isOreRock(o) || o == O_WEB) S.obj[yy][xx] = O_NONE;
    }
}
static void caveTunnel(int x0, int y0, int x1, int y1, uint32_t seed) {
    float x = x0, y = y0; int steps = 0;
    while ((fabsf(x - x1) > 1.5f || fabsf(y - y1) > 1.5f) && steps++ < 3000) {
        uint32_t h = hash2(steps, (int)x * 7 + (int)y, seed);
        float a = atan2f(y1 - y, x1 - x); if ((h & 255) < 80) a += ((int)((h >> 8) & 255) - 128) / 70.f;
        x += cosf(a); y += sinf(a); caveCarve((int)x, (int)y, 1);
    }
}

/* ---------------- dungeons ---------------- */
#define DGN 4          /* rooms per side */
#define DRS 8          /* room pitch (7 floor + 1 wall) */
static void buildDungeon(int ox, int oy, uint32_t seed, int idx) {
    int W = DGN * DRS + 1;
    for (int j = 0; j < W; j++) for (int i = 0; i < W; i++) {
        int x = ox + i, y = oy + j;
        int wall = (i % DRS == 0) || (j % DRS == 0);
        S.ground[y][x] = G_DUNGEON; S.ohp[y][x] = 0;
        S.obj[y][x] = wall ? O_DWALL : O_NONE;
    }
    /* maze over rooms (DFS) */
    int vis[DGN][DGN] = {{0}}, stk[DGN * DGN][2], sp = 0, ex = 0, ey = DGN - 1;
    vis[ey][ex] = 1; stk[sp][0] = ex; stk[sp][1] = ey; sp++;
    int dist[DGN][DGN]; memset(dist, 0, sizeof dist);
    while (sp) {
        int cx = stk[sp - 1][0], cy = stk[sp - 1][1];
        int dirs[4], nd = 0; static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
        for (int d = 0; d < 4; d++) { int nx = cx + DX[d], ny = cy + DY[d]; if (nx >= 0 && ny >= 0 && nx < DGN && ny < DGN && !vis[ny][nx]) dirs[nd++] = d; }
        if (!nd) { sp--; continue; }
        int d = dirs[hash2(cx * 9 + cy, sp, seed) % nd], nx = cx + DX[d], ny = cy + DY[d];
        /* open a 2-wide doorway in the shared wall */
        int wx = d == 0 ? (cx + 1) * DRS : d == 1 ? cx * DRS : cx * DRS + 3, wy = d == 2 ? (cy + 1) * DRS : d == 3 ? cy * DRS : cy * DRS + 3;
        for (int k = 0; k < 2; k++) { int xx = ox + wx + (d >= 2 ? k : 0), yy = oy + wy + (d < 2 ? k : 0); S.obj[yy][xx] = O_NONE; }
        vis[ny][nx] = 1; dist[ny][nx] = dist[cy][cx] + 1; stk[sp][0] = nx; stk[sp][1] = ny; sp++;
    }
    /* vault = farthest room; its doorways become vault gates */
    int vx = 0, vy = 0; for (int j = 0; j < DGN; j++) for (int i = 0; i < DGN; i++) if (dist[j][i] > dist[vy][vx]) { vx = i; vy = j; }
    int rx0 = ox + vx * DRS, ry0 = oy + vy * DRS;
    for (int k = 1; k < DRS; k++) {
        int pts[4][2] = {{rx0 + k, ry0}, {rx0 + k, ry0 + DRS}, {rx0, ry0 + k}, {rx0 + DRS, ry0 + k}};
        for (int q = 0; q < 4; q++) { int xx = pts[q][0], yy = pts[q][1]; if (xx > ox && yy > oy && xx < ox + W - 1 && yy < oy + W - 1 && S.obj[yy][xx] == O_NONE) S.obj[yy][xx] = O_VAULTDOOR; }
    }
    placeChest(rx0 + 2, ry0 + 2, SR_DUNGEON); placeChest(rx0 + 5, ry0 + 2, SR_DUNGEON);
    setO(rx0 + 1, ry0 + 1, O_TORCH); setO(rx0 + 6, ry0 + 1, O_TORCH);
    /* entrance on the outer wall of room (0, DGN-1) + tunnel to the caves */
    int enx = ox, eny = oy + (DGN - 1) * DRS + 3;
    S.obj[eny][enx] = O_NONE; S.obj[eny + 1][enx] = O_NONE;
    int bx = -1, by = -1; float bd = 1e9f;
    for (int t = 0; t < 4000; t++) { int x = enx - 40 + (int)(hash2(t, 1, seed) % 40), y = eny - 20 + (int)(hash2(t, 2, seed) % 40);
        if (x < 4 || y < CAVE0 + 4 || y >= WH - 4) continue; if (S.obj[y][x] == O_NONE && S.ground[y][x] == G_CAVE) { float d = hypotf(x - enx, y - eny); if (d < bd && d > 4) { bd = d; bx = x; by = y; } } }
    if (bx >= 0) caveTunnel(enx - 1, eny, bx, by, seed + 5);
    else for (int k = 1; k < 6; k++) caveCarve(enx - k, eny, 1);
    /* rooms: levers, traps, urns, secret */
    int levers = 0, secretDone = 0;
    for (int ry = 0; ry < DGN; ry++) for (int rxx = 0; rxx < DGN; rxx++) {
        if (rxx == vx && ry == vy) continue;
        int x0 = ox + rxx * DRS, y0 = oy + ry * DRS; uint32_t h = hash2(rxx, ry, seed + 77);
        if (levers < 3 && (h % 3 == 0 || (DGN * DGN - (ry * DGN + rxx)) <= 3 - levers + 1) && !(rxx == 0 && ry == DGN - 1)) { setO(x0 + 4, y0 + 4, O_LEVER); S.ohp[y0 + 4][x0 + 4] = 0; levers++; }
        for (int k = 0; k < 3; k++) { int tx = x0 + 1 + (int)(hash2(k, h, seed) % 6), ty = y0 + 1 + (int)(hash2(k, h + 1, seed) % 6); if (S.obj[ty][tx] == O_NONE) S.obj[ty][tx] = O_SPIKETRAP; }
        for (int k = 0; k < 2; k++) { int tx = x0 + 1 + (int)(hash2(k, h + 3, seed) % 6), ty = y0 + 1 + (int)(hash2(k, h + 4, seed) % 6); if (S.obj[ty][tx] == O_NONE) S.obj[ty][tx] = O_URN; }
        if (S.obj[y0 + 1][x0 + 1] == O_NONE) setO(x0 + 1, y0 + 1, O_TORCH);
        { int ty = y0 + 2 + (int)(h % 4); if (S.obj[ty][x0] == O_DWALL) S.obj[ty][x0] = O_ARROWTRAP; }
        if (h % 3 != 0) { int tx = x0 + 2 + (int)((h >> 3) % 4); if (S.obj[y0][tx] == O_DWALL) S.obj[y0][tx] = O_ARROWTRAP; }
        if (!secretDone && ry == 0 && rxx == DGN - 1) {   /* secret corner room: cracked wall + chest */
            for (int k = 1; k < DRS; k++) { if (S.obj[y0 + DRS][x0 + k] == O_NONE) S.obj[y0 + DRS][x0 + k] = O_DWALL; if (S.obj[y0 + k][x0] == O_NONE) S.obj[y0 + k][x0] = O_DWALL; }
            S.obj[y0 + DRS][x0 + 3] = O_DCRACK; placeChest(x0 + 4, y0 + 3, SR_DUNGEON); secretDone = 1;
        }
    }
    while (levers < 3) { int rx = 1 + levers, ry = 0; int x0 = ox + rx * DRS, y0 = oy + ry * DRS; if (!(rx == vx && ry == vy)) { setO(x0 + 4, y0 + 5, O_LEVER); } levers++; }
    int id = addStruct(ox + W / 2, oy + W / 2, SR_DUNGEON);
    if (id >= 0) { S.st[id].data = 0; S.st[id].pad = (uint8_t)(vy * DGN + vx); }
    (void)idx;
    (void)rx0;
}
static int dungeonAt(int x, int y) {
    int W = DGN * DRS + 1;
    for (int k = 0; k < S.nst; k++) if (S.st[k].type == SR_DUNGEON && abs(S.st[k].x - x) <= W / 2 + 1 && abs(S.st[k].y - y) <= W / 2 + 1) return k;
    return -1;
}
static void genDungeons(uint32_t seed, int want) {
    int W = DGN * DRS + 1, made = 0;
    for (int t = 0; t < 6000 && made < want; t++) {
        int ox = RX0 + 10 + (int)(hash2(t, 61, seed) % (RS - W - 20)), oy = CAVE0 + RY0 + 10 + (int)(hash2(t, 62, seed) % (RS - W - 20));
        int ok = 1;
        for (int k = 0; k < S.nst && ok; k++) if (S.st[k].y >= CAVE0 && abs(S.st[k].x - (ox + W / 2)) < W + 12 && abs(S.st[k].y - (oy + W / 2)) < W + 12) ok = 0;
        for (int j = -2; j < W + 2 && ok; j += 3) for (int i = -2; i < W + 2 && ok; i += 3) { int o = S.obj[oy + j][ox + i]; if (o == O_CAVEUP || S.ground[oy + j][ox + i] == G_LAVA) ok = 0; }
        if (!ok) continue;
        buildDungeon(ox, oy, seed + t, made); made++;
    }
}

/* ---------------- sea: pirate ships, wrecks, sea caves ---------------- */
static void buildShip(int cx, int cy) {
    for (int j = -3; j <= 3; j++) for (int i = -8; i <= 8; i++) {
        float e = (i * i) / 64.f + (j * j) / 10.f; if (e > 1.0f) continue;
        int x = cx + i, y = cy + j; S.ground[y][x] = G_FLOOR; S.obj[y][x] = O_NONE;
        if (e > 0.72f) S.obj[y][x] = O_FENCE;
    }
    setO(cx - 3, cy, O_MAST); setO(cx + 3, cy, O_MAST);
    S.obj[cy + 3][cx] = O_NONE; S.obj[cy - 3][cx] = O_NONE;   /* gangways */
    placeChest(cx + 6, cy, SR_SHIP); setO(cx - 6, cy, O_BARREL); setO(cx + 6, cy - 1, O_TORCH);
    addStruct(cx, cy, SR_SHIP);
}
static void genSea(uint32_t seed) {
    int ships = 0, wrecks = 0, grottos = 0;
    for (int t = 0; t < 40000 && ships < 3; t++) {
        int x = RX0 + 14 + (int)(hash2(t, 71, seed) % (RS - 28)), y = RY0 + 10 + (int)(hash2(t, 72, seed) % (RS - 20));
        int ok = 1; for (int j = -6; j <= 6 && ok; j++) for (int i = -12; i <= 12 && ok; i++) if (!inW(x + i, y + j) || S.ground[y + j][x + i] != G_DEEP) ok = 0;
        for (int k = 0; k < S.nst && ok; k++) if (S.st[k].y < SURF && abs(S.st[k].x - x) + abs(S.st[k].y - y) < 60) ok = 0;
        if (ok) { buildShip(x, y); ships++; }
    }
    for (int t = 0; t < 40000 && wrecks < 5; t++) {
        int x = RX0 + 6 + (int)(hash2(t, 73, seed) % (RS - 12)), y = RY0 + 6 + (int)(hash2(t, 74, seed) % (RS - 12));
        int ok = 1, land = 0; for (int j = -3; j <= 3 && ok; j++) for (int i = -4; i <= 4 && ok; i++) { int g = S.ground[y + j][x + i]; if (g != G_WATER && g != G_DEEP) { if (abs(i) > 2 || abs(j) > 2) land++; else ok = 0; } }
        if (!ok || S.ground[y][x] != G_WATER) continue;
        for (int k = 0; k < S.nst && ok; k++) if (S.st[k].y < SURF && abs(S.st[k].x - x) + abs(S.st[k].y - y) < 40) ok = 0;
        if (!ok) continue;
        for (int j = -2; j <= 2; j++) for (int i = -3; i <= 3; i++) if ((hash2(x + i, y + j, seed) & 3) == 0 && S.obj[y + j][x + i] == O_NONE) S.obj[y + j][x + i] = O_WRECK;
        S.obj[y][x] = O_NONE; placeChest(x, y, SR_WRECK); addStruct(x, y, SR_WRECK); wrecks++;
    }
    /* sea caves: an entrance on some islands, tunnelled to the nearest cave entrance */
    for (int k = 0; k < S.nst && grottos < 1; k++) {
        if (S.st[k].type != SR_ISLAND) continue;
        if (S.st[k].x < RX0 || S.st[k].x >= RX1 || S.st[k].y < RY0 || S.st[k].y >= RY1) continue;
        int x = S.st[k].x + 2, y = S.st[k].y + 1;
        if (!inW(x, y) || !walkGround(S.ground[y][x])) continue;
        S.obj[y][x] = O_CAVEDOWN; S.obj[y + 1][x] = O_NONE; if (!walkGround(S.ground[y + 1][x])) S.ground[y + 1][x] = G_SAND;
        int wy = y + CAVE0;
        for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) { S.obj[wy + j][x + i] = O_NONE; S.ground[wy + j][x + i] = G_CAVE; }
        S.obj[wy][x] = O_CAVEUP;
        placeChest(x + 2, wy - 1, SR_ISLAND);
        int bx = -1, by = -1; float bd = 1e9f;
        for (int yy = RY0; yy < RY1; yy++) for (int xx = RX0; xx < RX1; xx++) if (S.obj[yy + CAVE0][xx] == O_CAVEUP && (xx != x || yy != y)) { float d = hypotf(xx - x, yy - y); if (d < bd) { bd = d; bx = xx; by = yy; } }
        if (bx >= 0) caveTunnel(x, wy + 1, bx, by + CAVE0 + 1, seed + k);
        grottos++;
    }
}
static void genV9(uint32_t seed) {
    genFruitTrees(seed);
    genDungeons(seed, 3);
    genSea(seed);
    S.v9done = 1;
}
