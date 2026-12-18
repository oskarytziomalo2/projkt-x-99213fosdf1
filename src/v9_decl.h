/* v9 (5.3) forward declarations */
#define GAME_VERSION "6.4.4"
static volatile int updState;            /* 0 nothing, 1 update available, 2 downloading, 3 ready -> restart, 4 failed */
static char updVer[32]; static volatile float updProg;
static void (*platformUpdate)(void) = 0;
#define MF_BABY 2
#define MF_LOVE 4
#define MF_PET 8
#define MF_FARM 16
#define MF_SIT 32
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
static int drawBossHD(Mob *m, int icx, int icy);
static void addRing(float x, float y, float r, float life, uint32_t c);
static void drawProjectileHD(int kind, int sx, int sy, float vx, float vy, float l, float t);
static uint32_t bossColor(int t);
static void drawRings(int icx, int icy, float dt);
static void v9SpawnEgg(int type, float x, float y);
static void v10SignText(int tx, int ty, int sx, int sy);
/* 5.6 */
static int v10RightClick(int tx, int ty, int reach, float wx, float wy);
static void v10Cast(float wx, float wy, int alt);
static void v10Tick(float dt);
static void v10DrawFx(int icx, int icy);
static int v10SignEditor(Input *in);
static void netRecvSign(RBuf *r, int from);
static void textEdit(Input *in, char *buf, int max, int ipOnly);
static int maxMana(void);
static int minimapOn = 1;
static void v10AbilHud(int x, int y);
static void (*platformOpenSaves)(void) = 0;
static void backupWorld(const char *path);

/* 5.8 big world */
static void netRegionGenerated(int rx, int ry);
static int netHostDedicatedFlag(void);
static void genRegion(int rx, int ry);
static int readStateFileEx(const char *path, State *out, int hdrOnly);

