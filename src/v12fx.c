/* ================= 6.0: glowing effects - sparks, light flashes, magic, bosses ================= */
/* Everything here is drawn AFTER the lighting pass and added on top of the picture, so magic really shines at night
   and in caves. It is all local decoration: every computer works it out from what it already sees. */

typedef struct { float x, y, vx, vy, t, life, size, grav, drag; uint32_t c; } Spark;
#define MAXSPARK 700
static Spark sparks[MAXSPARK]; static int sparkI;
typedef struct { float x, y, r, t, life; uint32_t c; } Flash;
static Flash flashes[24];
typedef struct { float x, y, r, t; uint32_t seed; } Crack;
static Crack cracks[8];
static float lastCastT = -9; static int lastCastWand;
static float waveGlowT;   /* red pulse when a raid wave arrives */

static int fxBudget(void) { return gfxLevel >= 3 ? 4 : gfxLevel == 2 ? 3 : gfxLevel == 1 ? 2 : 1; }
static void fxSpark(float x, float y, float vx, float vy, float life, float size, uint32_t c, float grav) {
    Spark *s = &sparks[sparkI]; sparkI = (sparkI + 1) % MAXSPARK;
    s->x = x; s->y = y; s->vx = vx; s->vy = vy; s->t = s->life = life; s->size = size; s->c = c; s->grav = grav; s->drag = 1.6f;
}
static void fxBurst(float x, float y, int n, float speed, uint32_t c, float life, float size, float grav) {
    n = n * fxBudget() / 4; if (n < 1) n = 1;
    for (int i = 0; i < n; i++) { float a = frand() * 6.283f, v = speed * (0.3f + frand() * 0.7f); fxSpark(x, y, cosf(a) * v, sinf(a) * v * 0.7f - speed * 0.15f, life * (0.6f + frand() * 0.6f), size * (0.6f + frand() * 0.7f), c, grav); }
}
static void fxFlash(float x, float y, float r, uint32_t c, float life) {
    int k = 0; float tmin = 99; for (int i = 0; i < 24; i++) { if (flashes[i].t <= 0) { k = i; break; } if (flashes[i].t < tmin) { tmin = flashes[i].t; k = i; } }
    flashes[k] = (Flash){x, y, r, life, life, c};
}
static void fxCrack(float x, float y, float r) { for (int i = 0; i < 8; i++) if (cracks[i].t <= 0) { cracks[i] = (Crack){x, y, r, 2.5f, (uint32_t)rnd()}; return; } }

/* additive light blob in screen pixels */
static void glowAdd(int cx, int cy, int r, uint32_t c, int inten) {
    if (r < 1 || inten <= 0 || gfxLevel == 0 || !optGlow) return;
    int cr = (c >> 16) & 255, cg = (c >> 8) & 255, cb = c & 255, r2 = r * r;
    int x0 = cx - r < 0 ? 0 : cx - r, x1 = cx + r >= SW ? SW - 1 : cx + r, y0 = cy - r < 0 ? 0 : cy - r, y1 = cy + r >= SH ? SH - 1 : cy + r;
    for (int y = y0; y <= y1; y++) {
        int dy = y - cy; uint32_t *row = &FB[y * SW];
        for (int x = x0; x <= x1; x++) {
            int dx = x - cx, d2 = dx * dx + dy * dy; if (d2 >= r2) continue;
            int f = 256 - d2 * 256 / r2; f = f * f >> 8; f = f * inten >> 8;
            uint32_t p = row[x]; int pr = ((p >> 16) & 255) + (cr * f >> 8), pg = ((p >> 8) & 255) + (cg * f >> 8), pb = (p & 255) + (cb * f >> 8);
            row[x] = (uint32_t)((pr > 255 ? 255 : pr) << 16 | (pg > 255 ? 255 : pg) << 8 | (pb > 255 ? 255 : pb));
        }
    }
}
static void addPx(int x, int y, uint32_t c, int a) {
    if ((unsigned)x >= SW || (unsigned)y >= SH) return;
    uint32_t p = FB[y * SW + x]; int pr = ((p >> 16) & 255) + (((c >> 16) & 255) * a >> 8), pg = ((p >> 8) & 255) + (((c >> 8) & 255) * a >> 8), pb = (p & 255) + ((c & 255) * a >> 8);
    FB[y * SW + x] = (uint32_t)((pr > 255 ? 255 : pr) << 16 | (pg > 255 ? 255 : pg) << 8 | (pb > 255 ? 255 : pb));
}

