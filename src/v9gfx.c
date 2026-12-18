/* ================= v9 graphics: quality levels, shadows, smooth light, bloom, grading, weather ================= */
static void sprF(int id, int x, int y, float sc, int flip, int flash, uint32_t fc) {
    const uint8_t *d = SPRDATA + SPROFF[id]; int w = SPRW[id], h = SPRH[id];
    int W = (int)(w * sc + 0.5f), H = (int)(h * sc + 0.5f);
    for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
        int si = (int)(i / sc), sj = (int)(j / sc); if (si >= w) si = w - 1; if (sj >= h) sj = h - 1;
        uint8_t v = d[sj * w + (flip ? w - 1 - si : si)]; if (!v) continue;
        uint32_t c = SPAL[v]; if (flash) c = mixc(c, fc, flash);
        px(x + i, y + j, c);
    }
}
static const char *PETN[16] = {"Mruczek", "Filemon", "Puszek", "Kicia", "Rudy", "Gacek", "Tygrys", "Łatka", "Kapitan", "Kiwi", "Rio", "Ara", "Bąbel", "Figa", "Mela", "Śnieżek"};

/* ---------------- object hooks ---------------- */
static int v9ObjSprite(int o, int tx, int ty, int id) {
    if (isFruitTree(o)) {
        int icx = (int)floorf(camx), icy = (int)floorf(camy), sx = tx * TS - icx, sy = ty * TS - icy, h = S.ohp[ty][tx];
        if (h < 0) { sprEx(SPR_SAPLING, sx, sy + 16 - SPRH[SPR_SAPLING], 1, 0, 0, 0, 0, 0); return -1; }
        int ripe = h >= FRUIT_RIPE;
        int sid = o == O_APPLETREE ? (ripe ? SPR_APPLETREE_F : SPR_APPLETREE) : o == O_CHERRYTREE ? (ripe ? SPR_CHERRYTREE_F : SPR_CHERRYTREE) : (ripe ? SPR_GRAPEVINE_F : SPR_GRAPEVINE);
        if (o != O_GRAPEVINE) ellipseA(sx + 8, sy + 13, 6, 2, 0, 80);
        float sw = sinf(gtime * 1.3f + tx * 0.7f + ty * 0.3f);
        swayOff = sw > 0.55f && gfxLevel > 0 && o != O_GRAPEVINE ? 1 : 0; swayRows = 8;
        int ta = 0; uint32_t tc = 0; int ssn = seasonOf(S.day);
        if (ssn == 3 && !nearGreenhouse(tx, ty)) { ta = 90; tc = 0xf0f4ff; } else if (ssn == 2 && !ripe) { ta = 50; tc = 0xd88a30; }
        sprEx(sid, sx, sy + 16 - SPRH[sid], 1, hash2(tx, ty, 2) & 1, 0, 0, ta, tc);
        swayOff = 0; swayRows = 0;
        if (ripe && gfxLevel >= 2 && ((int)(gtime * 2 + tx * 3 + ty) % 7) == 0) px(sx + 4 + (int)(hash2(tx, ty, (int)gtime) % 8), sy + 4, 0xffffff);
        return -1;
    }
    if (o == O_BELL) { drawBellObj(tx * TS - (int)floorf(camx), ty * TS - (int)floorf(camy)); return -1; }
    if (o == O_BOULDER || (o == O_CAVEDOWN && ty < SURF)) {
        int icx = (int)floorf(camx), icy = (int)floorf(camy), sx = tx * TS - icx, sy = ty * TS - icy, cx = sx + 8;
        if (o == O_BOULDER) {   /* a big mossy boulder, wider than its tile */
            int dmg = S.ohp[ty][tx] < 0 ? -S.ohp[ty][tx] : 0; (void)dmg;
            ellipseA(cx, sy + 14, 12, 3, 0, 90);
            ellipseA(cx, sy + 7, 12, 9, 0x4e4a46, 255);
            ellipseA(cx - 1, sy + 5, 10, 7, 0x75706a, 255);
            ellipseA(cx - 3, sy + 2, 6, 4, 0x8e8880, 255);
            ellipseA(cx - 5, sy + 0, 2, 1, 0xb4aea4, 200);
            ellipseA(cx + 4, sy - 1, 4, 2, 0x5a8a3a, 220); ellipseA(cx + 6, sy + 0, 2, 1, 0x7aaa4a, 200);   /* moss */
            uint32_t cr = 0x3a3634;   /* cracks */
            px(cx + 1, sy + 4, cr); px(cx + 2, sy + 5, cr); px(cx + 2, sy + 6, cr); px(cx + 3, sy + 7, cr); px(cx - 4, sy + 8, cr); px(cx - 5, sy + 9, cr);
            if (gfxLevel >= 2) { ellipseA(cx + 5, sy + 10, 5, 3, 0, 60); }
        } else {                /* the hole left behind: a dark pit with a stone rim */
            ellipseA(cx, sy + 9, 9, 6, 0x5a544c, 255);
            ellipseA(cx, sy + 9, 7, 5, 0x1a1614, 255);
            ellipseA(cx, sy + 10, 5, 3, 0x050404, 255);
            px(cx - 2, sy + 7, 0x6a4a2a); px(cx - 2, sy + 9, 0x6a4a2a); px(cx + 2, sy + 7, 0x6a4a2a); px(cx + 2, sy + 9, 0x6a4a2a);   /* ladder top */
            rect(cx - 2, sy + 8, 5, 1, 0x7a5a32);
        }
        return -1;
    }
    if (o >= O_CWALL1 && o <= O_LAMPPOST) {
        static const int OI[11] = {I_CWALL1, I_CWALL2, I_CWALL3, I_CWALL4, I_CWALL5, I_CWALL6, I_ROOF, I_STAIRS, I_SIGN, I_BANNER, I_LAMPPOST};
        int it = OI[o - O_CWALL1], icx = (int)floorf(camx), icy = (int)floorf(camy), sx = tx * TS - icx, sy = ty * TS - icy;
        int sid = OB[o].spr;
        if (o == O_BANNER) { swayOff = sinf(gtime * 2 + tx) > 0.3f ? 1 : 0; swayRows = 10; }
        sprEx(sid, sx, sy + 16 - SPRH[sid], 1, 0, itemHead(it), itemHeadD(it), 0, 0);
        swayOff = swayRows = 0;
        if (o == O_SIGN) v10SignText(tx, ty, sx, sy);
        if (o == O_LAMPPOST && (isNight() || ty >= CAVE0)) { ellipseA(sx + 8, sy + 3, 5, 4, 0xffe080, 60); }
        return -1;
    }
    if (o == O_LEVER) return S.ohp[ty][tx] ? SPR_LEVER1 : SPR_LEVER0;
    if (o == O_SPIKETRAP) return spikeActive(tx, ty) ? SPR_SPIKETRAP : -1;
    return id;
}
static void v9ObjFx(int o, int sx, int sy, int tx, int ty) {
    switch (o) {
    case O_SPIKETRAP:
        if (!spikeActive(tx, ty)) { for (int k = 0; k < 4; k++) { int x = sx + 3 + (k & 1) * 8, y = sy + 4 + (k >> 1) * 7; rect(x, y, 2, 2, 0x1a1820); px(x, y, 0x5a5468); } }
        else if (((int)(gtime * 8)) & 1) px(sx + 7, sy + 3, 0xffffff);
        break;
    case O_AQUARIUM: {
        int v = (uint16_t)S.ohp[ty][tx];
        static const uint32_t FC[6] = {0, 0x8aa0b8, 0xf08a5a, 0xffc020, 0xe8d070, 0x60e8ff};
        for (int n = 0; n < 4; n++) {
            int code = (v >> (n * 3)) & 7; if (!code || code > 5) break;
            float t = gtime * (0.6f + n * 0.17f) + n * 1.7f + tx;
            int fx = sx + 4 + (int)((sinf(t) * 0.5f + 0.5f) * 7), fy = sy + 6 + n * 2 + (int)(sinf(t * 1.7f) * 1);
            int dir = cosf(t) > 0 ? 1 : -1;
            px(fx, fy, FC[code]); px(fx - dir, fy, FC[code]); px(fx - 2 * dir, fy, mixc(FC[code], 0, 60)); px(fx + dir, fy, 0x101010);
            if (code == 5) px(fx, fy - 1, 0xffffff);
        }
        if (((int)(gtime * 2 + tx)) % 3 == 0) px(sx + 5 + (int)(hash2(tx, ty, (int)(gtime * 2)) % 6), sy + 4 + (int)(fmodf(gtime * 6, 6)), 0xe0f8ff);
        break; }
    case O_STOVE: drawFlame(sx + 5, sy + 10, 6, 3, tx * 7 + ty); if (((int)(gtime * 3 + tx)) % 4 == 0) px(sx + 6 + (int)(hash2(tx, ty, (int)(gtime * 3)) % 4), sy + 1 - (int)(fmodf(gtime * 9, 4)), 0xd0d0d0); break;
    case O_GREENHOUSE: drawFlame(sx + 6, sy + 8, 4, 4, tx * 7 + ty); break;
    case O_METEOR: { float p = sinf(gtime * 3 + tx) * 0.5f + 0.5f; for (int k = 0; k < 5; k++) { uint32_t h = hash2(tx * 9 + k, ty, 77); px(sx + 3 + (int)(h % 10), sy + 6 + (int)((h >> 8) % 8), mixc(0x40c8e8, 0xffffff, (int)(p * 200))); } break; }
    case O_WRECK: rectA(sx, sy + 8, 16, 8, 0x2a6ab0, 110); if (((int)(gtime * 2 + tx)) % 5 == 0) px(sx + (int)(hash2(tx, ty, (int)gtime) % 14) + 1, sy + 7, 0xe0f0ff); break;
    case O_URN: break;
    }
}

