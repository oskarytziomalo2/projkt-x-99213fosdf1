#include "game.c"
static uint32_t fb[SW * SH]; static Input in;
static void shot(const char *name) {
    char p[128]; snprintf(p, sizeof p, "shots/%s.ppm", name);
    FILE *f = fopen(p, "wb"); if (!f) return; fprintf(f, "P6 %d %d 255\n", SW, SH);
    for (int i = 0; i < SW * SH; i++) { unsigned char c[3] = {fb[i] >> 16, fb[i] >> 8, fb[i]}; fwrite(c, 3, 1, f); }
    fclose(f);
}
static void step(int n) { for (int i = 0; i < n; i++) { game_frame(&in, 1.0f / 60, fb); memset(in.pressed, 0, sizeof in.pressed); in.lmbp = in.rmbp = 0; in.wheel = 0; } }
static void clearMobs(void) { for (int i = 0; i < MAXMOB; i++) S.mob[i].type = 0; }
static int countT(int t) { int n = 0; for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == t) n++; return n; }
static int selItem(int it) { for (int i = 0; i < 36; i++) if (S.inv[i].item == it) { if (i >= 9) { Slot t = S.inv[0]; S.inv[0] = S.inv[i]; S.inv[i] = t; i = 0; } S.sel = i; return 1; } return 0; }
static void rclickTile(int tx, int ty) { S.px = tx + 0.5f; S.py = ty + 1.5f; if (!boxFree(S.px, S.py, 0.3f, 0)) S.py = ty - 0.5f; step(1); rightClick(tx, ty, 1, tx + 0.5f, ty + 0.5f); }
static void rclickMob(Mob *m) { S.px = m->x + 1; S.py = m->y; rightClick((int)m->x, (int)m->y, 1, m->x, m->y - 0.3f); }
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }

