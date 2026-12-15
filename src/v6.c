/* ================= v6 gameplay: seasons, enchanting, levels, achievements, bosses, villages, mounts ================= */

/* ---------------- seasons ---------------- */
static const char *SEASON[4] = {"Wiosna", "Lato", "Jesień", "Zima"};
static const uint32_t SEASONC[4] = {0x90e070, 0xffd040, 0xe09040, 0xc0e0ff};
static int seasonOf(int day) { if (day < 1) day = 1; return ((day - 1) / 6) % 4; }
static float seasonTemp(void) { int s = seasonOf(S.day); return s == 0 ? -3 : s == 1 ? 8 : s == 2 ? -7 : -20; }
static float seasonGrow(void) { int s = seasonOf(S.day); return s == 0 ? 1.5f : s == 1 ? 1.0f : s == 2 ? 1.2f : 0.3f; }
static int texSeason = -1;
static int nearestWalkable(float x, float y, float *ox, float *oy) {
    int tx, ty;
    for (int r = 1; r < 30; r++) for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) {
        if (abs(i) != r && abs(j) != r) continue;
        tx = (int)x + i; ty = (int)y + j;
        if (!inW(tx, ty) || layerOf(ty) != layerOf(y)) continue;
        if (walkGround(S.ground[ty][tx]) && !OB[S.obj[ty][tx]].solid) { *ox = tx + 0.5f; *oy = ty + 0.5f; return 1; }
    }
    return 0;
}
static void genTextures(void);
static void seasonTick(void) {
    int s = seasonOf(S.day);
    iceNow = s == 3;
    if (s == texSeason) return;
    int old = texSeason; texSeason = s; genTextures();
    if (old < 0 || mode != MODE_PLAY) return;
    char b[96];
    const char *d[4] = {"rośliny rosną szybciej", "jest ciepło, uważaj na pragnienie", "liście opadają, częściej pada", "mróz! Woda zamarza - można po niej chodzić"};
    snprintf(b, sizeof b, "Nadeszła pora roku: %s - %s.", SEASON[s], d[s]); setMsgC(b, SEASONC[s]);
    if (old == 3) {   /* thaw: rescue anyone standing on melting ice */
        int g = S.ground[(int)S.py][(int)S.px];
        if (isWaterG(g) && !canSwimNow) { float x, y; if (nearestWalkable(S.px, S.py, &x, &y)) { S.px = x; S.py = y; setMsgC("Lód stopniał! Wyskoczyłeś na brzeg.", 0x90d0ff); } }
        if (netMode != NM_CLIENT) for (int i = 0; i < MAXMOB; i++) { Mob *m = &S.mob[i]; if (!m->type || m->type == M_DRAGON) continue;
            if (isWaterG(S.ground[(int)m->y][(int)m->x])) { float x, y; if (nearestWalkable(m->x, m->y, &x, &y)) { m->x = x; m->y = y; } else m->type = 0; } }
    }
}

/* ---------------- enchanting & upgrades ---------------- */
enum { E_NONE, E_SHARP, E_FIRE, E_FROST, E_LEECH, E_POWER, E_FLAME, E_MULTI, E_EFF, E_FORTUNE, E_UNBREAK, E_PROT, E_THORNS, E_WARMTH, E_REGEN, NENCH };
static const char *ENAME[NENCH] = {"", "Ostrość", "Podpalenie", "Mróz", "Wampiryzm", "Moc", "Płonące strzały", "Wielostrzał", "Wydajność",
                                   "Szczęście", "Niezniszczalność", "Ochrona", "Ciernie", "Ciepło", "Regeneracja"};
static const char *EDESC[NENCH] = {"", "+15% obrażeń za poziom", "podpala trafionych wrogów", "spowalnia trafionych wrogów", "leczy cię przy każdym trafieniu",
                                   "+20% obrażeń strzał za poziom", "strzały podpalają wrogów", "wystrzeliwuje dodatkowe strzały", "szybsze kopanie i ścinanie",
                                   "więcej surowców z rud i drzew", "przedmiot wolniej się zużywa", "+4% obrony za poziom", "rani wrogów, którzy cię biją",
                                   "grzeje w zimnie", "powoli leczy rany"};
static const char *ROMAN[4] = {"", "I", "II", "III"};
static int enchType(const Slot *s) { return s->ench & 31; }
static int enchLvl(const Slot *s) { int l = s->ench >> 5; return l < 1 ? 1 : l > 3 ? 3 : l; }
static int enchOf(const Slot *s, int e) { return s->item && enchType(s) == e ? enchLvl(s) : 0; }
static int enchCat(int it) {
    int t = IT[it].tool;
    if (t == T_SWORD || t == T_SPEAR) return 1;
    if (t == T_BOW) return 2;
    if (t == T_PICK || t == T_AXE || t == T_SHOVEL || t == T_HOE) return 3;
    if (t == T_ARMOR) return 4;
    return 0;
}
static const int ECAT[5][4] = {{0}, {E_SHARP, E_FIRE, E_FROST, E_LEECH}, {E_POWER, E_FLAME, E_MULTI, E_UNBREAK}, {E_EFF, E_FORTUNE, E_UNBREAK, E_SHARP}, {E_PROT, E_THORNS, E_WARMTH, E_REGEN}};
static void setEnch(Slot *s, int e, int l) { s->ench = e ? (uint8_t)(e | (l << 5)) : 0; }
static void lootEnchant(Slot *s) { int c = enchCat(s->item); if (!c || frand() > 0.5f) return; setEnch(s, ECAT[c][rnd() % 4], frand() < 0.7f ? 1 : 2); }
static int slotMaxDur(const Slot *s) { int m = maxDur(s->item); return m ? m + m * s->lvl / 5 : 0; }
static float armorDefS(const Slot *s) { if (!s->item) return 0; float d = armorDef(s->item) + 0.03f * s->lvl + 0.04f * enchOf(s, E_PROT); return d > 0.9f ? 0.9f : d; }
static void slotName(const Slot *s, char *out, int n) {
    if (s->lvl) snprintf(out, n, "%s +%d", IT[s->item].name, s->lvl); else snprintf(out, n, "%s", IT[s->item].name);
}
static int upgradeable(int it) { int t = IT[it].tool; return t == T_SWORD || t == T_SPEAR || t == T_AXE || t == T_PICK || t == T_BOW || t == T_ARMOR || t == T_SHOVEL; }