/* ---------------- mobs ---------------- */
static void v9DrawBaby(Mob *m, int icx, int icy) {
    const MobInfo *I = &MI[m->type]; float sc = 0.6f * I->scale;
    int frame = ((int)m->anim) & 1, id = frame ? I->spr2 : I->spr;
    if (m->type == M_SHEEP && m->tame) id = frame ? SPR_SHEEPSHORN2 : SPR_SHEEPSHORN;
    int w = (int)(SPRW[id] * sc), h = (int)(SPRH[id] * sc);
    int sx = (int)(m->x * TS) - icx - w / 2, sy = (int)(m->y * TS) - icy - h + 2;
    ellipseA(sx + w / 2, sy + h - 2, 3, 1, 0, 80);
    sprF(id, sx, sy, sc, I->side ? m->face : 0, m->hurt > 0 ? 200 : 0, 0xffffff);
    v9MobTag(m, sx, sy, w);
}
static void v9MobTag(Mob *m, int sx, int sy, int w) {
    if (!(m->flags & MF_PET) || hypotf(m->x - S.px, m->y - S.py) > 8) return;
    const char *nm = PETN[(m->seed + (m->type == M_PARROT ? 8 : 0)) & 15];
    textC(nm, sx + w / 2, sy - 10, 1, 0xffd0e0);
}

