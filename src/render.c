/* world rendering, lighting, weather, HUD */

static int hideP(void) { return playerDeadT > 0 || mode == MODE_DEAD || mode == MODE_TITLE || mode == MODE_NEWGAME || mode >= MODE_MP || (mode == MODE_HELP && prevMode == MODE_TITLE); }

static void drawFlame(int fx, int fy, int fw, int fh, int seed) {
    for (int j = 0; j < fh; j++) for (int i = 0; i < fw; i++) {
        uint32_t h = hash2(i + (int)(gtime * 12), j, seed);
        int w = fw - (fh - j) * fw / (fh + 2);
        if (i < (fw - w) / 2 || i >= (fw + w) / 2 + (int)(h & 1)) continue;
        if ((h & 7) == 0) continue;
        uint32_t c = j < fh / 3 ? 0xf8e070 : j < fh * 2 / 3 ? 0xf8a030 : 0xe04820;
        px(fx + i, fy + j, c);
    }
}

/* player-like sprite with custom shirt / hair / skin colours */
static void drawChar(int id, int sx, int sy, int s, int flip, int shirt, int hair, int skinI, int flash, uint32_t flashc) {
    const uint8_t *d = SPRDATA + SPROFF[id]; int w = SPRW[id], h = SPRH[id];
    uint32_t sc = SHIRTC[shirt % 10], hc = HAIRC[hair % 8], kc = SKINC[skinI % 4];
    hdOutline(id, sx, sy, s, flip);
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
        uint8_t v = d[j * w + (flip ? w - 1 - i : i)]; if (!v) continue;
        uint32_t c = SPAL[v];
        if (c == 0x3a6ec8) c = sc; else if (c == 0x24448a) c = mixc(sc, 0, 90);
        else if (c == 0x4a2a14) c = hc; else if (c == 0x6e4424) c = mixc(hc, 0xffffff, 40);
        else if (c == 0xf0c090) c = kc; else if (c == 0xc89060) c = mixc(kc, 0, 50);
        c = hdShade(id, i, j, flip, c);
        if (flash) c = mixc(c, flashc, flash);
        if (s == 1) px(sx + i, sy + j, c); else rect(sx + i * s, sy + j * s, s, s, c);
    }
}
static void drawMount(int x, int y, int horse, int face, int seed, int frame) {
    if (horse) {
        int id = frame ? SPR_HORSE2 : SPR_HORSE;
        sprEx(id, x - 8, y - 12, 1, face == 2, 0, 0, 0, 0);
        if (seed & 1) { /* darker coat variant */ }
    } else {
        ellipseA(x, y - 1, 9, 3, 0x2a5a90, 120);
        sprEx(SPR_I_BOAT, x - 8, y - 9, 1, 0, 0, 0, 0, 0);
    }
}

static void drawMob(Mob *m, int icx, int icy) {
    if (drawAbyssLord(m, icx, icy)) return;
    if (m->flags & MF_BABY) { v9DrawBaby(m, icx, icy); return; }
    if (drawBossHD(m, icx, icy)) return;
    const MobInfo *I = &MI[m->type]; int s = I->scale;
    int frame = ((int)m->anim) & 1;
    int id = frame ? I->spr2 : I->spr;
    if (m->type == M_SHEEP && m->tame) id = frame ? SPR_SHEEPSHORN2 : SPR_SHEEPSHORN;
    int w = SPRW[id] * s, h = SPRH[id] * s;
    int sx = (int)(m->x * TS) - icx - w / 2, sy = (int)(m->y * TS) - icy - h + 3 * s;
    int fly = m->type == M_DRAGON ? 18 + (int)(sinf(gtime * 3) * 4) : m->type == M_BAT ? 6 + (int)(sinf(gtime * 9 + m->seed) * 2) : 0;
    ellipseA(sx + w / 2, sy + h - 3 * s, 5 * s, 2 * s, 0, fly ? 60 : 90);
    sy -= fly;
    int flip = I->side ? m->face : 0;
    if (m->type == M_DRAGON) flip = m->face;
    if ((m->type == M_BOSS || m->type == M_ICEGOLEM) && m->atk > 0) {
        int cx = (int)(m->x * TS) - icx, cy = (int)(m->y * TS) - icy, R = (int)((m->type == M_BOSS ? 3.8f : 3.6f) * TS);
        float f = 1 - clampf(m->atk, 0, 1);
        ellipseA(cx, cy, (int)(R * f), (int)(R * f * 0.6f), 0xff2020, 60);
        for (int k = 0; k < 64; k++) { float a = k * 0.0982f; px(cx + (int)(cosf(a) * R), cy + (int)(sinf(a) * R * 0.6f), 0xff4040); }
    }
    uint32_t tint = 0; int ta = 0;
    if (m->burn > 0) { tint = 0xff6020; ta = 70; } else if (m->slow > 0) { tint = 0x80c0ff; ta = 90; }
    if (m->type == M_HORSE && (m->seed & 1)) { tint = 0x3a2414; ta = 110; }
    drawMiniTint(m, &tint, &ta);
    if (m->type == M_DEMON) { tint = 0xe02010; ta = 150; } else if (m->type == M_SHADE) { tint = 0x30104a; ta = 170; }
    v11EliteDrawUnder(m, sx, sy, w, h);
    if (eliteOf(m) && !ta) { tint = ELCOL[eliteOf(m)]; ta = 55; }
    sprEx(id, sx, sy, s, flip, 0, 0, m->hurt > 0 ? 200 : ta, m->hurt > 0 ? 0xffffff : tint);
    v11EliteDrawOver(m, sx, sy, w);
    if (MI[m->type].kind == K_VILLAGER) v11VillagerDraw(m, sx, sy, w);
    if (m->burn > 0 && ((int)(gtime * 10) & 1)) drawFlame(sx + w / 2 - 2, sy + h / 2, 4, 6, m->seed);
    if (m->flags & MF_RAID) { int hx = sx + w / 2; rect(hx - 1, sy - 8, 3, 3, 0xff3030); }
    if (MI[m->type].kind == K_VILLAGER) {
        int hx = sx + w / 2;
        const char *ic = m->type == M_SMITH ? "Kowal" : m->type == M_FARMER ? "Rolnik" : m->type == M_PRIEST ? "Kapłan" : (S.vqType ? "" : "!");
        if (ic[0] && hypotf(m->x - S.px, m->y - S.py) < 9) { if (ic[1]) textC(ic, hx, sy - 11, 1, 0xffe080); else if (((int)(gtime * 2)) & 1) textC("!", hx, sy - 11, 1, 0xffe040); }
    }
    if (m->type == M_HORSE && m->tame) { int hx = sx + w / 2; rect(hx - 3, sy + 5, 6, 2, 0x8a5a2b); }
    if (m->type == M_TRADER) { int hx = sx + w / 2; if (((int)(gtime * 2)) & 1) textC("$", hx, sy - 12, 1, 0x60ff90); }
    v9MobTag(m, sx, sy, w);
    if (m->type == M_DOG || m->type == M_GOLEM) { /* ally marker */
        int hx = sx + w / 2; px(hx - 1, sy - 3, 0xff6080); px(hx + 1, sy - 3, 0xff6080); px(hx, sy - 2, 0xff6080); px(hx - 1, sy - 2, 0xff6080); px(hx + 1, sy - 2, 0xff6080);
    }
    float mh = mobMaxHpM(m);
    if (m->hp < mh && !isBoss(m->type) && m->type != M_TRADER && !eliteOf(m)) {
        int bw = 12 * s;
        rect(sx + w / 2 - bw / 2, sy - 5, bw, 3, 0x300000);
        rect(sx + w / 2 - bw / 2 + 1, sy - 4, (int)((bw - 2) * clampf(m->hp / mh, 0, 1)), 1, I->kind == K_ALLY ? 0x50e050 : 0xe03030);
    }
}

