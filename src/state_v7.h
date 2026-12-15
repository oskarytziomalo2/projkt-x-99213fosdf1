/* 5.0 - 5.7 world layout (400x400 surface + 400x400 caves), used only to convert old saves */
typedef struct {
    uint32_t magic;
    uint8_t ground[800][400], obj[800][400];
    int16_t ohp[800][400];
    float px, py, hp, hunger, thirst, temp, toilet, time;
    int face, day, sel, diff, quest, rain, storm;
    Slot inv[36]; Slot armor, acc;
    Mob mob[MAXMOB];
    Chest chest[160];
    Struct st[96]; int nst;
    uint32_t rng;
    float spawnT, animalT, growT, weatherT, traderT;
    float eff[NEF];
    int stat[Q_STATS];
    uint8_t crafted[256];
    float spawnX, spawnY, bedX, bedY; int hasBed;
    uint8_t explored[800][50];
    Grave graves[MAXGRAVE];
    int xp, level, skillPts, skill[8];
    uint32_t ach[2];
    int vqType, vqItem, vqNeed, vqHave, vqReward, vqVillage;
    int raidOn, raidVillage; float raidT;
    int riding, horseSeed, pvp, lastSeason;
    float caveCd, distAcc;
    int creative; float playTime; char worldName[32]; int stoneThinned;
    int reserved[5];
    /* v9 (5.3) - everything from here on is zero in older saves */
    float tornX, tornY, tornVX, tornVY, tornT, meteorCd;
    int treasureX, treasureY, hasTreasure, v9done;
    int reserved2[24];
    /* 5.6 - zero in older saves */
    float mana; int manaCrystals;
    struct { int16_t x, y; char t[28]; } signs[48];
    int reserved3[32];
} StateV7;
