/* Linux test harness v2 */
#include "game.c"
static uint32_t fb[SW * SH];
static Input in;
static void shot(const char *name) {
    char p[128]; snprintf(p, sizeof p, "shots/%s.ppm", name);
    FILE *f = fopen(p, "wb"); fprintf(f, "P6 %d %d 255\n", SW, SH);
    for (int i = 0; i < SW * SH; i++) { unsigned char c[3] = {fb[i] >> 16, fb[i] >> 8, fb[i]}; fwrite(c, 3, 1, f); }
    fclose(f);
}
static void step(int frames) {
    for (int i = 0; i < frames; i++) {
        game_frame(&in, 1.0f / 60, fb);
        memset(in.pressed, 0, sizeof in.pressed); in.lmbp = in.rmbp = 0; in.wheel = 0;
    }
}
static void press(int k) { in.pressed[k] = 1; in.down[k] = 1; step(1); in.down[k] = 0; }
static void mouseTile(int tx, int ty) { in.mx = (int)(tx * TS + 8 - camx); in.my = (int)(ty * TS + 8 - camy); }
static void click(int x, int y) { in.mx = x; in.my = y; in.lmb = 1; in.lmbp = 1; step(1); in.lmb = 0; step(1); }
static void selectItem(int it) {
    for (int i = 0; i < NINV; i++) if (S.inv[i].item == it) { if (i >= 9) { Slot t = S.inv[8]; S.inv[8] = S.inv[i]; S.inv[i] = t; S.sel = 8; } else S.sel = i; return; }
}
static void placeAt(int it, int tx, int ty) {
    selectItem(it); S.obj[ty][tx] = O_NONE; if (!walkGround(S.ground[ty][tx])) S.ground[ty][tx] = G_GRASS;
    step(1); mouseTile(tx, ty); in.rmbp = 1; step(1);
}
int main(int argc, char **argv) {
    remove(SAVEFILE); srand(7);
    game_init(); step(30); shot("01_title");
    in.mx = SW / 2; in.my = 152; in.lmbp = 1; step(1); step(2); shot("02_newgame");
    newGame(1); step(10);
    int px = (int)S.px, py = (int)S.py, fx = -1, fy = -1;
    for (int r = 1; r < 6 && fx < 0; r++) for (int j = -r; j <= r && fx < 0; j++) for (int i = -r; i <= r && fx < 0; i++)
        if (inW(px + i, py + j) && S.obj[py + j][px + i] == O_TREE) { fx = px + i; fy = py + j; }
    if (fx >= 0) { S.px = fx + 0.5f; S.py = fy + 1.6f; step(1); mouseTile(fx, fy); in.lmb = 1; in.lmbp = 1; step(60 * 4); in.lmb = 0; step(20);
        printf("tree chop: obj=%d wood=%d quest=%d\n", S.obj[fy][fx], countItem(I_WOOD), S.quest); }
    shot("03_chop");
    addItem(I_WOOD, 60); addItem(I_STONE, 40); addItem(I_IRONORE, 6); addItem(I_COAL, 10); addItem(I_LEATHER, 8);
    addItem(I_RAWMEAT, 3); addItem(I_BERRY, 6); addItem(I_FIBER, 10); addItem(I_WOOL, 3); addItem(I_IRON, 6); addItem(I_FEATHER, 3); addItem(I_BONE, 4); addItem(I_SEEDS, 5);
    /* craft workbench via UI */
    press('C'); step(2);
    click(304 + 2, 72 + 2); /* select first recipe (workbench) */
    click(312 + 20, 282 + 10); step(70);
    printf("workbench crafted=%d count=%d\n", S.crafted[I_WORKBENCH], countItem(I_WORKBENCH));
    press(K_ESC); step(2);
    px = (int)S.px; py = (int)S.py;
    placeAt(I_WORKBENCH, px + 1, py - 1);
    placeAt(I_FURNACE, px - 1, py - 1);
    printf("furnace count before place? %d\n", countItem(I_FURNACE));
    press('C'); step(2);
    click(304 + 39 + 2, 72 + 2); /* wood pickaxe */
    click(312 + 20, 282 + 10); step(70);
    click(304 + 3 * 39 + 2, 72 + 2); step(1); /* stone pick selected */
    in.mx = 340; in.my = 190; step(50); shot("04_crafting");
    click(312 + 20, 282 + 10); step(20); shot("05_crafting_progress"); step(60);
    printf("pick1=%d pick2=%d\n", countItem(I_PICK1), countItem(I_PICK2));
    /* furnace tab: craft iron? category MAT */
    click(304 + 5 * 52 + 10, 30); step(2);
    click(304 + 3 * 39 + 2, 72 + 2); click(478 + 20, 282 + 10); step(200);
    printf("iron after smelt=%d\n", countItem(I_IRON));
    click(304 + 1 * 52 + 10, 30); step(2); in.mx = 200; in.my = 150; step(5); shot("06_weapons_tab");
    click(304 + 3 * 39 + 2, 72 + 2); click(312 + 20, 282 + 10); step(90); /* diamond? index3 = sword4, no mats -> sword3 is 2 */
    click(304 + 2 * 39 + 2, 72 + 2); click(312 + 20, 282 + 10); step(90);
    printf("sword3=%d quest=%d\n", countItem(I_SWORD3), S.quest);
    press(K_ESC); step(2);
    /* build defenses and torch, then night */
    px = (int)S.px; py = (int)S.py;
    addItem(I_TOWER, 1); addItem(I_SPIKES, 2); addItem(I_CAMPFIRE, 1); addItem(I_WALLS, 4); addItem(I_CHEST, 1); addItem(I_FLOOR, 6); addItem(I_TORCH, 4); addItem(I_GOLEMCORE, 1);
    placeAt(I_CAMPFIRE, px + 2, py + 1); placeAt(I_TOWER, px - 3, py + 1); placeAt(I_SPIKES, px + 3, py - 2);
    placeAt(I_CHEST, px + 1, py + 2);
    for (int i = -2; i <= 0; i++) placeAt(I_FLOOR, px + i, py + 2);
    placeAt(I_GOLEMCORE, px - 2, py - 2);
    printf("chest obj=%d golems=%d\n", S.obj[py + 2][px + 1], countMob(M_GOLEM));
    S.time = 0.8f; step(5);
    spawnMob(M_ZOMBIE, S.px + 5, S.py - 2); spawnMob(M_SKELETON, S.px + 6, S.py + 2); spawnMob(M_SPIDER, S.px - 5, S.py + 3); spawnMob(M_BRUTE, S.px + 4, S.py + 4);
    Mob *w = spawnMob(M_WOLF, S.px + 1.5f, S.py); selectItem(I_BONE);
    for (int k = 0; k < 6 && w->type == M_WOLF; k++) { in.mx = (int)(w->x * TS - camx); in.my = (int)((w->y - 0.4f) * TS - camy); in.rmbp = 1; step(1); }
    printf("wolf type now=%d (dog=%d)\n", w->type, M_DOG);
    selectItem(I_TORCH);
    S.hp = 100; step(90); S.hp = 100;
    shot("07_night");
    printf("hp=%.0f temp=%.0f hostile=%d kills=%d\n", S.hp, S.temp, countKind(K_HOSTILE), S.stat[ST_KILLS]);
    press('E'); step(2); in.mx = 100; in.my = 150; step(3); shot("08_inventory");
    press('E'); step(2);
    /* open chest */
    mouseTile(px + 1, py + 2); in.rmbp = 1; step(2); in.mx = 352; in.my = 88; step(2); shot("09_chest"); press(K_ESC); step(2);
    press('M'); step(2); shot("10_map"); press('M'); step(1);
    /* day, rain, different biomes */
    S.time = 0.3f; S.rain = 1; step(5); shot("11_rain");
    /* find snow and desert */
    for (int y = 0; y < WH; y += 3) for (int x = 0; x < WW; x += 3) if (S.ground[y][x] == G_SNOW && S.obj[y][x] == O_NONE) { S.px = x + 0.5f; S.py = y + 0.5f; goto snow; }
    snow: S.rain = 0; step(60); shot("12_snow");
    for (int y = 0; y < WH; y += 3) for (int x = 0; x < WW; x += 3) if (S.ground[y][x] == G_DESERT && S.obj[y][x] == O_NONE) { S.px = x + 0.5f; S.py = y + 0.5f; goto des; }
    des: step(60); shot("13_desert");
    for (int y = 0; y < WH; y += 2) for (int x = 0; x < WW; x += 2) if (S.obj[y][x] == O_DIAMOND) { S.px = x + 0.5f; S.py = y + 1.5f; goto dia; }
    dia: step(60); shot("14_mountains");
    int counts[G_COUNT] = {0}; for (int y = 0; y < WH; y++) for (int x = 0; x < WW; x++) counts[S.ground[y][x]]++;
    for (int g = 0; g < G_COUNT; g++) printf("%s:%d ", GNAME[g], counts[g]); printf("\n");
    int oc[O_COUNT] = {0}; for (int y = 0; y < WH; y++) for (int x = 0; x < WW; x++) oc[S.obj[y][x]]++;
    printf("trees %d pines %d rocks %d coal %d iron %d gold %d diamond %d cactus %d\n", oc[O_TREE], oc[O_PINE], oc[O_ROCK], oc[O_COAL], oc[O_IRON], oc[O_GOLD], oc[O_DIAMOND], oc[O_CACTUS]);
    /* boss */
    S.px = WW / 2; S.py = WH / 2; for (int j = -4; j <= 4; j++) for (int i = -4; i <= 4; i++) { S.ground[(int)S.py + j][(int)S.px + i] = G_GRASS; S.obj[(int)S.py + j][(int)S.px + i] = 0; }
    S.time = 0.8f; addItem(I_ALTAR, 1); addItem(I_CRYSTAL, 1); placeAt(I_ALTAR, (int)S.px, (int)S.py - 2); selectItem(I_CRYSTAL); mouseTile((int)S.px, (int)S.py - 2); in.rmbp = 1; step(1);
    step(30); S.hp = 100; shot("15_boss"); printf("boss=%d\n", countMob(M_BOSS));
    /* long random run */
    int frames = argc > 1 ? atoi(argv[1]) : 60 * 60 * 10;
    srand(3);
    for (int f = 0; f < frames; f++) {
        if (f % 20 == 0) {
            memset(in.down, 0, sizeof in.down);
            in.down["WASD"[rand() % 4]] = 1; if (rand() % 3 == 0) in.down[K_SHIFT] = 1;
            in.mx = rand() % SW; in.my = rand() % SH;
            in.lmb = rand() % 2; in.lmbp = in.lmb; in.rmbp = rand() % 4 == 0;
            if (rand() % 30 == 0) in.pressed['1' + rand() % 9] = 1;
            if (rand() % 200 == 0) in.pressed['Q'] = 1;
            if (rand() % 300 == 0) in.pressed['E'] = 1;
            if (rand() % 300 == 0) in.pressed['C'] = 1;
        }
        if (mode == MODE_DEAD) { printf("died frame %d day %d\n", f, deathDays); newGame(rand() % 3); }
        if (mode == MODE_INV && rand() % 40 == 0) in.pressed[K_ESC] = 1;
        if (mode != MODE_PLAY && mode != MODE_INV && mode != MODE_DEAD) mode = MODE_PLAY;
        if (S.hp < 30) S.hp = 100;
        game_frame(&in, 1.0f / 60, fb);
        memset(in.pressed, 0, sizeof in.pressed); in.lmbp = in.rmbp = 0;
    }
    printf("long run ok day %d hostile=%d passive=%d\n", S.day, countKind(K_HOSTILE), countKind(K_PASSIVE));
    mode = MODE_PLAY; saveGame(); int d = S.day; memset(&S, 0, sizeof S); printf("load=%d day=%d/%d\n", loadGame(), S.day, d);
    return 0;
}