/* ---------------- sun shadows / clouds / grass / water ---------------- */
static uint8_t SHM[SH * SW];
static float sunPhase(void) { return clampf((S.time + 0.03f) / 0.66f, 0, 1); }      /* 0 dawn .. 1 dusk */
static float dayStrength(void) { float t = S.time; if (t > 0.97f || t < 0.6f) return 1; if (t < 0.7f) return 1 - (t - 0.6f) / 0.1f; if (t > 0.92f) return (t - 0.92f) / 0.05f; return 0; }
static void shadowSprite(int id, int sx, int baseY, int s, int flip, float shX, float shY) {
    const uint8_t *d = SPRDATA + SPROFF[id]; int w = SPRW[id], h = SPRH[id];
    for (int j = 0; j < h * s; j++) {
        int hgt = h * s - 1 - j;
        int oy = baseY - 1 - hgt + (int)(hgt * (1 + shY));   /* flattened & pushed up */
        int ox = (int)(hgt * shX);
        if (oy < 0 || oy >= SH) continue;
        for (int i = 0; i < w * s; i++) {
            int si = i / s, sj = j / s; if (!d[sj * w + (flip ? w - 1 - si : si)]) continue;
            int x = sx + i + ox; if ((unsigned)x < SW) SHM[oy * SW + x] = 1;
        }
    }
}
static int castsShadow(int o) { return isTree(o) || isFruitTree(o) || isOreRock(o) || OB[o].wall || o == O_BUSH || o == O_BUSHE || o == O_CACTUS || o == O_BIGSHROOM || o == O_BAMBOO || o == O_PUMPKIN || (OB[o].solid && o != O_ICE) || o == O_TORCH || o == O_FENCE; }
static float cloudN(float x, float y) {
    int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    float a = (hash2(ix, iy, 911) & 255) / 255.f, b = (hash2(ix + 1, iy, 911) & 255) / 255.f, c = (hash2(ix, iy + 1, 911) & 255) / 255.f, e = (hash2(ix + 1, iy + 1, 911) & 255) / 255.f;
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + e) * fx * fy;
}
static void gfxAfterGround(int icx, int icy, int tx0, int ty0, int tx1, int ty1) {
    int surface = S.py < SURF;
    /* treasure X painted on the ground */
    if (S.hasTreasure && surface) {
        int sx = S.treasureX * TS - icx, sy = S.treasureY * TS - icy;
        if (sx > -16 && sy > -16 && sx < SW && sy < SH) for (int k = 2; k < 14; k++) { rect(sx + k, sy + k, 2, 2, 0xb01818); rect(sx + 15 - k, sy + k, 2, 2, 0xb01818); }
    }
    if (gfxLevel < 2) return;
    /* large-scale colour variation of the ground (kills the tiled look) */
    {
        int step = 4;
        for (int y = 0; y < SH; y += step) for (int x = 0; x < SW; x += step) {
            float n = cloudN((x + icx) / 96.f, (y + icy) / 96.f) * 0.6f + cloudN((x + icx) / 37.f + 50, (y + icy) / 37.f) * 0.4f;
            int d = (int)((n - 0.5f) * (gfxLevel >= 3 ? 26 : 22));
            if (!d) continue;
            for (int j = 0; j < step && y + j < SH; j++) for (int i = 0; i < step; i++) { uint32_t *p = &FB[(y + j) * SW + x + i]; *p = d > 0 ? mixc(*p, 0xfff8e0, d) : mixc(*p, 0x0a0c10, -d); }
        }
    }
    /* Ultra: ambient occlusion along walls and around rocks/trees bases */
    if (gfxLevel >= 3) for (int ty = ty0; ty <= ty1; ty++) for (int tx = tx0; tx <= tx1; tx++) {
        if (!inW(tx, ty)) continue; int o = S.obj[ty][tx];
        int sx = tx * TS - icx, sy = ty * TS - icy;
        if (o && (OB[o].wall || o == O_DWALL || isOreRock(o) || o == O_CAVEROCK)) {
            static const int AO[4] = {80, 55, 32, 14};
            for (int k = 0; k < 4; k++) {
                if (inW(tx, ty + 1) && !OB[S.obj[ty + 1][tx]].solid) for (int i = 0; i < 16; i++) { int x = sx + i, y = sy + 16 + k; if ((unsigned)x < SW && (unsigned)y < SH) FB[y * SW + x] = mixc(FB[y * SW + x], 0, AO[k]); }
                if (inW(tx - 1, ty) && !OB[S.obj[ty][tx - 1]].solid) for (int j = 0; j < 16; j++) { int x = sx - 1 - k, y = sy + j; if ((unsigned)x < SW && (unsigned)y < SH) FB[y * SW + x] = mixc(FB[y * SW + x], 0, AO[k] / 2); }
                if (inW(tx + 1, ty) && !OB[S.obj[ty][tx + 1]].solid) for (int j = 0; j < 16; j++) { int x = sx + 16 + k, y = sy + j; if ((unsigned)x < SW && (unsigned)y < SH) FB[y * SW + x] = mixc(FB[y * SW + x], 0, AO[k] / 2); }
            }
        }
    }
    /* Ultra: animated water - wave highlights, darker depth, moving shore foam */
    if (gfxLevel >= 3 && !iceNow) for (int ty = ty0; ty <= ty1; ty++) for (int tx = tx0; tx <= tx1; tx++) {
        if (!inW(tx, ty)) continue; int g = S.ground[ty][tx]; if (g != G_WATER && g != G_DEEP) continue;
        int sx = tx * TS - icx, sy = ty * TS - icy;
        for (int r = 0; r < 4; r++) {
            int wy = sy + r * 4 + 1; float ph = gtime * 1.6f + (tx * 16 + ty * 7 + r * 11) * 0.21f;
            int wx = sx + (int)((sinf(ph) * 0.5f + 0.5f) * 10), len = 3 + (int)((sinf(ph * 0.7f) * 0.5f + 0.5f) * 3);
            for (int i = 0; i < len; i++) { int x = wx + i, y = wy + (int)(sinf((x + icx) * 0.4f + gtime * 2) * 0.8f); if ((unsigned)x < SW && (unsigned)y < SH) FB[y * SW + x] = mixc(FB[y * SW + x], 0xd8f0ff, g == G_DEEP ? 55 : 80); }
        }
        static const int NX[4] = {0, 0, -1, 1}, NY[4] = {-1, 1, 0, 0};
        for (int k = 0; k < 4; k++) {
            int nx = tx + NX[k], ny = ty + NY[k]; if (!inW(nx, ny)) continue; int ng = S.ground[ny][nx]; if (ng == G_WATER || ng == G_DEEP) continue;
            int foam = 2 + (int)((sinf(gtime * 1.8f + (tx + ty) * 0.9f) * 0.5f + 0.5f) * 2);
            for (int a = 0; a < 16; a++) for (int b = 0; b < foam; b++) {
                int x = k == 2 ? sx + b : k == 3 ? sx + 15 - b : sx + a, y = k == 0 ? sy + b : k == 1 ? sy + 15 - b : sy + a;
                if ((hash2(x + icx, y + icy, (int)(gtime * 3)) & 3) == 0) continue;
                if ((unsigned)x < SW && (unsigned)y < SH) FB[y * SW + x] = mixc(FB[y * SW + x], 0xf4fbff, 150 - b * 40);
            }
        }
    }
    /* water sparkles + shore depth */
    if (surface && dayStrength() > 0.2f && !iceNow) {
        for (int ty = ty0; ty <= ty1; ty++) for (int tx = tx0; tx <= tx1; tx++) {
            if (!inW(tx, ty)) continue; int g = S.ground[ty][tx]; if (g != G_WATER && g != G_DEEP) continue;
            int sx = tx * TS - icx, sy = ty * TS - icy;
            for (int k = 0; k < 2; k++) {
                uint32_t h = hash2(tx * 3 + k, ty, 4242); float ph = sinf(gtime * (1.5f + (h & 7) * 0.2f) + (h >> 8));
                if (ph > 0.85f) { int x = sx + (int)(h % 14) + 1, y = sy + (int)((h >> 4) % 14) + 1; px(x, y, 0xffffff); if (ph > 0.95f) { px(x - 1, y, 0xd8f0ff); px(x + 1, y, 0xd8f0ff); } }
            }
        }
    }
    /* Ultra: animated grass blades */
    if (gfxLevel >= 3 && surface) {
        float wind = sinf(gtime * 1.7f) * 0.6f + (S.rain ? 0.6f : 0);
        int snowS = seasonOf(S.day) == 3;
        for (int ty = ty0; ty <= ty1; ty++) for (int tx = tx0; tx <= tx1; tx++) {
            if (!inW(tx, ty) || S.obj[ty][tx]) continue; int g = S.ground[ty][tx];
            if (g != G_GRASS && g != G_FOREST && g != G_SAVANNA && g != G_JUNGLE && g != G_SWAMP) continue;
            int sx = tx * TS - icx, sy = ty * TS - icy;
            for (int k = 0; k < 4; k++) {
                uint32_t h = hash2(tx * 5 + k, ty * 3, 31337);
                int bx = sx + (int)(h % 15), by = sy + 4 + (int)((h >> 5) % 12), hgt = 2 + (int)((h >> 10) & 1) + (g == G_SAVANNA || g == G_JUNGLE);
                uint32_t base = TEX[g][0][((by - sy) & 15) * 16 + ((bx - sx) & 15)];
                uint32_t c = snowS ? 0xe8f0f8 : mixc(base, (h >> 12) & 1 ? 0xb8f080 : 0x1a3a10, 60);
                float sway = sinf(gtime * 2.3f + (tx + ty) * 0.4f + k) * 0.5f + wind;
                for (int y = 0; y < hgt; y++) px(bx + (int)(sway * y / hgt + 0.5f), by - y, y == hgt - 1 ? mixc(c, 0xffffff, 40) : c);
            }
        }
    }
    /* sun shadows + cloud shadows (surface, daytime) */
    float ds = dayStrength();
    if (!surface || ds < 0.05f) return;
    float a = sunPhase() * 2 - 1, shX = 0.45f + a * 0.55f, shY = 0.26f + 0.14f * fabsf(a);   /* shadow falls down-right, longer at dawn/dusk */
    memset(SHM, 0, sizeof SHM);
    for (int ty = ty0; ty <= ty1 + 2; ty++) for (int tx = tx0 - 2; tx <= tx1 + 2; tx++) {
        if (!inW(tx, ty)) continue; int o = S.obj[ty][tx]; if (!o || !castsShadow(o)) continue;
        int id = OB[o].spr;
        if (isFruitTree(o)) { if (S.ohp[ty][tx] < 0) continue; id = o == O_APPLETREE ? SPR_APPLETREE : o == O_CHERRYTREE ? SPR_CHERRYTREE : SPR_GRAPEVINE; }
        if (isCrop(o)) continue;
        shadowSprite(id, tx * TS - icx, ty * TS - icy + 16, 1, hash2(tx, ty, 2) & 1, shX, shY);
    }
    for (int i = 0; i < MAXMOB; i++) {
        Mob *m = &S.mob[i]; if (!m->type || m->type == M_BAT || m->type == M_DRAGON || (m->flags & MF_BABY)) continue;
        if (fabsf(m->x - S.px) > 24 || fabsf(m->y - S.py) > 14) continue;
        int s = MI[m->type].scale, id = MI[m->type].spr, w = SPRW[id] * s;
        shadowSprite(id, (int)(m->x * TS) - icx - w / 2, (int)(m->y * TS) - icy + 3 * s, s, MI[m->type].side ? m->face : 0, shX, shY);
    }
    if (!hideP()) shadowSprite(SPR_P_DOWN, (int)(S.px * TS) - icx - 8, (int)(S.py * TS) - icy + 3, 1, 0, shX, shY);
    int sa = (int)(95 * ds * (S.rain ? 0.4f : 1));
    float cdx = gtime * 0.9f, cdy = gtime * 0.35f;
    int clouds = !S.rain && optClouds;
    for (int y = 0; y < SH; y += 2) for (int x = 0; x < SW; x += 2) {
        int dark = 0;
        if (clouds) { float n = cloudN((x + icx) / 180.f + cdx * 0.05f, (y + icy) / 150.f + cdy * 0.05f); if (n > 0.62f) dark = (int)((n - 0.62f) * 110 * ds); if (dark > 24) dark = 24; }
        for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) {
            int idx = (y + j) * SW + x + i; if (y + j >= SH) continue;
            int d = dark + (SHM[idx] ? sa : 0); if (!d) continue;
            uint32_t c = FB[idx]; int k = 256 - d;
            FB[idx] = ((((c >> 16) & 255) * k >> 8) << 16) | ((((c >> 8) & 255) * k >> 8) << 8) | ((c & 255) * (k + 6 > 256 ? 256 : k + 6) >> 8);
        }
    }
}