/* ---- named effects used by gameplay code ---- */
static void fxImpact(int kind, float x, float y) {
    if (kind == PJ_FIRE || kind == PJ_FIREARROW) { fxBurst(x, y, 26, 5, 0xff8a30, 0.55f, 1.6f, -2); fxBurst(x, y, 10, 3, 0xffe080, 0.35f, 2.2f, 0); fxFlash(x, y, 2.2f, 0xff7020, 0.35f); }
    else if (kind == PJ_ICE) { fxBurst(x, y, 22, 5, 0xbfe8ff, 0.6f, 1.4f, 3); fxBurst(x, y, 8, 2, 0xffffff, 0.5f, 2, 0); fxFlash(x, y, 1.8f, 0x70c8ff, 0.3f); }
    else if (kind == PJ_POISON) { fxBurst(x, y, 16, 3, 0x70f050, 0.7f, 1.6f, -1); fxFlash(x, y, 1.4f, 0x60e040, 0.3f); }
    else if (kind == PJ_WEB) fxBurst(x, y, 10, 2, 0xe8e8f0, 0.5f, 1, 2);
}
static void fxCastFlash(int wand) {
    static const uint32_t WC[5] = {0xff7020, 0x80d0ff, 0xfff080, 0x60f080, 0x90d8ff};
    lastCastT = gtime; lastCastWand = wand;
    fxFlash(S.px + (S.face == 2 ? -0.5f : S.face == 3 ? 0.5f : 0), S.py - 0.6f, 1.3f, WC[wand % 5], 0.2f);
}
static void fxAbility(int wand, float wx, float wy) {
    float x = S.px, y = S.py;
    if (wand == 0) {   /* fire ring: a wave of flame rolling outwards */
        for (int k = 0; k < 90; k++) { float a = k * 0.0698f; fxSpark(x, y - 0.3f, cosf(a) * 7, sinf(a) * 4.5f, 0.7f, 2.0f, k & 1 ? 0xff6020 : 0xffc040, -1); }
        fxFlash(x, y, 4.5f, 0xff6020, 0.6f); fxCrack(x, y, 1.5f);
    } else if (wand == 1) {   /* blizzard: a whirl of snow */
        for (int k = 0; k < 120; k++) { float a = frand() * 6.283f, r = 0.5f + frand() * 4.5f; fxSpark(x + cosf(a) * r, y + sinf(a) * r * 0.6f - 0.4f, -sinf(a) * 6, cosf(a) * 3.5f, 0.9f + frand() * 0.6f, 1.2f + frand(), k % 3 ? 0xffffff : 0x9ad8ff, 0.5f); }
        fxFlash(x, y, 5, 0x80c8ff, 0.7f);
    } else if (wand == 2) {   /* storm: the whole screen flickers */
        fxFlash(wx, wy, 6, 0xfff8c0, 0.35f); fxFlash(x, y, 3, 0x8090ff, 0.4f); lightningT = fmaxf(lightningT, 0.2f);
    } else if (wand == 3) {   /* life aura: rising green motes and leaves */
        for (int k = 0; k < 70; k++) { float a = frand() * 6.283f, r = frand() * 2.2f; fxSpark(x + cosf(a) * r, y + sinf(a) * r * 0.5f, cosf(a) * 0.5f, -1.5f - frand() * 2.5f, 1.2f + frand(), 1.4f + frand(), k % 4 ? 0x70ff90 : 0xfff0a0, -0.6f); }
        fxFlash(x, y - 0.5f, 3.5f, 0x60f080, 0.9f);
    } else {                  /* star rain: a glow over the target area */
        fxFlash(wx, wy, 4, 0x80b0ff, 1.2f);
    }
}
static void fxHeal(void) { for (int k = 0; k < 18; k++) fxSpark(S.px + frand() - 0.5f, S.py - frand() * 0.5f, frand() - 0.5f, -1.5f - frand() * 2, 0.9f, 1.4f, 0x70ff90, -0.5f); fxFlash(S.px, S.py - 0.5f, 1.6f, 0x60f080, 0.4f); }
static void fxBolt(float x0, float y0, float x1, float y1) { fxFlash(x1, y1, 2.2f, 0xfff4a0, 0.25f); fxFlash(x0, y0, 1.2f, 0x9ab0ff, 0.2f); fxBurst(x1, y1, 14, 6, 0xfff080, 0.35f, 1.4f, 2); }
static void fxStarImpact(float x, float y) { fxBurst(x, y, 34, 7, 0x90e0ff, 0.6f, 1.8f, 3); fxBurst(x, y, 12, 3, 0xffffff, 0.4f, 2.4f, 0); fxFlash(x, y, 3, 0x80c8ff, 0.5f); fxCrack(x, y, 0.9f); }

