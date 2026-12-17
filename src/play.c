/* player actions, crafting logic, quests, world simulation */

static float toolMult(int tool, int *tier) {
    Slot *s = selSlot(); *tier = 0;
    float sk = 1 + 0.15f * (S.skill[SK_MINE] > 10 ? 10 : S.skill[SK_MINE]);
    if (s->item && IT[s->item].tool == tool) { *tier = IT[s->item].tier; if (*tier > 5) *tier = 5;
        int lv = s->lvl > 10 ? 10 : s->lvl; float m = (float[]){1, 2.2f, 3.2f, 4.6f, 6.5f, 8.5f}[*tier] * (1 + 0.25f * enchOf(s, E_EFF) + 0.1f * lv) * sk;
        return m > 16 ? 16 : m; }
    return sk;
}
static void wearTool(void) {
    Slot *s = selSlot();
    if (s->item && IT[s->item].tool && IT[s->item].tool != T_ARMOR) {
        if (enchOf(s, E_UNBREAK) && frand() < 0.3f * enchOf(s, E_UNBREAK)) return;
        if (s->dur > 0) s->dur--;
        if (s->dur == 0) { char b[64]; snprintf(b, 64, "%s - zniszczone!", IT[s->item].name); setMsgC(b, 0xff8080); s->item = 0; s->cnt = 0; }
    }
}
static const char *pickName(int tier) { return tier >= 5 ? "Rubinowy kilof" : tier >= 4 ? "Diamentowy kilof" : tier >= 3 ? "Żelazny kilof" : tier >= 2 ? "Kamienny kilof" : "Drewniany kilof"; }

static Mob *mobAtMouse(float wx, float wy) {
    Mob *best = 0; float bd = 0.8f;
    for (int i = 0; i < MAXMOB; i++) {
        Mob *m = &S.mob[i]; if (!m->type) continue;
        float sc = MI[m->type].scale;
        float d = hypotf(m->x - wx, (m->y - 0.4f * sc) - wy) / sc;
        if (d < bd) { bd = d; best = m; }
    }
    return best;
}

/* ---------------- stations ---------------- */
static int nearObj(int o, float r) {
    int ptx = (int)S.px, pty = (int)S.py, ri = (int)ceilf(r);
    for (int j = -ri; j <= ri; j++) for (int i = -ri; i <= ri; i++)
        if (inW(ptx + i, pty + j) && S.obj[pty + j][ptx + i] == o && hypotf(ptx + i + 0.5f - S.px, pty + j + 0.5f - S.py) <= r + 0.5f) return 1;
    return 0;
}
static int stationOk(int st) {
    if (st == ST_HAND) return 1;
    if (st == ST_BENCH) return nearObj(O_WORKBENCH, 3.5f);
    if (st == ST_FURNACE) return nearObj(O_FURNACE, 3.5f);
    if (st == ST_CAULDRON) return nearObj(O_CAULDRON, 3.5f);
    if (st == ST_STOVE) return nearObj(O_STOVE, 3.5f);
    return nearObj(O_FURNACE, 3.5f) || nearObj(O_CAMPFIRE, 3.5f) || nearObj(O_FIREPLACE, 3.5f);
}
static int hasMats(const Recipe *r) {
    for (int k = 0; k < 4; k++) if (r->in[k][0] && countItem(r->in[k][0]) < r->in[k][1]) return 0;
    return 1;
}
static int canCraft(const Recipe *r) { return hasMats(r) && stationOk(r->st); }
static int maxCraft(const Recipe *r) {
    int n = 999;
    for (int k = 0; k < 4; k++) if (r->in[k][0]) { int c = countItem(r->in[k][0]) / r->in[k][1]; if (c < n) n = c; }
    return n == 999 ? 0 : n;
}

/* ---------------- quests ---------------- */
typedef struct { const char *text; int reward, rn; } Quest;
static const Quest QS[] = {
    {"Zetnij drzewa: zbierz 5 drewna", I_APPLE, 2},
    {"Zrób stół warsztatowy (C)", I_WOOD, 4},
    {"Postaw stół i zrób drewniany kilof", I_BREAD, 1},
    {"Wykop 5 kamieni kilofem", I_TORCH, 4},
    {"Zrób ognisko", I_RAWMEAT, 2},
    {"Upiecz mięso przy ognisku", I_BANDAGE, 2},
    {"Przetrwaj pierwszą noc", I_COAL, 4},
    {"Odkryj opuszczoną budowlę (mapa: M)", I_EMERALD, 1},
    {"Otwórz skrzynię ze skarbem", I_ARROW, 8},
    {"Znajdź jedyną mapę świata (w skrzyni w budowli)", I_LANTERN, 1},
    {"Zbuduj piec", I_IRONORE, 2},
    {"Wytop sztabkę żelaza", I_LEATHER, 3},
    {"Zrób żelazny miecz", I_EMERALD, 2},
    {"Zbierz plon z pola (motyka + nasiona)", I_SUGAR, 3},
    {"Ostrzyż owcę nożycami", I_CARPET, 3},
    {"Zdobądź szmaragd", I_GOLD, 1},
    {"Handluj z wędrownym kupcem", I_POT_SPEED, 1},
    {"Wykonaj zadanie dla mieszkańca wioski", I_EMERALD, 3},
    {"Uwarz i wypij miksturę (kocioł)", I_BOTTLE, 4},
    {"Oswój wilka kością", I_MEDKIT, 1},
    {"Znajdź diament", I_GOLD, 2},
    {"Zejdź do jaskini (weź pochodnię!)", I_TORCH, 8},
    {"Wykop ametyst w jaskini", I_POT_NIGHT, 1},
    {"Osiągnij 5. poziom postaci", I_EMERALD, 3},
    {"Pokonaj Lodowego Golema (Lodowy totem w tajdze)", I_DIAMOND, 3},
    {"Pokonaj Króla Zombie (kryształ na ołtarzu)", I_DIAMOND, 5},
    {"Pokonaj Królową Pająków (przynęta w jaskini)", I_RUBY, 3},
    {"Pokonaj Smoka (smocze jajo w górach)", I_EMERALD, 20},
};
#define NQ ((int)(sizeof(QS) / sizeof(QS[0])))
static int questDone(int q) {
    switch (q) {
    case 0: return S.stat[ST_WOOD] >= 5;
    case 1: return S.crafted[I_WORKBENCH];
    case 2: return S.crafted[I_PICK1] || S.crafted[I_PICK2];
    case 3: return S.stat[ST_STONE] >= 5;
    case 4: return S.crafted[I_CAMPFIRE];
    case 5: return S.crafted[I_COOKED] || S.crafted[I_COOKCHICK] || S.crafted[I_COOKFISH];
    case 6: return S.day >= 2;
    case 7: return S.stat[ST_STRUCTS] >= 1;
    case 8: return S.stat[ST_LOOT] >= 1;
    case 9: return countItem(I_MAP) > 0;
    case 10: return S.crafted[I_FURNACE];
    case 11: return S.crafted[I_IRON];
    case 12: return S.crafted[I_SWORD3] || S.crafted[I_SWORD4];
    case 13: return S.stat[ST_CROPS] >= 1;
    case 14: return S.stat[ST_SHEAR] >= 1;
    case 15: return S.stat[ST_EMERALD] >= 1;
    case 16: return S.stat[ST_TRADES] >= 1;
    case 17: return S.stat[ST_VQUESTS] >= 1;
    case 18: return S.stat[ST_POTIONS] >= 1;
    case 19: return S.stat[ST_TAMED] >= 1;
    case 20: return S.stat[ST_DIAMOND] >= 1;
    case 21: return S.stat[ST_CAVES] >= 1;
    case 22: return S.stat[ST_AMETHYST] >= 1;
    case 23: return S.level >= 5;
    case 24: return S.stat[ST_B_ICE] >= 1;
    case 25: return S.stat[ST_B_KING] >= 1 || S.stat[ST_BOSS] >= 1;
    case 26: return S.stat[ST_B_QUEEN] >= 1;
    case 27: return S.stat[ST_B_DRAGON] >= 1;
    }
    return 0;
}
static float questFlash;
static void updateQuests(void) {
    if (S.creative) return;
    if (S.quest < NQ && questDone(S.quest)) {
        char b[96]; snprintf(b, 96, "Zadanie ukończone! Nagroda: %d x %s", QS[S.quest].rn, IT[QS[S.quest].reward].name);
        setMsgC(b, 0x90ff90);
        addItem(QS[S.quest].reward, QS[S.quest].rn);
        S.quest++; questFlash = 1.5f; sfx_play(SFX_QUEST, 0.9f, 1); gainXP(15 + S.quest * 2, S.px, S.py);
    }
}