/* ---------------- levels & skills ---------------- */
static const char *SKNAME[NSK] = {"Zdrowie", "Siła", "Łucznictwo", "Górnictwo", "Przetrwanie", "Szczęście"};
static const char *SKDESC[NSK] = {"+10 maks. zdrowia za poziom", "+8% obrażeń w walce wręcz", "+12% obrażeń z łuku, szybszy strzał",
                                  "+15% szybsze kopanie i ścinanie", "-10% głodu, pragnienia i zimna", "+6% szansy na podwójne łupy"};
static const uint32_t SKCOL[NSK] = {0xff6060, 0xff9030, 0x90e060, 0xc0c0c0, 0x60c0ff, 0x40e080};
static int xpNeed(int lvl) { return 50 + (lvl - 1) * 45 + (lvl - 1) * (lvl - 1) * 2; }   /* 6.2: ~1.8x slower leveling */
static float maxHp(void) { return 100 + 10 * S.skill[SK_HP]; }
static void gainXPQuiet(int n) {
    if (S.level < 1) S.level = 1;
    S.xp += n;
    while (S.xp >= xpNeed(S.level) && S.level < 99) { S.xp -= xpNeed(S.level); S.level++; S.skillPts += 1 + (S.level % 5 == 0); }
}
static void gainXP(int n, float x, float y) {
    if (n <= 0 || S.creative) return;
    int L = S.level; gainXPQuiet(n);
    char b[16]; snprintf(b, 16, "+%d XP", n); popup(x, y - 0.6f, b, 0x90ff60);
    if (S.level > L) {
        char m[96]; snprintf(m, sizeof m, "AWANS! Poziom %d - masz %d pkt umiejętności (klawisz K)", S.level, S.skillPts);
        setMsgC(m, 0x90ff60); sfx_play(SFX_QUEST, 0.9f, 1.3f); burst(S.px, S.py - 0.5f, 0x90ff60, 30, 4); levelFlash = 2;
    }
}
static int luckRoll(void) { return frand() < 0.06f * S.skill[SK_LUCK] + (S.eff[EF_BLESS] > 0 ? 0.1f : 0); }

/* ---------------- achievements ---------------- */
typedef struct { const char *name, *desc; } Ach;
static const Ach ACH[] = {
    {"Pierwsze drewno", "Zbierz 5 drewna"}, {"Epoka kamienia", "Zrób kamienny kilof"}, {"Gorąca kolacja", "Upiecz mięso"},
    {"Przetrwać noc", "Dożyj drugiego dnia"}, {"Odkrywca", "Odkryj 5 budowli"}, {"Kartograf", "Znajdź jedyną mapę świata"},
    {"Grotołaz", "Zejdź do jaskini"}, {"Głębiny", "Wykop rubin"}, {"Fioletowy blask", "Wykop ametyst"},
    {"Zaklinacz", "Zaklnij przedmiot"}, {"Mistrz kowalstwa", "Ulepsz przedmiot do +3"}, {"Bohater wioski", "Obroń wioskę przed napadem"},
    {"Pomocna dłoń", "Wykonaj 3 zadania mieszkańców"}, {"Na bezludnej wyspie", "Odkryj wyspę skarbów"}, {"Jeździec", "Pojeździj na koniu"},
    {"Pogromca lodu", "Pokonaj Lodowego Golema"}, {"Królobójca", "Pokonaj Króla Zombie"}, {"Pajęcza zguba", "Pokonaj Królową Pająków"},
    {"Smokobójca", "Pokonaj Smoka"}, {"Doświadczony", "Osiągnij 10. poziom"}, {"Weteran", "Osiągnij 25. poziom"},
    {"Mistrz", "Rozwiń umiejętność do 5"}, {"Przetrwać zimę", "Dożyj 25. dnia"}, {"Łowca", "Pokonaj 100 wrogów"},
    {"Górnik", "Wykop 300 skał i rud"}, {"Bogacz", "Zdobądź łącznie 50 szmaragdów"}, {"Alchemik", "Wypij 10 mikstur"},
    {"Wojownik areny", "Pokonaj gracza w PvP"}, {"Rolnik", "Zbierz 40 plonów"}, {"Żeglarz", "Przepłyń łódką 300 kratek"},
    /* 5.9 */
    {"Elitarny łowca", "Pokonaj elitarnego potwora"}, {"Pogromca elit", "Pokonaj 25 elitarnych potworów"},
    {"Obrońca bazy", "Odeprzyj najazd na swoją bazę"}, {"Twierdza", "Odeprzyj 5 najazdów na bazę"},
    {"Przyjaciel wioski", "Zdobądź reputację Przyjaciel"}, {"Bohater ludu", "Zdobądź reputację Bohater"},
    {"Kurier", "Zanieś wieści do innej wioski"}, {"Założyciel", "Postaw Dzwon osady"}, {"Burmistrz", "Miej 5 mieszkańców w osadzie"},
    {"Podróżnik", "Przejdź 20 000 kratek"}, {"Łowca przygód", "Odkryj 50 budowli"}, {"Skarbnik", "Zdobądź łącznie 250 szmaragdów"},
    {"Stulecie", "Dożyj 100. dnia"}, {"Legenda", "Osiągnij 50. poziom"},
};
#define NACH ((int)(sizeof(ACH) / sizeof(ACH[0])))
static float achBannerT; static int achBannerI;
static int achHas(int i) { return S.ach[i >> 5] >> (i & 31) & 1; }
static int achCount(void) { int n = 0; for (int i = 0; i < NACH; i++) n += achHas(i); return n; }
static void achUnlock(int i) {
    if (i < 0 || i >= NACH || achHas(i)) return;
    S.ach[i >> 5] |= 1u << (i & 31);
    achBannerT = 4; achBannerI = i; sfx_play(SFX_DISCOVER, 0.9f, 1.4f);
    gainXP(25, S.px, S.py - 0.6f);
    if (netMode != NM_NONE) { char b[96]; snprintf(b, sizeof b, "zdobył osiągnięcie: %s", ACH[i].name); netChatSend(b); }
}
static void achCheck(void) {
    if (S.creative) return;
    int maxSk = 0; for (int k = 0; k < NSK; k++) if (S.skill[k] > maxSk) maxSk = S.skill[k];
    int c[] = {
        S.stat[ST_WOOD] >= 5, S.crafted[I_PICK2] || S.crafted[I_PICK3], S.crafted[I_COOKED] || S.crafted[I_COOKCHICK], S.day >= 2,
        S.stat[ST_STRUCTS] >= 5, countItem(I_MAP) > 0, S.stat[ST_CAVES] >= 1, S.stat[ST_RUBY] >= 1, S.stat[ST_AMETHYST] >= 1,
        S.stat[ST_ENCHANTS] >= 1, S.stat[ST_MAXUPG] >= 3, S.stat[ST_RAIDS] >= 1, S.stat[ST_VQUESTS] >= 3, S.stat[ST_ISLANDS] >= 1,
        S.stat[ST_RIDES] >= 1, S.stat[ST_B_ICE] >= 1, S.stat[ST_B_KING] >= 1 || S.stat[ST_BOSS] >= 1, S.stat[ST_B_QUEEN] >= 1, S.stat[ST_B_DRAGON] >= 1,
        S.level >= 10, S.level >= 25, maxSk >= 5, S.day >= 25, S.stat[ST_KILLS] >= 100, S.stat[ST_MINED] >= 300, S.stat[ST_EMERALD] >= 50,
        S.stat[ST_POTIONS] >= 10, S.stat[ST_PVPKILLS] >= 1, S.stat[ST_CROPS] >= 40, S.stat[ST_SAIL] >= 300,
    };
    for (int i = 0; i < NACH && i < (int)(sizeof c / sizeof c[0]); i++) if (c[i]) achUnlock(i);
    for (int k = 0; k < 14; k++) if (v11AchCond(k)) achUnlock(30 + k);
}

