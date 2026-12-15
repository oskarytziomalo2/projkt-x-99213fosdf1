#include "game.c"
static uint32_t fb[SW * SH]; static Input in;
static void frame(void) { game_frame(&in, 1.0f / 60, fb); memset(in.pressed, 0, sizeof in.pressed); in.lmbp = in.rmbp = 0; }
static void run(float s) { for (int i = 0; i < (int)(s * 60); i++) frame(); }
static int ngen(){int n=0;for(int j=0;j<NREG;j++)for(int i=0;i<NREG;i++)n+=S.regionGen[j][i];return n;}
int main(int argc, char **argv) {
    int host = argc > 1 && !strcmp(argv[1], "host");
    srand(host ? 1 : 2); remove(SAVEFILE); game_init(); snprintf(myName, 24, host ? "Host" : "Kumpel");
    if (host) {
        newGame(1); S.time = 0.3f; S.meteorCd = 9999; S.weatherT = 9999; netHostBegin();
        for (int t = 0; t < 60 * 20 && !NP[1].active; t++) frame();
        run(3); printf("[host] client at %.0f,%.0f regions=%d\n", NP[1].x, NP[1].y, ngen()); fflush(stdout);
        run(8); printf("[host] after client walked: client %.0f,%.0f regions=%d east=%d\n", NP[1].x, NP[1].y, ngen(), S.regionGen[2][3]); fflush(stdout);
        /* host edits a tile next to the client */
        int x = (int)NP[1].x + 2, y = (int)NP[1].y; S.obj[y][x] = O_TORCH; S.ground[y][x] = G_FLOOR;
        printf("[host] placed torch at %d,%d\n", x, y); fflush(stdout);
        run(6);
    } else {
        if (!netJoinTcp("127.0.0.1")) { printf("[client] connect failed\n"); return 1; }
        for (int t = 0; t < 60 * 20 && mode != MODE_PLAY; t++) frame();
        printf("[client] joined regions=%d at %.0f,%.0f ground ok=%d\n", ngen(), S.px, S.py, S.ground[(int)S.py][(int)S.px] != 0 || S.obj[(int)S.py][(int)S.px] != 0); fflush(stdout);
        run(2);
        /* walk (teleport) east towards the next region */
        S.px = 1150; S.py = 1000; run(6);
        printf("[client] regions=%d east=%d east ground sample=%d nst=%d\n", ngen(), S.regionGen[2][3], S.ground[1000][1300], S.nst); fflush(stdout);
        run(6);
        int x = (int)S.px + 2, y = (int)S.py;
        printf("[client] torch seen=%d\n", S.obj[y][x] == O_TORCH); fflush(stdout);
    }
    netStop(1);
    return 0;
}
