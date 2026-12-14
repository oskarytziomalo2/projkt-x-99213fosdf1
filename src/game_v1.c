/* Mine Survival PC - platform independent game code (software rendered) */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "font.h"
#include "sprites.h"

#define SW 640
#define SH 360
#define TS 16
#define WW 160
#define WH 160
#define MAXMOB 96
#define SAVEFILE "minesurvival_save.dat"
#define MAGIC 0x4D535632u

/* key codes (Windows virtual keys) */
#define K_ESC 27
#define K_ENTER 13
#define K_SPACE 32
#define K_SHIFT 16
#define K_TAB 9
#define K_F1 0x70
#define K_F5 0x74
#define K_LEFT 37
#define K_UP 38
#define K_RIGHT 39
#define K_DOWN 40

typedef struct {
    unsigned char down[256], pressed[256];
    int mx, my;
    int lmb, rmb, lmbp, rmbp;
    int wheel;
} Input;

/* ---------------- enums ---------------- */
enum { G_GRASS, G_SAND, G_WATER, G_DEEP, G_DIRT };
enum { O_NONE, O_TREE, O_ROCK, O_IRON, O_COAL, O_BUSH, O_BUSHE, O_FLOWER, O_GRASS,
       O_WALLW, O_WALLS, O_DOOR, O_CAMPFIRE, O_TORCH, O_BED, O_SPIKES, O_TOWER, O_POO, O_COUNT };
enum { I_NONE, I_WOOD, I_STONE, I_IRON, I_COAL, I_BERRY, I_RAWMEAT, I_COOKED, I_LEATHER,
       I_FIBER, I_BANDAGE,
       I_PICK_W, I_PICK_S, I_PICK_I, I_AXE_W, I_AXE_S, I_AXE_I, I_SWORD_W, I_SWORD_S, I_SWORD_I,
       I_ARMOR, I_WALLW, I_WALLS, I_DOOR, I_CAMPFIRE, I_TORCH, I_BED, I_SPIKES, I_TOWER, I_COUNT };
enum { T_NONE, T_PICK, T_AXE, T_SWORD };
enum { M_NONE, M_ZOMBIE, M_PIG };
enum { MODE_TITLE, MODE_PLAY, MODE_INV, MODE_PAUSE, MODE_DEAD, MODE_HELP, MODE_NEWGAME };

typedef struct {
    const char *name; int spr; int stack; int tool, tier; uint32_t head;
    int place; float food, drink, heal;
} ItemInfo;

static const uint32_t TIERC[4] = {0, 0xa87444, 0x9a9a9a, 0xe4ecf4};
static const uint32_t TIERD[4] = {0, 0x5c3a1a, 0x505050, 0x7a8494};

static const ItemInfo IT[I_COUNT] = {
    {"", 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {"Drewno", SPR_I_WOOD, 99, 0, 0, 0, 0, 0, 0, 0},
    {"Kamień", SPR_I_STONE, 99, 0, 0, 0, 0, 0, 0, 0},
    {"Żelazo", SPR_I_IRON, 99, 0, 0, 0, 0, 0, 0, 0},
    {"Węgiel", SPR_I_COAL, 99, 0, 0, 0, 0, 0, 0, 0},
    {"Jagody", SPR_I_BERRY, 99, 0, 0, 0, 0, 10, 5, 0},
    {"Surowe mięso", SPR_I_RAWMEAT, 99, 0, 0, 0, 0, 12, 0, -4},
    {"Pieczone mięso", SPR_I_COOKED, 99, 0, 0, 0, 0, 38, 0, 6},
    {"Skóra", SPR_I_LEATHER, 99, 0, 0, 0, 0, 0, 0, 0},
    {"Włókno", SPR_I_FIBER, 99, 0, 0, 0, 0, 0, 0, 0},
    {"Bandaż", SPR_I_BANDAGE, 20, 0, 0, 0, 0, 0, 0, 35},
    {"Drewniany kilof", SPR_I_PICK, 1, T_PICK, 1, 0, 0, 0, 0, 0},
    {"Kamienny kilof", SPR_I_PICK, 1, T_PICK, 2, 0, 0, 0, 0, 0},
    {"Żelazny kilof", SPR_I_PICK, 1, T_PICK, 3, 0, 0, 0, 0, 0},
    {"Drewniana siekiera", SPR_I_AXE, 1, T_AXE, 1, 0, 0, 0, 0, 0},
    {"Kamienna siekiera", SPR_I_AXE, 1, T_AXE, 2, 0, 0, 0, 0, 0},
    {"Żelazna siekiera", SPR_I_AXE, 1, T_AXE, 3, 0, 0, 0, 0, 0},
    {"Drewniany miecz", SPR_I_SWORD, 1, T_SWORD, 1, 0, 0, 0, 0, 0},
    {"Kamienny miecz", SPR_I_SWORD, 1, T_SWORD, 2, 0, 0, 0, 0, 0},
    {"Żelazny miecz", SPR_I_SWORD, 1, T_SWORD, 3, 0, 0, 0, 0, 0},
    {"Żelazna zbroja", SPR_I_ARMOR, 1, 0, 0, 0, 0, 0, 0, 0},
    {"Ściana drewniana", SPR_WALLW, 99, 0, 0, 0, O_WALLW, 0, 0, 0},
    {"Ściana kamienna", SPR_WALLS, 99, 0, 0, 0, O_WALLS, 0, 0, 0},
    {"Drzwi", SPR_DOOR, 20, 0, 0, 0, O_DOOR, 0, 0, 0},
    {"Ognisko", SPR_CAMPFIRE, 10, 0, 0, 0, O_CAMPFIRE, 0, 0, 0},
    {"Pochodnia", SPR_TORCH, 99, 0, 0, 0, O_TORCH, 0, 0, 0},
    {"Łóżko", SPR_BED, 5, 0, 0, 0, O_BED, 0, 0, 0},
    {"Pułapka z kolcami", SPR_SPIKES, 50, 0, 0, 0, O_SPIKES, 0, 0, 0},
    {"Wieża strzelająca", SPR_TOWER, 10, 0, 0, 0, O_TOWER, 0, 0, 0},
};
static const int TOOLDUR[4] = {0, 60, 140, 320};

typedef struct { float hard; int tool, req, drop, dmin, dmax, after; int solid, zsolid, wall; } ObjInfo;
static const ObjInfo OB[O_COUNT] = {
    /* hard tool  req drop      min max after   solid zsolid wall */
    {0,    0,     0, 0,         0, 0, 0,        0, 0, 0},
    {3.0f, T_AXE, 0, I_WOOD,    3, 5, O_NONE,   1, 1, 0},   /* tree */
    {3.0f, T_PICK,1, I_STONE,   2, 3, O_NONE,   1, 1, 0},   /* rock */
    {4.5f, T_PICK,2, I_IRON,    1, 2, O_NONE,   1, 1, 0},   /* iron */
    {3.5f, T_PICK,1, I_COAL,    1, 3, O_NONE,   1, 1, 0},   /* coal */
    {0.3f, 0,     0, I_BERRY,   2, 3, O_BUSHE,  1, 1, 0},   /* bush */
    {0,    0,     0, 0,         0, 0, 0,        1, 1, 0},   /* empty bush */
    {0.2f, 0,     0, 0,         0, 0, O_NONE,   0, 0, 0},   /* flower */
    {0.25f,0,     0, I_FIBER,   1, 2, O_NONE,   0, 0, 0},   /* tall grass */
    {2.0f, T_AXE, 0, I_WALLW,   1, 1, O_NONE,   1, 1, 1},
    {3.0f, T_PICK,1, I_WALLS,   1, 1, O_NONE,   1, 1, 1},
    {1.5f, T_AXE, 0, I_DOOR,    1, 1, O_NONE,   0, 1, 1},
    {1.0f, 0,     0, I_CAMPFIRE,1, 1, O_NONE,   1, 1, 0},
    {0.2f, 0,     0, I_TORCH,   1, 1, O_NONE,   0, 0, 0},
    {1.0f, 0,     0, I_BED,     1, 1, O_NONE,   1, 1, 0},
    {1.0f, T_AXE, 0, I_SPIKES,  1, 1, O_NONE,   0, 0, 0},
    {3.0f, T_PICK,0, I_TOWER,   1, 1, O_NONE,   1, 1, 1},
    {0.2f, 0,     0, 0,         0, 0, O_NONE,   0, 0, 0},
};
static const int WALLHP[O_COUNT] = {0,0,0,0,0,0,0,0,0, 60, 160, 50, 40, 10, 40, 60, 220, 0};

typedef struct { int out, n; int in[3][2]; } Recipe;
static const Recipe RC[] = {
    {I_PICK_W, 1, {{I_WOOD, 4}}},
    {I_AXE_W, 1, {{I_WOOD, 3}}},
    {I_SWORD_W, 1, {{I_WOOD, 3}}},
    {I_PICK_S, 1, {{I_WOOD, 2}, {I_STONE, 3}}},
    {I_AXE_S, 1, {{I_WOOD, 2}, {I_STONE, 3}}},
    {I_SWORD_S, 1, {{I_WOOD, 1}, {I_STONE, 4}}},
    {I_PICK_I, 1, {{I_WOOD, 2}, {I_IRON, 3}}},
    {I_AXE_I, 1, {{I_WOOD, 2}, {I_IRON, 3}}},
    {I_SWORD_I, 1, {{I_WOOD, 1}, {I_IRON, 4}}},
    {I_ARMOR, 1, {{I_IRON, 6}, {I_LEATHER, 2}}},
    {I_WALLW, 2, {{I_WOOD, 2}}},
    {I_WALLS, 2, {{I_STONE, 3}}},
    {I_DOOR, 1, {{I_WOOD, 4}}},
    {I_CAMPFIRE, 1, {{I_WOOD, 4}, {I_STONE, 3}}},
    {I_TORCH, 4, {{I_WOOD, 1}, {I_COAL, 1}}},
    {I_BED, 1, {{I_WOOD, 6}, {I_LEATHER, 3}}},
    {I_BANDAGE, 1, {{I_FIBER, 3}}},
    {I_SPIKES, 2, {{I_WOOD, 2}, {I_STONE, 2}}},
    {I_TOWER, 1, {{I_WOOD, 8}, {I_STONE, 10}, {I_IRON, 2}}},
};
#define NRC ((int)(sizeof(RC) / sizeof(RC[0])))

/* ---------------- state ---------------- */
typedef struct { uint8_t item, cnt; uint16_t dur; } Slot;
typedef struct { uint8_t type, face; float x, y, vx, vy, hp, cd, wt, wx, wy, hurt, stuck, lx, ly, scared; } Mob;
typedef struct {
    uint32_t magic;
    uint8_t ground[WH][WW], obj[WH][WW];
    int16_t ohp[WH][WW];
    float px, py, hp, hunger, thirst, time;
    int face, day, sel, armor, kills;
    Slot inv[27];
    Mob mob[MAXMOB];
    uint32_t rng;
    float spawnT, pigT, regrowT;
    float temp, toilet; int diff;
} State;
static State S;

/* runtime-only */
static uint32_t *FB;
static int mode = MODE_TITLE, prevMode = MODE_PLAY, wantQuit = 0, hasSave = 0, showMap = 0;
static float camx, camy, gtime, atkCd, swingT, drinkCd, hurtFlash, msgT, sleepFade, walkT, autosaveT;
static int tgx = -1, tgy = -1; static float harvest; static int hvx = -1, hvy = -1;
static char msg[128];
static Slot held;
static int deathDays, deathKills;
static uint32_t TEX[8][4][256]; /* ground textures, variants */

typedef struct { float x, y, t; char s[32]; uint32_t c; } Popup;
static Popup pops[24];
typedef struct { float x, y, vx, vy, t, life; uint32_t c; } Part;
static Part parts[256];
typedef struct { float x, y, vx, vy, t; } Arrow;
static Arrow arrows[64];
static float towerT;
static const float DIFF_DMG[3] = {0.6f, 1.0f, 1.5f}, DIFF_CAP[3] = {0.6f, 1.0f, 1.5f}, DIFF_DRAIN[3] = {0.75f, 1.0f, 1.25f};
static const char *DIFF_NAME[3] = {"Łatwy", "Normalny", "Trudny"};

/* ---------------- utils ---------------- */
static uint32_t rnd(void) { uint32_t x = S.rng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return S.rng = x ? x : 0x1234567; }
static float frand(void) { return (rnd() & 0xffffff) / (float)0x1000000; }
static int irand(int a, int b) { return a + (int)(rnd() % (uint32_t)(b - a + 1)); }
static uint32_t hash2(int x, int y, uint32_t s) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + s * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16);
}
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static void setMsg(const char *s) { snprintf(msg, sizeof msg, "%s", s); msgT = 2.6f; }