static void drawPlayer(int icx, int icy) {
    int frame = walkT > 0 ? ((int)walkT & 1) : 0;
    int id = S.face == 0 ? (frame ? SPR_P_DOWN2 : SPR_P_DOWN) : S.face == 1 ? (frame ? SPR_P_UP2 : SPR_P_UP) : (frame ? SPR_P_SIDE2 : SPR_P_SIDE);
    int flip = S.face == 2;
    int sx = (int)(S.px * TS) - icx - 8, sy = (int)(S.py * TS) - icy - 13;
    ellipseA(sx + 8, sy + 13, 5, 2, 0, 90);
    if (sitting) { sy += 3; }
    else if (S.riding) { drawMount(sx + 8, sy + 16, 1, S.face, S.horseSeed, frame); sy -= 7; }
    else if (playerOnWater() && countItem(I_SHIP) > 0) { int fl = S.face == 2; sprEx(SPR_I_SHIP, sx + 8 - 16, sy + 15 - 22 + (int)(sinf(gtime * 2) * 1.2f), 2, fl, 0, 0, 0, 0); sy += 1; }
    else if (playerOnWater() && countItem(I_BOAT) > 0) { drawMount(sx + 8, sy + 15, 0, S.face, 0, 0); sy += 2; }
    Slot *s = selSlot();
    /* held item behind when facing up */
    int hx = S.face == 2 ? sx - 4 : S.face == 3 ? sx + 11 : S.face == 1 ? sx + 10 : sx + 10, hy = sy + 3;
    if (swingT > 0) hy -= ((int)(swingT * 20)) % 4;
    if (s->item && S.face == 1 && wandIndex(s->item) < 0) itemIcon(s->item, hx, hy + 2, 1);
    drawChar(id, sx, sy, 1, flip, skinShirt, skinHair, skinSkin, hurtFlash > 0 ? 180 : 0, 0xff3030);
    if (S.armor.item) {
        uint32_t ac = itemHead(S.armor.item);
        for (int j = 6; j <= 10; j++) for (int i = 4; i <= 11; i++) {
            uint32_t c = FB[(sy + j) * SW + sx + i];
            if ((unsigned)(sx + i) < SW && (unsigned)(sy + j) < SH && ((c >> 16) & 255) < 90 && (c & 255) > 120) FB[(sy + j) * SW + sx + i] = mixc(ac, c, j == 6 || i == 4 || i == 11 ? 120 : 40);
        }
    }
    if (s->item && wandIndex(s->item) >= 0) {   /* wands are held full size, with a glowing tip */
        int wi = wandIndex(s->item), fl = S.face == 2, wx = S.face == 2 ? sx - 9 : sx + 7, wy = sy - 4 - (swingT > 0 ? 3 : 0);
        if (S.face == 1) wy += 2;
        drawWandHD(wi, wx, wy, 1, fl);
        static const uint32_t TIPC[5] = {0xff8030, 0xa0f0ff, 0xfff060, 0x80ff90, 0xc0d8ff};
        int tx = fl ? wx + 4 : wx + 11, ty = wy + 3; float p = sinf(gtime * 5) * 0.5f + 0.5f;
        ellipseA(tx, ty, 3 + (int)(p * 2), 3 + (int)(p * 2), TIPC[wi], 50 + (int)(p * 50));
        if (((int)(gtime * 12)) % 5 == 0) burst(S.px + (tx - sx - 8) / 16.f, S.py - 1 + (ty - sy - 8) / 16.f, TIPC[wi], 1, 0.6f);
    } else if (s->item && S.face != 1) {
        const ItemInfo *I = &IT[s->item];
        const uint8_t *d = SPRDATA + SPROFF[I->spr]; int w = SPRW[I->spr], h = SPRH[I->spr];
        for (int j = 0; j < h; j += 2) for (int k = 0; k < w; k += 2) {
            uint8_t v = d[j * w + k]; if (!v) continue;
            uint32_t c = v == SPAL_H ? itemHead(s->item) : v == SPAL_J ? itemHeadD(s->item) : SPAL[v];
            px(hx + (S.face == 2 ? 7 - k / 2 : k / 2), hy + j / 2, c);
        }
    }
}

