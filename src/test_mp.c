/* two-process multiplayer test over TCP localhost: ./test_mp host | ./test_mp client */
#include "game.c"
#include <time.h>
static uint32_t fb[SW * SH]; static Input in;
static void shot(const char *name) {
    char p[128]; snprintf(p, sizeof p, "shots/%s.ppm", name);
    FILE *f = fopen(p, "wb"); fprintf(f, "P6 %d %d 255\n", SW, SH);
    for (int i = 0; i < SW * SH; i++) { unsigned char c[3] = {fb[i] >> 16, fb[i] >> 8, fb[i]}; fwrite(c, 3, 1, f); }
    fclose(f);
}
static void frame(void) {
    game_frame(&in, 1.0f / 60, fb); memset(in.pressed, 0, sizeof in.pressed); in.lmbp = in.rmbp = 0; in.ntext = 0;
    struct timespec ts = {0, 16000000}; nanosleep(&ts, 0);
}
static void run(float s) { for (int i = 0; i < (int)(s * 60); i++) frame(); }
static void mouseTile(int tx, int ty) { in.mx = (int)(tx * TS + 8 - camx); in.my = (int)(ty * TS + 8 - camy); }
int main(int argc, char **argv) {
    int host = argc > 1 && !strcmp(argv[1], "host");
    srand(host ? 1 : 2);
    remove(SAVEFILE);
    game_init();
    snprintf(myName, 24, host ? "Gospodarz" : "Kolega");
    if (host) {
        newGame(1); S.time = 0.3f; netHostBegin();
        printf("[host] listening, pos %.1f %.1f\n", S.px, S.py); fflush(stdout);
        /* place a chest with loot near spawn for the client */
        int px = (int)S.px, py = (int)S.py;
        S.obj[py + 2][px + 3] = O_CHEST; int c = chestNew(px + 3, py + 2); S.chest[c].s[0].item = I_DIAMOND; S.chest[c].s[0].cnt = 5;
        S.obj[py - 2][px] = O_TREE;
        for (int t = 0; t < 60 * 20 && !NP[1].active; t++) frame();
        printf("[host] client active=%d name=%s\n", NP[1].active, NP[1].name); fflush(stdout);
        run(3);
        /* host chops tree */
        mouseTile(px, py - 2); in.lmb = 1; in.lmbp = 1; run(3.5f); in.lmb = 0;
        printf("[host] tree obj now %d\n", S.obj[py - 2][px]); fflush(stdout);
        /* spawn zombie near client at night */
        S.time = 0.8f;
        Mob *z = spawnMob(M_ZOMBIE, NP[1].x + 3, NP[1].y); (void)z;
        Mob *pig = spawnMob(M_PIG, NP[1].x - 1.5f, NP[1].y); pig->hp = 4;
        printf("[host] spawned zombie + pig near client at %.1f %.1f\n", NP[1].x, NP[1].y); fflush(stdout);
        run(6);
        printf("[host] client hp=%d chest slot0=%d x%d tiles placed by client at (%d,%d)=%d\n", NP[1].hp, S.chest[c].s[0].item, S.chest[c].s[0].cnt, px - 2, py + 1, S.obj[py + 1][px - 2]); fflush(stdout);
        run(2); shot("mp_host");
        run(3);
        printf("[host] chat last: %s\n", chat[0].text); fflush(stdout);
        /* boss fight: client dies -> waits 30 s; then host dies -> boss leaves */
        Mob *bs = spawnBoss(S.px + 8, S.py); printf("[host] boss spawned hp %.0f (2 players)\n", bs->hp); fflush(stdout);
        for (int k = 0; k < 60 * 30 && NP[1].hp > 0; k++) { if (bs->type == M_BOSS) { bs->x = S.px + 8; bs->y = S.py; } frame(); }
        run(1);
        int gc = 0; for (int g = 0; g < MAXGRAVE; g++) if (S.graves[g].used) { int n = 0; for (int i = 0; i < 40; i++) n += S.graves[g].s[i].item != 0; printf("[host] grave of %s at %d,%d items=%d obj=%d\n", S.graves[g].owner, S.graves[g].x, S.graves[g].y, n, S.obj[S.graves[g].y][S.graves[g].x]); gc++; }
        printf("[host] client hp=%d, boss alive=%d graves=%d\n", NP[1].hp, countMob(M_BOSS), gc); fflush(stdout);
        S.hp = 0; run(1);
        printf("[host] host died too: boss alive=%d\n", countMob(M_BOSS)); fflush(stdout);
        run(12);
        gc = 0; for (int g = 0; g < MAXGRAVE; g++) gc += S.graves[g].used;
        printf("[host] after respawns: my dead=%.1f client hp=%d graves left=%d\n", playerDeadT, NP[1].hp, gc); fflush(stdout);
        netStop(1);
    } else {
        run(0.5f);
        if (!netJoinTcp("127.0.0.1")) { printf("[client] connect failed: %s\n", netError); return 1; }
        for (int t = 0; t < 60 * 20 && mode != MODE_PLAY; t++) frame();
        printf("[client] mode=%d worldReady=%d myId=%d ground sample=%d structs=%d\n", mode, netWorldReady, myId, S.ground[WH / 2][WW / 2], S.nst); fflush(stdout);
        run(5);
        int px = (int)S.px, py = (int)S.py;
        printf("[client] host visible=%d at %.1f %.1f; tree at host spot obj=%d\n", NP[0].active, NP[0].x, NP[0].y, S.obj[(int)NP[0].y - 2][(int)NP[0].x]); fflush(stdout);
        /* place a wall */
        addItem(I_WALLW, 5); for (int i = 0; i < 9; i++) if (S.inv[i].item == I_WALLW) S.sel = i;
        int hx = (int)NP[0].x, hy = (int)NP[0].y;
        S.px = hx - 1 + 0.5f; S.py = hy + 0.5f; run(0.3f);
        mouseTile(hx - 2, hy + 1); S.obj[hy + 1][hx - 2] = 0; S.ground[hy + 1][hx - 2] = G_GRASS; in.rmbp = 1; run(0.5f);
        /* open the chest and take the diamonds */
        S.px = hx + 2.5f; S.py = hy + 2.5f; run(0.5f);
        mouseTile(hx + 3, hy + 2); in.rmbp = 1; run(1.0f);
        printf("[client] chest open mode=%d tab=%d chest=%d\n", mode, invTab, openChest); fflush(stdout);
        if (mode == MODE_INV && openChest >= 0) { moveStack(&S.chest[openChest].s[0], 0, NINV); in.pressed[K_ESC] = 1; frame(); }
        printf("[client] diamonds=%d\n", countItem(I_DIAMOND)); fflush(stdout);
        run(3);
        /* attack pig */
        addItem(I_SWORD3, 1); for (int i = 0; i < 9; i++) if (S.inv[i].item == I_SWORD3) S.sel = i;
        int pigFound = 0;
        for (int k = 0; k < 10; k++) {
            for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == M_PIG && hypotf(S.mob[i].x - S.px, S.mob[i].y - S.py) < 8) {
                pigFound = 1; S.px = S.mob[i].x + 1.0f; S.py = S.mob[i].y; run(0.2f);
                in.mx = (int)(S.mob[i].x * TS - camx); in.my = (int)((S.mob[i].y - 0.4f) * TS - camy); in.lmb = 1; in.lmbp = 1; run(0.5f); in.lmb = 0; break; }
        }
        run(1);
        printf("[client] pig found=%d rawmeat=%d hp=%.0f zombies seen=%d\n", pigFound, countItem(I_RAWMEAT), S.hp, countMob(M_ZOMBIE)); fflush(stdout);
        netChatSend("Siema z drugiego komputera!");
        run(1.5f); shot("mp_client");
        for (int k = 0; k < 60 * 30 && !countMob(M_BOSS); k++) frame();
        printf("[client] boss visible=%d spawn %.1f,%.1f\n", countMob(M_BOSS), S.spawnX, S.spawnY); fflush(stdout);
        int items0 = 0; for (int i = 0; i < 36; i++) items0 += S.inv[i].item != 0;
        float dx = S.px, dy = S.py;
        S.hp = 0; run(2);
        printf("[client] died during boss: wait=%.1f (expect ~28) items left=%d of %d\n", playerDeadT, countItem(I_DIAMOND) + countItem(I_SWORD3), items0); fflush(stdout);
        for (int k = 0; k < 60 * 30 && countMob(M_BOSS); k++) frame();
        run(0.5f);
        printf("[client] boss gone=%d wait now=%.1f\n", !countMob(M_BOSS), playerDeadT); fflush(stdout);
        for (int k = 0; k < 60 * 10 && playerDeadT > 0; k++) frame();
        printf("[client] respawned at %.1f,%.1f (spawn %.1f,%.1f) hp=%.0f\n", S.px, S.py, S.spawnX, S.spawnY, S.hp); fflush(stdout);
        int gx = -1, gy = -1; for (int y = (int)dy - 4; y <= (int)dy + 4; y++) for (int x = (int)dx - 4; x <= (int)dx + 4; x++) if (inW(x, y) && S.obj[y][x] == O_GRAVE) { gx = x; gy = y; }
        printf("[client] grave seen at %d,%d\n", gx, gy); fflush(stdout);
        if (gx >= 0) { S.px = gx + 0.5f; S.py = gy + 1.5f; run(0.5f); mouseTile(gx, gy); in.rmbp = 1; run(1.5f);
            printf("[client] after grave: diamonds=%d sword=%d grave obj=%d\n", countItem(I_DIAMOND), countItem(I_SWORD3), S.obj[gy][gx]); fflush(stdout); }
        run(4);
        printf("[client] final mode=%d err=%s\n", mode, netError); fflush(stdout);
    }
    return 0;
}