/* ---------------- drawing ---------------- */
static inline void px(int x, int y, uint32_t c) { if ((unsigned)x < SW && (unsigned)y < SH) FB[y * SW + x] = c; }
static inline uint32_t mixc(uint32_t a, uint32_t b, int t) {
    uint32_t r = (((a >> 16) & 255) * (256 - t) + ((b >> 16) & 255) * t) >> 8;
    uint32_t g = (((a >> 8) & 255) * (256 - t) + ((b >> 8) & 255) * t) >> 8;
    uint32_t bl = ((a & 255) * (256 - t) + (b & 255) * t) >> 8;
    return (r << 16) | (g << 8) | bl;
}
static void rect(int x, int y, int w, int h, uint32_t c) {
    int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y, x1 = x + w > SW ? SW : x + w, y1 = y + h > SH ? SH : y + h;
    for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) FB[j * SW + i] = c;
}
static void rectA(int x, int y, int w, int h, uint32_t c, int a) {
    int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y, x1 = x + w > SW ? SW : x + w, y1 = y + h > SH ? SH : y + h;
    for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) FB[j * SW + i] = mixc(FB[j * SW + i], c, a);
}
static void rectO(int x, int y, int w, int h, uint32_t c) {
    rect(x, y, w, 1, c); rect(x, y + h - 1, w, 1, c); rect(x, y, 1, h, c); rect(x + w - 1, y, 1, h, c);
}
/* sprite: scale s, flip, head color override for tools, flash (0..256 toward white) */
static void sprEx(int id, int x, int y, int s, int flip, uint32_t head, uint32_t headd, int flash, uint32_t flashc) {
    const uint8_t *d = SPRD[id];
    for (int j = 0; j < 16; j++) for (int i = 0; i < 16; i++) {
        uint8_t v = d[j * 16 + (flip ? 15 - i : i)];
        if (!v) continue;
        uint32_t c = SPAL[v];
        if (v == SPAL_H) c = head; else if (v == SPAL_J) c = headd;
        if (flash) c = mixc(c, flashc, flash);
        if (s == 1) px(x + i, y + j, c); else rect(x + i * s, y + j * s, s, s, c);
    }
}
static void spr(int id, int x, int y) { sprEx(id, x, y, 1, 0, 0, 0, 0, 0); }
static void itemIcon(int item, int x, int y, int s) {
    if (!item) return;
    const ItemInfo *I = &IT[item];
    sprEx(I->spr, x, y, s, 0, TIERC[I->tier], TIERD[I->tier], 0, 0);
}

/* UTF-8 text with Polish diacritics composed from base glyphs */
static int glyphW = 6;
static void glyph(int ch, int x, int y, int s, uint32_t c) {
    if (ch < 32 || ch > 126) ch = '?';
    const unsigned char *g = FONT[ch - 32];
    for (int j = 0; j < 11; j++) for (int i = 0; i < 6; i++)
        if (g[j] >> i & 1) { if (s == 1) px(x + i, y + j, c); else rect(x + i * s, y + j * s, s, s, c); }
}
static void mark(int kind, int up, int x, int y, int s, uint32_t c) {
    /* kind 1 acute, 2 ogonek, 3 dot, 4 stroke */
    #define P(a, b) (s == 1 ? px(x + (a), y + (b), c) : rect(x + (a) * s, y + (b) * s, s, s, c))
    int t = up ? 1 : 2;
    if (kind == 1) { P(3, t); P(2, t + 1); }
    if (kind == 2) { P(3, 9); P(4, 10); }
    if (kind == 3) { P(2, t); P(3, t); }
    if (kind == 4) { P(1, 6); P(2, 5); P(3, 4); P(4, 3); }
    #undef P
}
static int textS(const char *str, int x, int y, int s, uint32_t c) {
    const unsigned char *p = (const unsigned char *)str; int cx = x;
    while (*p) {
        int cp = *p++;
        if (cp >= 0xC0 && *p) { cp = ((cp & 0x1F) << 6) | (*p++ & 0x3F); }
        int base = cp, mk = 0, up = 0;
        switch (cp) {
            case 0x105: base = 'a'; mk = 2; break; case 0x104: base = 'A'; mk = 2; break;
            case 0x107: base = 'c'; mk = 1; break; case 0x106: base = 'C'; mk = 1; up = 1; break;
            case 0x119: base = 'e'; mk = 2; break; case 0x118: base = 'E'; mk = 2; break;
            case 0x142: base = 'l'; mk = 4; break; case 0x141: base = 'L'; mk = 4; break;
            case 0x144: base = 'n'; mk = 1; break; case 0x143: base = 'N'; mk = 1; up = 1; break;
            case 0xF3: base = 'o'; mk = 1; break; case 0xD3: base = 'O'; mk = 1; up = 1; break;
            case 0x15B: base = 's'; mk = 1; break; case 0x15A: base = 'S'; mk = 1; up = 1; break;
            case 0x17A: base = 'z'; mk = 1; break; case 0x179: base = 'Z'; mk = 1; up = 1; break;
            case 0x17C: base = 'z'; mk = 3; break; case 0x17B: base = 'Z'; mk = 3; up = 1; break;
        }
        if (base == 'L' && mk == 4) { glyph('L', cx, y, s, c); mark(4, 0, cx - 1, y + 2, s, c); }
        else if (base == 'l' && mk == 4) { glyph('l', cx, y, s, c);
            if (s == 1) { px(cx + 1, y + 6, c); px(cx + 0, y + 7, c); px(cx + 4, y + 4, c); px(cx + 5, y + 3, c); }
            else { rect(cx + 1 * s, y + 6 * s, s, s, c); rect(cx, y + 7 * s, s, s, c); rect(cx + 4 * s, y + 4 * s, s, s, c); rect(cx + 5 * s, y + 3 * s, s, s, c); } }
        else { glyph(base, cx, y, s, c); if (mk) mark(mk, up, cx, y, s, c); }
        cx += glyphW * s;
    }
    return cx - x;
}
static int textLen(const char *str) {
    int n = 0; for (const unsigned char *p = (const unsigned char *)str; *p; p++) if ((*p & 0xC0) != 0x80) n++;
    return n * glyphW;
}
static void text(const char *s, int x, int y, uint32_t c) { textS(s, x + 1, y + 1, 1, 0x101010); textS(s, x, y, 1, c); }
static void textC(const char *s, int cx, int y, int sc, uint32_t c) {
    int w = textLen(s) * sc; textS(s, cx - w / 2 + sc, y + sc, sc, 0x101010); textS(s, cx - w / 2, y, sc, c);
}

/* ---------------- world gen ---------------- */
static float vnoise(float x, float y, uint32_t seed) {
    int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    float a = (hash2(ix, iy, seed) & 0xffff) / 65535.f, b = (hash2(ix + 1, iy, seed) & 0xffff) / 65535.f;
    float c = (hash2(ix, iy + 1, seed) & 0xffff) / 65535.f, d = (hash2(ix + 1, iy + 1, seed) & 0xffff) / 65535.f;
    return (a + (b - a) * fx) + ((c + (d - c) * fx) - (a + (b - a) * fx)) * fy;
}
static float fbm(float x, float y, uint32_t seed) {
    return vnoise(x, y, seed) * 0.55f + vnoise(x * 2.1f, y * 2.1f, seed + 7) * 0.3f + vnoise(x * 4.3f, y * 4.3f, seed + 13) * 0.15f;
}
static int inW(int x, int y) { return x >= 0 && y >= 0 && x < WW && y < WH; }
static int walkGround(int g) { return g == G_GRASS || g == G_SAND || g == G_DIRT; }