static void makeEliteFwd(Mob *m);
/* ---------------- projectiles ---------------- */
static void netSendProj(int a);
static void enemyShot(float x, float y, float tx, float ty, float speed, float dmg, int kind) {
    shootArrow(x, y, tx, ty, speed, dmg * DIFF_DMG[S.diff], 1);
    arrows[lastArrow].kind = kind; arrows[lastArrow].t = kind == PJ_ARROW ? 1.2f : 1.8f;
    if (netMode == NM_HOST) netSendProj(lastArrow);
}

/* ---------------- bosses ---------------- */
static int anyBoss(void) { for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type && isBoss(S.mob[i].type)) return S.mob[i].type; return 0; }
static Mob *spawnBossT(int type, float x, float y) {
    Mob *b = spawnMob(type, x, y);
    if (b) {
        int players = 1; if (netMode == NM_HOST) for (int i = 1; i < MAXP; i++) if (NP[i].active) players++;
        b->hp = MI[type].hp * (1 + 0.5f * (players - 1)) * (S.diff == 2 ? 1.25f : S.diff == 0 ? 0.8f : 1);
        b->hx = b->hp; b->scared = 6; b->wt = 4; b->atk = 0; b->t1 = 3; b->t2 = 6;
    }
    return b;
}
static Mob *spawnBoss(float x, float y) { return spawnBossT(M_BOSS, x, y); }
static void bossSlamHit(Mob *m, float radius, float dmg, int eff) {
    shake = 0.5f; sfxAt(SFX_THUNDER, m->x, m->y, 0.9f, 1.4f); sfxAt(SFX_BREAKSTONE, m->x, m->y, 1.0f, 0.6f);
    uint32_t col = m->type == M_ICEGOLEM ? 0xc8e8ff : 0x8a6a4a;
    addRing(m->x, m->y, radius, 0.6f, m->type == M_ICEGOLEM ? 0x80d0ff : 0xff6040); addRing(m->x, m->y, radius * 0.6f, 0.45f, 0xffffff);
    for (int k = 0; k < 40; k++) { float a = k * 0.157f; burst(m->x + cosf(a) * radius, m->y + sinf(a) * radius, col, 1, 2); }
    for (int p = 0; p < MAXP; p++) {
        float qx, qy; int alive;
        if (p == myId) { qx = S.px; qy = S.py; alive = playerDeadT <= 0; } else { if (netMode != NM_HOST || !NP[p].active) continue; qx = NP[p].x; qy = NP[p].y; alive = NP[p].hp > 0; }
        if (alive && hypotf(qx - m->x, qy - m->y) < radius) netDamage(p, dmg * DIFF_DMG[S.diff], m->x, m->y, eff);
    }
}
static void bossSummon(Mob *m, int type, int n) {
    if (countKind(K_HOSTILE) >= 30) return;
    for (int k = 0; k < n; k++) { Mob *z = spawnMob(type, m->x + frand() * 3 - 1.5f, m->y + frand() * 3 - 1.5f); if (z) burst(z->x, z->y, 0x6a2a8a, 10, 3); }
}
/* returns 1 when it already moved the boss itself */
static int bossTick(Mob *m, float dt, int npid, float npx, float npy, float dist, float *mx, float *my, float *sp) {
    if (npid < 0) return 0;
    if (m->type == M_ABYSSLORD) return abyssLordTick(m, dt, npid, npx, npy, dist, mx, my, sp);
    float maxhp = m->hx > 0 ? m->hx : MI[m->type].hp;
    int p2 = m->hp < maxhp * 0.5f;
    float dx = npx - m->x, dy = npy - m->y;
    if (p2) { *sp *= 1.3f; if (rnd() % 4 == 0) burst(m->x + frand() * 2 - 1, m->y - frand() * 2 * MI[m->type].scale, m->type == M_ICEGOLEM ? 0x80c0ff : m->type == M_DRAGON ? 0xff7020 : 0x9a40d0, 1, 1); }
    if (m->type == M_BOSS || m->type == M_ICEGOLEM) {
        if (m->atk > 0) {
            m->atk -= dt; *mx = *my = 0;
            if (m->atk <= 0) { m->atk = 0; if (m->type == M_BOSS) bossSlamHit(m, 3.8f, p2 ? 30 : 22, 0); else bossSlamHit(m, 3.6f, p2 ? 26 : 20, 2); }
            return 0;
        }
        m->scared -= dt;
        if (m->scared <= 0) {
            m->scared = m->type == M_BOSS ? (p2 ? 4.5f : 7.0f) : (p2 ? 5.5f : 8.0f); m->atk = m->type == M_BOSS ? 1.0f : 1.2f;
            sfxAt(SFX_ROAR, m->x, m->y, 0.8f, m->type == M_BOSS ? 1.2f : 0.7f);
        }
        if (m->type == M_BOSS) {
            m->wt -= dt;
            if (m->wt <= 0 && dist > 3 && dist < 14) { m->wt = p2 ? 6 : 10; m->vx = dx / dist * 11; m->vy = dy / dist * 11; sfxAt(SFX_GROWL, m->x, m->y, 0.9f, 0.6f); }
            if (frand() < dt / (p2 ? 3.5f : 7)) bossSummon(m, frand() < 0.5f ? M_ZOMBIE : M_RUNNER, 1);
        } else {
            m->t1 -= dt;
            if (m->t1 <= 0) {   /* ice shard nova */
                m->t1 = p2 ? 3.2f : 5.0f; int n = p2 ? 14 : 9; float off = frand();
                for (int k = 0; k < n; k++) { float a = off + k * 6.283f / n; enemyShot(m->x, m->y - 0.8f, m->x + cosf(a), m->y - 0.8f + sinf(a), 7.5f, 10, PJ_ICE); }
                sfxAt(SFX_BREAKSTONE, m->x, m->y, 0.8f, 1.6f);
            }
            if (p2) { m->t2 -= dt; if (m->t2 <= 0) { m->t2 = 9; bossSummon(m, M_ICEZOMBIE, 2); } }
        }
        return 0;
    }
    if (m->type == M_SPIDERQ) {
        m->t1 -= dt;
        if (m->t1 <= 0 && dist < 14) {
            m->t1 = p2 ? 1.8f : 2.6f; float a0 = atan2f(dy, dx);
            for (int k = -1; k <= 1; k++) { float a = a0 + k * 0.28f; enemyShot(m->x, m->y - 0.6f, m->x + cosf(a), m->y - 0.6f + sinf(a), 9, 7, PJ_WEB); }
            sfxAt(SFX_HISS, m->x, m->y, 0.9f, 0.8f);
        }
        m->wt -= dt;
        if (m->wt <= 0 && dist > 3 && dist < 12) { m->wt = p2 ? 4.5f : 7; m->vx = dx / dist * 14; m->vy = dy / dist * 14; sfxAt(SFX_HISS, m->x, m->y, 1.0f, 0.6f); }
        m->t2 -= dt;
        if (m->t2 <= 0) { m->t2 = p2 ? 4 : 7; bossSummon(m, M_CAVESPIDER, p2 ? 3 : 2); }
        return 0;
    }
    if (m->type == M_DRAGON) {
        /* flying: keep a distance and circle around the target */
        float want = 4.2f, l = dist + 0.001f;
        float ax = dx / l, ay = dy / l, tx = -ay, ty = ax;
        float side = (int)(gtime / 4 + m->seed) & 1 ? 1 : -1;
        float tmx = (l > want ? ax : l < want - 1.5f ? -ax : 0) + tx * side * 0.8f, tmy = (l > want ? ay : l < want - 1.5f ? -ay : 0) + ty * side * 0.8f;
        if (m->wt > 7.5f) { tmx = ax * 3; tmy = ay * 3; }                       /* diving */
        float spd = MI[M_DRAGON].speed * (p2 ? 1.3f : 1);
        float nx = m->x + tmx * spd * dt + m->vx * dt, ny = m->y + tmy * spd * dt + m->vy * dt;
        m->vx *= powf(0.05f, dt); m->vy *= powf(0.05f, dt);
        if (nx > 3 && nx < WW - 3) m->x = nx;
        if (ny > 3 && ny < SURF - 3) m->y = ny;
        if (tmx) m->face = tmx < 0;
        m->anim += dt * 6;
        m->t1 -= dt;
        if (m->t1 <= 0 && dist < 13) {   /* fire breath cone */
            m->t1 = p2 ? 2.4f : 3.4f; float a0 = atan2f(dy, dx); int n = p2 ? 9 : 7;
            for (int k = 0; k < n; k++) { float a = a0 + (k - (n - 1) / 2.f) * 0.11f; enemyShot(m->x, m->y - 1.2f, m->x + cosf(a), m->y - 1.2f + sinf(a), 8.5f + (k & 1), 14, PJ_FIRE); }
            sfxAt(SFX_ROAR, m->x, m->y, 0.9f, 0.55f);
            burst(m->x + cosf(a0) * 1.2f, m->y - 1.6f + sinf(a0) * 0.8f, 0xff8020, 18, 4); burst(m->x + cosf(a0) * 1.2f, m->y - 1.6f, 0x605050, 8, 2);
        }
        if (p2) { m->scared -= dt; if (m->scared <= 0) { m->scared = 6.5f; for (int k = 0; k < 16; k++) { float a = k * 0.3927f; enemyShot(m->x, m->y - 1, m->x + cosf(a), m->y - 1 + sinf(a), 6.5f, 12, PJ_FIRE); } shake = 0.4f; } }
        m->wt -= dt;
        if (m->wt <= 0) { m->wt = p2 ? 7 : 10; m->wt += 1.5f; sfxAt(SFX_GROWL, m->x, m->y, 1.0f, 0.5f); } /* wt>7.5 => dive window */
        /* contact damage while diving */
        if (dist < 2.2f && m->cd <= 0) { m->cd = 1.1f; netDamage(npid, MI[M_DRAGON].dmg * 0.7f * DIFF_DMG[S.diff], m->x, m->y, 4); }
        return 1;
    }
    return 0;
}