static void drawWorldBase(void) {
    float shx = shake > 0 ? (frand() - 0.5f) * shake * 10 : 0, shy = shake > 0 ? (frand() - 0.5f) * shake * 10 : 0;
    camx = S.px * TS - SW / 2; camy = S.py * TS - SH / 2;
    float ly0 = S.py >= CAVE0 ? CAVE0 * TS : 0, ly1 = S.py >= CAVE0 ? WH * TS : SURF * TS;
    camx = clampf(camx, 0, WW * TS - SW) + shx; camy = clampf(camy, ly0, ly1 - SH) + shy;
    int icx = (int)floorf(camx), icy = (int)floorf(camy);
    int tx0 = icx / TS - 1, ty0 = icy / TS - 1, tx1 = (icx + SW) / TS + 1, ty1 = (icy + SH) / TS + 3;
    int wf = ((int)(gtime * 2)) & 3;
    for (int ty = ty0; ty <= ty1; ty++) for (int tx = tx0; tx <= tx1; tx++) {
        if (!inW(tx, ty)) { rect(tx * TS - icx, ty * TS - icy, 16, 16, 0x22508e); continue; }
        int g = S.ground[ty][tx];
        int v = (g == G_WATER || g == G_DEEP || g == G_LAVA) ? (wf + (int)(hash2(tx, ty, 5) & 1)) & 3 : hash2(tx, ty, 9) & 3;
        const uint32_t *t = TEX[g][v];
        if (g == G_WATER && iceNow && ty < SURF) t = TEXICE[hash2(tx, ty, 9) & 3];
        int sx = tx * TS - icx, sy = ty * TS - icy;
        for (int j = 0; j < 16; j++) {
            int yy = sy + j; if (yy < 0 || yy >= SH) continue;
            for (int i = 0; i < 16; i++) { int xx = sx + i; if (xx >= 0 && xx < SW) FB[yy * SW + xx] = t[j * 16 + i]; }
        }
        /* edge blending: higher layer neighbours spill into this tile */
        static const int DX[4] = {0, 0, -1, 1}, DY[4] = {-1, 1, 0, 0};
        int foam = 0;
        for (int d = 0; d < 4; d++) {
            int nx = tx + DX[d], ny = ty + DY[d]; if (!inW(nx, ny)) continue;
            int ng = S.ground[ny][nx];
            if (ng == g || GLAYER[ng] <= GLAYER[g] || GLAYER[ng] >= 9 || GLAYER[g] >= 9) continue;
            if ((g == G_WATER || g == G_DEEP) && walkGround(ng)) foam |= 1 << d;
            const uint32_t *nt = TEX[ng][hash2(nx, ny, 9) & 3];
            for (int i = 0; i < 16; i++) {
                int depth = 1 + (int)(hash2(tx * 4 + d, ty * 16 + i, 77) % 3);
                for (int k = 0; k < depth; k++) {
                    int lx, ly;
                    if (d == 0) { lx = i; ly = k; } else if (d == 1) { lx = i; ly = 15 - k; } else if (d == 2) { lx = k; ly = i; } else { lx = 15 - k; ly = i; }
                    px(sx + lx, sy + ly, nt[ly * 16 + lx]);
                }
                if (foam >> d & 1) {
                    int lx, ly, k = depth;
                    if (d == 0) { lx = i; ly = k; } else if (d == 1) { lx = i; ly = 15 - k; } else if (d == 2) { lx = k; ly = i; } else { lx = 15 - k; ly = i; }
                    if (((i + (int)(gtime * 6) + tx * 3 + ty) % 6) < 4) px(sx + lx, sy + ly, 0xd8f0ff);
                }
            }
        }
        if (g == G_FLOOR) { /* wall shadow inside houses */
            if (inW(tx, ty - 1) && (S.obj[ty - 1][tx] == O_WALLW || S.obj[ty - 1][tx] == O_WALLS)) rectA(sx, sy, 16, 4, 0, 70);
        }
    }
    gfxAfterGround(icx, icy, tx0, ty0, tx1, ty1);
    /* objects + mobs, sorted by row */
    for (int ty = ty0; ty <= ty1; ty++) {
        for (int tx = tx0; tx <= tx1; tx++) {
            if (!inW(tx, ty)) continue;
            int o = S.obj[ty][tx]; if (!o) continue;
            int sx = tx * TS - icx, sy = ty * TS - icy;
            int id = OB[o].spr;
            if (isCrop(o)) {
                int st = S.ohp[ty][tx] / 40; if (st > 3) st = 3;
                if (o == O_WHEAT) id = SPR_WHEAT0 + st;
                else id = st == 0 ? SPR_CARROT0 : st < 3 ? SPR_CARROT1 : (o == O_CARROTS ? SPR_CARROT2 : SPR_POTATO2);
            }
            id = v9ObjSprite(o, tx, ty, id);
            if (id < 0) { v9ObjFx(o, sx, sy, tx, ty); continue; }
            if (drawFurnObj(o, tx, ty, sx, sy)) continue;
            int h = SPRH[id];
            if (ty >= CAVE0 && (isOreRock(o) && o != O_STALAG)) { sprEx(SPR_CAVEROCK, sx, sy, 1, 0, 0, 0, 0, 0); }
            if (isTree(o) || isOreRock(o) || o == O_BUSH || o == O_BUSHE || o == O_CACTUS || o == O_BIGSHROOM || o == O_PUMPKIN || o == O_BAMBOO)
                ellipseA(sx + 8, sy + 13, 6, 2, 0, 80);
            if (o == O_ICE) { sprEx(id, sx, sy, 1, 0, 0, 0, 0, 0); continue; }
            if (isTree(o) || o == O_BAMBOO || o == O_BIGSHROOM) {
                float sw = sinf(gtime * 1.3f + tx * 0.7f + ty * 0.3f);
                swayOff = sw > 0.55f && gfxLevel > 0 ? 1 : 0; swayRows = 8;
                int ssn = seasonOf(S.day), ta = 0; uint32_t tc = 0;
                if (ssn == 2 && (o == O_TREE || o == O_BIRCH || o == O_WILLOW)) { ta = 40 + (int)(hash2(tx, ty, 4) % 70); tc = (hash2(tx, ty, 6) & 1) ? 0xd86a20 : 0xe0b030; }
                else if (ssn == 3 && o != O_PALM && o != O_JUNGLETREE && o != O_BIGSHROOM && o != O_BAMBOO) { ta = 90; tc = 0xf0f4ff; }
                sprEx(id, sx, sy + 16 - h, 1, hash2(tx, ty, 2) & 1, 0, 0, ta, tc);
                swayOff = 0; swayRows = 0;
                if (o == O_BIGSHROOM && ((int)(gtime * 3 + tx) & 3) == 0) px(sx + 4 + (int)(hash2(tx, ty, (int)gtime) % 8), sy + 16 - h + 2, 0xffffff);
                if (o == O_TREE && (hash2(tx, ty, 31) & 7) == 0) { px(sx + 5, sy + 16 - h + 5, 0xd8323a); px(sx + 10, sy + 16 - h + 8, 0xd8323a); px(sx + 7, sy + 16 - h + 10, 0xd8323a); }
            } else sprEx(id, sx, sy + 16 - h, 1, 0, 0, 0, 0, 0);
            if (o == O_CAMPFIRE) drawFlame(sx + 5, sy + 3, 6, 8, tx * 7 + ty);
            else if (o == O_TORCH) drawFlame(sx + 7, sy + 2, 2, 5, tx * 7 + ty);
            else if (o == O_FIREPLACE) drawFlame(sx + 5, sy + 4, 6, 6, tx * 7 + ty);
            else if (o == O_CANDLE) drawFlame(sx + 7, sy + 3, 1, 4, tx * 7 + ty);
            else if (o == O_FURNACE) drawFlame(sx + 6, sy + 6, 4, 3, tx * 7 + ty);
            else if (o == O_ALTAR && ((int)(gtime * 4) & 1)) px(sx + 7, sy + 2, 0xffffff);
            else if ((o == O_AMETHYST || o == O_ENCHANT) && ((int)(gtime * 3 + tx) & 3) == 0) px(sx + 4 + (int)(hash2(tx, ty, (int)(gtime * 3)) % 8), sy + 3, 0xffffff);
            else if (o == O_CAVEDOWN && ((int)(gtime * 2) & 1)) textC("v", sx + 8, sy - 10, 1, 0xffe080);
            else if (o == O_CAULDRON) { drawFlame(sx + 4, sy + 12, 8, 3, tx * 7 + ty); if (((int)(gtime * 5 + tx) & 3) == 0) px(sx + 6 + (int)(hash2(tx, ty, (int)(gtime * 5)) % 5), sy + 2, 0xb0ff90); }
            v9ObjFx(o, sx, sy, tx, ty);
            if (OB[o].hp && S.ohp[ty][tx] < OB[o].hp && o != O_SPIKES && !isFruitTree(o) && o != O_AQUARIUM && o != O_ARROWTRAP && o != O_LEVER) {
                int d = (OB[o].hp - S.ohp[ty][tx]) * 6 / OB[o].hp;
                for (int k = 0; k < d; k++) px(sx + 3 + k * 2, sy + 4 + (k & 1) * 3 + k, 0x101010);
            }
        }
        for (int i = 0; i < MAXMOB; i++) { Mob *m = &S.mob[i]; if (m->type && (int)floorf(m->y) == ty) drawMob(m, icx, icy); }
        if ((int)floorf(S.py) == ty && !hideP()) drawPlayer(icx, icy);
        if (netMode != NM_NONE) for (int pi = 0; pi < MAXP; pi++) if (pi != myId && NP[pi].active && (int)floorf(NP[pi].y) == ty && layerOf(NP[pi].y) == layerOf(S.py)) drawRemotePlayer(pi, icx, icy);
    }
    /* fishing bobber */
    if (fish.on) {
        int bx = (int)(fish.x * TS) - icx, by = (int)(fish.y * TS) - icy + (fish.bite ? ((int)(gtime * 12) & 1) * 2 : (int)(sinf(gtime * 3) * 1.5f));
        int sx = (int)(S.px * TS) - icx, sy = (int)(S.py * TS) - icy - 10;
        for (int k = 0; k <= 20; k++) { float t = k / 20.f; px((int)(sx + (bx - sx) * t), (int)(sy + (by - sy) * t + sinf(t * 3.14f) * 6), 0xe0e0e0); }
        rect(bx - 1, by - 1, 3, 3, 0xe03030); px(bx, by - 2, 0xffffff);
        if (fish.bite) textC("!", bx, by - 16, 1, 0xffff40);
    }
    /* target highlight */
    if (mode == MODE_PLAY && inW(tgx, tgy)) {
        int reach = hypotf(tgx + 0.5f - S.px, tgy + 0.5f - S.py) < 2.8f;
        int sx = tgx * TS - icx, sy = tgy * TS - icy;
        uint32_t c = reach ? 0xffffff : 0x606060;
        for (int k = 0; k < 4; k++) { px(sx + k, sy, c); px(sx, sy + k, c); px(sx + 15 - k, sy, c); px(sx + 15, sy + k, c); px(sx + k, sy + 15, c); px(sx, sy + 15 - k, c); px(sx + 15 - k, sy + 15, c); px(sx + 15, sy + 15 - k, c); }
        if (harvest > 0 && hvx == tgx && hvy == tgy) {
            int o = S.obj[tgy][tgx]; float hard = o ? OB[o].hard : 0.5f;
            float p = harvest / (hard > 0 ? hard : 0.5f);
            rect(sx, sy - 5, 16, 4, 0x101010); rect(sx + 1, sy - 4, (int)(14 * clampf(p, 0, 1)), 2, 0x70e070);
            for (int k = 0; k < (int)(p * 5); k++) { px(sx + 4 + k * 2, sy + 5 + (k & 1) * 2, 0x202020); px(sx + 5 + k * 2, sy + 6 + (k & 1) * 2 + 1, 0x202020); }
        }
    }
    /* arrows */
    for (int a = 0; a < 96; a++) if (arrows[a].t > 0) {
        Arrow *ar = &arrows[a];
        int sx = (int)(ar->x * TS) - icx, sy = (int)(ar->y * TS) - icy;
        float l = hypotf(ar->vx, ar->vy) + 0.001f;
        if (ar->kind == PJ_FIRE || ar->kind == PJ_ICE || ar->kind == PJ_WEB || ar->kind == PJ_POISON) { drawProjectileHD(ar->kind, sx, sy, ar->vx, ar->vy, l, ar->t + (float)a * 0.37f); continue; }
        if (ar->kind == PJ_FIRE) { sprEx(SPR_FIREBALL, sx - 4, sy - 3, 1, 0, 0, 0, 0, 0); for (int k = 1; k < 4; k++) rectA(sx - (int)(ar->vx / l * k * 3) - 1, sy - (int)(ar->vy / l * k * 3) - 1, 3, 3, 0xff8020, 160 - k * 40); continue; }
        if (ar->kind == PJ_ICE) { for (int k = 0; k < 6; k++) px(sx - (int)(ar->vx / l * k), sy - (int)(ar->vy / l * k), k < 2 ? 0xffffff : 0x8ac8f0); rect(sx - 1, sy - 1, 3, 3, 0xc8e8ff); continue; }
        if (ar->kind == PJ_WEB) { rect(sx - 2, sy, 5, 1, 0xf0f0f0); rect(sx, sy - 2, 1, 5, 0xf0f0f0); px(sx - 2, sy - 2, 0xc0c0c0); px(sx + 2, sy + 2, 0xc0c0c0); px(sx + 2, sy - 2, 0xc0c0c0); px(sx - 2, sy + 2, 0xc0c0c0); continue; }
        uint32_t tip = ar->kind == PJ_FIREARROW ? 0xff8020 : ar->kind == PJ_POISON ? 0x60e040 : 0xe0e0e0;
        for (int k = 0; k < 7; k++) px(sx - (int)(ar->vx / l * k), sy - (int)(ar->vy / l * k), k < 2 ? tip : k == 6 ? 0xffffff : 0x8a5a2b);
    }
    for (int i = 0; i < 400; i++) if (parts[i].t > 0) {
        int sx = (int)(parts[i].x * TS) - icx, sy = (int)(parts[i].y * TS) - icy;
        rect(sx, sy, 2, 2, parts[i].c);
    }
    drawFactionWorld(icx, icy); drawTeamMarks(icx, icy); drawSeatFront(icx, icy); drawPlacePreview(icx, icy); drawMeteorMarks(icx, icy); drawPetTags(icx, icy);
    gfxAfterWorld(icx, icy);
}