static void genWorld(uint32_t seed) {
    for (int y = 0; y < WH; y++) for (int x = 0; x < WW; x++) {
        float dx = (x - WW / 2) / (float)(WW / 2), dy = (y - WH / 2) / (float)(WH / 2);
        float dist = sqrtf(dx * dx + dy * dy);
        float e = fbm(x / 22.f, y / 22.f, seed) + 0.18f - dist * dist * 0.75f;
        float lake = fbm(x / 9.f, y / 9.f, seed + 99);
        float m = fbm(x / 16.f, y / 16.f, seed + 55);
        float rk = fbm(x / 14.f, y / 14.f, seed + 77);
        uint8_t g, o = O_NONE;
        if (e < 0.22f) g = G_DEEP;
        else if (e < 0.30f) g = G_WATER;
        else if (e < 0.34f) g = G_SAND;
        else if (lake > 0.74f && e < 0.62f) g = G_WATER;
        else if (lake > 0.71f && e < 0.62f) g = G_SAND;
        else g = (rk > 0.62f) ? G_DIRT : G_GRASS;
        S.ground[y][x] = g;
        float r = (hash2(x, y, seed + 3) & 0xffff) / 65535.f;
        if (g == G_GRASS) {
            if (m > 0.56f ? r < 0.42f : r < 0.035f) o = O_TREE;
            else if (r < 0.06f) o = O_GRASS;
            else if (r < 0.075f) o = O_BUSH;
            else if (r < 0.095f) o = O_FLOWER;
            else if (r < 0.10f) o = O_ROCK;
        } else if (g == G_DIRT) {
            if (r < 0.26f) o = O_ROCK;
            else if (r < 0.30f) o = O_COAL;
            else if (r < 0.325f) o = O_IRON;
            else if (r < 0.34f) o = O_TREE;
        } else if (g == G_SAND) {
            if (r < 0.015f) o = O_ROCK;
        }
        S.obj[y][x] = o; S.ohp[y][x] = 0;
    }
    /* spawn point: nearest grass near center */
    int bx = WW / 2, by = WH / 2;
    for (int rad = 0; rad < 60; rad++) {
        int found = 0;
        for (int j = -rad; j <= rad && !found; j++) for (int i = -rad; i <= rad && !found; i++) {
            int x = WW / 2 + i, y = WH / 2 + j;
            if (inW(x, y) && S.ground[y][x] == G_GRASS) { bx = x; by = y; found = 1; }
        }
        if (found) break;
    }
    for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) if (inW(bx + i, by + j)) {
        if (!walkGround(S.ground[by + j][bx + i])) S.ground[by + j][bx + i] = G_GRASS;
        S.obj[by + j][bx + i] = O_NONE;
    }
    S.px = bx + 0.5f; S.py = by + 0.5f;
}

static void genTextures(void) {
    uint32_t base[5] = {0x58a83c, 0xe2d08c, 0x3a86d0, 0x2a5fa8, 0x8a6a48};
    for (int t = 0; t < 5; t++) for (int v = 0; v < 4; v++) for (int i = 0; i < 256; i++) {
        uint32_t h = hash2(i, v * 31 + t * 7, 1234);
        uint32_t c = base[t];
        int n = h & 15;
        if (t == G_GRASS) { if (n < 2) c = 0x4a9432; else if (n == 3) c = 0x68b848; else if (n == 4 && (h >> 8) % 3 == 0) c = 0x7cc456; }
        else if (t == G_SAND) { if (n < 2) c = 0xd4c07a; else if (n == 2) c = 0xeedc9e; }
        else if (t == G_DIRT) { if (n < 3) c = 0x7a5c3c; else if (n == 3) c = 0x9a7a56; else if (n == 4) c = 0x6c6c6c; }
        else if (t == G_WATER || t == G_DEEP) {
            int x = i & 15, y = i >> 4;
            float w = sinf((x + v * 4) * 0.8f + y * 0.35f) + sinf(y * 0.9f - v * 1.5f);
            if (w > 1.5f) c = t == G_WATER ? 0x6aaee8 : 0x3a74c0;
            else if (w < -1.4f) c = t == G_WATER ? 0x3278c0 : 0x22508e;
        }
        TEX[t][v][i] = c;
    }
}

/* ---------------- inventory ---------------- */
static int addItem(int item, int n, int dur) {
    if (!item) return 0;
    for (int pass = 0; pass < 2 && n > 0; pass++) for (int i = 0; i < 27 && n > 0; i++) {
        Slot *s = &S.inv[i];
        if (pass == 0 && s->item == item && s->cnt < IT[item].stack) {
            int k = IT[item].stack - s->cnt; if (k > n) k = n; s->cnt += k; n -= k;
        } else if (pass == 1 && !s->item) {
            int k = IT[item].stack; if (k > n) k = n;
            s->item = item; s->cnt = k; s->dur = dur ? dur : (IT[item].tool ? TOOLDUR[IT[item].tier] : 0); n -= k;
        }
    }
    return n; /* leftover */
}
static int countItem(int item) { int n = 0; for (int i = 0; i < 27; i++) if (S.inv[i].item == item) n += S.inv[i].cnt; return n; }
static void removeItem(int item, int n) {
    for (int i = 26; i >= 0 && n > 0; i--) if (S.inv[i].item == item) {
        int k = S.inv[i].cnt < n ? S.inv[i].cnt : n; S.inv[i].cnt -= k; n -= k;
        if (!S.inv[i].cnt) S.inv[i].item = 0;
    }
}
static Slot *selSlot(void) { return &S.inv[S.sel]; }
static void useOne(Slot *s) { if (s->cnt) s->cnt--; if (!s->cnt) { s->item = 0; s->dur = 0; } }

/* ---------------- popups / particles ---------------- */
static void popup(float x, float y, const char *s, uint32_t c) {
    for (int i = 0; i < 24; i++) if (pops[i].t <= 0) {
        pops[i].x = x; pops[i].y = y; pops[i].t = 1.3f; pops[i].c = c; snprintf(pops[i].s, 32, "%s", s); return;
    }
}
static void burst(float x, float y, uint32_t c, int n, float sp) {
    for (int k = 0; k < n; k++) for (int i = 0; i < 256; i++) if (parts[i].t <= 0) {
        float a = frand() * 6.283f, v = sp * (0.3f + frand());
        parts[i].x = x; parts[i].y = y; parts[i].vx = cosf(a) * v; parts[i].vy = sinf(a) * v - 1.5f;
        parts[i].life = parts[i].t = 0.4f + frand() * 0.4f; parts[i].c = c; break;
    }
}

/* ---------------- save/load ---------------- */
static void saveGame(void) {
    FILE *f = fopen(SAVEFILE, "wb"); if (!f) { setMsg("Nie udało się zapisać gry!"); return; }
    S.magic = MAGIC; fwrite(&S, sizeof S, 1, f); fclose(f); hasSave = 1;
}
static int loadGame(void) {
    FILE *f = fopen(SAVEFILE, "rb"); if (!f) return 0;
    static State tmp; size_t n = fread(&tmp, sizeof tmp, 1, f); fclose(f);
    if (n != 1 || tmp.magic != MAGIC) return 0;
    S = tmp; return 1;
}
static void checkSave(void) { FILE *f = fopen(SAVEFILE, "rb"); hasSave = 0; if (f) { State *t = malloc(sizeof(State)); if (t && fread(t, sizeof *t, 1, f) == 1 && t->magic == MAGIC) hasSave = 1; free(t); fclose(f); } }

/* ---------------- mobs ---------------- */
static int solidFor(int x, int y, int zombie) {
    if (!inW(x, y)) return 1;
    if (!walkGround(S.ground[y][x])) return 1;
    int o = S.obj[y][x];
    return zombie ? OB[o].zsolid : OB[o].solid;
}
static int boxFree(float x, float y, float r, int z) {
    int x0 = (int)floorf(x - r), x1 = (int)floorf(x + r), y0 = (int)floorf(y - r), y1 = (int)floorf(y + r);
    for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) if (solidFor(i, j, z)) return 0;
    return 1;
}
static void moveBox(float *x, float *y, float dx, float dy, float r, int z) {
    if (boxFree(*x + dx, *y, r, z)) *x += dx;
    if (boxFree(*x, *y + dy, r, z)) *y += dy;
}
static int countMob(int type) { int n = 0; for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == type) n++; return n; }
static Mob *spawnMob(int type, float x, float y) {
    for (int i = 0; i < MAXMOB; i++) if (!S.mob[i].type) {
        Mob *m = &S.mob[i]; memset(m, 0, sizeof *m); m->type = type; m->x = x; m->y = y; m->lx = x; m->ly = y;
        m->hp = type == M_ZOMBIE ? 24 + (S.day < 12 ? S.day : 12) * 2 : 10; return m;
    }
    return 0;
}
static int findSpawn(float dmin, float dmax, int ground, float *ox, float *oy) {
    for (int tries = 0; tries < 40; tries++) {
        float a = frand() * 6.283f, d = dmin + frand() * (dmax - dmin);
        int x = (int)(S.px + cosf(a) * d), y = (int)(S.py + sinf(a) * d);
        if (!inW(x, y) || !walkGround(S.ground[y][x]) || S.obj[y][x] != O_NONE) continue;
        if (ground >= 0 && S.ground[y][x] != ground) continue;
        *ox = x + 0.5f; *oy = y + 0.5f; return 1;
    }
    return 0;
}

static float lightLevel(void) {
    float t = S.time; /* 0..1 */
    if (t < 0.62f) return 1.f;
    if (t < 0.72f) return 1.f - (t - 0.62f) / 0.10f * 0.86f;
    if (t < 0.93f) return 0.14f;
    return 0.14f + (t - 0.93f) / 0.07f * 0.86f;
}
static int isNight(void) { return S.time > 0.68f && S.time < 0.96f; }
#define DAYLEN 420.f

static void damagePlayer(float d, float fromx, float fromy) {
    if (S.armor > 0) { d *= 0.5f; S.armor--; if (!S.armor) setMsg("Twoja zbroja się rozpadła!"); }
    S.hp -= d; hurtFlash = 0.35f;
    float dx = S.px - fromx, dy = S.py - fromy, l = sqrtf(dx * dx + dy * dy) + 0.001f;
    moveBox(&S.px, &S.py, dx / l * 0.35f, dy / l * 0.35f, 0.3f, 0);
    burst(S.px, S.py - 0.3f, 0xc02020, 6, 3);
}

