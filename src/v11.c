/* ================= 5.9: elite monsters, base raids, living villages, own settlement ================= */

/* ---------------- elite monsters ---------------- */
/* m->pad2 holds the elite kind for hostile mobs (pad2 is only used by animals otherwise) */
enum { EL_NONE, EL_FIRE, EL_ICE, EL_POISON, EL_SHADOW, EL_ARMOR, NELITE };
static const char *ELNAME[NELITE] = {"", "Ognisty", "Lodowy", "Jadowity", "Cienisty", "Pancerny"};
static const uint32_t ELCOL[NELITE] = {0, 0xff7020, 0x80d0ff, 0x70e040, 0xb060ff, 0xffd060};
/* BRAID_MARK (0xB0, in v9_decl.h): pad1 of base-raid mobs */
#define COLONY_MARK 0xC0  /* pad1 of settlers: 0xC0 + roster index */

static int eliteOf(const Mob *m) { return (m->type && MI[m->type].kind == K_HOSTILE && !isBoss(m->type) && m->pad2 < NELITE) ? m->pad2 : 0; }
static float mobMaxHpM(const Mob *m) { float h = mobMaxHp(m->type); int e = eliteOf(m); return e ? h * (e == EL_ARMOR ? 2.5f : 3.0f) : h; }
static void makeElite(Mob *m, int kind) {
    if (!m || MI[m->type].kind != K_HOSTILE || isBoss(m->type)) return;
    if (kind <= 0 || kind >= NELITE) kind = 1 + (int)(rnd() % (NELITE - 1));
    m->pad2 = (uint8_t)kind; m->hp = mobMaxHpM(m);
}
static void makeEliteFwd(Mob *m) { makeElite(m, 0); }
static void v11MaybeElite(Mob *m) {
    if (!m || MI[m->type].kind != K_HOSTILE || isBoss(m->type) || S.day < 3) return;
    float ch = 0.03f + (S.day < 30 ? S.day : 30) * 0.0015f;
    if (frand() < ch) {
        makeElite(m, 0);
        if (hypotf(m->x - S.px, m->y - S.py) < 30) sfxAt(SFX_ELITE, m->x, m->y, 0.7f, 1);
    }
}
static float v11EliteDmg(const Mob *m) { int e = eliteOf(m); return !e ? 1 : e == EL_ARMOR ? 1.3f : 1.5f; }
static float v11EliteTaken(const Mob *m) { return eliteOf(m) == EL_ARMOR ? 0.55f : 1; }
static int v11EliteEff(const Mob *m) { int e = eliteOf(m); return e == EL_FIRE ? 4 : e == EL_ICE ? 2 : e == EL_POISON ? 1 : 0; }
/* per-frame elite behaviour (host): speed and the shadow blink */
static float v11EliteTick(Mob *m, float dt, int hasTarget, float tx, float ty) {
    int e = eliteOf(m); if (!e) return 1;
    if (e == EL_SHADOW && hasTarget) {
        m->t2 -= dt;
        float d = hypotf(tx - m->x, ty - m->y);
        if (m->t2 <= 0 && d > 3.5f && d < 13) {
            m->t2 = 4 + frand() * 3;
            for (int k = 0; k < 8; k++) {
                float a = frand() * 6.283f, nx = tx + cosf(a) * 1.6f, ny = ty + sinf(a) * 1.6f;
                if (inW((int)nx, (int)ny) && layerOf(ny) == layerOf(m->y) && boxFree(nx, ny, 0.3f, 1)) {
                    burst(m->x, m->y - 0.5f, 0x8040c0, 12, 3); m->x = nx; m->y = ny; burst(nx, ny - 0.5f, 0xb060ff, 12, 3);
                    sfxAt(SFX_ZAP, nx, ny, 0.5f, 0.6f); break;
                }
            }
        }
    }
    if (e == EL_FIRE && frand() < dt * 2) burst(m->x, m->y - 0.6f, 0xff8030, 1, 1);
    return e == EL_SHADOW ? 1.35f : e == EL_ARMOR ? 0.85f : 1.12f;
}
static void v11EliteKilled(Mob *m) {
    int e = eliteOf(m); if (!e) return;
    int k = netKiller;
    netGive(k, I_EMERALD, irand(2, 5), m->x, m->y - 0.4f);
    static const int RARE[NELITE][2] = {{0, 0}, {I_RUBY, I_POT_STR}, {I_ICECORE, I_POT_WARM}, {I_SLIMEBALL, I_POT_REGEN}, {I_AMETHYST, I_MANADUST}, {I_GOLD, I_IRON}};
    netGive(k, RARE[e][0], e == EL_ICE ? 1 : irand(1, 3), m->x, m->y - 0.7f);
    if (frand() < 0.4f) netGive(k, RARE[e][1], e >= EL_SHADOW ? irand(2, 4) : 1, m->x, m->y - 1.0f);
    if (frand() < 0.06f) netGive(k, I_TREASUREMAP, 1, m->x, m->y - 1.2f);
    if (k == NK_WORLD) { }
    else if (k == myId || netMode == NM_NONE) { S.stat[ST_ELITES]++; gainXP(40, m->x, m->y - 1); }
    else if (netMode == NM_HOST) netGiveXP(k, 40, 0);
    addRing(m->x, m->y - 0.3f, 2.2f, 0.6f, ELCOL[e]);
    burst(m->x, m->y - 0.5f, ELCOL[e], 24, 4);
}
/* drawing: a glowing aura under the mob and its title above */
static void v11EliteDrawUnder(const Mob *m, int sx, int sy, int w, int h) {
    int e = eliteOf(m); if (!e) return;
    float p = 0.5f + 0.5f * sinf(gtime * 4 + m->seed);
    int cx = sx + w / 2, cy = sy + h - 3;
    ellipseA(cx, cy, 9 + (int)(p * 2), 4, ELCOL[e], 60 + (int)(p * 50));
    ellipseA(cx, cy, 6, 2, ELCOL[e], 110);
    if (gfxLevel >= 2) for (int k = 0; k < 3; k++) {
        float a = gtime * 2 + k * 2.09f + m->seed; int xx = cx + (int)(cosf(a) * 8), yy = cy - 4 - (int)(fmodf(gtime * 9 + k * 5, 14));
        px(xx, yy, ELCOL[e]); if (gfxLevel >= 3) px(xx, yy - 1, mixc(ELCOL[e], 0xffffff, 120));
    }
}
static void v11EliteDrawOver(const Mob *m, int sx, int sy, int w) {
    int e = eliteOf(m); if (!e) return;
    if (hypotf(m->x - S.px, m->y - S.py) > 12) return;
    char b[48]; snprintf(b, sizeof b, "%s %s", ELNAME[e], MI[m->type].name);
    int cx = sx + w / 2;
    textC(b, cx, sy - 16, 1, ELCOL[e]);
    float mh = mobMaxHpM(m);
    rect(cx - 13, sy - 6, 26, 4, 0x200808); rect(cx - 12, sy - 5, (int)(24 * clampf(m->hp / mh, 0, 1)), 2, ELCOL[e]);
}