/* ---- bosses: everything is detected from what this computer sees, so clients get it too ---- */
static uint8_t fxSeenType[MAXMOB]; static float fxSeenAtk[MAXMOB], fxSeenX[MAXMOB], fxSeenY[MAXMOB], fxSeenHp[MAXMOB];
static float bossMaxHpView(const Mob *m) { return netMode == NM_CLIENT ? (bossMaxSeen > 0 ? bossMaxSeen : MI[m->type].hp) : (m->hx > 0 ? m->hx : MI[m->type].hp); }
static void fxBossSpawn(Mob *m) {
    uint32_t bc = bossColor(m->type);
    for (int k = 0; k < 120; k++) { float a = frand() * 6.283f, r = frand() * 1.2f; fxSpark(m->x + cosf(a) * r, m->y + sinf(a) * r * 0.5f, cosf(a) * 0.6f, -4 - frand() * 9, 1.2f + frand() * 0.8f, 1.5f + frand() * 1.5f, k % 3 ? bc : 0xffffff, 0); }
    fxFlash(m->x, m->y - 1, 7, bc, 1.6f); fxFlash(m->x, m->y - 1, 3, 0xffffff, 0.6f);
    addRing(m->x, m->y, 6, 1.2f, bc); addRing(m->x, m->y, 3, 0.8f, 0xffffff); shake = fmaxf(shake, 0.6f);
}
static void fxBossSlam(Mob *m) {
    float R = m->type == M_ICEGOLEM ? 3.6f : 3.8f; uint32_t bc = m->type == M_ICEGOLEM ? 0xb0e0ff : 0xc09060;
    for (int k = 0; k < 70; k++) { float a = frand() * 6.283f, v = 3 + frand() * 6; fxSpark(m->x + cosf(a) * 0.6f, m->y + sinf(a) * 0.4f, cosf(a) * v, sinf(a) * v * 0.6f - 4 - frand() * 3, 0.8f + frand() * 0.5f, 1.4f + frand() * 1.4f, k % 4 ? bc : 0x5a4a3a, 9); }
    for (int k = 0; k < 48; k++) { float a = k * 0.1309f; fxSpark(m->x + cosf(a) * 0.8f, m->y + sinf(a) * 0.5f, cosf(a) * R * 2.2f, sinf(a) * R * 1.3f, 0.5f, 2.6f, m->type == M_ICEGOLEM ? 0xe0f4ff : 0x9a8a70, 0); }
    fxFlash(m->x, m->y, R + 1, m->type == M_ICEGOLEM ? 0x80c8ff : 0xff6030, 0.45f); fxCrack(m->x, m->y, R * 0.8f);
}
static void fxBossDeath(float x, float y, int type) {
    uint32_t bc = bossColor(type);
    for (int k = 0; k < 220; k++) { float a = frand() * 6.283f, v = 2 + frand() * 10; fxSpark(x, y - 1, cosf(a) * v, sinf(a) * v * 0.7f - 2, 1 + frand() * 1.2f, 1.5f + frand() * 2.5f, k % 3 == 0 ? 0xffffff : k % 3 == 1 ? bc : 0xffe080, 2); }
    fxFlash(x, y - 1, 9, bc, 1.8f); fxFlash(x, y - 1, 4, 0xffffff, 0.8f); shake = fmaxf(shake, 0.9f);
}