/* ---------------- lighting (coloured) ---------------- */
static uint16_t LR[(SH / 2) * (SW / 2)], LG[(SH / 2) * (SW / 2)], LB[(SH / 2) * (SW / 2)];
static void ambient(float *r, float *g, float *b) {
    float t = S.time;
    float day[3] = {1, 1, 1}, dusk[3] = {1.0f, 0.68f, 0.52f}, night[3] = {0.17f, 0.21f, 0.36f}, dawn[3] = {0.95f, 0.78f, 0.7f};
    float *a = day, *c = day; float k = 0;
    if (t < 0.6f) { a = c = day; }
    else if (t < 0.66f) { a = day; c = dusk; k = (t - 0.6f) / 0.06f; }
    else if (t < 0.73f) { a = dusk; c = night; k = (t - 0.66f) / 0.07f; }
    else if (t < 0.92f) { a = c = night; }
    else if (t < 0.97f) { a = night; c = dawn; k = (t - 0.92f) / 0.05f; }
    else { a = dawn; c = day; k = (t - 0.97f) / 0.03f; }
    *r = a[0] + (c[0] - a[0]) * k; *g = a[1] + (c[1] - a[1]) * k; *b = a[2] + (c[2] - a[2]) * k;
    if (S.rain) { *r *= 0.78f; *g *= 0.8f; *b *= 0.88f; }
}
static void applyLightingBase(void) {
    float ar, ag, ab; ambient(&ar, &ag, &ab);
    int cave = S.py >= CAVE0;
    if (cave) { ar = 0.07f; ag = 0.065f; ab = 0.09f; }
    if (sleepFade > 0) { float f = sleepFade > 0.8f ? (1.6f - sleepFade) / 0.8f : sleepFade / 0.8f; f = 1 - clampf(f, 0, 1); ar *= f; ag *= f; ab *= f; }
    if (ar > 0.995f && ag > 0.995f && ab > 0.995f) return;
    typedef struct { float x, y, r, cr, cg, cb; } L;
    L ls[160]; int n = 0;
    int icx = (int)camx, icy = (int)camy;
    int hi = selSlot()->item; int hot = hi == I_TORCH || hi == I_LANTERN;
    float pr = hi == I_LANTERN ? 8.0f : hi == I_TORCH ? 6.0f : cave ? 1.6f : 2.4f;
    if (!hideP()) ls[n++] = (L){S.px * TS - icx, (S.py - 0.3f) * TS - icy, pr * TS, hot ? 1.0f : 0.55f, hot ? 0.88f : 0.58f, hot ? 0.65f : 0.7f};
    if (S.eff[EF_NIGHT] > 0 || S.acc.item == I_ACC_OWL) { float nv = cave ? 0.45f : 0.62f; if (ar < nv) ar = nv; if (ag < nv + 0.08f) ag = nv + 0.08f; if (ab < nv) ab = nv; }
    if (netMode != NM_NONE) for (int p = 0; p < MAXP && n < 150; p++) if (p != myId && NP[p].active && NP[p].hp > 0 && layerOf(NP[p].y) == layerOf(S.py)) {
        int h2 = NP[p].held == I_TORCH || NP[p].held == I_LANTERN;
        ls[n++] = (L){NP[p].x * TS - icx, (NP[p].y - 0.3f) * TS - icy, (h2 ? (NP[p].held == I_LANTERN ? 8.0f : 6.0f) : 1.8f) * TS, 1.0f, 0.88f, 0.65f};
    }
    int tx0 = icx / TS - 8, ty0 = icy / TS - 8, tx1 = (icx + SW) / TS + 8, ty1 = (icy + SH) / TS + 8;
    for (int ty = ty0; ty <= ty1; ty++) for (int tx = tx0; tx <= tx1; tx++) if (inW(tx, ty) && n < 150) {
        int o = S.obj[ty][tx];
        if (S.ground[ty][tx] == G_LAVA && ((tx + ty) & 1) == 0) { float fl = 1 + sinf(gtime * 3 + tx * 0.7f) * 0.06f; ls[n++] = (L){(tx + 0.5f) * TS - icx, (ty + 0.5f) * TS - icy, 3.2f * TS * fl, 1.0f, 0.5f, 0.2f}; continue; }
        if (OB[o].light > 0) {
            float fl = 1 + sinf(gtime * 9 + tx) * 0.04f;
            float cr = 1.0f, cg = 0.82f, cb = 0.55f;
            if (o == O_ALTAR || o == O_BIGSHROOM) { cr = 0.75f; cg = 0.5f; cb = 1.0f; fl = 1; }
            else if (o == O_SHROOMG) { cr = 0.45f; cg = 0.85f; cb = 1.0f; fl = 1; }
            else if (o == O_CAULDRON) { cr = 0.5f; cg = 1.0f; cb = 0.5f; }
            else if (o == O_LAMP) { cr = 1.0f; cg = 0.95f; cb = 0.75f; fl = 1; }
            else if (o == O_CANDLE) { cr = 1.0f; cg = 0.8f; cb = 0.5f; }
            else if (o == O_AMETHYST || o == O_ENCHANT) { cr = 0.8f; cg = 0.5f; cb = 1.0f; fl = 1; }
            else if (o == O_CAVEUP) { cr = 1.0f; cg = 1.0f; cb = 0.9f; fl = 1; }
            else if (o == O_METEOR) { cr = 0.45f; cg = 0.85f; cb = 1.0f; fl = 1; }
            ls[n++] = (L){(tx + 0.5f) * TS - icx, (ty + 0.5f) * TS - icy, OB[o].light * TS * fl, cr, cg, cb};
        }
    }
    for (int a = 0; a < 96 && n < 160; a++) if (arrows[a].t > 0 && (arrows[a].kind == PJ_FIRE || arrows[a].kind == PJ_FIREARROW)) ls[n++] = (L){arrows[a].x * TS - icx, arrows[a].y * TS - icy, 2.6f * TS, 1.0f, 0.55f, 0.2f};
    for (int i = 0; i < MAXMOB && n < 160; i++) if (S.mob[i].type == M_DRAGON) ls[n++] = (L){S.mob[i].x * TS - icx, (S.mob[i].y - 2) * TS - icy, 4 * TS, 1.0f, 0.6f, 0.3f};
    for (int j = 0; j < SH / 2; j++) for (int i = 0; i < SW / 2; i++) {
        float x = i * 2 + 1, y = j * 2 + 1, r = ar, g = ag, b = ab;
        for (int k = 0; k < n; k++) {
            float dx = x - ls[k].x, dy = y - ls[k].y, d2 = dx * dx + dy * dy, rr = ls[k].r;
            if (d2 < rr * rr) {
                float v = 1 - sqrtf(d2) / rr; v *= 1.7f; if (v > 1) v = 1;
                float vr = v * ls[k].cr, vg = v * ls[k].cg, vb = v * ls[k].cb;
                if (vr > r) r = vr; if (vg > g) g = vg; if (vb > b) b = vb;
            }
        }
        int idx = j * (SW / 2) + i;
        LR[idx] = (uint16_t)(r * 256); LG[idx] = (uint16_t)(g * 256); LB[idx] = (uint16_t)(b * 256);
    }
    for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) {
        int idx = (y >> 1) * (SW / 2) + (x >> 1);
        uint32_t c = FB[y * SW + x];
        int r = (((c >> 16) & 255) * LR[idx]) >> 8, g = (((c >> 8) & 255) * LG[idx]) >> 8, bl = ((c & 255) * LB[idx]) >> 8;
        if (r > 255) r = 255; if (g > 255) g = 255; if (bl > 255) bl = 255;
        FB[y * SW + x] = (uint32_t)(r << 16 | g << 8 | bl);
    }
}

static void drawWeatherBase(void) {
    if (S.py >= CAVE0) return;
    if (!S.rain) return;
    int snow = biomeAtPlayer() == G_SNOW || seasonOf(S.day) == 3;
    for (int i = 0; i < (snow ? 160 : 220); i++) {
        uint32_t h = hash2(i, 0, 555);
        float sp = snow ? 30 + (h % 20) : 260 + (h % 80);
        int x = (int)((h % (SW + 80)) + (snow ? sinf(gtime + i) * 10 : -gtime * sp * 0.25f)) % (SW + 80);
        int y = (int)((h >> 8) % SH + gtime * sp) % SH;
        x = (x + SW + 80) % (SW + 80) - 40;
        if (snow) { px(x, y, 0xffffff); px(x + 1, y, 0xe8f0ff); }
        else for (int k = 0; k < 5; k++) px(x - k / 3, y - k, mixc(FB[(y - k > 0 ? y - k : 0) * SW + (x > 0 && x < SW ? x : 0)], 0xb0c8e8, 150));
    }
    rectA(0, 0, SW, SH, snow ? 0xc0d0e0 : 0x405070, 20);
}

