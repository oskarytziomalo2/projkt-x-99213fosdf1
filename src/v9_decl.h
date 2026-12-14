/* v9 (5.3) forward declarations */
#define GAME_VERSION "5.3.1"
static volatile int updState;            /* 0 nothing, 1 update available, 2 downloading, 3 ready -> restart, 4 failed */
static char updVer[32]; static volatile float updProg;
static void (*platformUpdate)(void) = 0;
#define MF_BABY 2
#define MF_LOVE 4
#define MF_PET 8
#define MF_FARM 16
#define MF_SIT 32
static int gfxLevel = 2;
static int fullscreenPref = 1, fullscreenReq = 0;       /* platform layer applies it */
static const char *(*platformDiscordStatus)(void) = 0;                  /* 0 low, 1 medium, 2 high, 3 ultra */
static const char *GFXNAME[4] = {"Niskie", "Średnie", "Wysokie", "Ultra"};
static float meteorX, meteorY, meteorT, meteorFxT;
static int v9RightClick(int tx, int ty, int reach, float wx, float wy);
static void v9HostTick(float dt);
static int v9MobTick(Mob *m, float dt, int npid, float npx, float npy, float dist);
static int v9PassiveMove(Mob *m, float dt, float *mx, float *my, float *sp);
static void v9OnKill(Mob *m);
static void v9PlayerTick(float dt, float *sp);
static void v9FoodBuff(int item);
static float v9FishSpeed(void);
static int v9FishLoot(float fx, float fy);
static int v9StormKind(void);
static void v9Feed(Mob *m, int item, int pid);
/* gfx hooks */
static int v9ObjSprite(int o, int tx, int ty, int id);
static void v9ObjFx(int o, int sx, int sy, int tx, int ty);
static void v9DrawBaby(Mob *m, int icx, int icy);
static void v9MobTag(Mob *m, int sx, int sy, int w);
static void gfxAfterGround(int icx, int icy, int tx0, int ty0, int tx1, int ty1);
static void gfxAfterWorld(int icx, int icy);
static int isFishItem(int it);
static void cycleGfx(void);
static const char *gfxLabel(void);
static void toggleFs(void);
static const char *fsLabel(void);
static void fitText(const char *s, char *o, int n, int maxw);