static void fxTick(float dt) {
    if (dt <= 0 || dt > 0.1f) dt = 0.016f;
    for (int i = 0; i < MAXSPARK; i++) { Spark *s = &sparks[i]; if (s->t <= 0) continue; s->t -= dt;
        float d = 1 - s->drag * dt; if (d < 0) d = 0; s->vx *= d; s->vy *= d; s->vy += s->grav * dt; s->x += s->vx * dt; s->y += s->vy * dt; }
    for (int i = 0; i < 24; i++) if (flashes[i].t > 0) flashes[i].t -= dt;
    for (int i = 0; i < 8; i++) if (cracks[i].t > 0) cracks[i].t -= dt;
    if (waveGlowT > 0) waveGlowT -= dt;
    int b = fxBudget();
    /* trails of magic projectiles */
    for (int a = 0; a < 96; a++) { Arrow *r = &arrows[a]; if (r->t <= 0) continue;
        if (r->kind == PJ_FIRE && frand() < 0.5f * b) fxSpark(r->x, r->y, -r->vx * 0.08f + frand() - 0.5f, -r->vy * 0.08f - 0.6f, 0.35f, 1.4f, frand() < 0.5f ? 0xff7020 : 0xffc040, -2);
        else if (r->kind == PJ_ICE && frand() < 0.4f * b) fxSpark(r->x, r->y, frand() - 0.5f, frand() - 0.5f, 0.4f, 1.1f, frand() < 0.5f ? 0xffffff : 0x9ad8ff, 1);
        else if (r->kind == PJ_POISON && frand() < 0.3f * b) fxSpark(r->x, r->y, frand() - 0.5f, -0.5f, 0.5f, 1.3f, 0x70f050, -1);
        else if (r->kind == PJ_FIREARROW && frand() < 0.25f * b) fxSpark(r->x, r->y, 0, -0.8f, 0.3f, 1, 0xff8030, -1);
    }
    for (int i = 0; i < 24; i++) if (stars[i].t > 0 && frand() < 0.5f * b) {
        float f = stars[i].t; fxSpark(stars[i].x + f * 60 / TS, stars[i].y - f * 160 / TS, frand() - 0.5f, -1, 0.45f, 1.6f, frand() < 0.5f ? 0xffffff : 0x90d8ff, 0);
    }
    /* bosses and elites */
    for (int i = 0; i < MAXMOB; i++) {
        Mob *m = &S.mob[i];
        if (fxSeenType[i] && isBoss(fxSeenType[i]) && (!m->type || m->type != fxSeenType[i]) && fxSeenHp[i] < bossMaxHpView(m) * 0.25f + 1 && hypotf(fxSeenX[i] - S.px, fxSeenY[i] - S.py) < 40)
            fxBossDeath(fxSeenX[i], fxSeenY[i], fxSeenType[i]);
        if (m->type && isBoss(m->type) && fxSeenType[i] != m->type && hypotf(m->x - S.px, m->y - S.py) < 40) fxBossSpawn(m);
        if (m->type && (m->type == M_BOSS || m->type == M_ICEGOLEM) && fxSeenAtk[i] > 0.05f && m->atk <= 0.01f) fxBossSlam(m);
        fxSeenType[i] = m->type; fxSeenAtk[i] = m->type ? m->atk : 0; fxSeenX[i] = m->x; fxSeenY[i] = m->y; fxSeenHp[i] = m->hp;
        if (!m->type || hypotf(m->x - S.px, m->y - S.py) > 24) continue;
        if (isBoss(m->type)) {
            int rage = m->hp < bossMaxHpView(m) * 0.5f;
            if (frand() < (rage ? 0.9f : 0.35f) * b * dt * 30 / 4) {
                float a = frand() * 6.283f; uint32_t c = rage ? (frand() < 0.5f ? 0xff4020 : 0xffa040) : bossColor(m->type);
                fxSpark(m->x + cosf(a) * 1.2f, m->y + sinf(a) * 0.5f, cosf(a) * 0.4f, rage ? -3 - frand() * 2 : -1 - frand(), rage ? 0.6f : 1.0f, rage ? 2.0f : 1.5f, c, rage ? -2 : 0);
            }
        } else {
            int e = eliteOf(m); if (!e || frand() > 0.12f * b) continue;
            static const uint32_t EC[6] = {0, 0xff7020, 0xd0f0ff, 0x70e040, 0xb060ff, 0xffd060};
            fxSpark(m->x + frand() - 0.5f, m->y - frand() * 0.8f, 0, e == EL_ICE ? 0.6f : -1.2f, 0.7f, 1.2f, EC[e], e == EL_ICE ? 0.5f : -0.5f);
        }
    }
}