static void drawAmbientFx(void) {
    if (gfxLevel == 0) return;
    int icx = (int)camx, icy = (int)camy, g = biomeAtPlayer();
    float L = lightLevel();
    if (S.py >= CAVE0) {   /* drifting dust in caves */
        for (int k = 0; k < 30; k++) { uint32_t h = hash2(k, 31, 7); int x = (int)fmodf((h % SW) + sinf(gtime * 0.4f + k) * 20, SW), y = (int)fmodf((h >> 8) % SH + gtime * (3 + h % 5), SH); px(x, y, 0x8a8090); }
        return;
    }
    int ssn = seasonOf(S.day);
    if (ssn == 3 && g != G_DESERT && g != G_JUNGLE) for (int k = 0; k < 70; k++) {
        uint32_t h = hash2(k, 19, 3); int x = (int)fmodf((h % SW) + sinf(gtime + k) * 10, SW), y = (int)fmodf((h >> 8) % SH + gtime * (16 + h % 14), SH);
        px(x, y, 0xffffff);
    }
    if (ssn == 2 && L > 0.4f && (g == G_GRASS || g == G_FOREST)) for (int k = 0; k < 22; k++) {
        uint32_t h = hash2(k, 25, 9); float sp = 14 + h % 18;
        int x = (int)(fmodf((h % SW) + sinf(gtime * 1.2f + k) * 14 + gtime * 8, SW)), y = (int)fmodf((h >> 8) % SH + gtime * sp, SH);
        uint32_t c = k % 3 == 0 ? 0xd86a20 : k % 3 == 1 ? 0xe0b030 : 0xa04a18; px(x, y, c); px(x + 1, y, mixc(c, 0, 80));
    }
    /* cloud shadows (day) */
    if (L > 0.5f && !S.rain) {
        for (int k = 0; k < 7; k++) {
            uint32_t h = hash2(k, 3, 99);
            float cx = fmodf((h % (WW * TS)) + gtime * 9, WW * TS), cy = (float)((h >> 8) % (WH * TS));
            int sx = (int)(cx - icx), sy = (int)(cy - icy);
            if (sx < -120 || sx > SW + 120 || sy < -80 || sy > SH + 80) continue;
            ellipseA(sx, sy, 70 + h % 40, 34 + (h >> 4) % 20, 0x102030, 26);
            ellipseA(sx + 40, sy + 10, 50, 26, 0x102030, 22);
        }
    }
    /* swamp fog */
    if (g == G_SWAMP) for (int k = 0; k < 6; k++) {
        float fx = fmodf(k * 137.f + gtime * 12, SW + 200) - 100, fy = fmodf(k * 89.f + sinf(gtime * 0.3f + k) * 20, SH);
        ellipseA((int)fx, (int)fy, 90, 30, 0xb0c0a0, 34);
    }
    /* falling leaves */
    if ((g == G_FOREST || g == G_JUNGLE) && L > 0.4f) for (int k = 0; k < 18; k++) {
        uint32_t h = hash2(k, 5, 7); float sp = 18 + h % 20;
        int x = (int)(fmodf((h % SW) + sinf(gtime * 1.5f + k) * 12 + gtime * 6, SW)), y = (int)fmodf((h >> 8) % SH + gtime * sp, SH);
        uint32_t c = g == G_JUNGLE ? 0x60c040 : (k & 1 ? 0xe0a030 : 0x8ac040);
        px(x, y, c); px(x + 1, y, mixc(c, 0, 80));
    }
    /* light snowfall in taiga, sand gusts in desert */
    if (g == G_SNOW && !S.rain) for (int k = 0; k < 60; k++) {
        uint32_t h = hash2(k, 9, 11); int x = (int)fmodf((h % SW) + sinf(gtime + k) * 8, SW), y = (int)fmodf((h >> 8) % SH + gtime * (20 + h % 15), SH);
        px(x, y, 0xffffff);
    }
    if (g == G_DESERT && L > 0.5f) for (int k = 0; k < 30; k++) {
        uint32_t h = hash2(k, 13, 17); int x = (int)fmodf((h % SW) + gtime * (90 + h % 60), SW), y = (int)((h >> 8) % SH);
        px(x, y, 0xf0d8a0); px(x - 1, y, 0xe8c888);
    }
}
static void drawFireflies(void) {
    if (gfxLevel == 0) return;
    int g = biomeAtPlayer();
    if (S.py >= CAVE0 || seasonOf(S.day) == 3) return;
    if (!isNight() || !(g == G_FOREST || g == G_SWAMP || g == G_JUNGLE || g == G_MYCEL || g == G_GRASS)) return;
    int n = g == G_GRASS ? 10 : 26;
    for (int k = 0; k < n; k++) {
        uint32_t h = hash2(k, 21, 23);
        float t = gtime * (0.3f + (h % 50) / 100.f);
        int x = (int)(fmodf((h % SW) + sinf(t + k) * 40, SW)), y = (int)(fmodf((h >> 8) % SH + cosf(t * 1.3f + k) * 25, SH));
        float blink = 0.5f + 0.5f * sinf(gtime * 3 + k * 1.7f); if (blink < 0.3f) continue;
        uint32_t c = g == G_MYCEL ? 0xc090ff : 0xd8ff70;
        px(x, y, c); px(x + 1, y, mixc(FB[y * SW + (x + 1 < SW ? x + 1 : x)], c, 120)); px(x - 1, y, mixc(FB[y * SW + (x > 0 ? x - 1 : x)], c, 120));
        px(x, y + 1, mixc(FB[(y + 1 < SH ? y + 1 : y) * SW + x], c, 120)); px(x, y - 1, mixc(FB[(y > 0 ? y - 1 : y) * SW + x], c, 120));
    }
}

/* ---------------- HUD ---------------- */
static float barMax = 100;
static void bar(int x, int y, int icon, float v, uint32_t c, uint32_t cd) {
    spr(icon, x, y - 4);
    rect(x + 15, y, 74, 8, 0x101010);
    rect(x + 16, y + 1, 72, 6, 0x2a2a2a);
    int w = (int)(72 * clampf(v / barMax, 0, 1));
    rect(x + 16, y + 1, w, 6, c);
    rect(x + 16, y + 1, w, 1, mixc(c, 0xffffff, 90));
    rect(x + 16, y + 5, w, 2, cd);
    if (v < barMax / 4 && ((int)(gtime * 4) & 1)) rectO(x + 15, y, 74, 8, 0xff4040);
    char b[8]; snprintf(b, 8, "%d", (int)ceilf(v)); text(b, x + 92, y - 2, 0xffffff);
}

static void drawSlot(int x, int y, int sz, Slot *s, int selected, int hover) {
    rect(x, y, sz, sz, 0x141210);
    uint32_t bg = selected ? 0x7a6a40 : hover ? 0x5a5650 : 0x3c3a36;
    rect(x + 1, y + 1, sz - 2, sz - 2, bg);
    rect(x + 1, y + 1, sz - 2, 1, mixc(bg, 0xffffff, 50));
    rect(x + 1, y + sz - 2, sz - 2, 1, mixc(bg, 0x000000, 90));
    if (selected) rectO(x - 1, y - 1, sz + 2, sz + 2, 0xf8e070);
    if (s->item) {
        itemIcon(s->item, x + (sz - 16) / 2, y + (sz - 16) / 2, 1);
        if (s->cnt > 1) { char b[8]; snprintf(b, 8, "%d", s->cnt); text(b, x + sz - 1 - textLen(b), y + sz - 11, 0xffffff); }
        if (s->ench) { int t = (int)(gtime * 20 + x) % (sz * 2); for (int k = 0; k < sz - 2; k++) { int d = k - t + sz; if (d >= 0 && d < 4) px(x + 1 + k, y + 1 + (k * 7) % (sz - 2), 0xd0a0ff); } rectO(x + 1, y + 1, sz - 2, sz - 2, mixc(0x9060ff, bg, 120)); }
        if (s->lvl) { char b[6]; snprintf(b, 6, "+%d", s->lvl); textS(b, x + 2, y + 2, 1, 0x80ffff); }
        int md = slotMaxDur(s);
        if (md && s->dur < md && s->item != I_SKIN_F) {
            float p = s->dur / (float)md;
            rect(x + 3, y + sz - 4, sz - 6, 2, 0x101010);
            rect(x + 3, y + sz - 4, (int)((sz - 6) * p), 2, p > 0.5f ? 0x50d050 : p > 0.2f ? 0xe0c040 : 0xe04040);
        }
    }
}

static const uint32_t GCOL[G_COUNT] = {0x58a040, 0x2e7a2e, 0xd8c888, 0xe0b868, 0xe8eef4, 0x7a7468, 0x3a80d0, 0x204a90, 0x7a5232, 0xa8743c,
                                       0x4e5a2c, 0x1a6a24, 0xb4a650, 0x8a5aa8, 0xa83040, 0x5a5466, 0xf06018, 0x3e6a48, 0xa8987a, 0x3a3438, 0x80c070, 0x4a3c80};
