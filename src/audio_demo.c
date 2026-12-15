/* plays a scripted session and records the full game audio to a WAV */
#include "game.c"
static uint32_t fb[SW * SH]; static Input in;
static FILE *wav; static long frames_written = 0;
static void frame(void) {
    game_frame(&in, 1.0f / 60, fb);
    memset(in.pressed, 0, sizeof in.pressed); in.lmbp = in.rmbp = 0; in.wheel = 0;
    int16_t buf[735 * 2]; audio_render(buf, 735); fwrite(buf, 4, 735, wav); frames_written += 735;
}
static void run(float sec) { for (int i = 0; i < (int)(sec * 60); i++) frame(); }
static void mouseTile(int tx, int ty) { in.mx = (int)(tx * TS + 8 - camx); in.my = (int)(ty * TS + 8 - camy); }
static int findNear(int o, int *fx, int *fy) {
    int px = (int)S.px, py = (int)S.py;
    for (int r = 1; r < 25; r++) for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++)
        if (inW(px + i, py + j) && S.obj[py + j][px + i] == o) { *fx = px + i; *fy = py + j; return 1; }
    return 0;
}
int main(void) {
    remove(SAVEFILE); remove(SETFILE); srand(5);
    wav = fopen("shots/gameplay_audio.raw", "wb");
    game_init();
    run(8);                                   /* menu music */
    newGame(1); S.time = 0.08f; run(3);
    int fx, fy;
    for (int k = 0; k < 2 && findNear(O_TREE, &fx, &fy); k++) {
        in.down['D'] = 1; run(0.6f); in.down['D'] = 0;
        S.px = fx + 0.5f; S.py = fy + 1.6f; run(0.2f); mouseTile(fx, fy); in.lmb = 1; in.lmbp = 1; run(3.5f); in.lmb = 0; run(0.5f);
    }
    addItem(I_PICK2, 1); for (int i = 0; i < NINV; i++) if (S.inv[i].item == I_PICK2 && i < 9) S.sel = i;
    if (findNear(O_ROCK, &fx, &fy)) { S.px = fx + 0.5f; S.py = fy + 1.6f; S.obj[fy + 1][fx] = 0; run(0.2f); mouseTile(fx, fy); in.lmb = 1; in.lmbp = 1; run(2.5f); in.lmb = 0; run(0.5f); }
    addItem(I_WOOD, 20); addItem(I_BERRY, 3);
    in.pressed['C'] = 1; frame(); run(0.5f);
    in.mx = 306; in.my = 74; in.lmbp = 1; in.lmb = 1; frame(); in.lmb = 0; run(0.3f);
    in.mx = 330; in.my = 292; in.lmbp = 1; in.lmb = 1; frame(); in.lmb = 0; run(1.6f);
    in.pressed[K_ESC] = 1; frame(); run(0.5f);
    for (int i = 0; i < 9; i++) if (S.inv[i].item == I_BERRY) S.sel = i; S.hunger = 50; in.rmbp = 1; frame(); run(1);
    in.down['A'] = 1; run(2); in.down['A'] = 0;
    run(10);                                  /* day music + ambience */
    S.time = 0.70f; run(14);                  /* dusk -> night music + crickets */
    addItem(I_SWORD3, 1); for (int i = 0; i < 9; i++) if (S.inv[i].item == I_SWORD3) S.sel = i;
    Mob *z = spawnMob(M_ZOMBIE, S.px + 3, S.py); spawnMob(M_SKELETON, S.px - 5, S.py + 2);
    run(3);
    for (int k = 0; k < 6 && z->type; k++) { in.mx = (int)(z->x * TS - camx); in.my = (int)((z->y - 0.4f) * TS - camy); in.lmb = 1; in.lmbp = 1; run(0.45f); in.lmb = 0; }
    S.hp = 100; run(3);
    S.rain = 1; run(8); S.rain = 0;
    spawnMob(M_BOSS, S.px + 6, S.py); sfx_play(SFX_BOSSAPPEAR, 1, 1); sfx_play(SFX_ROAR, 0.9f, 1); run(16); /* boss music */
    fclose(wav);
    printf("recorded %.1f s\n", frames_written / 44100.0);
    return 0;
}
