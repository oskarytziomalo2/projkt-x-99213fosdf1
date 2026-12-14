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
static int findObj(int o, int y0, int y1, int *ox, int *oy) { for (int y = y0; y < y1; y++) for (int x = 0; x < WW; x++) if (S.obj[y][x] == o) { *ox = x; *oy = y; return 1; } return 0; }
static void clearMobs(void) { for (int i = 0; i < MAXMOB; i++) S.mob[i].type = 0; }
static int strongest(int t) { for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == t) return i; return -1; }
static void bossFight(int type, const char *nm, float gx, float gy, int cave) {
    clearMobs(); S.px = gx; S.py = gy; S.hp = maxHp(); step(5);
    Mob *b = spawnBossT(type, S.px + 5, S.py);
    float h0 = b->hp; int frames = 0, pdmg = 0;
    float hp0 = S.hp;
    for (; frames < 60 * 25; frames++) {
        if (S.hp < 60) { pdmg += (int)(maxHp() - S.hp); S.hp = maxHp(); }
        in.mx = (int)(b->x * TS - camx); in.my = (int)((b->y - 0.5f) * TS - camy); in.lmb = 1; in.lmbp = (frames % 10) == 0;
        if (hypotf(b->x - S.px, b->y - S.py) > 2) { float dx = b->x - S.px, dy = b->y - S.py, l = hypotf(dx, dy); moveBox(&S.px, &S.py, dx / l * 0.05f, dy / l * 0.05f, 0.3f, 0); }
        step(1);
        if (frames == 300) { char s[64]; snprintf(s, 64, "v6_boss_%s", nm); shot(s); }
        if (!b->type) break;
    }
    in.lmb = 0;
    int proj = 0; for (int a = 0; a < 96; a++) if (arrows[a].t > 0) proj++;
    printf("boss %s: hp %.0f -> %.0f after %d frames, player took ~%d dmg, alive=%d projectiles=%d\n", nm, h0, b->type ? b->hp : 0, frames, pdmg + (int)(hp0 - S.hp), b->type != 0, proj);
    clearMobs(); (void)cave;
}
int main(int argc, char **argv) {
    remove(SAVEFILE); srand(11);
    game_init(); step(10); shot("v6_title");
    newGame(1); step(10);
    printf("structs %d:", S.nst); int cnt[NSTRUCT_T] = {0}; for (int k = 0; k < S.nst; k++) cnt[S.st[k].type]++; for (int t = 0; t < NSTRUCT_T; t++) printf(" %s=%d", SRNAME[t], cnt[t]); printf("\n");
    int open = 0, lava = 0, ores[O_COUNT] = {0}, ents = 0;
    for (int y = CAVE0; y < WH; y++) for (int x = 0; x < WW; x++) { if (S.obj[y][x] != O_CAVEROCK) open++; if (S.ground[y][x] == G_LAVA) lava++; ores[S.obj[y][x]]++; }
    for (int y = 0; y < SURF; y++) for (int x = 0; x < WW; x++) if (S.obj[y][x] == O_CAVEDOWN) ents++;
    printf("cave open %d lava %d ruby %d amethyst %d obsidian %d diamond %d entrances %d ladders %d\n", open, lava, ores[O_RUBY], ores[O_AMETHYST], ores[O_OBSIDIAN], ores[O_DIAMOND], ents, ores[O_CAVEUP]);
    /* ---- give gear ---- */
    memset(S.inv, 0, sizeof S.inv);
    addItem(I_SWORD4, 1); addItem(I_TORCH, 20); addItem(I_PICK4, 1); addItem(I_BOAT, 1); addItem(I_SADDLE, 1); addItem(I_AMETHYST, 30); addItem(I_EMERALD, 60);
    addItem(I_IRON, 40); addItem(I_GOLD, 20); addItem(I_DIAMOND, 10); addItem(I_ENCHTABLE, 1); addItem(I_MAP, 1); addItem(I_BOW, 1); addItem(I_ARROW, 64);
    S.armor.item = I_ARMOR4; S.armor.cnt = 1; S.armor.dur = armorDur(I_ARMOR4);
    /* ---- cave travel ---- */
    int ex, ey; findObj(O_CAVEDOWN, 0, SURF, &ex, &ey);
    S.px = ex + 0.5f; S.py = ey - 0.5f; S.time = 0.3f; step(2);
    in.down['S'] = 1; step(25); in.down['S'] = 0;
    printf("after walking onto stairs: py=%.1f (cave=%d) caves stat %d\n", S.py, S.py >= CAVE0, S.stat[ST_CAVES]);
    S.sel = 1; S.inv[1] = S.inv[1]; for (int i = 0; i < 9; i++) if (S.inv[i].item == I_TORCH) S.sel = i;
    step(60); shot("v6_cave_torch");
    for (int i = 0; i < 9; i++) if (S.inv[i].item == I_SWORD4) S.sel = i;
    step(30); shot("v6_cave_dark");
    /* mine an amethyst */
    int ax, ay; if (findObj(O_AMETHYST, CAVE0, WH, &ax, &ay)) { S.px = ax + 0.5f; S.py = ay + 1.5f; if (!boxFree(S.px, S.py, 0.3f, 0)) S.obj[ay + 1][ax] = 0; for (int i = 0; i < 9; i++) if (S.inv[i].item == I_PICK4) S.sel = i;
        step(3); mouseTile(ax, ay); in.lmb = 1; step(120); in.lmb = 0; printf("amethyst mined stat=%d count=%d xp=%d lvl=%d\n", S.stat[ST_AMETHYST], countItem(I_AMETHYST), S.xp, S.level); }
    /* spawn activity in caves */
    for (int k = 0; k < 600; k++) { S.spawnT = 0; step(1); }
    printf("cave mobs: spider %d miner %d bat %d\n", countMob(M_CAVESPIDER), countMob(M_MINER), countMob(M_BAT));
    shot("v6_cave_mobs");
    /* ladder up */
    int lx, ly; findObj(O_CAVEUP, CAVE0, WH, &lx, &ly); S.px = lx + 0.5f; S.py = ly + 1.5f; S.caveCd = 0; step(2);
    in.down['W'] = 1; step(20); in.down['W'] = 0; printf("ladder up: py=%.1f surface=%d\n", S.py, S.py < SURF);
    clearMobs();
    /* ---- village ---- */
    int vk = -1; for (int k = 0; k < S.nst; k++) if (S.st[k].type == SR_VILLAGE) { vk = k; break; }
    if (vk >= 0) {
        S.px = S.st[vk].x + 0.5f; S.py = S.st[vk].y + 1.5f; S.time = 0.35f;
        for (int k = 0; k < 400; k++) step(1);
        int nv = 0; for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type && MI[S.mob[i].type].kind == K_VILLAGER) nv++;
        printf("village NPCs: %d found=%d\n", nv, S.st[vk].found); shot("v6_village");
        /* talk to villager -> quest */
        int vi = strongest(M_VILLAGER);
        if (vi >= 0) { Mob *v = &S.mob[vi]; S.px = v->x + 1; S.py = v->y; step(1); in.mx = (int)(v->x * TS - camx); in.my = (int)((v->y - 0.4f) * TS - camy); in.rmbp = 1; step(2);
            char b[100]; vqText(b, 100); printf("village quest: %s | dlg: %.60s\n", b, dlgText);
            if (S.vqType == 1) addItem(S.vqItem, S.vqNeed); else S.vqHave = S.vqNeed;
            int em = countItem(I_EMERALD); in.rmbp = 1; step(2); printf("quest done: vq=%d emeralds %d->%d vquests=%d\n", S.vqType, em, countItem(I_EMERALD), S.stat[ST_VQUESTS]); shot("v6_villager_talk"); }
        int si = strongest(M_SMITH);
        if (si >= 0) { Mob *v = &S.mob[si]; S.px = v->x + 1; S.py = v->y; for (int i = 0; i < 9; i++) if (S.inv[i].item == I_SWORD4) S.sel = i; step(1);
            in.mx = (int)(v->x * TS - camx); in.my = (int)((v->y - 0.4f) * TS - camy); in.rmbp = 1; step(2); printf("smith tab mode=%d tab=%d\n", mode, invTab);
            in.mx = 340; in.my = 200; in.lmbp = 1; in.lmb = 1; step(1); in.lmb = 0; step(1); in.mx = 340; in.my = 200; in.lmbp = 1; in.lmb = 1; step(1); in.lmb = 0;
            in.mx = 500; in.my = 300; step(3); shot("v6_smith"); printf("sword lvl %d dur %d/%d\n", selSlot()->lvl, selSlot()->dur, slotMaxDur(selSlot())); press(K_ESC); step(2); }
        int pi = strongest(M_PRIEST);
        if (pi >= 0) { Mob *v = &S.mob[pi]; S.px = v->x + 1; S.py = v->y; step(1); in.mx = (int)(v->x * TS - camx); in.my = (int)((v->y - 0.4f) * TS - camy); in.rmbp = 1; step(2); in.mx = 500; in.my = 330; step(2); shot("v6_priest"); press(K_ESC); step(2); }
        /* raid */
        S.raidT = 0; S.time = 0.705f; int tries = 0; while (!S.raidOn && tries++ < 30) { S.raidT = 0; S.time = 0.705f; raidTick(0.01f); }
        int raiders = 0; for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type && (S.mob[i].flags & MF_RAID)) raiders++;
        printf("raid on=%d raiders=%d\n", S.raidOn, raiders);
        step(240); shot("v6_raid");
        for (int i = 0; i < MAXMOB; i++) if (S.mob[i].flags & MF_RAID) { netKiller = 0; killMob(&S.mob[i]); }
        int em0 = countItem(I_EMERALD); step(5); printf("raid ended on=%d raids=%d emeralds %d->%d\n", S.raidOn, S.stat[ST_RAIDS], em0, countItem(I_EMERALD));
    }
    /* ---- enchant ---- */
    {
        clearMobs(); int x = (int)S.px, y = (int)S.py + 2; S.obj[y][x] = O_ENCHANT; S.ground[y][x] = G_GRASS; step(1);
        for (int i = 0; i < 9; i++) if (S.inv[i].item == I_SWORD4) S.sel = i;
        S.level = 15; mouseTile(x, y); in.rmbp = 1; step(2); printf("enchant tab mode=%d tab=%d\n", mode, invTab);
        in.mx = 312; in.my = 126 + 50 * 1 + 33; in.lmbp = 1; in.lmb = 1; step(1); in.lmb = 0; step(2);
        in.mx = 450; in.my = 100; step(2); shot("v6_enchant");
        printf("sword ench type=%d lvl=%d (%s)\n", enchType(selSlot()), enchLvl(selSlot()), ENAME[enchType(selSlot())]);
        press(K_ESC); step(2);
    }
    /* ---- skills tab, achievements ---- */
    S.skillPts = 3; press('K'); step(2); in.mx = 560; in.my = 72 + 12; in.lmbp = 1; in.lmb = 1; step(1); in.lmb = 0; step(2); shot("v6_skills"); printf("skill HP=%d maxHp=%.0f\n", S.skill[SK_HP], maxHp());
    in.mx = 304 + 2 * 106 + 30; in.my = 15; in.lmbp = 1; step(2); in.mx = 10; in.my = 10; step(2); shot("v6_ach"); printf("achievements %d/%d\n", achCount(), NACH); press(K_ESC); step(2);
    /* ---- horse ---- */
    clearMobs(); { Mob *h = spawnMob(M_HORSE, S.px + 1.2f, S.py); for (int i = 0; i < 9; i++) if (S.inv[i].item == I_SADDLE) S.sel = i;
        if (!S.inv[S.sel].item || S.inv[S.sel].item != I_SADDLE) { S.inv[8].item = I_SADDLE; S.inv[8].cnt = 1; S.sel = 8; }
        step(1); in.mx = (int)(h->x * TS - camx); in.my = (int)((h->y - 0.4f) * TS - camy); in.rmbp = 1; step(2);
        float x0 = S.px; in.down['D'] = 1; step(60); in.down['D'] = 0; printf("riding=%d moved %.1f tiles in 1s\n", S.riding, S.px - x0); shot("v6_horse");
        press('F'); step(2); printf("after F riding=%d horses=%d\n", S.riding, countMob(M_HORSE)); }
    /* ---- boat on water ---- */
    {   int wx = -1, wy = -1; for (int y = 30; y < SURF - 30 && wx < 0; y++) for (int x = 30; x < WW - 30; x++) if (S.ground[y][x] == G_DEEP && walkGround(S.ground[y][x - 1]) == 0) { int ok = 1; for (int j = -3; j <= 3; j++) for (int i = -3; i <= 3; i++) if (S.ground[y + j][x + i] != G_DEEP) ok = 0; if (ok) { wx = x; wy = y; break; } }
        S.px = wx + 0.5f; S.py = wy + 0.5f; float x0 = S.px; in.down['D'] = 1; step(60); in.down['D'] = 0; printf("boat: moved %.1f on deep water sail=%d\n", S.px - x0, S.stat[ST_SAIL]); shot("v6_boat"); }
    /* ---- islands ---- */
    for (int k = 0; k < S.nst; k++) if (S.st[k].type == SR_ISLAND) { S.px = S.st[k].x + 0.5f; S.py = S.st[k].y + 1.5f; step(30); shot("v6_island"); printf("island found=%d islands=%d\n", S.st[k].found, S.stat[ST_ISLANDS]); break; }
    /* ---- seasons ---- */
    for (int k = 0; k < S.nst; k++) if (S.st[k].type == SR_VILLAGE) { S.px = S.st[k].x + 0.5f; S.py = S.st[k].y + 3.5f; break; }
    S.day = 13; step(30); shot("v6_autumn"); S.day = 19; S.time = 0.3f; step(30); shot("v6_winter");
    { int wx2 = -1, wy2 = -1; for (int y = 30; y < SURF - 30 && wx2 < 0; y++) for (int x = 30; x < WW - 30; x++) if (S.ground[y][x] == G_WATER && S.ground[y][x + 1] == G_WATER && S.ground[y][x + 2] == G_WATER && walkGround(S.ground[y][x - 1])) { wx2 = x; wy2 = y; break; }
      int b = countItem(I_BOAT); removeItem(I_BOAT, b); S.px = wx2 - 0.5f; S.py = wy2 + 0.5f; in.down['D'] = 1; step(40); in.down['D'] = 0; printf("winter ice walk: onWater=%d px moved to %.1f (start %d)\n", isWaterG(S.ground[(int)S.py][(int)S.px]), S.px, wx2);
      S.day = 25; step(3); printf("spring thaw: on water=%d\n", isWaterG(S.ground[(int)S.py][(int)S.px])); addItem(I_BOAT, 1); }
    /* ---- map ---- */
    press('M'); step(2); shot("v6_map"); press('M'); step(1);
    /* ---- bosses ---- */
    for (int i = 0; i < 9; i++) if (S.inv[i].item == I_SWORD4) S.sel = i;
    S.armor.dur = 9999;
    int sx, sy; findObj(O_NONE, 50, SURF, &sx, &sy);
    for (int y = 40; y < SURF - 40; y++) { int x = 200; if (S.ground[y][x] == G_SNOW) { sx = x; sy = y; break; } }
    bossFight(M_ICEGOLEM, "golem", S.px, S.py, 0);
    bossFight(M_BOSS, "king", S.px, S.py, 0);
    findObj(O_CAVEUP, CAVE0, WH, &lx, &ly); bossFight(M_SPIDERQ, "queen", lx + 0.5f, ly + 2.5f, 1);
    S.time = 0.8f; bossFight(M_DRAGON, "dragon", S.spawnX, S.spawnY, 0);
    /* boss kill credit */
    { clearMobs(); Mob *b = spawnBossT(M_DRAGON, S.px + 3, S.py); b->hp = 1; netKiller = 0; hurtMob(b, 5, 1, 0); step(3); printf("dragon kill: stat=%d wings=%d sword=%d lvl=%d\n", S.stat[ST_B_DRAGON], countItem(I_ACC_WINGS), countItem(I_DRAGONSWORD), S.level); }
    /* summon rules */
    { clearMobs(); S.inv[0].item = I_TOTEMICE; S.inv[0].cnt = 1; S.sel = 0; S.px = S.spawnX; S.py = S.spawnY; S.obj[(int)S.py][(int)S.px] = 0; step(1); in.mx = 300; in.my = 200; in.rmbp = 1; step(2); printf("totem on grass: golems=%d msg=%s\n", countMob(M_ICEGOLEM), msg); }
    /* skin menu */
    skinPrev = MODE_PAUSE; mode = MODE_SKIN; step(3); in.mx = SW / 2 - 40 + 4 * 24 + 5; in.my = 84 + 14 + 5; in.lmbp = 1; step(2); shot("v6_skin"); printf("skin shirt=%d\n", skinShirt); mode = MODE_PLAY;
    /* save / load */
    saveGame(); int lvl = S.level, d = S.day; memset(&S, 0, sizeof S); printf("load=%d level %d/%d day %d/%d\n", loadGame(), S.level, lvl, S.day, d);
    /* long random run */
    mode = MODE_PLAY; int frames = argc > 1 ? atoi(argv[1]) : 6000; srand(5);
    for (int f = 0; f < frames; f++) {
        if (f % 20 == 0) { memset(in.down, 0, sizeof in.down); in.down["WASD"[rand() % 4]] = 1; in.mx = rand() % SW; in.my = rand() % SH; in.lmb = rand() % 2; in.lmbp = in.lmb; in.rmbp = rand() % 4 == 0;
            if (rand() % 20 == 0) in.pressed['1' + rand() % 9] = 1; if (rand() % 400 == 0) in.pressed['K'] = 1; if (rand() % 300 == 0) in.pressed['E'] = 1;
            if (rand() % 500 == 0) { S.px = 20 + rand() % (WW - 40); S.py = 20 + rand() % (WH - 40); } }
        if (mode != MODE_PLAY && mode != MODE_INV) mode = MODE_PLAY;
        if (mode == MODE_INV && rand() % 40 == 0) in.pressed[K_ESC] = 1;
        if (f % 1500 == 700) S.time = 0.75f;
        game_frame(&in, 1.0f / 60, fb); memset(in.pressed, 0, sizeof in.pressed); in.lmbp = in.rmbp = 0;
    }
    printf("long run ok day %d level %d deaths %d\n", S.day, S.level, S.stat[ST_DEATHS]);
    return 0;
}
