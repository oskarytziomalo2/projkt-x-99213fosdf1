/* world generation, textures, inventory, chests, save/load */

static float vnoise(float x, float y, uint32_t seed) {
    int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    float a = (hash2(ix, iy, seed) & 0xffff) / 65535.f, b = (hash2(ix + 1, iy, seed) & 0xffff) / 65535.f;
    float c = (hash2(ix, iy + 1, seed) & 0xffff) / 65535.f, d = (hash2(ix + 1, iy + 1, seed) & 0xffff) / 65535.f;
    float ab = a + (b - a) * fx, cd = c + (d - c) * fx;
    return ab + (cd - ab) * fy;
}
static float fbm(float x, float y, uint32_t seed) {
    return vnoise(x, y, seed) * 0.5f + vnoise(x * 2.1f, y * 2.1f, seed + 7) * 0.28f + vnoise(x * 4.3f, y * 4.3f, seed + 13) * 0.14f + vnoise(x * 8.7f, y * 8.7f, seed + 21) * 0.08f;
}


static int chestNew(int x, int y);
static int structTypeAt(int g, float r) {
    switch (g) {
    case G_GRASS: return r < 0.45f ? SR_CABIN : r < 0.8f ? SR_RUINS : SR_CAMP;
    case G_FOREST: return r < 0.55f ? SR_CABIN : r < 0.8f ? SR_CAMP : SR_RUINS;
    case G_DESERT: return r < 0.6f ? SR_TEMPLE : SR_RUINS;
    case G_SWAMP: return SR_SWAMPHUT;
    case G_STONE: return SR_MINE;
    case G_SNOW: return r < 0.5f ? SR_CABIN : SR_CAMP;
    case G_JUNGLE: return r < 0.55f ? SR_TEMPLE : SR_RUINS;
    case G_SAVANNA: return r < 0.6f ? SR_CAMP : SR_RUINS;
    }
    return -1;
}
typedef struct { int item, mn, mx, ch; } Loot;
static const Loot LOOT[NSTRUCT_T][14] = {
    {{I_BREAD,1,3,60},{I_APPLE,2,4,50},{I_SEEDS,3,6,40},{I_TORCH,3,6,60},{I_COAL,2,5,40},{I_PICK2,1,1,20},{I_AXE2,1,1,20},{I_SWORD2,1,1,15},
     {I_BANDAGE,1,2,40},{I_CARROT,2,4,30},{I_BUCKET,1,1,12},{I_EMERALD,1,2,35},{I_WOOL,2,3,30},{I_POTATO,2,4,30}},
    {{I_IRON,2,4,50},{I_GOLD,1,3,35},{I_EMERALD,1,3,55},{I_ARROW,6,12,50},{I_BONE,2,5,40},{I_POT_HEAL,1,1,25},{I_SWORD3,1,1,10},{I_ARMOR1,1,1,15},
     {I_DIAMOND,1,1,10},{I_BOTTLE,1,3,30},{I_BOW,1,1,15}},
    {{I_GOLD,3,6,80},{I_EMERALD,2,5,85},{I_DIAMOND,1,2,40},{I_POT_STR,1,1,30},{I_POT_SPEED,1,1,30},{I_ACC_WIND,1,1,9},{I_ACC_FIRE,1,1,9},
     {I_BANDAGE,1,3,40},{I_GOLEMCORE,1,1,5},{I_ARMOR3,1,1,10},{I_BONE,2,4,50}},
    {{I_BOTTLE,2,4,70},{I_POT_HEAL,1,2,40},{I_POT_NIGHT,1,1,35},{I_POT_REGEN,1,1,30},{I_SHROOMG,2,4,60},{I_SLIMEBALL,1,3,50},{I_MUSHROOM,2,4,50},
     {I_EMERALD,1,2,45},{I_ACC_OWL,1,1,10},{I_SUGAR,1,3,30}},
    {{I_COAL,4,8,80},{I_IRONORE,3,6,70},{I_GOLDORE,1,3,40},{I_PICK3,1,1,15},{I_TORCH,4,8,70},{I_DIAMOND,1,1,15},{I_LANTERN,1,1,20},{I_BREAD,1,2,40},
     {I_EMERALD,1,2,30},{I_SHOVEL,1,1,20}},
    {{I_COOKED,2,4,60},{I_BANDAGE,1,2,40},{I_ARROW,4,10,50},{I_BOW,1,1,20},{I_LEATHER,2,4,50},{I_STRING,1,3,40},{I_EMERALD,1,1,30},{I_SKIN_E,1,1,25},
     {I_FUR,1,3,30},{I_ROD,1,1,20}},
    {{I_IRON,2,5,70},{I_GOLD,1,2,40},{I_BREAD,2,4,60},{I_EMERALD,2,4,60},{I_SADDLE,1,1,25},{I_ARROW,6,12,40},{I_COAL,3,6,50},{I_SWORD3,1,1,10},{I_SEEDS,3,6,40}},
    {{I_DIAMOND,2,4,80},{I_EMERALD,4,8,90},{I_RUBY,1,2,50},{I_AMETHYST,2,4,60},{I_GOLD,3,6,70},{I_POT_REGEN,1,2,40},{I_ACC_SEA,1,1,25},{I_GOLEMCORE,1,1,15},
     {I_COCONUT,2,4,60},{I_SWORD4,1,1,20}},
    {{I_DIAMOND,1,3,60},{I_GOLD,2,5,70},{I_AMETHYST,2,5,70},{I_RUBY,1,1,30},{I_OBSIDIAN,1,3,40},{I_POT_NIGHT,1,2,50},{I_TORCH,6,12,70},{I_PICK3,1,1,20},
     {I_EMERALD,2,4,50},{I_ARMOR3,1,1,12}},
    {{I_STRING,6,12,100},{I_SPIDEREGG,1,2,80},{I_BONE,3,6,80},{I_RUBY,1,2,40},{I_AMETHYST,1,3,50},{I_POT_HEAL,1,2,40}},
    {{I_DIAMOND,2,5,90},{I_GOLD,4,9,100},{I_RUBY,1,3,60},{I_EMERALD,4,9,90},{I_STARMETAL,1,2,40},{I_SWORD4,1,1,30},{I_ARMOR4,1,1,20},
     {I_POT_STR,1,2,50},{I_TREASUREMAP,1,1,40},{I_ACC_LIFE,1,1,15}},
    {{I_GOLD,3,7,100},{I_EMERALD,3,7,90},{I_DIAMOND,1,2,50},{I_TREASUREMAP,1,1,60},{I_RAWMEAT,2,4,50},{I_ARROW,8,16,60},{I_SWORD3,1,1,30},{I_SEACHEST,1,1,50}},
    {{I_GOLD,1,4,80},{I_EMERALD,1,3,60},{I_SEACHEST,1,2,60},{I_ROD2,1,1,25},{I_SHELL,2,4,70},{I_TREASUREMAP,1,1,30},{I_WOOD,4,8,60}},
    {{I_ARROW,8,16,80},{I_BOW,1,1,35},{I_IRON,2,4,60},{I_ARMOR1,1,1,25},{I_SWORD3,1,1,20},{I_TORCH,4,8,60},{I_BANDAGE,1,3,50},{I_EMERALD,1,3,50},{I_LANTERN,1,1,20}},
    {{I_WHEAT,4,8,80},{I_SEEDS,4,8,80},{I_CARROT,2,5,60},{I_POTATO,2,5,60},{I_BREAD,2,4,60},{I_EGG,2,4,50},{I_HOE,1,1,30},{I_SADDLE,1,1,15},{I_APPLE,2,4,50},{I_EMERALD,1,2,35}},
    {{I_BONE,4,8,90},{I_CANDLE,1,3,60},{I_GOLD,2,4,50},{I_POT_NIGHT,1,1,40},{I_ACC_OWL,1,1,8},{I_SWORD3,1,1,15},{I_EMERALD,1,3,50},{I_SEGG_ZOMBIE,1,1,10}},
    {{I_COCONUT,2,4,70},{I_BUCKET_W,1,1,40},{I_GOLD,2,5,60},{I_CACTUSF,2,4,50},{I_POT_SPEED,1,1,30},{I_EMERALD,2,4,60},{I_DIAMOND,1,1,15},{I_ROD2,1,1,20}},
    {{I_MANADUST,3,6,90},{I_AMETHYST,2,4,70},{I_CRYSTAL,1,2,50},{I_POT_MANA,1,2,50},{I_MANACRYSTAL,1,1,15},{I_CANDLE,2,4,50},{I_EMERALD,2,4,50},{I_WAND_FIRE,1,1,8},{I_WAND_ICE,1,1,8}},
    {{I_SAPLING,2,4,70},{I_APPLESAP,1,2,40},{I_CHERRYSAP,1,2,40},{I_GRAPESEED,1,3,40},{I_DYE1,1,3,40},{I_DYE3,1,3,40},{I_PLANTPOT,1,2,40},{I_EMERALD,1,3,50}},
    /* 6.4: castle, bandit camp, fishing village */
    {{I_GOLD,3,6,90},{I_IRON,3,6,80},{I_EMERALD,3,6,80},{I_DIAMOND,1,2,45},{I_ARMOR3,1,1,30},{I_SWORD4,1,1,20},{I_POT_STR,1,1,40},{I_BREAD,2,4,60},{I_ARROW,8,16,60},{I_CANDLE,2,4,50}},
    {{I_EMERALD,2,5,90},{I_GOLD,2,4,70},{I_COOKED,2,4,70},{I_ARROW,6,12,60},{I_BOW,1,1,25},{I_LEATHER,2,4,60},{I_TORCH,4,8,60},{I_SADDLE,1,1,15},{I_BANDAGE,1,3,50}},
    {{I_FISH,3,6,90},{I_SALMON,1,3,60},{I_ROD,1,1,40},{I_ROD2,1,1,15},{I_STRING,2,4,60},{I_SHELL,2,4,60},{I_BREAD,1,3,50},{I_EMERALD,1,2,40},{I_WORM,3,6,50}},
};
static void lootEnchant(Slot *s);
static int isValuableLoot(int it) {
    switch (it) { case I_DIAMOND: case I_RUBY: case I_STARMETAL: case I_SWORD3: case I_SWORD4: case I_ARMOR3: case I_ARMOR4: case I_PICK3: case I_GOLEMCORE:
        case I_ACC_SEA: case I_ACC_LIFE: case I_ACC_OWL: case I_WAND_FIRE: case I_WAND_ICE: case I_MANACRYSTAL: case I_TREASUREMAP: case I_POT_STR: case I_AMETHYST: case I_GOLD: case I_EMERALD: case I_SADDLE: return 1; }
    return 0;
}
static void fillChest(int c, int type) {
    int k = 0, rare = 0, hard = type == SR_TEMPLE || type == SR_DUNGEON || type == SR_SHIP || type == SR_CASTLE || type == SR_ISLAND || type == SR_NEST;
    for (int i = 0; i < 14 && LOOT[type][i].item; i++) {
        const Loot *L = &LOOT[type][i];
        /* 6.4: valuable things are rarer and fewer (more in hard, guarded places) */
        int val = isValuableLoot(L->item), ch = L->ch;
        if (val) { ch = ch * (hard ? 65 : 35) / 100; if (rare >= (hard ? 3 : 1)) ch = 0; }
        if (irand(1, 100) <= ch && k < 18) {
            int n = irand(L->mn, L->mx), it = L->item;
            if (val) { n = (n + 1) / 2; if (n < 1) n = 1; rare++; }
            S.chest[c].s[k].item = it; S.chest[c].s[k].cnt = n > IT[it].stack ? IT[it].stack : n; S.chest[c].s[k].dur = maxDur(it);
            if (type == SR_ISLAND || type == SR_CAVE || type == SR_TEMPLE || type == SR_DUNGEON || type == SR_SHIP) lootEnchant(&S.chest[c].s[k]);
            k++;
        }
    }
    if (k == 0) { S.chest[c].s[0].item = I_EMERALD; S.chest[c].s[0].cnt = 1; }
}
static void setO(int x, int y, int o) { if (inW(x, y)) { S.obj[y][x] = o; S.ohp[y][x] = OB[o].hp; } }
static void setG(int x, int y, int g) { if (inW(x, y)) S.ground[y][x] = g; }
static void placeChest(int x, int y, int type) { setO(x, y, O_CHEST); int c = chestNew(x, y); if (c >= 0) fillChest(c, type); }
static void buildStruct(int type, int x0, int y0) {
    int W = type == SR_TEMPLE ? 9 : type == SR_SWAMPHUT || type == SR_CAMP || type == SR_MINE ? 5 : 7, H = type == SR_TEMPLE ? 9 : type == SR_CABIN ? 6 : W;
    for (int j = -1; j <= H; j++) for (int i = -1; i <= W; i++) if (inW(x0 + i, y0 + j)) { S.obj[y0 + j][x0 + i] = O_NONE; if (!walkGround(S.ground[y0 + j][x0 + i])) S.ground[y0 + j][x0 + i] = G_GRASS; }
    int cx = x0 + W / 2;
    if (type == SR_CABIN || type == SR_SWAMPHUT) {
        for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
            int edge = i == 0 || j == 0 || i == W - 1 || j == H - 1;
            setG(x0 + i, y0 + j, G_FLOOR);
            if (edge && !(j == H - 1 && x0 + i == cx) && frand() > 0.12f) setO(x0 + i, y0 + j, O_WALLW);
        }
        setO(cx, y0 + H - 1, O_DOOR);
        if (type == SR_CABIN) { setO(x0 + 1, y0 + 1, O_BED); setO(x0 + W - 2, y0 + 1, O_TABLE); setO(x0 + W - 3, y0 + 1, O_CHAIR); placeChest(x0 + 1, y0 + H - 2, SR_CABIN); setO(cx, y0 + H + 1, O_CAMPFIRE); cabinFurnish(x0, y0); }
        else { setO(x0 + 1, y0 + 1, O_CAULDRON); placeChest(x0 + W - 2, y0 + 1, SR_SWAMPHUT); setO(x0 + W - 2, y0 + H - 2, O_TORCH); }
    } else if (type == SR_RUINS) {
        for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
            int edge = i == 0 || j == 0 || i == W - 1 || j == H - 1;
            if (edge && frand() > 0.38f) setO(x0 + i, y0 + j, O_WALLS);
            else if (!edge && frand() < 0.12f) setO(x0 + i, y0 + j, O_ROCK);
            else if (!edge) setG(x0 + i, y0 + j, G_STONE);
        }
        placeChest(cx, y0 + H / 2, SR_RUINS); setO(cx + 1, y0 + H / 2, O_BONES);
    } else if (type == SR_TEMPLE) {
        for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
            int edge = i == 0 || j == 0 || i == W - 1 || j == H - 1;
            setG(x0 + i, y0 + j, G_STONE);
            if (edge && !(j == H - 1 && abs(x0 + i - cx) <= 0)) setO(x0 + i, y0 + j, (i + j) % 3 ? O_BRICKW : O_WALLS);
        }
        for (int i = -1; i <= 1; i++) setO(cx + i, y0 + H - 3, O_SPIKES);
        setO(x0 + 1, y0 + 1, O_LAMP); setO(x0 + W - 2, y0 + 1, O_LAMP);
        placeChest(cx - 1, y0 + 2, SR_TEMPLE); placeChest(cx + 1, y0 + 2, SR_TEMPLE); setO(cx, y0 + 2, O_BONES);
    } else if (type == SR_MINE) {
        for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) setG(x0 + i, y0 + j, G_STONE);
        setO(x0, y0, O_FENCE); setO(x0 + W - 1, y0, O_FENCE); setO(x0, y0 + H - 1, O_FENCE); setO(x0 + W - 1, y0 + H - 1, O_FENCE);
        setO(x0 + 1, y0 + 1, O_TORCH); setO(x0 + W - 2, y0 + H - 2, O_TORCH);
        placeChest(cx, y0 + 1, SR_MINE); setO(cx, y0 + 3, O_WORKBENCH);
        for (int k = 0; k < 6; k++) { int ox = x0 - 1 + irand(0, W + 1), oy = y0 - 1 + irand(0, H + 1); if (inW(ox, oy) && !S.obj[oy][ox]) setO(ox, oy, frand() < 0.5f ? O_IRON : O_COAL); }
    } else if (type == SR_CAMP) {
        setO(cx, y0 + 2, O_CAMPFIRE); setO(x0, y0, O_BED); setO(x0 + W - 1, y0, O_BED);
        placeChest(x0 + W - 1, y0 + H - 1, SR_CAMP);
        for (int i = 0; i < W; i++) if (frand() < 0.5f) setO(x0 + i, y0 + H, O_FENCE);
        setO(x0, y0 + H - 1, O_TORCH);
    }
}

