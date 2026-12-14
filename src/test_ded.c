#include "game.c"
static uint32_t fb[SW * SH]; static Input in;
static void frame(void) { game_frame(&in, 1.0f / 60, fb); memset(in.pressed, 0, sizeof in.pressed); in.lmbp = in.rmbp = 0; }
static void run(float s) { for (int i = 0; i < (int)(s * 60); i++) { frame(); usleep(16000); } }
int main(int argc, char **argv) {
    srand(argc); game_init(); snprintf(myName, 24, "%s", argv[1]); skinShirt = argv[1][0] % 10;
    SrvQuery q; memset(&q, 0, sizeof q); query_start(&q, "127.0.0.1", gtime);
    for (int i = 0; i < 200 && q.state != 3 && q.state != 4; i++) { gtime += 0.016f; query_poll(&q, gtime); usleep(16000); }
    printf("[%s] status: state=%d name=%s players=%d/%d ver ok=%d ded=%d\n", argv[1], q.state, q.name, q.players, q.maxp, q.ver == NET_VER, q.ded); fflush(stdout);
    if (!netJoinTcp("127.0.0.1")) { printf("[%s] connect failed\n", argv[1]); return 1; }
    for (int t = 0; t < 60 * 20 && mode != MODE_PLAY; t++) frame();
    run(2);
    int others = 0; for (int i = 0; i < MAXP; i++) if (i != myId && NP[i].active) others++;
    printf("[%s] joined id=%d pos=%.1f,%.1f spawn=%.1f,%.1f host-player-visible=%d others=%d cfg name=%s markers=%d keepInv=%d ded=%d\n", argv[1], myId, S.px, S.py, S.spawnX, S.spawnY, NP[0].active, others, netCfg.name, netCfg.mapMarkers, netCfg.keepInv, netHostDedicated); fflush(stdout);
    S.time = 0.8f; float t0 = S.time;
    run(8);
    printf("[%s] mobs seen=%d time advanced=%d\n", argv[1], countKind(K_HOSTILE) + countKind(K_PASSIVE), S.time != t0); fflush(stdout);
    if (argv[1][0] == 'A') netChatSend("czesc z serwera!");
    run(3);
    printf("[%s] chat0=%s\n", argv[1], chat[0].text);
    addItem(I_SWORD1, 1); S.hp = 0; run(1); printf("[%s] died, inv kept? sword=%d\n", argv[1], countItem(I_SWORD1)); run(6);
    netStop(1); return 0;
}