/* ---------------- kills, XP, quests ---------------- */
static int bossFlag(int t) { return t == M_ICEGOLEM ? 1 : t == M_BOSS ? 2 : t == M_SPIDERQ ? 3 : t == M_DRAGON ? 4 : 0; }
static void vqOnKill(void);
static void applyRemoteXP(int xp, int flags, float x, float y) {
    gainXP(xp, x, y);
    if (flags & 1) { S.stat[ST_KILLS]++; vqOnKill(); }
    int b = (flags >> 1) & 7;
    if (b == 1) S.stat[ST_B_ICE]++; else if (b == 2) { S.stat[ST_B_KING]++; S.stat[ST_BOSS]++; } else if (b == 3) S.stat[ST_B_QUEEN]++; else if (b == 4) S.stat[ST_B_DRAGON]++;
    if (flags & 16) S.stat[ST_RAIDS]++;
}
static void onMobKilled(Mob *m) {
    const MobInfo *I = &MI[m->type];
    if (isBoss(m->type) || m->type == M_WARDEN) { addRing(m->x, m->y, 7, 1.4f, bossColor(m->type)); addRing(m->x, m->y, 4, 1.0f, 0xffffff); burst(m->x, m->y - 1, bossColor(m->type), 60, 6); burst(m->x, m->y - 1, 0xffe080, 40, 5); shake = 0.8f; }
    v9OnKill(m);
    if (isBoss(m->type)) {
        int xp = m->type == M_DRAGON ? 1200 : m->type == M_SPIDERQ ? 600 : m->type == M_BOSS ? 500 : 350;
        int fl = bossFlag(m->type) << 1;
        /* every living player near the fight gets the kill */
        for (int p = 0; p < MAXP; p++) {
            if (p == myId) { if (playerDeadT <= 0 || hypotf(S.px - m->x, S.py - m->y) < 60) applyRemoteXP(xp, fl, m->x, m->y); continue; }
            if (netMode == NM_HOST && NP[p].active && hypotf(NP[p].x - m->x, NP[p].y - m->y) < 60) netGiveXP(p, xp, fl);
        }
        return;
    }
    int xp = 0, hostile = I->kind == K_HOSTILE || I->kind == K_NEUTRAL;
    if (I->kind == K_HOSTILE) { xp = (int)(mobMaxHp(m->type) / 4); if (xp < 2) xp = 2; if (m->flags & MF_RAID) xp += 4; }
    else if (I->kind == K_NEUTRAL) xp = 4;
    else if (I->kind == K_PASSIVE) xp = 1;
    if (netKiller == NK_WORLD) return;   /* spikes / towers / fire: no XP, the loot is on the ground */
    if (netKiller == myId || netMode != NM_HOST) { if (xp) gainXP(xp, m->x, m->y); if (hostile) { S.stat[ST_KILLS]++; vqOnKill(); } }
    else netGiveXP(netKiller, xp, hostile ? 1 : 0);
}