static int mapExists(void) {
    for (int i = 0; i < 36; i++) if (INV(i).item == I_MAP) return 1;
    for (int c = 0; c < MAXCHEST; c++) if (S.chest[c].used) for (int i = 0; i < 18; i++) if (S.chest[c].s[i].item == I_MAP) return 1;
    for (int g = 0; g < MAXGRAVE; g++) if (S.graves[g].used) for (int i = 0; i < 40; i++) if (S.graves[g].s[i].item == I_MAP) return 1;
    return 0;
}
static void placeMap(void) {
    if (mapExists()) return;
    int cand[MAXCHEST], n = 0, temples = 0;
    for (int c = 0; c < MAXCHEST; c++) if (S.chest[c].used && !S.chest[c].looted) {
        int x = S.chest[c].x, y = S.chest[c].y, temple = 0;
        if (hypotf(x - S.spawnX, y - S.spawnY) < 40) continue;
        for (int k = 0; k < S.nst; k++) if (S.st[k].type == SR_TEMPLE && abs(S.st[k].x - x) < 8 && abs(S.st[k].y - y) < 8) temple = 1;
        if (temple && !temples) { n = 0; temples = 1; }
        if (temple || !temples) cand[n++] = c;
    }
    if (!n) for (int c = 0; c < MAXCHEST; c++) if (S.chest[c].used) cand[n++] = c;
    if (!n) return;
    int c = cand[rnd() % n];
    for (int i = 0; i < 18; i++) if (!S.chest[c].s[i].item) { S.chest[c].s[i].item = I_MAP; S.chest[c].s[i].cnt = 1; return; }
    S.chest[c].s[17].item = I_MAP; S.chest[c].s[17].cnt = 1;
}
static int isExplored(int x, int y) { return inW(x, y) && (S.explored[y][x >> 3] >> (x & 7) & 1); }
static void exploreAround(float px_, float py_, int r) {
    int cx = (int)px_, cy = (int)py_;
    for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) if (i * i + j * j <= r * r && inW(cx + i, cy + j)) S.explored[cy + j][(cx + i) >> 3] |= 1 << ((cx + i) & 7);
}
static int graveAt(int x, int y) { for (int i = 0; i < MAXGRAVE; i++) if (S.graves[i].used && S.graves[i].x == x && S.graves[i].y == y) return i; return -1; }
static int graveNew(int x, int y, const char *owner) {
    int best = -1;
    for (int i = 0; i < MAXGRAVE; i++) if (!S.graves[i].used) { best = i; break; }
    if (best < 0) { best = 0; if (S.obj[S.graves[0].y][S.graves[0].x] == O_GRAVE) S.obj[S.graves[0].y][S.graves[0].x] = O_NONE; }
    memset(&S.graves[best], 0, sizeof(Grave)); S.graves[best].used = 1; S.graves[best].x = x; S.graves[best].y = y;
    snprintf(S.graves[best].owner, 16, "%s", owner);
    return best;
}
/* find a free walkable tile near (x,y) for a grave */
static int freeTileNear(int x, int y, int *ox, int *oy) {
    for (int r = 0; r < 8; r++) for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) {
        int tx = x + i, ty = y + j;
        if (inW(tx, ty) && walkGround(S.ground[ty][tx]) && (S.obj[ty][tx] == O_NONE || isSoftPlant(S.obj[ty][tx]))) { *ox = tx; *oy = ty; return 1; }
    }
    return 0;
}