static void updateMobs(float dt) {
    float light = lightLevel();
    for (int i = 0; i < MAXMOB; i++) {
        Mob *m = &S.mob[i]; if (!m->type) continue;
        float dx = S.px - m->x, dy = S.py - m->y, dist = sqrtf(dx * dx + dy * dy) + 0.0001f;
        if (dist > 45) { m->type = 0; continue; }
        if (m->hurt > 0) m->hurt -= dt;
        if (m->cd > 0) m->cd -= dt;
        /* knockback */
        moveBox(&m->x, &m->y, m->vx * dt, m->vy * dt, 0.3f, 1);
        m->vx *= powf(0.002f, dt); m->vy *= powf(0.002f, dt);
        if (m->type == M_ZOMBIE) {
            if (light > 0.8f) { m->hp -= 5 * dt; if (rnd() % 6 == 0) burst(m->x, m->y - 0.5f, 0xf08020, 1, 1.5f); if (m->hp <= 0) { burst(m->x, m->y, 0x555555, 10, 2); m->type = 0; continue; } }
            float sp = 2.3f + (S.day < 10 ? S.day : 10) * 0.08f;
            {   int zx = (int)m->x, zy = (int)m->y;
                if (inW(zx, zy) && S.obj[zy][zx] == O_SPIKES) {
                    sp *= 0.35f; m->hp -= 12 * dt; m->hurt = 0.05f;
                    if (frand() < dt * 3) { if (--S.ohp[zy][zx] <= 0) { S.obj[zy][zx] = O_NONE; burst(zx + 0.5f, zy + 0.5f, 0x8c8c8c, 8, 2); } }
                    if (m->hp <= 0) { S.kills++; burst(m->x, m->y, 0x3f6b3a, 12, 4); m->type = 0; continue; }
                }
            }
            float mx = 0, my = 0;
            if (dist < 22) {
                if (m->wt > 0) { m->wt -= dt; mx = m->wx; my = m->wy; }
                else { mx = dx / dist; my = dy / dist; }
            }
            float ox = m->x, oy = m->y;
            moveBox(&m->x, &m->y, mx * sp * dt, my * sp * dt, 0.3f, 1);
            if (mx || my) m->face = mx < 0;
            float moved = fabsf(m->x - ox) + fabsf(m->y - oy);
            if (dist < 22 && moved < sp * dt * 0.3f) {
                m->stuck += dt;
                /* attack blocking wall */
                int tx = (int)floorf(m->x + mx * 0.6f), ty = (int)floorf(m->y + my * 0.6f);
                if (inW(tx, ty) && OB[S.obj[ty][tx]].wall) {
                    if (m->cd <= 0) {
                        m->cd = 0.8f; S.ohp[ty][tx] -= 6;
                        burst(tx + 0.5f, ty + 0.5f, S.obj[ty][tx] == O_WALLS ? 0x888888 : 0x8a5a2b, 3, 2);
                        if (S.ohp[ty][tx] <= 0) { S.obj[ty][tx] = O_NONE; burst(tx + 0.5f, ty + 0.5f, 0x8a5a2b, 10, 3); }
                    }
                } else if (m->stuck > 0.5f && m->wt <= 0) {
                    float side = (rnd() & 1) ? 1 : -1;
                    m->wx = -my * side; m->wy = mx * side; m->wt = 0.7f; m->stuck = 0;
                }
            } else m->stuck = 0;
            if (dist < 0.8f && m->cd <= 0 && mode == MODE_PLAY) {
                m->cd = 1.0f;
                damagePlayer((8 + (S.day < 14 ? S.day : 14) * 0.5f) * DIFF_DMG[S.diff], m->x, m->y);
            }
        } else if (m->type == M_PIG) {
            float sp = 1.2f, mx = 0, my = 0;
            if (m->scared > 0) { m->scared -= dt; sp = 3.6f; mx = -dx / dist; my = -dy / dist; }
            else {
                m->wt -= dt;
                if (m->wt <= 0) { m->wt = 1 + frand() * 3; if (frand() < 0.4f) { m->wx = 0; m->wy = 0; } else { float a = frand() * 6.283f; m->wx = cosf(a); m->wy = sinf(a); } }
                mx = m->wx; my = m->wy;
            }
            float ox = m->x;
            moveBox(&m->x, &m->y, mx * sp * dt, my * sp * dt, 0.3f, 1);
            if (fabsf(m->x - ox) > 0.0001f) m->face = m->x < ox;
            else if (mx) m->wt = 0;
        }
    }
    /* spawning */
    S.spawnT -= dt; S.pigT -= dt;
    if (isNight() && S.spawnT <= 0) {
        S.spawnT = 3.0f;
        int cap = (int)((4 + S.day * 2) * DIFF_CAP[S.diff]); if (cap > 30) cap = 30;
        float x, y;
        if (countMob(M_ZOMBIE) < cap && findSpawn(13, 21, -1, &x, &y)) spawnMob(M_ZOMBIE, x, y);
    }
    if (!isNight() && S.pigT <= 0) {
        S.pigT = 8.0f; float x, y;
        if (countMob(M_PIG) < 22 && findSpawn(18, 32, G_GRASS, &x, &y)) spawnMob(M_PIG, x, y);
    }
}

/* ---------------- player actions ---------------- */
static float toolMult(int tool, int *tier) {
    Slot *s = selSlot(); *tier = 0;
    if (s->item && IT[s->item].tool == tool) { *tier = IT[s->item].tier; return (float[]){1, 2.2f, 3.2f, 4.6f}[*tier]; }
    return 1;
}
static void wearTool(void) {
    Slot *s = selSlot();
    if (s->item && IT[s->item].tool) {
        if (s->dur > 0) s->dur--;
        if (s->dur == 0) { char b[64]; snprintf(b, 64, "%s się złamał(a)!", IT[s->item].name); setMsg(b); s->item = 0; s->cnt = 0; }
    }
}
static const char *reqName(int tool, int tier) {
    if (tool == T_PICK) return tier >= 2 ? "Kamienny kilof" : "Drewniany kilof";
    return "narzędzie";
}

static Mob *mobAtMouse(float wx, float wy) {
    Mob *best = 0; float bd = 0.75f;
    for (int i = 0; i < MAXMOB; i++) {
        Mob *m = &S.mob[i]; if (!m->type) continue;
        float d = hypotf(m->x - wx, (m->y - 0.3f) - wy);
        if (d < bd) { bd = d; best = m; }
    }
    return best;
}

static void doAttack(Mob *m) {
    Slot *s = selSlot(); int t = s->item ? IT[s->item].tool : 0, tr = s->item ? IT[s->item].tier : 0;
    float dmg = 2;
    if (t == T_SWORD) dmg = (float[]){2, 6, 9, 14}[tr];
    else if (t == T_AXE) dmg = (float[]){2, 4, 5, 7}[tr];
    else if (t == T_PICK) dmg = (float[]){2, 3, 4, 5}[tr];
    m->hp -= dmg; m->hurt = 0.2f;
    float dx = m->x - S.px, dy = m->y - S.py, l = hypotf(dx, dy) + 0.001f;
    m->vx = dx / l * 7; m->vy = dy / l * 7;
    burst(m->x, m->y - 0.4f, m->type == M_ZOMBIE ? 0x3f6b3a : 0xc02020, 5, 3);
    atkCd = 0.42f; swingT = 0.2f;
    if (t) wearTool();
    if (m->type == M_PIG) m->scared = 4;
    if (m->hp <= 0) {
        if (m->type == M_PIG) {
            int a = irand(1, 2), b = irand(1, 2); addItem(I_RAWMEAT, a, 0); addItem(I_LEATHER, b, 0);
            char buf[32]; snprintf(buf, 32, "+%d mięso +%d skóra", a, b); popup(m->x, m->y - 1, buf, 0xffffff);
        } else {
            S.kills++;
            if (frand() < 0.3f) { addItem(I_IRON, 1, 0); popup(m->x, m->y - 1, "+1 Żelazo", 0xffffff); }
            else if (frand() < 0.3f) { addItem(I_RAWMEAT, 1, 0); popup(m->x, m->y - 1, "+1 Surowe mięso", 0xffffff); }
        }
        burst(m->x, m->y - 0.3f, m->type == M_ZOMBIE ? 0x3f6b3a : 0xc02020, 14, 4);
        m->type = 0;
    }
}

static void finishHarvest(int x, int y) {
    int o = S.obj[y][x]; const ObjInfo *b = &OB[o];
    int n = b->dmax ? irand(b->dmin, b->dmax) : 0;
    if (b->drop && n) {
        int left = addItem(b->drop, n, 0);
        char buf[40]; snprintf(buf, 40, "+%d %s", n - left, IT[b->drop].name);
        popup(x + 0.5f, y, buf, left ? 0xff8080 : 0xffffff);
        if (left) setMsg("Ekwipunek pełny!");
    }
    if (b->tool) wearTool();
    uint32_t pc = o == O_TREE ? 0x8a5a2b : (o == O_BUSH || o == O_GRASS) ? 0x3f9b3a : 0x8c8c8c;
    burst(x + 0.5f, y + 0.5f, pc, 10, 3);
    S.obj[y][x] = b->after;
    if (b->after == O_BUSHE) S.ohp[y][x] = 0;
    /* trees sometimes regrow: leave sapling chance as flower-less grass */
}

static int mobOnTile(int x, int y) {
    for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type && (int)S.mob[i].x == x && (int)S.mob[i].y == y) return 1;
    return 0;
}

static void trySleep(void) {
    if (!isNight()) { setMsg("Możesz spać tylko w nocy."); return; }
    for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == M_ZOMBIE && hypotf(S.mob[i].x - S.px, S.mob[i].y - S.py) < 12) {
        setMsg("Nie możesz spać - potwory są w pobliżu!"); return;
    }
    sleepFade = 1.6f;
}

static void rightClick(int tx, int ty, int reach) {
    Slot *s = selSlot(); int item = s->item;
    int o = reach ? S.obj[ty][tx] : -1;
    if (o == O_BED) { trySleep(); return; }
    if (o == O_CAMPFIRE && item == I_RAWMEAT) {
        useOne(s); addItem(I_COOKED, 1, 0); popup(tx + 0.5f, ty, "+1 Pieczone mięso", 0xffd080);
        burst(tx + 0.5f, ty + 0.3f, 0xf08c28, 6, 2); return;
    }
    if (item && (IT[item].food > 0 || IT[item].heal > 0) && IT[item].place == 0) {
        const ItemInfo *I = &IT[item];
        if (item == I_BANDAGE && S.hp >= 100) { setMsg("Masz pełne zdrowie."); return; }
        if (item != I_BANDAGE && S.hunger >= 99.5f) { setMsg("Nie jesteś głodny."); return; }
        S.hunger = clampf(S.hunger + I->food, 0, 100); S.thirst = clampf(S.thirst + I->drink, 0, 100);
        S.hp = clampf(S.hp + I->heal, 0, 100);
        S.toilet = clampf(S.toilet + I->food * 0.35f, 0, 100);
        if (I->heal < 0) setMsg("Surowe mięso zaszkodziło ci. Upiecz je na ognisku!");
        useOne(s); burst(S.px, S.py - 0.6f, 0xffffff, 4, 1.5f); return;
    }
    if (item == I_ARMOR) {
        S.armor = 80; useOne(s); setMsg("Założono żelazną zbroję (obrażenia -50%)."); return;
    }
    if (reach && (S.ground[ty][tx] == G_WATER) && drinkCd <= 0) {
        S.thirst = clampf(S.thirst + 18, 0, 100); drinkCd = 0.45f; S.toilet = clampf(S.toilet + 3, 0, 100);
        burst(tx + 0.5f, ty + 0.5f, 0x9ad8f8, 6, 2); popup(tx + 0.5f, ty, "Pragnienie +18", 0x9ad8f8); return;
    }
    if (item && IT[item].place && reach) {
        int po = IT[item].place;
        if (!walkGround(S.ground[ty][tx])) { setMsg("Nie można tu postawić."); return; }
        if (o != O_NONE && o != O_FLOWER && o != O_GRASS) return;
        if (OB[po].solid || po == O_DOOR) {
            if ((int)floorf(S.px - 0.3f) <= tx && (int)floorf(S.px + 0.3f) >= tx &&
                (int)floorf(S.py - 0.3f) <= ty && (int)floorf(S.py + 0.3f) >= ty && po != O_DOOR) return;
            if (mobOnTile(tx, ty)) return;
        }
        S.obj[ty][tx] = po; S.ohp[ty][tx] = WALLHP[po];
        useOne(s); burst(tx + 0.5f, ty + 0.5f, 0xb0a080, 4, 1.5f);
        return;
    }
}