/* ---------------- villages 2.0: names, reputation, chatter ---------------- */
static const char *VNAME_M[] = {"Jan", "Piotr", "Marek", "Tomasz", "Wojtek", "Bartek", "Kuba", "Staszek", "Józef", "Antek", "Leon", "Franek", "Michał", "Igor", "Olek", "Bolek"};
static const char *VNAME_F[] = {"Zofia", "Anna", "Marta", "Ola", "Kasia", "Jadwiga", "Helena", "Ewa", "Basia", "Hania", "Zuzia", "Lena", "Maja", "Wanda", "Irena", "Tosia"};
static const char *villagerName(const Mob *m) { return (m->seed & 1) ? VNAME_F[(m->seed >> 1) & 15] : VNAME_M[(m->seed >> 1) & 15]; }
static int isColonist(const Mob *m) { return MI[m->type].kind == K_VILLAGER && m->pad1 >= COLONY_MARK && m->pad1 < COLONY_MARK + 8; }
static int mobVillage(const Mob *m) {
    if (!m->home || isColonist(m)) return -1;
    for (int k = 0; k < S.nst; k++) if (S.st[k].type == SR_VILLAGE && fabsf(m->hx - (S.st[k].x + 0.5f)) < 0.6f && fabsf(m->hy - (S.st[k].y + 0.5f)) < 0.6f) return k;
    return -1;
}
static int villageMember(const Mob *m, int k) {
    return m->type && MI[m->type].kind == K_VILLAGER && m->home && !isColonist(m) &&
           fabsf(m->hx - (S.st[k].x + 0.5f)) < 0.6f && fabsf(m->hy - (S.st[k].y + 0.5f)) < 0.6f;
}
static int repOf(int k) { return k >= 0 && k < S.nst ? S.st[k].pad : 0; }
static const char *repName(int r) { return r >= 100 ? "Bohater" : r >= 50 ? "Przyjaciel" : r >= 20 ? "Znajomy" : "Obcy"; }
static uint32_t repColor(int r) { return r >= 100 ? 0xffd040 : r >= 50 ? 0x90ff90 : r >= 20 ? 0xc0e0ff : 0xc0b8a0; }
static void repGain(int k, int n) {
    if (k < 0 || k >= S.nst || S.st[k].type != SR_VILLAGE) return;
    int old = S.st[k].pad, r = old + n; if (r < 0) r = 0; if (r > 200) r = 200;
    S.st[k].pad = (uint8_t)r;
    if (r > S.stat[ST_REPMAX]) S.stat[ST_REPMAX] = r;
    if (strcmp(repName(old), repName(r)) && r > old) {
        char b[96]; snprintf(b, sizeof b, "Wioska uważa cię teraz za: %s!", repName(r)); setMsgC(b, repColor(r)); sfx_play(SFX_QUEST, 0.7f, 1.3f);
    }
}
static const char *JOBNAME[6] = {"Drwal", "Górnik", "Rybak", "Rolnik", "Kowal", "Kapłan"};
static int jobOf(int type, int seed) { return type == M_FARMER ? 3 : type == M_SMITH ? 4 : type == M_PRIEST ? 5 : seed % 3; }
/* little speech bubbles - purely visual, the same on every computer */
static const char *CHAT_DAY[] = {"Piękny dzień!", "Witaj, wędrowcze!", "Słyszałeś o lochach?", "Uważaj nocą na potwory.", "Dawno nie padało...",
                                 "Za wzgórzem stoi wieża.", "Szmaragdy to nasz skarb.", "Masz coś na wymianę?", "Mój dziadek walczył ze smokiem!", "Co nowego w świecie?"};
static const char *CHAT_NIGHT[] = {"Szybko do domu!", "Słyszysz te jęki?", "Nie wychodź w nocy...", "Zamknij drzwi!", "Pochodnie trzymają je z dala."};
static const char *CHAT_JOB[6][2] = {{"Drewna nigdy dość!", "Ten dąb ma sto lat."}, {"W głębi są rubiny!", "Kilof to mój przyjaciel."}, {"Dziś biorą!", "Raz złowiłem złotą rybę!"},
                                     {"Pszenica rośnie jak szalona.", "Marchewki w tym roku duże!"}, {"Kuję najlepsze miecze!", "Przynieś żelazo, coś zrobimy."}, {"Niech światło cię prowadzi.", "Mana płynie w kamieniach."}};