/* 5.8: the world is 5x5 regions of RS x RS tiles. A region is generated the first time a player gets close.
   Terrain noise uses absolute coordinates, so neighbouring regions join without seams. */
static int RX0, RY0;   /* origin of the region being generated (surface coordinates) */
#define RX1 (RX0 + RS)
#define RY1 (RY0 + RS)
static float landMask(int x, int y, uint32_t seed) {
    /* continents and oceans instead of one round island; the outer rim of the world is always sea */
    float c = fbm(x / 230.f, y / 230.f, seed + 5);
    float q = (0.72f - c) * 2.4f; if (q < 0.2f) q = 0.2f;
    float ex = (float)(x < WW - 1 - x ? x : WW - 1 - x), ey = (float)(y < SURF - 1 - y ? y : SURF - 1 - y);
    float edge = ex < ey ? ex : ey;
    float dc = hypotf(x - WW / 2, y - SURF / 2);
    if (dc < 260) q *= dc / 260.f;   /* the start area is always land */
    if (S.legacyCenter) {   /* an old island world sits in the middle region: keep a ring of sea around it */
        float ox = x < 2 * RS ? 2 * RS - x : x >= 3 * RS ? x - 3 * RS + 1 : 0, oy = y < 2 * RS ? 2 * RS - y : y >= 3 * RS ? y - 3 * RS + 1 : 0;
        float od = ox > oy ? ox : oy;
        if (od < 70) q += (1 - od / 70.f) * (1 - od / 70.f) * 1.6f;
    }
    if (edge < 140) q += (1 - edge / 140.f) * (1 - edge / 140.f) * 1.4f;
    return q;
}
static void genExtrasRegion(uint32_t seed);
static void genTerrain(uint32_t seed) {
    for (int y = RY0; y < RY1; y++) for (int x = RX0; x < RX1; x++) {
        float q = landMask(x, y, seed);
        float e = fbm(x / 56.f, y / 56.f, seed) + 0.27f - q * 0.62f;
        float lake = fbm(x / 14.f, y / 14.f, seed + 99);
        float m = fbm(x / 30.f, y / 30.f, seed + 55);
        float tn = fbm(x / 140.f, y / 140.f, seed + 11) + (y - SURF / 2) / (float)SURF * 0.30f;
        float myc = fbm(x / 34.f, y / 34.f, seed + 333);
        float r = (hash2(x, y, seed + 3) & 0xffff) / 65535.f;
        float r2 = (hash2(x, y, seed + 4) & 0xffff) / 65535.f;
        uint8_t g, o = O_NONE;
        int swampy = tn >= 0.47f && tn <= 0.64f && m > 0.63f;
        if (e < 0.22f) g = G_DEEP;
        else if (e < 0.29f) g = G_WATER;
        else if (e < 0.325f) g = tn > 0.64f && m < 0.44f ? G_DESERT : G_SAND;
        else if (e > 0.68f) g = G_STONE;
        else if (lake > (swampy ? 0.64f : 0.75f) && e < 0.58f) g = G_WATER;
        else if (!swampy && lake > 0.72f && e < 0.58f) g = tn < 0.38f ? G_SNOW : G_SAND;
        else if (tn < 0.36f) g = G_SNOW;
        else if (tn > 0.64f) g = m > 0.56f ? G_JUNGLE : m > 0.44f ? G_SAVANNA : G_DESERT;
        else if (swampy) g = G_SWAMP;
        else g = m > 0.55f ? G_FOREST : G_GRASS;
        if ((g == G_GRASS || g == G_FOREST) && myc > 0.76f) g = G_MYCEL;
        /* 6.4.3: volcanoes in the mountains, cherry groves in the meadows */
        { float vol = fbm(x / 70.f, y / 70.f, seed + 777), chy = fbm(x / 38.f, y / 38.f, seed + 888);
          if ((g == G_STONE || (e > 0.6f && g != G_WATER && g != G_SNOW)) && vol > 0.7f) g = (vol > 0.79f && e > 0.66f) ? G_LAVA : G_ASH;
          else if ((g == G_GRASS || g == G_FOREST) && chy > 0.75f) g = G_CHERRY; }
        S.ground[y][x] = g;
        switch (g) {
        case G_GRASS:
            if (r < 0.02f) o = O_TREE; else if (r < 0.035f) o = O_BIRCH; else if (r < 0.105f) o = O_GRASS; else if (r < 0.12f) o = O_BUSH;
            else if (r < 0.14f) o = O_FLOWER; else if (r < 0.15f) o = O_FLOWER2; else if (r < 0.154f) o = O_SUNFLOWER; else if (r < 0.162f) o = O_ROCK;
            else if (r < 0.165f) o = O_MUSHROOM; else if (r < 0.1675f) o = O_PUMPKIN; else if (r < 0.1715f) o = O_WILDCARROT; else if (r < 0.1755f) o = O_WILDPOTATO; break;
        case G_FOREST:
            if (r < 0.42f) o = r2 < 0.14f ? O_PINE : r2 < 0.28f ? O_BIRCH : O_TREE; else if (r < 0.44f) o = O_MUSHROOM; else if (r < 0.465f) o = O_BUSH;
            else if (r < 0.515f) o = O_GRASS; else if (r < 0.52f) o = O_ROCK; else if (r < 0.523f) o = O_WILDPOTATO; break;
        case G_SNOW:
            if (r < 0.22f) o = O_PINE; else if (r < 0.25f) o = O_ROCK; else if (r < 0.265f) o = O_ICE; else if (r < 0.27f) o = O_BUSH; else if (r < 0.275f) o = O_COAL; break;
        case G_DESERT:
            if (r < 0.03f) o = O_CACTUS; else if (r < 0.045f) o = O_DEADBUSH; else if (r < 0.057f) o = O_ROCK; else if (r < 0.061f) o = O_BONES; else if (r < 0.064f) o = O_GOLD; break;
        case G_STONE:
            if (r < 0.07f) o = O_ROCK; else if (r < 0.088f) o = O_COAL; else if (r < 0.10f) o = O_IRON;
            else if (r < 0.105f && e > 0.72f) o = O_GOLD; else if (r < 0.108f && e > 0.76f) o = O_DIAMOND; else if (r < 0.111f && e > 0.73f) o = O_EMERALD;
            else if (r < 0.125f) o = O_PINE; else if (r < 0.135f) o = O_GRASS; break;
        case G_SAND:
            if (r < 0.01f) o = O_ROCK; else if (r < 0.025f) o = O_SHELL; else if (r < 0.055f && tn > 0.55f) o = O_PALM; break;
        case G_SWAMP:
            if (r < 0.10f) o = O_WILLOW; else if (r < 0.15f) o = O_REEDS; else if (r < 0.17f) o = O_MUSHROOM; else if (r < 0.23f) o = O_GRASS; else if (r < 0.236f) o = O_SHROOMG; break;
        case G_JUNGLE:
            if (r < 0.30f) o = O_JUNGLETREE; else if (r < 0.38f) o = O_BAMBOO; else if (r < 0.41f) o = O_BUSH; else if (r < 0.47f) o = O_GRASS;
            else if (r < 0.49f) o = O_FLOWER; else if (r < 0.497f) o = r2 < 0.35f ? O_EMERALD : O_ROCK; else if (r < 0.5f) o = O_PUMPKIN; break;
        case G_SAVANNA:
            if (r < 0.025f) o = O_ACACIA; else if (r < 0.125f) o = O_GRASS; else if (r < 0.135f) o = O_DEADBUSH; else if (r < 0.14f) o = O_ROCK; else if (r < 0.143f) o = O_WILDCARROT; break;
        case G_ASH:
            if (r < 0.05f) o = O_OBSIDIAN; else if (r < 0.09f) o = O_ROCK; else if (r < 0.11f) o = O_COAL; else if (r < 0.125f) o = O_DEADBUSH; else if (r < 0.13f) o = O_IRON; else if (r < 0.1335f) o = O_RUBY; else if (r < 0.136f) o = O_GOLD; break;
        case G_CHERRY:
            if (r < 0.16f) o = O_CHERRYTREE; else if (r < 0.26f) o = O_GRASS; else if (r < 0.31f) o = O_FLOWER2; else if (r < 0.34f) o = O_FLOWER; else if (r < 0.35f) o = O_BUSH; break;
        case G_MYCEL:
            if (r < 0.12f) o = O_BIGSHROOM; else if (r < 0.18f) o = O_SHROOMG; else if (r < 0.22f) o = O_MUSHROOM; break;
        }
        S.obj[y][x] = o; S.ohp[y][x] = 0;
    }
    /* lilies on swamp water, reeds along swamp shores */
    for (int y = (RY0 > 1 ? RY0 : 1); y < (RY1 < SURF - 1 ? RY1 : SURF - 1); y++) for (int x = (RX0 > 1 ? RX0 : 1); x < (RX1 < WW - 1 ? RX1 : WW - 1); x++) {
        int nearSwamp = S.ground[y - 1][x] == G_SWAMP || S.ground[y + 1][x] == G_SWAMP || S.ground[y][x - 1] == G_SWAMP || S.ground[y][x + 1] == G_SWAMP;
        uint32_t h = hash2(x, y, seed + 17) & 0xff;
        if (S.ground[y][x] == G_WATER && nearSwamp && h < 60) S.obj[y][x] = O_LILY;
        else if (S.ground[y][x] == G_WATER && h < 6) S.obj[y][x] = O_LILY;
    }
    /* guarantee diamonds and emeralds in mountains */
    int dcount = 0, ecount = 0;
    for (int y = RY0; y < RY1; y++) for (int x = RX0; x < RX1; x++) { if (S.obj[y][x] == O_DIAMOND) dcount++; if (S.obj[y][x] == O_EMERALD) ecount++; }
    for (int k = 0, tries = 0; (dcount < 14 || ecount < 20) && tries < 80000; tries++) {
        int x = RX0 + (int)(hash2(tries, 7, seed + RX0 * 3 + RY0) % RS), y = RY0 + (int)(hash2(tries, 9, seed + RX0 * 3 + RY0) % RS);
        if (S.ground[y][x] == G_STONE && S.obj[y][x] == O_ROCK) { if (dcount < 14) { S.obj[y][x] = O_DIAMOND; dcount++; } else { S.obj[y][x] = O_EMERALD; ecount++; } k++; }
    }
}
/* ---------- 5.8.1: more structures, and decorations around them ---------- */
static int freeDeco(int x, int y) { return inW(x, y) && walkGround(S.ground[y][x]) && S.ground[y][x] != G_FLOOR && S.ground[y][x] != G_FARM && (S.obj[y][x] == O_NONE || isSoftPlant(S.obj[y][x])); }
static void decoAt(int x, int y, int o) { if (freeDeco(x, y)) setO(x, y, o); }
static void decorate(int x0, int y0, int w, int h, int style) {
    /* a path to the door, flowers, barrels, lamps or banners around the outside */
    int cx = x0 + w / 2;
    for (int j = 0; j < 4; j++) { int y = y0 + h + j; if (inW(cx, y) && walkGround(S.ground[y][cx]) && S.ground[y][cx] != G_FLOOR && (S.obj[y][cx] == O_NONE || isSoftPlant(S.obj[y][cx]))) { S.obj[y][cx] = O_NONE; setG(cx, y, G_PATH); } }
    for (int k = 0; k < 14; k++) {
        int side = irand(0, 3), x, y;
        if (side == 0) { x = x0 - 2 + irand(0, w + 3); y = y0 - 2; } else if (side == 1) { x = x0 - 2 + irand(0, w + 3); y = y0 + h + 1; }
        else if (side == 2) { x = x0 - 2; y = y0 - 2 + irand(0, h + 3); } else { x = x0 + w + 1; y = y0 - 2 + irand(0, h + 3); }
        if (x == cx) continue;
        int r = irand(0, 99), o;
        if (style == 1) o = r < 30 ? O_BONES : r < 50 ? O_DEADBUSH : r < 65 ? O_CANDLE : r < 80 ? O_URN : O_ROCK;
        else if (style == 2) o = r < 40 ? O_FLOWER : r < 60 ? O_FLOWER2 : r < 75 ? O_SUNFLOWER : r < 88 ? O_BUSH : O_PLANTPOT;
        else o = r < 30 ? O_FLOWER : r < 45 ? O_FLOWER2 : r < 60 ? O_BARREL : r < 70 ? O_HAY : r < 82 ? O_BUSH : r < 91 ? O_FENCE : O_PUMPKIN;
        decoAt(x, y, o);
    }
    if (style != 1 && irand(0, 1)) decoAt(cx + 2, y0 + h + 1, O_LAMPPOST);
    if (style == 0 && irand(0, 2) == 0) decoAt(cx - 2, y0 + h + 1, O_BANNER);
}
static void clearArea(int x0, int y0, int w, int h, int g) {
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) if (inW(x0 + i, y0 + j)) { S.obj[y0 + j][x0 + i] = O_NONE; if (g >= 0 || !walkGround(S.ground[y0 + j][x0 + i])) S.ground[y0 + j][x0 + i] = g >= 0 ? g : G_GRASS; }
}
static int buildStruct2(int type, int x0, int y0) {   /* returns the centre offset; area used is at most 12x12 */
    if (type == SR_TOWER) {
        clearArea(x0 - 1, y0 - 1, 9, 9, -1);
        for (int j = 0; j < 7; j++) for (int i = 0; i < 7; i++) {
            int edge = i == 0 || j == 0 || i == 6 || j == 6; setG(x0 + i, y0 + j, G_FLOOR);
            if (edge) setO(x0 + i, y0 + j, (i == 3 && j == 6) ? O_DOOR : ((i + j) & 1) ? O_BRICKW : O_WALLS);
        }
        setO(x0 + 1, y0 + 1, O_TORCH); setO(x0 + 5, y0 + 1, O_TORCH); placeChest(x0 + 3, y0 + 2, SR_TOWER);
        setO(x0 + 1, y0 + 4, O_BARREL); setO(x0 + 5, y0 + 4, O_TABLE); setO(x0 + 4, y0 + 4, O_CHAIR);
        decoAt(x0 + 2, y0 + 7, O_BANNER); decoAt(x0 + 4, y0 + 7, O_BANNER);
        decorate(x0, y0, 7, 7, 0);
    } else if (type == SR_FARM) {
        clearArea(x0 - 1, y0 - 1, 12, 12, -1);
        for (int j = 0; j < 5; j++) for (int i = 0; i < 6; i++) {
            int edge = i == 0 || j == 0 || i == 5 || j == 4; setG(x0 + i, y0 + j, G_FLOOR);
            if (edge) setO(x0 + i, y0 + j, (i == 2 && j == 4) ? O_DOOR : (j == 2 && (i == 0 || i == 5)) ? O_GLASSW : O_WALLW);
        }
        setO(x0 + 1, y0 + 1, O_BED); setO(x0 + 4, y0 + 1, O_STOVE); placeChest(x0 + 4, y0 + 3, SR_FARM); setO(x0 + 1, y0 + 3, O_TORCH);
        for (int j = 0; j < 3; j++) for (int i = 0; i < 9; i++) {
            int x = x0 + i, y = y0 + 7 + j; setG(x, y, G_FARM);
            S.obj[y][x] = j == 1 ? O_CARROTS : (i % 4 == 0 ? O_POTATOES : O_WHEAT); S.ohp[y][x] = (int16_t)(120 + irand(0, 80));
        }
        for (int i = -1; i <= 9; i++) decoAt(x0 + i, y0 + 10, O_FENCE);
        setO(x0 + 8, y0 + 2, O_WELL); setO(x0 + 7, y0 + 4, O_HAY); setO(x0 + 8, y0 + 4, O_HAY); setO(x0 + 9, y0 + 8, O_BANNER);
        setG(x0 + 2, y0 + 5, G_PATH); setG(x0 + 2, y0 + 6, G_PATH);
        return 4;
    } else if (type == SR_GRAVEYARD) {
        clearArea(x0 - 1, y0 - 1, 11, 9, -1);
        for (int j = 0; j < 7; j++) for (int i = 0; i < 9; i++) {
            int edge = i == 0 || j == 0 || i == 8 || j == 6;
            if (edge) { if (!(i == 4 && j == 6)) setO(x0 + i, y0 + j, O_FENCE); }
            else { setG(x0 + i, y0 + j, i == 4 ? G_PATH : G_FOREST); if (i != 4 && j % 2 == 1) setO(x0 + i, y0 + j, (i + j) % 3 ? O_WALLS : O_URN); }
        }
        setO(x0 + 4, y0 + 1, O_CANDLE); placeChest(x0 + 4, y0 + 2, SR_GRAVEYARD); setO(x0 + 3, y0 + 2, O_BONES); setO(x0 + 5, y0 + 2, O_CANDLE);
        decorate(x0, y0, 9, 7, 1);
    } else if (type == SR_OASIS) {
        clearArea(x0 - 1, y0 - 1, 12, 12, -1);
        int cx = x0 + 5, cy = y0 + 5;
        for (int j = -5; j <= 5; j++) for (int i = -5; i <= 5; i++) {
            float d = hypotf(i, j) + ((hash2(cx + i, cy + j, 31) & 255) / 255.f - 0.5f);
            if (d < 2.6f) { setG(cx + i, cy + j, G_WATER); if ((hash2(cx + i, cy + j, 5) & 7) == 0) S.obj[cy + j][cx + i] = O_LILY; }
            else if (d < 4.6f) { setG(cx + i, cy + j, G_GRASS); uint32_t h = hash2(cx + i, cy + j, 7) & 15; S.obj[cy + j][cx + i] = h < 3 ? O_PALM : h < 5 ? O_REEDS : h < 7 ? O_GRASS : h < 8 ? O_FLOWER : O_NONE; }
            else if (d < 5.4f) setG(cx + i, cy + j, G_SAND);
        }
        for (int i = -1; i <= 1; i++) { S.obj[cy + 4][cx + i] = O_NONE; setG(cx + i, cy + 4, G_SAND); }
        placeChest(cx + 1, cy + 4, SR_OASIS); setO(cx - 1, cy + 4, O_CAMPFIRE);
        return 5;
    } else if (type == SR_SHRINE) {
        clearArea(x0 - 1, y0 - 1, 11, 11, -1);
        int cx = x0 + 4, cy = y0 + 4;
        for (int j = -4; j <= 4; j++) for (int i = -4; i <= 4; i++) { float d = hypotf(i, j); if (d < 4.5f) setG(cx + i, cy + j, d < 1.6f ? G_STONE : G_PATH); }
        for (int k = 0; k < 8; k++) { float a = k * 0.785f; setO(cx + (int)lroundf(cosf(a) * 4), cy + (int)lroundf(sinf(a) * 4), O_WALLS); }
        placeChest(cx, cy, SR_SHRINE);
        setO(cx - 1, cy - 1, O_CANDLE); setO(cx + 1, cy - 1, O_CANDLE); setO(cx - 1, cy + 1, O_CANDLE); setO(cx + 1, cy + 1, O_CANDLE);
        for (int k = 0; k < 5; k++) decoAt(cx - 6 + irand(0, 12), cy - 6 + irand(0, 12), O_SHROOMG);
        return 4;
    } else if (type == SR_GARDEN) {
        clearArea(x0 - 1, y0 - 1, 11, 11, G_GRASS);
        int cx = x0 + 4, cy = y0 + 4;
        for (int k = -4; k <= 4; k++) { setG(cx + k, cy, G_PATH); setG(cx, cy + k, G_PATH); }
        setO(cx, cy, O_WELL);
        for (int j = -4; j <= 4; j++) for (int i = -4; i <= 4; i++) if (i && j && (abs(i) == 4 || abs(j) == 4)) setO(cx + i, cy + j, ((i + j) & 1) ? O_BUSH : O_FENCE);
        for (int q = 0; q < 4; q++) { int sx = q & 1 ? 1 : -1, sy = q & 2 ? 1 : -1;
            setO(cx + 2 * sx, cy + 2 * sy, q == 0 ? O_APPLETREE : q == 3 ? O_CHERRYTREE : O_SUNFLOWER);
            setO(cx + 1 * sx, cy + 3 * sy, O_FLOWER); setO(cx + 3 * sx, cy + 1 * sy, O_FLOWER2); setO(cx + 3 * sx, cy + 3 * sy, O_PLANTPOT); }
        setO(cx + 1, cy + 1, O_LAMPPOST); setO(cx - 1, cy - 1, O_LAMPPOST); setO(cx + 1, cy - 1, O_SOFA);
        placeChest(cx - 1, cy + 1, SR_GARDEN);
        return 4;
    }
    return 3;
}
static int struct2TypeAt(int g, float r) {
    switch (g) {
    case G_GRASS: return r < 0.3f ? SR_FARM : r < 0.55f ? SR_TOWER : r < 0.75f ? SR_GARDEN : r < 0.9f ? SR_SHRINE : SR_GRAVEYARD;
    case G_FOREST: return r < 0.4f ? SR_GRAVEYARD : r < 0.7f ? SR_SHRINE : SR_TOWER;
    case G_SAVANNA: return r < 0.4f ? SR_FARM : r < 0.7f ? SR_OASIS : SR_TOWER;
    case G_DESERT: return r < 0.7f ? SR_OASIS : SR_SHRINE;
    case G_SNOW: return r < 0.6f ? SR_TOWER : SR_SHRINE;
    case G_STONE: return SR_TOWER;
    case G_MYCEL: return SR_SHRINE;
    case G_SWAMP: return SR_GRAVEYARD;
    case G_JUNGLE: return r < 0.6f ? SR_SHRINE : SR_GARDEN;
    }
    return -1;
}
static void genStructs(uint32_t seed) {
    /* structures */
    uint32_t rs = seed + 50 + (uint32_t)(RX0 * 7 + RY0 * 13);
    int bx = (int)S.spawnX, by = (int)S.spawnY;
    for (int tries = 0, made = 0; tries < 6000 && made < 40; tries++) {
        int x = RX0 + 10 + (int)(hash2(tries, 1, rs) % (RS - 20)), y = RY0 + 10 + (int)(hash2(tries, 2, rs) % (RS - 30));
        int g = S.ground[y][x];
        if (!walkGround(g) || g == G_SAND) continue;
        if (abs(x - bx) + abs(y - by) < 30) continue;
        int ok = 1;
        for (int k = 0; k < S.nst && ok; k++) if (abs(S.st[k].x - x) + abs(S.st[k].y - y) < 34) ok = 0;
        for (int j = -2; j <= 11 && ok; j++) for (int i = -2; i <= 11 && ok; i++) if (!inW(x + i, y + j) || !walkGround(S.ground[y + j][x + i])) ok = 0;
        if (!ok) continue;
        int t = structTypeAt(g, (hash2(tries, 3, rs) & 0xffff) / 65535.f);
        if (t < 0) continue;
        buildStruct(t, x, y);
        { int W = t == SR_TEMPLE ? 9 : t == SR_SWAMPHUT || t == SR_CAMP || t == SR_MINE ? 5 : 7, H = t == SR_TEMPLE ? 9 : t == SR_CABIN ? 6 : W;
          decorate(x, y, W, H, t == SR_SWAMPHUT || t == SR_RUINS ? 1 : t == SR_TEMPLE ? 2 : 0); }
        memset(&S.st[S.nst], 0, sizeof(Struct)); S.st[S.nst].x = x + 3; S.st[S.nst].y = y + 3; S.st[S.nst].type = t; S.st[S.nst].found = 0; S.nst++; made++;
        if (S.nst >= MAXSTRUCT - 60) break;
    }
    genStructs3(seed);   /* 6.4: castles, bandit camps, fishing villages */
    /* 5.8.1: towers, farms, graveyards, oases, stone circles and gardens */
    uint32_t rs2 = rs ^ 0x51u;
    for (int tries = 0, made = 0; tries < 8000 && made < 26 && S.nst < MAXSTRUCT - 60; tries++) {
        int x = RX0 + 12 + (int)(hash2(tries, 5, rs2) % (RS - 26)), y = RY0 + 12 + (int)(hash2(tries, 6, rs2) % (RS - 26));
        int g = S.ground[y][x];
        if (!walkGround(g) || g == G_SAND) continue;
        if (abs(x - bx) + abs(y - by) < 24) continue;
        int ok = 1;
        for (int k = 0; k < S.nst && ok; k++) if (S.st[k].y < SURF && abs(S.st[k].x - x) + abs(S.st[k].y - y) < 30) ok = 0;
        for (int j = -2; j <= 12 && ok; j++) for (int i = -2; i <= 12 && ok; i++) { if (!inW(x + i, y + j)) { ok = 0; break; } int gg = S.ground[y + j][x + i]; if (!walkGround(gg) || gg == G_FLOOR || gg == G_FARM || gg == G_PATH) ok = 0; }
        if (!ok) continue;
        int t = struct2TypeAt(g, (hash2(tries, 7, rs2) & 0xffff) / 65535.f);
        if (t < 0) continue;
        int c = buildStruct2(t, x, y);
        memset(&S.st[S.nst], 0, sizeof(Struct)); S.st[S.nst].x = x + c; S.st[S.nst].y = y + c; S.st[S.nst].type = t; S.nst++; made++;
    }

}
static void genRegion(int rx, int ry) {
    if (rx < 0 || ry < 0 || rx >= NREG || ry >= NREG || S.regionGen[ry][rx]) return;
    RX0 = rx * RS; RY0 = ry * RS;
    uint32_t seed = S.worldSeed;
    genTerrain(seed);
    genStructs(seed);
    genExtrasRegion(seed);
    crystalCaves(rx, ry, seed);   /* 6.4.3 */
    if (rx == 0 && ry == 0) carveAbyss();   /* 6.2 */
    S.regionGen[ry][rx] = 1;
}
static void genWorld(uint32_t seed) {
    memset(S.chest, 0, sizeof S.chest); S.nst = 0;
    memset(S.ground, 0, sizeof S.ground); memset(S.obj, 0, sizeof S.obj); memset(S.ohp, 0, sizeof S.ohp);
    memset(S.regionGen, 0, sizeof S.regionGen);
    S.worldSeed = seed ? seed : 1;
    RX0 = 2 * RS; RY0 = 2 * RS;
    genTerrain(S.worldSeed);
    /* spawn point - near the middle of the world */
    int bx = WW / 2, by = SURF / 2;   /* the middle of region (2,2) */
    for (int rad = 0; rad < 150; rad++) {
        int found = 0;
        for (int j = -rad; j <= rad && !found; j++) for (int i = -rad; i <= rad && !found; i++) {
            int x = WW / 2 + i, y = SURF / 2 + j;
            if (inW(x, y) && S.ground[y][x] == G_GRASS) { bx = x; by = y; found = 1; }
        }
        if (found) break;
    }
    S.spawnX = bx + 0.5f; S.spawnY = by + 0.5f;
    genStructs(S.worldSeed);
    for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) if (inW(bx + i, by + j)) {
        if (!walkGround(S.ground[by + j][bx + i])) S.ground[by + j][bx + i] = G_GRASS;
        S.obj[by + j][bx + i] = O_NONE;
    }
    for (int k = 0; k < 6; k++) {
        int x = bx + (int)(hash2(k, 1, seed) % 9) - 4, y = by + (int)(hash2(k, 2, seed) % 9) - 4;
        if (inW(x, y) && abs(x - bx) + abs(y - by) > 2 && S.ground[y][x] == G_GRASS && !S.obj[y][x]) S.obj[y][x] = k < 4 ? O_TREE : k == 4 ? O_BUSH : O_GRASS;
    }
    S.px = bx + 0.5f; S.py = by + 0.5f;
    S.spawnX = S.px; S.spawnY = S.py;
    memset(S.explored, 0, sizeof S.explored); memset(S.graves, 0, sizeof S.graves); S.hasBed = 0;
    genExtrasRegion(S.worldSeed);
    S.regionGen[2][2] = 1;
    placeMap();
}