/* ---------------- Ultra atmosphere: falling leaves, dust in sunlight, morning fog, light shafts ---------------- */
static void ultraAtmosphere(int icx, int icy) {
    if (gfxLevel < 3 || S.py >= SURF) return;
    float ds = dayStrength(); int ssn = seasonOf(S.day);
    int tx0 = icx / TS - 1, ty0 = icy / TS - 2, tx1 = (icx + SW) / TS + 1, ty1 = (icy + SH) / TS + 1;
    static const uint32_t LEAF[4][2] = {{0x7ad060, 0xf0a0c0}, {0x4aa040, 0x6ac050}, {0xe08a30, 0xc84a20}, {0xf0f4ff, 0xd8e4f0}};
    if (optPollen) for (int ty = ty0; ty <= ty1; ty++) for (int tx = tx0; tx <= tx1; tx++) {
        if (!inW(tx, ty)) continue; int o = S.obj[ty][tx]; if (!(isTree(o) || isFruitTree(o))) continue;
        uint32_t h = hash2(tx, ty, 515); if (h % 3) continue;
        float t = fmodf(gtime * (0.12f + (h & 7) * 0.01f) + (h >> 8 & 255) / 255.f, 1.f);
        int x = tx * TS - icx + 3 + (int)(h % 10) + (int)(sinf(gtime * 2 + h) * 4 * t), y = ty * TS - icy - 6 + (int)(t * 26);
        uint32_t c = LEAF[ssn][(h >> 4) & 1]; int a = t > 0.8f ? (int)((1 - t) * 5 * 255) : 255;
        if ((unsigned)x < SW - 1 && (unsigned)y < SH) { FB[y * SW + x] = mixc(FB[y * SW + x], c, a); FB[y * SW + x + 1] = mixc(FB[y * SW + x + 1], mixc(c, 0, 60), a); }
    }
    if (optPollen && ds > 0.3f && !S.rain) for (int k = 0; k < 70; k++) {   /* dust / pollen floating in the light */
        uint32_t h = hash2(k, 77, 9); float t = gtime * (0.05f + (h & 15) * 0.004f);
        /* 5.9.4: in the big world the camera offset made these negative - they wrote outside the screen buffer and crashed the game */
        int x = (int)(fmodf((h % SW) + t * 60 + sinf(t * 7 + k) * 8 - fmodf(icx * 0.15f, SW), SW)), y = (int)(fmodf(((h >> 10) % SH) - t * 25 - fmodf(icy * 0.15f, SH), SH));
        if (x < 0) x += SW; if (y < 0) y += SH; if ((unsigned)x >= SW || (unsigned)y >= SH) continue;
        int a = (int)((sinf(gtime * 1.5f + k) * 0.5f + 0.5f) * 140 * ds);
        FB[y * SW + x] = mixc(FB[y * SW + x], 0xfff8d0, a);
    }
    float tm = S.time;   /* morning mist */
    float fog = tm > 0.93f ? (tm - 0.93f) / 0.07f : tm < 0.12f ? 1 - tm / 0.12f : 0;
    if (S.rain) fog = fmaxf(fog, 0.35f);
    if (optFog && fog > 0.02f) for (int y = 0; y < SH; y += 2) for (int x = 0; x < SW; x += 2) {
        float n = cloudN((x + icx) / 70.f + gtime * 0.05f, (y + icy) / 50.f); int a = (int)((n - 0.35f) * 200 * fog); if (a <= 0) continue; if (a > 110) a = 110;
        for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) { uint32_t *p = &FB[(y + j) * SW + x + i]; *p = mixc(*p, 0xdde6ee, a); }
    }
    float glow = (tm > 0.56f && tm < 0.7f) ? 1 - fabsf(tm - 0.63f) / 0.07f : 0;   /* golden-hour light shafts */
    if (glow > 0.05f && !S.rain) for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) {
        float b = sinf((x + y * 0.6f + icx * 0.3f) * 0.035f + gtime * 0.2f) * sinf((x * 0.5f - y + icx * 0.1f) * 0.013f);
        if (b < 0.55f) continue; int a = (int)((b - 0.55f) * 80 * glow);
        uint32_t c = FB[y * SW + x]; int r = ((c >> 16) & 255) + a, g = ((c >> 8) & 255) + a * 3 / 4, bl = (c & 255) + a / 4;
        FB[y * SW + x] = (uint32_t)((r > 255 ? 255 : r) << 16 | (g > 255 ? 255 : g) << 8 | (bl > 255 ? 255 : bl));
    }
}
/* ---------------- tornado & meteor ---------------- */
static void gfxAfterWorld(int icx, int icy) {
    ultraAtmosphere(icx, icy);
    { static float lastG; float dt = gtime - lastG; lastG = gtime; if (dt < 0 || dt > 0.1f) dt = 0.016f; drawRings(icx, icy, dt); }
    v10DrawFx(icx, icy);
    if (S.tornT > 0 && S.py < SURF) {
        int cx = (int)(S.tornX * TS) - icx, cy = (int)(S.tornY * TS) - icy;
        if (cx > -80 && cx < SW + 80 && cy > -40 && cy < SH + 120) {
            ellipseA(cx, cy, 26, 9, 0x3a3020, 120);
            for (int k = 0; k < 40; k++) {
                float t = k / 40.f; int y = cy - (int)(t * 115); int r = 3 + (int)(t * t * 30);
                int wob = (int)(sinf(gtime * 4 + k * 0.35f) * (2 + t * 8));
                uint32_t c = mixc(0x4a4650, 0x9a96a0, (int)(t * 160));
                ellipseA(cx + wob, y, r, 2 + r / 5, c, 150 + (int)(t * 60));
                int sx = (int)(sinf(gtime * 9 - k * 0.6f) * r);   /* rotating streaks */
                rect(cx + wob + sx - 1, y - 1, 3, 2, mixc(c, 0xffffff, 60));
            }
            for (int k = 0; k < 40; k++) {
                float a = gtime * 7 + k * 0.7f, t = (k % 13) / 13.f; int r = 8 + (int)(t * 28);
                rect(cx + (int)(cosf(a) * r), cy - (int)(t * 100) + (int)(sinf(a) * r * 0.25f), 2, 2, k % 3 ? 0x5a4a30 : 0x3a7a2a);
            }
        }
    }
    if (meteorFxT > 0 && S.py < SURF) {
        float f = 1 - meteorFxT / 6; if (f < 0) f = 0;
        int tx = (int)(meteorX * TS) - icx, ty = (int)(meteorY * TS) - icy;
        int r = 4 + (int)(f * 22); ellipseA(tx, ty, r, r / 2, 0, 40 + (int)(f * 90));
        float e = f * (2 - f) * 0.3f + f * 0.7f;
        int mx = tx + (int)((1 - e) * 90), my = ty - (int)((1 - e) * 200);
        for (int k = 14; k > 0; k--) { int x = mx + k * 4, y = my - k * 9; ellipseA(x, y, 2 + k / 3, 2 + k / 3, k > 8 ? 0x803010 : 0xff8020, 160 - k * 10); }
        ellipseA(mx, my, 7, 7, 0xffd060, 220); ellipseA(mx, my, 4, 4, 0xffffff, 255);
    }
}

