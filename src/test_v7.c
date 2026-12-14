#include "game.c"
static uint32_t fb[SW * SH]; static Input in;
static void shot(const char *name) { char p[128]; snprintf(p, sizeof p, "shots/%s.ppm", name); FILE *f = fopen(p, "wb"); fprintf(f, "P6 %d %d 255\n", SW, SH); for (int i = 0; i < SW * SH; i++) { unsigned char c[3] = {fb[i] >> 16, fb[i] >> 8, fb[i]}; fwrite(c, 3, 1, f); } fclose(f); }
static void step(int n) { for (int i = 0; i < n; i++) { game_frame(&in, 1.0f / 60, fb); memset(in.pressed, 0, sizeof in.pressed); in.lmbp = in.rmbp = 0; in.ntext = 0; } }
static void click(int x, int y) { in.mx = x; in.my = y; in.lmbp = 1; in.lmb = 1; step(1); in.lmb = 0; step(1); }
static void type(const char *s) { snprintf(in.text, 64, "%s", s); in.ntext = strlen(s); step(1); }
static void mouseTile(int tx, int ty) { in.mx = (int)(tx * TS + 8 - camx); in.my = (int)(ty * TS + 8 - camy); }
int main() {
    for (int k = 0; k < MAXSLOT; k++) { char p[80]; slotPath(k, p, 80); remove(p); }
    srand(7); game_init(); step(5);
    /* title -> Jeden gracz -> Nowy świat (survival) */
    click(SW / 2, 130 + 5); printf("mode after 'Jeden gracz' = %d (SPLIST=%d)\n", mode, MODE_SPLIST);
    click(197 + 50, 304 + 10); printf("new world mode=%d name=%s\n", mode, newWorldName);
    click(170 + 200 + 40, 210 + 10); /* Trudny */
    click(170 + 90, 256 + 12); printf("created: mode=%d creative=%d diff=%d name=%s save=%s\n", mode, S.creative, S.diff, S.worldName, curSave);
    int rocks = 0, stone = 0; for (int y = 0; y < SURF; y++) for (int x = 0; x < WW; x++) if (S.ground[y][x] == G_STONE) { stone++; if (S.obj[y][x] == O_ROCK) rocks++; }
    printf("stone biome tiles %d rocks %d (%.1f%%)\n", stone, rocks, 100.0 * rocks / (stone ? stone : 1));
    for (int i = 0; i < 600; i++) step(1);
    /* furniture: place wardrobe, store item, fireplace cook */
    { int x = (int)S.px, y = (int)S.py - 2; for (int j = -3; j <= 3; j++) for (int i = -4; i <= 4; i++) { S.obj[y + j][x + i] = 0; S.ground[y + j][x + i] = G_FLOOR; }
      int furn[] = {I_BOOKSHELF, I_SOFA, I_WARDROBE, I_PLANTPOT, I_PAINTING, I_FIREPLACE, I_BARREL, I_CANDLE, I_NIGHTSTAND, I_CLOCK};
      for (int k = 0; k < 10; k++) { memset(&S.inv[0], 0, sizeof(Slot)); S.inv[0].item = furn[k]; S.inv[0].cnt = 1; S.sel = 0; int tx = x - 4 + k % 5 * 2, ty = y - 2 + (k / 5) * 2; S.px = tx + 0.5f; S.py = ty + 1.5f; step(1); mouseTile(tx, ty); in.rmbp = 1; step(2); }
      int placed = 0; for (int j = -3; j <= 3; j++) for (int i = -5; i <= 5; i++) if (S.obj[y + j][x + i] >= O_BOOKSHELF) placed++;
      printf("furniture placed %d/10\n", placed);
      S.time = 0.8f; step(60); shot("v7_furniture");
      int wx = -1, wy = -1; for (int j = -3; j <= 3; j++) for (int i = -5; i <= 5; i++) if (S.obj[y + j][x + i] == O_WARDROBE) { wx = x + i; wy = y + j; }
      S.px = wx + 0.5f; S.py = wy + 1.5f; step(2); mouseTile(wx, wy); in.rmbp = 1; step(2); printf("wardrobe opens storage: mode=%d tab=%d chest=%d\n", mode, invTab, openChest); in.pressed[K_ESC] = 1; step(2);
      int fx = -1, fy = -1; for (int j = -3; j <= 3; j++) for (int i = -5; i <= 5; i++) if (S.obj[y + j][x + i] == O_FIREPLACE) { fx = x + i; fy = y + j; }
      S.px = fx + 0.5f; S.py = fy + 1.5f; S.inv[0].item = I_RAWMEAT; S.inv[0].cnt = 3; S.sel = 0; step(2); mouseTile(fx, fy); in.rmbp = 1; step(2); printf("fireplace cooked: %d\n", countItem(I_COOKED));
      S.time = 0.3f; }
    mode = MODE_PLAY; in.pressed[K_ESC] = 1; step(2); printf("pause=%d ", mode == MODE_PAUSE); click(SW / 2, 300 + 10); printf("saved & quit mode=%d\n", mode);
    /* second world: creative */
    click(SW / 2, 118 + 28 + 5); step(2); click(197 + 50, 304 + 10);
    in.pressed[8] = 1; step(1); for (int i = 0; i < 10; i++) { in.pressed[8] = 1; step(1); } type("Budowanie");
    click(324 + 70, 130 + 10); click(170 + 90, 256 + 12);
    printf("creative world: creative=%d name=%s slot=%s\n", S.creative, S.worldName, curSave);
    step(30); float hp0 = S.hp; damagePlayer(50, S.px + 1, S.py); S.hunger = 10; step(2); printf("creative: hp %.0f->%.0f hunger %.0f\n", hp0, S.hp, S.hunger);
    { int x = (int)S.px + 2, y = (int)S.py; S.obj[y][x] = O_ROCK; mouseTile(x, y); memset(&S.inv[0], 0, sizeof(Slot)); S.sel = 0; in.lmb = 1; in.lmbp = 1; step(2); in.lmb = 0; printf("creative instant break: obj=%d\n", S.obj[y][x]);
      S.inv[0].item = I_WALLS; S.inv[0].cnt = 5; mouseTile(x, y); in.rmbp = 1; step(2); printf("creative place keeps items: obj=%d cnt=%d\n", S.obj[y][x], S.inv[0].cnt); }
    in.pressed['E'] = 1; step(2); printf("creative inv tab=%d\n", invTab); in.mx = 304 + 5 * 24 + 5; in.my = 46 + 5; in.down[K_SHIFT] = 1; in.lmbp = 1; step(1); in.down[K_SHIFT] = 0; in.mx = 320 + 24 * 3; in.my = 60; step(2); shot("v7_creative_inv");
    int any = 0; for (int i = 0; i < NINV; i++) if (S.inv[i].item) any++; printf("items in inventory after shift-click: %d\n", any);
    in.pressed[K_ESC] = 1; step(2);
    { Mob *z = spawnMob(M_ZOMBIE, S.px + 1, S.py); S.time = 0.8f; step(120); printf("zombie near creative player, hp=%.0f (zombie alive %d)\n", S.hp, z->type == M_ZOMBIE); }
    S.playTime = 3 * 3600 + 25 * 60; saveGame(); mode = MODE_TITLE; step(2);
    click(SW / 2, 118 + 28 + 5); step(3); shot("v7_worlds"); printf("worlds: "); for (int k = 0; k < MAXSLOT; k++) if (worlds[k].exists) printf("[%d %s %s day %d] ", k, worlds[k].name, worlds[k].creative ? "kreatywny" : DIFF_NAME[worlds[k].diff], worlds[k].day); printf("\n");
    /* double-click first world */
    int y0 = 40; click(200, y0 + 10); in.mx = 200; in.my = y0 + 10; in.lmbp = 1; step(1); printf("double click -> mode=%d world=%s\n", mode, S.worldName);
    mode = MODE_TITLE; step(2);
    /* multiplayer browser + add server */
    click(SW / 2, 118 + 28 * 2 + 5); printf("mp mode=%d\n", mode);
    click(20 + 60, 270 + 10); printf("add server mode=%d\n", mode); type("Serwer Kuby"); in.pressed[K_ENTER] = 1; step(1); type("192.168.1.15"); in.pressed[K_ENTER] = 1; step(2);
    printf("servers=%d %s %s mode=%d\n", nServers, servers[0].name, servers[0].ip, mode);
    step(5); shot("v7_mp");
    FILE *f = fopen(SRVFILE, "r"); char l[100] = ""; if (f) { fgets(l, 100, f); fclose(f); } printf("servers file: %s", l);
    return 0;
}