/* ---------------- actions ---------------- */
static void doAttack1(Mob *m, float dmg);
static float meleeDmg(void) {
    Slot *s = selSlot(); int it = s->item;
    float dmg = (it ? weaponDmg(it) : 2) * (S.eff[EF_STR] > 0 ? 2 : 1);
    if (it && upgradeable(it)) dmg *= 1 + 0.1f * s->lvl;
    dmg *= (1 + 0.15f * enchOf(s, E_SHARP)) * (1 + 0.08f * S.skill[SK_STR]);
    return dmg;
}
static void doAttack(Mob *m) {
    Slot *s = selSlot(); int it = s->item;
    float dmg = meleeDmg();
    if (it && (IT[it].tool == T_SWORD || IT[it].tool == T_SPEAR)) {   /* 6.0: sword combo - quick hits in a row hit harder */
        comboN = comboT > 0 ? comboN + 1 : 1; comboT = 1.3f;
        int c = comboN > 10 ? 10 : comboN; dmg *= 1 + 0.06f * (c - 1);
        if (comboN >= 3 && comboN % 3 == 0) { sfx_play(SFX_HIT, 0.7f, 1.4f + c * 0.03f); fxBurstFwd(m->x, m->y - 0.5f, comboN); }
    }
    if (it == I_KINGSWORD) {
        Mob *extra[8]; int ne = 0;
        for (int i = 0; i < MAXMOB && ne < 8; i++) { Mob *o = &S.mob[i]; if (o != m && o->type && (MI[o->type].kind == K_HOSTILE || MI[o->type].kind == K_NEUTRAL) && hypotf(o->x - m->x, o->y - m->y) < 2.0f) extra[ne++] = o; }
        S.hp = clampf(S.hp + dmg * 0.12f * (1 + ne), 0, maxHp());
        for (int k = 0; k < 10; k++) burst(m->x + frand() * 2 - 1, m->y - 0.5f, 0xd060ff, 1, 3);
        for (int k = 0; k < ne; k++) doAttack1(extra[k], dmg * 0.6f);
    }
    doAttack1(m, dmg);
}
static void doAttack1(Mob *m, float dmg) {
    Slot *s = selSlot(); int it = s->item;
    sfx_play(SFX_SWING, 0.5f, pv());
    int burnT = enchOf(s, E_FIRE) ? 2 + 2 * enchOf(s, E_FIRE) : it == I_DRAGONSWORD ? 5 : 0, slowT = enchOf(s, E_FROST) ? 1 + enchOf(s, E_FROST) : 0;
    if (enchOf(s, E_LEECH)) S.hp = clampf(S.hp + dmg * 0.05f * enchOf(s, E_LEECH), 0, maxHp());
    if (burnT) burst(m->x, m->y - 0.5f, 0xff7020, 6, 2);
    if (slowT) burst(m->x, m->y - 0.5f, 0xc8e8ff, 6, 2);
    if (netMode == NM_CLIENT) {
        WBuf b; wb_init(&b, MSG_HIT); wb_u8(&b, (int)(m - S.mob)); wb_f32(&b, dmg); wb_f32(&b, m->x - S.px); wb_f32(&b, m->y - S.py); wb_u8(&b, burnT); wb_u8(&b, slowT); netSendTo(0, &b, 1);
        m->hurt = 0.2f; sfxAt(SFX_HIT, m->x, m->y, 0.8f, pv());
        char bb[16]; snprintf(bb, 16, "%d", (int)ceilf(dmg)); popup(m->x, m->y - 1.0f * MI[m->type].scale, bb, 0xffd060);
        burst(m->x, m->y - 0.4f, MI[m->type].undead ? 0x3f6b3a : 0xc02020, 4, 3);
    } else {
        if (burnT && m->burn < burnT) m->burn = burnT;
        if (slowT && m->slow < slowT) m->slow = slowT;
        hurtMob(m, dmg, m->x - S.px, m->y - S.py);
    }
    atkCd = IT[it].tool == T_SWORD ? 0.38f : 0.48f; swingT = 0.2f;
    if (it && IT[it].tool) wearTool();
    if (S.mob[m - S.mob].type == 0) {} /* died */
}

static void finishHarvest(int x, int y) {
    int o = S.obj[y][x]; const ObjInfo *b = &OB[o];
    float wx = x + 0.5f, wy = y + 0.5f;
    if (isCrop(o)) {
        int stage = S.ohp[y][x] / 40; if (stage > 3) stage = 3;
        if (stage == 3) {
            if (o == O_WHEAT) { giveItem(I_WHEAT, irand(2, 3), wx, wy); giveItem(I_SEEDS, irand(1, 2), wx, wy - 0.3f); }
            else giveItem(o == O_CARROTS ? I_CARROT : I_POTATO, irand(2, 4), wx, wy);
            S.stat[ST_CROPS]++;
        }
        else giveItem(o == O_WHEAT ? I_SEEDS : o == O_CARROTS ? I_CARROT : I_POTATO, 1, wx, wy);
        S.obj[y][x] = O_NONE; burst(wx, wy, 0xd8c040, 8, 2); sfxAt(SFX_BREAKPLANT, wx, wy, 0.8f, 1); return;
    }
    if (isStorage(o)) { if (netMode == NM_CLIENT) { int c = chestAt(x, y); if (c >= 0) S.chest[c].used = 0; if (c == openChest) openChest = -1; } else chestBreak(x, y); }
    int n = b->dmax ? irand(b->dmin, b->dmax) : 0;
    if (b->tool == T_PICK || isTree(o)) {
        Slot *ts = selSlot(); int fort = enchOf(ts, E_FORTUNE);
        int oreish = o == O_COAL || o == O_IRON || o == O_GOLD || o == O_DIAMOND || o == O_EMERALD || o == O_RUBY || o == O_AMETHYST || isTree(o);
        if (oreish && n && (frand() < 0.2f * fort || luckRoll())) { n++; popup(wx, wy - 1, "Szczęście!", 0x40e080); }
        int xp = o == O_RUBY ? 10 : o == O_DIAMOND ? 7 : o == O_EMERALD ? 6 : o == O_AMETHYST ? 5 : o == O_OBSIDIAN ? 5 : o == O_GOLD ? 4 : o == O_IRON ? 3 : o == O_COAL ? 1 : 0;
        if (b->tool == T_PICK) S.stat[ST_MINED]++;
        if (o == O_RUBY) S.stat[ST_RUBY]++;
        if (o == O_AMETHYST) S.stat[ST_AMETHYST]++;
        if (xp) gainXP(xp, wx, wy); else if (rnd() % 4 == 0) gainXP(1, wx, wy);
    }
    if (b->drop && n) giveItem(b->drop, n, wx, wy);
    if (b->drop2 && irand(1, 100) <= b->c2) giveItem(b->drop2, 1, wx, wy - 0.3f);
    if (b->drop3 && irand(1, 100) <= b->c3) giveItem(b->drop3, 1, wx, wy - 0.6f);
    if (b->tool) wearTool();
    if (OB[o].tool == T_PICK || o == O_CACTUS && 0) sfxAt(SFX_BREAKSTONE, wx, wy, 0.9f, 1);
    else if (OB[o].solid || OB[o].wall || o == O_TORCH || o == O_SPIKES) sfxAt(o == O_BUSH || o == O_CACTUS ? SFX_BREAKPLANT : SFX_BREAKWOOD, wx, wy, 0.9f, (o == O_TREE || o == O_PINE) ? 0.85f : 1.15f);
    else sfxAt(SFX_BREAKPLANT, wx, wy, 0.8f, 1);
    uint32_t pc = (o == O_TREE || o == O_PINE || OB[o].wall) ? 0x8a5a2b : (o == O_BUSH || o == O_GRASS || o == O_CACTUS) ? 0x3f9b3a : 0x8c8c8c;
    if (o == O_DIAMOND) pc = 0x8ae8f0; else if (o == O_GOLD) pc = 0xf8d848;
    burst(wx, wy, pc, 12, 3);
    if (o == O_TREE || o == O_PINE || o == O_ROCK) shake = 0.08f;
    S.obj[y][x] = b->after; S.ohp[y][x] = 0;
    if (b->after == O_CAVEDOWN) { setMsgC("Głaz się rozpadł - pod nim jest wejście do jaskini!", 0xffe080); sfx_play(SFX_BREAKSTONE, 1.0f, 1); }
}

static int mobOnTile(int x, int y) {
    for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type && (int)S.mob[i].x == x && (int)S.mob[i].y == y) return 1;
    return 0;
}
static int playerOnTile(int x, int y) {
    return (int)floorf(S.px - 0.3f) <= x && (int)floorf(S.px + 0.3f) >= x && (int)floorf(S.py - 0.3f) <= y && (int)floorf(S.py + 0.3f) >= y;
}

static void trySleep(void) {
    if (!isNight()) { setMsg("Możesz spać tylko w nocy."); return; }
    for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type && MI[S.mob[i].type].kind == K_HOSTILE && hypotf(S.mob[i].x - S.px, S.mob[i].y - S.py) < 12) {
        setMsgC("Nie możesz spać - potwory są w pobliżu!", 0xff8080); return;
    }
    sleepFade = 1.6f;
}

static int openChest = -1; static int catSelPending = -1;
static int invTab = 0; /* 0 crafting, 1 chest */
static void clearUiParts(void);
static void openInventory(int tab) { S.tutDone |= 2; mode = MODE_INV; invTab = (tab == 0 && S.creative) ? 7 : tab; clearUiParts(); sfx_play(SFX_BAG, 0.8f, 1); }

static void drink(float amt, float wx, float wy) {
    S.tutDone |= 4;
    S.thirst = clampf(S.thirst + amt, 0, 100); drinkCd = 0.45f; sfx_play(SFX_DRINK, 0.8f, pv()); S.toilet = clampf(S.toilet + 3, 0, 100);
    burst(wx, wy, 0x9ad8f8, 6, 2);
}