/* ---------------- lighting ---------------- */
typedef struct { float x, y, r, cr, cg, cb; } LV9;
static int gatherLights(LV9 *ls, int max, int cave) {
    int n = 0, icx = (int)camx, icy = (int)camy;
    int hi = selSlot()->item; int hot = hi == I_TORCH || hi == I_LANTERN;
    float pr = hi == I_LANTERN ? 8.0f : hi == I_TORCH ? 6.0f : cave ? 1.6f : 2.4f;
    if (!hideP()) {
        if (hi == I_STARSWORD) ls[n++] = (LV9){S.px * TS - icx, (S.py - 0.3f) * TS - icy, 4.5f * TS, 0.45f, 0.85f, 1.0f};
        else ls[n++] = (LV9){S.px * TS - icx, (S.py - 0.3f) * TS - icy, pr * TS, hot ? 1.0f : 0.55f, hot ? 0.88f : 0.58f, hot ? 0.65f : 0.7f};
    }
    if (netMode != NM_NONE) for (int p = 0; p < MAXP && n < max - 10; p++) if (p != myId && NP[p].active && NP[p].hp > 0 && layerOf(NP[p].y) == layerOf(S.py)) {
        int h2 = NP[p].held == I_TORCH || NP[p].held == I_LANTERN;
        ls[n++] = (LV9){NP[p].x * TS - icx, (NP[p].y - 0.3f) * TS - icy, (h2 ? (NP[p].held == I_LANTERN ? 8.0f : 6.0f) : 1.8f) * TS, 1.0f, 0.88f, 0.65f};
    }
    int tx0 = icx / TS - 8, ty0 = icy / TS - 8, tx1 = (icx + SW) / TS + 8, ty1 = (icy + SH) / TS + 8;
    for (int ty = ty0; ty <= ty1; ty++) for (int tx = tx0; tx <= tx1; tx++) if (inW(tx, ty) && n < max - 10) {
        int o = S.obj[ty][tx];
        if (S.ground[ty][tx] == G_LAVA && ((tx + ty) & 1) == 0) { float fl = 1 + sinf(gtime * 3 + tx * 0.7f) * 0.06f; ls[n++] = (LV9){(tx + 0.5f) * TS - icx, (ty + 0.5f) * TS - icy, 3.2f * TS * fl, 1.0f, 0.5f, 0.2f}; continue; }
        if (OB[o].light > 0) {
            float fl = 1 + sinf(gtime * 9 + tx) * 0.04f + (gfxLevel >= 2 ? sinf(gtime * 23 + ty * 3) * 0.02f : 0);
            float cr = 1.0f, cg = 0.82f, cb = 0.55f;
            if (o == O_ALTAR || o == O_BIGSHROOM) { cr = 0.75f; cg = 0.5f; cb = 1.0f; fl = 1; }
            else if (o == O_SHROOMG) { cr = 0.45f; cg = 0.85f; cb = 1.0f; fl = 1; }
            else if (o == O_CAULDRON) { cr = 0.5f; cg = 1.0f; cb = 0.5f; }
            else if (o == O_LAMP) { cr = 1.0f; cg = 0.95f; cb = 0.75f; fl = 1; }
            else if (o == O_CANDLE) { cr = 1.0f; cg = 0.8f; cb = 0.5f; }
            else if (o == O_AMETHYST || o == O_ENCHANT) { cr = 0.8f; cg = 0.5f; cb = 1.0f; fl = 1; }
            else if (o == O_CAVEUP) { cr = 1.0f; cg = 1.0f; cb = 0.9f; fl = 1; }
            else if (o == O_METEOR) { cr = 0.45f; cg = 0.85f; cb = 1.0f; fl = 1 + sinf(gtime * 3) * 0.08f; }
            ls[n++] = (LV9){(tx + 0.5f) * TS - icx, (ty + 0.5f) * TS - icy, OB[o].light * TS * fl, cr, cg, cb};
        }
    }
    for (int a = 0; a < 96 && n < max; a++) if (arrows[a].t > 0 && (arrows[a].kind == PJ_FIRE || arrows[a].kind == PJ_FIREARROW)) ls[n++] = (LV9){arrows[a].x * TS - icx, arrows[a].y * TS - icy, 2.6f * TS, 1.0f, 0.55f, 0.2f};
    for (int i = 0; i < MAXMOB && n < max; i++) if (S.mob[i].type == M_DRAGON) ls[n++] = (LV9){S.mob[i].x * TS - icx, (S.mob[i].y - 2) * TS - icy, 4 * TS, 1.0f, 0.6f, 0.3f};
    if (meteorFxT > 0 && n < max) { float f = 1 - meteorFxT / 6, e = f * (2 - f) * 0.3f + f * 0.7f; ls[n++] = (LV9){meteorX * TS - icx + (1 - e) * 90, meteorY * TS - icy - (1 - e) * 200, 7 * TS, 1.0f, 0.7f, 0.35f}; }
    return n;
}
static uint16_t LQR[(SH / 2 + 1) * (SW / 2 + 1)], LQG[(SH / 2 + 1) * (SW / 2 + 1)], LQB[(SH / 2 + 1) * (SW / 2 + 1)];
static void applyLightingV9(void) {
    float ar, ag, ab; ambient(&ar, &ag, &ab);
    int cave = S.py >= CAVE0;
    if (cave) { ar = 0.07f; ag = 0.065f; ab = 0.09f; }
    if (sleepFade > 0) { float f = sleepFade > 0.8f ? (1.6f - sleepFade) / 0.8f : sleepFade / 0.8f; f = 1 - clampf(f, 0, 1); ar *= f; ag *= f; ab *= f; }
    if (S.eff[EF_NIGHT] > 0 || S.acc.item == I_ACC_OWL) { float nv = cave ? 0.45f : 0.62f; if (ar < nv) ar = nv; if (ag < nv + 0.08f) ag = nv + 0.08f; if (ab < nv) ab = nv; }
    if (ar > 0.995f && ag > 0.995f && ab > 0.995f) return;
    static LV9 ls[200]; int n = gatherLights(ls, 200, cave);
    int q = gfxLevel == 0 ? 4 : 2, GW = SW / q + 1, GH = SH / q + 1;
    int hq = gfxLevel >= 2;
    for (int j = 0; j < GH; j++) for (int i = 0; i < GW; i++) {
        float x = i * q, y = j * q, r = ar, g = ag, b = ab, sr = 0, sg = 0, sb = 0;
        for (int k = 0; k < n; k++) {
            float dx = x - ls[k].x, dy = y - ls[k].y, d2 = dx * dx + dy * dy, rr = ls[k].r;
            if (d2 >= rr * rr) continue;
            float v = 1 - sqrtf(d2) / rr;
            if (hq) { v = v * v * (3 - 2 * v) * 1.25f; sr += v * ls[k].cr; sg += v * ls[k].cg; sb += v * ls[k].cb; }
            else { v *= 1.7f; if (v > 1) v = 1; float vr = v * ls[k].cr, vg = v * ls[k].cg, vb = v * ls[k].cb; if (vr > r) r = vr; if (vg > g) g = vg; if (vb > b) b = vb; }
        }
        if (hq) { if (sr > 1.2f) sr = 1.2f; if (sg > 1.2f) sg = 1.2f; if (sb > 1.2f) sb = 1.2f; r += sr * fmaxf(0, 1.08f - r); g += sg * fmaxf(0, 1.06f - g); b += sb * fmaxf(0, 1.04f - b); }
        int idx = j * GW + i; LQR[idx] = (uint16_t)(r * 256); LQG[idx] = (uint16_t)(g * 256); LQB[idx] = (uint16_t)(b * 256);
    }
    if (!hq) {
        for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) {
            int idx = (y / q) * GW + x / q; uint32_t c = FB[y * SW + x];
            int r = (((c >> 16) & 255) * LQR[idx]) >> 8, g = (((c >> 8) & 255) * LQG[idx]) >> 8, bl = ((c & 255) * LQB[idx]) >> 8;
            if (r > 255) r = 255; if (g > 255) g = 255; if (bl > 255) bl = 255;
            FB[y * SW + x] = (uint32_t)(r << 16 | g << 8 | bl);
        }
        return;
    }
    for (int y = 0; y < SH; y++) {
        int j = y >> 1, fy = (y & 1) ? 128 : 0;   /* half-res grid, bilinear */
        for (int x = 0; x < SW; x++) {
            int i = x >> 1, fx = (x & 1) ? 128 : 0, i00 = j * GW + i, i10 = i00 + 1, i01 = i00 + GW, i11 = i01 + 1;
            int wr0 = LQR[i00] + ((LQR[i10] - LQR[i00]) * fx >> 8), wr1 = LQR[i01] + ((LQR[i11] - LQR[i01]) * fx >> 8);
            int wg0 = LQG[i00] + ((LQG[i10] - LQG[i00]) * fx >> 8), wg1 = LQG[i01] + ((LQG[i11] - LQG[i01]) * fx >> 8);
            int wb0 = LQB[i00] + ((LQB[i10] - LQB[i00]) * fx >> 8), wb1 = LQB[i01] + ((LQB[i11] - LQB[i01]) * fx >> 8);
            int lr = wr0 + ((wr1 - wr0) * fy >> 8), lg = wg0 + ((wg1 - wg0) * fy >> 8), lb = wb0 + ((wb1 - wb0) * fy >> 8);
            uint32_t c = FB[y * SW + x];
            int r = (((c >> 16) & 255) * lr) >> 8, g = (((c >> 8) & 255) * lg) >> 8, bl = ((c & 255) * lb) >> 8;
            if (r > 255) r = 255; if (g > 255) g = 255; if (bl > 255) bl = 255;
            FB[y * SW + x] = (uint32_t)(r << 16 | g << 8 | bl);
        }
    }
}

