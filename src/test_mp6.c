#include "game.c"
static uint32_t fb[SW * SH]; static Input in;
static void frame(void) { game_frame(&in, 1.0f / 60, fb); memset(in.pressed, 0, sizeof in.pressed); in.lmbp = in.rmbp = 0; }
static void run(float s) { for (int i = 0; i < (int)(s * 60); i++) frame(); }
int main(int argc, char **argv) {
    int host = argc > 1 && !strcmp(argv[1], "host");
    srand(host ? 1 : 2); remove(SAVEFILE); game_init(); snprintf(myName, 24, host ? "Host" : "Kumpel");
    skinShirt = host ? 1 : 4; skinHair = host ? 2 : 3;
    if (host) {
        newGame(1); S.time = 0.3f; netHostBegin();
        int px = (int)S.px, py = (int)S.py;
        S.obj[py + 2][px + 3] = O_CHEST; int c = chestNew(px + 3, py + 2);
        S.chest[c].s[0].item = I_SWORD4; S.chest[c].s[0].cnt = 1; S.chest[c].s[0].dur = 900; S.chest[c].s[0].ench = E_FIRE | (2 << 5); S.chest[c].s[0].lvl = 3;
        for (int t = 0; t < 60 * 20 && !NP[1].active; t++) frame();
        run(4);
        printf("[host] client skin %d/%d\n", NP[1].skin[0], NP[1].skin[1]); fflush(stdout);
        Mob *z = spawnMob(M_SLIME, NP[1].x + 1.5f, NP[1].y); z->hp = 3; run(3);
        Mob *g = spawnBossT(M_ICEGOLEM, NP[1].x + 6, NP[1].y); g->t1 = 0.5f; run(3);
        printf("[host] golem alive=%d client hp=%d\n", g->type == M_ICEGOLEM, NP[1].hp); fflush(stdout);
        for (int i = 0; i < MAXMOB; i++) S.mob[i].type = 0;
        S.pvp = 1; run(4);
        printf("[host] after pvp: my hp %.0f lastHitBy=%d\n", S.hp, lastHitBy); fflush(stdout);
        run(5);
        printf("[host] client y=%.1f in cave=%d level=%d\n", NP[1].y, NP[1].y >= CAVE0, NP[1].level); fflush(stdout);
        run(3); netStop(1);
    } else {
        run(0.5f);
        if (!netJoinTcp("127.0.0.1")) { printf("[client] connect failed\n"); return 1; }
        for (int t = 0; t < 60 * 20 && mode != MODE_PLAY; t++) frame();
        run(1);
        int hx = (int)NP[0].x, hy = (int)NP[0].y;
        S.px = hx + 2.5f; S.py = hy + 3.5f; run(0.5f);
        WBuf b; wb_init(&b, MSG_CHESTREQ); wb_u16(&b, hx + 3); wb_u16(&b, hy + 2); netSendTo(0, &b, 1); chestWaitX = hx + 3; chestWaitY = hy + 2; run(1);
        if (mode == MODE_INV && openChest >= 0) { moveStack(&S.chest[openChest].s[0], 0, NINV); in.pressed[K_ESC] = 1; frame(); }
        int si = -1; for (int i = 0; i < NINV; i++) if (S.inv[i].item == I_SWORD4) si = i;
        printf("[client] sword from chest: ench=%d lvl=%d\n", si >= 0 ? S.inv[si].ench : -1, si >= 0 ? S.inv[si].lvl : -1); fflush(stdout);
        if (si >= 0) { Slot t = S.inv[0]; S.inv[0] = S.inv[si]; S.inv[si] = t; S.sel = 0; }
        run(1.5f);
        int xp0 = S.xp + S.level * 1000, kills0 = S.stat[ST_KILLS];
        for (int k = 0; k < 60; k++) { int zi = -1; for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == M_SLIME) zi = i;
            if (zi >= 0) { Mob *m = &S.mob[zi]; S.px = m->x + 1; S.py = m->y; atkCd = 0; doAttack(m); } frame(); }
        run(1);
        printf("[client] zombie kill: xp gained=%d kills %d->%d\n", S.xp + S.level * 1000 - xp0, kills0, S.stat[ST_KILLS]); fflush(stdout);
        int vis = 0; for (int k = 0; k < 180; k++) { for (int a = 0; a < 96; a++) if (arrows[a].t > 0 && arrows[a].owner == 255) vis++; frame(); }
        printf("[client] saw boss projectiles=%d effects chill=%.1f hp=%.0f\n", vis > 0, S.eff[EF_CHILL], S.hp); fflush(stdout);
        run(2.5f);
        S.hp = maxHp(); S.px = NP[0].x + 1; S.py = NP[0].y; run(0.5f);
        printf("[client] pvp flag=%d\n", S.pvp); fflush(stdout);
        for (int k = 0; k < 4; k++) { pvpAttack(0, 20); run(0.3f); }
        run(2);
        int ex, ey; for (int y = 0; y < SURF; y++) for (int x = 0; x < WW; x++) if (S.obj[y][x] == O_CAVEDOWN) { ex = x; ey = y; y = SURF; break; }
        S.px = ex + 0.5f; S.py = ey + 0.5f; S.caveCd = 0; caveTravel(); run(4);
        printf("[client] in cave=%d\n", S.py >= CAVE0); fflush(stdout);
        run(4);
        printf("[client] final mode=%d err=%s\n", mode, netError);
    }
    return 0;
}
