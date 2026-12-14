/* v3 test harness */
#include "game.c"
static uint32_t fb[SW * SH]; static Input in;
static void shot(const char *name) {
    char p[128]; snprintf(p, sizeof p, "shots/%s.ppm", name);
    FILE *f = fopen(p, "wb"); fprintf(f, "P6 %d %d 255\n", SW, SH);
    for (int i = 0; i < SW * SH; i++) { unsigned char c[3] = {fb[i] >> 16, fb[i] >> 8, fb[i]}; fwrite(c, 3, 1, f); }
    fclose(f);
}
static void step(int n) { for (int i = 0; i < n; i++) { game_frame(&in, 1.0f / 60, fb); memset(in.pressed, 0, sizeof in.pressed); in.lmbp = in.rmbp = 0; in.wheel = 0; } }
static void press(int k) { in.pressed[k] = 1; in.down[k] = 1; step(1); in.down[k] = 0; }
static void mouseTile(int tx, int ty) { in.mx = (int)(tx * TS + 8 - camx); in.my = (int)(ty * TS + 8 - camy); }
static void click(int x, int y) { in.mx = x; in.my = y; in.lmb = 1; in.lmbp = 1; step(1); in.lmb = 0; step(1); }
static void selectItem(int it) { for (int i = 0; i < NINV; i++) if (S.inv[i].item == it) { if (i >= 9) { Slot t = S.inv[8]; S.inv[8] = S.inv[i]; S.inv[i] = t; S.sel = 8; } else S.sel = i; return; } }
static int gotoBiome(int g, int needEmpty) {
    for (int r = 0; r < WW; r += 2) for (int k = 0; k < 400; k++) {
        float a = k * 0.0157f; int x = WW / 2 + (int)(cosf(a) * r), y = WH / 2 + (int)(sinf(a) * r);
        if (!inW(x, y)) continue;
        int cnt = 0;
        for (int j = -3; j <= 3; j++) for (int i = -3; i <= 3; i++) if (inW(x + i, y + j) && S.ground[y + j][x + i] == g) cnt++;
        if (cnt >= 45 && (!needEmpty || S.obj[y][x] == O_NONE)) { S.px = x + 0.5f; S.py = y + 0.5f; S.obj[y][x] = 0; return 1; }
    }
    return 0;
}
int main(int argc, char **argv) {
    remove(SAVEFILE); srand(9);
    game_init(); step(20); shot("v3_01_title");
    newGame(1); step(10);
    int counts[G_COUNT] = {0}; for (int y = 0; y < WH; y++) for (int x = 0; x < WW; x++) counts[S.ground[y][x]]++;
    for (int g = 0; g < G_COUNT; g++) printf("%s:%d ", GNAME[g], counts[g]); printf("\nstructures: %d\n", S.nst);
    int sc[NSTRUCT_T] = {0}; for (int k = 0; k < S.nst; k++) sc[S.st[k].type]++; for (int t = 0; t < NSTRUCT_T; t++) printf("  %s: %d\n", SRNAME[t], sc[t]);
    S.time = 0.25f;
    const char *bn[] = {"grass", "forest", "swamp", "jungle", "savanna", "mycel", "desert", "snow", "stone"};
    int bg[] = {G_GRASS, G_FOREST, G_SWAMP, G_JUNGLE, G_SAVANNA, G_MYCEL, G_DESERT, G_SNOW, G_STONE};
    for (int i = 0; i < 9; i++) {
        if (!gotoBiome(bg[i], 1)) { printf("no biome %s\n", bn[i]); continue; }
        for (int k = 0; k < 200; k++) { S.animalT = 0; S.spawnT = 99; updateMobs(0.016f); }
        step(90); char nm[64]; snprintf(nm, 64, "v3_b_%s", bn[i]); shot(nm);
    }
    /* structure visit */
    if (S.nst) { S.px = S.st[0].x + 0.5f; S.py = S.st[0].y + 6.5f; step(60); printf("found struct %s: %d\n", SRNAME[S.st[0].type], S.st[0].found); shot("v3_struct"); }
    for (int k = 1; k < S.nst; k++) if (S.st[k].type == SR_TEMPLE) { S.px = S.st[k].x + 1.5f; S.py = S.st[k].y + 7.5f; step(60); shot("v3_temple"); break; }
    /* inventory with lots of items */
    int give[] = {I_WOOD, I_STONE, I_IRON, I_GOLD, I_DIAMOND, I_EMERALD, I_SAND, I_GLASS, I_CLAY, I_BOTTLE, I_BERRY, I_APPLE, I_MUSHROOM, I_SHROOMG, I_SUGAR, I_FEATHER,
                  I_BONE, I_RAWMEAT, I_CARROT, I_POTATO, I_FUR, I_LEATHER, I_SHELL, I_STRING, I_COAL, I_CACTUSF, I_WOOL, I_EGG, I_WHEAT, I_PUMPKIN};
    for (unsigned k = 0; k < sizeof give / sizeof *give; k++) addItem(give[k], 30);
    addItem(I_CAULDRON, 1); addItem(I_WORKBENCH, 1); addItem(I_FURNACE, 1); addItem(I_SHEARS, 1); addItem(I_BUCKET, 1); addItem(I_SHOVEL, 1); addItem(I_SPEAR, 1); addItem(I_LANTERN, 1);
    gotoBiome(G_GRASS, 1); int px = (int)S.px, py = (int)S.py;
    for (int j = -3; j <= 3; j++) for (int i = -3; i <= 3; i++) { S.obj[py + j][px + i] = 0; S.ground[py + j][px + i] = G_GRASS; }
    S.obj[py - 1][px + 1] = O_CAULDRON; S.obj[py - 1][px - 1] = O_WORKBENCH; S.obj[py + 1][px - 1] = O_FURNACE;
    printf("pre-craft mode %d hp %.0f dead %.1f\n", mode, S.hp, playerDeadT); catSelPending = C_MAGIC; openInventory(0); step(3); printf("inv mode %d\n", mode);
    click(304 + 2, GRID_Y + 2); click(320, DET_Y + 104); step(80);
    printf("potion heal crafted: %d\n", countItem(I_POT_HEAL));
    click(304 + 6 * 39 + 2, GRID_Y + 2); step(2); in.mx = 200; in.my = 300; step(3);
    shot("v3_alchemy");
    click(304 + 2 * 39 + 5, 34); step(2); in.mx = 200; in.my = 300; step(2); shot("v3_build");
    press(K_ESC); step(2);
    /* drink potion, equip amulet */
    addItem(I_POT_SPEED, 1); addItem(I_ACC_WIND, 1); addItem(I_POT_NIGHT, 1);
    in.mx = 20; in.my = 200; selectItem(I_POT_SPEED); in.rmbp = 1; step(2); selectItem(I_ACC_WIND); in.rmbp = 1; step(2); selectItem(I_POT_NIGHT); in.rmbp = 1; step(2);
    printf("speed eff %.0f acc %d night %.0f bottles %d\n", S.eff[EF_SPEED], S.acc.item, S.eff[EF_NIGHT], countItem(I_BOTTLE));
    press('E'); step(2); in.mx = 270; in.my = 96; step(2); shot("v3_inventory"); press('E'); step(2);
    /* trader */
    Mob *t = spawnMob(M_TRADER, S.px + 2, S.py); t->atk = 200; t->seed = 77;
    step(2); in.mx = (int)(t->x * TS - camx); in.my = (int)((t->y - 0.4f) * TS - camy); in.rmbp = 1; step(2);
    printf("mode inv=%d tab=%d\n", mode == MODE_INV, invTab);
    int em0 = countItem(I_EMERALD); click(548 + 20, 72 + 8); printf("emeralds %d -> %d trades %d\n", em0, countItem(I_EMERALD), S.stat[ST_TRADES]);
    in.mx = 200; in.my = 300; step(2); shot("v3_trade"); press(K_ESC); step(2);
    /* shear sheep, milk cow, shovel, bucket */
    Mob *sh = spawnMob(M_SHEEP, S.px + 1.5f, S.py + 1); selectItem(I_SHEARS); step(1); in.mx = (int)(sh->x * TS - camx); in.my = (int)((sh->y - 0.4f) * TS - camy); in.rmbp = 1; step(2);
    Mob *cw = spawnMob(M_COW, S.px - 1.5f, S.py + 1); selectItem(I_BUCKET); step(1); in.mx = (int)(cw->x * TS - camx); in.my = (int)((cw->y - 0.4f) * TS - camy); in.rmbp = 1; step(2);
    printf("sheared %d wool %d milk %d\n", sh->tame, countItem(I_WOOL), countItem(I_BUCKET_M));
    /* night in mycel + fireflies, storm */
    gotoBiome(G_SWAMP, 1); S.time = 0.8f; step(120); shot("v3_swamp_night");
    gotoBiome(G_MYCEL, 1); S.time = 0.8f; step(60); shot("v3_mycel_night");
    gotoBiome(G_FOREST, 1); S.time = 0.4f; S.rain = 1; S.storm = 1; lightningT = 0.3f; step(1); shot("v3_storm"); S.rain = 0; S.storm = 0;
    press('M'); step(2); printf("map without item: mode=%d (expect play)\n", mode == MODE_MAP);
    printf("map exists in world: %d\n", mapExists());
    addItem(I_MAP, 1); press('M'); step(2); shot("v5_map_fog"); press('M'); step(1);
    /* death -> grave -> respawn at bed */
    { float t0 = S.time; step(10); printf("mode before death test %d time %f->%f dead %.1f fade %.2f msg\n", mode, t0, S.time, playerDeadT, sleepFade); } mode = MODE_PLAY; for (int i = 0; i < MAXMOB; i++) S.mob[i].type = 0; memset(S.inv, 0, sizeof S.inv); addItem(I_MAP, 1); addItem(I_WOOD, 20); addItem(I_DIAMOND, 5);
    gotoBiome(G_GRASS, 1); int bx = (int)S.px + 2, by = (int)S.py; S.obj[by][bx] = O_BED;
    step(40); mouseTile(bx, by); step(1); mouseTile(bx, by); { int sv = S.sel; S.inv[S.sel].item = 0; in.rmbp = 1; step(2); S.sel = sv; }
    printf("hasBed %d bed %.0f,%.0f\n", S.hasBed, S.bedX, S.bedY);
    float dx = S.px + 30, dy = S.py; S.px = dx; S.py = dy; addItem(I_KINGSWORD, 1); int nItems = 0; for (int i = 0; i < 36; i++) if (S.inv[i].item) nItems++;
    S.hp = 0; game_frame(&in, 1.0f / 60, fb); printf("after 1 frame hp %.2f dead %.2f mode %d px %.1f\n", S.hp, playerDeadT, mode, S.px); step(1); shot("v5_dead");
    printf("dead %.1f graves:", playerDeadT); int gidx = -1; for (int g = 0; g < MAXGRAVE; g++) if (S.graves[g].used) { gidx = g; int c = 0; for (int i = 0; i < 40; i++) c += S.graves[g].s[i].item != 0; printf(" [%d,%d items=%d/%d obj=%d]", S.graves[g].x, S.graves[g].y, c, nItems, S.obj[S.graves[g].y][S.graves[g].x]); } printf("\n");
    step(60 * 6); printf("after respawn dead=%.1f pos %.1f,%.1f (bed %d,%d) hp %.0f inv sword=%d\n", playerDeadT, S.px, S.py, bx, by, S.hp, countItem(I_KINGSWORD));
    if (gidx >= 0) { S.px = S.graves[gidx].x + 0.5f; S.py = S.graves[gidx].y + 1.5f; step(2); mouseTile(S.graves[gidx].x, S.graves[gidx].y); int sv = S.sel; for (int i=0;i<9;i++) if(!S.inv[i].item) S.sel=i; in.rmbp = 1; step(2); S.sel = sv;
        printf("after grave take: sword=%d grave used=%d obj=%d\n", countItem(I_KINGSWORD), S.graves[gidx].used, S.obj[S.graves[gidx].y][S.graves[gidx].x]); }
    /* boss: die during boss -> 30s; all dead -> boss leaves */
    Mob *bs = spawnBoss(S.px + 6, S.py); printf("boss hp %.0f max %.0f\n", bs->hp, bs->hx);
    S.hp = 0; step(2); printf("dead with boss: wait %.1f boss alive %d\n", playerDeadT, countMob(M_BOSS));
    step(60 * 31); printf("respawned dead=%.1f boss alive %d\n", playerDeadT, countMob(M_BOSS));
    /* king sword kill */
    bs = spawnBoss(S.px + 1.2f, S.py); selectItem(I_KINGSWORD); float h0 = bs->hp; S.hp = 50;
    for (int k = 0; k < 10; k++) { in.mx = (int)(bs->x * TS - camx); in.my = (int)((bs->y - 0.5f) * TS - camy); in.lmb = 1; in.lmbp = 1; step(30); }
    in.lmb = 0; printf("kingsword: boss hp %.0f -> %.0f, player hp %.0f (lifesteal)\n", h0, bs->type ? bs->hp : 0, S.hp);
    for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == M_BOSS) S.mob[i].type = 0;
    step(5); shot("v5_after");
    /* long random run */
    int frames = argc > 1 ? atoi(argv[1]) : 60 * 60 * 8;
    srand(3);
    for (int f = 0; f < frames; f++) {
        if (f % 20 == 0) {
            memset(in.down, 0, sizeof in.down);
            in.down["WASD"[rand() % 4]] = 1; if (rand() % 3 == 0) in.down[K_SHIFT] = 1;
            in.mx = rand() % SW; in.my = rand() % SH;
            in.lmb = rand() % 2; in.lmbp = in.lmb; in.rmbp = rand() % 4 == 0;
            if (rand() % 20 == 0) in.pressed['1' + rand() % 9] = 1;
            if (rand() % 300 == 0) in.pressed['E'] = 1;
            if (rand() % 300 == 0) in.pressed['C'] = 1;
            if (rand() % 600 == 0) { S.px = 20 + rand() % (WW - 40); S.py = 20 + rand() % (WH - 40); }
        }
        if (f % 7200 == 3600) S.time = 0.75f;
        if (mode == MODE_DEAD) { printf("died frame %d\n", f); newGame(rand() % 3); }
        if (mode == MODE_INV && rand() % 40 == 0) in.pressed[K_ESC] = 1;
        if (mode != MODE_PLAY && mode != MODE_INV && mode != MODE_DEAD) mode = MODE_PLAY;
        if (S.hp < 30 && playerDeadT <= 0 && rand() % 50) S.hp = 100;
        game_frame(&in, 1.0f / 60, fb);
        if (f % 4 == 0) { int16_t ab[735 * 8]; audio_render(ab, 735 * 4); }
        memset(in.pressed, 0, sizeof in.pressed); in.lmbp = in.rmbp = 0;
    }
    printf("long run ok day %d hostile=%d passive=%d neutral=%d quest=%d\n", S.day, countKind(K_HOSTILE), countKind(K_PASSIVE), countKind(K_NEUTRAL), S.quest);
    mode = MODE_PLAY; saveGame(); int d = S.day; memset(&S, 0, sizeof S); int ok = loadGame(); printf("load=%d day=%d/%d\n", ok, S.day, d);
    return 0;
}