static void drawMinimap(int x0, int y0, int r) {
    rect(x0 - 2, y0 - 2, r * 2 + 4, r * 2 + 4, 0x101010);
    int cx = (int)S.px, cy = (int)S.py;
    for (int j = -r; j < r; j++) for (int i = -r; i < r; i++) {
        int x = cx + i, y = cy + j; uint32_t c = 0x1a3a70;
        if (inW(x, y) && !isExplored(x, y)) c = ((x * 7 + y * 13) & 3) ? 0x2a241c : 0x322a20;
        else if (inW(x, y)) {
            int g = S.ground[y][x], o = S.obj[y][x];
            c = GCOL[g];
            if (o == O_CAVEROCK) c = 0x26222c; else if (o == O_AMETHYST) c = 0xb070f0; else if (o == O_RUBY) c = 0xe02848; else if (o == O_CAVEDOWN || o == O_CAVEUP) c = 0xffe060;
            else if (o == O_TREE || o == O_PINE) c = 0x2a6a2a; else if (o == O_ROCK) c = 0x8a8a8a; else if (o == O_IRON) c = 0xe0a070;
            else if (o == O_GOLD) c = 0xf8d848; else if (o == O_DIAMOND) c = 0x8ae8f0; else if (o == O_COAL) c = 0x303030;
            else if (OB[o].wall || o == O_WORKBENCH || o == O_FURNACE || o == O_CHEST) c = 0xc09060; else if (o == O_CAMPFIRE || o == O_BED) c = 0xff8030;
        }
        px(x0 + i + r, y0 + j + r, c);
    }
    for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type) {
        int mx = (int)S.mob[i].x - cx + r, my = (int)S.mob[i].y - cy + r;
        if (mx >= 0 && my >= 0 && mx < r * 2 && my < r * 2) {
            int k = MI[S.mob[i].type].kind;
            px(x0 + mx, y0 + my, k == K_HOSTILE ? 0xff2020 : k == K_ALLY ? 0x40ff40 : k == K_NEUTRAL ? 0xff9020 : k == K_TRADER ? 0xd060ff : 0xffffff);
            if (k == K_TRADER) rect(x0 + mx - 1, y0 + my - 1, 3, 3, 0xd060ff);
        }
    }
    if (netMode != NM_NONE && netCfg.mapMarkers) for (int pi = 0; pi < MAXP; pi++) if (pi != myId && NP[pi].active) {
        int mx = (int)NP[pi].x - cx + r, my = (int)NP[pi].y - cy + r;
        if (mx >= 1 && my >= 1 && mx < r * 2 - 1 && my < r * 2 - 1) rect(x0 + mx - 1, y0 + my - 1, 3, 3, SHIRTC[NP[pi].skin[0] % 10]);
    }
    rect(x0 + r - 1, y0 + r - 1, 3, 3, ((int)(gtime * 3)) & 1 ? 0xffffff : 0xff00ff);
}

static int hudBtn(Input *in, int x, int y, int icon, const char *key) {
    int hov = in->mx >= x && in->mx < x + 24 && in->my >= y && in->my < y + 24;
    panel(x, y, 24, 24, hov ? 0x6a6050 : 0x403a30);
    spr(icon, x + 4, y + 3);
    text(key, x + 17, y + 14, 0xffe080);
    return hov && in->lmbp;
}