/* ---------------- villages ---------------- */
static const int VROLE[5] = {M_VILLAGER, M_VILLAGER, M_SMITH, M_FARMER, M_PRIEST};
static float villageTimer;
static int anyPlayerNear(float x, float y, float r) {
    if (playerDeadT <= 0 && hypotf(S.px - x, S.py - y) < r) return 1;
    if (netMode == NM_HOST) for (int p = 1; p < MAXP; p++) if (NP[p].active && NP[p].hp > 0 && hypotf(NP[p].x - x, NP[p].y - y) < r) return 1;
    return 0;
}
static void villageKeeper(float dt) {
    villageTimer -= dt; if (villageTimer > 0) return; villageTimer = 1.5f;
    for (int k = 0; k < S.nst; k++) {
        Struct *v = &S.st[k]; if (v->type != SR_VILLAGE) continue;
        if (v->t > 0) { v->t -= 1.5f; continue; }
        if (!anyPlayerNear(v->x, v->y, 48)) continue;
        int have[5] = {0};
        for (int i = 0; i < MAXMOB; i++) { Mob *m = &S.mob[i]; if (villageMember(m, k))
            for (int r = 0; r < 5; r++) if (VROLE[r] == m->type && !have[r]) { have[r] = 1; break; } }
        for (int r = 0; r < 5; r++) if (!have[r]) {
            float x = v->x + (r - 2) * 2.5f + 0.5f, y = v->y + (r & 1 ? -2.5f : 2.5f) + 0.5f;
            if (!boxFree(x, y, 0.3f, 1)) { x = v->x + 0.5f; y = v->y + 0.5f; }
            Mob *m = spawnMob(VROLE[r], x, y);
            if (m) { m->home = 1; m->hx = v->x + 0.5f; m->hy = v->y + 0.5f; m->seed = (uint8_t)(rnd() & 255); }
            break;
        }
    }
}
static int villageOf(float x, float y) {
    for (int k = 0; k < S.nst; k++) if (S.st[k].type == SR_VILLAGE && hypotf(S.st[k].x - x, S.st[k].y - y) < 22) return k;
    return -1;
}
static void broadcastChat(const char *t, uint32_t c) {
    setMsgC(t, c); chatAdd(t, c);
    if (netMode == NM_HOST) { WBuf b; wb_init(&b, MSG_CHAT); wb_u8(&b, 255); wb_put(&b, t, (int)strlen(t) + 1); netBroadcast(&b, 1, -1); }
}
static void raidStart(int k) {
    Struct *v = &S.st[k]; S.raidOn = 1; S.raidVillage = k;
    int n = 6 + (S.day < 24 ? S.day : 24) / 2;
    for (int i = 0; i < n; i++) {
        for (int tries = 0; tries < 20; tries++) {
            float a = frand() * 6.283f, d = 18 + frand() * 5, x = v->x + cosf(a) * d, y = v->y + sinf(a) * d;
            if (!inW((int)x, (int)y) || !boxFree(x, y, 0.3f, 1)) continue;
            float r = frand(); int t = M_ZOMBIE;
            if (S.day >= 8 && r < 0.12f) t = M_BRUTE; else if (r < 0.35f) t = M_SKELETON; else if (r < 0.55f) t = M_RUNNER;
            Mob *m = spawnMob(t, x, y); if (m) { m->flags |= MF_RAID; m->home = 1; m->hx = v->x + 0.5f; m->hy = v->y + 0.5f; if (frand() < 0.08f) makeEliteFwd(m); }
            break;
        }
    }
    broadcastChat("NAPAD NA WIOSKĘ! Obroń mieszkańców przed hordą!", 0xff6040);
    sfx_play(SFX_ROAR, 1.0f, 0.8f);
}
static void raidTick(float dt) {
    if (netMode == NM_CLIENT) return;
    if (S.raidT > 0) S.raidT -= dt;
    if (!S.raidOn) {
        if (S.raidT > 0 || !(S.time > 0.70f && S.time < 0.74f)) return;
        S.raidT = 260;
        for (int k = 0; k < S.nst; k++) if (S.st[k].type == SR_VILLAGE && anyPlayerNear(S.st[k].x, S.st[k].y, 36)) { if (frand() < 0.45f) raidStart(k); break; }
        return;
    }
    int left = 0; for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type && (S.mob[i].flags & MF_RAID) && S.mob[i].pad1 != BRAID_MARK) left++;
    if (left) return;
    S.raidOn = 0;
    Struct *v = &S.st[S.raidVillage];
    int villagers = 0; for (int i = 0; i < MAXMOB; i++) if (villageMember(&S.mob[i], S.raidVillage)) villagers++;
    if (!anyPlayerNear(v->x, v->y, 50)) return;
    if (!villagers) { broadcastChat("Napad się skończył, ale wioska straciła wszystkich mieszkańców...", 0xff9060); return; }
    broadcastChat("WIOSKA OBRONIONA! Mieszkańcy dziękują i dają nagrodę!", 0x90ff90);
    repGain(S.raidVillage, 15);
    int em = 6 + S.day / 3;
    for (int p = 0; p < MAXP; p++) {
        if (p == myId) { if (hypotf(S.px - v->x, S.py - v->y) < 50) { giveItem(I_EMERALD, em, S.px, S.py - 0.5f); applyRemoteXP(150, 16, S.px, S.py); } continue; }
        if (netMode == NM_HOST && NP[p].active && hypotf(NP[p].x - v->x, NP[p].y - v->y) < 50) { netGive(p, I_EMERALD, em, NP[p].x, NP[p].y); netGiveXP(p, 150, 16); }
    }
}