static int tradeMob = -1;
static void applyPotion(int it) {
    switch (it) {
    case I_POT_HEAL: S.hp = clampf(S.hp + 50, 0, maxHp()); break;
    case I_POT_REGEN: S.eff[EF_REGEN] = 45; break;
    case I_POT_SPEED: S.eff[EF_SPEED] = 90; break;
    case I_POT_STR: S.eff[EF_STR] = 90; break;
    case I_POT_NIGHT: S.eff[EF_NIGHT] = 180; break;
    case I_POT_WARM: S.eff[EF_WARM] = 180; break;
    }
}
static int saplingTree(int g) {
    switch (g) {
    case G_SNOW: case G_STONE: return O_PINE; case G_DESERT: case G_SAND: return O_PALM; case G_SAVANNA: return O_ACACIA;
    case G_JUNGLE: return O_JUNGLETREE; case G_SWAMP: return O_WILLOW; case G_MYCEL: return O_BIGSHROOM;
    }
    return (rnd() & 1) ? O_TREE : O_BIRCH;
}

static void rightClick(int tx, int ty, int reach, float wx, float wy) {
    Slot *s = selSlot(); int item = s->item;
    int o = reach ? S.obj[ty][tx] : -1;
    int g = reach ? S.ground[ty][tx] : -1;
    if (v13RightClick(tx, ty, reach, wx, wy)) return;
    if (v9RightClick(tx, ty, reach, wx, wy)) return;
    if (reach && o == O_BELL) { v11BellClick(); return; }
    if (item >= I_BAG1 && item <= I_BAG3) {
        int lv = item - I_BAG1 + 1;
        if (S.bagLevel >= lv) { setMsg("Masz już taki albo większy plecak."); return; }
        S.bagLevel = lv; if (!S.creative) useOne(s);
        char b[80]; snprintf(b, sizeof b, "Założono %s! Masz %d dodatkowych miejsc (E - zakładka plecaka).", IT[item].name, lv * 9);
        setMsgC(b, 0x90ff90); sfx_play(SFX_BAG, 0.9f, 1); burst(S.px, S.py - 0.6f, 0xb08050, 14, 2); return;
    }
    /* ---------- creatures ---------- */
    Mob *mm = mobAtMouse(wx, wy);
    if (mm && hypotf(mm->x - S.px, mm->y - S.py) < 2.8f) {
        if (mm->type == M_TRADER) { tradeMob = (int)(mm - S.mob); openInventory(2); sfx_play(SFX_TRADER, 0.8f, 1); return; }
        if (MI[mm->type].kind == K_VILLAGER) {
            if (v11Shift && v11Invite(mm)) return;
            if (mm->type == M_VILLAGER) villagerTalk(mm);
            else { tradeMob = (int)(mm - S.mob); openInventory(mm->type == M_SMITH ? 6 : 2); sfx_play(SFX_TRADER, 0.8f, mm->type == M_PRIEST ? 0.8f : 1.1f); }
            return;
        }
        if (mm->type == M_HORSE && !S.riding && !isFood(item)) {
            if (mm->tame) { mountHorse(mm); return; }
            if (item == I_SADDLE) { useOne(s); mountHorse(mm); return; }
            setMsg("Potrzebujesz siodła (stół warsztatowy), aby jeździć na koniu."); return;
        }
        if (netMode == NM_CLIENT) {
            int idx = (int)(mm - S.mob);
            if (mm->type == M_WOLF && item == I_BONE) { useOne(s); netMobAct(MA_TAME, idx, 0, 0); burst(mm->x, mm->y - 0.5f, 0xff6080, 8, 2); return; }
            if (mm->type == M_SHEEP && item == I_SHEARS) { if (!mm->tame) { netMobAct(MA_SHEAR, idx, 0, 0); sfx_play(SFX_SHEARS, 0.8f, 1); wearTool(); S.stat[ST_SHEAR]++; } return; }
            if (mm->type == M_CHICKEN && !isFood(item) && item != I_BUCKET) { netMobAct(MA_EGG, idx, 0, 0); return; }
        }
        if (mm->type == M_WOLF && item == I_BONE) {
            useOne(s);
            if (frand() < 0.4f) { sfx_play(SFX_TAME, 0.8f, 1); mm->type = M_DOG; mm->hp = MI[M_DOG].hp; mm->atk = 0; S.stat[ST_TAMED]++; burst(mm->x, mm->y - 0.5f, 0xff6080, 14, 2); setMsgC("Oswoiłeś wilka! Teraz to twój pies.", 0x90ff90); popup(mm->x, mm->y - 1, "<3", 0xff6080); }
            else burst(mm->x, mm->y - 0.5f, 0x808080, 5, 1.5f);
            return;
        }
        if (mm->type == M_DOG && isFood(item) && mm->hp < MI[M_DOG].hp) { useOne(s); mm->hp = MI[M_DOG].hp; popup(mm->x, mm->y - 1, "<3", 0xff6080); return; }
        if (mm->type == M_SHEEP && item == I_SHEARS) {
            if (mm->tame) return;
            mm->tame = 1; mm->atk = 150; giveItem(I_WOOL, irand(1, 3), mm->x, mm->y - 0.5f); S.stat[ST_SHEAR]++;
            sfx_play(SFX_SHEARS, 0.8f, 1); wearTool(); return;
        }
        if (mm->type == M_COW && item == I_BUCKET) { s->item = I_BUCKET_M; sfx_play(SFX_DRINK, 0.6f, 0.7f); popup(mm->x, mm->y - 1, "Mleko!", 0xffffff); return; }
        if (mm->type == M_CHICKEN && !isFood(item)) {
            if (mm->atk > 0) return;
            mm->atk = 60; giveItem(I_EGG, 1, mm->x, mm->y - 0.5f); return;
        }
    }
    /* ---------- objects ---------- */
    if (o == O_BED) {
        int newBed = !S.hasBed || (int)S.bedX != tx || (int)S.bedY != ty;
        S.hasBed = 1; S.bedX = tx; S.bedY = ty;
        if (newBed) { setMsgC("Punkt odrodzenia ustawiony przy tym łóżku.", 0x90ff90); sfx_play(SFX_TAME, 0.6f, 1.2f); }
        if (netMode == NM_CLIENT) { if (!newBed) setMsg("W grze sieciowej noc może przespać tylko gospodarz."); return; }
        if (!newBed || isNight()) trySleep();
        return;
    }
    if (o == O_GRAVE) {
        if (netMode == NM_CLIENT) { WBuf b; wb_init(&b, MSG_GRAVETAKE); wb_u16(&b, tx); wb_u16(&b, ty); netSendTo(0, &b, 1); return; }
        int g = graveAt(tx, ty);
        if (g >= 0) { for (int i = 0; i < 40; i++) if (S.graves[g].s[i].item) { int left = addItemDur(S.graves[g].s[i].item, S.graves[g].s[i].cnt, S.graves[g].s[i].dur); if (left) { S.graves[g].s[i].cnt = left; } else S.graves[g].s[i].item = 0; }
            int any = 0; for (int i = 0; i < 40; i++) if (S.graves[g].s[i].item) any = 1;
            if (any) setMsgC("Plecak pełny - część rzeczy została w grobie.", 0xff9060);
            else { S.graves[g].used = 0; S.obj[ty][tx] = O_NONE; burst(tx + 0.5f, ty + 0.5f, 0x8a8a8a, 12, 2); sfx_play(SFX_BREAKSTONE, 0.7f, 1.2f); setMsgC("Odzyskano rzeczy z grobu!", 0x90ff90); }
        } else { S.obj[ty][tx] = O_NONE; }
        return;
    }
    if (isStorage(o) && netMode == NM_CLIENT) {
        WBuf b; wb_init(&b, MSG_CHESTREQ); wb_u16(&b, tx); wb_u16(&b, ty); netSendTo(0, &b, 1);
        chestWaitX = tx; chestWaitY = ty; return;
    }
    if (isStorage(o)) {
        if (netMode == NM_HOST) { int c0 = chestAt(tx, ty); if (c0 >= 0 && chestLockedByOtherFwd(c0)) { setMsgC("Ktoś inny przegląda teraz tę skrzynię.", 0xffb060); return; } }
        openChest = chestAt(tx, ty); if (openChest < 0) openChest = chestNew(tx, ty);
        if (openChest >= 0) {
            if (!S.chest[openChest].looted) { S.chest[openChest].looted = 1; int any = 0; for (int i = 0; i < 18; i++) if (S.chest[openChest].s[i].item) any = 1; if (any) { S.stat[ST_LOOT]++; sfx_play(SFX_DISCOVER, 0.7f, 1.2f); } }
            openInventory(1);
        }
        return;
    }
    if (o == O_WORKBENCH || o == O_FURNACE) { openInventory(8); return; }
    if (o == O_ENCHANT) { openInventory(5); sfx_play(SFX_POTION, 0.6f, 0.8f); return; }
    if (o == O_CAVEDOWN || o == O_CAVEUP) { S.px = tx + 0.5f; S.py = ty + 0.5f; S.caveCd = 0; caveTravel(); return; }
    if (item == I_TOTEMICE || item == I_BAIT || item == I_DRAGONEGG) { trySummon(item); return; }
    if (o == O_CAULDRON) { catSelPending = C_MAGIC; openInventory(8); return; }
    if (o == O_WELL) {
        if (item == I_SKIN_E || item == I_SKIN_F) { s->item = I_SKIN_F; s->dur = 3; sfx_play(SFX_SPLASH, 0.6f, 1); return; }
        if (item == I_BUCKET) { s->item = I_BUCKET_W; sfx_play(SFX_SPLASH, 0.6f, 1); return; }
        if (drinkCd <= 0) drink(30, tx + 0.5f, ty + 0.5f); return;
    }
    if (o == O_CLOCK) { int h = (int)(S.time * 24 + 6) % 24, mi = (int)(S.time * 24 * 60) % 60; char b[64]; snprintf(b, sizeof b, "Zegar: %02d:%02d  (dzień %d)", h, mi, S.day); setMsgC(b, 0xffe080); return; }
    if ((o == O_CAMPFIRE || o == O_FIREPLACE) && (item == I_RAWMEAT || item == I_RAWCHICK || item == I_FISH || item == I_POTATO || item == I_EGG)) {
        int out = item == I_RAWMEAT ? I_COOKED : item == I_RAWCHICK ? I_COOKCHICK : item == I_FISH ? I_COOKFISH : item == I_POTATO ? I_BAKEDPOTATO : I_FRIEDEGG;
        useOne(s); giveItem(out, 1, tx + 0.5f, ty); S.crafted[out] = 1;
        burst(tx + 0.5f, ty + 0.3f, 0xf08c28, 6, 2); return;
    }
    if (o == O_ALTAR) {
        if (item != I_CRYSTAL) { setMsg("Ołtarz potrzebuje Kryształu przywołania."); return; }
        if (!isNight()) { setMsg("Króla Zombie można przywołać tylko w nocy."); return; }
        if (anyBoss()) { setMsg("Najpierw pokonaj bossa, który już tu jest!"); return; }
        useOne(s); { float bx = tx + 0.5f, by = ty - 1.5f; if (!boxFree(bx, by, 0.45f, 1)) { bx = tx + 2.5f; by = ty + 0.5f; } if (netMode == NM_CLIENT) netMobAct(MA_BOSS, 0, bx, by); else spawnBoss(bx, by); } shake = 0.6f;
        burst(tx + 0.5f, ty + 0.5f, 0xb050d0, 40, 5); setMsgC("KRÓL ZOMBIE POWSTAŁ!", 0xff6060);
        sfx_play(SFX_BOSSAPPEAR, 1.0f, 1); sfx_play(SFX_ROAR, 0.9f, 1); return;
    }
    /* ---------- water / buckets ---------- */
    int isWater = reach && (g == G_WATER || g == G_DEEP);
    if (item == I_SKIN_E && isWater) { sfx_play(SFX_SPLASH, 0.7f, 1); s->item = I_SKIN_F; s->dur = 3; popup(tx + 0.5f, ty, "Bukłak napełniony", 0x9ad8f8); return; }
    if (item == I_BUCKET && isWater) { s->item = I_BUCKET_W; sfx_play(SFX_SPLASH, 0.7f, 1); return; }
    if (item == I_BUCKET_W && reach && !isWater && walkGround(g) && (o == O_NONE || isSoftPlant(o)) && !playerOnTile(tx, ty)) {
        S.ground[ty][tx] = G_WATER; S.obj[ty][tx] = O_NONE; s->item = I_BUCKET; sfx_play(SFX_BIGSPLASH, 0.8f, 1); burst(tx + 0.5f, ty + 0.5f, 0x9ad8f8, 10, 2); return;
    }
    if (item == I_SKIN_F) {
        if (S.thirst >= 99) return;
        drink(30, S.px, S.py - 0.5f); if (s->dur > 1) s->dur--; else { s->item = I_SKIN_E; s->dur = 0; } return;
    }
    /* ---------- planting on farmland ---------- */
    if ((item == I_CARROT || item == I_POTATO || item == I_SEEDS) && reach && g == G_FARM && o == O_NONE) {
        S.obj[ty][tx] = item == I_CARROT ? O_CARROTS : item == I_POTATO ? O_POTATOES : O_WHEAT; S.ohp[ty][tx] = 0;
        useOne(s); sfx_play(SFX_BREAKPLANT, 0.6f, 1.2f); return;
    }
    /* ---------- consumables ---------- */
    if (isFood(item)) {
        const ItemInfo *I = &IT[item];
        if (isPotion(item)) {
            applyPotion(item); useOne(s); addItem(I_BOTTLE, 1); S.stat[ST_POTIONS]++;
            sfx_play(SFX_POTION, 0.8f, 1); burst(S.px, S.py - 0.6f, POTC[item - I_POT_HEAL], 14, 2);
            char b[64]; snprintf(b, 64, "Wypito: %s", I->name); popup(S.px, S.py - 1.2f, b, POTC[item - I_POT_HEAL]); return;
        }
        if (item == I_BUCKET_M) {
            S.eff[EF_POISON] = 0; S.eff[EF_CHILL] = 0; S.thirst = clampf(S.thirst + 30, 0, 100); S.hunger = clampf(S.hunger + 10, 0, 100);
            s->item = I_BUCKET; sfx_play(SFX_DRINK, 0.8f, 1); return;
        }
        S.tutDone |= 8;
        if (item == I_ICE) { S.temp = clampf(S.temp - 25, 0, 100); S.thirst = clampf(S.thirst + 12, 0, 100); useOne(s); sfx_play(SFX_EAT, 0.6f, 1.4f); return; }
        if (I->food <= 0 && S.hp >= maxHp()) return;
        if (I->food > 0 && S.hunger >= 99.5f && S.hp >= maxHp()) return;
        S.hunger = clampf(S.hunger + I->food, 0, 100); S.thirst = clampf(S.thirst + I->drink, 0, 100);
        S.hp = clampf(S.hp + I->heal, 0, maxHp()); S.toilet = clampf(S.toilet + I->food * 0.3f, 0, 100);
        if (I->heal < 0) { setMsgC("Surowe jedzenie zaszkodziło ci. Upiecz je!", 0xff9060); if (frand() < 0.3f) S.eff[EF_POISON] = 5; }
        sfx_play(I->food > 0 ? SFX_EAT : SFX_BAG, 0.8f, pv());
        v9FoodBuff(item);
        useOne(s); burst(S.px, S.py - 0.6f, 0xffffff, 4, 1.5f); return;
    }
    if (IT[item].tool == T_ARMOR) { Slot old = S.armor; S.armor = *s; *s = old; sfx_play(SFX_PLACE_STONE, 0.7f, 1.4f); burst(S.px, S.py - 0.5f, 0xdfe6ee, 8, 2); return; }
    if (IT[item].tool == T_ACC) { Slot old = S.acc; S.acc = *s; *s = old; sfx_play(SFX_POTION, 0.6f, 1.3f); burst(S.px, S.py - 0.5f, ACCC[IT[S.acc.item].tier], 10, 2); return; }
    if (isWater && drinkCd <= 0 && !IT[item].place) { drink(18, tx + 0.5f, ty + 0.5f); return; }
    /* ---------- placing ---------- */
    int pl = IT[item].place;
    if (pl && reach) {
        if (!walkGround(g)) { setMsg("Nie można tu postawić."); return; }
        if (pl == PL_FLOOR || pl == PL_CARPET) {
            int ng = pl == PL_FLOOR ? G_FLOOR : G_CARPET;
            if (g == ng) return;
            S.ground[ty][tx] = ng; if (isSoftPlant(o)) S.obj[ty][tx] = O_NONE;
            if (!S.creative) useOne(s); burst(tx + 0.5f, ty + 0.5f, 0xa8743c, 4, 1.5f); sfx_play(SFX_PLACE_WOOD, 0.7f, 1.2f); return;
        }
        if (pl == PL_GOLEM) {
            if (o != O_NONE) return;
            if (netMode == NM_CLIENT) { netMobAct(MA_GOLEM, 0, tx + 0.5f, ty + 0.5f); if (!S.creative) useOne(s); burst(tx + 0.5f, ty + 0.5f, 0xdfe6ee, 30, 4); sfx_play(SFX_BREAKSTONE, 0.9f, 0.7f); return; }
            Mob *g2 = spawnMob(M_GOLEM, tx + 0.5f, ty + 0.5f);
            if (g2) { if (!S.creative) useOne(s); burst(tx + 0.5f, ty + 0.5f, 0xdfe6ee, 30, 4); sfx_play(SFX_BREAKSTONE, 0.9f, 0.7f); sfx_play(SFX_TAME, 0.6f, 0.8f); }
            return;
        }
        if (pl == PL_SEED || pl == PL_CARROT || pl == PL_POTATO) { setMsg("Sadź na polu - zrób je motyką."); return; }
        if (pl == PL_SAPLING) {
            if (o != O_NONE && !isSoftPlant(o)) return;
            if (g == G_FARM || g == G_FLOOR || g == G_CARPET) { setMsg("Sadzonkę posadź na ziemi."); return; }
            S.obj[ty][tx] = O_SAPLING; S.ohp[ty][tx] = 0; if (!S.creative) useOne(s); sfx_play(SFX_BREAKPLANT, 0.6f, 1.2f); return;
        }
        if (o != O_NONE && !isSoftPlant(o)) return;
        if (OB[pl].solid || pl == O_DOOR) {
            if (playerOnTile(tx, ty) && pl != O_DOOR) return;
            if (mobOnTile(tx, ty)) return;
        }
        if (isStorage(pl) && chestNew(tx, ty) < 0) { setMsg("Za dużo skrzyń w świecie!"); return; }
        if (isStorage(pl)) { int c = chestAt(tx, ty); if (c >= 0) S.chest[c].looted = 1; }
        S.obj[ty][tx] = pl; S.ohp[ty][tx] = OB[pl].hp; placedRotation(tx, ty, pl);
        if (!S.creative) useOne(s); burst(tx + 0.5f, ty + 0.5f, 0xb0a080, 4, 1.5f);
        sfx_play((pl == O_WALLS || pl == O_BRICKW || pl == O_FURNACE || pl == O_TOWER || pl == O_ALTAR || pl == O_WELL || pl == O_CAULDRON) ? SFX_PLACE_STONE : SFX_PLACE_WOOD, 0.8f, pv());
        return;
    }
}