static void v11VillagerDraw(const Mob *m, int sx, int sy, int w) {
    float d = hypotf(m->x - S.px, m->y - S.py); if (d > 9) return;
    int cx = sx + w / 2;
    const char *nm = villagerName(m); char b[48];
    int job = jobOf(m->type, m->seed);
    if (isColonist(m)) snprintf(b, sizeof b, "%s (%s)", nm, JOBNAME[job]); else snprintf(b, sizeof b, "%s", nm);
    if (d < 5) textC(b, cx, sy - 20, 1, isColonist(m) ? 0x90e0ff : 0xffffff);
    /* bubble: shows for 3 s every ~14 s, offset per villager */
    float per = 14 + (m->seed % 7), ph = fmodf(gtime + m->seed * 1.7f, per);
    if (ph < 3 && d < 7) {
        uint32_t h = hash2(m->seed, (int)((gtime + m->seed * 1.7f) / per), 91);
        const char *t = isNight() ? CHAT_NIGHT[h % 5] : (h & 1) ? CHAT_JOB[job][(h >> 1) & 1] : CHAT_DAY[(h >> 2) % 10];
        if (S.raidOn || S.braidOn) t = "Pomocy! Potwory!";
        int tw = textLen(t) + 8, bx = cx - tw / 2, by = sy - 36;
        rectA(bx, by, tw, 12, 0x1c1a24, 225); rectO(bx, by, tw, 12, 0xd8c890);   /* 6.4.3: dark bubble, light text */
        px(cx - 1, by + 12, 0xd8c890); px(cx, by + 12, 0xd8c890); px(cx, by + 13, 0xd8c890);
        textC(t, cx, by + 2, 1, 0xfff4d0);
    }
}
/* delivery quests: carry news to another village */
static int v11PickDeliveryTarget(int from) {
    if (from < 0) return -1;
    int best = -1; float bd = 1e9f;
    for (int k = 0; k < S.nst; k++) if (k != from && S.st[k].type == SR_VILLAGE) {
        float d = hypotf(S.st[k].x - S.st[from].x, S.st[k].y - S.st[from].y);
        if (d > 90 && d < 900 && d < bd && frand() < 0.8f) { bd = d; best = k; }
    }
    return best;
}
static const char *dirName(float dx, float dy) {
    static const char *D[8] = {"wschód", "południowy wschód", "południe", "południowy zachód", "zachód", "północny zachód", "północ", "północny wschód"};
    float a = atan2f(dy, dx); int k = (int)lroundf(a / 0.7854f); k = ((k % 8) + 8) % 8; return D[k];
}
static void v11DeliveryText(char *b, int n) {
    int k = S.vqItem; if (k < 0 || k >= S.nst) { b[0] = 0; return; }
    float dx = S.st[k].x - S.px, dy = S.st[k].y - (S.py >= CAVE0 ? S.py - CAVE0 : S.py);
    snprintf(b, n, "Wioska: zanieś wieści do wioski na %s (%d kratek)", dirName(dx, dy), (int)hypotf(dx, dy));
}
/* returns 1 if this talk was handled (delivery finished or reminder) */
static int v11DeliveryTalk(Mob *m) {
    if (S.vqType != 3) return 0;
    int here = mobVillage(m);
    char b[200];
    if (here == S.vqItem) {
        int rw = S.vqReward;
        giveItem(I_EMERALD, rw, m->x, m->y - 0.5f); if (frand() < 0.5f) giveItem(frand() < 0.5f ? I_POT_HEAL : I_BREAD, 2, m->x, m->y - 0.8f);
        gainXP(70 + rw * 5, m->x, m->y); S.stat[ST_VQUESTS]++; S.stat[ST_DELIVER]++;
        repGain(here, 8); repGain(S.vqVillage, 6);
        snprintf(b, sizeof b, "Wieści z daleka! Dziękuję, %s. Oto %d szmaragdów za fatygę.", myName[0] ? myName : "wędrowcze", rw);
        say(villagerName(m), b); sfx_play(SFX_QUEST, 0.8f, 1.1f); S.vqType = 0; return 1;
    }
    char t[200]; v11DeliveryText(t, sizeof t); snprintf(b, sizeof b, "Pamiętaj, %s.", t + 8); say(villagerName(m), b); return 1;
}