int main(void) {
    remove(SAVEFILE); srand(7);
    game_init(); step(5);
    newGame(1); step(10);
    int cnt[NSTRUCT_T] = {0}; for (int k = 0; k < S.nst; k++) cnt[S.st[k].type]++;
    int ft[3] = {0}; for (int y = 0; y < SURF; y++) for (int x = 0; x < WW; x++) { int o = S.obj[y][x]; if (o == O_APPLETREE) ft[0]++; if (o == O_CHERRYTREE) ft[1]++; if (o == O_GRAPEVINE) ft[2]++; }
    printf("structs=%d dungeons=%d ships=%d wrecks=%d islands=%d | apple=%d cherry=%d grape=%d v9done=%d\n", S.nst, cnt[SR_DUNGEON], cnt[SR_SHIP], cnt[SR_WRECK], cnt[SR_ISLAND], ft[0], ft[1], ft[2], S.v9done);
    memset(S.inv, 0, sizeof S.inv);
    addItem(I_SWORD4, 1); addItem(I_TORCH, 20); addItem(I_PICK4, 1); addItem(I_WHEAT, 20); addItem(I_FISH, 30); addItem(I_SEEDS, 20);
    S.armor.item = I_ARMOR4; S.armor.cnt = 1; S.armor.dur = armorDur(I_ARMOR4);
    S.time = 0.3f; S.rain = 0; S.storm = 0;

    /* ---------- dungeon ---------- */
    int dk = -1; for (int k = 0; k < S.nst; k++) if (S.st[k].type == SR_DUNGEON) { dk = k; break; }
    if (dk >= 0) {
        int ox, oy; dgOrigin(dk, &ox, &oy);
        int levers = 0, doors = 0, spikes = 0, atraps = 0, urns = 0, cracks = 0, chests = 0;
        for (int y = oy; y < oy + dgW(); y++) for (int x = ox; x < ox + dgW(); x++) { int o = S.obj[y][x]; levers += o == O_LEVER; doors += o == O_VAULTDOOR; spikes += o == O_SPIKETRAP; atraps += o == O_ARROWTRAP; urns += o == O_URN; cracks += o == O_DCRACK; chests += o == O_CHEST; }
        printf("dungeon: levers=%d vaultdoors=%d spikes=%d arrowtraps=%d urns=%d cracks=%d chests=%d\n", levers, doors, spikes, atraps, urns, cracks, chests);
        /* walk in: find a free floor tile in the entrance room */
        int sx = ox + 3, sy = oy + (DGN - 1) * DRS + 3; S.px = sx + 0.5f; S.py = sy + 0.5f; clearMobs();
        float hp0 = S.hp; int shots0 = 0;
        for (int f = 0; f < 60 * 8; f++) { if (S.hp < 60) S.hp = maxHp(); step(1); if (f % 30 == 0) for (int a = 0; a < 96; a++) if (arrows[a].t > 0 && arrows[a].enemy) shots0++; }
        printf("inside dungeon 8s: warden=%d dungeon mobs=%d hostile shots seen=%d data=%d hp %.0f->%.0f\n", countT(M_WARDEN), countKind(K_HOSTILE), shots0, S.st[dk].data, hp0, S.hp);
        for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type) printf("  mob %s at %.1f,%.1f dist %.1f hp %.0f\n", MI[S.mob[i].type].name, S.mob[i].x, S.mob[i].y, hypotf(S.mob[i].x - S.px, S.mob[i].y - S.py), S.mob[i].hp);
        printf("  player %.1f,%.1f origin %d,%d\n", S.px, S.py, ox, oy);
        step(1); shot("v9_dungeon");
        /* spike trap */
        int tx = -1, ty = -1; for (int y = oy; y < oy + dgW() && tx < 0; y++) for (int x = ox; x < ox + dgW(); x++) if (S.obj[y][x] == O_SPIKETRAP) { tx = x; ty = y; break; }
        if (tx >= 0) { clearMobs(); S.hp = maxHp(); float h = S.hp; for (int f = 0; f < 240; f++) { S.px = tx + 0.5f; S.py = ty + 0.5f; step(1); } printf("spike trap: hp %.0f -> %.0f\n", h, S.hp); S.hp = maxHp(); }
        /* pull all levers */
        for (int y = oy; y < oy + dgW(); y++) for (int x = ox; x < ox + dgW(); x++) if (S.obj[y][x] == O_LEVER) { S.sel = 0; S.inv[0].item = 0; rclickTile(x, y); }
        step(70);
        doors = 0; for (int y = oy; y < oy + dgW(); y++) for (int x = ox; x < ox + dgW(); x++) doors += S.obj[y][x] == O_VAULTDOOR;
        printf("after levers: vault doors left=%d msg=%s\n", doors, msg);
        /* kill the warden */
        for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == M_WARDEN) { netKiller = 0; S.mob[i].hp = 1; hurtMob(&S.mob[i], 5, 1, 0); }
        step(2); printf("warden killed: data=%d diamonds=%d starmetal=%d maps=%d\n", S.st[dk].data, countItem(I_DIAMOND), countItem(I_STARMETAL), countItem(I_TREASUREMAP));
        clearMobs();
    }

    /* ---------- breeding ---------- */
    S.px = 200.5f; S.py = 100.5f; { int x = (int)S.px, y = (int)S.py; for (int j = -4; j <= 4; j++) for (int i = -4; i <= 4; i++) { S.ground[y + j][x + i] = G_GRASS; S.obj[y + j][x + i] = O_NONE; } }
    clearMobs(); Mob *c1 = spawnMob(M_COW, 201.5f, 100.5f), *c2 = spawnMob(M_COW, 203.5f, 100.5f);
    selItem(I_WHEAT); rclickMob(c1); rclickMob(c2);
    int lv = ((c1->flags & MF_LOVE) != 0) + ((c2->flags & MF_LOVE) != 0);
    S.px = 199.5f; S.py = 100.5f; step(60 * 6);
    int babies = 0; Mob *baby = 0; for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == M_COW && (S.mob[i].flags & MF_BABY)) { babies++; baby = &S.mob[i]; }
    printf("breeding: in love=%d cows=%d babies=%d\n", lv, countT(M_COW), babies);
    step(1); shot("v9_breeding");
    if (baby) { baby->t2 = 0.5f; step(60); printf("baby grew up: baby flag=%d\n", (baby->flags & MF_BABY) != 0); }

    /* ---------- cat ---------- */
    clearMobs(); Mob *cat = spawnMob(M_CAT, 201.5f, 101.5f); selItem(I_FISH);
    for (int k = 0; k < 20 && !(cat->flags & MF_PET); k++) rclickMob(cat);
    printf("cat tamed=%d owner=%d\n", (cat->flags & MF_PET) != 0, cat->pad1);
    S.px = 210.5f; S.py = 100.5f; { int x = 205; for (int i = 0; i < 8; i++) S.obj[100][x + i] = O_NONE; } step(60 * 4);
    printf("cat follows: distance %.1f\n", hypotf(cat->x - S.px, cat->y - S.py));
    step(1); shot("v9_cat");

    /* ---------- fruit + greenhouse ---------- */
    { int x = 200, y = 104; S.obj[y][x] = O_APPLETREE; S.ohp[y][x] = FRUIT_RIPE; S.inv[0].item = 0; S.sel = 0; int a0 = countItem(I_APPLE); rclickTile(x, y); step(5); printf("apple harvest: %d apples, ohp now %d\n", countItem(I_APPLE) - a0, S.ohp[y][x]); }
    { int sd = S.day; S.day = 19; /* winter */ for (int i = 0; i < 6; i++) { S.ground[110][190 + i] = G_FARM; S.obj[110][190 + i] = O_WHEAT; S.ohp[110][190 + i] = 0; S.ground[110][150 + i] = G_FARM; S.obj[110][150 + i] = O_WHEAT; S.ohp[110][150 + i] = 0; }
      S.obj[111][192] = O_GREENHOUSE; printf("season now %d\n", seasonOf(S.day));
      for (int k = 0; k < 60 * 40; k++) { S.growT += 0; step(1); }
      int a = 0, b = 0; for (int i = 0; i < 6; i++) { a += S.ohp[110][190 + i]; b += S.ohp[110][150 + i]; }
      printf("winter growth: near greenhouse=%d far=%d\n", a, b); S.day = sd; }

    /* ---------- fishing / cooking ---------- */
    { addItem(I_ROD3, 1); addItem(I_WORM, 99); selItem(I_ROD3); int c[I_COUNT] = {0}; for (int k = 0; k < 3000; k++) c[v9FishLoot(10, 10)]++;
      printf("fishing rod3: fish=%d salmon=%d gold=%d puffer=%d legend=%d seachest=%d worms left=%d speed=%.2f\n", c[I_FISH], c[I_SALMON], c[I_GOLDFISH], c[I_PUFFER], c[I_LEGENDFISH], c[I_SEACHEST], countItem(I_WORM), v9FishSpeed()); }
    { addItem(I_SEACHEST, 1); selItem(I_SEACHEST); int g0 = countItem(I_GOLD); rightClick(0, 0, 0, S.px, S.py); step(10); printf("sea chest: gold +%d\n", countItem(I_GOLD) - g0); }
    { int x = (int)S.px + 1, y = (int)S.py; S.obj[y][x] = O_STOVE; addItem(I_BREAD, 2); addItem(I_COOKED, 2); addItem(I_MUSHROOM, 2);
      int r = -1; for (int k = 0; k < NRC; k++) if (RC[k].out == I_PIZZA) r = k;
      printf("stove station ok=%d pizza craftable=%d\n", stationOk(ST_STOVE), canCraft(&RC[r]));
      addItem(I_PIZZA, 1); selItem(I_PIZZA); S.hunger = 40; rightClick(0, 0, 0, S.px, S.py); printf("ate pizza: strength=%.0f hunger=%.0f\n", S.eff[EF_STR], S.hunger);
      addItem(I_AQUARIUM, 1); S.obj[y][x] = O_AQUARIUM; S.ohp[y][x] = 0; addItem(I_GOLDFISH, 2); selItem(I_GOLDFISH); rclickTile(x, y); selItem(I_FISH); rclickTile(x, y);
      printf("aquarium fish=%d\n", aqCount((uint16_t)S.ohp[y][x])); }

    /* ---------- tornado ---------- */
    { clearMobs(); S.px = 200.5f; S.py = 100.5f; S.rain = 1; S.storm = 1; S.weatherT = 999; for (int j = -6; j <= 6; j++) for (int i = 0; i < 10; i++) { S.obj[100 + j][190 + i] = O_GRASS; }
      S.tornX = 192; S.tornY = 100.5f; S.tornT = 20; S.tornVX = 2.3f; S.tornVY = 0; float x0 = S.px; float h0 = S.hp;
      for (int k = 0; k < 120; k++) step(1);
      int grass = 0; for (int j = -6; j <= 6; j++) for (int i = 0; i < 10; i++) grass += S.obj[100 + j][190 + i] == O_GRASS;
      printf("tornado: player moved %.2f tiles, hp %.0f -> %.0f, grass left %d/130\n", S.px - x0, h0, S.hp, grass);
      printf("tornado state T=%.1f at %.1f,%.1f player %.1f,%.1f cam %.0f,%.0f\n", S.tornT, S.tornX, S.tornY, S.px, S.py, camx, camy); shot("v9_tornado"); S.tornT = 0; S.rain = 0; S.storm = 0; S.hp = maxHp(); }

    /* ---------- meteor ---------- */
    { float px[1] = {S.px}, py[1] = {S.py}; S.time = 0.8f; S.meteorCd = 9999; meteorStart(px, py, 1); printf("meteor started T=%.1f at %.0f,%.0f\n", meteorT, meteorX, meteorY);
      step(60 * 4); float sx = S.px, sy = S.py; S.px = meteorX + 6; S.py = meteorY + 3; step(1); shot("v9_meteor_fall"); S.px = sx; S.py = sy;
      step(60 * 3); int mx = (int)meteorX, my = (int)meteorY; printf("meteor impact: T=%.2f obj=%s mode=%d\n", meteorT, OB[S.obj[my][mx]].name, mode);
      S.px = meteorX + 2.5f; S.py = meteorY + 0.5f; step(30); shot("v9_meteor_night"); S.time = 0.3f; }

    /* ---------- pirate ship ---------- */
    { int k = -1; for (int i = 0; i < S.nst; i++) if (S.st[i].type == SR_SHIP) { k = i; break; }
      if (k >= 0) { clearMobs(); addItem(I_SHIP, 1); S.px = S.st[k].x + 0.5f; S.py = S.st[k].y + 8.5f; step(60 * 3);
        printf("pirate ship: pirates=%d onWater=%d\n", countT(M_PIRATE), playerOnWater());
        float x0 = S.px; in.down['A'] = 1; step(60); in.down['A'] = 0; printf("ship speed: %.1f tiles/s\n", x0 - S.px);
        S.px = S.st[k].x + 0.5f; S.py = S.st[k].y + 6.5f; step(30); shot("v9_pirates"); clearMobs(); } }

    /* ---------- treasure map ---------- */
    { addItem(I_TREASUREMAP, 1); selItem(I_TREASUREMAP); S.px = 200.5f; S.py = 100.5f; rightClick(0, 0, 0, S.px, S.py);
      printf("treasure: has=%d at %d,%d\n", S.hasTreasure, S.treasureX, S.treasureY);
      addItem(I_SHOVEL, 1); selItem(I_SHOVEL); S.px = S.treasureX + 0.5f; S.py = S.treasureY + 1.5f; step(2); int d0 = countItem(I_DIAMOND);
      shot("v9_treasure_x"); rightClick(0, 0, 0, S.px, S.py); step(5); printf("dug treasure: has=%d diamonds +%d\n", S.hasTreasure, countItem(I_DIAMOND) - d0); }

    /* ---------- storms ---------- */
    { int dx = -1, dy = -1; for (int y = 10; y < SURF - 10 && dx < 0; y += 3) for (int x = 10; x < WW - 10; x += 3) if (S.ground[y][x] == G_DESERT && S.ground[y][x + 1] == G_DESERT) { dx = x; dy = y; break; }
      if (dx >= 0) { S.px = dx + 0.5f; S.py = dy + 0.5f; S.rain = 1; S.weatherT = 999; float t0 = S.thirst; step(60 * 3); printf("sandstorm kind=%d thirst %.1f -> %.1f\n", v9StormKind(), t0, S.thirst); shot("v9_sandstorm"); }
      int sx = -1, sy = -1; for (int y = 10; y < SURF - 10 && sx < 0; y += 3) for (int x = 10; x < WW - 10; x += 3) if (S.ground[y][x] == G_SNOW && S.obj[y][x] == 0) { sx = x; sy = y; break; }
      if (sx >= 0) { S.px = sx + 0.5f; S.py = sy + 0.5f; step(60); printf("blizzard kind=%d temp=%.0f\n", v9StormKind(), S.temp); shot("v9_blizzard"); }
      S.rain = 0; }

    /* ---------- graphics levels: screenshots + timing ---------- */
    { S.px = 200.5f; S.py = 120.5f; mode = MODE_PLAY; clearMobs(); spawnMob(M_COW, 203, 121); spawnMob(M_PIG, 197, 119);
      const float times[3] = {0.25f, 0.63f, 0.8f}; const char *tn[3] = {"day", "sunset", "night"};
      for (int g = 0; g < 4; g++) for (int t = 0; t < 3; t++) {
          gfxLevel = g; S.time = times[t]; selItem(I_TORCH); step(2);
          double t0 = now(); step(30); double ms = (now() - t0) * 1000 / 30;
          char nm[64]; snprintf(nm, 64, "v9_gfx%d_%s", g, tn[t]); shot(nm);
          printf("gfx %s %s: %.2f ms/frame\n", GFXNAME[g], tn[t], ms);
      }
      gfxLevel = 3; int ex = -1, ey = -1; for (int k = 0; k < S.nst; k++) if (S.st[k].type == SR_DUNGEON) { int ox, oy; dgOrigin(k, &ox, &oy); ex = ox + 3; ey = oy + 3; break; }
      if (ex >= 0) { S.px = ex + 0.5f; S.py = ey + 0.5f; step(2); double t0 = now(); step(30); printf("gfx Ultra dungeon: %.2f ms/frame\n", (now() - t0) * 1000 / 30); shot("v9_gfx3_dungeon"); }
      gfxLevel = 2; }

    /* ---------- save / load + old 5.2 layout ---------- */
    { S.level = 7; S.day = 9; saveGame(); int lvl = S.level, d = S.day; memset(&S, 0, sizeof S); int ok = loadGame(); printf("save/load ok=%d level %d/%d day %d/%d v9done=%d\n", ok, S.level, lvl, S.day, d, S.v9done);
      /* write a 5.2-style file: crafted[156], no v9 tail */
      S.nst = 60; S.v9done = 0;
      size_t pre = offsetof(State, st), stOld = sizeof(Struct) * MAXSTRUCT_OLD, mid = offsetof(State, crafted) - offsetof(State, nst);
      size_t head = pre + stOld + mid, off = (head + 156 + 3) & ~(size_t)3, tail = offsetof(State, tornX) - offsetof(State, spawnX);
      uint8_t *buf = calloc(1, off + tail); memcpy(buf, &S, pre); memcpy(buf + pre, S.st, stOld); memcpy(buf + pre + stOld, &S.nst, mid); memcpy(buf + head, S.crafted, 156); memcpy(buf + off, &S.spawnX, tail);
      FILE *f = fopen(curSave, "wb"); fwrite(buf, 1, off + tail, f); fclose(f); free(buf);
      int dn = 0; memset(&S, 0, sizeof S); ok = loadGame(); for (int k = 0; k < S.nst; k++) dn += S.st[k].type == SR_DUNGEON;
      printf("old 5.2 save: ok=%d level=%d day=%d dungeons=%d v9done=%d\n", ok, S.level, S.day, dn, S.v9done); }
    printf("v9 test done\n");
    return 0;
}