static void newGame(int diff) {
    memset(&S, 0, sizeof S); S.diff = diff;
    uint32_t seed = (uint32_t)(gtime * 1000) ^ 0x9e3779b9u ^ (uint32_t)rand() ^ ((uint32_t)rand() << 15);
    S.rng = seed | 1;
    genWorld(seed);
    S.hp = 100; S.hunger = 100; S.thirst = 100; S.temp = 80; S.time = 0.05f; S.day = 1; S.level = 1;
    S.weatherT = 200; S.traderT = 240;
    for (int i = 0; i < 40; i++) {
        float x, y;
        if (findSpawn(6, 50, 0, &x, &y)) {
            int g = S.ground[(int)y][(int)x], t = 0; float r = frand();
            if (g == G_GRASS) t = r < 0.3f ? M_PIG : r < 0.55f ? M_COW : r < 0.8f ? M_SHEEP : M_CHICKEN;
            else if (g == G_FOREST) t = r < 0.5f ? M_PIG : M_RABBIT;
            else if (g == G_SNOW) t = r < 0.5f ? M_RABBIT : M_DEER;
            else if (g == G_DESERT) t = M_CAMEL;
            else if (g == G_SWAMP) t = M_FROG;
            else if (g == G_JUNGLE) t = M_PARROT;
            else if (g == G_SAVANNA) t = M_COW;
            if (t) spawnMob(t, x, y);
        }
    }
    memset(pops, 0, sizeof pops); memset(parts, 0, sizeof parts); memset(arrows, 0, sizeof arrows); memset(flyers, 0, sizeof flyers);
    held.item = 0; mode = MODE_PLAY; msgT = 0; fish.on = 0;
    if (!touchUsed) setMsgC("F1 - jak grać", 0xfff0a0);
}