/* ---------------- the player's own settlement ---------------- */
static int colonyCount(void) { int n = 0; for (int i = 0; i < 8; i++) n += S.colonist[i].type != 0; return n; }
static int colonyBeds(void) {
    int n = 0; if (!S.colonyOn) return 0;
    for (int j = -14; j <= 14; j++) for (int i = -14; i <= 14; i++) { int x = S.colonyX + i, y = S.colonyY + j; if (inW(x, y) && S.obj[y][x] == O_BED) n++; }
    return n;
}
static int colonyChestAdd(int item, int n) {
    /* put goods into the chests standing within 6 tiles of the bell; returns what did not fit */
    for (int pass = 0; pass < 2 && n > 0; pass++)
        for (int c = 0; c < MAXCHEST && n > 0; c++) {
            Chest *ch = &S.chest[c]; if (!ch->used || abs(ch->x - S.colonyX) > 6 || abs(ch->y - S.colonyY) > 6) continue;
            for (int s = 0; s < 18 && n > 0; s++) {
                Slot *sl = &ch->s[s];
                if (pass == 0 && sl->item == item && sl->cnt < IT[item].stack) { int k = IT[item].stack - sl->cnt; if (k > n) k = n; sl->cnt += k; n -= k; }
                else if (pass == 1 && !sl->item) { int k = IT[item].stack < n ? IT[item].stack : n; memset(sl, 0, sizeof *sl); sl->item = item; sl->cnt = k; n -= k; }
            }
            ch->looted = 1;
        }
    return n;
}
static void colonyProduce(void) {
    int made = 0, lost = 0, nc = colonyCount();
    for (int i = 0; i < 8; i++) if (S.colonist[i].type) {
        int j = S.colonist[i].job, out[4][2] = {{0}};
        switch (j) {
        case 0: out[0][0] = I_WOOD; out[0][1] = irand(12, 20); out[1][0] = I_SAPLING; out[1][1] = irand(0, 2); out[2][0] = I_APPLE; out[2][1] = irand(0, 2); break;
        case 1: out[0][0] = I_STONE; out[0][1] = irand(10, 16); out[1][0] = I_COAL; out[1][1] = irand(3, 6); out[2][0] = I_IRONORE; out[2][1] = irand(1, 3); if (frand() < 0.25f) { out[3][0] = I_GOLDORE; out[3][1] = 1; } break;
        case 2: out[0][0] = I_FISH; out[0][1] = irand(3, 6); out[1][0] = I_SALMON; out[1][1] = irand(0, 2); if (frand() < 0.15f) { out[2][0] = I_SHELL; out[2][1] = 2; } break;
        case 3: out[0][0] = I_WHEAT; out[0][1] = irand(6, 10); out[1][0] = I_CARROT; out[1][1] = irand(2, 5); out[2][0] = I_POTATO; out[2][1] = irand(2, 5); out[3][0] = I_EGG; out[3][1] = irand(0, 3); break;
        case 4: out[0][0] = I_IRON; out[0][1] = irand(2, 4); out[1][0] = I_ARROW; out[1][1] = irand(8, 16); if (frand() < 0.3f) { out[2][0] = I_GOLD; out[2][1] = irand(1, 2); } break;
        case 5: out[0][0] = I_MANADUST; out[0][1] = irand(2, 4); if (frand() < 0.4f) { out[1][0] = I_POT_HEAL; out[1][1] = 1; } if (frand() < 0.2f) { out[2][0] = I_POT_MANA; out[2][1] = 1; } break;
        }
        if (nc >= 5) for (int k = 0; k < 4; k++) out[k][1] += out[k][1] / 3;   /* a thriving settlement works harder */
        for (int k = 0; k < 4; k++) if (out[k][0] && out[k][1] > 0) { lost += colonyChestAdd(out[k][0], out[k][1]); made += out[k][1]; }
    }
    if (!made) return;
    if (lost == made) broadcastChat("Osada: mieszkańcy nie mają gdzie odkładać dóbr - postaw skrzynię obok dzwonu!", 0xffb060);
    else if (lost) broadcastChat("Osada przyniosła dobra, ale skrzynie przy dzwonie są pełne!", 0xffd080);
    else broadcastChat("Nowy dzień w osadzie - mieszkańcy odłożyli dobra do skrzyń przy dzwonie.", 0x90e0ff);
}
static float colonyTimer;
static void colonyKeeper(float dt) {
    if (netMode == NM_CLIENT) return;
    colonyTimer -= dt; if (colonyTimer > 0) return; colonyTimer = 2;
    if (S.colonyOn) {
        if (!inW(S.colonyX, S.colonyY) || S.obj[S.colonyY][S.colonyX] != O_BELL) {
            S.colonyOn = 0; broadcastChat("Dzwon osady został zniszczony - osada czeka na nowy dzwon.", 0xff9060);
            for (int i = 0; i < MAXMOB; i++) if (isColonist(&S.mob[i])) S.mob[i].hx = S.mob[i].x, S.mob[i].hy = S.mob[i].y;
            return;
        }
    } else {
        /* a new bell near any player founds (or moves) the settlement */
        int found = 0;
        for (int j = -12; j <= 12 && !found; j++) for (int i = -12; i <= 12 && !found; i++) {
            int x = (int)S.px + i, y = (int)S.py + j;
            if (inW(x, y) && S.obj[y][x] == O_BELL) { S.colonyOn = 1; S.colonyX = x; S.colonyY = y; found = 1; }
        }
        if (!found) return;
        if (!S.colonyDay) S.colonyDay = S.day;
        broadcastChat("Założono osadę! Zapraszaj mieszkańców wiosek: Shift + PPM na mieszkańcu (reputacja: Przyjaciel).", 0x90ff90);
        sfx_play(SFX_BELL, 0.9f, 1);
    }
    if (S.colonyDay != S.day) { if (S.colonyDay) colonyProduce(); S.colonyDay = S.day; }
    if (colonyCount() > S.stat[ST_COLONY]) S.stat[ST_COLONY] = colonyCount();
    if (!anyPlayerNear(S.colonyX, S.colonyY, 56)) return;
    for (int r = 0; r < 8; r++) if (S.colonist[r].type) {
        int have = 0;
        for (int i = 0; i < MAXMOB && !have; i++) if (S.mob[i].type && S.mob[i].pad1 == COLONY_MARK + r && MI[S.mob[i].type].kind == K_VILLAGER) have = 1;
        if (have) continue;
        float x = S.colonyX + 0.5f + (r % 3 - 1) * 1.5f, y = S.colonyY + 1.5f + r / 3;
        if (!boxFree(x, y, 0.3f, 1)) { float ox, oy; if (nearestWalkable(S.colonyX + 0.5f, S.colonyY + 1.5f, &ox, &oy)) { x = ox; y = oy; } }
        Mob *m = spawnMob(S.colonist[r].type, x, y);
        if (m) { m->home = 1; m->hx = S.colonyX + 0.5f; m->hy = S.colonyY + 0.5f; m->seed = S.colonist[r].seed; m->pad1 = (uint8_t)(COLONY_MARK + r); }
        break;
    }
}
static void colonistDied(Mob *m) {
    int r = m->pad1 - COLONY_MARK; if (r < 0 || r >= 8 || !S.colonist[r].type) return;
    char b[96]; snprintf(b, sizeof b, "%s (%s) z twojej osady zginął!", villagerName(m), JOBNAME[S.colonist[r].job]);
    broadcastChat(b, 0xff8060); memset(&S.colonist[r], 0, sizeof S.colonist[r]);
}
/* Shift + right click on a village villager: invite them to your settlement */
static int v11Invite(Mob *m) {
    char b[200]; const char *nm = villagerName(m);
    if (isColonist(m)) { snprintf(b, sizeof b, "Dobrze mi tu w osadzie! Pracuję jako %s.", JOBNAME[jobOf(m->type, m->seed)]); say(nm, b); return 1; }
    if (netMode == NM_CLIENT) { say(nm, "Do osady zaprasza gospodarz świata."); return 1; }
    int k = mobVillage(m);
    if (!S.colonyOn) { say(nm, "Najpierw postaw Dzwon osady w swojej bazie (stół warsztatowy: 4 złota, 4 żelaza, 10 drewna)."); return 1; }
    if (k < 0) return 0;
    if (repOf(k) < 50) { snprintf(b, sizeof b, "Jeszcze cię dobrze nie znamy (reputacja: %s, %d/50). Pomagaj wiosce!", repName(repOf(k)), repOf(k)); say(nm, b); return 1; }
    int slot = -1; for (int i = 0; i < 8; i++) if (!S.colonist[i].type) { slot = i; break; }
    if (slot < 0) { say(nm, "Twoja osada jest pełna (8 mieszkańców)."); return 1; }
    if (colonyBeds() <= colonyCount()) { say(nm, "Gdzie bym spał? Zbuduj dom z łóżkiem blisko dzwonu (do 14 kratek)."); return 1; }
    int vill = 0; for (int i = 0; i < MAXMOB; i++) vill += villageMember(&S.mob[i], k);
    if (vill <= 2) { say(nm, "Nie mogę zostawić wioski, jest nas za mało."); return 1; }
    if (countItem(I_EMERALD) < 8) { say(nm, "Przeprowadzka kosztuje. Daj mi 8 szmaragdów na drogę, a przyjdę."); return 1; }
    removeItem(I_EMERALD, 8);
    S.colonist[slot].type = m->type; S.colonist[slot].seed = m->seed; S.colonist[slot].job = (uint8_t)jobOf(m->type, m->seed);
    repGain(k, -10); S.st[k].t = 120;
    burst(m->x, m->y - 0.5f, 0xffffff, 16, 3); m->type = 0;
    snprintf(b, sizeof b, "%s (%s) przeprowadza się do twojej osady!", nm, JOBNAME[S.colonist[slot].job]);
    broadcastChat(b, 0x90e0ff); sfx_play(SFX_BELL, 0.8f, 1.1f);
    colonyTimer = 0;
    return 1;
}
static void v11BellClick(void) {
    char b[200]; int n = colonyCount(), beds = colonyBeds();
    sfx_play(SFX_BELL, 0.9f, 1);
    if (!S.colonyOn) { say("Dzwon osady", "Dzwon zaraz zabije - osada powstanie w ciągu chwili."); return; }
    int o = snprintf(b, sizeof b, "Osada: %d/8 mieszkańców, łóżka: %d. ", n, beds);
    if (!n) snprintf(b + o, sizeof b - o, "Zaproś kogoś z wioski: Shift + PPM (reputacja Przyjaciel, 8 szmaragdów).");
    else for (int i = 0; i < 8 && o < (int)sizeof b - 24; i++) if (S.colonist[i].type) {
        Mob t; memset(&t, 0, sizeof t); t.seed = S.colonist[i].seed;
        o += snprintf(b + o, sizeof b - o, "%s-%s ", JOBNAME[S.colonist[i].job], villagerName(&t));
    }
    say("Dzwon osady", b);
    for (int i = 0; i < MAXMOB; i++) if (isColonist(&S.mob[i])) popup(S.mob[i].x, S.mob[i].y - 1.2f, "!", 0xffe080);
}
static void drawBellObj(int sx, int sy) {
    int cx = sx + 8;
    rect(cx - 6, sy - 10, 2, 24, 0x5a3a1e); rect(cx + 4, sy - 10, 2, 24, 0x5a3a1e);   /* frame */
    rect(cx - 7, sy - 12, 14, 3, 0x6a4424); rect(cx - 7, sy - 12, 14, 1, 0x8a5a30);
    float sw = sinf(gtime * 2) * 1.2f; int o = (int)sw;
    ellipseA(cx + o, sy - 1, 4, 5, 0xc89a30, 255); ellipseA(cx + o, sy + 3, 5, 2, 0xb0842a, 255);
    ellipseA(cx - 1 + o, sy - 3, 1, 2, 0xffe8a0, 220); px(cx + o, sy + 5, 0x6a4a18);
    rect(cx - 7, sy + 13, 14, 2, 0x4a4038);
}
static void drawBellIcon(int x, int y, int s) {
    int cx = x + 8 * s, cy = y + 8 * s;
    ellipseA(cx, cy - s, 4 * s, 5 * s, 0xc89a30, 255); ellipseA(cx, cy + 3 * s, 5 * s, 2 * s, 0xb0842a, 255);
    ellipseA(cx - s, cy - 3 * s, s, 2 * s, 0xffe8a0, 230); rect(cx - s / 2, cy - 7 * s, s, 2 * s, 0x6a4424);
}

