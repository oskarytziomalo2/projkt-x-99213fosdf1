#include "game.c"
static uint32_t fb[SW * SH];
static Input in;
static void shot(const char *name) {
    char p[128]; snprintf(p, sizeof p, "shots/v13_%s.ppm", name);
    FILE *f = fopen(p, "wb"); fprintf(f, "P6 %d %d 255\n", SW, SH);
    for (int i = 0; i < SW * SH; i++) { unsigned char c[3] = {fb[i] >> 16, fb[i] >> 8, fb[i]}; fwrite(c, 3, 1, f); }
    fclose(f);
}
static void step(int frames) { for (int i = 0; i < frames; i++) { game_frame(&in, 1.0f / 60, fb); memset(in.pressed, 0, sizeof in.pressed); in.lmbp = in.rmbp = 0; in.wheel = 0; in.ntext = 0; } }
static void press(int k) { in.pressed[k] = 1; in.down[k] = 1; step(1); in.down[k] = 0; }
static void mouseTile(int tx, int ty) { in.mx = (int)(tx * TS + 8 - camx); in.my = (int)(ty * TS + 8 - camy); }
static void click(int x, int y) { in.mx = x; in.my = y; in.lmb = 1; in.lmbp = 1; step(1); in.lmb = 0; step(1); }
static void sel(int it) { for (int i = 0; i < NINV; i++) if (S.inv[i].item == it) { if (i >= 9) { Slot t = S.inv[8]; S.inv[8] = S.inv[i]; S.inv[i] = t; S.sel = 8; } else S.sel = i; return; } }
int main(void) {
    srand(3); game_init(); step(5);
    /* loading screen via new world */
    scanWorlds(); snprintf(newWorldName, sizeof newWorldName, "Test62"); mode = MODE_NEWWORLD; nwHardcore = 1; nwCreative = 0; step(2); shot("01_newworld");
    loadNW_creative = 0; loadNW_diff = 1; loadNW_hc = 1; beginLoading(2, freeSlot());
    step(1); shot("02_loading"); step(80);
    printf("mode after load=%d (play=%d) hardcore=%d abyss=%d\n", mode, MODE_PLAY, S.hardcore, S.abyssGen);
    step(10); shot("03_play");
    /* big crafting */
    addItem(I_WOOD, 80); addItem(I_IRON, 20); addItem(I_WOOL, 6); addItem(I_LEATHER, 6); addItem(I_GLASS, 6); addItem(I_GOLD, 4); addItem(I_CLAY, 10);
    int px = (int)S.px, py = (int)S.py;
    S.obj[py - 2][px] = O_WORKBENCH;
    press('C'); step(3); printf("craft open mode=%d invTab=%d\n", mode, invTab); shot("04_craft");
    click(10 + 50, 58 + 22 * (C_FURN + 1) + 8); step(3); shot("05_craft_furn");
    /* search */
    click(60, 40); in.text[0] = 'l'; in.text[1] = 'a'; in.ntext = 2; step(1); step(2); shot("06_craft_search");
    press(K_ESC); press(K_ESC); step(2); printf("closed mode=%d\n", mode);
    /* craft bench via recipe */
    for (int r = 0; r < NRC; r++) if (RC[r].out == I_ARMCHAIR) { recSel = r; craftCat = -1; }
    craftSearch[0] = 0; press('C'); step(2); click(446 + 10, SH - 70 + 10); step(120);
    printf("armchair=%d\n", countItem(I_ARMCHAIR)); press(K_ESC); step(2);
    /* place with rotation */
    addItem(I_BENCH, 2); addItem(I_SOFA, 1); addItem(I_BATH, 1); addItem(I_PIANO, 1); addItem(I_CHANDELIER, 1); addItem(I_VASE, 1); addItem(I_DESK, 1); addItem(I_TOILET, 1); addItem(I_FLOORLAMP, 1);
    int items[] = {I_ARMCHAIR, I_BENCH, I_SOFA, I_BATH, I_PIANO, I_CHANDELIER, I_VASE, I_DESK, I_TOILET, I_FLOORLAMP};
    for (int k = 0; k < 10; k++) {
        int tx = px - 4 + k, ty = py + 2; S.obj[ty][tx] = 0; S.ground[ty][tx] = G_FLOOR; S.ground[ty - 1][tx] = G_FLOOR;
        S.px = tx + 0.5f; S.py = ty - 0.6f; sel(items[k]); step(1); mouseTile(tx, ty); if (k == 1) { press('R'); } step(1); in.rmbp = 1; step(2);
    }
    printf("placed: %d %d %d rot bench=%d\n", S.obj[py + 2][px - 4], S.obj[py + 2][px - 3], S.obj[py + 2][px + 5], rotOf(px - 3, py + 2));
    sel(I_BENCH); mouseTile(px - 2, py); step(3); shot("07_furniture");
    /* sit on armchair */
    S.hp = 40; S.inv[S.sel].item = 0; S.sel = 0; for (int i = 0; i < 9; i++) if (!S.inv[i].item) { S.sel = i; break; }
    S.px = px - 4 + 0.5f; S.py = py + 1.4f; step(1); mouseTile(px - 4, py + 2); in.rmbp = 1; step(2);
    printf("sitting=%d hp=%.1f\n", sitting, S.hp); step(120); printf("hp after sit=%.1f\n", S.hp); shot("08_sit");
    in.down['D'] = 1; step(2); in.down['D'] = 0; printf("sitting after move=%d\n", sitting);
    /* keybind panel */
    mode = MODE_PAUSE; kbPanel = 1; step(2); shot("09_keys"); kbPanel = 0; mode = MODE_PLAY;
    /* weather */
    S.fog = 1; S.fogLeft = 999; S.wind = 1; S.windDir = 1; S.rain = 0; step(400); shot("10_fog");
    S.fog = 0; S.day = 3 * 7 * 0 + 20; printf("season=%d\n", seasonOf(S.day));
    S.rain = 1; S.storm = 1; step(3); shot("11_weather");
    for (int k = 0; k < 5; k++) lightningStrike(S.px + 3 + k, S.py - 2);
    step(5); S.rain = 0; S.storm = 0;
    /* fishing minigame */
    addItem(I_ROD, 1); sel(I_ROD); fishGameStart(S.px + 2, S.py); step(10); shot("12_fish");
    printf("fishgame on=%d item=%d\n", fg.on, fg.item);
    fg.needle = fg.zc; fg.dir = 0; fg.speed = 0; in.lmbp = 1; in.lmb = 1; step(1); in.lmb = 0; printf("fishgame after=%d fishrec=%.2f %s\n", fg.on, S.fishRec[0], msg);
    /* abyss */
    S.py += CAVE0; S.px = 300; S.py = CAVE0 + 300; addItem(I_ABYSSKEY, 1); sel(I_ABYSSKEY); step(2); mouseTile((int)S.px, (int)S.py); in.rmbp = 1; step(3);
    printf("in abyss=%d at %.1f,%.1f ground=%d\n", inAbyss(S.px, S.py), S.px, S.py - CAVE0, S.ground[(int)S.py][(int)S.px]);
    step(30); shot("13_abyss");
    int ax, ay; abyssArena(&ax, &ay); printf("altar obj=%d\n", S.obj[ay][ax] == O_ABYSSALTAR);
    S.px = ax + 0.5f; S.py = ay + 1.7f; S.hp = 999; step(2); S.inv[S.sel].item = 0; mouseTile(ax, ay); in.rmbp = 1; step(2);
    printf("lord=%d\n", countMob(M_ABYSSLORD));
    for (int k = 0; k < 400; k++) { S.hp = maxHp(); playerDeadT = 0; step(1); if (k == 200) shot("14_lord"); }
    for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == M_ABYSSLORD) { S.mob[i].hp = S.mob[i].hx * 0.4f; }
    for (int k = 0; k < 300; k++) { S.hp = maxHp(); playerDeadT = 0; step(1); if (k == 150) shot("15_lord2"); }
    for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == M_ABYSSLORD) killMob(&S.mob[i]);
    step(5); printf("abyssBoss=%d heart=%d\n", S.abyssBoss, countItem(I_ABYSSHEART));
    /* death screen (non-hardcore) */
    S.hardcore = 0; setDmgSrc("Zombie"); S.hp = 0; die(); step(30); shot("16_death"); step(400);
    printf("respawned dead=%.1f\n", playerDeadT);
    /* hardcore death */
    S.hardcore = 1; S.hp = 0; setDmgSrc("Głód"); die(); step(5); shot("17_hardcore"); printf("mode=%d dead=%d\n", mode, MODE_DEAD);
    printf("DONE\n");
    return 0;
}