static uint32_t TEXICE[4][256];
static int seasonOf(int day);
static void genTextures(void) {
    const uint32_t base[G_COUNT] = {0x5aa83c, 0x3f8a34, 0xe2d08c, 0xe8c070, 0xe8eef4, 0x7c7468, 0x3a86d0, 0x2a5fa8, 0x7a5232, 0xa8743c,
                                    0x4e5a2c, 0x1f6a28, 0xb4a650, 0x7a5a96, 0xa83040, 0x3c3644, 0xe05010, 0x2e4a34, 0x9a8a6a, 0x4a4656, 0x8a6236, 0x3a3438, 0x7cc06a, 0x3a3068};
    int season = seasonOf(S.day);
    for (int t = 0; t < G_COUNT; t++) for (int v = 0; v < 4; v++) for (int i = 0; i < 256; i++) {
        uint32_t h = hash2(i, v * 31 + t * 7, 1234);
        uint32_t c = base[t]; int n = h & 15, x = i & 15, y = i >> 4;
        switch (t) {
        case G_GRASS: if (n < 2) c = 0x4c9634; else if (n == 3) c = 0x68b848; else if (n == 4 && (h >> 8) % 3 == 0) c = 0x7cc456; break;
        case G_FOREST: if (n < 3) c = 0x33782c; else if (n == 3) c = 0x4a9a3e; else if (n == 4 && (h >> 8) % 4 == 0) c = 0x6a4a2a; break;
        case G_SAND: if (n < 2) c = 0xd4c07a; else if (n == 2) c = 0xeedc9e; break;
        case G_DESERT: if (n < 2) c = 0xd8ac5c; else if (n == 2) c = 0xf4d088; else if (n == 3 && (h >> 9) % 3 == 0) c = 0xc89a50; break;
        case G_SNOW: if (n < 2) c = 0xd4dee8; else if (n == 2) c = 0xffffff; break;
        case G_STONE: if (n < 3) c = 0x6a645a; else if (n == 3) c = 0x908878; else if (n == 4) c = 0x5a544c; break;
        case G_WATER: case G_DEEP: {
            float w = sinf((x + v * 4) * 0.8f + y * 0.35f) + sinf(y * 0.9f - v * 1.5f);
            if (w > 1.5f) c = t == G_WATER ? 0x6aaee8 : 0x3a74c0;
            else if (w < -1.4f) c = t == G_WATER ? 0x3278c0 : 0x22508e;
            break; }
        case G_FARM: c = (y % 4 == 0) ? 0x5a3a22 : (y % 4 == 1 ? 0x8a6040 : 0x7a5232); if (n == 0) c = 0x6a4428; break;
        case G_FLOOR: c = (y % 5 == 0) ? 0x6a4422 : ((x + (y / 5) * 7) % 16 == 0 ? 0x6a4422 : (n < 2 ? 0x9a6834 : 0xa8743c)); break;
        case G_SWAMP: if (n < 3) c = 0x3e4a22; else if (n == 3) c = 0x5e6a34; else if (n == 4) c = 0x4a3e26; else if (n == 5 && (h >> 8) % 3 == 0) c = 0x3a5a4a; break;
        case G_JUNGLE: if (n < 3) c = 0x18581f; else if (n == 3) c = 0x2e8a36; else if (n == 4) c = 0x124a1a; else if (n == 5 && (h >> 8) % 3 == 0) c = 0x3a9a3a; break;
        case G_SAVANNA: if (n < 3) c = 0xa09440; else if (n == 3) c = 0xc8b860; else if (n == 4 && (h >> 8) % 3 == 0) c = 0x8a9a3a; break;
        case G_ASH: if (n < 3) c = 0x2e2a2e; else if (n == 3) c = 0x4a4448; else if (n == 4 && (h >> 8) % 4 == 0) c = 0xa83a18; else if (n == 5 && (h >> 8) % 5 == 0) c = 0x605050; break;
        case G_CHERRY: if (n < 2) c = 0x6ab45a; else if (n == 3) c = 0x8ccc6a; else if (n == 4 && (h >> 8) % 3 == 0) c = 0xf4b0c8; else if (n == 5 && (h >> 8) % 4 == 0) c = 0xffd0e0; break;
        case G_CRYSTAL: if (n < 3) c = 0x2e2850; else if (n == 3) c = 0x4a3c7a; else if (n == 4 && (h >> 8) % 3 == 0) c = 0x8a6ae0; else if (n == 5 && (h >> 8) % 4 == 0) c = 0x70e0e8; break;
        case G_MYCEL: if (n < 3) c = 0x6a4a86; else if (n == 3) c = 0x9a70b8; else if (n == 4 && (h >> 8) % 3 == 0) c = 0xc890d8; break;
        case G_CARPET: { int bx2 = x == 0 || x == 15 || y == 0 || y == 15, inner = x == 2 || x == 13 || y == 2 || y == 13;
            c = bx2 ? 0x7a2030 : inner ? 0xe8c050 : ((x + y) % 6 == 0 ? 0xc04050 : 0xa83040); break; }
        case G_CAVE: if (n < 3) c = 0x332e3a; else if (n == 3) c = 0x4a4454; else if (n == 4 && (h >> 8) % 3 == 0) c = 0x2a2630; break;
        case G_CAVEMOSS: if (n < 4) c = 0x2a4030; else if (n == 4) c = 0x3e6a48; else if (n == 5) c = 0x5a8a50; break;
        case G_BRIDGE: { int pl = y >> 2;   /* wooden planks over water */
            c = (y & 3) == 3 ? 0x3a2414 : (pl & 1) ? 0x8a6236 : 0x9a7040;
            if (x == 0 || x == 15) c = 0x5a3a20; if ((x == 2 || x == 13) && (y & 3) == 1) c = 0x2a1a10;
            if (n == 5 && (y & 3) != 3) c = 0xa88050; break; }
        case G_DUNGEON: { int row = y >> 2, bx2 = (x + (row & 1) * 4) & 7;
            c = (y & 3) == 0 || bx2 == 0 ? 0x2a2834 : (n < 3 ? 0x423e4e : n == 3 ? 0x56506a : 0x4a4656);
            if (n == 5 && (h >> 8) % 4 == 0) c = 0x3a5a3a; break; }
        case G_PATH: if (n < 4) c = 0x8a7a5c; else if (n == 4) c = 0xb0a080; else if (n == 5) c = 0x7a6a4c; break;
        case G_LAVA: {
            float q = sinf((x + v * 3) * 0.7f + y * 0.4f) + sinf(y * 0.8f - v * 1.3f + x * 0.2f);
            c = q > 1.2f ? 0xffd040 : q > 0.3f ? 0xff8a20 : q > -0.8f ? 0xe05010 : 0xa02a08; break; }
        }
        if (season == 3 && (t == G_GRASS || t == G_FOREST || t == G_SAVANNA || t == G_SWAMP || t == G_MYCEL)) c = (h >> 5) % 5 == 0 ? mixc(c, 0xffffff, 120) : mixc(c, 0xf0f6ff, 200);
        else if (season == 2 && (t == G_GRASS || t == G_SAVANNA)) c = mixc(c, 0xc0a040, 70);
        else if (season == 2 && t == G_FOREST) c = mixc(c, 0xa06a2a, 80);
        else if (season == 1 && t == G_GRASS) c = mixc(c, 0xa0c040, 30);
        TEX[t][v][i] = c;
    }
    for (int v = 0; v < 4; v++) for (int i = 0; i < 256; i++) {
        uint32_t h = hash2(i, v * 17, 999); int x = i & 15, y = i >> 4;
        uint32_t c = (h & 15) < 3 ? 0xb8d8f0 : 0xcce4f6;
        if (((x + y * 2 + v * 5) % 13) == 0) c = 0x90b8d8;
        if ((h & 63) == 1) c = 0xffffff;
        TEXICE[v][i] = c;
    }
}