/* ---------------- post: grading, bloom, vignette ---------------- */
static uint8_t VIG[SH * SW]; static int vigReady;
static void colorGrade(void) {
    float t = S.time; int cave = S.py >= CAVE0;
    float warm = 0, cool = 0;
    if (!cave) { if (t > 0.56f && t < 0.72f) warm = 1 - fabsf(t - 0.64f) / 0.08f; if (t > 0.9f) warm = 1 - fabsf(t - 0.955f) / 0.05f; if (t > 0.68f && t < 0.96f) cool = clampf(fminf(t - 0.68f, 0.96f - t) / 0.04f, 0, 1); }
    warm = clampf(warm, 0, 1); if (cave) cool = 0.4f;
    uint8_t LR8[256], LG8[256], LB8[256];
    for (int v = 0; v < 256; v++) {
        float x = v / 255.f, s = x + (x * x * (3 - 2 * x) - x) * 0.18f; s = s + (sqrtf(x) - x) * 0.10f;   /* gentle S-curve + midtone lift */
        float r = s * (1 + 0.10f * warm) + 0.02f * warm, g = s * (1 + 0.02f * warm), b = s * (1 - 0.10f * warm);
        b += cool * 0.05f * (1 - x); r -= cool * 0.02f * (1 - x);
        LR8[v] = (uint8_t)(clampf(r, 0, 1) * 255); LG8[v] = (uint8_t)(clampf(g, 0, 1) * 255); LB8[v] = (uint8_t)(clampf(b, 0, 1) * 255);
    }
    int sat = cave ? 235 : 300;   /* 256 = unchanged */
    for (int i = 0; i < SW * SH; i++) {
        uint32_t c = FB[i]; int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255, l = (r * 77 + g * 151 + b * 28) >> 8;
        r = l + ((r - l) * sat >> 8); g = l + ((g - l) * sat >> 8); b = l + ((b - l) * sat >> 8);
        r = r < 0 ? 0 : r > 255 ? 255 : r; g = g < 0 ? 0 : g > 255 ? 255 : g; b = b < 0 ? 0 : b > 255 ? 255 : b;
        FB[i] = (uint32_t)LR8[r] << 16 | (uint32_t)LG8[g] << 8 | LB8[b];
    }
}
static void vignette(void) {
    if (!vigReady) { vigReady = 1; for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) { float dx = (x - SW / 2) / (float)(SW / 2), dy = (y - SH / 2) / (float)(SH / 2), d = dx * dx * 0.8f + dy * dy; float v = 1 - clampf((d - 0.45f) * 0.22f, 0, 0.2f); VIG[y * SW + x] = (uint8_t)(v * 255); } }
    for (int i = 0; i < SW * SH; i++) { uint32_t c = FB[i]; int k = VIG[i]; if (k >= 254) continue; FB[i] = ((((c >> 16) & 255) * k >> 8) << 16) | ((((c >> 8) & 255) * k >> 8) << 8) | ((c & 255) * k >> 8); }
}
#define BW (SW / 4)
#define BH (SH / 4)
/* 6.4.2: Ultra colour grading - a little warmer and richer, softer contrast, gentle vignette */
static void ultraGrade(void) {
    static uint8_t lr[256], lg[256], lb[256]; static uint16_t vig[SH / 4 + 1][SW / 4 + 1]; static int init = 0;
    if (!init) {
        init = 1;
        for (int v = 0; v < 256; v++) {
            float x = v / 255.f; x = 0.04f + x * 0.94f; x = x + 0.06f * sinf(x * 3.14159f) * (x < 0.5f ? 1 : 0.6f);
            if (x > 0.78f) x = 0.78f + (x - 0.78f) * 0.72f;   /* keep snow and sky from burning out */
            float r = x * 1.03f + 0.01f, g = x + 0.004f, b = x * 0.96f + 0.02f;
            lr[v] = (uint8_t)(clampf(r, 0, 1) * 255); lg[v] = (uint8_t)(clampf(g, 0, 1) * 255); lb[v] = (uint8_t)(clampf(b, 0, 1) * 255);
        }
        for (int j = 0; j <= SH / 4; j++) for (int i = 0; i <= SW / 4; i++) { float dx = (i * 4 - SW / 2) / (float)(SW / 2), dy = (j * 4 - SH / 2) / (float)(SH / 2); float d = dx * dx * 0.7f + dy * dy; vig[j][i] = (uint16_t)(256 - clampf((d - 0.45f) * 70, 0, 48)); }
    }
    for (int y = 0; y < SH; y++) { const uint16_t *vr = vig[y >> 2]; uint32_t *row = FB + y * SW;
        for (int x = 0; x < SW; x++) {
            uint32_t c = row[x]; int r = lr[(c >> 16) & 255], g = lg[(c >> 8) & 255], b = lb[c & 255];
            int l = (r * 77 + g * 150 + b * 29) >> 8;
            r = l + ((r - l) * 287 >> 8); g = l + ((g - l) * 287 >> 8); b = l + ((b - l) * 287 >> 8);
            int v = vr[x >> 2]; r = r * v >> 8; g = g * v >> 8; b = b * v >> 8;
            row[x] = (uint32_t)((r < 0 ? 0 : r > 255 ? 255 : r) << 16 | (g < 0 ? 0 : g > 255 ? 255 : g) << 8 | (b < 0 ? 0 : b > 255 ? 255 : b));
        } }
}
static void bloom(void) {
    static uint16_t br[BW * BH], bg[BW * BH], bb[BW * BH], tr[BW * BH], tg[BW * BH], tb[BW * BH];
    int any = 0;
    for (int j = 0; j < BH; j++) for (int i = 0; i < BW; i++) {
        int r = 0, g = 0, b = 0;
        for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) { uint32_t c = FB[(j * 4 + y) * SW + i * 4 + x]; int cr = (c >> 16) & 255, cg = (c >> 8) & 255, cb = c & 255, l = (cr * 77 + cg * 151 + cb * 28) >> 8;
            if (l > 195) { int k = l - 195; r += cr * k >> 6; g += cg * k >> 6; b += cb * k >> 6; } }
        br[j * BW + i] = (uint16_t)(r >> 4); bg[j * BW + i] = (uint16_t)(g >> 4); bb[j * BW + i] = (uint16_t)(b >> 4); any |= r | g | b;
    }
    if (!any) return;
    for (int pass = 0; pass < 2; pass++) {
        for (int j = 0; j < BH; j++) for (int i = 0; i < BW; i++) { int r = 0, g = 0, b = 0, n = 0; for (int k = -3; k <= 3; k++) { int x = i + k; if (x < 0 || x >= BW) continue; r += br[j * BW + x]; g += bg[j * BW + x]; b += bb[j * BW + x]; n++; } tr[j * BW + i] = (uint16_t)(r / n); tg[j * BW + i] = (uint16_t)(g / n); tb[j * BW + i] = (uint16_t)(b / n); }
        for (int j = 0; j < BH; j++) for (int i = 0; i < BW; i++) { int r = 0, g = 0, b = 0, n = 0; for (int k = -3; k <= 3; k++) { int y = j + k; if (y < 0 || y >= BH) continue; r += tr[y * BW + i]; g += tg[y * BW + i]; b += tb[y * BW + i]; n++; } br[j * BW + i] = (uint16_t)(r / n); bg[j * BW + i] = (uint16_t)(g / n); bb[j * BW + i] = (uint16_t)(b / n); }
    }
    for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) {
        int i = x >> 2, j = y >> 2; if (i >= BW - 1) i = BW - 2; if (j >= BH - 1) j = BH - 2;
        int fx = (x & 3) * 64, fy = (y & 3) * 64, i00 = j * BW + i;
        #define BL(A) ((A[i00] * (256 - fx) + A[i00 + 1] * fx) * (256 - fy) + (A[i00 + BW] * (256 - fx) + A[i00 + BW + 1] * fx) * fy) >> 16
        int r = BL(br), g = BL(bg), b = BL(bb);
        #undef BL
        if (!(r | g | b)) continue;
        uint32_t c = FB[y * SW + x]; int cr = ((c >> 16) & 255) + r / 2, cg = ((c >> 8) & 255) + g / 2, cb = (c & 255) + b / 2;
        FB[y * SW + x] = (uint32_t)((cr > 255 ? 255 : cr) << 16 | (cg > 255 ? 255 : cg) << 8 | (cb > 255 ? 255 : cb));
    }
}

