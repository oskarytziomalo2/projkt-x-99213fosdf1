/* Mine Survival PC v2 - core: constants, data tables, state, drawing */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stddef.h>
#include <time.h>
#include <sys/stat.h>
#include "font.h"
#include "sprites.h"

#define SW 640
#define SH 360
#define TS 16
#define NINV 36
#define SAVEFILE "minesurvival_save.dat"
#define MAXSLOT 8
static char curSave[80] = SAVEFILE;
#define MAGIC 0x4D535636u
#define MAGIC_V5 0x4D535635u
#define MAGIC_V4 0x4D535634u
#define DAYLEN 480.f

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
    int mx, my, lmb, rmb, lmbp, rmbp, wheel;
    char text[64]; int ntext;
} Input;

#include "data.c"


/* ---------------- runtime ---------------- */
enum { MODE_TITLE, MODE_PLAY, MODE_INV, MODE_PAUSE, MODE_DEAD, MODE_HELP, MODE_NEWGAME, MODE_MAP, MODE_MP, MODE_MPLIST, MODE_MPIP, MODE_NETWAIT, MODE_MPHOST, MODE_SKIN, MODE_SPLIST, MODE_NEWWORLD, MODE_ADDSERVER, MODE_HOSTSET };
static uint32_t *FB;
static int mode = MODE_TITLE, prevMode = MODE_PLAY, wantQuit = 0, hasSave = 0;
static float camx, camy, gtime, atkCd, swingT, drinkCd, hurtFlash, msgT, sleepFade, walkT, autosaveT, shake;
static int tgx = -1, tgy = -1, hvx = -1, hvy = -1; static float harvest;
static char msg[128]; static uint32_t msgC = 0xfff0a0;
static Slot held;
static int deathDays, deathKills;
static uint32_t TEX[G_COUNT][4][256];

typedef struct { float x, y, t; char s[40]; uint32_t c; } Popup;
static Popup pops[32];
typedef struct { float x, y, vx, vy, t, life; uint32_t c; } Part;
static Part parts[400];
typedef struct { float x, y, vx, vy, t, dmg; int enemy, owner, kind; } Arrow;
static int lastArrow = 0;
static Arrow arrows[96];
typedef struct { int item; float sx, sy, ex, ey, t, dur; int slot; } Flyer;
static Flyer flyers[24];
static float slotFlash[NINV];
static float towerT;
static struct { int on, bite; float x, y, t, bt; } fish;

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
static void setMsgC(const char *s, uint32_t c) { snprintf(msg, sizeof msg, "%s", s); msgT = 2.8f; msgC = c; }
static void setMsg(const char *s) { setMsgC(s, 0xfff0a0); }
static int inW(int x, int y) { return x >= 0 && y >= 0 && x < WW && y < WH; }
static int walkGround(int g) { return g != G_WATER && g != G_DEEP && g != G_LAVA; }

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
    if (a <= 0) return; if (a > 256) a = 256;
    int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y, x1 = x + w > SW ? SW : x + w, y1 = y + h > SH ? SH : y + h;
    for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) FB[j * SW + i] = mixc(FB[j * SW + i], c, a);
}
static void rectO(int x, int y, int w, int h, uint32_t c) {
    rect(x, y, w, 1, c); rect(x, y + h - 1, w, 1, c); rect(x, y, 1, h, c); rect(x + w - 1, y, 1, h, c);
}
static void ellipseA(int cx, int cy, int rx, int ry, uint32_t c, int a) {
    for (int j = -ry; j <= ry; j++) for (int i = -rx; i <= rx; i++)
        if (i * i * ry * ry + j * j * rx * rx <= rx * rx * ry * ry) { int x = cx + i, y = cy + j; if ((unsigned)x < SW && (unsigned)y < SH) FB[y * SW + x] = mixc(FB[y * SW + x], c, a); }
}
/* bevelled panel */
static void panel(int x, int y, int w, int h, uint32_t base) {
    rect(x, y, w, h, 0x0e0e0c);
    rect(x + 1, y + 1, w - 2, h - 2, mixc(base, 0xffffff, 40));
    rect(x + 2, y + 2, w - 3, h - 3, mixc(base, 0x000000, 70));
    rect(x + 2, y + 2, w - 4, h - 4, base);
}
static int swayOff = 0, swayRows = 0, dimIcon = 0;
static void sprEx(int id, int x, int y, int s, int flip, uint32_t head, uint32_t headd, int flash, uint32_t flashc) {
    const uint8_t *d = SPRDATA + SPROFF[id]; int w = SPRW[id], h = SPRH[id];
    for (int j = 0; j < h; j++) {
        int ox = j < swayRows ? swayOff : 0;
        for (int i = 0; i < w; i++) {
            uint8_t v = d[j * w + (flip ? w - 1 - i : i)];
            if (!v) continue;
            uint32_t c = SPAL[v];
            if (v == SPAL_H) c = head; else if (v == SPAL_J) c = headd;
            if (flash) c = mixc(c, flashc, flash);
            if (dimIcon) { uint32_t g = (((c >> 16) & 255) + ((c >> 8) & 255) + (c & 255)) / 3; c = mixc(c, g * 0x10101, 180); c = mixc(c, 0x202020, 110); }
            if (s == 1) px(x + i + ox, y + j, c); else rect(x + (i + ox) * s, y + j * s, s, s, c);
        }
    }
}
static void spr(int id, int x, int y) { sprEx(id, x, y, 1, 0, 0, 0, 0, 0); }
static const uint32_t POTC[6] = {0xe83060, 0xff70c0, 0x50d8ff, 0xff8a20, 0x6a6aff, 0xffb020};
static const uint32_t ACCC[6] = {0x40e080, 0xe03050, 0xff8020, 0xf0e040, 0xf0a0c0, 0xff5020};
static uint32_t itemHead(int item) {
    int t = IT[item].tier;
    if (item == I_KINGSWORD) return 0xd060ff;
    if (item == I_DRAGONSWORD) return 0xff7020;
    if (item == I_ARMORICE) return 0xc8e8ff;
    if (item == I_ARMORDRAGON) return 0xc82a1c;
    if (isPotion(item)) return POTC[item - I_POT_HEAL];
    if (IT[item].tool == T_ACC) return ACCC[t];
    if (IT[item].tool == T_BUCKET) return t == 0 ? 0x505860 : t == 1 ? 0x4a9ae8 : 0xf4f4f0;
    if (IT[item].tool == T_ARMOR && t == 1) return 0xa86a3a;
    if (IT[item].tool == T_ARMOR && t == 2) return 0xd8d0c0;
    if (item == I_SKIN_F) return 0x6ab8f0; if (item == I_SKIN_E) return 0xa86a3a;
    if (IT[item].tool == T_SPEAR || IT[item].tool == T_SHOVEL) return TIERC[t];
    return TIERC[t];
}
static uint32_t itemHeadD(int item) {
    if (item == I_KINGSWORD) return 0xf8d848;
    if (item == I_DRAGONSWORD) return 0x8a1a10;
    if (item == I_ARMORICE) return 0x5a86b0;
    if (item == I_ARMORDRAGON) return 0x6a1010;
    if (isPotion(item) || IT[item].tool == T_ACC || IT[item].tool == T_BUCKET) return mixc(itemHead(item), 0, 90);
    int t = IT[item].tier; if (IT[item].tool == T_ARMOR && t == 1) return 0x6a3a1a; if (IT[item].tool == T_ARMOR && t == 2) return 0x9a8a70;
    return TIERD[t];
}
static void itemIcon(int item, int x, int y, int s) {
    if (!item) return;
    sprEx(IT[item].spr, x, y, s, 0, itemHead(item), itemHeadD(item), 0, 0);
}