/* ---------------- inventory ---------------- */
static int lastSlot = -1;
static int addItemDur(int item, int n, int dur) {
    lastSlot = -1;
    if (!item || n <= 0) return 0;
    int st = IT[item].stack;
    for (int pass = 0; pass < 2 && n > 0; pass++) for (int i = 0; i < NINV && n > 0; i++) {
        Slot *s = &INV(i);
        if (pass == 0 && st > 1 && s->item == item && s->cnt < st) {
            int k = st - s->cnt; if (k > n) k = n; s->cnt += k; n -= k; if (lastSlot < 0) lastSlot = i;
        } else if (pass == 1 && !s->item) {
            int k = st; if (k > n) k = n;
            s->item = item; s->cnt = k; s->dur = dur ? dur : maxDur(item); s->ench = 0; s->lvl = 0; n -= k; if (lastSlot < 0) lastSlot = i;
        }
    }
    return n;
}
static int addItem(int item, int n) { return addItemDur(item, n, 0); }
static int countItem(int item) { int n = 0; for (int i = 0; i < NINV; i++) if (INV(i).item == item) n += INV(i).cnt; return n; }
static void removeItem(int item, int n) {
    for (int i = NINV - 1; i >= 0 && n > 0; i--) if (INV(i).item == item) {
        int k = INV(i).cnt < n ? INV(i).cnt : n; INV(i).cnt -= k; n -= k;
        if (!INV(i).cnt) { INV(i).item = 0; INV(i).dur = 0; }
    }
}
static Slot *selSlot(void) { return &INV(S.sel); }
static void useOne(Slot *s) { if (s->cnt) s->cnt--; if (!s->cnt) { s->item = 0; s->dur = 0; } }