static void netSendGrave(int x, int y, Slot *items);
static int lastHitBy = 255; static float lastHitT = -99;
static void putBackHeld(void);
static int deathBoss = 0;
static void die(void) {
    if (playerDeadT > 0) return;
    standUp(); fg.on = 0;
    if (hardcoreDie()) return;
    if (!deathCause[0]) setDmgSrc("Rany");
    /* drop everything into a grave at the death spot (unless the server keeps inventories) */
    Slot items[80]; memset(items, 0, sizeof items); int n = 0;   /* up to two graves of 40 (backpacks hold more) */
    int keep = netMode != NM_NONE && netCfg.keepInv;
    if (!keep) {
    for (int i = 0; i < NINV; i++) if (INV(i).item) items[n++] = INV(i);
    if (S.armor.item) items[n++] = S.armor; if (S.acc.item) items[n++] = S.acc;
    if (held.item) items[n++] = held;
    memset(S.inv, 0, sizeof S.inv); memset(S.bag, 0, sizeof S.bag); memset(&S.armor, 0, sizeof S.armor); memset(&S.acc, 0, sizeof S.acc); held.item = 0;
    }
    int gx = (int)S.px, gy = (int)S.py, tx, ty;
    for (int part = 0; part < 2 && n > part * 40; part++) if (freeTileNear(gx + part, gy, &tx, &ty)) {
        if (part == 0) { S.lastGraveOn = 1; S.lastGraveX = tx; S.lastGraveY = ty; }
        if (netMode == NM_CLIENT) { netSendGrave(tx, ty, items + part * 40); S.obj[ty][tx] = O_GRAVE; }
        else { int g = graveNew(tx, ty, myName); memcpy(S.graves[g].s, items + part * 40, sizeof(Slot) * 40); S.obj[ty][tx] = O_GRAVE; S.ohp[ty][tx] = 0; }
    }
    if (S.riding) { S.riding = 0; if (netMode == NM_CLIENT) netMobAct(MA_HORSE, 0, S.px, S.py); else { Mob *h = spawnMob(M_HORSE, S.px, S.py); if (h) { h->tame = 1; h->seed = (uint8_t)S.horseSeed; } } }
    S.stat[ST_DEATHS]++;
    if (S.pvp && lastHitBy != 255 && gtime - lastHitT < 6 && lastHitBy != myId) {
        char b[80]; snprintf(b, sizeof b, "zginął z ręki gracza %s!", NP[lastHitBy].name); if (netMode != NM_NONE) netChatSend(b);
        WBuf w; wb_init(&w, MSG_PVPKILL); wb_u8(&w, lastHitBy);
        if (netMode == NM_CLIENT) netSendTo(0, &w, 1); else if (netMode == NM_HOST && lastHitBy > 0 && lastHitBy < MAXP) netSendTo(lastHitBy, &w, 1);
    }
    lastHitBy = 255;
    deathBoss = anyBoss() > 0;
    playerDeadT = deathBoss ? 30 : 5; onDeathStats();
    S.hp = 0; for (int e = 0; e < NEF; e++) S.eff[e] = 0; fish.on = 0; sleepFade = 0;
    sfx_play(SFX_DEATH, 1.0f, 1); hurtFlash = 1.0f; shake = 0.4f;
    burst(S.px, S.py - 0.4f, 0xc02020, 24, 4);
    if (netMode != NM_NONE && !(S.pvp && lastHitT > gtime - 6)) netChatSend("zginął!");
    if (mode != MODE_PLAY) { putBackHeld(); mode = MODE_PLAY; }
}
static void respawn(void) {
    playerDeadT = 0; onRespawnStats();
    int bed = S.hasBed && inW((int)S.bedX, (int)S.bedY) && S.obj[(int)S.bedY][(int)S.bedX] == O_BED;
    if (S.hasBed && !bed) { setMsgC("Twoje łóżko zostało zniszczone - odradzasz się na spawnie.", 0xffa060); S.hasBed = 0; }
    float x = bed ? S.bedX + 0.5f : S.spawnX, y = bed ? S.bedY + 1.5f : S.spawnY;
    if (!boxFree(x, y, 0.3f, 0)) { int tx, ty; if (freeTileNear((int)x, (int)y, &tx, &ty)) { x = tx + 0.5f; y = ty + 0.5f; } }
    S.px = x; S.py = y; S.hp = maxHp(); S.hunger = clampf(S.hunger, 70, 100); S.thirst = clampf(S.thirst, 70, 100); S.temp = 80;
    hurtFlash = 0; burst(S.px, S.py - 0.5f, 0xffffff, 16, 3); sfx_play(SFX_TAME, 0.7f, 1);
    if (!bed || !S.hasBed) setMsgC("Odrodziłeś się na spawnie. Twoje rzeczy są w grobie.", 0xffe080);
    else setMsgC("Odrodziłeś się przy łóżku. Twoje rzeczy są w grobie.", 0xffe080);
}
static void dieOld(void) {
    deathDays = S.day; deathKills = S.stat[ST_KILLS]; mode = MODE_DEAD; sfx_play(SFX_DEATH, 1.0f, 1);
    hasSave = 0;
}

static int biomeAtPlayer(void) { return S.ground[(int)S.py][(int)S.px]; }

/* 5.8: generate the regions around every player (host / singleplayer; clients get them from the host) */
#define REGION_NEAR 90
static int regionWanted(float x, float y, int *orx, int *ory) {
    if (y >= CAVE0) y -= CAVE0;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        int sx = (int)x + i * REGION_NEAR, sy = (int)y + j * REGION_NEAR;
        if (sx < 0 || sy < 0 || sx >= WW || sy >= SURF) continue;
        int rx = sx / RS, ry = sy / RS;
        if (!S.regionGen[ry][rx]) { *orx = rx; *ory = ry; return 1; }
    }
    return 0;
}
static void ensureRegions(void) {
    if (netMode == NM_CLIENT) return;
    int rx, ry, done = 0;
    if (!(netMode != NM_NONE && netHostDedicatedFlag()) && regionWanted(S.px, S.py, &rx, &ry)) { genRegion(rx, ry); netRegionGenerated(rx, ry); done = 1; }
    if (!done && netMode != NM_NONE) for (int p = 0; p < MAXP && !done; p++) if (p != myId && NP[p].active && regionWanted(NP[p].x, NP[p].y, &rx, &ry)) { genRegion(rx, ry); netRegionGenerated(rx, ry); done = 1; }
}
static void simulateWorld(float dt) {
    ensureRegions();
    /* growth: every tile of every generated region ticks once per second, spread over the frames */
    static int growRow = 0;
    float gdt = dt > 0.25f ? 0.25f : dt;
    int rows = (int)(gdt * WH + 0.999f);
    {
        int rainBoost = S.rain ? 2 : 1; float sg = seasonGrow();
        for (int ry = 0; ry < rows; ry++, growRow++) {
          if (growRow >= WH) growRow = 0;
          if (growRow == 0) ghSwap();
          int y = growRow, rgy = (y % SURF) / RS;
          for (int rgx = 0; rgx < NREG; rgx++) {
          if (!S.regionGen[rgy][rgx]) continue;
          for (int x = rgx * RS; x < rgx * RS + RS; x++) {
            int o = S.obj[y][x];
            if (o == O_NONE) continue;
            if (o == O_GREENHOUSE) ghNote(x, y);
            else if (isFruitTree(o)) growFruit(x, y, rainBoost, sg);
            else if (o == O_BUSHE) { if ((S.ohp[y][x] += 1) > 110) S.obj[y][x] = O_BUSH; }
            else if (isCrop(o)) { int inc = rainBoost; if (y < SURF && !(sg < 1 && nearGreenhouse(x, y))) { if (sg < 1 && frand() > sg) inc = 0; else if (sg > 1 && frand() < sg - 1) inc++; } if (S.ohp[y][x] < 200) S.ohp[y][x] += inc; }
            else if (o == O_SAPLING) {
                if ((S.ohp[y][x] += rainBoost) > 160 && !(abs((int)S.px - x) <= 0 && abs((int)S.py - y) <= 0)) {
                    S.obj[y][x] = saplingTree(S.ground[y][x]);
                }
            }
          }
          }
        }
    }
    /* weather (host/singleplayer only) */
    S.weatherT -= dt; v13WeatherTick(dt); abyssEnsure(); v14Tick(dt);
    if (S.weatherT <= 0 && netMode != NM_CLIENT) {
        int ss = seasonOf(S.day);
        S.rain = !S.rain && frand() < (ss == 2 ? 0.65f : ss == 1 ? 0.3f : 0.45f);
        S.storm = S.rain && frand() < 0.4f;
        S.weatherT = S.rain ? 60 + frand() * 90 : 150 + frand() * 200;
        v13WeatherRoll();
    }
}

