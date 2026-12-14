#include "game.c"
static uint32_t fb[SW * SH]; static Input in;
static int cx, cy;
static void clearArea(void) { for (int j = -20; j <= 20; j++) for (int i = -20; i <= 20; i++) { S.ground[cy + j][cx + i] = G_GRASS; S.obj[cy + j][cx + i] = O_NONE; S.ohp[cy + j][cx + i] = 0; } for (int i = 0; i < MAXMOB; i++) S.mob[i].type = 0; }
static int countWalls(void) { int n = 0; for (int j = -20; j <= 20; j++) for (int i = -20; i <= 20; i++) if (OB[S.obj[cy + j][cx + i]].wall) n++; return n; }
static void runCase(const char *name, int zx, int zy) {
    S.px = cx + 0.5f; S.py = cy + 0.5f; S.hp = 100; S.time = 0.8f;
    Mob *z = spawnMob(M_ZOMBIE, cx + zx + 0.5f, cy + zy + 0.5f); z->hp = 9999;
    int w0 = countWalls(), reached = -1;
    for (int f = 0; f < 60 * 40; f++) {
        S.hp = 100; S.hunger = S.thirst = 100; S.temp = 80;
        game_frame(&in, 1.0f / 60, fb); memset(in.pressed, 0, sizeof in.pressed);
        if (hypotf(z->x - S.px, z->y - S.py) < 1.3f) { reached = f; break; }
    }
    printf("%-32s reached in %5.1f s, walls broken %d, zombie at %.1f,%.1f\n", name, reached < 0 ? -1 : reached / 60.f, w0 - countWalls(), z->x - cx, z->y - cy);
    char p[64]; snprintf(p, 64, "shots/ai_%c.ppm", name[0]);
    FILE *f = fopen(p, "wb"); fprintf(f, "P6 %d %d 255\n", SW, SH); for (int i = 0; i < SW * SH; i++) { unsigned char c[3] = {fb[i] >> 16, fb[i] >> 8, fb[i]}; fwrite(c, 3, 1, f); } fclose(f);
}
int main() {
    srand(3); game_init(); newGame(1); mode = MODE_PLAY; S.diff = 1;
    cx = (int)S.spawnX; cy = (int)S.spawnY;
    for (int i = 0; i < MAXMOB; i++) S.mob[i].type = 0; S.spawnT = 1e9; S.animalT = 1e9;
    /* 1: a long row of trees between the zombie and the player, open at one end */
    clearArea(); for (int i = -12; i <= 6; i++) S.obj[cy - 3][cx + i] = O_TREE;
    runCase("1 rzad drzew z przejsciem", 0, -8);
    /* 2: single tree right between them */
    clearArea(); S.obj[cy - 2][cx] = O_TREE; S.obj[cy - 2][cx + 1] = O_PINE;
    runCase("2 drzewo pomiedzy", 0, -5);
    /* 3: a U-shaped rock pocket - zombie must walk around */
    clearArea(); for (int i = -5; i <= 5; i++) { S.obj[cy - 4][cx + i] = O_ROCK; } for (int j = -4; j <= 2; j++) { S.obj[cy + j][cx - 5] = O_ROCK; S.obj[cy + j][cx + 5] = O_ROCK; }
    runCase("3 kieszen ze skal", 0, -9);
    /* 4: house with an open doorway on the far side */
    clearArea(); for (int j = -3; j <= 3; j++) for (int i = -3; i <= 3; i++) if (abs(i) == 3 || abs(j) == 3) { S.obj[cy + j][cx + i] = O_WALLW; S.ohp[cy + j][cx + i] = OB[O_WALLW].hp; }
    S.obj[cy + 3][cx] = O_NONE;
    runCase("4 dom z otwartym wejsciem", 0, -10);
    /* 5: closed house - must break in */
    clearArea(); for (int j = -3; j <= 3; j++) for (int i = -3; i <= 3; i++) if (abs(i) == 3 || abs(j) == 3) { S.obj[cy + j][cx + i] = O_WALLW; S.ohp[cy + j][cx + i] = OB[O_WALLW].hp; }
    runCase("5 zamkniety dom", 0, -10);
    return 0;
}