static void sortInventory(void) {
    /* sort bag (9..35) by item id, merging stacks; hotbar untouched */
    Slot tmp[NINV_MAX]; int n = 0;
    for (int i = 9; i < NINV; i++) if (INV(i).item) tmp[n++] = INV(i);
    for (int i = 9; i < NINV; i++) memset(&INV(i), 0, sizeof(Slot));
    for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) if (tmp[b].item < tmp[a].item) { Slot t = tmp[a]; tmp[a] = tmp[b]; tmp[b] = t; }
    int o = 9;
    for (int a = 0; a < n; a++) {
        Slot s = tmp[a];
        if (o > 9 && INV(o - 1).item == s.item && IT[s.item].stack > 1 && INV(o - 1).cnt < IT[s.item].stack) {
            int k = IT[s.item].stack - INV(o - 1).cnt; if (k > s.cnt) k = s.cnt; INV(o - 1).cnt += k; s.cnt -= k;
        }
        if (s.cnt && o < NINV) INV(o++) = s;
    }
}

/* ---------------- chests ---------------- */
static int chestAt(int x, int y) { for (int i = 0; i < MAXCHEST; i++) if (S.chest[i].used && S.chest[i].x == x && S.chest[i].y == y) return i; return -1; }
static int chestNew(int x, int y) {
    for (int i = 0; i < MAXCHEST; i++) if (!S.chest[i].used) { memset(&S.chest[i], 0, sizeof(Chest)); S.chest[i].used = 1; S.chest[i].x = x; S.chest[i].y = y; S.chestName[i][0] = 0; return i; }
    return -1;
}
static void chestBreak(int x, int y) {
    int c = chestAt(x, y); if (c < 0) return;
    for (int i = 0; i < 18; i++) if (S.chest[c].s[i].item) { int left = addItemDur(S.chest[c].s[i].item, S.chest[c].s[i].cnt, S.chest[c].s[i].dur); if (left) dropItemN(S.chest[c].s[i].item, left, S.chest[c].s[i].dur, x + 0.5f, y + 0.5f); }
    S.chest[c].used = 0; S.chestName[c][0] = 0;
}