/* ---------------- public wrappers used by the UI ---------------- */
static void drawWorld(void) { drawWorldBase(); if (mode != MODE_TITLE && mode < MODE_MP) drawDrops(); }
static void applyLighting(void) {
    if (gfxLevel == 1) applyLightingBase(); else applyLightingV9();
    if (gfxLevel >= 2) colorGrade();
    if (gfxLevel >= 3) { bloom(); ultraGrade(); }
    if (gfxLevel >= 2) vignette();
    if (mode != MODE_TITLE && mode < MODE_MP) fxDraw();
}
static void drawWeather(void) {
    int sk = v9StormKind();
    if (sk == 1) {   /* sandstorm */
        rectA(0, 0, SW, SH, 0xd8a050, 95);
        int n = gfxLevel == 0 ? 120 : 320;
        for (int i = 0; i < n; i++) { uint32_t h = hash2(i, 1, 777); float sp = 300 + (h % 200); int x = (int)(((h % (SW + 100)) + gtime * sp)) % (SW + 100) - 50, y = (int)((h >> 9) % SH + sinf(gtime * 2 + i) * 6);
            int len = 3 + (int)(h >> 20) % 6; for (int k = 0; k < len; k++) px(x - k, y + k / 4, mixc(0xf0c880, 0xa07030, (int)((h >> 4) & 127))); }
        if (gfxLevel >= 2) for (int y = 0; y < SH; y += 4) { int off = (int)(gtime * 120 + y * 3) % SW; rectA(off - 60, y, 120, 2, 0xe8c080, 30); }
        return;
    }
    if (sk == 2) {   /* blizzard */
        rectA(0, 0, SW, SH, 0xe0ecf8, 85);
        int n = gfxLevel == 0 ? 150 : 380;
        for (int i = 0; i < n; i++) { uint32_t h = hash2(i, 2, 999); float sp = 120 + (h % 120); int x = (int)(((h % (SW + 100)) + gtime * sp * 1.6f)) % (SW + 100) - 50, y = (int)(((h >> 9) % SH) + gtime * sp) % SH;
            px(x, y, 0xffffff); if (h & 1) px(x + 1, y, 0xf0f8ff); if ((h & 6) == 6) { px(x, y + 1, 0xe8f0ff); px(x + 1, y + 1, 0xffffff); } }
        return;
    }
    drawWeatherBase();
    if (gfxLevel >= 2 && S.rain && S.py < SURF && !(biomeAtPlayer() == G_SNOW || seasonOf(S.day) == 3)) {
        int slot = (int)(gtime * 12);
        for (int i = 0; i < 40; i++) { uint32_t h = hash2(i, slot, 4321); int x = (int)(h % SW), y = (int)((h >> 10) % SH); float ph = fmodf(gtime * 12, 1);
            int r = 1 + (int)(ph * 3); for (int k = -r; k <= r; k++) { px(x + k, y - (r - abs(k)) / 2, mixc(FB[y * SW + (x + k >= 0 && x + k < SW ? x + k : x)], 0xc8d8f0, 140)); } }
    }
}
static int rareItem(int it) {
    return it == I_DIAMOND || it == I_RUBY || it == I_EMERALD || it == I_AMETHYST || it == I_STARMETAL || it == I_STARSWORD || it == I_LEGENDFISH || it == I_GOLDFISH ||
           it == I_KINGSWORD || it == I_DRAGONSWORD || it == I_DRAGONSCALE || it == I_DRAGONEGG || it == I_GOLD || it == I_ROD3 || it == I_TREASUREMAP ||
           (IT[it].tier >= 4 && (IT[it].tool == T_SWORD || IT[it].tool == T_PICK || IT[it].tool == T_ARMOR)) || IT[it].tool == T_ACC;
}