/* ---------------- base raids ---------------- */
static float braidSpawnCd;
static int braidLeft(void) { int n = 0; for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type && (S.mob[i].flags & MF_RAID) && S.mob[i].pad1 == BRAID_MARK) n++; return n; }
static int braidPlayersNear(float r) {
    int n = 0;
    if (!(netMode == NM_HOST && netHostDedicatedFlag()) && hypotf(S.px - S.bedX, S.py - S.bedY) < r) n++;
    if (netMode == NM_HOST) for (int p = 0; p < MAXP; p++) if (p != myId && NP[p].active && hypotf(NP[p].x - S.bedX, NP[p].y - S.bedY) < r) n++;
    return n;
}
static void braidWave(int w) {
    int n = 4 + (S.day < 30 ? S.day : 30) / 3 + w * 2; if (n > 20) n = 20;
    int spawned = 0;
    for (int i = 0; i < n; i++) for (int tries = 0; tries < 25; tries++) {
        float a = frand() * 6.283f, d = 20 + frand() * 6, x = S.bedX + cosf(a) * d, y = S.bedY + sinf(a) * d;
        if (!inW((int)x, (int)y) || y >= CAVE0 || !walkGround(S.ground[(int)y][(int)x]) || !boxFree(x, y, 0.3f, 1)) continue;
        float r = frand(); int t = M_ZOMBIE;
        if (r < 0.18f && S.day >= 6) t = M_BRUTE; else if (r < 0.42f) t = M_SKELETON; else if (r < 0.6f) t = M_RUNNER; else if (r < 0.7f) t = M_SPIDER;
        Mob *m = spawnMob(t, x, y); if (!m) break;
        m->flags |= MF_RAID; m->home = 1; m->pad1 = BRAID_MARK; m->hx = S.bedX; m->hy = S.bedY;
        if (frand() < 0.12f + w * 0.06f) makeElite(m, 0);
        spawned++; break;
    }
    if (w == 3) {   /* the warlord */
        for (int tries = 0; tries < 40; tries++) {
            float a = frand() * 6.283f, x = S.bedX + cosf(a) * 22, y = S.bedY + sinf(a) * 22;
            if (!inW((int)x, (int)y) || !boxFree(x, y, 0.45f, 1)) continue;
            Mob *m = spawnMob(M_BRUTE, x, y); if (!m) break;
            m->flags |= MF_RAID; m->home = 1; m->pad1 = BRAID_MARK; m->hx = S.bedX; m->hy = S.bedY; makeElite(m, EL_ARMOR); m->hp *= 1.6f;
            break;
        }
    }
    char b[96]; snprintf(b, sizeof b, w == 3 ? "NAJAZD - FALA %d/3: nadchodzi herszt hordy!" : "NAJAZD NA BAZĘ - FALA %d/3!", w);
    broadcastChat(b, 0xff6040); sfx_play(SFX_HORN, 1.0f, w == 3 ? 0.85f : 1); shake = 0.4f;
    (void)spawned;
}
static void braidEnd(int won) {
    S.braidOn = 0; S.braidWave = 0;
    S.braidNext = S.day + 4 + (int)(rnd() % 3);
    if (!won) {
        for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type && S.mob[i].pad1 == BRAID_MARK) { S.mob[i].flags &= ~MF_RAID; S.mob[i].pad1 = 0; }
        broadcastChat("Najazd nie został odparty - horda rozpierzchła się po okolicy.", 0xff9060); return;
    }
    broadcastChat("NAJAZD ODPARTY! Baza obroniona - łupy czekają!", 0x90ff90);
    sfx_play(SFX_QUEST, 1.0f, 0.9f);
    int em = 8 + S.day / 2; if (em > 30) em = 30;
    static const int LOOT[][2] = {{I_DIAMOND, 1}, {I_GOLD, 4}, {I_POT_HEAL, 2}, {I_ARROW, 24}, {I_IRON, 6}, {I_TREASUREMAP, 1}, {I_MANACRYSTAL, 1}, {I_RUBY, 2}};
    int li = (int)(rnd() % 8), lj = (int)(rnd() % 8);
    for (int p = 0; p < MAXP; p++) {
        int me = p == myId;
        if (me && !(netMode == NM_HOST && netHostDedicatedFlag()) && hypotf(S.px - S.bedX, S.py - S.bedY) < 60) {
            giveItem(I_EMERALD, em, S.px, S.py - 0.5f); giveItem(LOOT[li][0], LOOT[li][1], S.px, S.py - 0.8f); giveItem(LOOT[lj][0], LOOT[lj][1], S.px, S.py - 1.1f);
            gainXP(250, S.px, S.py - 1); S.stat[ST_BRAIDS]++;
        } else if (!me && netMode == NM_HOST && NP[p].active && hypotf(NP[p].x - S.bedX, NP[p].y - S.bedY) < 60) {
            netGive(p, I_EMERALD, em, NP[p].x, NP[p].y); netGive(p, LOOT[li][0], LOOT[li][1], NP[p].x, NP[p].y); netGiveXP(p, 250, 0);
        }
    }
    addRing(S.bedX, S.bedY, 8, 1.4f, 0xffe060);
}
static void baseRaidTick(float dt) {
    if (netMode == NM_CLIENT || S.creative) return;
    int mobsOn = netMode == NM_NONE || netCfg.mobs;
    if (!S.braidOn) {
        if (!mobsOn || !S.hasBed || S.day < 4 || S.bedY >= CAVE0) return;
        if (!S.braidNext) S.braidNext = S.day + 1 + (int)(rnd() % 3);
        if (S.day < S.braidNext) return;
        static int warned = -1;
        if (S.time > 0.60f && S.time < 0.70f && warned != S.day && braidPlayersNear(45)) {
            warned = S.day; broadcastChat("Słychać róg w oddali... Dziś w nocy horda zaatakuje twoją bazę! Przygotuj obronę.", 0xffb060); sfx_play(SFX_HORN, 0.6f, 1.1f);
        }
        if (S.time > 0.72f && S.time < 0.80f) {
            if (!braidPlayersNear(45)) { S.braidNext = S.day + 1; return; }   /* nobody home - they come another night */
            S.braidOn = 1; S.braidWave = 1; S.braidT = 0; braidWave(1);
        }
        return;
    }
    S.braidT += dt;
    if (!braidPlayersNear(90)) { if (S.braidT > 20) braidEnd(0); return; }
    if (braidLeft()) { braidSpawnCd = 6; return; }
    if (S.braidWave >= 3) { braidEnd(1); return; }
    braidSpawnCd -= dt;
    if (braidSpawnCd > 0) return;
    S.braidWave++; braidWave(S.braidWave);
}
static void drawBaseRaidHud(void) {
    if (!S.braidOn) return;
    int left = 0; for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type && (S.mob[i].flags & MF_RAID) && (netMode == NM_CLIENT || S.mob[i].pad1 == BRAID_MARK)) left++;
    char b[96]; snprintf(b, sizeof b, left ? "NAJAZD NA BAZĘ   fala %d/3   wrogów: %d" : "NAJAZD NA BAZĘ   fala %d/3   następna fala nadchodzi...", S.braidWave, left);
    int w = textLen(b) + 24, x = SW / 2 - w / 2, y = 44;
    float p = 0.5f + 0.5f * sinf(gtime * 5);
    rectA(x, y, w, 16, 0x300808, 200); rectO(x, y, w, 16, mixc(0x802020, 0xff5040, (int)(p * 255)));
    textC(b, SW / 2, y + 4, 1, 0xffc0a0);
}