#include "v6world.c"

/* ---------------- save/load ---------------- */
/* 5.8 file: MAGIC8, version, sizes of the two small parts, the small parts, then the big tile arrays RLE-packed.
   Regions nobody has visited are all zeros, so they take almost no space. */
#define SAVE8_VER 1
#define SEGA_OFF offsetof(State, px)
#define SEGA_END offsetof(State, explored)
#define SEGB_OFF offsetof(State, graves)
static int rlePack(const uint8_t *src, size_t n, FILE *f) {
    uint8_t buf[8192]; int o = 0; uint32_t raw = (uint32_t)n; long lenPos = ftell(f); uint32_t enc = 0;
    if (fwrite(&raw, 4, 1, f) != 1 || fwrite(&enc, 4, 1, f) != 1) return 0;
    for (size_t i = 0; i < n;) {
        size_t j = i; while (j < n && j - i < 255 && src[j] == src[i]) j++;
        buf[o++] = (uint8_t)(j - i); buf[o++] = src[i]; i = j;
        if (o >= (int)sizeof buf - 2) { if (fwrite(buf, 1, o, f) != (size_t)o) return 0; enc += o; o = 0; }
    }
    if (o && fwrite(buf, 1, o, f) != (size_t)o) return 0;
    enc += o; long end = ftell(f);
    fseek(f, lenPos + 4, SEEK_SET); fwrite(&enc, 4, 1, f); fseek(f, end, SEEK_SET);
    return 1;
}
static int rleUnpack(FILE *f, uint8_t *dst, size_t n) {
    uint32_t raw, enc; if (fread(&raw, 4, 1, f) != 1 || fread(&enc, 4, 1, f) != 1) return 0;
    uint8_t *b = malloc(enc ? enc : 1); if (!b) return 0;
    if (fread(b, 1, enc, f) != enc) { free(b); return 0; }
    size_t o = 0;
    for (uint32_t i = 0; i + 1 < enc && o < n; i += 2) { int c = b[i]; if (o + c > n) c = (int)(n - o); memset(dst + o, b[i + 1], c); o += c; }
    free(b);
    return raw == n;
}
static int writeState8(FILE *f) {
    uint32_t hdr[4] = {MAGIC8, SAVE8_VER, (uint32_t)(SEGA_END - SEGA_OFF), (uint32_t)(sizeof(State) - SEGB_OFF)};
    if (fwrite(hdr, sizeof hdr, 1, f) != 1) return 0;
    if (fwrite((uint8_t *)&S + SEGA_OFF, 1, hdr[2], f) != hdr[2]) return 0;
    if (fwrite((uint8_t *)&S + SEGB_OFF, 1, hdr[3], f) != hdr[3]) return 0;
    return rlePack(&S.ground[0][0], sizeof S.ground, f) && rlePack(&S.obj[0][0], sizeof S.obj, f) &&
           rlePack((uint8_t *)&S.ohp[0][0], sizeof S.ohp, f) && rlePack(&S.explored[0][0], sizeof S.explored, f);
}
static int readState8(FILE *f, State *out, int hdrOnly) {
    uint32_t hdr[4]; if (fread(hdr, sizeof hdr, 1, f) != 1 || hdr[0] != MAGIC8) return 0;
    size_t la = SEGA_END - SEGA_OFF, lb = sizeof(State) - SEGB_OFF;
    if (!hdrOnly) memset(out, 0, sizeof(State)); else { memset((uint8_t *)out + SEGA_OFF, 0, la); memset((uint8_t *)out + SEGB_OFF, 0, lb); }
    out->magic = MAGIC;
    /* the parts may be longer (a newer game) or shorter (an older 5.8+ file) than ours */
    uint8_t *tmp = malloc(hdr[2] > hdr[3] ? hdr[2] : hdr[3]); if (!tmp) return 0;
    int ok = fread(tmp, 1, hdr[2], f) == hdr[2]; if (ok) memcpy((uint8_t *)out + SEGA_OFF, tmp, hdr[2] < la ? hdr[2] : la);
    if (ok) { ok = fread(tmp, 1, hdr[3], f) == hdr[3]; if (ok) memcpy((uint8_t *)out + SEGB_OFF, tmp, hdr[3] < lb ? hdr[3] : lb); }
    free(tmp);
    if (!ok || hdrOnly) return ok;
    return rleUnpack(f, &out->ground[0][0], sizeof out->ground) && rleUnpack(f, &out->obj[0][0], sizeof out->obj) &&
           rleUnpack(f, (uint8_t *)&out->ohp[0][0], sizeof out->ohp) && rleUnpack(f, &out->explored[0][0], sizeof out->explored);
}

/* an old 400x400 world becomes region (2,2), the middle of the big world */
#define LDX (2 * RS)
#define LDY (2 * RS)
static float cvX(float x) { return x + LDX; }
static float cvY(float y) { return y >= 400 ? y - 400 + CAVE0 + LDY : y + LDY; }
static void convertV7(const StateV7 *o, State *out) {
    memset(out, 0, sizeof(State));
    for (int y = 0; y < 800; y++) {
        int ny = (int)cvY((float)y);
        memcpy(&out->ground[ny][LDX], o->ground[y], 400); memcpy(&out->obj[ny][LDX], o->obj[y], 400);
        memcpy(&out->ohp[ny][LDX], o->ohp[y], 800); memcpy(&out->explored[ny][LDX / 8], o->explored[y], 50);
    }
    /* field blocks whose layout did not change */
    memcpy(&out->px, &o->px, offsetof(StateV7, chest) - offsetof(StateV7, px));
    memcpy(out->chest, o->chest, sizeof o->chest);
    memcpy(out->st, o->st, sizeof o->st); out->nst = o->nst;
    memcpy(&out->rng, &o->rng, offsetof(StateV7, explored) - offsetof(StateV7, rng));
    memcpy(out->graves, o->graves, sizeof(StateV7) - offsetof(StateV7, graves));
    out->magic = MAGIC;
    /* move every position into the middle region */
    out->px = cvX(o->px); out->py = cvY(o->py);
    for (int i = 0; i < MAXMOB; i++) { Mob *m = &out->mob[i]; if (!m->type) continue;
        m->x = cvX(m->x); m->y = cvY(m->y); m->hx = cvX(m->hx); m->hy = cvY(m->hy); m->wx = cvX(m->wx); m->wy = cvY(m->wy); }
    for (int c = 0; c < 160; c++) if (out->chest[c].used) { out->chest[c].x = (int16_t)cvX(out->chest[c].x); out->chest[c].y = (int16_t)cvY(out->chest[c].y); }
    if (out->nst > 96) out->nst = 96;
    for (int k = 0; k < out->nst; k++) { out->st[k].x = (int16_t)cvX(out->st[k].x); out->st[k].y = (int16_t)cvY(out->st[k].y); }
    out->spawnX = cvX(o->spawnX); out->spawnY = cvY(o->spawnY); out->bedX = cvX(o->bedX); out->bedY = cvY(o->bedY);
    for (int g = 0; g < MAXGRAVE; g++) if (out->graves[g].used) { out->graves[g].x = (int16_t)cvX(out->graves[g].x); out->graves[g].y = (int16_t)cvY(out->graves[g].y); }
    out->tornX = cvX(o->tornX); out->tornY = cvY(o->tornY);
    if (o->hasTreasure) { out->treasureX = (int)cvX((float)o->treasureX); out->treasureY = (int)cvY((float)o->treasureY); }
    for (int k = 0; k < 48; k++) if (o->signs[k].x || o->signs[k].y || o->signs[k].t[0]) { out->signs[k].x = (int16_t)cvX(o->signs[k].x); out->signs[k].y = (int16_t)cvY(o->signs[k].y); }
    out->worldSeed = (o->rng ^ 0x5EED1234u) | 1;
    out->regionGen[2][2] = 1; out->legacyCenter = 1;
}
/* reads an old 5.0-5.7 file (any of its layouts) into the old struct */
static int readStateV7(const uint8_t *buf, long sz, StateV7 *out) {
    if (sz == (long)sizeof(StateV7)) { memcpy(out, buf, sizeof(StateV7)); return 1; }
    if (sz < (long)sizeof(StateV7) && sz >= (long)offsetof(StateV7, tornX)) { memset(out, 0, sizeof(StateV7)); memcpy(out, buf, sz); return 1; }
    /* 5.0-5.2: [..st] st[64] [nst..stat] crafted[N] (pad to 4) [spawnX..reserved] */
    size_t pre = offsetof(StateV7, st), stOld = sizeof(Struct) * MAXSTRUCT_OLD, mid = offsetof(StateV7, crafted) - offsetof(StateV7, nst);
    size_t head = pre + stOld + mid, tail = offsetof(StateV7, tornX) - offsetof(StateV7, spawnX);
    static const int OLDN[2] = {146, 156};
    for (int k = 0; k < 2; k++) {
        size_t off = (head + OLDN[k] + 3) & ~(size_t)3;
        if ((long)(off + tail) != sz) continue;
        memset(out, 0, sizeof(StateV7)); memcpy(out, buf, pre); memcpy(out->st, buf + pre, stOld); memcpy(&out->nst, buf + pre + stOld, mid);
        memcpy(out->crafted, buf + head, OLDN[k]); memcpy(&out->spawnX, buf + off, tail);
        return 1;
    }
    return 0;
}
static int fileMagic(const char *path) {
    FILE *f = fopen(path, "rb"); if (!f) return 0;
    uint32_t m = 0; if (fread(&m, 4, 1, f) != 1) m = 0; fclose(f); return (int)m;
}