static void newGame(int diff) {
    memset(&S, 0, sizeof S); S.diff = diff; S.temp = 80;
    uint32_t seed = (uint32_t)(gtime * 1000) ^ 0x9e3779b9u ^ (uint32_t)rand() ^ ((uint32_t)rand() << 15);
    S.rng = seed | 1;
    genWorld(seed);
    S.hp = 100; S.hunger = 100; S.thirst = 100; S.time = 0.06f; S.day = 1;
    for (int i = 0; i < 26; i++) { float x, y; if (findSpawn(6, 40, G_GRASS, &x, &y)) spawnMob(M_PIG, x, y); }
    memset(pops, 0, sizeof pops); memset(parts, 0, sizeof parts);
    held.item = 0; mode = MODE_PLAY; msgT = 0;
    setMsg("Zbierz drewno z drzew (LPM) i zrób kilof (E). F1 - pomoc");
}

static void die(void) {
    deathDays = S.day; deathKills = S.kills; mode = MODE_DEAD;
    remove(SAVEFILE); hasSave = 0;
}

static void updatePlay(Input *in, float dt) {
    /* time */
    float pt = S.time;
    S.time += dt / DAYLEN;
    if (S.time >= 1) { S.time -= 1; S.day++; char b[40]; snprintf(b, 40, "Dzień %d - przetrwałeś noc!", S.day); setMsg(b); }
    if (pt < 0.05f && S.time >= 0.05f) { autosaveT = 0; saveGame(); }
    autosaveT += dt;
    if (autosaveT > 90) { autosaveT = 0; saveGame(); }

    if (sleepFade > 0) {
        float before = sleepFade; sleepFade -= dt;
        if (before > 0.8f && sleepFade <= 0.8f) {
            if (S.time > 0.5f) S.day++;
            S.time = 0.04f; saveGame(); setMsg("Wyspałeś się. Nowy dzień!");
            for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == M_ZOMBIE) S.mob[i].type = 0;
        }
        return;
    }

    /* movement */
    float mx = 0, my = 0;
    if (in->down['A'] || in->down[K_LEFT]) mx -= 1;
    if (in->down['D'] || in->down[K_RIGHT]) mx += 1;
    if (in->down['W'] || in->down[K_UP]) my -= 1;
    if (in->down['S'] || in->down[K_DOWN]) my += 1;
    int run = in->down[K_SHIFT] && S.hunger > 5 && S.thirst > 5;
    float sp = run ? 6.0f : 4.0f;
    if (mx || my) {
        float l = sqrtf(mx * mx + my * my); mx /= l; my /= l;
        moveBox(&S.px, &S.py, mx * sp * dt, my * sp * dt, 0.3f, 0);
        if (mx) S.face = mx < 0;
        walkT += dt * (run ? 14 : 10);
    } else walkT = 0;

    /* survival stats */
    float drain = (run && (mx || my) ? 2.0f : 1.0f) * DIFF_DRAIN[S.diff];
    /* temperature: warm by day, cold at night, campfires and torches warm you */
    {
        float target = 85 - (1 - lightLevel()) * 70;
        int ptx = (int)S.px, pty = (int)S.py, nearFire = 0;
        for (int j = -4; j <= 4; j++) for (int i = -4; i <= 4; i++) if (inW(ptx + i, pty + j)) {
            int o = S.obj[pty + j][ptx + i];
            if (o == O_CAMPFIRE && i * i + j * j <= 16) nearFire = 2; else if (o == O_TORCH && i * i + j * j <= 4 && nearFire < 1) nearFire = 1;
        }
        if (nearFire == 2) target = 100; else if (nearFire == 1) target += 25;
        if (selSlot()->item == I_TORCH) target += 12;
        if (S.armor > 0) target += 5;
        target = clampf(target, 0, 100);
        float rate = target > S.temp ? 6.0f : 1.6f * DIFF_DRAIN[S.diff];
        if (fabsf(target - S.temp) < rate * dt) S.temp = target; else S.temp += (target > S.temp ? rate : -rate) * dt;
        if (S.temp < 20) S.hp -= 0.9f * dt;
    }
    /* toilet */
    S.toilet = clampf(S.toilet + 0.12f * DIFF_DRAIN[S.diff] * dt, 0, 100);
    if (S.toilet >= 100) S.hp -= 0.6f * dt;
    if (in->pressed['Q']) {
        if (S.toilet < 25) setMsg("Nie musisz teraz do toalety.");
        else {
            int tx = (int)S.px, ty = (int)S.py;
            if (S.obj[ty][tx] == O_NONE || S.obj[ty][tx] == O_GRASS || S.obj[ty][tx] == O_FLOWER) S.obj[ty][tx] = O_POO;
            S.toilet = 0; setMsg("Ulga! Potrzeba załatwiona.");
        }
    }
    /* defense towers shoot zombies */
    towerT -= dt;
    if (towerT <= 0) {
        towerT = 0.9f;
        int ptx = (int)S.px, pty = (int)S.py;
        for (int ty = pty - 24; ty <= pty + 24; ty++) for (int tx = ptx - 30; tx <= ptx + 30; tx++) if (inW(tx, ty) && S.obj[ty][tx] == O_TOWER) {
            Mob *best = 0; float bd = 7.0f;
            for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == M_ZOMBIE) {
                float d = hypotf(S.mob[i].x - tx - 0.5f, S.mob[i].y - ty - 0.5f); if (d < bd) { bd = d; best = &S.mob[i]; }
            }
            if (best) for (int a = 0; a < 64; a++) if (arrows[a].t <= 0) {
                float dx = best->x - tx - 0.5f, dy = best->y - 0.3f - ty, l = hypotf(dx, dy) + 0.001f;
                arrows[a] = (Arrow){tx + 0.5f, ty + 0.1f, dx / l * 14, dy / l * 14, 0.8f}; break;
            }
        }
    }
    for (int a = 0; a < 64; a++) if (arrows[a].t > 0) {
        Arrow *r = &arrows[a]; r->t -= dt; r->x += r->vx * dt; r->y += r->vy * dt;
        for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == M_ZOMBIE && hypotf(S.mob[i].x - r->x, S.mob[i].y - 0.3f - r->y) < 0.5f) {
            Mob *m = &S.mob[i]; m->hp -= 9; m->hurt = 0.15f; m->vx = r->vx * 0.3f; m->vy = r->vy * 0.3f; r->t = 0;
            burst(m->x, m->y - 0.4f, 0x3f6b3a, 4, 2);
            if (m->hp <= 0) { S.kills++; burst(m->x, m->y, 0x3f6b3a, 12, 4); m->type = 0; }
            break;
        }
    }
    S.hunger = clampf(S.hunger - 0.24f * drain * dt, 0, 100);
    S.thirst = clampf(S.thirst - 0.33f * drain * dt, 0, 100);
    if (S.hunger <= 0) S.hp -= 1.2f * dt;
    if (S.thirst <= 0) S.hp -= 1.2f * dt;
    if (S.hunger > 55 && S.thirst > 55 && S.hp < 100) S.hp = clampf(S.hp + 0.7f * dt, 0, 100);
    if (S.hp <= 0) { die(); return; }

    /* bushes regrow */
    S.regrowT += dt;
    if (S.regrowT > 1) {
        S.regrowT -= 1;
        for (int y = 0; y < WH; y++) for (int x = 0; x < WW; x++) if (S.obj[y][x] == O_BUSHE) {
            if (++S.ohp[y][x] > 100) S.obj[y][x] = O_BUSH;
        }
    }

    /* hotbar selection */
    for (int k = 0; k < 9; k++) if (in->pressed['1' + k]) S.sel = k;
    if (in->wheel) { S.sel = ((S.sel - in->wheel) % 9 + 9) % 9; }

    /* targeting */
    float wx = (in->mx + camx) / TS, wy = (in->my + camy) / TS;
    tgx = (int)floorf(wx); tgy = (int)floorf(wy);
    int reach = inW(tgx, tgy) && hypotf(tgx + 0.5f - S.px, tgy + 0.5f - S.py) < 2.7f;
    if (atkCd > 0) atkCd -= dt;
    if (swingT > 0) swingT -= dt;
    if (drinkCd > 0) drinkCd -= dt;

    Mob *mm = mobAtMouse(wx, wy);
    if (in->lmb) {
        if (mm && hypotf(mm->x - S.px, mm->y - S.py) < 2.2f) {
            if (atkCd <= 0) doAttack(mm);
            harvest = 0;
        } else if (reach) {
            int o = S.obj[tgy][tgx];
            if (o != O_NONE && OB[o].hard > 0) {
                if (hvx != tgx || hvy != tgy) { hvx = tgx; hvy = tgy; harvest = 0; }
                int tier; float mult = toolMult(OB[o].tool, &tier);
                if (OB[o].req && (OB[o].tool != T_PICK || tier < OB[o].req)) {
                    if (in->lmbp) { char b[64]; snprintf(b, 64, "Potrzebujesz: %s", reqName(OB[o].tool, OB[o].req)); setMsg(b); }
                } else {
                    harvest += dt * mult; swingT = swingT > 0 ? swingT : 0.25f;
                    if (rnd() % 8 == 0) burst(tgx + 0.5f, tgy + 0.5f, o == O_TREE ? 0x8a5a2b : 0x9a9a9a, 1, 2);
                    if (harvest >= OB[o].hard) { finishHarvest(tgx, tgy); harvest = 0; }
                }
            } else if (o == O_BUSHE && in->lmbp) setMsg("Krzak odrasta...");
            else if (o == O_NONE && S.ground[tgy][tgx] == G_WATER && drinkCd <= 0) {
                S.thirst = clampf(S.thirst + 18, 0, 100); drinkCd = 0.45f; S.toilet = clampf(S.toilet + 3, 0, 100);
                burst(tgx + 0.5f, tgy + 0.5f, 0x9ad8f8, 6, 2); popup(tgx + 0.5f, tgy, "Pragnienie +18", 0x9ad8f8);
            }
        }
    } else harvest = 0;
    if (in->rmbp) rightClick(tgx, tgy, reach);

    updateMobs(dt);
    if (S.hp <= 0) die();
}

/* ---------------- rendering ---------------- */
static float lightBuf[(SH / 2) * (SW / 2)];

