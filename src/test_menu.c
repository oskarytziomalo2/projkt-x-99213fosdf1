#include "game.c"
static uint32_t fb[SW * SH]; static Input in;
static void shot(const char *name) { char p[128]; snprintf(p, sizeof p, "/home/claude/ms/shots/%s.ppm", name); FILE *f = fopen(p, "wb"); fprintf(f, "P6 %d %d 255\n", SW, SH); for (int i = 0; i < SW * SH; i++) { unsigned char c[3] = {fb[i] >> 16, fb[i] >> 8, fb[i]}; fwrite(c, 3, 1, f); } fclose(f); }
static void step(int n) { for (int i = 0; i < n; i++) { game_frame(&in, 1.0f / 60, fb); memset(in.pressed, 0, sizeof in.pressed); in.lmbp = in.rmbp = 0; usleep(5000); } }
int main() {
    game_init(); step(3);
    FILE *f = fopen(SRVFILE, "w"); fprintf(f, "Serwer Kuby\t192.168.1.15\nMój serwer\t127.0.0.1\n"); fclose(f);
    mode = MODE_MP; step(200); shot("v8_mp");
    worldHost = 1; hostPendingSlot = 0; mode = MODE_HOSTSET; step(5); shot("v8_hostset");
    return 0;
}