/* ================= hi-res bosses, shockwave rings, nicer boss projectiles ================= */
#include "boss_hd.h"
typedef struct { float x, y, t, life, r; uint32_t c; } Ring;
static Ring rings[24];
static void addRing(float x, float y, float r, float life, uint32_t c) {
    for (int i = 0; i < 24; i++) if (rings[i].t <= 0) { rings[i] = (Ring){x, y, life, life, r, c}; return; }
}
static void drawRings(int icx, int icy, float dt) {
    for (int i = 0; i < 24; i++) {
        Ring *g = &rings[i]; if (g->t <= 0) continue; g->t -= dt;
        float f = 1 - g->t / g->life; int R = (int)(g->r * TS * (0.2f + 0.8f * f)), cx = (int)(g->x * TS) - icx, cy = (int)(g->y * TS) - icy;
        int a = (int)(220 * (1 - f));
        for (int k = 0; k < 96; k++) { float an = k * 0.06545f; for (int w = 0; w < 3; w++) { int x = cx + (int)(cosf(an) * (R - w)), y = cy + (int)(sinf(an) * (R - w) * 0.6f); if ((unsigned)x < SW && (unsigned)y < SH) FB[y * SW + x] = mixc(FB[y * SW + x], w == 0 ? 0xffffff : g->c, a - w * 50 > 0 ? a - w * 50 : 0); } }
        ellipseA(cx, cy, R, (int)(R * 0.6f), g->c, (int)(40 * (1 - f)));
    }
}
static int bossIndex(int t) { return t == M_BOSS ? 0 : t == M_ICEGOLEM ? 1 : t == M_SPIDERQ ? 2 : t == M_DRAGON ? 3 : t == M_WARDEN ? 4 : -1; }
static uint32_t bossColor(int t) { return t == M_BOSS ? 0xa040ff : t == M_ICEGOLEM ? 0x60d0ff : t == M_SPIDERQ ? 0xd040a0 : t == M_DRAGON ? 0xff6020 : 0x60e0ff; }
static int drawBossHD(Mob *m, int icx, int icy) {
    int bi = bossIndex(m->type); if (bi < 0) return 0;
    int frame = ((int)m->anim) & 1;
    if (m->type == M_DRAGON) frame = ((int)(gtime * 3)) & 1;   /* wings always flap */
    const uint32_t *d = BHD_DATA[bi * 2 + frame]; int w = BHD_W[bi * 2], h = BHD_H[bi * 2];
    int cx = (int)(m->x * TS) - icx, by = (int)(m->y * TS) - icy + 4;
    int fly = m->type == M_DRAGON ? 22 + (int)(sinf(gtime * 3) * 4) : 0;
    float maxhp = m->hx > 0 ? m->hx : MI[m->type].hp; int p2 = m->hp < maxhp * 0.5f;
    uint32_t bc = p2 ? 0xff3020 : bossColor(m->type);
    /* shadow + aura */
    ellipseA(cx, by - 2, w * 2 / 5, w / 7 + 2, 0, fly ? 70 : 110);
    if (gfxLevel >= 1) { float pu = sinf(gtime * (p2 ? 6 : 3)) * 0.5f + 0.5f; ellipseA(cx, by - 2, w / 2 + 3, w / 5 + 2, bc, (int)(25 + pu * (p2 ? 45 : 25))); }
    /* attack telegraph: slam */
    if ((m->type == M_BOSS || m->type == M_ICEGOLEM) && m->atk > 0) {
        int R = (int)((m->type == M_BOSS ? 3.8f : 3.6f) * TS); float f = 1 - clampf(m->atk, 0, 1.2f) / 1.2f;
        ellipseA(cx, by - 4, (int)(R * f), (int)(R * f * 0.6f), 0xff2020, 50 + (int)(f * 60));
        for (int k = 0; k < 96; k++) { float a = k * 0.06545f; int x = cx + (int)(cosf(a) * R), y = by - 4 + (int)(sinf(a) * R * 0.6f); if ((k + (int)(gtime * 20)) % 6 < 4) { px(x, y, 0xff4040); px(x, y + 1, 0x801010); } }
        for (int k = 0; k < 8; k++) { float a = k * 0.785f + m->seed; int L = (int)(R * f); drawLine(cx, by - 4, cx + (int)(cosf(a) * L), by - 4 + (int)(sinf(a) * L * 0.6f), 0x3a2010); }
        if (((int)(gtime * 8)) & 1) textC("!", cx, by - h - fly - 14, 2, 0xff4040);
    }
    int y0 = by - h - fly + (int)(sinf(gtime * 2.2f + m->seed) * (m->type == M_DRAGON ? 0 : 1));
    int x0 = cx - w / 2, flip = m->face;
    if (m->type == M_DRAGON) flip = m->face;
    uint32_t tint = m->hurt > 0 ? 0xffffff : m->burn > 0 ? 0xff6020 : m->slow > 0 ? 0x80c0ff : 0; int ta = m->hurt > 0 ? 190 : tint ? 70 : 0;
    /* outline */
    for (int j = -1; j <= h; j++) for (int i = -1; i <= w; i++) {
        int in = i >= 0 && j >= 0 && i < w && j < h && d[j * w + (flip ? w - 1 - i : i)];
        if (in) continue;
        int nb = 0;
        for (int k = 0; k < 4 && !nb; k++) { int ii = i + (k == 0) - (k == 1), jj = j + (k == 2) - (k == 3); if (ii >= 0 && jj >= 0 && ii < w && jj < h && d[jj * w + (flip ? w - 1 - ii : ii)]) nb = 1; }
        if (nb) { int x = x0 + i, y = y0 + j; if ((unsigned)x < SW && (unsigned)y < SH) FB[y * SW + x] = mixc(FB[y * SW + x], p2 && gfxLevel >= 2 ? 0x400808 : 0x0c0a10, 190); }
    }
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
        uint32_t c = d[j * w + (flip ? w - 1 - i : i)]; if (!c) continue; c &= 0xffffff;
        if (gfxLevel >= 2 && p2) c = mixc(c, 0xff2010, (int)((sinf(gtime * 6) * 0.5f + 0.5f) * 40));
        if (ta) c = mixc(c, tint, ta);
        px(x0 + i, y0 + j, c);
    }
    if (gfxLevel >= 2 && ((int)(gtime * 10 + m->seed)) % 7 == 0) burst(m->x + frand() * 2 - 1, m->y - (h - 4) / (float)TS * frand() - fly / (float)TS, bc, 1, 0.6f);
    if (m->burn > 0 && ((int)(gtime * 10) & 1)) drawFlame(cx - 2, y0 + h / 2, 6, 8, m->seed);
    /* name plate close by */
    if (hypotf(m->x - S.px, m->y - S.py) < 12) { char b[48]; snprintf(b, sizeof b, "%s%s", MI[m->type].name, p2 ? " (wściekły!)" : ""); textC(b, cx, y0 - 12, 1, p2 ? 0xff7060 : mixc(bc, 0xffffff, 120)); }
    if (m->type == M_WARDEN) { float mh = mobMaxHp(M_WARDEN); rect(cx - 16, y0 - 4, 32, 3, 0x101010); rect(cx - 15, y0 - 3, (int)(30 * clampf(m->hp / mh, 0, 1)), 1, 0xe04040); }
    return 1;
}
static void drawProjectileHD(int kind, int sx, int sy, float vx, float vy, float l, float t) {
    float nx = vx / l, ny = vy / l;
    if (kind == PJ_FIRE) {
        for (int k = 7; k >= 1; k--) { int x = sx - (int)(nx * k * 2.5f) + (int)(sinf(t * 30 + k) * 1.2f), y = sy - (int)(ny * k * 2.5f) + (int)(cosf(t * 27 + k) * 1.2f); ellipseA(x, y, 4 - k / 2, 4 - k / 2, k > 4 ? 0x802010 : k > 2 ? 0xff6020 : 0xffb030, 200 - k * 22); }
        ellipseA(sx, sy, 5, 5, 0xff7020, 120); ellipseA(sx, sy, 3, 3, 0xffd060, 255); ellipseA(sx, sy, 1, 1, 0xffffff, 255);
    } else if (kind == PJ_ICE) {
        for (int k = 1; k < 8; k++) if ((k + (int)(t * 20)) % 2) px(sx - (int)(nx * k * 2), sy - (int)(ny * k * 2), mixc(0x8ac8f0, 0, k * 20));
        for (int k = -4; k <= 4; k++) { int w = 2 - abs(k) / 2; for (int q = -w; q <= w; q++) px(sx + (int)(nx * k - ny * q), sy + (int)(ny * k + nx * q), abs(k) < 2 ? 0xffffff : 0x9ad8ff); }
        px(sx + (int)(nx * 4), sy + (int)(ny * 4), 0xffffff);
    } else if (kind == PJ_WEB) {
        float a0 = t * 8;
        for (int k = 0; k < 6; k++) { float a = a0 + k * 1.047f; drawLine(sx, sy, sx + (int)(cosf(a) * 5), sy + (int)(sinf(a) * 5), 0xe8e8f0); }
        for (int k = 0; k < 24; k++) { float a = k * 0.2618f; px(sx + (int)(cosf(a) * 3), sy + (int)(sinf(a) * 3), 0xc8c8d8); }
        px(sx, sy, 0xffffff);
    } else if (kind == PJ_POISON) {
        for (int k = 1; k < 5; k++) ellipseA(sx - (int)(nx * k * 2), sy - (int)(ny * k * 2), 2, 2, 0x60e040, 160 - k * 30);
        ellipseA(sx, sy, 3, 3, 0x60e040, 230); px(sx - 1, sy - 1, 0xd0ffb0);
    }
}