static void drawWorld(void) {
    camx = S.px * TS - SW / 2; camy = S.py * TS - SH / 2;
    camx = clampf(camx, 0, WW * TS - SW); camy = clampf(camy, 0, WH * TS - SH);
    int icx = (int)camx, icy = (int)camy;
    int tx0 = icx / TS, ty0 = icy / TS, tx1 = (icx + SW) / TS + 1, ty1 = (icy + SH) / TS + 2;
    int wf = ((int)(gtime * 2)) & 3;
    for (int ty = ty0; ty <= ty1; ty++) for (int tx = tx0; tx <= tx1; tx++) {
        if (!inW(tx, ty)) continue;
        int g = S.ground[ty][tx];
        int v = (g == G_WATER || g == G_DEEP) ? (wf + (int)(hash2(tx, ty, 5) & 1)) & 3 : hash2(tx, ty, 9) & 3;
        const uint32_t *t = TEX[g][v];
        int sx = tx * TS - icx, sy = ty * TS - icy;
        for (int j = 0; j < 16; j++) {
            int yy = sy + j; if (yy < 0 || yy >= SH) continue;
            for (int i = 0; i < 16; i++) { int xx = sx + i; if (xx >= 0 && xx < SW) FB[yy * SW + xx] = t[j * 16 + i]; }
        }
        /* shoreline foam */
        if (g == G_WATER || g == G_DEEP) {
            if (inW(tx, ty - 1) && walkGround(S.ground[ty - 1][tx])) rect(sx, sy, 16, 2, 0xb8e0f8);
        } else if (g == G_SAND || g == G_GRASS || g == G_DIRT) {
            if (inW(tx, ty + 1) && !walkGround(S.ground[ty + 1][tx])) rect(sx, sy + 15, 16, 1, 0x6a5030);
        }
    }
    /* objects + mobs sorted by row */
    for (int ty = ty0; ty <= ty1; ty++) {
        for (int tx = tx0; tx <= tx1; tx++) {
            if (!inW(tx, ty)) continue;
            int o = S.obj[ty][tx]; if (!o) continue;
            int sx = tx * TS - icx, sy = ty * TS - icy;
            static const int SP[O_COUNT] = {0, SPR_TREE, SPR_ROCK, SPR_IRON, SPR_COAL, SPR_BUSH, SPR_BUSHE, SPR_FLOWER, SPR_GRASS,
                                            SPR_WALLW, SPR_WALLS, SPR_DOOR, SPR_CAMPFIRE, SPR_TORCH, SPR_BED, SPR_SPIKES, SPR_TOWER, SPR_POO};
            if (o == O_TREE) { rectA(sx + 3, sy + 13, 11, 3, 0, 90); sprEx(SP[o], sx, sy - 6, 1, hash2(tx, ty, 2) & 1, 0, 0, 0, 0); }
            else spr(SP[o], sx, sy);
            if (o == O_TREE) { /* trunk fixed already, canopy drawn */ }
            if (o == O_CAMPFIRE || o == O_TORCH) {
                int fx = sx + (o == O_TORCH ? 7 : 5), fy = sy + (o == O_TORCH ? 2 : 3), fw = o == O_TORCH ? 2 : 6, fh = o == O_TORCH ? 5 : 8;
                for (int j = 0; j < fh; j++) for (int i = 0; i < fw; i++) {
                    uint32_t h = hash2(i + (int)(gtime * 12), j, tx * 7 + ty);
                    int w = fw - (fh - j) * fw / (fh + 2);
                    if (i < (fw - w) / 2 || i >= (fw + w) / 2 + (h & 1)) continue;
                    if ((h & 7) == 0) continue;
                    uint32_t c = j < fh / 3 ? 0xf8e070 : j < fh * 2 / 3 ? 0xf8a030 : 0xe04820;
                    px(fx + i, fy + j, c);
                }
            }
            if (OB[o].wall && S.ohp[ty][tx] < WALLHP[o]) {
                int d = (WALLHP[o] - S.ohp[ty][tx]) * 6 / WALLHP[o];
                for (int k = 0; k < d; k++) px(sx + 3 + k * 2, sy + 4 + (k & 1) * 3 + k, 0x101010);
            }
        }
        /* mobs in this row */
        for (int i = 0; i < MAXMOB; i++) {
            Mob *m = &S.mob[i]; if (!m->type || (int)floorf(m->y) != ty) continue;
            int sx = (int)(m->x * TS) - icx - 8, sy = (int)(m->y * TS) - icy - 13;
            int bob = ((int)(gtime * 8 + i) & 1);
            rectA(sx + 4, sy + 13, 8, 3, 0, 80);
            sprEx(m->type == M_ZOMBIE ? SPR_ZOMBIE : SPR_PIG, sx, sy - bob, 1, m->type == M_PIG ? m->face : 0, 0, 0,
                  m->hurt > 0 ? 200 : 0, 0xffffff);
            if (m->type == M_ZOMBIE && m->hp < 24 + S.day * 2) {
                float mh = 24 + (S.day < 12 ? S.day : 12) * 2;
                rect(sx + 2, sy - 4, 12, 2, 0x400000); rect(sx + 2, sy - 4, (int)(12 * clampf(m->hp / mh, 0, 1)), 2, 0xe03030);
            }
        }
        if ((int)floorf(S.py) == ty && mode != MODE_DEAD && mode != MODE_TITLE && mode != MODE_NEWGAME && !(mode == MODE_HELP && prevMode == MODE_TITLE)) {
            int sx = (int)(S.px * TS) - icx - 8, sy = (int)(S.py * TS) - icy - 13;
            int bob = walkT > 0 ? ((int)walkT & 1) : 0;
            rectA(sx + 4, sy + 13, 8, 3, 0, 80);
            sprEx(SPR_PLAYER, sx, sy - bob, 1, S.face, 0, 0, hurtFlash > 0 ? 180 : 0, 0xff3030);
            if (S.armor > 0) { rect(sx + 4, sy + 6 - bob, 8, 1, 0xc8d0d8); rect(sx + 4, sy + 10 - bob, 8, 1, 0xc8d0d8); }
            /* held item */
            Slot *s = selSlot();
            if (s->item) {
                int hx = S.face ? sx - 5 : sx + 9, hy = sy + 2 - bob;
                if (swingT > 0) hy -= (int)(swingT * 16) % 4;
                const ItemInfo *I = &IT[s->item];
                const uint8_t *d = SPRD[I->spr];
                for (int j = 0; j < 16; j += 2) for (int k = 0; k < 16; k += 2) {
                    uint8_t v = d[j * 16 + k]; if (!v) continue;
                    uint32_t c = v == SPAL_H ? TIERC[I->tier] : v == SPAL_J ? TIERD[I->tier] : SPAL[v];
                    px(hx + (S.face ? 7 - k / 2 : k / 2), hy + j / 2, c);
                }
            }
        }
    }
    /* target highlight */
    if (mode == MODE_PLAY && inW(tgx, tgy)) {
        int reach = hypotf(tgx + 0.5f - S.px, tgy + 0.5f - S.py) < 2.7f;
        int sx = tgx * TS - icx, sy = tgy * TS - icy;
        rectO(sx, sy, 16, 16, reach ? 0xffffff : 0x707070);
        if (harvest > 0 && hvx == tgx && hvy == tgy && S.obj[tgy][tgx]) {
            float p = harvest / OB[S.obj[tgy][tgx]].hard;
            rect(sx + 1, sy - 4, 14, 3, 0x202020); rect(sx + 2, sy - 3, (int)(12 * clampf(p, 0, 1)), 1, 0x60e060);
        }
    }
    for (int a = 0; a < 64; a++) if (arrows[a].t > 0) {
        int sx = (int)(arrows[a].x * TS) - icx, sy = (int)(arrows[a].y * TS) - icy;
        float l = hypotf(arrows[a].vx, arrows[a].vy) + 0.001f;
        for (int k = 0; k < 6; k++) px(sx - (int)(arrows[a].vx / l * k), sy - (int)(arrows[a].vy / l * k), k < 2 ? 0xe0e0e0 : 0x8a5a2b);
    }
    /* particles */
    for (int i = 0; i < 256; i++) if (parts[i].t > 0) {
        int sx = (int)(parts[i].x * TS) - icx, sy = (int)(parts[i].y * TS) - icy;
        rect(sx, sy, 2, 2, parts[i].c);
    }
}

static void applyLighting(void) {
    float amb = lightLevel();
    if (sleepFade > 0) { float f = sleepFade > 0.8f ? (1.6f - sleepFade) / 0.8f : sleepFade / 0.8f; amb *= 1 - clampf(f, 0, 1); }
    if (amb >= 0.995f) return;
    typedef struct { float x, y, r; } L;
    L ls[64]; int n = 0;
    int icx = (int)camx, icy = (int)camy;
    float pr = selSlot()->item == I_TORCH ? 6.0f : 2.2f;
    ls[n++] = (L){S.px * TS - icx, (S.py - 0.3f) * TS - icy, pr * TS};
    int tx0 = icx / TS - 8, ty0 = icy / TS - 8, tx1 = (icx + SW) / TS + 8, ty1 = (icy + SH) / TS + 8;
    for (int ty = ty0; ty <= ty1; ty++) for (int tx = tx0; tx <= tx1; tx++) if (inW(tx, ty) && n < 64) {
        int o = S.obj[ty][tx];
        if (o == O_CAMPFIRE || o == O_TORCH) {
            float fl = 1 + sinf(gtime * 9 + tx) * 0.04f;
            ls[n++] = (L){(tx + 0.5f) * TS - icx, (ty + 0.5f) * TS - icy, (o == O_CAMPFIRE ? 7.5f : 5.0f) * TS * fl};
        }
    }
    for (int j = 0; j < SH / 2; j++) for (int i = 0; i < SW / 2; i++) {
        float x = i * 2 + 1, y = j * 2 + 1, b = amb;
        for (int k = 0; k < n; k++) {
            float dx = x - ls[k].x, dy = y - ls[k].y, d2 = dx * dx + dy * dy, r2 = ls[k].r * ls[k].r;
            if (d2 < r2) { float v = 1 - sqrtf(d2) / ls[k].r; v = v * 1.6f; if (v > 1) v = 1; if (v > b) b = v; }
        }
        lightBuf[j * (SW / 2) + i] = b;
    }
    for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) {
        float b = lightBuf[(y >> 1) * (SW / 2) + (x >> 1)];
        b = floorf(b * 10) / 10; /* banded pixel-style light */
        uint32_t c = FB[y * SW + x];
        int r = (int)(((c >> 16) & 255) * b), g = (int)(((c >> 8) & 255) * b), bl = (int)((c & 255) * (b * 0.85f + 0.15f));
        if (bl > 255) bl = 255;
        FB[y * SW + x] = (uint32_t)(r << 16 | g << 8 | bl);
    }
}

static void bar(int x, int y, int icon, float v, uint32_t c, uint32_t cd, int drawIcon) {
    if (drawIcon) spr(icon, x, y - 4);
    rect(x + 15, y, 84, 8, 0x1a1a1a);
    rect(x + 16, y + 1, (int)(82 * clampf(v / 100, 0, 1)), 6, c);
    rect(x + 16, y + 5, (int)(82 * clampf(v / 100, 0, 1)), 2, cd);
    char b[8]; snprintf(b, 8, "%d", (int)ceilf(v)); text(b, x + 102, y - 2, 0xffffff);
}