/* ---------------- achievements 5.9 (appended to the list in v6.c) ---------------- */
static int v11AchCond(int k) {
    switch (k) {
    case 0: return S.stat[ST_ELITES] >= 1;
    case 1: return S.stat[ST_ELITES] >= 25;
    case 2: return S.stat[ST_BRAIDS] >= 1;
    case 3: return S.stat[ST_BRAIDS] >= 5;
    case 4: return S.stat[ST_REPMAX] >= 50;
    case 5: return S.stat[ST_REPMAX] >= 100;
    case 6: return S.stat[ST_DELIVER] >= 1;
    case 7: return S.colonyOn;
    case 8: return S.stat[ST_COLONY] >= 5;
    case 9: return S.stat[ST_DIST] >= 20000;
    case 10: return S.stat[ST_STRUCTS] >= 50;
    case 11: return S.stat[ST_EMERALD] >= 250;
    case 12: return S.day >= 100;
    case 13: return S.level >= 50;
    }
    return 0;
}

/* host-side ticking, called with the other village keepers */
static void v11Tick(float dt) { baseRaidTick(dt); colonyKeeper(dt); }

/* ---------------- 5.9.1: items on the ground ---------------- */
/* Full backpack -> the rest falls on the ground. Q drops the held item (Shift+Q the whole stack).
   The host (or singleplayer) owns the list; clients get a copy twice a second and ask to pick things up. */