/* village quests (each player has their own) */
static const int VQBRING[][2] = {{I_WOOD, 30}, {I_STONE, 30}, {I_COOKED, 8}, {I_BREAD, 6}, {I_IRON, 8}, {I_LEATHER, 6}, {I_WOOL, 8},
                                 {I_FISH, 6}, {I_COAL, 12}, {I_PUMPKIN, 3}, {I_GLASS, 10}, {I_BRICK, 12}, {I_ARROW, 24}, {I_GOLD, 4}, {I_BAKEDPOTATO, 8}};
#define NVQB ((int)(sizeof(VQBRING) / sizeof(VQBRING[0])))
static char dlgText[200], dlgWho[32]; static float dlgT;
static void say(const char *who, const char *t) { snprintf(dlgWho, sizeof dlgWho, "%s", who); snprintf(dlgText, sizeof dlgText, "%s", t); dlgT = 7; }
static void vqOnKill(void) { if (S.vqType == 2 && S.vqHave < S.vqNeed) { S.vqHave++; if (S.vqHave == S.vqNeed) setMsgC("Zadanie wioski wykonane - wróć do mieszkańca!", 0x90ff90); } }
static void vqText(char *b, int n) {
    if (S.vqType == 1) snprintf(b, n, "Wioska: przynieś %d x %s (%d/%d)", S.vqNeed, IT[S.vqItem].name, countItem(S.vqItem) < S.vqNeed ? countItem(S.vqItem) : S.vqNeed, S.vqNeed);
    else if (S.vqType == 2) snprintf(b, n, "Wioska: pokonaj %d potworów (%d/%d)", S.vqNeed, S.vqHave, S.vqNeed);
    else if (S.vqType == 3) v11DeliveryText(b, n);
    else b[0] = 0;
}
static void villagerTalk(Mob *m) {
    char b[200], who[48];
    int vk = mobVillage(m), rp = repOf(vk);
    snprintf(who, sizeof who, "%s  [%s %d]", villagerName(m), repName(rp), rp);
    if (v11DeliveryTalk(m)) return;
    if (rp >= 100 && frand() < 0.15f) {
        static const int GIFT[6] = {I_BREAD, I_APPLEPIE, I_POT_HEAL, I_EMERALD, I_GOLD, I_CAKE};
        giveItem(GIFT[rnd() % 6], 1 + (int)(rnd() % 2), m->x, m->y - 0.5f); say(who, "Bohaterze! Weź to, w podzięce za wszystko, co dla nas robisz."); hearts(m->x, m->y); return;
    }
    if (S.vqType) {
        int done = S.vqType == 1 ? countItem(S.vqItem) >= S.vqNeed : S.vqHave >= S.vqNeed;
        if (!done) { vqText(b, sizeof b); say(who, b); return; }
        if (S.vqType == 1) removeItem(S.vqItem, S.vqNeed);
        if (rp >= 50) S.vqReward += S.vqReward / 2;   /* friends pay better */
        giveItem(I_EMERALD, S.vqReward, m->x, m->y - 0.5f); repGain(vk >= 0 ? vk : S.vqVillage, 6);
        if (frand() < 0.5f) giveItem(frand() < 0.5f ? I_POT_HEAL : I_ARROW, frand() < 0.5f ? 1 : 12, m->x, m->y - 0.8f);
        gainXP(45 + S.vqReward * 4, m->x, m->y); S.stat[ST_VQUESTS]++;
        say(who, "Dziękuję, bardzo nam pomogłeś! Weź nagrodę. Przyjdź jeszcze, jeśli chcesz pomóc."); sfx_play(SFX_QUEST, 0.8f, 1.1f);
        S.vqType = 0; return;
    }
    int tgt = frand() < 0.3f ? v11PickDeliveryTarget(vk) : -1;
    if (tgt >= 0) { S.vqType = 3; S.vqItem = tgt; S.vqNeed = 1; S.vqHave = 0; float d = hypotf(S.st[tgt].x - m->x, S.st[tgt].y - m->y); S.vqReward = 6 + (int)(d / 60);
        S.vqVillage = vk; v11DeliveryText(b, sizeof b); char t[200]; snprintf(t, sizeof t, "Mam pilne wieści dla sąsiadów - %s. Nagroda: %d szmaragdów.", b + 8, S.vqReward);
        say(who, t); sfx_play(SFX_TRADER, 0.7f, 1.2f); return; }
    if (frand() < 0.4f) { S.vqType = 2; S.vqNeed = 6 + (int)(rnd() % 8); S.vqHave = 0; S.vqReward = 3 + S.vqNeed / 3;
        snprintf(b, sizeof b, "Potwory nie dają nam spać! Pokonaj %d z nich, a dostaniesz %d szmaragdów.", S.vqNeed, S.vqReward); }
    else { int k = (int)(rnd() % NVQB); S.vqType = 1; S.vqItem = VQBRING[k][0]; S.vqNeed = VQBRING[k][1]; S.vqHave = 0; S.vqReward = 3 + (int)(rnd() % 4);
        snprintf(b, sizeof b, "Potrzebujemy: %d x %s. Przynieś to, a zapłacę %d szmaragdami.", S.vqNeed, IT[S.vqItem].name, S.vqReward); }
    S.vqVillage = vk >= 0 ? vk : villageOf(m->x, m->y);
    say(who, b); sfx_play(SFX_TRADER, 0.7f, 1.2f);
}