static void drawSlot(int x, int y, Slot *s, int selected) {
    rect(x, y, 22, 22, selected ? 0xf0f0f0 : 0x202020);
    rect(x + 1, y + 1, 20, 20, selected ? 0x6a6a6a : 0x4a4a4a);
    rect(x + 2, y + 2, 18, 18, 0x3a3a3a);
    if (s->item) {
        itemIcon(s->item, x + 3, y + 3, 1);
        if (s->cnt > 1) { char b[8]; snprintf(b, 8, "%d", s->cnt); text(b, x + 21 - textLen(b), y + 12, 0xffffff); }
        if (IT[s->item].tool && s->dur < TOOLDUR[IT[s->item].tier]) {
            float p = s->dur / (float)TOOLDUR[IT[s->item].tier];
            rect(x + 3, y + 18, 16, 2, 0x101010);
            rect(x + 3, y + 18, (int)(16 * p), 2, p > 0.5f ? 0x50d050 : p > 0.2f ? 0xe0c040 : 0xe04040);
        }
    }
}

static void drawMinimap(int x0, int y0) {
    rect(x0 - 2, y0 - 2, WW + 4, WH + 4, 0x101010);
    for (int y = 0; y < WH; y++) for (int x = 0; x < WW; x++) {
        int g = S.ground[y][x], o = S.obj[y][x];
        uint32_t c = g == G_DEEP ? 0x204a90 : g == G_WATER ? 0x3a80d0 : g == G_SAND ? 0xd8c888 : g == G_DIRT ? 0x7a6048 : 0x58a040;
        if (o == O_TREE) c = 0x2a6a2a; else if (o == O_ROCK) c = 0x8a8a8a; else if (o == O_IRON) c = 0xe0a070; else if (o == O_COAL) c = 0x303030;
        else if (o == O_TOWER) c = 0xffffff; else if (OB[o].wall) c = 0xc09060; else if (o == O_CAMPFIRE || o == O_BED) c = 0xff8030;
        px(x0 + x, y0 + y, c);
    }
    for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == M_ZOMBIE) rect(x0 + (int)S.mob[i].x, y0 + (int)S.mob[i].y, 2, 2, 0xff2020);
    int bl = ((int)(gtime * 3)) & 1;
    rect(x0 + (int)S.px - 1, y0 + (int)S.py - 1, 3, 3, bl ? 0xffffff : 0xff00ff);
}

static void drawHUD(void) {
    rectA(4, 4, 132, 74, 0x000000, 110);
    bar(8, 10, SPR_HEART, S.hp, 0xe03838, 0xa02020, 1);
    bar(8, 24, SPR_I_COOKED, S.hunger, 0xd88a3a, 0xa05a20, 1);
    bar(8, 38, SPR_DROP, S.thirst, 0x4a9ae8, 0x2a6ab8, 1);
    bar(8, 52, SPR_THERMO, S.temp, S.temp < 30 ? 0x80c0ff : 0xf0c040, S.temp < 30 ? 0x5090d0 : 0xc09020, 1);
    bar(8, 66, SPR_TOILET, 100 - S.toilet, 0xb08a5a, 0x806040, 1);
    if (S.armor > 0) { itemIcon(I_ARMOR, 140, 6, 1); char b[8]; snprintf(b, 8, "%d", S.armor); text(b, 156, 10, 0xd0d8e0); }
    /* day/time */
    char b[48]; snprintf(b, 48, "Dzień %d", S.day);
    rectA(SW - 110, 4, 106, 30, 0, 110);
    text(b, SW - 104, 8, 0xffffff);
    int night = isNight();
    text(night ? "Noc" : (S.time > 0.6f ? "Zmierzch" : "Dzień"), SW - 52, 8, night ? 0x9ab0ff : 0xffe080);
    rect(SW - 104, 24, 94, 4, 0x202020);
    rect(SW - 104 + (int)(94 * 0.68f), 24, (int)(94 * 0.28f), 4, 0x283a78);
    rect(SW - 104 + (int)(94 * S.time), 22, 2, 8, 0xffffff);
    /* kills */
    snprintf(b, 48, "Zabite zombie: %d", S.kills);
    if (S.kills) text(b, SW - 110, 38, 0xc0e0c0);
    /* hotbar */
    int hx = SW / 2 - 9 * 24 / 2, hy = SH - 28;
    for (int i = 0; i < 9; i++) drawSlot(hx + i * 24, hy, &S.inv[i], i == S.sel);
    Slot *s = selSlot();
    if (s->item) { textC(IT[s->item].name, SW / 2, hy - 14, 1, 0xffffff); }
    if (msgT > 0) {
        int w = textLen(msg) + 12;
        rectA(SW / 2 - w / 2, 60, w, 16, 0, 150);
        textC(msg, SW / 2, 63, 1, 0xfff0a0);
    }
    /* popups */
    for (int i = 0; i < 24; i++) if (pops[i].t > 0) {
        int sx = (int)(pops[i].x * TS - camx), sy = (int)(pops[i].y * TS - camy - (1.3f - pops[i].t) * 14);
        textC(pops[i].s, sx, sy, 1, pops[i].c);
    }
    if (showMap) drawMinimap(SW - WW - 8, 50);
    {
        const char *w = S.thirst < 20 ? "Pragnienie! Napij się wody." : S.hunger < 20 ? "Głód! Zjedz coś." :
                        S.temp < 25 ? "Zimno! Ogrzej się przy ognisku." : S.toilet > 85 ? "Musisz do toalety! Naciśnij Q." : 0;
        if (w && (((int)(gtime * 2)) & 1)) textC(w, SW / 2, SH - 58, 1, 0xff7060);
    }
    if (hurtFlash > 0) { for (int i = 0; i < SW; i++) { px(i, 0, 0xc02020); px(i, SH - 1, 0xc02020); } rectA(0, 0, SW, SH, 0xff0000, (int)(hurtFlash * 120)); }
}

/* ---------------- UI screens ---------------- */
static int btn(Input *in, const char *label, int cx, int y, int w) {
    int x = cx - w / 2, h = 22;
    int hov = in->mx >= x && in->mx < x + w && in->my >= y && in->my < y + h;
    rect(x, y, w, h, 0x101010);
    rect(x + 1, y + 1, w - 2, h - 2, hov ? 0x6a8a4a : 0x4a5a3a);
    rect(x + 1, y + h - 4, w - 2, 3, hov ? 0x4a6a2a : 0x2a3a22);
    textC(label, cx, y + 5, 1, 0xffffff);
    return hov && in->lmbp;
}

static int canCraft(const Recipe *r) {
    for (int k = 0; k < 3; k++) if (r->in[k][0] && countItem(r->in[k][0]) < r->in[k][1]) return 0;
    return 1;
}

static int slotAt(int mx, int my, int *ox, int *oy) {
    int gx = 24, gy = 46;
    for (int i = 0; i < 27; i++) {
        int row = i < 9 ? 3 : (i - 9) / 9, col = i % 9;
        int x = gx + col * 24, y = gy + row * 24 + (i < 9 ? 8 : 0);
        if (ox) { ox[i] = x; oy[i] = y; }
        if (mx >= x && mx < x + 22 && my >= y && my < y + 22) return i;
    }
    return -1;
}

static void putBackHeld(void) {
    if (held.item) {
        int left = addItem(held.item, held.cnt, held.dur);
        held.item = 0; held.cnt = 0;
        (void)left;
    }
}

static void drawInventory(Input *in) {
    rectA(0, 0, SW, SH, 0, 140);
    rect(14, 18, SW - 28, SH - 36, 0x1a1a1a);
    rect(16, 20, SW - 32, SH - 40, 0x3c3c3c);
    text("Ekwipunek", 24, 28, 0xffffff);
    int ox[27], oy[27];
    int hov = slotAt(in->mx, in->my, ox, oy);
    for (int i = 0; i < 27; i++) drawSlot(ox[i], oy[i], &S.inv[i], i == S.sel);
    text("Pasek szybkiego wyboru (1-9)", 24, oy[0] - 14 + 2, 0xa0a0a0);
    /* stats */
    int sy = oy[0] + 34;
    char b[96];
    text("LPM: weź/połóż, PPM: połowa.", 24, sy, 0xb0b0b0);
    text("Jedzenie i bandaże: PPM w grze.", 24, sy + 12, 0xb0b0b0);
    snprintf(b, sizeof b, "Zdrowie %d  Głód %d  Pragnienie %d", (int)S.hp, (int)S.hunger, (int)S.thirst);
    text(b, 24, sy + 30, 0xe0e0e0);
    snprintf(b, sizeof b, "Ciepło %d  Toaleta %d%%  Zbroja: %s", (int)S.temp, (int)S.toilet, S.armor > 0 ? "tak" : "brak");
    text(b, 24, sy + 42, 0xe0e0e0);
    snprintf(b, sizeof b, "Poziom: %s   Dzień %d", DIFF_NAME[S.diff], S.day);
    text(b, 24, sy + 54, 0xe0e0e0);
    /* inventory clicks */
    if (hov >= 0 && (in->lmbp || in->rmbp)) {
        Slot *s = &S.inv[hov];
        if (in->lmbp) {
            if (held.item && s->item == held.item && IT[s->item].stack > 1) {
                int k = IT[s->item].stack - s->cnt; if (k > held.cnt) k = held.cnt; s->cnt += k; held.cnt -= k; if (!held.cnt) held.item = 0;
            } else { Slot t = *s; *s = held; held = t; }
        } else if (in->rmbp) {
            if (!held.item && s->item) { int k = (s->cnt + 1) / 2; held = *s; held.cnt = k; s->cnt -= k; if (!s->cnt) s->item = 0; }
            else if (held.item && (!s->item || (s->item == held.item && s->cnt < IT[s->item].stack))) {
                if (!s->item) { s->item = held.item; s->cnt = 0; s->dur = held.dur; }
                s->cnt++; held.cnt--; if (!held.cnt) held.item = 0;
            }
        }
    }
    /* crafting */
    int cx = 262, cy = 28;
    text("Crafting - kliknij, aby wytworzyć", cx, cy, 0xffffff);
    int rowH = 15, hovR = -1;
    for (int r = 0; r < NRC; r++) {
        int y = cy + 14 + r * rowH, x = cx;
        int ok = canCraft(&RC[r]);
        int h = in->mx >= x && in->mx < SW - 22 && in->my >= y && in->my < y + rowH - 1;
        if (h) hovR = r;
        rect(x, y, SW - 22 - x, rowH - 1, h ? (ok ? 0x4a6a3a : 0x5a3a3a) : (ok ? 0x2e3e2a : 0x2e2e2e));
        itemIcon(RC[r].out, x, y - 1, 1);
        snprintf(b, sizeof b, RC[r].n > 1 ? "%s x%d" : "%s", IT[RC[r].out].name, RC[r].n);
        textS(b, x + 18, y + 1, 1, ok ? 0xffffff : 0x909090);
        int ix = x + 150;
        for (int k = 0; k < 3; k++) if (RC[r].in[k][0]) {
            int it = RC[r].in[k][0], need = RC[r].in[k][1];
            itemIcon(it, ix, y - 1, 1);
            snprintf(b, sizeof b, "%d", need);
            textS(b, ix + 16, y + 1, 1, countItem(it) >= need ? 0x90f090 : 0xf08080);
            ix += 30;
        }
    }
    if (hovR >= 0 && in->lmbp) {
        const Recipe *r = &RC[hovR];
        if (canCraft(r)) {
            for (int k = 0; k < 3; k++) if (r->in[k][0]) removeItem(r->in[k][0], r->in[k][1]);
            int left = addItem(r->out, r->n, 0);
            if (left) { setMsg("Ekwipunek pełny!"); }
            else { snprintf(b, sizeof b, "Wytworzono: %s", IT[r->out].name); setMsg(b); }
        } else setMsg("Brakuje materiałów.");
    }
    if (msgT > 0) text(msg, 24, SH - 52, 0xfff0a0);
    if (held.item) itemIcon(held.item, in->mx - 8, in->my - 8, 1);
    if (held.item && held.cnt > 1) { snprintf(b, 8, "%d", held.cnt); text(b, in->mx + 4, in->my + 2, 0xffffff); }
    else if (hov >= 0 && S.inv[hov].item) {
        const char *nm = IT[S.inv[hov].item].name; int w = textLen(nm) + 8;
        rect(in->mx + 8, in->my - 14, w, 13, 0x101010); text(nm, in->mx + 12, in->my - 13, 0xffffff);
    }
    text("E / Esc - zamknij", 24, SH - 36, 0xa0a0a0);
}

