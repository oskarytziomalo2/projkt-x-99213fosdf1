#include "game.c"
static uint32_t fb[SW * SH]; static Input in;
int main(int argc, char **argv) {
    game_init();
    if (argc > 1) { char enc[600]; pubEncode("178.42.29.239;192.168.1.42", enc, sizeof enc); printf("encoded: %s\n", enc); char dec[600]; pubDecode(enc, dec, 600); printf("decoded: %s\n", dec); return 0; }
    FILE *f = fopen(PUBFILE, "r"); char l[600] = ""; if (f) { fgets(l, 600, f); fclose(f); } printf("file: %s", l);
    char c[6][96]; int n = publicServerAddrs(c, 6); printf("candidates:"); for (int k = 0; k < n; k++) printf(" %s", c[k]); printf("\n");
    mode = MODE_MP; for (int i = 0; i < 200; i++) { game_frame(&in, 1 / 60.f, fb); usleep(10000); }
    printf("public status=%d name=%s via %s\n", sq[0].state, sq[0].name, pubAddr);
    in.mx = 236 + 30; in.my = 74 + 10; in.lmbp = 1; game_frame(&in, 1 / 60.f, fb); in.lmbp = 0;
    for (int t = 0; t < 600 && mode != MODE_PLAY; t++) { game_frame(&in, 1 / 60.f, fb); usleep(10000); }
    printf("joined=%d netIpBuf=%s err=%s\n", mode == MODE_PLAY, netIpBuf, netError);
    netStop(1); return 0;
}