/* drawn after lighting */
static void fxDraw(void) {
    int icx = (int)floorf(camx), icy = (int)floorf(camy), hi = gfxLevel >= 2;
    #define SX(wx) ((int)((wx) * TS) - icx)
    #define SY(wy) ((int)((wy) * TS) - icy)
    /* ground cracks */
    for (int i = 0; i < 8; i++) if (cracks[i].t > 0) {
        Crack *c = &cracks[i]; int a = (int)(fminf(c->t, 1) * 200), cx = SX(c->x), cy = SY(c->y);
        for (int k = 0; k < 9; k++) {
            uint32_t h = hash2(c->seed, k, 3); float ang = k * 0.698f + (h & 255) / 255.f * 0.5f; int L = (int)(c->r * TS * (0.6f + ((h >> 8) & 255) / 512.f));
            int x = cx, y = cy;
            for (int s = 1; s <= 4; s++) { int nx = cx + (int)(cosf(ang) * L * s / 4) + (int)((h >> (s * 3)) % 5) - 2, ny = cy + (int)(sinf(ang) * L * s / 4 * 0.6f) + (int)((h >> (s * 4)) % 3) - 1;
                for (int q = 0; q <= 8; q++) { int xx = x + (nx - x) * q / 8, yy = y + (ny - y) * q / 8; if ((unsigned)xx < SW && (unsigned)yy < SH) FB[yy * SW + xx] = mixc(FB[yy * SW + xx], 0x140c06, a); }
                x = nx; y = ny; }
        }
    }
    if (gfxLevel == 0) return;
    /* light flashes */
    for (int i = 0; i < 24; i++) if (flashes[i].t > 0) { Flash *f = &flashes[i]; float k = f->t / f->life; glowAdd(SX(f->x), SY(f->y), (int)(f->r * TS * (1.2f - k * 0.4f)), f->c, (int)(220 * k)); }
    /* glowing projectiles */
    for (int a = 0; a < 96; a++) { Arrow *r = &arrows[a]; if (r->t <= 0) continue;
        int x = SX(r->x), y = SY(r->y);
        if (r->kind == PJ_FIRE) { glowAdd(x, y, hi ? 16 : 10, 0xff6020, 150); glowAdd(x, y, 5, 0xffe0a0, 200); }
        else if (r->kind == PJ_ICE) { glowAdd(x, y, hi ? 12 : 8, 0x60b8ff, 130); glowAdd(x, y, 3, 0xffffff, 200); }
        else if (r->kind == PJ_POISON) glowAdd(x, y, 9, 0x50d030, 120);
        else if (r->kind == PJ_FIREARROW) glowAdd(x, y, 6, 0xff7020, 110);
    }
    /* lightning */
    for (int i = 0; i < 12; i++) if (bolts[i].t > 0) {
        Bolt *bo = &bolts[i]; int x0 = SX(bo->x0), y0 = SY(bo->y0), x1 = SX(bo->x1), y1 = SY(bo->y1);
        for (int s = 0; s <= 6; s++) glowAdd(x0 + (x1 - x0) * s / 6, y0 + (y1 - y0) * s / 6, hi ? 12 : 8, 0x8090ff, 70);
        glowAdd(x1, y1, 14, 0xfff4a0, 160);
        if (hi) { uint32_t h = hash2(i, (int)(gtime * 40), 77);   /* small side branches */
            for (int k = 0; k < 3; k++) { int t = 1 + (int)((h >> (k * 5)) % 5), bx = x0 + (x1 - x0) * t / 6, by = y0 + (y1 - y0) * t / 6, ex = bx + (int)((h >> (k * 3 + 9)) % 21) - 10, ey = by + (int)((h >> (k * 4 + 13)) % 21) - 10;
                for (int q = 0; q <= 10; q++) addPx(bx + (ex - bx) * q / 10, by + (ey - by) * q / 10, 0xd0d8ff, 220); } }
    }
    /* falling stars and their target marks */
    for (int i = 0; i < 24; i++) if (stars[i].t > 0) {
        float f = stars[i].t; int tx = SX(stars[i].x), ty = SY(stars[i].y), sx = tx + (int)(f * 60), sy = ty - (int)(f * 160);
        glowAdd(sx, sy, hi ? 14 : 9, 0x80c8ff, 180); glowAdd(sx, sy, 4, 0xffffff, 220);
        int R = 8 + (int)(f * 10); for (int k = 0; k < 32; k++) { float an = k * 0.196f + gtime * 3; addPx(tx + (int)(cosf(an) * R), ty + (int)(sinf(an) * R * 0.55f), 0x80c8ff, 140); }
    }
    /* sparks */
    for (int i = 0; i < MAXSPARK; i++) { Spark *s = &sparks[i]; if (s->t <= 0) continue;
        float k = s->t / s->life; int x = SX(s->x), y = SY(s->y), a = (int)(255 * (k < 0.3f ? k / 0.3f : 1));
        if (x < -20 || y < -20 || x > SW + 20 || y > SH + 20) continue;
        if (hi && s->size > 1.2f) glowAdd(x, y, (int)(s->size * 2.2f), s->c, a / 2);
        addPx(x, y, s->c, a); if (s->size > 1.8f) { addPx(x + 1, y, s->c, a / 2); addPx(x, y + 1, s->c, a / 2); }
    }
    /* boss and elite auras */
    for (int i = 0; i < MAXMOB; i++) { Mob *m = &S.mob[i]; if (!m->type) continue;
        int x = SX(m->x), y = SY(m->y); if (x < -60 || y < -60 || x > SW + 60 || y > SH + 80) continue;
        if (isBoss(m->type)) { int rage = m->hp < bossMaxHpView(m) * 0.5f; float pu = 0.5f + 0.5f * sinf(gtime * (rage ? 7 : 3));
            glowAdd(x, y - (m->type == M_DRAGON ? 30 : 12), hi ? 46 : 30, rage ? 0xff3010 : bossColor(m->type), (int)(40 + pu * (rage ? 70 : 40))); }
        else { int e = eliteOf(m); if (e) { static const uint32_t EC[6] = {0, 0xff6020, 0x80c8ff, 0x60e040, 0xa050ff, 0xffd060}; glowAdd(x, y - 6, hi ? 16 : 11, EC[e], (int)(60 + 30 * sinf(gtime * 4 + m->seed))); } }
    }
    /* the wand that just cast */
    if (gtime - lastCastT < 0.25f) { static const uint32_t WC[5] = {0xff7020, 0x80d0ff, 0xfff080, 0x60f080, 0x90d8ff};
        int x = SX(S.px) + (S.face == 2 ? -8 : S.face == 3 ? 8 : 0), y = SY(S.py) - 10; glowAdd(x, y, 12, WC[lastCastWand % 5], (int)(200 * (1 - (gtime - lastCastT) / 0.25f))); }
    #undef SX
    #undef SY
}