static const char *HELP[] = {
    "STEROWANIE",
    "WASD / strzałki - ruch       Shift - bieg (szybciej głodniejesz)",
    "LPM (przytrzymaj) - ścinaj, kop, zbieraj, atakuj, pij wodę",
    "PPM - jedz, stawiaj bloki, piecz mięso na ognisku, śpij w łóżku",
    "1-9 / kółko myszy - wybór przedmiotu    E / Tab - ekwipunek i crafting",
    "Q - toaleta    M - mapa    F5 - zapis    F11 - pełny ekran    Esc - pauza",
    "",
    "JAK PRZETRWAĆ",
    "1. Zetnij drzewa, zrób drewniany kilof i siekierę.",
    "2. Kop kamień, potem węgiel i żelazo (żelazo wymaga kamiennego kilofa).",
    "3. Pij wodę z jezior, zbieraj jagody, poluj na świnie.",
    "4. Surowe mięso piecz na ognisku - PPM na ognisko z mięsem w ręce.",
    "5. Przed nocą zbuduj schron ze ścian i drzwi (zombie nie przejdą drzwi).",
    "6. Pochodnie i ognisko oświetlają noc. Łóżko pozwala przespać noc.",
    "7. W nocy jest zimno - grzej się przy ognisku. Pilnuj też toalety (Q).",
    "8. Pułapki z kolcami ranią zombie, wieże same do nich strzelają.",
    "9. Zombie płoną w słońcu. Każda kolejna noc jest trudniejsza!",
};

static void drawHelp(void) {
    rectA(0, 0, SW, SH, 0, 170);
    rect(30, 24, SW - 60, SH - 48, 0x262a22);
    rectO(30, 24, SW - 60, SH - 48, 0x6a8a4a);
    int y = 36;
    for (unsigned i = 0; i < sizeof HELP / sizeof *HELP; i++) {
        int head = HELP[i][0] != 0 && strpbrk(HELP[i], "abcdefghijklmnopqrstuvwxyz") == 0;
        text(HELP[i], 44, y, head ? 0xffe080 : 0xe8e8e8); y += head ? 16 : 14;
    }
    textC("Naciśnij F1 lub Esc, aby wrócić", SW / 2, SH - 40, 1, 0xa0c080);
}

static void drawTitleBg(void) {
    /* animated backdrop: pan across the world */
    float t = gtime * 0.6f;
    S.px = WW / 2 + sinf(t * 0.1f) * 30; S.py = WH / 2 + cosf(t * 0.13f) * 25;
    drawWorld();
    rectA(0, 0, SW, SH, 0x0a1408, 110);
}
static void drawTitle(Input *in) {
    drawTitleBg();
    textC("MINE SURVIVAL", SW / 2 + 2, 52, 5, 0x1a1a1a);
    textC("MINE SURVIVAL", SW / 2, 50, 5, 0x9ae06a);
    textC("Przetrwaj jak najwięcej dni!", SW / 2, 112, 1, 0xf0f0d0);
    sprEx(SPR_PLAYER, SW / 2 - 120, 140, 3, 0, 0, 0, 0, 0);
    sprEx(SPR_ZOMBIE, SW / 2 + 72, 140, 3, 0, 0, 0, 0, 0);
    int y = 150;
    if (hasSave) { if (btn(in, "Kontynuuj", SW / 2, y, 140)) { if (loadGame()) { mode = MODE_PLAY; setMsg("Wczytano zapis."); } } y += 28; }
    if (btn(in, "Nowa gra", SW / 2, y, 140)) mode = MODE_NEWGAME; y += 28;
    if (btn(in, "Sterowanie (F1)", SW / 2, y, 140)) { prevMode = MODE_TITLE; mode = MODE_HELP; } y += 28;
    if (btn(in, "Wyjście", SW / 2, y, 140)) wantQuit = 1;
    textC("Gra wzorowana na mobilnym Mine Survival", SW / 2, SH - 16, 1, 0x90a080);
}

/* ---------------- main entry points ---------------- */
static int initialized = 0;
static State *titleWorld;

void game_init(void) {
    genTextures();
    S.rng = 0xC0FFEE;
    genWorld(4242);
    checkSave();
    initialized = 1;
}

void game_on_close(void) {
    if (mode == MODE_PLAY || mode == MODE_INV || mode == MODE_PAUSE) { putBackHeld(); saveGame(); }
}
int game_wants_quit(void) { return wantQuit; }

void game_frame(Input *in, float dt, uint32_t *fb) {
    FB = fb; gtime += dt;
    if (msgT > 0) msgT -= dt;
    if (hurtFlash > 0) hurtFlash -= dt;
    for (int i = 0; i < 24; i++) if (pops[i].t > 0) pops[i].t -= dt;
    for (int i = 0; i < 256; i++) if (parts[i].t > 0) {
        parts[i].t -= dt; parts[i].x += parts[i].vx * dt; parts[i].y += parts[i].vy * dt; parts[i].vy += 6 * dt;
    }
    if (in->pressed['M']) showMap = !showMap;

    switch (mode) {
    case MODE_TITLE:
        if (in->pressed[K_F1]) { prevMode = MODE_TITLE; mode = MODE_HELP; }
        else if (in->pressed[K_ENTER]) { if (hasSave && loadGame()) mode = MODE_PLAY; else mode = MODE_NEWGAME; }
        drawTitle(in);
        break;
    case MODE_PLAY:
        if (in->pressed[K_ESC]) { mode = MODE_PAUSE; break; }
        if (in->pressed['E'] || in->pressed[K_TAB]) { mode = MODE_INV; break; }
        if (in->pressed[K_F1]) { prevMode = MODE_PLAY; mode = MODE_HELP; break; }
        if (in->pressed[K_F5]) { saveGame(); setMsg("Gra zapisana."); }
        updatePlay(in, dt);
        drawWorld(); applyLighting();
        if (mode == MODE_PLAY) drawHUD();
        break;
    case MODE_INV:
        drawWorld(); applyLighting(); drawHUD();
        if (in->pressed[K_ESC] || in->pressed['E'] || in->pressed[K_TAB]) { putBackHeld(); mode = MODE_PLAY; }
        else drawInventory(in);
        break;
    case MODE_PAUSE:
        drawWorld(); applyLighting(); drawHUD();
        rectA(0, 0, SW, SH, 0, 150);
        textC("PAUZA", SW / 2, 80, 3, 0xffffff);
        if (btn(in, "Wróć do gry", SW / 2, 140, 170) || in->pressed[K_ESC]) mode = MODE_PLAY;
        else if (btn(in, "Zapisz grę", SW / 2, 168, 170)) { saveGame(); setMsg("Gra zapisana."); mode = MODE_PLAY; }
        else if (btn(in, "Sterowanie", SW / 2, 196, 170)) { prevMode = MODE_PAUSE; mode = MODE_HELP; }
        else if (btn(in, "Zapisz i wyjdź do menu", SW / 2, 224, 170)) { saveGame(); mode = MODE_TITLE; for (int i = 0; i < MAXMOB; i++) S.mob[i].type = 0; }
        break;
    case MODE_HELP:
        if (prevMode == MODE_TITLE) { drawTitle(&(Input){0}); } else { drawWorld(); applyLighting(); }
        drawHelp();
        if (in->pressed[K_ESC] || in->pressed[K_F1]) mode = prevMode == MODE_PAUSE ? MODE_PAUSE : prevMode;
        break;
    case MODE_NEWGAME:
        drawTitleBg();
        textC("Wybierz poziom trudności", SW / 2, 70, 2, 0xffffff);
        if (btn(in, "Łatwy - mniej zombie, wolniejszy głód", SW / 2, 120, 260)) newGame(0);
        else if (btn(in, "Normalny", SW / 2, 150, 260)) newGame(1);
        else if (btn(in, "Trudny - silne zombie, szybki głód", SW / 2, 180, 260)) newGame(2);
        else if (btn(in, "Wróć", SW / 2, 230, 260) || in->pressed[K_ESC]) mode = MODE_TITLE;
        break;
    case MODE_DEAD: {
        drawWorld(); applyLighting();
        rectA(0, 0, SW, SH, 0x400000, 150);
        textC("NIE ŻYJESZ", SW / 2, 80, 4, 0xff6060);
        char b[64]; snprintf(b, 64, "Przetrwałeś dni: %d", deathDays); textC(b, SW / 2, 140, 2, 0xffffff);
        snprintf(b, 64, "Zabite zombie: %d", deathKills); textC(b, SW / 2, 166, 1, 0xe0e0e0);
        if (btn(in, "Zagraj ponownie (R)", SW / 2, 200, 170) || in->pressed['R']) newGame(S.diff);
        else if (btn(in, "Menu główne", SW / 2, 228, 170) || in->pressed[K_ESC]) mode = MODE_TITLE;
        break; }
    }
    (void)titleWorld; (void)initialized;
}