static void updatePlay(Input *in, float dt) {
    S.playTime += dt;
    float pt = S.time;
    S.time += dt / DAYLEN;
    if (S.time >= 1) { S.time -= 1; S.day++; }
    if (pt < 0.05f && S.time >= 0.05f) { autosaveT = 0; saveGame(); }
    autosaveT += dt;
    if (autosaveT > 30) { autosaveT = 0; saveGame(); }   /* 6.0.4: every 30 s (multiplayer: your things go to the host) */

    if (sleepFade > 0) {
        float before = sleepFade; sleepFade -= dt;
        if (before > 0.8f && sleepFade <= 0.8f) {
            if (S.time > 0.5f) S.day++;
            S.time = 0.04f; saveGame();
            for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type && MI[S.mob[i].type].undead) S.mob[i].type = 0;
        }
        return;
    }
    if (playerDeadT > 0) {
        simulateWorld(dt);
        if (netMode == NM_CLIENT) updateArrows(dt); else updateMobs(dt);
        if (deathBoss && !countMob(M_BOSS) && playerDeadT > 5) playerDeadT = 5;
        playerDeadT -= dt;
        if (playerDeadT <= 0) respawn();
        return;
    }
    simulateWorld(dt);
    seasonTick();
    { static float exT; exT -= dt; if (exT <= 0) { exT = 0.2f; exploreAround(S.px, S.py, 14); } }
    { static float acT; acT -= dt; if (acT <= 0) { acT = 0.5f; achCheck(); } }
    {
        float L = lightLevel(); int gb = biomeAtPlayer();
        float day = L > 0.5f ? (L - 0.5f) * 2 : 0, night = isNight() ? 1 : 0;
        if (gb == G_DESERT) day *= 0.4f;
        if (gb == G_FLOOR) { day *= 0.4f; night *= 0.4f; }
        float wet = S.rain ? 0.3f : 1;
        int sw = gb == G_SWAMP, jg = gb == G_JUNGLE, ds = gb == G_DESERT || gb == G_SAVANNA;
        ambTarget[0] = day * wet * (sw || jg || ds ? 0.25f : 1); ambTarget[1] = night * wet * (jg ? 0.5f : 1);
        ambTarget[2] = S.rain ? (S.storm ? 1.0f : 0.8f) : 0;
        ambTarget[3] = sw * wet * 0.9f; ambTarget[4] = jg * wet * (day > 0 ? 1 : 0.5f); ambTarget[5] = (gb == G_DESERT) * 0.9f;
        musicBiomeWant = (gb == G_DESERT || gb == G_SAVANNA) ? 1 : gb == G_JUNGLE ? 2 : 0;
        /* 5.6: caves, snow, sea and fire */
        int cave = S.py >= CAVE0, px = (int)S.px, py = (int)S.py, water = 0;
        for (int j = -7; j <= 7; j += 2) for (int i = -7; i <= 7; i += 2) if (inW(px + i, py + j) && (S.ground[py + j][px + i] == G_WATER || S.ground[py + j][px + i] == G_DEEP)) water++;
        float fire = 0; for (int j = -5; j <= 5; j++) for (int i = -5; i <= 5; i++) if (inW(px + i, py + j)) { int o = S.obj[py + j][px + i]; if (o == O_CAMPFIRE || o == O_FIREPLACE || o == O_FURNACE || S.ground[py + j][px + i] == G_LAVA) { float f = 1 - hypotf(i, j) / 6; if (f > fire) fire = f; } }
        int snowB = gb == G_SNOW;
        if (cave) { for (int k = 0; k < 6; k++) if (k != 2) ambTarget[k] = 0; ambTarget[2] = 0; }
        ambTarget[6] = cave ? 0.9f : 0; ambTarget[7] = !cave && snowB ? (S.rain ? 1.0f : 0.7f) : 0;
        ambTarget[8] = !cave && water > 30 ? 0.4f + (water - 30) / 34.f * 0.6f : 0; ambTarget[9] = fire * 0.9f;
        if (cave) musicBiomeWant = 3; else if (snowB) musicBiomeWant = 4; else if (water > 45 || playerOnWater()) musicBiomeWant = 5;
    }

    /* movement */
    float mx = 0, my = 0;
    if (in->down['A'] || in->down[K_LEFT]) mx -= 1;
    if (in->down['D'] || in->down[K_RIGHT]) mx += 1;
    if (in->down['W'] || in->down[K_UP]) my -= 1;
    if (in->down['S'] || in->down[K_DOWN]) my += 1;
    sitTick(dt, &mx, &my);
    for (int e = 0; e < NEF; e++) if (S.eff[e] > 0) { S.eff[e] -= dt; if (S.eff[e] < 0) S.eff[e] = 0; }
    float MH = maxHp();
    if (S.eff[EF_REGEN] > 0) S.hp = clampf(S.hp + 2.0f * dt, 0, MH);
    if (S.eff[EF_BLESS] > 0) S.hp = clampf(S.hp + 0.8f * dt, 0, MH);
    if (S.acc.item == I_ACC_LIFE) S.hp = clampf(S.hp + 0.5f * dt, 0, MH);
    if (enchOf(&S.armor, E_REGEN)) S.hp = clampf(S.hp + 0.3f * enchOf(&S.armor, E_REGEN) * dt, 0, MH);
    if (S.eff[EF_POISON] > 0 && S.hp > 1) S.hp -= 1.6f * dt;
    if (S.eff[EF_BURN] > 0) { if (S.armor.item == I_ARMORDRAGON) S.eff[EF_BURN] = 0; else { S.hp -= 3.0f * dt; if (rnd() % 3 == 0) burst(S.px + frand() * 0.6f - 0.3f, S.py - 0.6f, frand() < 0.5f ? 0xff7020 : 0xffd040, 1, 1.5f); } }
    if (in->pressed['F'] && S.riding) dismountHorse();
    canSwimNow = S.creative || (!S.riding && (countItem(I_BOAT) > 0 || countItem(I_SHIP) > 0 || S.acc.item == I_ACC_WINGS));
    int onWater = playerOnWater();
    v11Shift = in->down[K_SHIFT];
    int run = in->down[K_SHIFT] && S.hunger > 5 && S.thirst > 5;
    float sp = run ? 6.0f : 4.0f;
    if (S.riding) sp = (run ? 9.5f : 7.5f) * (S.horseShoe ? 1.25f : 1);
    else if (onWater && countItem(I_SHIP) > 0) sp = run ? 10.0f : 8.0f;
    else if (onWater && countItem(I_BOAT) > 0) sp = run ? 6.8f : 5.5f;
    if (S.eff[EF_SPEED] > 0) sp *= 1.5f;
    if (S.acc.item == I_ACC_WIND) sp *= 1.25f;
    if (S.acc.item == I_ACC_WINGS) sp *= 1.35f;
    if (S.creative) sp *= 1.6f;
    if (S.eff[EF_CHILL] > 0) sp *= 0.6f;
    int g0 = biomeAtPlayer();
    if (!S.riding && (g0 == G_SNOW || g0 == G_FARM || g0 == G_SWAMP)) sp *= 0.85f;
    if (g0 == G_FLOOR || g0 == G_CARPET || g0 == G_PATH) sp *= 1.1f;
    if (inW((int)S.px, (int)S.py) && S.obj[(int)S.py][(int)S.px] == O_WEB && S.acc.item != I_ACC_WINGS) sp *= 0.35f;
    v9PlayerTick(dt, &sp);
    v10Tick(dt);
    if (comboT > 0 && (comboT -= dt) <= 0) comboN = 0;
    if (dodgeCd > 0) dodgeCd -= dt;
    if (in->pressed[' '] && dodgeCd <= 0 && dodgeT <= 0 && !S.riding && playerDeadT <= 0 && !onWater) {   /* 6.0: dodge roll */
        float dx = mx, dy = my; if (!dx && !dy) { dx = S.face == 2 ? -1 : S.face == 3 ? 1 : 0; dy = S.face == 1 ? -1 : S.face == 0 ? 1 : 0; }
        float l = hypotf(dx, dy); if (l > 0) { dodgeDX = dx / l; dodgeDY = dy / l; dodgeT = 0.2f; dodgeCd = 0.9f; sfx_play(SFX_SWING, 0.6f, 0.7f); S.hunger = clampf(S.hunger - 0.3f, 0, 100); }
    }
    if (dodgeT > 0) {
        dodgeT -= dt; moveBox(&S.px, &S.py, dodgeDX * 15 * dt, dodgeDY * 15 * dt, 0.3f, 0);
        fxDodgeTrail();
    }
    if (S.caveCd > 0) S.caveCd -= dt;
    if (mx || my) {
        float l = sqrtf(mx * mx + my * my); mx /= l; my /= l;
        float ox = S.px, oy = S.py;
        moveBox(&S.px, &S.py, mx * sp * dt, my * sp * dt, 0.3f, 0);
        if (mx && my) {   /* diagonal into a wall: slide along it at full speed instead of 70% */
            float extra = sp * dt * 0.29f;
            if (S.px == ox && S.py != oy) moveBox(&S.px, &S.py, 0, (my < 0 ? -1 : 1) * extra, 0.3f, 0);
            else if (S.py == oy && S.px != ox) moveBox(&S.px, &S.py, (mx < 0 ? -1 : 1) * extra, 0, 0.3f, 0);
        }
        float moved = hypotf(S.px - ox, S.py - oy);
        S.distAcc += moved; while (S.distAcc >= 1) { S.distAcc -= 1; S.stat[ST_DIST]++; if (onWater) S.stat[ST_SAIL]++; }
        caveTravel();
        if (fabsf(mx) > 0.3f) S.face = mx < 0 ? 2 : 3; else S.face = my < 0 ? 1 : 0;   /* diagonal: show the side sprite */
        { int before = (int)walkT; walkT += dt * (run ? 12 : 8);
          if ((int)walkT != before) { int gg = S.ground[(int)S.py][(int)S.px];
              int ss = gg == G_STONE ? SFX_STEP_STONE : gg == G_FLOOR ? SFX_STEP_WOOD : gg == G_SNOW ? SFX_STEP_SNOW : (gg == G_SAND || gg == G_DESERT) ? SFX_STEP_SAND : SFX_STEP_GRASS;
              sfx_play_pan(ss, run ? 0.5f : 0.38f, pv(), ((int)walkT & 1) ? -0.15f : 0.15f); } }
        if (fish.on && hypotf(fish.x - S.px, fish.y - S.py) > 6) fish.on = 0;
    } else walkT = 0;

    /* survival stats */
    float drain = (run && (mx || my) && !S.riding ? 2.0f : 1.0f) * DIFF_DRAIN[S.diff] * (1 - 0.1f * S.skill[SK_SURV]);
    if (seasonOf(S.day) == 1 && S.py < SURF) drain *= 1.1f;
    float tdrain = drain * (S.rain ? 0.5f : 1.0f);
    {
        float L = lightLevel();
        float target = 82 - (1 - L) * 60 + (S.py < SURF ? seasonTemp() * (1 - 0.3f * S.skill[SK_SURV] / 5) : 0);
        if (S.py >= CAVE0) target = 64;
        if (g0 == G_SNOW) target -= 38;
        if (g0 == G_DESERT) target += L > 0.6f ? 22 : -15;
        if (g0 == G_JUNGLE || g0 == G_SAVANNA) target += L > 0.6f ? 10 : 0;
        if (g0 == G_SWAMP) target -= 5;
        if (g0 == G_STONE) target -= 8;
        if (S.rain) target -= 14;
        target += v13TempMod();
        if (g0 == G_FLOOR) target += 15;
        if (g0 == G_CARPET) target += 22;
        if (nearObj(O_CAMPFIRE, 4) || nearObj(O_FURNACE, 3) || nearObj(O_FIREPLACE, 5)) { if (target < 82) target = 82; } else if (nearObj(O_TORCH, 2)) { target += 22; if (target > 82) target = 82; }
        if (selSlot()->item == I_TORCH || selSlot()->item == I_LANTERN) target += 12;
        target += armorWarm(S.armor.item) + 12 * enchOf(&S.armor, E_WARMTH);
        if ((S.eff[EF_WARM] > 0 || S.acc.item == I_ACC_FIRE) && target < 72) target = 72;
        target = clampf(target, 0, 100);
        float rate = target > S.temp ? 6.0f : 1.6f * DIFF_DRAIN[S.diff];
        if (fabsf(target - S.temp) < rate * dt) S.temp = target; else S.temp += (target > S.temp ? rate : -rate) * dt;
        if (S.temp < 20) { S.hp -= 0.9f * dt; setDmgSrc("Zimno"); }
        if (S.temp > 96) tdrain *= 2.2f;
    }
    S.hunger = clampf(S.hunger - 0.11f * drain * dt, 0, 100);   /* 6.2: twice as slow */
    S.thirst = clampf(S.thirst - 0.15f * tdrain * dt, 0, 100);
    if (S.hunger <= 0) { S.hp -= 1.2f * dt; setDmgSrc("Głód"); }
    if (S.thirst <= 0) { S.hp -= 1.2f * dt; setDmgSrc("Pragnienie"); }
    S.toilet = clampf(S.toilet + 0.11f * DIFF_DRAIN[S.diff] * dt, 0, 100);
    if (S.toilet >= 100) S.hp -= 0.6f * dt;
    if (S.creative) { S.hp = maxHp(); S.hunger = S.thirst = 100; S.temp = 80; S.toilet = 0; S.eff[EF_POISON] = S.eff[EF_BURN] = S.eff[EF_CHILL] = 0; }
    if (S.hp <= 0) { die(); return; }
    if (S.hunger > 55 && S.thirst > 55 && S.hp < MH && S.temp >= 20) S.hp = clampf(S.hp + 0.7f * dt, 0, MH);
    if (in->pressed['Q']) dropHeld(in->down[K_SHIFT]);
    if (in->pressed['G']) {
        if (S.toilet >= 25) {
            int tx = (int)S.px, ty = (int)S.py;
            if (S.obj[ty][tx] == O_NONE || S.obj[ty][tx] == O_GRASS || S.obj[ty][tx] == O_FLOWER) S.obj[ty][tx] = O_POO;
            S.toilet = 0; sfx_play(SFX_BREAKPLANT, 0.6f, 0.8f);
        }
    }
    {
        static int hintT, hintC;
        if (S.toilet > 85 && !hintT) setMsgC("Musisz do toalety - naciśnij G.", 0xd0b080);
        if (S.temp < 25 && !hintC) setMsgC("Zimno! Ogrzej się przy ognisku.", 0xa0c8ff);
        hintT = S.toilet > 80; hintC = S.temp < 30;
    }
    if (S.hp <= 0) { die(); return; }

    for (int k = 0; k < 9; k++) if (in->pressed['1' + k]) S.sel = k;
    if (in->wheel) { S.sel = ((S.sel - in->wheel) % 9 + 9) % 9; }

    /* targeting */
    float wx = (in->mx + camx) / TS, wy = (in->my + camy) / TS;
    tgx = (int)floorf(wx); tgy = (int)floorf(wy);
    int reach = inW(tgx, tgy) && hypotf(tgx + 0.5f - S.px, tgy + 0.5f - S.py) < 2.8f;
    if (atkCd > 0) atkCd -= dt;
    if (swingT > 0) swingT -= dt;
    if (drinkCd > 0) drinkCd -= dt;

    Slot *cur = selSlot(); int ctool = cur->item ? IT[cur->item].tool : 0;
    fishGameTick(in, dt);
    /* fishing */
    if (fish.on) {
        if (ctool != T_ROD) fish.on = 0;
        else if (!fish.bite) { fish.t -= dt; if (fish.t <= 0) { fish.bite = 1; fish.bt = 1.3f; sfx_play(SFX_PLOP, 0.9f, 1); burst(fish.x, fish.y, 0xffffff, 6, 1.5f); } }
        else { fish.bt -= dt; if (fish.bt <= 0) { fish.bite = 0; fish.t = (2 + frand() * 5) * v9FishSpeed(); } }
    }
    Mob *mm = mobAtMouse(wx, wy);
    if (in->lmbp && ctool == T_ROD) {
        if (fish.on) {
            if (fish.bite) fishGameStart(fish.x, fish.y);   /* 6.2: the catch is a little timing game */
            fish.on = 0;
        } else if (inW(tgx, tgy) && S.ground[tgy][tgx] <= G_DEEP && S.ground[tgy][tgx] >= G_WATER && hypotf(tgx + 0.5f - S.px, tgy + 0.5f - S.py) < 5) {
            fish.on = 1; fish.bite = 0; fish.x = tgx + 0.5f; fish.y = tgy + 0.5f; fish.t = (2 + frand() * 5) * (S.acc.item == I_ACC_SEA ? 0.6f : 1) * v9FishSpeed(); sfx_play(SFX_SPLASH, 0.6f, 1);
            burst(fish.x, fish.y, 0x9ad8f8, 5, 1.5f);
        }
    } else if (in->lmb && ctool == T_WAND) {
        v10Cast(wx, wy, 0);
    } else if (in->lmb && ctool == T_BOW) {
        if (atkCd <= 0) {
            if (countItem(I_ARROW) > 0) {
                removeItem(I_ARROW, 1); sfx_play(SFX_BOW, 0.8f, pv());
                Slot *bs = selSlot();
                float admg = (9 + (S.day > 5 ? 2 : 0)) * (S.eff[EF_STR] > 0 ? 2 : 1) * (1 + 0.2f * enchOf(bs, E_POWER)) * (1 + 0.12f * S.skill[SK_BOW]) * (1 + 0.1f * bs->lvl);
                int queen = bs->item == I_QUEENBOW, n = queen ? 3 : 1 + (enchOf(bs, E_MULTI) ? (enchOf(bs, E_MULTI) >= 2 ? 2 : 1) : 0);
                int kind = queen ? PJ_POISON : enchOf(bs, E_FLAME) ? PJ_FIREARROW : PJ_ARROW;
                if (queen) admg *= 1.5f;
                float a0 = atan2f(wy - (S.py - 0.4f), wx - S.px);
                for (int k = 0; k < n; k++) {
                    float a = a0 + (k - (n - 1) / 2.f) * 0.14f, tx2 = S.px + cosf(a) * 5, ty2 = S.py - 0.4f + sinf(a) * 5;
                    shootArrow(S.px, S.py - 0.4f, tx2, ty2, 16, admg, 0); arrows[lastArrow].owner = myId; arrows[lastArrow].kind = kind;
                    if (netMode == NM_CLIENT) { arrows[lastArrow].dmg = 0; WBuf b; wb_init(&b, MSG_ARROW); wb_f32(&b, S.px); wb_f32(&b, S.py - 0.4f); wb_f32(&b, tx2); wb_f32(&b, ty2); wb_f32(&b, admg); wb_u8(&b, kind); netSendTo(0, &b, 1); }
                }
                atkCd = 0.55f * (1 - 0.08f * S.skill[SK_BOW]); wearTool();
                if (fabsf(wx - S.px) > fabsf(wy - S.py)) S.face = wx < S.px ? 2 : 3; else S.face = wy < S.py ? 1 : 0;
            } else if (in->lmbp) setMsg("Nie masz strzał! Zrób je przy stole.");
        }
    } else if (in->lmb) {
        float areach = (ctool == T_SPEAR ? 3.3f : 2.2f) + 0.5f * (mm ? MI[mm->type].scale - 1 : 0);
        int pvpT = (S.pvp && netMode != NM_NONE) ? remotePlayerAt(wx, wy, areach) : -1;
        if (factionSameTeam(pvpT, myId)) pvpT = -1;   /* no hitting your own team */
        if (pvpT >= 0 && !(mm && hypotf(mm->x - S.px, mm->y - S.py) < areach && MI[mm->type].kind == K_HOSTILE)) {
            if (atkCd <= 0) { pvpAttack(pvpT, meleeDmg()); atkCd = 0.45f; swingT = 0.2f; sfx_play(SFX_SWING, 0.5f, pv()); }
            harvest = 0;
        } else if (mm && MI[mm->type].kind != K_ALLY && MI[mm->type].kind != K_TRADER && MI[mm->type].kind != K_VILLAGER && hypotf(mm->x - S.px, mm->y - S.py) < areach) {
            if (atkCd <= 0) {
                doAttack(mm);
                if (fabsf(wx - S.px) > fabsf(wy - S.py)) S.face = wx < S.px ? 2 : 3; else S.face = wy < S.py ? 1 : 0;
            }
            harvest = 0;
        } else if (reach) {
            int o = S.obj[tgy][tgx], g = S.ground[tgy][tgx];
            if (ctool == T_SHOVEL && o == O_NONE && (g == G_SAND || g == G_DESERT || g == G_SWAMP || g == G_SNOW)) {
                if (hvx != tgx || hvy != tgy) { hvx = tgx; hvy = tgy; harvest = 0; }
                harvest += dt; swingT = swingT > 0 ? swingT : 0.25f;
                { static float digT; digT -= dt; if (digT <= 0) { digT = 0.3f; sfx_play(g == G_SNOW ? SFX_STEP_SNOW : SFX_STEP_SAND, 0.8f, 0.8f); } }
                if (harvest >= 0.6f) {
                    int it = g == G_SWAMP ? I_CLAY : g == G_SNOW ? I_ICE : I_SAND;
                    giveItem(it, 1, tgx + 0.5f, tgy + 0.5f); burst(tgx + 0.5f, tgy + 0.5f, g == G_SWAMP ? 0x6a6a5a : 0xe0d090, 8, 2); wearTool(); harvest = 0;
                }
            } else if (ctool == T_HOE && (o == O_NONE || o == O_GRASS || o == O_FLOWER || o == O_FLOWER2) && (g == G_GRASS || g == G_FOREST || g == G_SAND || g == G_SNOW || g == G_SAVANNA || g == G_JUNGLE || g == G_SWAMP || g == G_MYCEL)) {
                if (hvx != tgx || hvy != tgy) { hvx = tgx; hvy = tgy; harvest = 0; }
                harvest += dt; swingT = swingT > 0 ? swingT : 0.25f;
                if (harvest >= 0.5f) { sfx_play(SFX_BREAKPLANT, 0.8f, 0.7f); S.ground[tgy][tgx] = G_FARM; S.obj[tgy][tgx] = O_NONE; burst(tgx + 0.5f, tgy + 0.5f, 0x7a5232, 8, 2); wearTool(); harvest = 0; }
            } else if (S.creative && o != O_NONE && OB[o].hard > 0) {
                static float cbT; cbT -= dt;
                if (in->lmbp || cbT <= 0) {
                    cbT = 0.18f;
                    if (isStorage(o)) { int c = chestAt(tgx, tgy); if (c >= 0) S.chest[c].used = 0; }
                    burst(tgx + 0.5f, tgy + 0.5f, 0x9a9a9a, 8, 2); sfxAt(OB[o].tool == T_PICK ? SFX_BREAKSTONE : SFX_BREAKWOOD, tgx + 0.5f, tgy + 0.5f, 0.7f, 1.1f);
                    S.obj[tgy][tgx] = O_NONE; S.ohp[tgy][tgx] = 0; swingT = 0.2f;
                }
            } else if (o != O_NONE && OB[o].hard > 0) {
                if (hvx != tgx || hvy != tgy) { hvx = tgx; hvy = tgy; harvest = 0; }
                int tier; float mult = toolMult(OB[o].tool, &tier);
                if (OB[o].req && (OB[o].tool != T_PICK || tier < OB[o].req)) {
                    if (in->lmbp) { char b[64]; snprintf(b, 64, "Potrzebujesz: %s lub lepszego", pickName(OB[o].req)); setMsgC(b, 0xff9060); }
                } else {
                    harvest += dt * mult; swingT = swingT > 0 ? swingT : 0.25f;
                    { static float hitT; hitT -= dt; if (hitT <= 0) { hitT = 0.32f;
                        int snd = (OB[o].tool == T_PICK) ? SFX_MINE : (OB[o].tool == T_AXE) ? SFX_CHOP : SFX_BREAKPLANT;
                        if (snd == SFX_BREAKPLANT && OB[o].hard < 0.5f) snd = -1;
                        if (snd >= 0) sfx_play(snd, 0.75f, pv()); } }
                    if (fabsf(tgx + 0.5f - S.px) > fabsf(tgy + 0.5f - S.py)) S.face = tgx + 0.5f < S.px ? 2 : 3; else S.face = tgy + 0.5f < S.py ? 1 : 0;
                    if (rnd() % 7 == 0) burst(tgx + 0.5f, tgy + 0.5f, (o == O_TREE || o == O_PINE) ? 0x8a5a2b : 0x9a9a9a, 1, 2);
                    if (o == O_CACTUS && rnd() % 30 == 0) { S.hp -= 1; popup(S.px, S.py - 1, "Au! -1", 0xff8080); }
                    if (harvest >= OB[o].hard) { finishHarvest(tgx, tgy); harvest = 0; }
                }
            } else if (o == O_NONE && g == G_WATER && drinkCd <= 0) drink(18, tgx + 0.5f, tgy + 0.5f);
        }
    } else harvest = 0;
    if (in->rmbp) rightClick(tgx, tgy, reach, wx, wy);
    rowTick(in, tgx, tgy, reach, wx, wy);

    if (netMode == NM_CLIENT) updateArrows(dt); else updateMobs(dt);
    for (int k = 0; k < S.nst; k++) if (!S.st[k].found && hypotf(S.st[k].x - S.px, S.st[k].y - S.py) < 7) {
        S.st[k].found = 1; S.stat[ST_STRUCTS]++; gainXP(10, S.px, S.py);
        if (S.st[k].type == SR_ISLAND) S.stat[ST_ISLANDS]++;
        if (S.st[k].type == SR_VILLAGE) { S.stat[ST_VILLAGES]++; say("Mieszkaniec", "Witaj w naszej wiosce! Kowal ulepszy broń, rolnik i kapłan handlują, a mieszkańcy mają dla ciebie zadania."); }
        char b[64]; snprintf(b, 64, "Odkryto: %s!", SRNAME[S.st[k].type]); setMsgC(b, 0xffe080); sfx_play(SFX_DISCOVER, 0.9f, 1);
    }
    if (S.rain && S.storm && netMode != NM_CLIENT && S.py < SURF && frand() < dt * 0.11f) {
        lightningT = 0.35f; thunderDelay = 0.2f + frand() * 1.6f;
        float lx = S.px + frand() * 30 - 15, ly = S.py + frand() * 20 - 10; int ix = (int)lx, iy = (int)ly;
        if (inW(ix, iy)) { burst(lx, ly, 0xffffa0, 20, 5); if (isTree(S.obj[iy][ix]) && frand() < 0.5f) S.obj[iy][ix] = O_DEADBUSH; }
    }
    if (thunderDelay > 0) { thunderDelay -= dt; if (thunderDelay <= 0) { sfx_play(SFX_THUNDER, 0.9f, 0.9f + frand() * 0.2f); shake = 0.15f; } }
    updateQuests();
    if (S.hp <= 0) die();
}
