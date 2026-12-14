#include "game.c"
static uint32_t fb[SW * SH]; static Input in;
static void frame(void) { game_frame(&in, 1.0f / 60, fb); memset(in.pressed, 0, sizeof in.pressed); in.lmbp = in.rmbp = 0; }
static void run(float s) { for (int i = 0; i < (int)(s * 60); i++) frame(); }
int main(int argc, char **argv) {
    int host = argc > 1 && !strcmp(argv[1], "host");
    srand(host ? 1 : 2); remove(SAVEFILE); game_init(); snprintf(myName, 24, host ? "Host" : "Kumpel");
    if (host) {
        newGame(1); S.time = 0.3f; S.meteorCd = 9999; netHostBegin();
        for (int t = 0; t < 60 * 20 && !NP[1].active; t++) frame();
        run(2);
        float cx = NP[1].x, cy = NP[1].y;
        for (int j = -3; j <= 3; j++) for (int i = -3; i <= 6; i++) { S.obj[(int)cy + j][(int)cx + i] = O_NONE; S.ground[(int)cy + j][(int)cx + i] = G_GRASS; }
        for (int i = 0; i < MAXMOB; i++) S.mob[i].type = 0;
        spawnMob(M_COW, cx + 1.5f, cy); spawnMob(M_COW, cx + 2.5f, cy + 1); spawnMob(M_CAT, cx - 1.5f, cy);
        run(12);
        int babies = 0, pets = 0, owner = -1; for (int i = 0; i < MAXMOB; i++) { if (S.mob[i].type == M_COW && (S.mob[i].flags & MF_BABY)) babies++; if (S.mob[i].type == M_CAT && (S.mob[i].flags & MF_PET)) { pets++; owner = S.mob[i].pad1; } }
        printf("[host] babies=%d cat pets=%d owner=%d\n", babies, pets, owner); fflush(stdout);
        S.tornX = NP[1].x + 4; S.tornY = NP[1].y; S.tornT = 8; S.tornVX = -0.5f; S.tornVY = 0; S.storm = S.rain = 1; S.weatherT = 999;
        run(5);
        S.tornT = 0; { float px[2] = {NP[1].x}, py[2] = {NP[1].y}; meteorStart(px, py, 1); } run(8);
        printf("[host] meteor ore at target=%d\n", S.obj[(int)meteorY][(int)meteorX] == O_METEOR); fflush(stdout);
        run(2); netStop(1);
    } else {
        run(0.5f);
        if (!netJoinTcp("127.0.0.1")) { printf("[client] connect failed\n"); return 1; }
        for (int t = 0; t < 60 * 20 && mode != MODE_PLAY; t++) frame();
        run(3.5f);
        addItem(I_WHEAT, 10); addItem(I_FISH, 30);
        for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == M_COW) { for (int k = 0; k < 36; k++) if (S.inv[k].item == I_WHEAT) { Slot t = S.inv[0]; S.inv[0] = S.inv[k]; S.inv[k] = t; } S.sel = 0; rightClick((int)S.mob[i].x, (int)S.mob[i].y, 1, S.mob[i].x, S.mob[i].y - 0.3f); run(0.3f); }
        for (int k = 0; k < 36; k++) if (S.inv[k].item == I_FISH) { Slot t = S.inv[0]; S.inv[0] = S.inv[k]; S.inv[k] = t; } S.sel = 0;
        for (int r = 0; r < 15; r++) { int ci = -1; for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == M_CAT) ci = i; if (ci < 0 || (S.mob[ci].flags & MF_PET)) break; S.px = S.mob[ci].x + 1; S.py = S.mob[ci].y; rightClick((int)S.mob[ci].x, (int)S.mob[ci].y, 1, S.mob[ci].x, S.mob[ci].y - 0.3f); run(0.3f); }
        run(6);
        int babies = 0, pet = 0; for (int i = 0; i < MAXMOB; i++) { if (S.mob[i].type == M_COW && (S.mob[i].flags & MF_BABY)) babies++; if (S.mob[i].type == M_CAT && (S.mob[i].flags & MF_PET)) pet++; }
        printf("[client] sees babies=%d pet cat=%d wheat left=%d\n", babies, pet, countItem(I_WHEAT)); fflush(stdout);
        float maxT = 0, mt = 0, pull = 0; for (int k = 0; k < 60 * 16; k++) { float x0 = S.px; frame(); if (S.tornT > maxT) maxT = S.tornT; if (S.tornT > 0) pull += fabsf(S.px - x0); if (meteorFxT > mt) mt = meteorFxT; }
        printf("[client] tornado seen T=%.1f pulled %.2f tiles hp=%.0f\n", maxT, pull, S.hp);
        printf("[client] meteor fx seen=%.1f ore synced=%d\n", mt, S.obj[(int)meteorY][(int)meteorX] == O_METEOR); fflush(stdout);
        run(2); netStop(1);
    }
    return 0;
}