/* UTF-8 text with Polish diacritics */
static void glyph(int ch, int x, int y, int s, uint32_t c) {
    if (ch < 32 || ch > 126) ch = '?';
    const unsigned char *g = FONT[ch - 32];
    for (int j = 0; j < 11; j++) for (int i = 0; i < 6; i++)
        if (g[j] >> i & 1) { if (s == 1) px(x + i, y + j, c); else rect(x + i * s, y + j * s, s, s, c); }
}
static void dot(int x, int y, int i, int j, int s, uint32_t c) { if (s == 1) px(x + i, y + j, c); else rect(x + i * s, y + j * s, s, s, c); }
static int textS(const char *str, int x, int y, int s, uint32_t c) {
    const unsigned char *p = (const unsigned char *)str; int cx = x;
    while (*p) {
        int cp = *p++;
        if (cp >= 0xE0 && p[0] && p[1]) { cp = ((cp & 0x0F) << 12) | ((p[0] & 0x3F) << 6) | (p[1] & 0x3F); p += 2; }
        else if (cp >= 0xC0 && *p) { cp = ((cp & 0x1F) << 6) | (*p++ & 0x3F); }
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
            case 0x2713: base = 'v'; break; /* check mark */
            case 0x2022: base = '*'; break;
        }
        glyph(base, cx, y, s, c);
        int t = up ? 1 : 2;
        if (mk == 1) { dot(cx, y, 3, t, s, c); dot(cx, y, 2, t + 1, s, c); }
        else if (mk == 2) { dot(cx, y, 3, 9, s, c); dot(cx, y, 4, 10, s, c); }
        else if (mk == 3) { dot(cx, y, 2, t, s, c); dot(cx, y, 3, t, s, c); }
        else if (mk == 4 && base == 'l') { dot(cx, y, 1, 6, s, c); dot(cx, y, 0, 7, s, c); dot(cx, y, 4, 4, s, c); dot(cx, y, 5, 3, s, c); }
        else if (mk == 4) { dot(cx, y, 2, 6, s, c); dot(cx, y, 3, 5, s, c); }
        cx += 6 * s;
    }
    return cx - x;
}
static int textLen(const char *str) {
    int n = 0; for (const unsigned char *p = (const unsigned char *)str; *p; p++) if ((*p & 0xC0) != 0x80) n++;
    return n * 6;
}
static void text(const char *s, int x, int y, uint32_t c) { textS(s, x + 1, y + 1, 1, 0x101010); textS(s, x, y, 1, c); }
static void textC(const char *s, int cx, int y, int sc, uint32_t c) {
    int w = textLen(s) * sc; textS(s, cx - w / 2 + sc, y + sc, sc, 0x101010); textS(s, cx - w / 2, y, sc, c);
}
static void textR(const char *s, int rx, int y, uint32_t c) { text(s, rx - textLen(s), y, c); }
/* word-wrap text into box width (chars), returns lines drawn */
static int textWrap(const char *s, int x, int y, int maxch, uint32_t c) {
    char line[128]; int lines = 0; const char *p = s;
    while (*p) {
        int n = 0, lastSp = -1, bytes = 0, lastSpB = 0;
        const char *q = p;
        while (*q && n < maxch) { if (*q == ' ') { lastSp = n; lastSpB = bytes; } int l = ((unsigned char)*q >= 0xE0) ? 3 : ((unsigned char)*q >= 0xC0) ? 2 : 1; q += l; bytes += l; n++; }
        int take = (*q && lastSp > 0) ? lastSpB : bytes;
        if (take > 127) take = 127;
        memcpy(line, p, take); line[take] = 0;
        text(line, x, y + lines * 11, c); lines++;
        p += take; while (*p == ' ') p++;
    }
    return lines;
}