static void drawHUD(Input *in) {
    raidHudFx();
    drawCompass();
    if (comboN >= 2 && comboT > 0) { char b[24]; snprintf(b, sizeof b, "COMBO x%d", comboN); int s = comboN >= 6 ? 2 : 1; float p = comboT / 1.3f;
        textC(b, SW / 2 + 1, SH - 76 + 1, s, 0x201008); textC(b, SW / 2, SH - 76, s, comboN >= 6 ? 0xff9040 : 0xffe080);
        rect(SW / 2 - 30, SH - 64 + (s - 1) * 8, (int)(60 * p), 2, comboN >= 6 ? 0xff9040 : 0xffe080); }
    if (dodgeCd > 0 && !S.riding) { int w = (int)(26 * (1 - dodgeCd / 0.9f)); rect(SW / 2 - 13, SH - 36, 26, 2, 0x202020); rect(SW / 2 - 13, SH - 36, w, 2, 0xa0e0ff); }
    /* stats */
    panel(4, 4, 120, 92, 0x2a2620);
    barMax = maxHp(); bar(8, 11, SPR_HEART, S.hp, 0xe03838, 0xa02020); barMax = 100;
    bar(8, 25, SPR_FOOD, S.hunger, 0xd88a3a, 0xa05a20);
    bar(8, 39, SPR_DROP, S.thirst, 0x4a9ae8, 0x2a6ab8);
    bar(8, 53, SPR_THERMO, S.temp, S.temp < 30 ? 0x80c0ff : S.temp > 95 ? 0xff6030 : 0xf0c040, S.temp < 30 ? 0x5090d0 : 0xc09020);
    bar(8, 67, SPR_TOILET, 100 - S.toilet, 0xb08a5a, 0x806040);
    if (S.creative) { rectA(4, 4, 120, 92, 0x204060, 120); textC("TRYB KREATYWNY", 64, 40, 1, 0x90e0ff); }
    else {   /* level + xp */
        char lb[24]; snprintf(lb, sizeof lb, "Poz. %d", S.level < 1 ? 1 : S.level);
        text(lb, 9, 79, levelFlash > 0 && ((int)(levelFlash * 6) & 1) ? 0xffffff : 0x90ff60);
        int need = xpNeed(S.level < 1 ? 1 : S.level);
        rect(54, 82, 64, 6, 0x101010); rect(55, 83, (int)(62 * clampf(S.xp / (float)need, 0, 1)), 4, 0x60d040);
        if (S.skillPts > 0 && ((int)(gtime * 2) & 1)) text("+K", 102, 70, 0xffe040);
        { int mm = maxMana(); rect(8, 90, 110, 4, 0x101018); rect(9, 91, (int)(108 * clampf(S.mana / mm, 0, 1)), 2, 0x7a70ff); if (IT[selSlot()->item].tool == T_WAND) { char mb[24]; snprintf(mb, sizeof mb, "Mana %d/%d", (int)S.mana, mm); text(mb, 128, 86, 0xa0a0ff); v10AbilHud(128, 76); } }
    }
    /* quest: only the first 5 tasks are shown, then the panel goes away (6.4.1) */
    if (S.quest < 5 || S.vqType) {
        char b[96];
        if (S.quest == 0) snprintf(b, 96, "%s (%d/5)", QS[0].text, S.stat[ST_WOOD] < 5 ? S.stat[ST_WOOD] : 5);
        else if (S.quest == 3) snprintf(b, 96, "%s (%d/5)", QS[3].text, S.stat[ST_STONE] < 5 ? S.stat[ST_STONE] : 5);
        else if (S.quest < NQ) snprintf(b, 96, "%s", QS[S.quest].text); else snprintf(b, 96, "Wszystkie zadania ukończone!");
        if (S.quest >= 5) snprintf(b, 96, "Zadania startowe ukończone!");
        int w = textLen(b) + 12; if (w < 120) w = 120;
        uint32_t bg = questFlash > 0 && ((int)(questFlash * 6) & 1) ? 0x406030 : 0x2a2620;
        char vb[96]; vqText(vb, sizeof vb);
        if (vb[0] && textLen(vb) + 62 > w) w = textLen(vb) + 62;
        panel(4, 100, w, vb[0] ? 42 : 30, bg);
        text("Zadanie:", 10, 104, 0xffd060);
        char q[16]; snprintf(q, 16, "%d/5", S.quest < 5 ? S.quest + 1 : 5); textR(q, 4 + w - 6, 104, 0xa0a090);
        text(b, 10, 116, 0xffffff);
        if (vb[0]) { text(vb, 10, 128, 0x90e0ff); if (uiBtn(in, "Porzuć", 4 + w - 48, 127, 44, 12, 0x6a3a30, 1)) { S.vqType = 0; setMsgC("Porzucono zadanie z wioski.", 0xffb080); } }
    }
    /* active effects */
    {
        int ey = S.vqType ? 146 : S.quest < 5 ? 134 : 100;
        ey += drawTutorial(in, 4, ey);
        for (int e = 0; e < NEF; e++) if (S.eff[e] > 0) {
            char b[40]; snprintf(b, 40, "%s %ds", EFNAME[e], (int)S.eff[e] + 1);
            rectA(4, ey, textLen(b) + 22, 14, 0, 140); rect(6, ey + 3, 8, 8, EFCOL[e]); rectO(6, ey + 3, 8, 8, 0x101010);
            text(b, 18, ey + 2, EFCOL[e]); ey += 15;
        }
    }
    /* day / weather */
    char b[64];
    panel(SW - 112, 4, 108, 44, 0x2a2620);
    snprintf(b, 64, "Dzień %d", S.day); text(b, SW - 106, 8, 0xffffff);
    if (S.hardcore) { int w = textLen("HARDCORE") + 8; rect(SW / 2 - w / 2, 2, w, 11, 0x5a1010); textC("HARDCORE", SW / 2, 3, 1, 0xff8080); }
    if (S.py < SURF) text(SEASON[seasonOf(S.day)], SW - 106, 33, SEASONC[seasonOf(S.day)]); else text("Jaskinia", SW - 106, 33, 0xc0a0ff);
    int night = isNight();
    textR(night ? "Noc" : (S.time > 0.6f ? "Zmierzch" : "Dzień"), SW - 8, 8, night ? 0x9ab0ff : 0xffe080);
    rect(SW - 106, 24, 96, 5, 0x1a1a1a);
    rect(SW - 106 + (int)(96 * 0.68f), 24, (int)(96 * 0.28f), 5, 0x283a78);
    rect(SW - 106, 24, (int)(96 * 0.68f), 5, 0x5a8a3a);
    rect(SW - 106 + (int)(96 * S.time) - 1, 21, 3, 11, 0xffffff);
    if (weatherLabel() && !(S.rain && !isBlizzard())) textR(weatherLabel(), SW - 8, 33, 0xd0e0f0);
    else if (S.rain && S.py < SURF) textR(biomeAtPlayer() == G_SNOW || seasonOf(S.day) == 3 ? "Śnieg" : S.storm ? "Burza" : "Deszcz", SW - 8, 33, 0xa0c8ff);
    /* minimap (needs the map item) */
    int mmShown = countItem(I_MAP) > 0 && minimapOn;
    if (mmShown) drawMinimap(SW - 74, 56, 34);
    textR(GNAME[biomeAtPlayer()], SW - 6, mmShown ? 130 : 52, 0xd0d0c0);
    /* boss bar */
    int bossSeen = 0;
    for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type && isBoss(S.mob[i].type)) {
        Mob *m = &S.mob[i]; bossSeen = 1;
        float mx = netMode == NM_CLIENT ? (bossMaxSeen > 0 ? bossMaxSeen : MI[m->type].hp) : (m->hx > 0 ? m->hx : MI[m->type].hp);
        float fr = clampf(m->hp / mx, 0, 1);
        uint32_t bc = m->type == M_ICEGOLEM ? 0x60b0ff : m->type == M_SPIDERQ ? 0x9040c0 : m->type == M_DRAGON ? 0xff6020 : 0xe02020;
        panel(SW / 2 - 130, 4, 260, 22, fr < 0.5f ? 0x381030 : 0x301818);
        char nm[64]; snprintf(nm, sizeof nm, "%s%s", MI[m->type].name, fr < 0.5f ? " - FAZA 2: SZAŁ!" : "");
        for (char *q = nm; *q; q++) if (*q >= 'a' && *q <= 'z') *q -= 32;
        textC(nm, SW / 2, 6, 1, fr < 0.5f ? 0xe080ff : 0xff9080);
        rect(SW / 2 - 122, 17, 244, 5, 0x400000);
        rect(SW / 2 - 122, 17, (int)(244 * fr), 5, bc);
        rect(SW / 2, 16, 1, 7, 0xffffff);
        break;
    }
    if (!bossSeen) bossMaxSeen = 0;
    if (!bossSeen) drawBaseRaidHud();
    if (S.raidOn && !S.braidOn && !bossSeen) { int left = 0; for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type && (S.mob[i].flags & MF_RAID)) left++;
        panel(SW / 2 - 100, 4, 200, 18, 0x401818); char rb[48]; snprintf(rb, sizeof rb, "NAPAD NA WIOSKĘ - wrogów: %d", left); textC(rb, SW / 2, 8, 1, 0xff9060); }
    if (S.riding) text("F - zsiądź z konia", SW / 2 - 50, SH - 58, 0xe0d0a0);
    /* village dialog */
    if (dlgT > 0) {
        int w = 380, h = 48, x = SW - w - 6, y = SH - 104;
        panel(x, y, w, h, 0x302a20); text(dlgWho, x + 8, y + 5, 0xffe080);
        textWrap(dlgText, x + 8, y + 18, 60, 0xffffff);
    }
    /* achievement banner */
    if (achBannerT > 0) {
        int y = 30 - (achBannerT > 3.6f ? (int)((achBannerT - 3.6f) * 80) : 0);
        panel(SW / 2 - 110, y, 220, 30, 0x2a3a20); spr(SPR_I_CROWN, SW / 2 - 104, y + 7);
        textC("Osiągnięcie odblokowane!", SW / 2 + 8, y + 4, 1, 0xffe060); textC(ACH[achBannerI].name, SW / 2 + 8, y + 16, 1, 0xffffff);
    }
    /* hotbar */
    int hx = SW / 2 - 9 * 26 / 2, hy = SH - 30;
    panel(hx - 6, hy - 4, 9 * 26 + 10, 31, 0x2a2620);
    for (int i = 0; i < 9; i++) {
        drawSlot(hx + i * 26, hy, 24, &S.inv[i], i == S.sel, 0);
        char k[2] = {(char)('1' + i), 0}; textS(k, hx + i * 26 + 2, hy + 1, 1, 0x908870);
        if (slotFlash[i] > 0) rectA(hx + i * 26, hy, 24, 24, 0xffffff, (int)(slotFlash[i] * 300));
    }
    /* armor slot left of hotbar */
    drawSlot(hx - 36, hy, 24, &S.armor, 0, 0);
    if (!S.armor.item) { dimIcon = 1; itemIcon(I_ARMOR3, hx - 32, hy + 4, 1); dimIcon = 0; }
    drawSlot(hx - 62, hy, 24, &S.acc, 0, 0);
    if (!S.acc.item) { dimIcon = 1; itemIcon(I_ACC_WIND, hx - 58, hy + 4, 1); dimIcon = 0; }
    /* buttons right of hotbar */
    if (hudBtn(in, hx + 9 * 26 + 10, hy, SPR_BAG, "E")) openInventory(0);
    if (hudBtn(in, hx + 9 * 26 + 38, hy, SPR_HAMMER, "C")) openInventory(8);
    Slot *s = selSlot();
    if (s->item) {
        char nb[64]; if (s->cnt > 1) snprintf(nb, 64, "%s (%d)", IT[s->item].name, s->cnt); else snprintf(nb, 64, "%s", IT[s->item].name);
        textC(nb, SW / 2, hy - 16, 1, 0xffffff);
    }
    if (msgT > 0) {
        int w = textLen(msg) + 14;
        rectA(SW / 2 - w / 2, 132, w, 17, 0, 170);
        textC(msg, SW / 2, 135, 1, msgC);
    }
    for (int i = 0; i < 32; i++) if (pops[i].t > 0) {
        int sx = (int)(pops[i].x * TS - camx), sy = (int)(pops[i].y * TS - camy - (1.3f - pops[i].t) * 16);
        textC(pops[i].s, sx, sy, 1, pops[i].c);
    }
    /* chat */
    if (netMode != NM_NONE || chat[0].t > 0) {
        int cy = SH - 60;
        for (int i = 0; i < 8; i++) {
            if (chat[i].t <= 0 && !chatOpen) continue;
            if (!chat[i].text[0]) continue;
            int a = chatOpen ? 160 : (int)clampf(chat[i].t * 60, 0, 160);
            int w = textLen(chat[i].text) + 8; rectA(4, cy - 11, w, 12, 0, a); text(chat[i].text, 8, cy - 10, chat[i].c); cy -= 12;
        }
        if (chatOpen) {
            char b[100]; snprintf(b, sizeof b, "> %s%s", chatBuf, ((int)(gtime * 2) & 1) ? "_" : "");
            rect(4, SH - 58, 300, 14, 0x101010); rectO(4, SH - 58, 300, 14, 0x9090ff); text(b, 8, SH - 56, 0xffffff);
        }
        if (netMode != NM_NONE && tabDown) drawPlayerList();
    }
    if (hurtFlash > 0) rectA(0, 0, SW, SH, 0xff0000, (int)(hurtFlash * 120));
    if (S.hp < 30) { int a = (int)((30 - S.hp) * 3 * (0.6f + 0.4f * sinf(gtime * 5))); for (int k = 0; k < 14; k++) { rectA(0, k, SW, 1, 0x800000, a * (14 - k) / 14); rectA(0, SH - 1 - k, SW, 1, 0x800000, a * (14 - k) / 14); rectA(k, 0, 1, SH, 0x800000, a * (14 - k) / 14); rectA(SW - 1 - k, 0, 1, SH, 0x800000, a * (14 - k) / 14); } }
}

static void drawFlyers(float dt) {
    int hx = SW / 2 - 9 * 26 / 2, hy = SH - 30;
    for (int i = 0; i < 24; i++) if (flyers[i].t > 0) {
        Flyer *f = &flyers[i];
        f->t -= dt;
        float ex, ey;
        if (mode == MODE_INV) { ex = f->ex; ey = f->ey; }
        else if (f->slot >= 0 && f->slot < 9) { ex = hx + f->slot * 26 + 4; ey = hy + 4; }
        else { ex = hx + 9 * 26 + 14; ey = hy + 4; }
        float k = 1 - clampf(f->t / f->dur, 0, 1); float e = k * k * (3 - 2 * k);
        float x = f->sx + (ex - f->sx) * e, y = f->sy + (ey - f->sy) * e - sinf(k * 3.14159f) * 30;
        itemIcon(f->item, (int)x, (int)y, 1);
        if (f->t <= 0 && f->slot >= 0 && f->slot < NINV) slotFlash[f->slot] = 0.35f;
    }
    for (int i = 0; i < NINV; i++) if (slotFlash[i] > 0) slotFlash[i] -= dt;
}