/* ---------------- horse & boat ---------------- */
static void mountHorse(Mob *h) {
    S.riding = 1; S.horseSeed = h->seed; S.stat[ST_RIDES]++;
    if (netMode == NM_CLIENT) netMobAct(MA_MOUNT, (int)(h - S.mob), 0, 0); else h->type = 0;
    S.px = h->x; S.py = h->y; sfx_play(SFX_TAME, 0.8f, 0.8f); burst(S.px, S.py - 0.3f, 0x9a6436, 10, 2);
    setMsgC("Jedziesz na koniu! F - zsiądź", 0xffe080);
}
static void dismountHorse(void) {
    if (!S.riding) return;
    S.riding = 0;
    if (netMode == NM_CLIENT) netMobAct(MA_HORSE, 0, S.px, S.py);
    else { Mob *h = spawnMob(M_HORSE, S.px, S.py); if (h) { h->tame = 1; h->seed = (uint8_t)S.horseSeed; } }
    float x, y; if (!boxFree(S.px + 1, S.py, 0.3f, 0) && nearestWalkable(S.px, S.py, &x, &y)) { S.px = x; S.py = y; } else if (boxFree(S.px + 1, S.py, 0.3f, 0)) S.px += 1;
}
static int playerOnWater(void) { int x = (int)S.px, y = (int)S.py; return inW(x, y) && isWaterG(S.ground[y][x]) && !(iceNow && y < SURF && S.ground[y][x] == G_WATER); }

/* ---------------- cave travel ---------------- */
static void caveTravel(void) {
    if (S.caveCd > 0) return;
    int tx = (int)S.px, ty = (int)S.py; if (!inW(tx, ty)) return;
    int o = S.obj[ty][tx];
    if (o == O_CAVEDOWN && ty + CAVE0 < WH) {
        if (S.riding) dismountHorse();
        S.px = tx + 0.5f; S.py = ty + CAVE0 + 1.5f; S.caveCd = 1.2f;
        if (!S.stat[ST_CAVES]) setMsgC("Jesteś w jaskini! Jest tu ciemno - trzymaj pochodnię lub latarnię. Drabina prowadzi na górę.", 0xd0b0ff);
        else setMsgC("Schodzisz do jaskini...", 0xd0b0ff);
        S.stat[ST_CAVES]++; sfx_play(SFX_STEP_STONE, 0.9f, 0.7f); fish.on = 0;
    } else if (o == O_CAVEUP && ty >= CAVE0) {
        S.px = tx + 0.5f; S.py = ty - CAVE0 + 1.5f; S.caveCd = 1.2f;
        if (!boxFree(S.px, S.py, 0.3f, 0)) { float x, y; if (nearestWalkable(S.px, S.py, &x, &y)) { S.px = x; S.py = y; } }
        setMsgC("Wychodzisz na powierzchnię.", 0xfff0a0); sfx_play(SFX_STEP_WOOD, 0.9f, 0.9f);
    }
}