#define MAXDROP 160
typedef struct { Slot s; float x, y, age; uint16_t id; uint8_t used, pad; } Drop;
static Drop drops[MAXDROP]; static uint16_t dropNextId = 1; static float dropSyncT;
static void dropSpawnLocal(const Slot *s, float x, float y) {
    if (!s->item || s->item >= I_COUNT || !s->cnt) return;
    int k = -1; float oldest = -1;
    for (int i = 0; i < MAXDROP; i++) { if (!drops[i].used) { k = i; break; } if (drops[i].age > oldest) { oldest = drops[i].age; k = i; } }
    Drop *d = &drops[k]; memset(d, 0, sizeof *d);
    d->s = *s; d->x = x + (frand() - 0.5f) * 0.4f; d->y = y + (frand() - 0.5f) * 0.3f; d->used = 1; d->id = dropNextId++; if (!dropNextId) dropNextId = 1;
}
static void dropAdd(const Slot *s, float x, float y) {
    if (!s->item || !s->cnt || !isfinite(x) || !isfinite(y)) return;
    if (netMode == NM_CLIENT) { WBuf b; wb_init(&b, MSG_DROPADD); wb_slot(&b, s); wb_f32(&b, x); wb_f32(&b, y); netSendTo(0, &b, 1); }
    else dropSpawnLocal(s, x, y);
}
static void dropItemN(int item, int n, int dur, float x, float y) {
    while (n > 0 && item) { Slot s; memset(&s, 0, sizeof s); s.item = (uint8_t)item; s.cnt = (uint8_t)(n > IT[item].stack ? IT[item].stack : n); s.dur = (uint16_t)dur; n -= s.cnt; dropAdd(&s, x, y); }
}
static int canFit(const Slot *s) {
    if (s->ench || s->lvl || IT[s->item].stack <= 1) { for (int i = 0; i < NINV; i++) if (!INV(i).item) return 1; return 0; }
    int room = 0;
    for (int i = 0; i < NINV; i++) { if (!INV(i).item) room += IT[s->item].stack; else if (INV(i).item == s->item && !INV(i).ench && !INV(i).lvl) room += IT[s->item].stack - INV(i).cnt; }
    return room >= s->cnt;
}
static void takeSlotLocal(const Slot *s) {
    if (s->ench || s->lvl || IT[s->item].stack <= 1) { for (int i = 0; i < NINV; i++) if (!INV(i).item) { INV(i) = *s; break; } }
    else addItemDur(s->item, s->cnt, s->dur);
    char b[48]; snprintf(b, sizeof b, "+%d %s", s->cnt, IT[s->item].name); popup(S.px, S.py - 1.0f, b, 0xffffff); sfx_play(SFX_PICKUP, 0.55f, pv());
}
static void dropsTick(float dt) {
    int host = netMode != NM_CLIENT, me = !(netMode == NM_HOST && netHostDedicatedFlag()) && mode == MODE_PLAY && playerDeadT <= 0;
    for (int i = 0; i < MAXDROP; i++) {
        Drop *d = &drops[i]; if (!d->used) continue;
        d->age += dt;
        if (host && d->age > 300) { d->used = 0; continue; }
        if (!me || d->age < 1.2f || layerOf(d->y) != layerOf(S.py)) continue;
        float dist = hypotf(d->x - S.px, d->y - (S.py - 0.2f));
        if (dist > 3.0f || !canFit(&d->s)) continue;
        if (dist > 0.8f) { float l = dist + 0.001f; d->x += (S.px - d->x) / l * dt * 5; d->y += (S.py - 0.2f - d->y) / l * dt * 5; continue; }   /* items fly to you */
        if (host) { takeSlotLocal(&d->s); d->used = 0; }
        else { WBuf b; wb_init(&b, MSG_DROPTAKE); wb_u16(&b, d->id); netSendTo(0, &b, 1); d->used = 0; }
    }
    if (netMode == NM_HOST && (dropSyncT -= dt) <= 0) {
        dropSyncT = 0.5f;
        WBuf b; wb_init(&b, MSG_DROPS); int n = 0; for (int i = 0; i < MAXDROP; i++) n += drops[i].used; wb_u16(&b, n);
        for (int i = 0; i < MAXDROP; i++) if (drops[i].used) { wb_u16(&b, drops[i].id); wb_slot(&b, &drops[i].s); wb_f32(&b, drops[i].x); wb_f32(&b, drops[i].y); }
        netBroadcast(&b, 0, -1);
    }
}
/* network handlers (called from net.c) */
static void dropRecvAdd(RBuf *r, int from) {   /* host: a client dropped something */
    Slot s; rb_slot(r, &s); float x = rb_f32(r), y = rb_f32(r);
    if (from <= 0 || from >= MAXP || !NP[from].active || s.item >= I_COUNT || !isfinite(x) || !isfinite(y) || hypotf(x - NP[from].x, y - NP[from].y) > 6) return;
    if (s.cnt > IT[s.item].stack) s.cnt = (uint8_t)IT[s.item].stack;
    dropSpawnLocal(&s, x, y);
}
static void dropRecvTake(RBuf *r, int from) {  /* host: a client wants to pick something up */
    int id = rb_u16(r);
    for (int i = 0; i < MAXDROP; i++) if (drops[i].used && drops[i].id == id) {
        if (from <= 0 || from >= MAXP || hypotf(drops[i].x - NP[from].x, drops[i].y - NP[from].y) > 4) return;
        netGiveSlot(from, &drops[i].s, drops[i].x, drops[i].y); drops[i].used = 0; return;
    }
}
static void dropRecvList(RBuf *r) {            /* client: the host's list */
    int n = rb_u16(r); Drop nd[MAXDROP]; memset(nd, 0, sizeof nd);
    for (int k = 0; k < n && k < MAXDROP; k++) {
        nd[k].id = (uint16_t)rb_u16(r); rb_slot(r, &nd[k].s); nd[k].x = rb_f32(r); nd[k].y = rb_f32(r); nd[k].used = nd[k].s.item && nd[k].s.item < I_COUNT && isfinite(nd[k].x) && isfinite(nd[k].y);
        for (int i = 0; i < MAXDROP; i++) if (drops[i].used && drops[i].id == nd[k].id) { nd[k].age = drops[i].age; if (hypotf(drops[i].x - nd[k].x, drops[i].y - nd[k].y) < 3) { nd[k].x = drops[i].x; nd[k].y = drops[i].y; } }
        if (nd[k].age == 0) nd[k].age = 1.3f;
    }
    memcpy(drops, nd, sizeof drops);
}
static void drawDrops(void) {
    int icx = (int)floorf(camx), icy = (int)floorf(camy);
    for (int i = 0; i < MAXDROP; i++) {
        Drop *d = &drops[i]; if (!d->used || layerOf(d->y) != layerOf(S.py)) continue;
        int sx = (int)(d->x * TS) - icx, sy = (int)(d->y * TS) - icy;
        if (sx < -16 || sy < -24 || sx > SW + 16 || sy > SH + 16) continue;
        int bob = (int)lroundf(sinf(gtime * 3 + d->id) * 2);
        ellipseA(sx, sy + 2, 5, 2, 0, 80);
        if (d->age > 280 && ((int)(gtime * 6) & 1)) continue;   /* blinks before it disappears */
        itemIcon(d->s.item, sx - 8, sy - 14 + bob, 1);
        if (d->s.cnt > 1) { char b[8]; snprintf(b, sizeof b, "%d", d->s.cnt); textS(b, sx + 3, sy - 4 + bob, 1, 0xffffff); }
    }
}
/* Q: drop the held item (Shift: the whole stack) */
static void dropHeld(int all) {
    Slot *s = selSlot(); if (!s->item) return;
    Slot o = *s; o.cnt = all ? s->cnt : 1;
    s->cnt -= o.cnt; if (!s->cnt) memset(s, 0, sizeof *s);
    float fx = S.face == 2 ? -1.2f : S.face == 3 ? 1.2f : 0, fy = S.face == 1 ? -1.2f : S.face == 0 ? 1.0f : 0;
    dropAdd(&o, S.px + fx, S.py + fy); sfx_play(SFX_PLOP, 0.6f, 1.2f);
}
/* 5.9.1: guard against broken numbers (a corrupted network message could set them) */
static void v11Sanity(void) {
    if (!isfinite(S.px) || !isfinite(S.py) || !inW((int)S.px, (int)S.py)) { S.px = S.spawnX; S.py = S.spawnY; if (!inW((int)S.px, (int)S.py)) { S.px = WW / 2 + 0.5f; S.py = SURF / 2 + 0.5f; } }
    { int bad = 0; for (int k = 0; k < NSK; k++) if (S.skill[k] < 0 || S.skill[k] > 5) bad = 1;
      if (bad && S.level >= 1 && S.level <= 99) {   /* skills above the maximum: reset them and give the points back */
          int pts = 0; for (int l = 2; l <= S.level; l++) pts += 1 + (l % 5 == 0);
          for (int k = 0; k < NSK; k++) S.skill[k] = 0;
          S.skillPts = pts; setMsgC("Naprawiono uszkodzone umiejętności - rozdaj punkty ponownie (K).", 0xffd060);
      } }
    if (!isfinite(S.hp) || S.hp > maxHp()) S.hp = maxHp();
    if (!isfinite(S.hunger) || S.hunger > 100) S.hunger = 100; if (!isfinite(S.thirst) || S.thirst > 100) S.thirst = 100;
    if (S.level < 1 || S.level > 99) {
        /* a broken level: keep a fair one and give back the skill points */
        S.level = S.level > 99 ? 30 : 1; S.xp = 0;
        int pts = 0; for (int l = 2; l <= S.level; l++) pts += 1 + (l % 5 == 0);
        for (int k = 0; k < NSK; k++) S.skill[k] = 0;
        S.skillPts = pts; setMsgC("Naprawiono uszkodzony poziom postaci - rozdaj punkty umiejętności ponownie (K).", 0xffd060);
    }
    if (S.skillPts < 0 || S.skillPts > 150) S.skillPts = 0;
    if (S.bagLevel < 0 || S.bagLevel > 3) S.bagLevel = 0;
    if (S.xp < 0 || S.xp > 100000) S.xp = 0;
    for (int i = 0; i < NINV; i++) if (INV(i).item >= I_COUNT || (INV(i).item && !INV(i).cnt)) memset(&INV(i), 0, sizeof INV(i));
}