static void saveGame(void) {
    if (netMode == NM_CLIENT) { saveProfile(); return; }
    /* a save from an older version is kept as a backup before it is replaced by the new format */
    if ((uint32_t)fileMagic(curSave) != MAGIC8) { FILE *o = fopen(curSave, "rb");
      if (o) { char bp[160]; const char *bn = strrchr(curSave, '/'); snprintf(bp, sizeof bp, DIR_BAK "/%s.stara_wersja", bn ? bn + 1 : curSave); FILE *b = fopen(bp, "rb");
          if (!b) { b = fopen(bp, "wb"); if (b) { char buf[65536]; size_t r; while ((r = fread(buf, 1, sizeof buf, o)) > 0) fwrite(buf, 1, r, b); } }
          if (b) fclose(b);
        fclose(o); } }
    /* write to a temp file first, then replace - a crash while saving can no longer destroy the world */
    char tp[96]; snprintf(tp, sizeof tp, "%s.tmp", curSave);
    FILE *f = fopen(tp, "wb"); if (!f) { setMsg("Nie udało się zapisać gry!"); return; }
    S.magic = MAGIC; int w = writeState8(f); int cl = fclose(f);
    if (!w || cl != 0) { remove(tp); setMsg("Nie udało się zapisać gry (brak miejsca?)"); return; }
    remove(curSave); if (rename(tp, curSave) != 0) { setMsg("Nie udało się zapisać gry!"); return; }
    hasSave = 1;
}
/* reads any 5.x save into *out (hdrOnly: only the small part - enough for the world list) */
static int readStateFileEx(const char *path, State *out, int hdrOnly) {
    FILE *f = fopen(path, "rb"); if (!f) return 0;
    uint32_t magic = 0; if (fread(&magic, 4, 1, f) != 1) { fclose(f); return 0; }
    fseek(f, 0, SEEK_SET);
    if (magic == MAGIC8) { int ok = readState8(f, out, hdrOnly); fclose(f); return ok; }
    if (magic != MAGIC) { fclose(f); return 0; }
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    uint8_t *buf = malloc(sz > 0 ? sz : 1); StateV7 *old = malloc(sizeof(StateV7));
    int ok = buf && old && sz > 0 && fread(buf, 1, sz, f) == (size_t)sz && readStateV7(buf, sz, old);
    fclose(f); free(buf);
    if (ok) {
        if (hdrOnly) { out->creative = old->creative; out->diff = old->diff; out->day = old->day; out->level = old->level; out->playTime = old->playTime; memcpy(out->worldName, old->worldName, 32); }
        else convertV7(old, out);
    }
    free(old);
    return ok;
}
static int readStateFile(const char *path, State *out) { return readStateFileEx(path, out, 0); }
static void finishLegacy(void) {
    /* things an old world still needs once it sits in the big world */
    RX0 = 2 * RS; RY0 = 2 * RS;
    if (S.reserved[0] == 0x4D355635) {   /* converted from game 3.x/4.x: caves, villages, islands */
        S.reserved[0] = 0; uint32_t seed = S.rng ^ 0xA5A5F00Du;
        genCaves(seed); genVillages(seed, 4); genIslands(seed, 6); placeMap();
        gainXPQuiet(S.stat[ST_KILLS] * 3 + S.day * 15 + S.stat[ST_STRUCTS] * 10 + S.stat[ST_BOSS] * 200);
        setMsgC("Świat zaktualizowany: dodano jaskinie, wioski i wyspy!", 0x90ff90);
    }
    if (!S.v9done) { genV9(S.rng ^ 0x9E3779B9u); setMsgC("Świat zaktualizowany do 5.3: lochy, drzewa owocowe, statki piratów i wraki!", 0x90ff90); }
    if (!S.stoneThinned) {   /* 5.1: mountains had far too many rocks */
        for (int y = RY0; y < RY1; y++) for (int x = RX0; x < RX1; x++) if (S.ground[y][x] == G_STONE && S.obj[y][x] == O_ROCK && (hash2(x - LDX, y - LDY, 4711) & 3) != 0) S.obj[y][x] = O_NONE;
        S.stoneThinned = 1;
    }
}
static int loadGame(void) {
    uint32_t magic = (uint32_t)fileMagic(curSave); if (!magic) return 0;
    int ok = 0, legacy = 0;
    if (magic == MAGIC8) ok = readStateFile(curSave, &S);
    else if (magic == MAGIC) { ok = readStateFile(curSave, &S); legacy = ok; }
    else if (magic == MAGIC_V5 || magic == MAGIC_V4) {
        /* upgrade an older save (game 3.x / 4.x): convert field by field, then add caves, villages and islands */
        FILE *f = fopen(curSave, "rb"); fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
        StateV5 *old = calloc(1, sizeof(StateV5)); StateV7 *mid = calloc(1, sizeof(StateV7));
        int v4 = magic == MAGIC_V4;
        long want = v4 ? (long)offsetof(StateV5, spawnX) : (long)sizeof(StateV5);
        if (old && mid && sz == want && fread(old, 1, sz, f) == (size_t)sz) {
            char bak[64]; snprintf(bak, sizeof bak, "%s.v%d.bak", curSave, v4 ? 4 : 5);
            FILE *b = fopen(bak, "wb"); if (b) { fwrite(old, 1, sz, b); fclose(b); }
            convertV5(old, v4, mid); convertV7(mid, &S); ok = legacy = 1;
        }
        free(old); free(mid); fclose(f);
    }
    if (ok) backupWorld(curSave);   /* a copy of the world as it was before this play session */
    if (ok) {
        if (!S.worldName[0]) snprintf(S.worldName, sizeof S.worldName, "Mój świat");
        if (legacy) { finishLegacy(); setMsgC("Świat jest teraz 25x większy! Twój stary świat leży na środku - nowe tereny powstają, gdy do nich podejdziesz.", 0x90ff90); }
        if (!S.worldSeed) S.worldSeed = (S.rng ^ 0x5EED1234u) | 1;
        int any = 0; for (int j = 0; j < NREG; j++) for (int i = 0; i < NREG; i++) any |= S.regionGen[j][i];
        if (!any) S.regionGen[2][2] = 1;
    }
    return ok;
}
static void slotPath(int k, char *out, int n) { if (k == 0) snprintf(out, n, "%s", SAVEFILE); else snprintf(out, n, DIR_WORLDS "/minesurvival_save_%d.dat", k + 1); }
/* ---- folders, migration of the old flat layout, rotating backups ---- */
#ifdef _WIN32
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#else
#define MKDIR(p) mkdir(p, 0755)
#endif
static int fileExists(const char *p) { FILE *f = fopen(p, "rb"); if (f) { fclose(f); return 1; } return 0; }
static int copyFile(const char *src, const char *dst) {
    FILE *a = fopen(src, "rb"); if (!a) return 0; FILE *b = fopen(dst, "wb"); if (!b) { fclose(a); return 0; }
    char buf[65536]; size_t r; int ok = 1; while ((r = fread(buf, 1, sizeof buf, a)) > 0) if (fwrite(buf, 1, r, b) != r) { ok = 0; break; }
    fclose(a); if (fclose(b) != 0) ok = 0; return ok;
}
static void moveIntoFolder(const char *oldp, const char *newp) {
    if (!fileExists(oldp) || fileExists(newp)) return;
    if (rename(oldp, newp) != 0 && copyFile(oldp, newp)) remove(oldp);
}
static void setupFolders(void) {
    MKDIR(DIR_WORLDS); MKDIR(DIR_SET); MKDIR(DIR_BAK);
    char o[96], n[96];
    for (int k = 0; k < MAXSLOT; k++) {   /* old flat files -> Swiaty/ (also their .kopia files) */
        if (k == 0) snprintf(o, sizeof o, "minesurvival_save.dat"); else snprintf(o, sizeof o, "minesurvival_save_%d.dat", k + 1);
        slotPath(k, n, sizeof n); moveIntoFolder(o, n);
        char o2[110], n2[110]; snprintf(o2, sizeof o2, "%s.kopia", o); snprintf(n2, sizeof n2, DIR_BAK "/%s.kopia", o); moveIntoFolder(o2, n2);
        snprintf(o2, sizeof o2, "%s.v5.bak", o); snprintf(n2, sizeof n2, DIR_BAK "/%s.v5.bak", o); moveIntoFolder(o2, n2);
        snprintf(o2, sizeof o2, "%s.v4.bak", o); snprintf(n2, sizeof n2, DIR_BAK "/%s.v4.bak", o); moveIntoFolder(o2, n2);
    }
    moveIntoFolder("minesurvival_settings.txt", DIR_SET "/minesurvival_settings.txt");
    moveIntoFolder("minesurvival_servers.txt", DIR_SET "/minesurvival_servers.txt");
    moveIntoFolder("minesurvival_mp_gracz.dat", DIR_SET "/minesurvival_mp_gracz.dat");
}
/* keep the last 5 copies of every world: "Kopie zapasowe/<world file>_kopia1..5.dat", the oldest one is replaced */
static void backupWorld(const char *path) {
    if (!fileExists(path)) return;
    const char *base = strrchr(path, '/'); base = base ? base + 1 : path;
    char best[160] = ""; time_t bt = 0;
    for (int k = 1; k <= 5; k++) {
        char p[160]; snprintf(p, sizeof p, DIR_BAK "/%.*s_kopia%d.dat", (int)(strlen(base) > 4 ? strlen(base) - 4 : strlen(base)), base, k);
        struct stat st; if (stat(p, &st) != 0) { snprintf(best, sizeof best, "%s", p); break; }
        if (!best[0] || st.st_mtime < bt) { bt = st.st_mtime; snprintf(best, sizeof best, "%s", p); }
    }
    if (best[0]) copyFile(path, best);
}
static void checkSave(void) {
    hasSave = 0; time_t best = 0;
    for (int k = 0; k < MAXSLOT; k++) {
        char p[80]; slotPath(k, p, sizeof p);
        FILE *f = fopen(p, "rb"); if (!f) continue;
        uint32_t m = 0; int ok = fread(&m, 4, 1, f) == 1 && (m == MAGIC || m == MAGIC_V5 || m == MAGIC_V4); fclose(f);
        if (!ok) continue;
        struct stat st; time_t t = stat(p, &st) == 0 ? st.st_mtime : 0;
        if (!hasSave || t > best) { best = t; snprintf(curSave, sizeof curSave, "%s", p); }
        hasSave = 1;
    }
}