static int bl0(void) { return ((int)(gtime * 3)) & 1; }
static int mapZoom = 0, mapDragging, mapLastMX, mapLastMY; static float mapPanX, mapPanY;
static const int MAPVIEW[3] = {400, 900, 2000};
static float mapScale(void) { return MAPVIEW[mapZoom] / 320.f; }
static void drawBigMap(void) {
    rectA(0, 0, SW, SH, 0, 170);
    const int M = 320; /* 5.8: the map shows a window around the player - wheel zooms, drag moves */
    int x0 = SW / 2 - M / 2 - 50, y0 = SH / 2 - M / 2 + 8;
    panel(x0 - 6, y0 - 22, M + 12, M + 28, 0x2a2620);
    int cave = S.py >= CAVE0, Y0 = cave ? CAVE0 : 0;
    int VW = MAPVIEW[mapZoom];
    float pcx = S.px + mapPanX, pcy = (cave ? S.py - CAVE0 : S.py) + mapPanY;
    if (pcx < VW / 2) pcx = VW / 2; if (pcx > WW - VW / 2) pcx = WW - VW / 2;
    if (pcy < VW / 2) pcy = VW / 2; if (pcy > SURF - VW / 2) pcy = SURF - VW / 2;
    mapPanX = pcx - S.px; mapPanY = pcy - (cave ? S.py - CAVE0 : S.py);
    int VX0 = (int)pcx - VW / 2, VY0 = (int)pcy - VW / 2;
    mapT.x0 = x0; mapT.y0 = y0; mapT.M = M; mapT.VX0 = VX0; mapT.VY0 = VY0; mapT.VW = VW; mapT.Y0 = Y0;
    textC(cave ? "Mapa jaskiń (M - zamknij)" : "Mapa świata (M - zamknij)", x0 + M / 2, y0 - 17, 1, 0xffe080);
    for (int y = 0; y < M; y++) for (int x = 0; x < M; x++) {
        int wx = VX0 + x * VW / M, wy = Y0 + VY0 + y * VW / M;
        if (!isExplored(wx, wy)) { px(x0 + x, y0 + y, ((wx * 7 + wy * 13) & 3) ? 0x2e2620 : 0x38301f); continue; }
        int g = S.ground[wy][wx], o = S.obj[wy][wx]; uint32_t c = GCOL[g];
        if (isTree(o)) c = mixc(c, 0x1a4a1a, 140); else if (o == O_ROCK) c = 0x8a8a8a; else if (o == O_IRON) c = 0xe0a070;
        else if (o == O_GOLD) c = 0xf8d848; else if (o == O_DIAMOND) c = 0x8ae8f0; else if (o == O_EMERALD) c = 0x30e070;
        else if (o == O_CAVEROCK) c = 0x2a2630; else if (o == O_AMETHYST) c = 0xb070f0; else if (o == O_RUBY) c = 0xe02848;
        else if (OB[o].wall || o == O_WORKBENCH || o == O_FURNACE || o == O_CHEST || o == O_CAMPFIRE || o == O_BED) c = 0xff8030;
        if (o == O_CAVEDOWN || o == O_CAVEUP) c = 0xffff60;
        px(x0 + x, y0 + y, c);
    }
    #define MX(wx) (x0 + ((int)(wx) - VX0) * M / VW)
    #define MY(wy) (y0 + ((int)(wy) - Y0 - VY0) * M / VW)
    #define INMAP(wx, wy) ((int)(wx) >= VX0 && (int)(wx) < VX0 + VW && (int)(wy) - Y0 >= VY0 && (int)(wy) - Y0 < VY0 + VW)
    for (int k = 0; k < S.nst; k++) {
        if (layerOf(S.st[k].y) != cave || !INMAP(S.st[k].x, S.st[k].y)) continue;
        int sx = MX(S.st[k].x), sy = MY(S.st[k].y);
        uint32_t c = S.st[k].type == SR_VILLAGE ? 0x60ff60 : S.st[k].type == SR_ISLAND ? 0x60e0ff : S.st[k].type == SR_DUNGEON ? 0xb080ff : S.st[k].type == SR_SHIP ? 0xff5050 : S.st[k].type == SR_WRECK ? 0x8ac0e0 : 0xffd040;
        if (S.st[k].found) { rect(sx - 2, sy - 2, 5, 5, 0x101010); rect(sx - 1, sy - 1, 3, 3, c); if (S.st[k].type == SR_VILLAGE) textS("W", sx + 3, sy - 4, 1, 0x90ff90); }
        else if (isExplored(S.st[k].x, S.st[k].y)) textS("?", sx - 2, sy - 5, 1, ((int)(gtime * 2) & 1) ? 0xffffff : c);
    }
    if (S.hasTreasure && !cave && INMAP(S.treasureX, S.treasureY)) { int sx = MX(S.treasureX), sy = MY(S.treasureY); uint32_t c = bl0() ? 0xff2020 : 0xffe060; for (int k = -3; k <= 3; k++) { rect(sx + k - 1, sy + k, 3, 1, c); rect(sx + k - 1, sy - k, 3, 1, c); } }
    if (S.hasBed && !cave && INMAP(S.bedX, S.bedY)) { int sx = MX(S.bedX), sy = MY(S.bedY); rect(sx - 2, sy - 2, 5, 5, 0x101010); rect(sx - 1, sy - 1, 3, 3, 0xff4060); }
    for (int g = 0; g < MAXGRAVE; g++) if (S.graves[g].used && layerOf(S.graves[g].y) == cave && INMAP(S.graves[g].x, S.graves[g].y)) { int sx = MX(S.graves[g].x), sy = MY(S.graves[g].y); textS("+", sx - 2, sy - 5, 1, 0xe0e0e0); }
    for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type == M_TRADER && !cave && INMAP(S.mob[i].x, S.mob[i].y)) { int sx = MX(S.mob[i].x), sy = MY(S.mob[i].y); rect(sx - 2, sy - 2, 5, 5, 0xd060ff); }
    if (netMode != NM_NONE && netCfg.mapMarkers) for (int p = 0; p < MAXP; p++) if (p != myId && NP[p].active && layerOf(NP[p].y) == cave && INMAP(NP[p].x, NP[p].y)) rect(MX(NP[p].x) - 2, MY(NP[p].y) - 2, 5, 5, SHIRTC[NP[p].skin[0] % 10]);
    int bl = ((int)(gtime * 3)) & 1;
    if (INMAP(S.px, S.py)) rect(MX(S.px) - 2, MY(S.py) - 2, 5, 5, bl ? 0xffffff : 0xff00ff);
    static const char *LEG[] = {"Łąka", "Las", "Tajga", "Pustynia", "Góry", "Bagno", "Dżungla", "Sawanna", "Wioska", "Wyspa", "Budowle", "Wejście do jaskini"};
    static const uint32_t LC[] = {0x58a040, 0x2e7a2e, 0xe8eef4, 0xe0b868, 0x7a7468, 0x4e5a2c, 0x1a6a24, 0xb4a650, 0x60ff60, 0x60e0ff, 0xffd040, 0xffff60};
    for (int i = 0; i < 12; i++) { rect(x0 + M + 14, y0 + 4 + i * 14, 8, 8, LC[i]); text(LEG[i], x0 + M + 26, y0 + 2 + i * 14, 0xffffff); }
    char b[48]; snprintf(b, 48, "Odkryto: %d/%d", S.stat[ST_STRUCTS], S.nst); text(b, x0 + M + 14, y0 + 4 + 12 * 14 + 6, 0xffe080);
    int ex = 0, land = 0; for (int y = Y0; y < Y0 + SURF; y += 8) for (int x = 0; x < WW; x += 8) if (S.regionGen[(y - Y0) / RS][x / RS] && (cave ? S.obj[y][x] != O_CAVEROCK : walkGround(S.ground[y][x]))) { land++; if (isExplored(x, y)) ex++; }
    snprintf(b, 48, "Zwiedzono: %d%%", land ? ex * 100 / land : 0); text(b, x0 + M + 14, y0 + 4 + 13 * 14 + 8, 0xc0e0ff);
    rect(x0 + M + 14, y0 + 4 + 15 * 14 + 4, 5, 5, 0xff4060); text("Łóżko", x0 + M + 24, y0 + 4 + 15 * 14 + 1, 0xffffff);
    text("+  Grób", x0 + M + 14, y0 + 4 + 16 * 14 + 2, 0xffffff);
    static const char *ZN[3] = {"Zoom: blisko", "Zoom: średnio", "Zoom: cały świat"};
    text(ZN[mapZoom], x0 + M + 14, y0 + 4 + 18 * 14, 0xffe080);
    text("Kółko - zoom", x0 + M + 14, y0 + 4 + 19 * 14, 0xa0a0a0);
    text("Przeciągnij - przesuń", x0 + M + 14, y0 + 4 + 20 * 14, 0xa0a0a0);
    text("PPM - znacznik", x0 + M + 14, y0 + 4 + 21 * 14, 0xa0a0a0);
    mapMarkersDraw();
}
