/* multiplayer shared declarations (included before gameplay code) */
#define NET_VER 18
#define MAXP 8
enum { NM_NONE, NM_HOST, NM_CLIENT };
enum { PK_NONE, PK_TCP, PK_STEAM };
enum { MSG_HELLO = 1, MSG_WELCOME, MSG_WORLD, MSG_WORLDEND, MSG_PSTATE, MSG_MOBS, MSG_TILES, MSG_HIT, MSG_ARROW, MSG_DMG, MSG_GIVE,
       MSG_CHESTREQ, MSG_CHESTDATA, MSG_CHESTPUT, MSG_MOBACT, MSG_CHAT, MSG_PINFO, MSG_BYE, MSG_FULL, MSG_SLEEP, MSG_GRAVE, MSG_GRAVETAKE,
       MSG_XP, MSG_PROJ, MSG_PVPHIT, MSG_PVPKILL, MSG_PVP, MSG_CFG, MSG_PING, MSG_PONG, MSG_FX, MSG_SIGN, MSG_REGPART, MSG_REGEND, MSG_CHESTBUSY, MSG_DROPADD, MSG_DROPTAKE, MSG_DROPS, MSG_RTT, MSG_RTTR, MSG_CHESTNAME, MSG_PROFILE, MSG_PROFSAVE, MSG_FACTION, MSG_TEAM };
enum { MA_TAME = 1, MA_SHEAR, MA_EGG, MA_GOLEM, MA_BOSS, MA_MOUNT, MA_HORSE, MA_FEED, MA_SPAWN };

typedef struct { int active; char name[24]; float x, y, tx, ty, walk; int face, held, armor, hp; double lastSeen; int kind, conn; uint64_t sid; int pflags, level, armorEnch, skin[3], ping; uint32_t uid[2]; } NetPlayer;
static uint32_t myUid[2];   /* 6.2: a random id of this player's game, so two players called "Gracz" never share their things */
static int profileReady;    /* 6.2: never send our things to the host before the host's copy arrived */
static int myPing; static float rttT;
static int netMode = NM_NONE, myId = 0, netConnecting = 0, netWorldReady = 0;
static NetPlayer NP[MAXP];
static uint64_t netHostSid = 0; static int netHostConn = -1, netHostKind = PK_NONE;
static double netTime = 0, netLastHost = 0;
static float netSendT = 0, netMobT = 0, netTileT = 0;
static uint8_t shadowG[WH][WW], shadowO[WH][WW];
static uint8_t *netWorldBuf = 0; static int netWorldLen = 0, netWorldGot = 0;
static char netError[128] = "";
static char netIpBuf[64] = "127.0.0.1";
static char myName[24] = "Gracz";
#define NK_WORLD 254          /* killed by spikes, towers or fire: loot falls on the ground */
static int netKiller = 0;          /* who gets drops of the mob being processed (host) */
static int chestWaitX = -1, chestWaitY = -1;
static const uint32_t PCOL[MAXP] = {0x3a6ec8, 0xd04040, 0x40b040, 0xe0b020, 0x9050d0, 0xf08030, 0x30c0c0, 0xe070b0};
static const uint32_t PCOLD[MAXP] = {0x24448a, 0x902828, 0x287828, 0xa07810, 0x603090, 0xa05010, 0x108080, 0x904070};
/* server settings: srvCfg = what this machine uses when hosting, netCfg = rules of the current session */
typedef struct { char name[32], motd[64], world[64]; int maxPlayers, pvp, creative, diff, mapMarkers, farPlayers, keepInv, mobs, port, factions; } ServerCfg;
static ServerCfg srvCfg = {"Mój serwer", "Witaj na serwerze!", "serwer_swiat.dat", 8, 0, 0, 1, 1, 1, 0, 1, 27015};
static ServerCfg netCfg = {"", "", "", 8, 0, 0, 1, 1, 1, 0, 1, 27015};
static int dedicated = 0;

typedef struct { char text[96]; float t; uint32_t c; } ChatLine;
static ChatLine chat[8]; static int chatOpen = 0; static char chatBuf[80]; static int chatLen = 0;
static void chatAdd(const char *s, uint32_t c) {
    if (dedicated) { time_t tt = time(0); struct tm *tm = localtime(&tt); printf("[%02d:%02d] %s\n", tm ? tm->tm_hour : 0, tm ? tm->tm_min : 0, s); fflush(stdout); }
    memmove(&chat[1], &chat[0], sizeof(ChatLine) * 7);
    snprintf(chat[0].text, sizeof chat[0].text, "%s", s); chat[0].t = 12; chat[0].c = c;
}


static void netGive(int pid, int item, int n, float x, float y);
static void netDamage(int pid, float amt, float fx, float fy, int eff);
static int nearestPlayer(float x, float y, float *ox, float *oy);
static void netMobAct(int act, int idx, float x, float y);
static void netStop(int sendBye);
static void saveProfile(void);
static float lightningT, thunderDelay;
/* ---------------- byte buffer helpers ---------------- */
typedef struct { uint8_t *d; int n, cap; } WBuf;
/* 5.9.1: a ring of buffers - a message built while another one is being built (e.g. a gift sent while relaying tiles)
   no longer overwrites it. That used to corrupt messages: duplicated items and crashes for other players. */
#define NTXB 8
static uint8_t netTx[NTXB][1 << 20]; static int netTxI;
static void wb_init(WBuf *b, uint8_t type) { netTxI = (netTxI + 1) % NTXB; b->d = netTx[netTxI]; b->n = 0; b->cap = sizeof netTx[0]; b->d[b->n++] = type; }
static void wb_put(WBuf *b, const void *p, int n) { if (b->n + n <= b->cap) { memcpy(b->d + b->n, p, n); b->n += n; } }
static void wb_u8(WBuf *b, int v) { uint8_t x = (uint8_t)v; wb_put(b, &x, 1); }
static void wb_u16(WBuf *b, int v) { uint16_t x = (uint16_t)v; wb_put(b, &x, 2); }
static void wb_i32(WBuf *b, int v) { int32_t x = v; wb_put(b, &x, 4); }
static void wb_f32(WBuf *b, float v) { wb_put(b, &v, 4); }
typedef struct { const uint8_t *d; int n, p; } RBuf;
static int rb_get(RBuf *r, void *o, int n) { if (r->p + n > r->n) { memset(o, 0, n); r->p = r->n; return 0; } memcpy(o, r->d + r->p, n); r->p += n; return 1; }
static int rb_u8(RBuf *r) { uint8_t x = 0; rb_get(r, &x, 1); return x; }
static int rb_u16(RBuf *r) { uint16_t x = 0; rb_get(r, &x, 2); return x; }
static int rb_i32(RBuf *r) { int32_t x = 0; rb_get(r, &x, 4); return x; }
static float rb_f32(RBuf *r) { float x = 0; rb_get(r, &x, 4); return x; }

static void netSendTo(int pid, WBuf *b, int reliable);
static void netChatSend(const char *text);
static float playerDeadT;
static float bossMaxSeen = 0;
static int steamFriendCount = 0, steamFriendState[64];
static uint64_t steamFriendId[64], steamFriendLobby[64];
static char steamFriendName[64][32];