/* ---- combat juice ---- */
static void fxBurstFwd(float x, float y, int combo) {
    uint32_t c = combo >= 6 ? 0xff9040 : 0xffe080;
    fxBurst(x, y, 14 + combo * 2, 5, c, 0.35f, 1.6f, 2); fxFlash(x, y, 1.4f, c, 0.2f);
}
static void fxDodgeTrail(void) {
    fxSpark(S.px + frand() * 0.4f - 0.2f, S.py - 0.4f - frand() * 0.5f, -dodgeDX * 2, -dodgeDY * 2, 0.3f, 1.6f, 0xa0e0ff, 0);
}

/* ---- raids and elites: warnings you can see ---- */
static int fxLastWave; static uint8_t fxEliteSeen[MAXMOB];
static void raidHudFx(void) {
    /* a new wave: red pulse around the screen (and the horn for players who are not the host) */
    if (S.braidOn && S.braidWave != fxLastWave) { waveGlowT = 3; if (netMode == NM_CLIENT) sfx_play(SFX_HORN, 0.9f, 1); }
    fxLastWave = S.braidOn ? S.braidWave : 0;
    float base = S.braidOn ? 0.25f + 0.15f * sinf(gtime * 3) : 0, wave = waveGlowT > 0 ? waveGlowT / 3 : 0;
    float a = fmaxf(base, wave * (0.6f + 0.4f * sinf(gtime * 12)));
    if (a > 0.01f) for (int k = 0; k < 22; k++) { int al = (int)(a * 150 * (22 - k) / 22);
        rectA(0, k, SW, 1, 0xa00000, al); rectA(0, SH - 1 - k, SW, 1, 0xa00000, al); rectA(k, 0, 1, SH, 0xa00000, al); rectA(SW - 1 - k, 0, 1, SH, 0xa00000, al); }
    /* where the raiders are: red arrows at the edge of the screen */
    if (S.braidOn || S.raidOn) {
        int shown = 0;
        for (int i = 0; i < MAXMOB && shown < 24; i++) { Mob *m = &S.mob[i]; if (!m->type || !(m->flags & MF_RAID) || layerOf(m->y) != layerOf(S.py)) continue;
            int sx = (int)(m->x * TS - camx), sy = (int)(m->y * TS - camy); if (sx > 0 && sx < SW && sy > 0 && sy < SH) continue;
            float an = atan2f(m->y - S.py, m->x - S.px), ca = cosf(an), sa = sinf(an);
            int x = SW / 2 + (int)(ca * (SW / 2 - 14)), y = SH / 2 + (int)(sa * (SH / 2 - 14)); if (y < 14) y = 14; if (y > SH - 14) y = SH - 14;
            for (int q = 0; q < 7; q++) { int w = (7 - q) / 2; for (int r = -w; r <= w; r++) px(x + (int)(ca * (q - 3) - sa * r), y + (int)(sa * (q - 3) + ca * r), q > 4 ? 0xffd0c0 : 0xff3020); }
            shown++; }
    }
    /* an elite shows up: announce it once */
    for (int i = 0; i < MAXMOB; i++) { Mob *m = &S.mob[i]; int e = eliteOf(m);
        if (!e) { fxEliteSeen[i] = 0; continue; }
        if (fxEliteSeen[i]) continue;
        if (hypotf(m->x - S.px, m->y - S.py) > 16) continue;
        fxEliteSeen[i] = 1;
        static const uint32_t EC[6] = {0, 0xff7020, 0x80d0ff, 0x70e040, 0xb060ff, 0xffd060};
        char b[64]; snprintf(b, sizeof b, "Elitarny wróg: %s %s!", ELNAME[e], MI[m->type].name); setMsgC(b, EC[e]);
        fxFlash(m->x, m->y - 0.5f, 2.5f, EC[e], 0.7f); fxBurst(m->x, m->y - 0.5f, 30, 4, EC[e], 0.8f, 1.6f, -1);
        if (netMode == NM_CLIENT) sfx_play(SFX_ELITE, 0.6f, 1);
    }
}