/* ---------------- boss summoning ---------------- */
static int trySummon(int item) {
    int g = S.ground[(int)S.py][(int)S.px], cave = inCaveY(S.py);
    int type = item == I_TOTEMICE ? M_ICEGOLEM : item == I_BAIT ? M_SPIDERQ : item == I_DRAGONEGG ? M_DRAGON : 0;
    if (!type) return 0;
    if (anyBoss()) { setMsg("Najpierw pokonaj bossa, który już tu jest!"); return 1; }
    if (type == M_ICEGOLEM && (cave || g != G_SNOW)) { setMsg("Lodowy totem działa tylko w tajdze (na śniegu)."); return 1; }
    if (type == M_SPIDERQ && !cave) { setMsg("Przynętę trzeba użyć w jaskini."); return 1; }
    if (type == M_DRAGON && (cave || !(g == G_STONE || g == G_DESERT))) { setMsg("Smocze jajo działa tylko w górach albo na pustyni."); return 1; }
    if (type == M_DRAGON && !isNight()) { setMsg("Smok przylatuje tylko w nocy."); return 1; }
    float bx = S.px + 4, by = S.py; if (type != M_DRAGON && !boxFree(bx, by, 0.45f, 1)) { bx = S.px - 4; if (!boxFree(bx, by, 0.45f, 1)) { bx = S.px; by = S.py - 4; } }
    useOne(selSlot());
    if (netMode == NM_CLIENT) netMobAct(MA_BOSS, type, bx, by); else spawnBossT(type, bx, by);
    shake = 0.7f; burst(bx, by, type == M_DRAGON ? 0xff6020 : type == M_ICEGOLEM ? 0xc8e8ff : 0x6a2a8a, 50, 5);
    addRing(bx, by, 6, 1.2f, bossColor(type)); addRing(bx, by, 3.5f, 0.8f, 0xffffff);
    char b[64]; snprintf(b, sizeof b, "%s NADCHODZI!", MI[type].name); setMsgC(b, 0xff6060);
    sfx_play(SFX_BOSSAPPEAR, 1.0f, type == M_DRAGON ? 0.8f : 1); sfx_play(SFX_ROAR, 0.9f, type == M_DRAGON ? 0.5f : 0.8f);
    return 1;
}

/* armour reactions when a mob hits a player (host side) */
static void armorReact(Mob *m, int pid, float dmg) {
    int armor, ench;
    if (pid == myId) { armor = S.armor.item; ench = S.armor.ench; }
    else if (pid > 0 && pid < MAXP) { armor = NP[pid].armor; ench = NP[pid].armorEnch; }
    else return;
    if (armor == I_ARMORICE) { m->slow = 3; burst(m->x, m->y - 0.5f, 0xc8e8ff, 4, 2); }
    Slot t; memset(&t, 0, sizeof t); t.item = armor; t.ench = ench;
    int th = enchOf(&t, E_THORNS);
    if (th && m->type) { int k = netKiller; netKiller = pid; hurtMob(m, dmg * 0.2f * th + 2, m->x - S.px, m->y - S.py); netKiller = k; }
}

/* ---------------- PvP ---------------- */
static int remotePlayerAt(float wx, float wy, float reach) {
    for (int p = 0; p < MAXP; p++) {
        if (p == myId || !NP[p].active || NP[p].hp <= 0) continue;
        if (hypotf(NP[p].x - wx, NP[p].y - 0.5f - wy) < 0.9f && hypotf(NP[p].x - S.px, NP[p].y - S.py) < reach) return p;
    }
    return -1;
}
static void pvpAttack(int p, float dmg) {
    burst(NP[p].x, NP[p].y - 0.5f, 0xc02020, 6, 3);
    char b[16]; snprintf(b, 16, "%d", (int)ceilf(dmg * 0.6f)); popup(NP[p].x, NP[p].y - 1.1f, b, 0xffd060);
    sfxAt(SFX_HIT, NP[p].x, NP[p].y, 0.8f, pv());
    if (netMode == NM_HOST) { netAttacker = myId; netDamage(p, dmg * 0.6f, S.px, S.py, 0); netAttacker = 255; }
    else { WBuf w; wb_init(&w, MSG_PVPHIT); wb_u8(&w, p); wb_f32(&w, dmg); netSendTo(0, &w, 1); }
}
/* give a whole slot (keeps enchantments / upgrades) to the local player */
static void giveSlotLocal(const Slot *s, float x, float y) {
    if (!s->item) return;
    if (s->ench || s->lvl) {
        for (int i = 0; i < NINV; i++) if (!INV(i).item) { INV(i) = *s; popup(x, y - 0.6f, IT[s->item].name, 0xd0a0ff); sfx_play(SFX_PICKUP, 0.55f, 1); return; }
        setMsgC("Ekwipunek pełny - przedmiot leży na ziemi.", 0xff8080); dropAdd(s, S.px, S.py); return;
    }
    int left = addItemDur(s->item, s->cnt, s->dur);
    if (left < s->cnt) { char b[48]; snprintf(b, 48, "+%d %s", s->cnt - left, IT[s->item].name); popup(x, y - 0.6f, b, 0xffffff); sfx_play(SFX_PICKUP, 0.55f, pv()); }
    if (left) { setMsgC("Ekwipunek pełny - reszta leży na ziemi.", 0xff8080); dropItemN(s->item, left, s->dur, S.px, S.py); }
}