/* 5.9 */
static int v11Shift;
static void v11MaybeElite(Mob *m); static float v11EliteDmg(const Mob *m); static float v11EliteTaken(const Mob *m); static int v11EliteEff(const Mob *m);
static float v11EliteTick(Mob *m, float dt, int hasTarget, float tx, float ty); static void v11EliteKilled(Mob *m); static float mobMaxHpM(const Mob *m);
static int isColonist(const Mob *m); static void colonistDied(Mob *m); static void v11Tick(float dt); static int v11AchCond(int k);
static int v11DeliveryTalk(Mob *m); static void v11DeliveryText(char *b, int n); static int v11PickDeliveryTarget(int from); static void repGain(int k, int n);
static int mobVillage(const Mob *m); static int villageMember(const Mob *m, int k); static const char *villagerName(const Mob *m); static int repOf(int k);
static const char *repName(int r); static int v11Invite(Mob *m); static void v11BellClick(void); static void drawBellObj(int sx, int sy);
static void v11EliteDrawUnder(const Mob *m, int sx, int sy, int w, int h); static void v11EliteDrawOver(const Mob *m, int sx, int sy, int w);
static void v11VillagerDraw(const Mob *m, int sx, int sy, int w); static void drawBaseRaidHud(void); static void titleCinematic(void); static void drawAchScreen(Input *in);
static int eliteOf(const Mob *m);
#define BRAID_MARK 0xB0
static int tcReady, tcWorldDirty;
static void hearts(float x, float y);
static int chestLockedByOtherFwd(int c);
static void netChestSync(int close);
static int openChest;
static void dropItemN(int item, int n, int dur, float x, float y); static void dropAdd(const Slot *s, float x, float y);
static void dropRecvAdd(RBuf *r, int from); static void dropRecvTake(RBuf *r, int from); static void dropRecvList(RBuf *r);
static void dropsTick(float dt); static void drawDrops(void); static void dropHeld(int all); static void v11Sanity(void);
/* 6.0 effects */
static void fxImpact(int kind, float x, float y); static void fxCastFlash(int wand); static void fxAbility(int wand, float wx, float wy);
static void fxHeal(void); static void fxBolt(float x0, float y0, float x1, float y1); static void fxStarImpact(float x, float y);
static void fxTick(float dt); static void fxDraw(void);
static int tabDown; static void drawPlayerList(void);
static struct { int x0, y0, M, VX0, VY0, VW, Y0; } mapT;
static void mapMarkersDraw(void); static int mapMarkersInput(Input *in); static void drawCompass(void);
static void chestNameUI(Input *in); static void chestDepositMatching(void); static void netRecvChestName(RBuf *r, int from); static void chestNameSend(int c);
static int comboN; static float comboT, dodgeT, dodgeCd, dodgeDX, dodgeDY;
static int optBright = 100, optPollen = 1, optFog = 1, optClouds = 1, optGlow = 1, optRainFx = 1; static int gfxPanel;
static void drawGfxPanel(Input *in); static void applyBrightness(void); static void raidHudFx(void);
static void fxBurstFwd(float x, float y, int combo);
static void fxDodgeTrail(void);
static int chestNaming; static int markEdit;
static int drawTutorial(Input *in, int x, int y); static void tutorialTick(void);
static void uidInit(void); static void kbLoad(void);
/* 6.2 */
static void keybindApply(Input *in); static void drawKeybindPanel(Input *in); static int kbPanel; static void rotateTick(Input *in);
static void placedRotation(int tx, int ty, int pl); static int drawFurnObj(int o, int tx, int ty, int sx, int sy); static void drawPlacePreview(int icx, int icy);
static int sitting; static void sitTick(float dt, float *mx, float *my); static void standUp(void); static void drawSeatFront(int icx, int icy);
static int hardcoreDie(void); static void drawHardcoreDead(Input *in); static int hcDeathDays; static char hcCause[48]; static int nwHardcore;
static void setDmgSrc(const char *s); static char deathCause[48];
static void drawLoadingScreen(Input *in, float dt); static void beginLoading(int kind, int slot);
static void drawDeathScreen(Input *in); static void onDeathStats(void); static void onRespawnStats(void); static float lifeT;
static void drawCraftBig(Input *in, float dt); static int craftSearchOn;
static void v13WeatherRoll(void); static void v13WeatherTick(float dt); static float v13TempMod(void); static void drawWeatherExtra(void); static const char *weatherLabel(void); static int isBlizzard(void);
static void fishGameStart(float x, float y); static void fishGameTick(Input *in, float dt); static void drawFishGame(void);
static void drawPetTags(int icx, int icy); static int v13RightClick(int tx, int ty, int reach, float wx, float wy);
static void abyssUseKey(void); static void abyssLeave(void); static void abyssAltar(int tx, int ty); static void abyssEnsure(void); static void carveAbyss(void);
static int abyssSpawnType(float x, float y, int t); static void abyssDarkness(void); static int inAbyss(float x, float y);
static int abyssLordTick(Mob *m, float dt, int npid, float npx, float npy, float dist, float *mx, float *my, float *sp); static void abyssLordKilled(Mob *m);
static void drawMeteorMarks(int icx, int icy); static int drawAbyssLord(Mob *m, int icx, int icy);
typedef struct { int on, item; float t, needle, dir, speed, zc, zw, x, y; } FishGame; static FishGame fg;
static int loadNW_creative, loadNW_diff, loadNW_hc;
static void touchApply(Input *in, float dt); static void touchDraw(void); static int textWanted, touchUsed;
static void touchDrawClose(void);
/* 6.4 */
static int buildStruct3(int t, int x0, int y0); static void genStructs3(uint32_t seed); static void cabinFurnish(int x0, int y0);
static void miniTick(Mob *m, float dt, int npid, float npx, float npy, float dist); static float miniHurtMod(Mob *m, float dmg); static void drawMiniBar(void);
static void drawMiniTint(Mob *m, uint32_t *tint, int *ta); static void factionSetTeam(int pid, int t); static void factionRecv(RBuf *r); static void factionJoin(int pid);
static int factionSameTeam(int a, int b); static void drawFactionWorld(int icx, int icy); static void drawTeamMarks(int icx, int icy); static void drawFactionHud(void);
static int combatMusic(void); static void musicBiomeTick(void); static int musicBiomeWant; static void sortBackpack(void);
static void rowTick(Input *in, int tx, int ty, int reach, float wx, float wy); static void v14Tick(float dt);
static void crystalCaves(int rx, int ry, uint32_t seed); static int showCoords; static void drawCoords(void); static void drawHostIPs(int y);
static void pubIPFetch(void); static char pubIP[64]; static volatile int pubIPState;
static int isMini(int t); static int uiBtn(Input *in, const char *label, int x, int y, int w, int h, uint32_t col, int enabled);
