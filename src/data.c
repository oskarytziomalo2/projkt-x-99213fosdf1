/* ================= game data: ground, objects, items, recipes, mobs, state ================= */

/* ---------------- ground ---------------- */
enum { G_GRASS, G_FOREST, G_SAND, G_DESERT, G_SNOW, G_STONE, G_WATER, G_DEEP, G_FARM, G_FLOOR,
       G_SWAMP, G_JUNGLE, G_SAVANNA, G_MYCEL, G_CARPET, G_CAVE, G_LAVA, G_CAVEMOSS, G_PATH, G_DUNGEON, G_BRIDGE, G_ASH, G_CHERRY, G_CRYSTAL, G_COUNT };
static const int GLAYER[G_COUNT] = {4, 4, 2, 2, 5, 3, 1, 0, 9, 9, 3, 5, 4, 5, 9, 3, 1, 4, 9, 9, 9, 3, 5, 4};
static const char *GNAME[G_COUNT] = {"Łąka", "Las", "Plaża", "Pustynia", "Tajga", "Góry", "Woda", "Głęboka woda", "Pole", "Podłoga",
                                     "Bagno", "Dżungla", "Sawanna", "Grzybowy las", "Dywan", "Jaskinia", "Lawa", "Mszysta jaskinia", "Ścieżka", "Loch", "Most", "Wulkan", "Wiśniowy gaj", "Kryształowa jaskinia"};

/* ---------------- objects ---------------- */
enum { O_NONE, O_TREE, O_PINE, O_BIRCH, O_ACACIA, O_PALM, O_JUNGLETREE, O_WILLOW, O_BIGSHROOM, O_CACTUS, O_BAMBOO,
       O_ROCK, O_COAL, O_IRON, O_GOLD, O_DIAMOND, O_EMERALD, O_ICE,
       O_BUSH, O_BUSHE, O_FLOWER, O_FLOWER2, O_SUNFLOWER, O_GRASS, O_MUSHROOM, O_SHROOMG, O_REEDS, O_LILY, O_PUMPKIN,
       O_WILDCARROT, O_WILDPOTATO, O_DEADBUSH, O_SHELL, O_BONES,
       O_SAPLING, O_WHEAT, O_CARROTS, O_POTATOES,
       O_WALLW, O_WALLS, O_BRICKW, O_GLASSW, O_DOOR, O_FENCE, O_CAMPFIRE, O_TORCH, O_LAMP, O_BED, O_TABLE, O_CHAIR,
       O_SPIKES, O_TOWER, O_POO, O_WORKBENCH, O_FURNACE, O_CAULDRON, O_WELL, O_CHEST, O_ALTAR, O_GRAVE,
       O_CAVEROCK, O_STALAG, O_CAVEDOWN, O_CAVEUP, O_RUBY, O_AMETHYST, O_OBSIDIAN, O_WEB, O_ENCHANT, O_HAY,
       O_BOOKSHELF, O_SOFA, O_WARDROBE, O_PLANTPOT, O_PAINTING, O_FIREPLACE, O_BARREL, O_CANDLE, O_NIGHTSTAND, O_CLOCK,
       O_DWALL, O_DCRACK, O_LEVER, O_VAULTDOOR, O_SPIKETRAP, O_ARROWTRAP, O_URN, O_APPLETREE, O_CHERRYTREE, O_GRAPEVINE,
       O_GREENHOUSE, O_AQUARIUM, O_STOVE, O_METEOR, O_WRECK, O_MAST,
       O_CWALL1, O_CWALL2, O_CWALL3, O_CWALL4, O_CWALL5, O_CWALL6, O_ROOF, O_STAIRS, O_SIGN, O_BANNER, O_LAMPPOST, O_BOULDER, O_BELL,
       /* 6.2 */ O_BEDROCK, O_ABYSSORE, O_ABYSSPORTAL, O_ABYSSALTAR, O_BENCH, O_ARMCHAIR, O_STOOL, O_DESK, O_BATH, O_TOILET, O_FLOORLAMP, O_CHANDELIER,
       O_PIANO, O_MIRROR, O_VASE, O_CABINET, O_COUNT };

/* ---------------- items ---------------- */
enum { I_NONE,
       I_WOOD, I_STONE, I_COAL, I_IRONORE, I_IRON, I_GOLDORE, I_GOLD, I_DIAMOND, I_EMERALD,
       I_FIBER, I_LEATHER, I_FUR, I_WOOL, I_FEATHER, I_BONE, I_STRING, I_SLIMEBALL,
       I_SAND, I_GLASS, I_CLAY, I_BRICK, I_REED, I_BAMBOO, I_SHELL, I_ICE, I_SUGAR, I_BOTTLE, I_EGG,
       I_SEEDS, I_WHEAT, I_SAPLING, I_MUSHROOM, I_SHROOMG,
       I_BERRY, I_APPLE, I_CACTUSF, I_CARROT, I_POTATO, I_BAKEDPOTATO, I_PUMPKIN, I_COCONUT, I_BANANA,
       I_RAWMEAT, I_COOKED, I_RAWCHICK, I_COOKCHICK, I_FISH, I_COOKFISH, I_FRIEDEGG,
       I_BREAD, I_SOUP, I_STEW, I_SALAD, I_PIE, I_CAKE, I_COOKIE,
       I_POT_HEAL, I_POT_REGEN, I_POT_SPEED, I_POT_STR, I_POT_NIGHT, I_POT_WARM,
       I_PICK1, I_PICK2, I_PICK3, I_PICK4, I_AXE1, I_AXE2, I_AXE3, I_AXE4, I_SWORD1, I_SWORD2, I_SWORD3, I_SWORD4,
       I_SPEAR, I_HOE, I_SHOVEL, I_SHEARS, I_ROD, I_BOW, I_ARROW, I_LANTERN,
       I_BUCKET, I_BUCKET_W, I_BUCKET_M, I_SKIN_E, I_SKIN_F, I_BANDAGE, I_MEDKIT,
       I_ARMOR1, I_ARMORF, I_ARMOR3, I_ARMOR4,
       I_ACC_WIND, I_ACC_LIFE, I_ACC_FIRE, I_ACC_OWL, I_ACC_SEA,
       I_WALLW, I_WALLS, I_BRICKW, I_GLASSW, I_DOOR, I_FENCE, I_FLOOR, I_CARPET, I_CAMPFIRE, I_TORCH, I_LAMP, I_BED,
       I_TABLE, I_CHAIR, I_SPIKES, I_TOWER, I_WORKBENCH, I_FURNACE, I_CAULDRON, I_WELL, I_CHEST, I_ALTAR,
       I_CRYSTAL, I_GOLEMCORE, I_CROWN, I_MAP, I_KINGSWORD,
       I_RUBY, I_AMETHYST, I_OBSIDIAN, I_SPIDEREGG, I_ICECORE, I_QUEENEYE, I_DRAGONSCALE, I_TOTEMICE, I_BAIT, I_DRAGONEGG,
       I_ARMORICE, I_ARMORDRAGON, I_QUEENBOW, I_DRAGONSWORD, I_ACC_WINGS, I_PICK5, I_SWORD5, I_ENCHTABLE, I_SADDLE, I_BOAT,
       I_BOOKSHELF, I_SOFA, I_WARDROBE, I_PLANTPOT, I_PAINTING, I_FIREPLACE, I_BARREL, I_CANDLE, I_NIGHTSTAND, I_CLOCK,
       I_CHERRY, I_GRAPES, I_APPLESAP, I_CHERRYSAP, I_GRAPESEED, I_GREENHOUSE, I_SALMON, I_GOLDFISH, I_PUFFER, I_LEGENDFISH,
       I_SEACHEST, I_ROD2, I_ROD3, I_WORM, I_AQUARIUM, I_STOVE, I_FISHSOUP, I_PIZZA, I_APPLEPIE, I_CHERRYPIE, I_FRUITSALAD,
       I_GRAPEJUICE, I_SUSHI, I_STARMETAL, I_STARSWORD, I_SHIP, I_TREASUREMAP,
       I_SEGG_ZKING, I_SEGG_ICE, I_SEGG_SPIDER, I_SEGG_DRAGON, I_SEGG_WARDEN, I_SEGG_PIRATE, I_SEGG_ZOMBIE,
       I_MANADUST, I_POT_MANA, I_MANACRYSTAL, I_WAND_FIRE, I_WAND_ICE, I_WAND_BOLT, I_STAFF_LIFE, I_STAFF_STAR,
       I_DYE1, I_DYE2, I_DYE3, I_DYE4, I_DYE5, I_DYE6, I_CWALL1, I_CWALL2, I_CWALL3, I_CWALL4, I_CWALL5, I_CWALL6,
       I_ROOF, I_STAIRS, I_SIGN, I_BANNER, I_LAMPPOST, I_BRIDGE, I_BELL, I_BAG1, I_BAG2, I_BAG3,
       /* 6.2 */ I_BENCH, I_ARMCHAIR, I_STOOL, I_DESK, I_BATH, I_TOILET, I_FLOORLAMP, I_CHANDELIER, I_PIANO, I_MIRROR, I_VASE, I_CABINET,
       I_HORSESHOE, I_HORSEARMOR, I_ABYSSKEY, I_ABYSSSHARD, I_ABYSSHEART, I_ABYSSBLADE, I_ABYSSARMOR, I_ABYSSPICK, I_COUNT };

enum { T_NONE, T_PICK, T_AXE, T_SWORD, T_HOE, T_ROD, T_BOW, T_ARMOR, T_SHOVEL, T_SHEARS, T_SPEAR, T_ACC, T_POTION, T_BUCKET, T_WAND };
#define PL_FLOOR 200   /* 5.9.3: were 100-106, which clashed with objects 100-106 (stairs, sign, banner, lamp post...) */
#define PL_GOLEM 201
#define PL_SEED 202
#define PL_SAPLING 203
#define PL_CARROT 204
#define PL_POTATO 205
#define PL_CARPET 206

typedef struct { const char *name, *desc; int spr, stack, tool, tier, place; float food, drink, heal; } ItemInfo;

static const uint32_t TIERC[6] = {0, 0xa87444, 0x9a9a9a, 0xe4ecf4, 0x6ae0e8, 0xe82848};
static const uint32_t TIERD[6] = {0, 0x5c3a1a, 0x505050, 0x7a8494, 0x2a8a98, 0x801028};
static const int TOOLDUR[6] = {0, 60, 150, 340, 900, 1600};
static const char *TIERN[6] = {"", "drewno", "kamień", "żelazo", "diament", "rubin"};

static const ItemInfo IT[I_COUNT] = {
    {"", "", 0, 0, 0, 0, 0, 0, 0, 0},
    {"Drewno", "Podstawowy materiał. Zetnij drzewo.", SPR_I_WOOD, 99, 0, 0, 0, 0, 0, 0},
    {"Kamień", "Wykop skałę kilofem.", SPR_I_STONE, 99, 0, 0, 0, 0, 0, 0},
    {"Węgiel", "Paliwo do pieca i pochodni.", SPR_I_COAL, 99, 0, 0, 0, 0, 0, 0},
    {"Ruda żelaza", "Przetop w piecu na sztabkę.", SPR_I_IRONORE, 99, 0, 0, 0, 0, 0, 0},
    {"Sztabka żelaza", "Do mocnych narzędzi i zbroi.", SPR_I_IRON, 99, 0, 0, 0, 0, 0, 0},
    {"Ruda złota", "Przetop w piecu na sztabkę.", SPR_I_GOLDORE, 99, 0, 0, 0, 0, 0, 0},
    {"Sztabka złota", "Do magicznych przedmiotów.", SPR_I_GOLD, 99, 0, 0, 0, 0, 0, 0},
    {"Diament", "Najtwardszy materiał.", SPR_I_DIAMOND, 99, 0, 0, 0, 0, 0, 0},
    {"Szmaragd", "Waluta kupca. Rośnie w dżungli i górach.", SPR_I_EMERALD, 99, 0, 0, 0, 0, 0, 0},
    {"Włókno", "Z wysokiej trawy i wierzb.", SPR_I_FIBER, 99, 0, 0, 0, 0, 0, 0},
    {"Skóra", "Ze zwierząt. Na zbroję i bukłak.", SPR_I_LEATHER, 99, 0, 0, 0, 0, 0, 0},
    {"Futro", "Z wilków i niedźwiedzi. Bardzo ciepłe.", SPR_I_FUR, 99, 0, 0, 0, 0, 0, 0},
    {"Wełna", "Ostrzyż owcę nożycami.", SPR_I_WOOL, 99, 0, 0, 0, 0, 0, 0},
    {"Pióro", "Z kur, papug i pingwinów.", SPR_I_FEATHER, 99, 0, 0, 0, 0, 0, 0},
    {"Kość", "Oswój nią wilka (PPM na wilka).", SPR_I_BONE, 99, 0, 0, 0, 0, 0, 0},
    {"Nić", "Z pająków i skorpionów.", SPR_I_STRING, 99, 0, 0, 0, 0, 0, 0},
    {"Kula szlamu", "Lepka. Przydaje się w alchemii.", SPR_I_SLIMEBALL, 99, 0, 0, 0, 0, 0, 0},
    {"Piasek", "Wykop łopatą. Przetop na szkło.", SPR_I_SAND, 99, 0, 0, 0, 0, 0, 0},
    {"Szkło", "Na okna, butelki i latarnie.", SPR_I_GLASS, 99, 0, 0, 0, 0, 0, 0},
    {"Glina", "Wykop łopatą na bagnie.", SPR_I_CLAY, 99, 0, 0, 0, 0, 0, 0},
    {"Cegła", "Wypalona glina. Na mocne mury.", SPR_I_BRICK, 99, 0, 0, 0, 0, 0, 0},
    {"Trzcina", "Rośnie na bagnach. Daje cukier.", SPR_I_REED, 99, 0, 0, 0, 0, 0, 0},
    {"Bambus", "Lekki i mocny. Rośnie w dżungli.", SPR_I_BAMBOO, 99, 0, 0, 0, 0, 0, 0},
    {"Muszelka", "Z plaży. Do naszyjnika.", SPR_I_SHELL, 99, 0, 0, 0, 0, 0, 0},
    {"Lód", "Z tajgi. Chłodzi w upale (PPM).", SPR_I_ICE, 99, 0, 0, 0, 0, 12, 0},
    {"Cukier", "Do ciast i mikstur.", SPR_I_SUGAR, 99, 0, 0, 0, 0, 0, 0},
    {"Butelka", "Napełnij w kotle miksturą.", SPR_I_BOTTLE, 99, 0, 0, 0, 0, 0, 0},
    {"Jajko", "PPM na kurę, aby zebrać.", SPR_I_EGG, 99, 0, 0, 0, 0, 0, 0},
    {"Nasiona", "Posadź na polu (motyka) - PPM.", SPR_I_SEEDS, 99, 0, 0, PL_SEED, 0, 0, 0},
    {"Pszenica", "Na chleb, ciasta i ciastka.", SPR_I_WHEAT, 99, 0, 0, 0, 0, 0, 0},
    {"Sadzonka", "Posadź - wyrośnie drzewo.", SPR_SAPLING, 99, 0, 0, PL_SAPLING, 0, 0, 0},
    {"Grzyb", "Lepiej ugotuj zupę.", SPR_MUSHROOM, 99, 0, 0, 0, 6, 0, 0},
    {"Świecący grzyb", "Magiczny składnik mikstur.", SPR_I_SHROOMG, 99, 0, 0, 0, 0, 0, 0},
    {"Jagody", "Słodkie i soczyste.", SPR_I_BERRY, 99, 0, 0, 0, 9, 5, 0},
    {"Jabłko", "Spada czasem z drzew.", SPR_I_APPLE, 99, 0, 0, 0, 16, 6, 2},
    {"Owoc kaktusa", "Gasi pragnienie na pustyni.", SPR_I_CACTUSF, 99, 0, 0, 0, 5, 22, 0},
    {"Marchew", "Posadź na polu albo zjedz.", SPR_I_CARROT, 99, 0, 0, PL_CARROT, 10, 3, 0},
    {"Ziemniak", "Posadź na polu albo upiecz.", SPR_I_POTATO, 99, 0, 0, PL_POTATO, 5, 0, 0},
    {"Pieczony ziemniak", "Ciepły i sycący.", SPR_I_BAKEDPOTATO, 99, 0, 0, 0, 26, 0, 2},
    {"Dynia", "Upiecz z niej ciasto.", SPR_I_PUMPKIN, 99, 0, 0, 0, 0, 0, 0},
    {"Kokos", "Z palm. Syci i poi.", SPR_I_COCONUT, 99, 0, 0, 0, 12, 24, 0},
    {"Banan", "Z drzew w dżungli.", SPR_I_BANANA, 99, 0, 0, 0, 18, 4, 2},
    {"Surowe mięso", "Upiecz na ognisku lub w piecu!", SPR_I_RAWMEAT, 99, 0, 0, 0, 12, 0, -5},
    {"Pieczone mięso", "Bardzo sycące.", SPR_I_COOKED, 99, 0, 0, 0, 40, 0, 6},
    {"Surowy kurczak", "Upiecz przed jedzeniem!", SPR_I_RAWCHICK, 99, 0, 0, 0, 8, 0, -6},
    {"Pieczony kurczak", "Smaczny i sycący.", SPR_I_COOKCHICK, 99, 0, 0, 0, 30, 0, 4},
    {"Surowa ryba", "Upiecz ją.", SPR_I_FISH, 99, 0, 0, 0, 8, 2, -3},
    {"Pieczona ryba", "Zdrowa i sycąca.", SPR_I_COOKFISH, 99, 0, 0, 0, 30, 4, 6},
    {"Jajecznica", "Szybkie śniadanie.", SPR_I_FRIEDEGG, 99, 0, 0, 0, 18, 0, 3},
    {"Chleb", "Trwałe jedzenie z pszenicy.", SPR_I_BREAD, 99, 0, 0, 0, 34, 0, 2},
    {"Zupa grzybowa", "Syci, poi i leczy.", SPR_I_SOUP, 20, 0, 0, 0, 36, 18, 12},
    {"Gulasz", "Najbardziej sycące danie.", SPR_I_STEW, 20, 0, 0, 0, 70, 20, 20},
    {"Sałatka owocowa", "Lekka i orzeźwiająca.", SPR_I_SALAD, 20, 0, 0, 0, 30, 25, 8},
    {"Ciasto dyniowe", "Pyszne! Leczy i syci.", SPR_I_PIE, 20, 0, 0, 0, 50, 5, 15},
    {"Tort", "Świąteczny tort. Ogromna porcja.", SPR_I_CAKE, 10, 0, 0, 0, 80, 10, 30},
    {"Ciastko", "Mała przekąska.", SPR_I_COOKIE, 99, 0, 0, 0, 8, 0, 1},
    {"Mikstura leczenia", "Natychmiast +50 zdrowia.", SPR_I_POTION, 10, T_POTION, 0, 0, 0, 0, 50},
    {"Mikstura regeneracji", "Leczy powoli przez 45 s.", SPR_I_POTION, 10, T_POTION, 0, 0, 0, 0, 0},
    {"Mikstura szybkości", "Biegasz o 50% szybciej (90 s).", SPR_I_POTION, 10, T_POTION, 0, 0, 0, 0, 0},
    {"Mikstura siły", "Podwójne obrażenia (90 s).", SPR_I_POTION, 10, T_POTION, 0, 0, 0, 0, 0},
    {"Mikstura nocnego widzenia", "Widzisz w ciemności (3 min).", SPR_I_POTION, 10, T_POTION, 0, 0, 0, 0, 0},
    {"Mikstura ciepła", "Nie marzniesz (3 min).", SPR_I_POTION, 10, T_POTION, 0, 0, 0, 0, 0},
    {"Drewniany kilof", "Kopie kamień i węgiel.", SPR_I_PICK, 1, T_PICK, 1, 0, 0, 0, 0},
    {"Kamienny kilof", "Kopie też rudę żelaza.", SPR_I_PICK, 1, T_PICK, 2, 0, 0, 0, 0},
    {"Żelazny kilof", "Kopie złoto, diamenty, szmaragdy.", SPR_I_PICK, 1, T_PICK, 3, 0, 0, 0, 0},
    {"Diamentowy kilof", "Najszybszy kilof.", SPR_I_PICK, 1, T_PICK, 4, 0, 0, 0, 0},
    {"Drewniana siekiera", "Szybciej ścina drzewa.", SPR_I_AXE, 1, T_AXE, 1, 0, 0, 0, 0},
    {"Kamienna siekiera", "Szybciej ścina drzewa.", SPR_I_AXE, 1, T_AXE, 2, 0, 0, 0, 0},
    {"Żelazna siekiera", "Bardzo szybko ścina drzewa.", SPR_I_AXE, 1, T_AXE, 3, 0, 0, 0, 0},
    {"Diamentowa siekiera", "Ścina drzewo w mig.", SPR_I_AXE, 1, T_AXE, 4, 0, 0, 0, 0},
    {"Drewniany miecz", "Lepsze niż pięści.", SPR_I_SWORD, 1, T_SWORD, 1, 0, 0, 0, 0},
    {"Kamienny miecz", "Solidna broń.", SPR_I_SWORD, 1, T_SWORD, 2, 0, 0, 0, 0},
    {"Żelazny miecz", "Groźna broń na zombie.", SPR_I_SWORD, 1, T_SWORD, 3, 0, 0, 0, 0},
    {"Diamentowy miecz", "Legendarne ostrze.", SPR_I_SWORD, 1, T_SWORD, 4, 0, 0, 0, 0},
    {"Włócznia", "Długi zasięg ataku.", SPR_I_SPEAR, 1, T_SPEAR, 2, 0, 0, 0, 0},
    {"Motyka", "LPM na trawę - zrób pole uprawne.", SPR_I_HOE, 1, T_HOE, 2, 0, 0, 0, 0},
    {"Łopata", "Kop piasek i glinę (LPM).", SPR_I_SHOVEL, 1, T_SHOVEL, 2, 0, 0, 0, 0},
    {"Nożyce", "PPM na owcę - zbierz wełnę.", SPR_I_SHEARS, 1, T_SHEARS, 3, 0, 0, 0, 0},
    {"Wędka", "LPM na wodę, potem LPM gdy bierze (!).", SPR_I_ROD, 1, T_ROD, 1, 0, 0, 0, 0},
    {"Łuk", "LPM - strzela w kierunku kursora.", SPR_I_BOW, 1, T_BOW, 1, 0, 0, 0, 0},
    {"Strzała", "Amunicja do łuku.", SPR_I_ARROW, 99, 0, 0, 0, 0, 0, 0},
    {"Latarnia", "Trzymana w ręce mocno świeci.", SPR_I_LANTERN, 1, 0, 0, 0, 0, 0, 0},
    {"Wiadro", "PPM na wodę lub krowę.", SPR_I_BUCKET, 1, T_BUCKET, 0, 0, 0, 0, 0},
    {"Wiadro wody", "PPM na ziemię - wylej wodę.", SPR_I_BUCKET, 1, T_BUCKET, 1, 0, 0, 0, 0},
    {"Wiadro mleka", "PPM - wypij. Leczy zatrucie.", SPR_I_BUCKET, 1, T_BUCKET, 2, 0, 10, 30, 5},
    {"Bukłak (pusty)", "PPM na wodę, aby napełnić.", SPR_I_SKIN, 1, 0, 1, 0, 0, 0, 0},
    {"Bukłak z wodą", "PPM - napij się gdziekolwiek.", SPR_I_SKIN, 1, 0, 3, 0, 0, 30, 0},
    {"Bandaż", "Leczy rany (+30 zdrowia).", SPR_I_BANDAGE, 20, 0, 0, 0, 0, 0, 30},
    {"Apteczka", "Pełne leczenie (+80 zdrowia).", SPR_I_MEDKIT, 10, 0, 0, 0, 0, 0, 80},
    {"Skórzana zbroja", "Obrona 25%, trochę grzeje.", SPR_I_ARMOR, 1, T_ARMOR, 1, 0, 0, 0, 0},
    {"Futrzana zbroja", "Obrona 30%, mocno grzeje.", SPR_I_ARMOR, 1, T_ARMOR, 2, 0, 0, 0, 0},
    {"Żelazna zbroja", "Obrona 50%.", SPR_I_ARMOR, 1, T_ARMOR, 3, 0, 0, 0, 0},
    {"Diamentowa zbroja", "Obrona 70%.", SPR_I_ARMOR, 1, T_ARMOR, 4, 0, 0, 0, 0},
    {"Amulet wiatru", "Amulet: +25% szybkości.", SPR_I_AMULET, 1, T_ACC, 0, 0, 0, 0, 0},
    {"Pierścień życia", "Amulet: stała regeneracja.", SPR_I_RING, 1, T_ACC, 1, 0, 0, 0, 0},
    {"Talizman ognia", "Amulet: nigdy nie marzniesz.", SPR_I_RING, 1, T_ACC, 2, 0, 0, 0, 0},
    {"Oko sowy", "Amulet: widzisz w nocy.", SPR_I_AMULET, 1, T_ACC, 3, 0, 0, 0, 0},
    {"Naszyjnik z muszli", "Amulet: więcej łupów i ryb.", SPR_I_AMULET, 1, T_ACC, 4, 0, 0, 0, 0},
    {"Ściana drewniana", "Blokuje potwory.", SPR_WALLW, 99, 0, 0, O_WALLW, 0, 0, 0},
    {"Ściana kamienna", "Bardzo wytrzymała ściana.", SPR_WALLS, 99, 0, 0, O_WALLS, 0, 0, 0},
    {"Mur z cegły", "Najmocniejsza ściana.", SPR_BRICK, 99, 0, 0, O_BRICKW, 0, 0, 0},
    {"Okno", "Szklana ściana - widać przez nią.", SPR_GLASSW, 99, 0, 0, O_GLASSW, 0, 0, 0},
    {"Drzwi", "Ty przejdziesz, potwory nie.", SPR_DOOR, 20, 0, 0, O_DOOR, 0, 0, 0},
    {"Płot", "Zagroda dla zwierząt.", SPR_FENCE, 99, 0, 0, O_FENCE, 0, 0, 0},
    {"Podłoga", "Drewniana podłoga do domu.", SPR_I_FLOOR, 99, 0, 0, PL_FLOOR, 0, 0, 0},
    {"Dywan", "Ozdobny dywan. Grzeje w domu.", SPR_I_CARPET, 99, 0, 0, PL_CARPET, 0, 0, 0},
    {"Ognisko", "Światło, ciepło i pieczenie.", SPR_CAMPFIRE, 10, 0, 0, O_CAMPFIRE, 0, 0, 0},
    {"Pochodnia", "Oświetla okolicę w nocy.", SPR_TORCH, 99, 0, 0, O_TORCH, 0, 0, 0},
    {"Lampa", "Jasne, trwałe światło.", SPR_LAMP, 20, 0, 0, O_LAMP, 0, 0, 0},
    {"Łóżko", "PPM w nocy - prześpij noc.", SPR_BED, 5, 0, 0, O_BED, 0, 0, 0},
    {"Stół", "Mebel do domu.", SPR_TABLE, 10, 0, 0, O_TABLE, 0, 0, 0},
    {"Krzesło", "Mebel do domu.", SPR_CHAIR, 10, 0, 0, O_CHAIR, 0, 0, 0},
    {"Pułapka z kolcami", "Rani i spowalnia potwory.", SPR_SPIKES, 50, 0, 0, O_SPIKES, 0, 0, 0},
    {"Wieża strzelająca", "Sama strzela do potworów.", SPR_TOWER, 10, 0, 0, O_TOWER, 0, 0, 0},
    {"Stół warsztatowy", "Stań obok - odblokuje receptury.", SPR_WORKBENCH, 5, 0, 0, O_WORKBENCH, 0, 0, 0},
    {"Piec", "Przetapianie rud i pieczenie.", SPR_FURNACE, 5, 0, 0, O_FURNACE, 0, 0, 0},
    {"Kocioł alchemiczny", "Warzenie mikstur i amuletów.", SPR_CAULDRON, 5, 0, 0, O_CAULDRON, 0, 0, 0},
    {"Studnia", "Niewyczerpane źródło wody.", SPR_WELL, 5, 0, 0, O_WELL, 0, 0, 0},
    {"Skrzynia", "PPM - przechowuj przedmioty.", SPR_CHEST, 10, 0, 0, O_CHEST, 0, 0, 0},
    {"Ołtarz", "PPM z kryształem - przywołaj bossa.", SPR_ALTAR, 1, 0, 0, O_ALTAR, 0, 0, 0},
    {"Kryształ przywołania", "Użyj na ołtarzu w nocy.", SPR_I_CRYSTAL, 5, 0, 0, 0, 0, 0, 0},
    {"Rdzeń golema", "PPM - przywołaj żelaznego golema.", SPR_I_GOLEMCORE, 5, 0, 0, PL_GOLEM, 0, 0, 0},
    {"Korona Króla", "Trofeum za pokonanie bossa!", SPR_I_CROWN, 1, 0, 0, 0, 0, 0, 0},
    {"Mapa świata", "Jedyna mapa! Pokazuje zwiedzone tereny (M).", SPR_I_MAP, 1, 0, 0, 0, 0, 0, 0},
    {"Miecz Króla Zombie", "30 obrażeń, leczy przy trafieniu, tnie kilku wrogów.", SPR_I_SWORD, 1, T_SWORD, 4, 0, 0, 0, 0},
    {"Rubin", "Rzadki klejnot z głębin jaskiń (diamentowy kilof).", SPR_I_RUBY, 99, 0, 0, 0, 0, 0, 0},
    {"Ametyst", "Magiczny kryształ z jaskiń. Służy do zaklinania.", SPR_I_AMETHYST, 99, 0, 0, 0, 0, 0, 0},
    {"Obsydian", "Skała wulkaniczna. Rośnie przy lawie w jaskiniach.", SPR_I_OBSIDIAN, 99, 0, 0, 0, 0, 0, 0},
    {"Jajo pająka", "Czasem wypada z pająków jaskiniowych.", SPR_I_SPIDEREGG, 99, 0, 0, 0, 0, 0, 0},
    {"Lodowy rdzeń", "Serce Lodowego Golema. Potrzebne do kryształu i smoczego jaja.", SPR_I_ICECORE, 99, 0, 0, 0, 0, 0, 0},
    {"Oko Królowej", "Trofeum Królowej Pająków.", SPR_I_QUEENEYE, 99, 0, 0, 0, 0, 0, 0},
    {"Smocza łuska", "Niezwykle twarda łuska smoka.", SPR_I_DRAGONSCALE, 99, 0, 0, 0, 0, 0, 0},
    {"Lodowy totem", "PPM w tajdze (śnieg) - wzywa Lodowego Golema.", SPR_I_TOTEMICE, 1, 0, 0, 0, 0, 0, 0},
    {"Przynęta Królowej", "PPM w jaskini - wzywa Królową Pająków.", SPR_I_BAIT, 1, 0, 0, 0, 0, 0, 0},
    {"Smocze jajo", "PPM w górach lub na pustyni w nocy - wzywa Smoka.", SPR_I_DRAGONEGG, 1, 0, 0, 0, 0, 0, 0},
    {"Lodowa zbroja", "Mocna i ciepła. Wrogowie, którzy cię biją, zamarzają.", SPR_I_ARMOR, 1, T_ARMOR, 4, 0, 0, 0, 0},
    {"Smocza zbroja", "Najlepsza zbroja. Chroni przed ogniem.", SPR_I_ARMOR, 1, T_ARMOR, 5, 0, 0, 0, 0},
    {"Łuk Królowej", "Strzela 3 zatrutymi strzałami naraz.", SPR_I_QUEENBOW, 1, T_BOW, 5, 0, 0, 0, 0},
    {"Smocze ostrze", "45 obrażeń, zawsze podpala wrogów.", SPR_I_SWORD, 1, T_SWORD, 5, 0, 0, 0, 0},
    {"Smocze skrzydła", "Amulet: szybszy bieg i chodzenie po wodzie.", SPR_I_WINGS, 1, T_ACC, 5, 0, 0, 0, 0},
    {"Rubinowy kilof", "Najlepszy kilof - kopie wszystko bardzo szybko.", SPR_I_PICK, 1, T_PICK, 5, 0, 0, 0, 0},
    {"Rubinowy miecz", "Bardzo mocny miecz z rubinów.", SPR_I_SWORD, 1, T_SWORD, 5, 0, 0, 0, 0},
    {"Stół zaklęć", "Postaw go i zaklinaj broń, narzędzia i zbroje.", SPR_ENCHANT, 1, 0, 0, O_ENCHANT, 0, 0, 0},
    {"Siodło", "PPM na konia, aby na nim jeździć (F - zsiądź).", SPR_I_SADDLE, 1, 0, 0, 0, 0, 0, 0},
    {"Łódka", "Mając ją w plecaku, pływasz po wodzie.", SPR_I_BOAT, 1, 0, 0, 0, 0, 0, 0},
    {"Regał z książkami", "Mebel. Ładnie wygląda w domu.", SPR_BOOKSHELF, 20, 0, 0, O_BOOKSHELF, 0, 0, 0},
    {"Kanapa", "Mebel. Wygodna kanapa do salonu.", SPR_SOFA, 20, 0, 0, O_SOFA, 0, 0, 0},
    {"Szafa", "Mebel i schowek (PPM) - jak skrzynia.", SPR_WARDROBE, 20, 0, 0, O_WARDROBE, 0, 0, 0},
    {"Doniczka z kwiatem", "Mebel. Roślinka do domu.", SPR_PLANTPOT, 20, 0, 0, O_PLANTPOT, 0, 0, 0},
    {"Obraz", "Mebel. Pejzaż do powieszenia przy ścianie.", SPR_PAINTING, 20, 0, 0, O_PAINTING, 0, 0, 0},
    {"Kominek", "Grzeje i świeci. Można na nim gotować.", SPR_FIREPLACE, 20, 0, 0, O_FIREPLACE, 0, 0, 0},
    {"Beczka", "Schowek (PPM) - jak skrzynia.", SPR_BARREL, 20, 0, 0, O_BARREL, 0, 0, 0},
    {"Świeca", "Małe, przytulne światło.", SPR_CANDLE, 40, 0, 0, O_CANDLE, 0, 0, 0},
    {"Stolik nocny", "Mebel. Stawiaj obok łóżka.", SPR_NIGHTSTAND, 20, 0, 0, O_NIGHTSTAND, 0, 0, 0},
    {"Zegar", "PPM - pokazuje godzinę.", SPR_CLOCK, 20, 0, 0, O_CLOCK, 0, 0, 0},
    {"Wiśnie", "Słodkie owoce z wiśni.", SPR_I_CHERRY, 99, 0, 0, 0, 8, 4, 2},
    {"Winogrona", "Soczyste owoce z winorośli.", SPR_I_GRAPES, 99, 0, 0, 0, 8, 6, 2},
    {"Sadzonka jabłoni", "Posadź na trawie - wyrośnie jabłoń.", SPR_I_APPLESAP, 20, 0, 0, O_APPLETREE, 0, 0, 0},
    {"Sadzonka wiśni", "Posadź na trawie - wyrośnie wiśnia.", SPR_I_CHERRYSAP, 20, 0, 0, O_CHERRYTREE, 0, 0, 0},
    {"Pestki winogron", "Posadź - wyrośnie winorośl.", SPR_I_GRAPESEED, 20, 0, 0, O_GRAPEVINE, 0, 0, 0},
    {"Piecyk szklarniowy", "Rośliny w promieniu 5 kratek rosną nawet zimą.", SPR_GREENHOUSE, 20, 0, 0, O_GREENHOUSE, 0, 0, 0},
    {"Łosoś", "Surowy łosoś. Upiecz albo zrób sushi.", SPR_I_SALMON, 99, 0, 0, 0, 8, 2, -3},
    {"Złota rybka", "Rzadka! Wpuść ją do akwarium.", SPR_I_GOLDFISH, 99, 0, 0, 0, 0, 0, 0},
    {"Rozdymka", "Trująca! Nie jedz jej.", SPR_I_PUFFER, 99, 0, 0, 0, 4, 0, -15},
    {"Legendarna ryba", "Bardzo rzadka, świecąca ryba. Do akwarium.", SPR_I_LEGENDFISH, 99, 0, 0, 0, 0, 0, 0},
    {"Skrzynia z dna", "PPM - otwórz. Czasem jest w niej mapa skarbów!", SPR_I_SEACHEST, 20, 0, 0, 0, 0, 0, 0},
    {"Żelazna wędka", "Szybsze branie i rzadsze ryby.", SPR_I_ROD2, 1, T_ROD, 3, 0, 0, 0, 0},
    {"Gwiezdna wędka", "Najszybsza. Łowi legendarne ryby.", SPR_I_ROD3, 1, T_ROD, 4, 0, 0, 0, 0},
    {"Robak", "Przynęta - miej w plecaku, ryby biorą szybciej.", SPR_I_WORM, 99, 0, 0, 0, 0, 0, 0},
    {"Akwarium", "PPM rybą - wpuść ją do akwarium.", SPR_AQUARIUM, 20, 0, 0, O_AQUARIUM, 0, 0, 0},
    {"Kuchenka", "Gotuj na niej dania z bonusami.", SPR_STOVE, 20, 0, 0, O_STOVE, 0, 0, 0},
    {"Zupa rybna", "Rozgrzewa i leczy (Ciepło + Regeneracja).", SPR_I_FISHSOUP, 20, 0, 0, 0, 40, 20, 10},
    {"Pizza", "Daje Siłę na 90 sekund.", SPR_I_PIZZA, 20, 0, 0, 0, 60, 0, 12},
    {"Szarlotka", "Daje Regenerację na 60 sekund.", SPR_I_APPLEPIE, 20, 0, 0, 0, 50, 5, 15},
    {"Ciasto wiśniowe", "Daje Błogosławieństwo (szczęście) na 2 min.", SPR_I_CHERRYPIE, 20, 0, 0, 0, 50, 5, 15},
    {"Sałatka owocowa", "Daje Szybkość na 2 minuty.", SPR_I_FRUITSALAD, 20, 0, 0, 0, 30, 15, 8},
    {"Sok winogronowy", "Daje Nocne widzenie na 2 minuty.", SPR_I_GRAPEJUICE, 20, 0, 0, 0, 5, 40, 4},
    {"Sushi", "Daje Szybkość i Regenerację na 45 s.", SPR_I_SUSHI, 20, 0, 0, 0, 30, 5, 10},
    {"Gwiezdny metal", "Z meteorytu. Bardzo rzadki.", SPR_I_STARMETAL, 99, 0, 0, 0, 0, 0, 0},
    {"Gwiezdny miecz", "34 obrażenia, świeci w ciemności.", SPR_I_STARSWORD, 1, T_SWORD, 5, 0, 0, 0, 0},
    {"Statek", "Mając go w plecaku, pływasz szybko po morzu.", SPR_I_SHIP, 1, 0, 0, 0, 0, 0, 0},
    {"Mapa skarbów", "PPM - pokazuje X na mapie. Kop łopatą!", SPR_I_TREASUREMAP, 20, 0, 0, 0, 0, 0, 0},
    {"Jajo: Król Zombie", "Tryb kreatywny. PPM - przywołuje bossa.", SPR_I_SPAWNEGG, 20, 0, 0, 0, 0, 0, 0},
    {"Jajo: Lodowy Golem", "Tryb kreatywny. PPM - przywołuje bossa.", SPR_I_SPAWNEGG, 20, 0, 0, 0, 0, 0, 0},
    {"Jajo: Królowa Pająków", "Tryb kreatywny. PPM - przywołuje bossa.", SPR_I_SPAWNEGG, 20, 0, 0, 0, 0, 0, 0},
    {"Jajo: Smok", "Tryb kreatywny. PPM - przywołuje bossa.", SPR_I_SPAWNEGG, 20, 0, 0, 0, 0, 0, 0},
    {"Jajo: Strażnik Lochu", "Tryb kreatywny. PPM - przywołuje mini-bossa.", SPR_I_SPAWNEGG, 20, 0, 0, 0, 0, 0, 0},
    {"Jajo: Pirat", "Tryb kreatywny. PPM - przywołuje pirata.", SPR_I_SPAWNEGG, 20, 0, 0, 0, 0, 0, 0},
    {"Jajo: Zombie", "Tryb kreatywny. PPM - przywołuje zombie.", SPR_I_SPAWNEGG, 20, 0, 0, 0, 0, 0, 0},
    {"Pył many", "Magiczny pył. Z niego robisz eliksiry many i różdżki.", SPR_I_MANADUST, 99, 0, 0, 0, 0, 0, 0},
    {"Eliksir many", "Przywraca 60 many.", SPR_I_DYE, 20, 0, 0, 0, 0, 0, 0},
    {"Kryształ many", "PPM - na stałe +25 do maksymalnej many (do 6 razy).", SPR_I_MANACRYSTAL, 20, 0, 0, 0, 0, 0, 0},
    {"Różdżka ognia", "LPM: kula ognia. PPM: Ognisty pierścień (14 kul dookoła).", SPR_I_WAND, 1, T_WAND, 2, 0, 0, 0, 0},
    {"Różdżka lodu", "LPM: lodowy odłamek. PPM: Zamieć - rani i spowalnia wszystkich wokół.", SPR_I_WAND, 1, T_WAND, 2, 0, 0, 0, 0},
    {"Różdżka błyskawic", "LPM: piorun. PPM: Burza - piorun skacze po 6 wrogach.", SPR_I_WAND, 1, T_WAND, 3, 0, 0, 0, 0},
    {"Laska życia", "LPM: leczy 12. PPM: Aura życia - leczy 40 i daje regenerację.", SPR_I_STAFF, 1, T_WAND, 3, 0, 0, 0, 0},
    {"Gwiezdna laska", "LPM: spadająca gwiazda. PPM: Deszcz gwiazd (10 gwiazd).", SPR_I_STAFF, 1, T_WAND, 5, 0, 0, 0, 0},
    {"Farba czerwona", "Do kolorowych murów.", SPR_I_DYE, 99, 0, 0, 0, 0, 0, 0},
    {"Farba żółta", "Do kolorowych murów.", SPR_I_DYE, 99, 0, 0, 0, 0, 0, 0},
    {"Farba zielona", "Do kolorowych murów.", SPR_I_DYE, 99, 0, 0, 0, 0, 0, 0},
    {"Farba niebieska", "Do kolorowych murów.", SPR_I_DYE, 99, 0, 0, 0, 0, 0, 0},
    {"Farba biała", "Do kolorowych murów.", SPR_I_DYE, 99, 0, 0, 0, 0, 0, 0},
    {"Farba czarna", "Do kolorowych murów.", SPR_I_DYE, 99, 0, 0, 0, 0, 0, 0},
    {"Mur czerwony", "Kolorowa ściana z cegieł.", SPR_CWALL, 99, 0, 0, O_CWALL1, 0, 0, 0},
    {"Mur żółty", "Kolorowa ściana z cegieł.", SPR_CWALL, 99, 0, 0, O_CWALL2, 0, 0, 0},
    {"Mur zielony", "Kolorowa ściana z cegieł.", SPR_CWALL, 99, 0, 0, O_CWALL3, 0, 0, 0},
    {"Mur niebieski", "Kolorowa ściana z cegieł.", SPR_CWALL, 99, 0, 0, O_CWALL4, 0, 0, 0},
    {"Mur biały", "Kolorowa ściana z cegieł.", SPR_CWALL, 99, 0, 0, O_CWALL5, 0, 0, 0},
    {"Mur czarny", "Kolorowa ściana z cegieł.", SPR_CWALL, 99, 0, 0, O_CWALL6, 0, 0, 0},
    {"Dachówka", "Ładny dach do domu.", SPR_ROOF, 99, 0, 0, O_ROOF, 0, 0, 0},
    {"Schody", "Ozdobne schody - można po nich chodzić.", SPR_STAIRS, 99, 0, 0, O_STAIRS, 0, 0, 0},
    {"Znak", "PPM na znaku - wpisz własny napis.", SPR_SIGN, 20, 0, 0, O_SIGN, 0, 0, 0},
    {"Flaga", "Ozdobna flaga.", SPR_BANNER, 20, 0, 0, O_BANNER, 0, 0, 0},
    {"Latarnia", "Wysoka lampa na ulice i ogrody.", SPR_LAMPPOST, 20, 0, 0, O_LAMPPOST, 0, 0, 0},
    {"Most", "Połóż na wodzie - można po nim chodzić.", SPR_I_BRIDGE, 99, 0, 0, 0, 0, 0, 0},
    {"Dzwon osady", "Postaw w bazie, by założyć własną osadę. Zapraszaj mieszkańców wiosek (Shift + PPM).", SPR_LAMPPOST, 1, 0, 0, O_BELL, 0, 0, 0},
    {"Mały plecak", "PPM - załóż: +9 miejsc w ekwipunku.", SPR_I_LEATHER, 1, 0, 0, 0, 0, 0, 0},
    {"Średni plecak", "PPM - załóż: +18 miejsc w ekwipunku.", SPR_I_LEATHER, 1, 0, 0, 0, 0, 0, 0},
    {"Duży plecak", "PPM - załóż: +27 miejsc w ekwipunku.", SPR_I_LEATHER, 1, 0, 0, 0, 0, 0, 0},
    /* 6.2: furniture (drawn in v13.c), horse gear, the Abyss */
    {"Ławka", "Mebel. PPM - usiądź. R przy stawianiu - obróć.", SPR_CHAIR, 20, 0, 0, O_BENCH, 0, 0, 0},
    {"Fotel", "Wygodny fotel. PPM - usiądź (szybciej się leczysz).", SPR_SOFA, 20, 0, 0, O_ARMCHAIR, 0, 0, 0},
    {"Stołek", "Mały stołek. PPM - usiądź.", SPR_CHAIR, 20, 0, 0, O_STOOL, 0, 0, 0},
    {"Biurko", "Mebel do pracowni.", SPR_TABLE, 20, 0, 0, O_DESK, 0, 0, 0},
    {"Wanna", "PPM - weź kąpiel: Regeneracja na 40 s.", SPR_AQUARIUM, 10, 0, 0, O_BATH, 0, 0, 0},
    {"Toaleta", "PPM - skorzystaj z toalety (zamiast G).", SPR_CHAIR, 10, 0, 0, O_TOILET, 0, 0, 0},
    {"Lampa stojąca", "Wysoka lampa do salonu.", SPR_LAMPPOST, 20, 0, 0, O_FLOORLAMP, 0, 0, 0},
    {"Żyrandol", "Mocne światło na środek pokoju.", SPR_LAMP, 20, 0, 0, O_CHANDELIER, 0, 0, 0},
    {"Pianino", "PPM - zagraj melodię.", SPR_BOOKSHELF, 5, 0, 0, O_PIANO, 0, 0, 0},
    {"Lustro", "PPM - zmień wygląd postaci.", SPR_PAINTING, 10, 0, 0, O_MIRROR, 0, 0, 0},
    {"Wazon", "Ozdobny wazon z kwiatami.", SPR_PLANTPOT, 20, 0, 0, O_VASE, 0, 0, 0},
    {"Szafka", "Schowek (PPM) - jak skrzynia.", SPR_WARDROBE, 20, 0, 0, O_CABINET, 0, 0, 0},
    {"Podkowy", "PPM na koniu (jadąc) - koń biega o 25% szybciej.", SPR_I_IRON, 5, 0, 0, 0, 0, 0, 0},
    {"Zbroja dla konia", "PPM na koniu (jadąc) - mniej obrażeń podczas jazdy.", SPR_I_ARMOR, 5, 0, 0, 0, 0, 0, 0},
    {"Klucz Otchłani", "PPM w jaskini - przenosi do Otchłani, gdzie czeka Władca.", SPR_I_CRYSTAL, 5, 0, 0, 0, 0, 0, 0},
    {"Odłamek otchłani", "Mroczny kryształ z najgłębszych jaskiń.", SPR_I_AMETHYST, 99, 0, 0, 0, 0, 0, 0},
    {"Serce Otchłani", "Trofeum za pokonanie Władcy Otchłani!", SPR_I_RUBY, 5, 0, 0, 0, 0, 0, 0},
    {"Ostrze Otchłani", "60 obrażeń. Każde trafienie leczy i podpala.", SPR_I_SWORD, 1, T_SWORD, 5, 0, 0, 0, 0},
    {"Zbroja Otchłani", "Obrona 88%, chroni przed ogniem i zimnem.", SPR_I_ARMOR, 1, T_ARMOR, 5, 0, 0, 0, 0},
    {"Kilof Otchłani", "Kopie wszystko niemal od razu.", SPR_I_PICK, 1, T_PICK, 5, 0, 0, 0, 0},
};

static int isPotion(int it) { return it >= I_POT_HEAL && it <= I_POT_WARM; }
static int isFood(int it) {
    if (!it || IT[it].place == O_TORCH) return 0;
    if (isPotion(it) || it == I_SKIN_F || it == I_BUCKET_M) return 1;
    if (IT[it].tool) return 0;
    return (IT[it].food > 0 || IT[it].heal > 0 || it == I_ICE) && (IT[it].place == 0 || it == I_CARROT || it == I_POTATO);
}
static int armorTier(int it) { return IT[it].tool == T_ARMOR ? IT[it].tier : 0; }
static float armorDef(int it) { if (it == I_ABYSSARMOR) return 0.88f; return it == I_ARMOR1 ? 0.25f : it == I_ARMORF ? 0.30f : it == I_ARMOR3 ? 0.5f : it == I_ARMOR4 ? 0.7f : it == I_ARMORICE ? 0.75f : it == I_ARMORDRAGON ? 0.82f : 0; }
static int armorDur(int it) { if (it == I_ABYSSARMOR) return 3000; return it == I_ARMOR1 ? 100 : it == I_ARMORF ? 140 : it == I_ARMOR3 ? 220 : it == I_ARMORICE ? 700 : it == I_ARMORDRAGON ? 1200 : 500; }
static int armorWarm(int it) { if (it == I_ABYSSARMOR) return 45; return it == I_ARMOR1 ? 14 : it == I_ARMORF ? 35 : it == I_ARMORICE ? 40 : it == I_ARMORDRAGON ? 30 : it ? 5 : 0; }
static int maxDur(int it) {
    if (IT[it].tool == T_ARMOR) return armorDur(it);
    if (it == I_SKIN_F) return 3;
    if (IT[it].tool == T_ACC || IT[it].tool == T_POTION || IT[it].tool == T_BUCKET) return 0;
    if (it == I_KINGSWORD) return 3000;
    if (it == I_DRAGONSWORD) return 5000;
    if (it == I_ABYSSBLADE || it == I_ABYSSPICK) return 8000;
    if (it == I_QUEENBOW) return 2000;
    return IT[it].tool ? TOOLDUR[IT[it].tier] : 0;
}
static float weaponDmg(int it) {
    int t = IT[it].tool, r = IT[it].tier;
    if (it == I_KINGSWORD) return 30;
    if (it == I_DRAGONSWORD) return 45;
    if (it == I_STARSWORD) return 34;
    if (it == I_ABYSSBLADE) return 60;
    if (t == T_SWORD) return (float[]){2, 6, 9, 14, 20, 26}[r];
    if (t == T_SPEAR) return 8;
    if (t == T_AXE) return (float[]){2, 4, 5, 7, 10, 12}[r];
    if (t == T_PICK) return (float[]){2, 3, 4, 5, 7, 9}[r];
    return 2;
}

/* ---------------- object table ---------------- */
typedef struct {
    const char *name; int spr; float hard; int tool, req, drop, dmin, dmax, drop2, c2, drop3, c3, after, solid, msolid, wall, hp; float light;
} ObjInfo;
static const ObjInfo OB[O_COUNT] = {
 /* name            spr             hard tool  req drop         mn mx drop2       c2 drop3      c3 after   sol ms wall hp light */
 {"",               0,              0,   0,     0, 0,           0, 0, 0,          0, 0,         0, 0,      0, 0, 0,   0, 0},
 {"Drzewo",         SPR_TREE,       3.0f,T_AXE, 0, I_WOOD,      3, 5, I_APPLE,   30, I_SAPLING,35, O_NONE, 1, 1, 0,   0, 0},
 {"Sosna",          SPR_PINE,       3.2f,T_AXE, 0, I_WOOD,      4, 6, I_SAPLING, 35, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Brzoza",         SPR_BIRCH,      2.8f,T_AXE, 0, I_WOOD,      3, 5, I_SAPLING, 35, I_APPLE,  10, O_NONE, 1, 1, 0,   0, 0},
 {"Akacja",         SPR_ACACIA,     3.0f,T_AXE, 0, I_WOOD,      3, 4, I_SAPLING, 30, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Palma",          SPR_PALM,       2.6f,T_AXE, 0, I_WOOD,      2, 4, I_COCONUT, 75, I_SAPLING,20, O_NONE, 1, 1, 0,   0, 0},
 {"Drzewo tropikalne",SPR_JUNGLETREE,4.0f,T_AXE,0, I_WOOD,      5, 8, I_BANANA,  45, I_SAPLING,25, O_NONE, 1, 1, 0,   0, 0},
 {"Wierzba",        SPR_WILLOW,     3.0f,T_AXE, 0, I_WOOD,      3, 5, I_FIBER,   60, I_SAPLING,30, O_NONE, 1, 1, 0,   0, 0},
 {"Wielki grzyb",   SPR_BIGSHROOM,  1.5f,T_AXE, 0, I_SHROOMG,   2, 4, I_MUSHROOM,60, 0,         0, O_NONE, 1, 1, 0,   0, 3.5f},
 {"Kaktus",         SPR_CACTUS,     1.0f,0,     0, I_CACTUSF,   1, 2, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Bambus",         SPR_BAMBOO,     0.8f,T_AXE, 0, I_BAMBOO,    2, 4, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Skała",          SPR_ROCK,       3.0f,T_PICK,1, I_STONE,     2, 3, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Węgiel",         SPR_COAL,       3.5f,T_PICK,1, I_COAL,      1, 3, I_STONE,   50, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Ruda żelaza",    SPR_IRON,       4.5f,T_PICK,2, I_IRONORE,   1, 2, I_STONE,   50, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Ruda złota",     SPR_GOLD,       5.0f,T_PICK,3, I_GOLDORE,   1, 2, I_STONE,   50, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Diament",        SPR_DIAMOND,    6.0f,T_PICK,3, I_DIAMOND,   1, 1, I_STONE,   50, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Szmaragd",       SPR_EMERALD,    5.0f,T_PICK,3, I_EMERALD,   1, 2, I_STONE,   50, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Lód",            SPR_ICE,        1.5f,T_PICK,1, I_ICE,       1, 2, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Krzak",          SPR_BUSH,       0.3f,0,     0, I_BERRY,     2, 3, 0,          0, 0,         0, O_BUSHE,1, 1, 0,   0, 0},
 {"Krzak",          SPR_BUSHE,      0,   0,     0, 0,           0, 0, 0,          0, 0,         0, 0,      1, 1, 0,   0, 0},
 {"Kwiat",          SPR_FLOWER,     0.2f,0,     0, 0,           0, 0, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 0},
 {"Kwiat",          SPR_FLOWER2,    0.2f,0,     0, 0,           0, 0, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 0},
 {"Słonecznik",     SPR_SUNFLOWER,  0.2f,0,     0, I_SEEDS,     1, 2, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 0},
 {"Trawa",          SPR_GRASS,      0.25f,0,    0, I_FIBER,     1, 2, I_SEEDS,   40, 0,         0, O_NONE, 0, 0, 0,   0, 0},
 {"Grzyb",          SPR_MUSHROOM,   0.2f,0,     0, I_MUSHROOM,  1, 1, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 0},
 {"Świecący grzyb", SPR_I_SHROOMG,  0.2f,0,     0, I_SHROOMG,   1, 1, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 1.8f},
 {"Trzcina",        SPR_REEDS,      0.3f,0,     0, I_REED,      1, 3, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 0},
 {"Lilia wodna",    SPR_LILY,       0.2f,0,     0, I_FIBER,     1, 1, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 0},
 {"Dynia",          SPR_PUMPKIN,    0.6f,0,     0, I_PUMPKIN,   1, 1, I_SEEDS,   50, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Dzika marchew",  SPR_WILDCARROT, 0.25f,0,    0, I_CARROT,    1, 2, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 0},
 {"Dziki ziemniak", SPR_WILDPOTATO, 0.25f,0,    0, I_POTATO,    1, 2, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 0},
 {"Suchy krzak",    SPR_DEADBUSH,   0.25f,0,    0, I_WOOD,      1, 1, I_FIBER,   50, 0,         0, O_NONE, 0, 0, 0,   0, 0},
 {"Muszelka",       SPR_SHELL,      0.15f,0,    0, I_SHELL,     1, 1, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 0},
 {"Kości",          SPR_BONES,      0.3f,0,     0, I_BONE,      1, 3, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 0},
 {"Sadzonka",       SPR_SAPLING,    0.3f,0,     0, I_SAPLING,   1, 1, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 0},
 {"Pszenica",       SPR_WHEAT0,     0.3f,0,     0, I_SEEDS,     1, 1, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 0},
 {"Marchew",        SPR_CARROT0,    0.3f,0,     0, I_CARROT,    1, 1, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 0},
 {"Ziemniaki",      SPR_CARROT0,    0.3f,0,     0, I_POTATO,    1, 1, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 0},
 {"Ściana",         SPR_WALLW,      2.0f,T_AXE, 0, I_WALLW,     1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 1,  60, 0},
 {"Ściana",         SPR_WALLS,      3.0f,T_PICK,1, I_WALLS,     1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 1, 160, 0},
 {"Mur",            SPR_BRICK,      3.5f,T_PICK,1, I_BRICKW,    1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 1, 260, 0},
 {"Okno",           SPR_GLASSW,     1.0f,0,     0, I_GLASSW,    1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 1,  45, 0},
 {"Drzwi",          SPR_DOOR,       1.5f,T_AXE, 0, I_DOOR,      1, 1, 0,          0, 0,         0, O_NONE, 0, 1, 1,  50, 0},
 {"Płot",           SPR_FENCE,      1.0f,T_AXE, 0, I_FENCE,     1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 1,  40, 0},
 {"Ognisko",        SPR_CAMPFIRE,   1.0f,0,     0, I_CAMPFIRE,  1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 7.5f},
 {"Pochodnia",      SPR_TORCH,      0.2f,0,     0, I_TORCH,     1, 1, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 5.0f},
 {"Lampa",          SPR_LAMP,       0.5f,0,     0, I_LAMP,      1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 6.5f},
 {"Łóżko",          SPR_BED,        1.0f,0,     0, I_BED,       1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Stół",           SPR_TABLE,      1.0f,T_AXE, 0, I_TABLE,     1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Krzesło",        SPR_CHAIR,      0.8f,T_AXE, 0, I_CHAIR,     1, 1, 0,          0, 0,         0, O_NONE, 0, 1, 0,   0, 0},
 {"Kolce",          SPR_SPIKES,     1.0f,T_AXE, 0, I_SPIKES,    1, 1, 0,          0, 0,         0, O_NONE, 0, 0, 0,  60, 0},
 {"Wieża",          SPR_TOWER,      3.0f,T_PICK,0, I_TOWER,     1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 1, 220, 0},
 {"Kupka",          SPR_POO,        0.2f,0,     0, 0,           0, 0, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 0},
 {"Stół warsztatowy",SPR_WORKBENCH, 1.5f,T_AXE, 0, I_WORKBENCH, 1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Piec",           SPR_FURNACE,    2.5f,T_PICK,1, I_FURNACE,   1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 4.0f},
 {"Kocioł",         SPR_CAULDRON,   2.0f,T_PICK,0, I_CAULDRON,  1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 2.0f},
 {"Studnia",        SPR_WELL,       3.0f,T_PICK,1, I_WELL,      1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Skrzynia",       SPR_CHEST,      1.5f,T_AXE, 0, I_CHEST,     1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Ołtarz",         SPR_ALTAR,      4.0f,T_PICK,2, I_ALTAR,     1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 2.5f},
 {"Grób",           SPR_GRAVE,      0,   0,     0, 0,           0, 0, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Skała jaskini",  SPR_CAVEROCK,   2.2f,T_PICK,1, I_STONE,     1, 2, I_COAL,     6, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Stalagmit",      SPR_STALAG,     1.4f,T_PICK,1, I_STONE,     1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Zejście do jaskini",SPR_CAVEDOWN,0,   0,     0, 0,           0, 0, 0,          0, 0,         0, O_NONE, 0, 1, 0,   0, 0},
 {"Drabina w górę", SPR_CAVEUP,     0,   0,     0, 0,           0, 0, 0,          0, 0,         0, O_NONE, 0, 1, 0,   0, 3.5f},
 {"Rubin",          SPR_RUBY,       7.0f,T_PICK,4, I_RUBY,      1, 2, I_STONE,   40, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Ametyst",        SPR_AMETHYST,   4.0f,T_PICK,3, I_AMETHYST,  1, 3, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 2.2f},
 {"Obsydian",       SPR_OBSIDIAN,   9.0f,T_PICK,4, I_OBSIDIAN,  1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Pajęczyna",      SPR_WEB,        0.6f,0,     0, I_STRING,    1, 2, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 0},
 {"Stół zaklęć",    SPR_ENCHANT,    3.0f,T_PICK,1, I_ENCHTABLE, 1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 2.5f},
 {"Siano",          SPR_HAY,        0.8f,0,     0, I_WHEAT,     3, 5, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Regał",          SPR_BOOKSHELF,  1.2f,T_AXE, 0, I_BOOKSHELF, 1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Kanapa",         SPR_SOFA,       1.0f,T_AXE, 0, I_SOFA,      1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Szafa",          SPR_WARDROBE,   1.4f,T_AXE, 0, I_WARDROBE,  1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Doniczka",       SPR_PLANTPOT,   0.4f,0,     0, I_PLANTPOT,  1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Obraz",          SPR_PAINTING,   0.4f,0,     0, I_PAINTING,  1, 1, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 0},
 {"Kominek",        SPR_FIREPLACE,  3.0f,T_PICK,1, I_FIREPLACE, 1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 7.0f},
 {"Beczka",         SPR_BARREL,     1.2f,T_AXE, 0, I_BARREL,    1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Świeca",         SPR_CANDLE,     0.2f,0,     0, I_CANDLE,    1, 1, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 3.0f},
 {"Stolik nocny",   SPR_NIGHTSTAND, 0.8f,T_AXE, 0, I_NIGHTSTAND,1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Zegar",          SPR_CLOCK,      0.6f,0,     0, I_CLOCK,     1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Mur lochu",      SPR_DWALL,      0,   0,     0, 0,           0, 0, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Pęknięty mur",   SPR_DCRACK,     1.5f,T_PICK,1, I_STONE,     1, 2, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Dźwignia",       SPR_LEVER0,     0,   0,     0, 0,           0, 0, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Krata skarbca",  SPR_VAULTDOOR,  0,   0,     0, 0,           0, 0, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Pułapka z kolcami",SPR_SPIKETRAP,0,   0,     0, 0,           0, 0, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 0},
 {"Strzelająca pułapka",SPR_ARROWTRAP,0, 0,     0, 0,           0, 0, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Urna",           SPR_URN,        0.3f,0,     0, I_ARROW,     0, 3, I_GOLD,    35, I_EMERALD, 15, O_NONE, 1, 1, 0,   0, 0},
 {"Jabłoń",         SPR_APPLETREE,  3.0f,T_AXE, 0, I_WOOD,      2, 4, I_APPLESAP,60, I_APPLE,  50, O_NONE, 1, 1, 0,   0, 0},
 {"Wiśnia",         SPR_CHERRYTREE, 3.0f,T_AXE, 0, I_WOOD,      2, 4, I_CHERRYSAP,60, I_CHERRY,50, O_NONE, 1, 1, 0,   0, 0},
 {"Winorośl",       SPR_GRAPEVINE,  1.0f,T_AXE, 0, I_WOOD,      1, 2, I_GRAPESEED,80, I_GRAPES,50, O_NONE, 1, 1, 0,   0, 0},
 {"Piecyk szklarniowy",SPR_GREENHOUSE,2.0f,T_PICK,1,I_GREENHOUSE,1,1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 2.5f},
 {"Akwarium",       SPR_AQUARIUM,   0.8f,0,     0, I_AQUARIUM,  1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Kuchenka",       SPR_STOVE,      2.0f,T_PICK,1, I_STOVE,     1, 1, 0,          0, 0,         0, O_NONE, 1, 1, 0,   0, 2.0f},
 {"Meteoryt",       SPR_METEOR,     6.0f,T_PICK,3, I_STARMETAL, 2, 4, I_STONE,  100, 0,         0, O_NONE, 1, 1, 0,   0, 2.5f},
 {"Wrak",           SPR_WRECK,      1.0f,T_AXE, 0, I_WOOD,      1, 3, 0,          0, 0,         0, O_NONE, 0, 0, 0,   0, 0},
 {"Maszt",          SPR_MAST,       3.0f,T_AXE, 0, I_WOOD,      3, 6, I_WOOL,    50, 0,         0, O_NONE, 1, 1, 0,   0, 0},
 {"Mur czerwony", SPR_CWALL, 3.0f,T_PICK,1, I_CWALL1, 1, 1, 0, 0, 0, 0, O_NONE, 1, 1, 1, 200, 0},
 {"Mur żółty", SPR_CWALL, 3.0f,T_PICK,1, I_CWALL2, 1, 1, 0, 0, 0, 0, O_NONE, 1, 1, 1, 200, 0},
 {"Mur zielony", SPR_CWALL, 3.0f,T_PICK,1, I_CWALL3, 1, 1, 0, 0, 0, 0, O_NONE, 1, 1, 1, 200, 0},
 {"Mur niebieski", SPR_CWALL, 3.0f,T_PICK,1, I_CWALL4, 1, 1, 0, 0, 0, 0, O_NONE, 1, 1, 1, 200, 0},
 {"Mur biały", SPR_CWALL, 3.0f,T_PICK,1, I_CWALL5, 1, 1, 0, 0, 0, 0, O_NONE, 1, 1, 1, 200, 0},
 {"Mur czarny", SPR_CWALL, 3.0f,T_PICK,1, I_CWALL6, 1, 1, 0, 0, 0, 0, O_NONE, 1, 1, 1, 200, 0},
 {"Dachówka",       SPR_ROOF,       2.5f,T_PICK,1, I_ROOF,      1, 1, 0, 0, 0, 0, O_NONE, 1, 1, 1, 180, 0},
 {"Schody",         SPR_STAIRS,     2.0f,T_PICK,1, I_STAIRS,    1, 1, 0, 0, 0, 0, O_NONE, 0, 0, 0,   0, 0},
 {"Znak",           SPR_SIGN,       0.8f,T_AXE, 0, I_SIGN,      1, 1, 0, 0, 0, 0, O_NONE, 0, 1, 0,   0, 0},
 {"Flaga",          SPR_BANNER,     0.8f,0,     0, I_BANNER,    1, 1, 0, 0, 0, 0, O_NONE, 0, 1, 0,   0, 0},
 {"Latarnia",       SPR_LAMPPOST,   1.5f,T_PICK,0, I_LAMPPOST,  1, 1, 0, 0, 0, 0, O_NONE, 1, 1, 0,   0, 7.5f},
 {"Wielki głaz",    SPR_ROCK,      11.0f,T_PICK,1, I_STONE,     6, 10, I_COAL,   50, I_IRONORE, 30, O_CAVEDOWN, 1, 1, 0, 0, 0},
 {"Dzwon osady",    SPR_LAMPPOST,   2.0f,T_AXE,0,  I_BELL,      1, 1, 0, 0, 0, 0, O_NONE, 1, 1, 0,   0, 4.0f},
 /* 6.2 */
 {"Skała macierzysta", SPR_ROCK,    9999, T_PICK,9, 0,          0, 0, 0, 0, 0, 0, O_NONE, 1, 1, 0,   0, 0},
 {"Kryształ otchłani", SPR_AMETHYST, 6.0f,T_PICK,4, I_ABYSSSHARD,1, 3, I_RUBY,   25, I_OBSIDIAN, 40, O_NONE, 1, 1, 0, 0, 3.0f},
 {"Portal powrotny", SPR_ALTAR,    9999, 0,     9, 0,          0, 0, 0, 0, 0, 0, O_NONE, 0, 1, 0,   0, 6.0f},
 {"Ołtarz Otchłani", SPR_ALTAR,    9999, 0,     9, 0,          0, 0, 0, 0, 0, 0, O_NONE, 1, 1, 0,   0, 5.0f},
 {"Ławka",          SPR_CHAIR,      1.0f,T_AXE, 0, I_BENCH,     1, 1, 0, 0, 0, 0, O_NONE, 1, 1, 0,   0, 0},
 {"Fotel",          SPR_SOFA,       1.0f,T_AXE, 0, I_ARMCHAIR,  1, 1, 0, 0, 0, 0, O_NONE, 1, 1, 0,   0, 0},
 {"Stołek",         SPR_CHAIR,      0.6f,T_AXE, 0, I_STOOL,     1, 1, 0, 0, 0, 0, O_NONE, 0, 1, 0,   0, 0},
 {"Biurko",         SPR_TABLE,      1.0f,T_AXE, 0, I_DESK,      1, 1, 0, 0, 0, 0, O_NONE, 1, 1, 0,   0, 0},
 {"Wanna",          SPR_AQUARIUM,   1.5f,T_PICK,0, I_BATH,      1, 1, 0, 0, 0, 0, O_NONE, 1, 1, 0,   0, 0},
 {"Toaleta",        SPR_CHAIR,      1.2f,T_PICK,0, I_TOILET,    1, 1, 0, 0, 0, 0, O_NONE, 1, 1, 0,   0, 0},
 {"Lampa stojąca",  SPR_LAMPPOST,   0.8f,0,     0, I_FLOORLAMP, 1, 1, 0, 0, 0, 0, O_NONE, 1, 1, 0,   0, 6.0f},
 {"Żyrandol",       SPR_LAMP,       0.8f,0,     0, I_CHANDELIER,1, 1, 0, 0, 0, 0, O_NONE, 0, 0, 0,   0, 8.5f},
 {"Pianino",        SPR_BOOKSHELF,  1.5f,T_AXE, 0, I_PIANO,     1, 1, 0, 0, 0, 0, O_NONE, 1, 1, 0,   0, 0},
 {"Lustro",         SPR_PAINTING,   0.6f,0,     0, I_MIRROR,    1, 1, 0, 0, 0, 0, O_NONE, 1, 1, 0,   0, 0},
 {"Wazon",          SPR_PLANTPOT,   0.4f,0,     0, I_VASE,      1, 1, 0, 0, 0, 0, O_NONE, 1, 1, 0,   0, 0},
 {"Szafka",         SPR_WARDROBE,   1.0f,T_AXE, 0, I_CABINET,   1, 1, 0, 0, 0, 0, O_NONE, 1, 1, 0,   0, 0},
};
static int isStorage(int o) { return o == O_CHEST || o == O_WARDROBE || o == O_BARREL || o == O_CABINET; }
static int isTree(int o) { return o >= O_TREE && o <= O_WILLOW; }
static int isOreRock(int o) { return (o >= O_ROCK && o <= O_ICE) || o == O_RUBY || o == O_AMETHYST || o == O_OBSIDIAN || o == O_STALAG; }
static int isCrop(int o) { return o == O_WHEAT || o == O_CARROTS || o == O_POTATOES; }
static int isSoftPlant(int o) { return (o >= O_FLOWER && o <= O_LILY) || (o >= O_WILDCARROT && o <= O_SHELL); }

/* ---------------- recipes ---------------- */
enum { ST_HAND, ST_BENCH, ST_FURNACE, ST_FIRE, ST_CAULDRON, ST_STOVE };
static const char *STNAME[6] = {"Ręce", "Stół warsztatowy", "Piec", "Ognisko lub piec", "Kocioł alchemiczny", "Kuchenka"};
enum { C_TOOLS, C_WEAPONS, C_BUILD, C_HOME, C_FURN, C_DEFENSE, C_FOOD, C_MAGIC, C_MAT, NCAT };
static const char *CATNAME[NCAT] = {"Narzędzia i transport", "Broń i zbroja", "Budowa", "Dom, światło i magia", "Meble", "Obrona i bossowie", "Jedzenie", "Alchemia i amulety", "Materiały i leczenie"};
static const int CATICON[NCAT] = {I_PICK2, I_SWORD3, I_WALLW, I_LAMP, I_SOFA, I_TOWER, I_COOKED, I_POT_HEAL, I_IRON};
typedef struct { int out, n, st, cat; float time; int in[4][2]; } Recipe;
static const Recipe RC[] = {
    {I_WORKBENCH, 1, ST_HAND,  C_TOOLS, 1.0f, {{I_WOOD, 6}}},
    {I_PICK1, 1, ST_HAND,  C_TOOLS, 0.8f, {{I_WOOD, 4}}},
    {I_AXE1,  1, ST_HAND,  C_TOOLS, 0.8f, {{I_WOOD, 3}}},
    {I_PICK2, 1, ST_BENCH, C_TOOLS, 1.0f, {{I_WOOD, 2}, {I_STONE, 3}}},
    {I_AXE2,  1, ST_BENCH, C_TOOLS, 1.0f, {{I_WOOD, 2}, {I_STONE, 3}}},
    {I_PICK3, 1, ST_BENCH, C_TOOLS, 1.3f, {{I_WOOD, 2}, {I_IRON, 3}}},
    {I_AXE3,  1, ST_BENCH, C_TOOLS, 1.3f, {{I_WOOD, 2}, {I_IRON, 3}}},
    {I_PICK4, 1, ST_BENCH, C_TOOLS, 1.6f, {{I_WOOD, 2}, {I_DIAMOND, 3}}},
    {I_AXE4,  1, ST_BENCH, C_TOOLS, 1.6f, {{I_WOOD, 2}, {I_DIAMOND, 3}}},
    {I_HOE,   1, ST_BENCH, C_TOOLS, 0.8f, {{I_WOOD, 2}, {I_STONE, 2}}},
    {I_SHOVEL,1, ST_BENCH, C_TOOLS, 0.8f, {{I_WOOD, 2}, {I_STONE, 1}}},
    {I_SHEARS,1, ST_BENCH, C_TOOLS, 0.8f, {{I_IRON, 2}}},
    {I_ROD,   1, ST_BENCH, C_TOOLS, 0.8f, {{I_WOOD, 3}, {I_FIBER, 3}}},
    {I_BUCKET,1, ST_BENCH, C_TOOLS, 1.0f, {{I_IRON, 3}}},
    {I_SKIN_E,1, ST_HAND,  C_TOOLS, 0.8f, {{I_LEATHER, 3}, {I_FIBER, 1}}},
    {I_LANTERN,1,ST_BENCH, C_TOOLS, 1.0f, {{I_IRON, 2}, {I_TORCH, 1}, {I_GLASS, 1}}},
    {I_PICK5, 1, ST_BENCH, C_TOOLS, 2.0f, {{I_WOOD, 2}, {I_RUBY, 3}, {I_DIAMOND, 2}}},
    {I_SADDLE,1, ST_BENCH, C_TOOLS, 1.2f, {{I_LEATHER, 8}, {I_IRON, 2}, {I_STRING, 3}}},
    {I_BOAT,  1, ST_BENCH, C_TOOLS, 1.5f, {{I_WOOD, 12}, {I_STRING, 2}}},
    {I_SWORD1,1, ST_HAND,  C_WEAPONS, 0.8f, {{I_WOOD, 3}}},
    {I_SWORD2,1, ST_BENCH, C_WEAPONS, 1.0f, {{I_WOOD, 1}, {I_STONE, 4}}},
    {I_SWORD3,1, ST_BENCH, C_WEAPONS, 1.3f, {{I_WOOD, 1}, {I_IRON, 4}}},
    {I_SWORD4,1, ST_BENCH, C_WEAPONS, 1.6f, {{I_WOOD, 1}, {I_DIAMOND, 4}}},
    {I_SPEAR, 1, ST_BENCH, C_WEAPONS, 1.0f, {{I_BAMBOO, 3}, {I_IRON, 1}, {I_FIBER, 2}}},
    {I_BOW,   1, ST_BENCH, C_WEAPONS, 1.0f, {{I_WOOD, 3}, {I_FIBER, 4}}},
    {I_ARROW, 6, ST_BENCH, C_WEAPONS, 0.8f, {{I_WOOD, 1}, {I_STONE, 1}, {I_FEATHER, 1}}},
    {I_ARMOR1,1, ST_BENCH, C_WEAPONS, 1.2f, {{I_LEATHER, 6}}},
    {I_ARMORF,1, ST_BENCH, C_WEAPONS, 1.2f, {{I_FUR, 5}, {I_LEATHER, 2}}},
    {I_ARMOR3,1, ST_BENCH, C_WEAPONS, 1.5f, {{I_IRON, 6}, {I_LEATHER, 2}}},
    {I_ARMOR4,1, ST_BENCH, C_WEAPONS, 2.0f, {{I_DIAMOND, 6}, {I_IRON, 2}}},
    {I_SWORD5,1, ST_BENCH, C_WEAPONS, 2.0f, {{I_WOOD, 1}, {I_RUBY, 4}, {I_DIAMOND, 2}}},
    {I_ARMORDRAGON,1,ST_BENCH,C_WEAPONS, 3.0f, {{I_DRAGONSCALE, 8}, {I_OBSIDIAN, 4}, {I_RUBY, 2}}},
    {I_WALLW, 2, ST_HAND,  C_BUILD, 0.5f, {{I_WOOD, 2}}},
    {I_FENCE, 3, ST_HAND,  C_BUILD, 0.5f, {{I_WOOD, 2}}},
    {I_WALLS, 2, ST_BENCH, C_BUILD, 0.6f, {{I_STONE, 3}}},
    {I_BRICKW,2, ST_BENCH, C_BUILD, 0.7f, {{I_BRICK, 4}}},
    {I_GLASSW,2, ST_BENCH, C_BUILD, 0.7f, {{I_GLASS, 2}, {I_WOOD, 1}}},
    {I_DOOR,  1, ST_BENCH, C_BUILD, 0.7f, {{I_WOOD, 4}}},
    {I_FLOOR, 4, ST_BENCH, C_BUILD, 0.5f, {{I_WOOD, 2}}},
    {I_WELL,  1, ST_BENCH, C_BUILD, 1.5f, {{I_STONE, 14}, {I_WOOD, 4}, {I_BUCKET, 1}}},
    {I_TORCH, 4, ST_HAND,  C_HOME, 0.5f, {{I_WOOD, 1}, {I_COAL, 1}}},
    {I_CAMPFIRE,1,ST_HAND, C_HOME, 0.8f, {{I_WOOD, 4}, {I_STONE, 3}}},
    {I_LAMP,  2, ST_BENCH, C_HOME, 0.9f, {{I_IRON, 1}, {I_TORCH, 2}, {I_GLASS, 1}}},
    {I_CHEST, 1, ST_BENCH, C_HOME, 1.0f, {{I_WOOD, 8}}},
    {I_FURNACE,1, ST_BENCH, C_HOME, 1.2f, {{I_STONE, 12}}},
    {I_CAULDRON,1,ST_BENCH, C_HOME, 1.4f, {{I_IRON, 5}, {I_STONE, 4}}},
    {I_AQUARIUM,1, ST_BENCH, C_FURN, 1.2f, {{I_GLASS, 6}, {I_WOOD, 2}}},
    {I_STOVE,   1, ST_BENCH, C_HOME, 1.5f, {{I_IRON, 6}, {I_STONE, 6}, {I_COAL, 2}}},
    {I_GREENHOUSE,1,ST_BENCH, C_HOME, 1.5f, {{I_IRON, 4}, {I_COAL, 6}, {I_GLASS, 2}}},
    {I_ROD2,    1, ST_BENCH, C_TOOLS, 1.2f, {{I_WOOD, 2}, {I_IRON, 3}, {I_STRING, 3}}},
    {I_ROD3,    1, ST_BENCH, C_TOOLS, 1.8f, {{I_STARMETAL, 1}, {I_DIAMOND, 2}, {I_STRING, 4}}},
    {I_WORM,    4, ST_HAND,  C_TOOLS, 0.5f, {{I_FIBER, 1}, {I_RAWMEAT, 1}}},
    {I_SHIP,    1, ST_BENCH, C_TOOLS, 3.0f, {{I_WOOD, 40}, {I_WOOL, 8}, {I_IRON, 6}, {I_STRING, 8}}},
    {I_STARSWORD,1,ST_BENCH, C_WEAPONS, 2.5f, {{I_STARMETAL, 5}, {I_DIAMOND, 2}, {I_WOOD, 1}}},
    {I_FISHSOUP,1, ST_STOVE, C_FOOD, 1.2f, {{I_FISH, 2}, {I_CARROT, 1}, {I_POTATO, 1}}},
    {I_PIZZA,   1, ST_STOVE, C_FOOD, 1.5f, {{I_BREAD, 1}, {I_COOKED, 1}, {I_MUSHROOM, 1}}},
    {I_APPLEPIE,1, ST_STOVE, C_FOOD, 1.5f, {{I_APPLE, 3}, {I_WHEAT, 2}, {I_EGG, 1}}},
    {I_CHERRYPIE,1,ST_STOVE, C_FOOD, 1.5f, {{I_CHERRY, 6}, {I_WHEAT, 2}, {I_EGG, 1}}},
    {I_FRUITSALAD,1,ST_STOVE, C_FOOD, 1.0f, {{I_APPLE, 1}, {I_CHERRY, 3}, {I_GRAPES, 3}}},
    {I_GRAPEJUICE,1,ST_STOVE, C_FOOD, 1.0f, {{I_GRAPES, 5}, {I_BOTTLE, 1}}},
    {I_SUSHI,   2, ST_STOVE, C_FOOD, 1.0f, {{I_SALMON, 1}, {I_WHEAT, 1}}},
    {I_MANADUST, 3, ST_CAULDRON, C_MAGIC, 1.0f, {{I_AMETHYST, 1}, {I_SHROOMG, 2}}},
    {I_MANADUST, 1, ST_CAULDRON, C_MAGIC, 1.0f, {{I_SHROOMG, 3}, {I_CRYSTAL, 1}}},
    {I_POT_MANA, 1, ST_CAULDRON, C_MAGIC, 1.2f, {{I_MANADUST, 2}, {I_BOTTLE, 1}}},
    {I_MANACRYSTAL, 1, ST_BENCH, C_MAGIC, 2.0f, {{I_MANADUST, 5}, {I_DIAMOND, 1}}},
    {I_WAND_FIRE, 1, ST_BENCH, C_MAGIC, 1.5f, {{I_WOOD, 2}, {I_MANADUST, 4}, {I_COAL, 3}}},
    {I_WAND_ICE, 1, ST_BENCH, C_MAGIC, 1.5f, {{I_WOOD, 2}, {I_MANADUST, 4}, {I_ICE, 4}}},
    {I_WAND_BOLT, 1, ST_BENCH, C_MAGIC, 2.0f, {{I_GOLD, 3}, {I_MANADUST, 6}, {I_AMETHYST, 2}}},
    {I_STAFF_LIFE, 1, ST_BENCH, C_MAGIC, 2.0f, {{I_WOOD, 3}, {I_MANADUST, 8}, {I_GOLD, 2}, {I_POT_HEAL, 1}}},
    {I_STAFF_STAR, 1, ST_BENCH, C_MAGIC, 2.5f, {{I_STARMETAL, 3}, {I_MANADUST, 10}, {I_DIAMOND, 2}}},
    {I_DYE1, 2, ST_HAND, C_MAT, 0.5f, {{I_BERRY, 2}}},
    {I_DYE2, 2, ST_HAND, C_MAT, 0.5f, {{I_BANANA, 1}}},
    {I_DYE3, 2, ST_HAND, C_MAT, 0.5f, {{I_CACTUSF, 1}}},
    {I_DYE4, 2, ST_HAND, C_MAT, 0.5f, {{I_ICE, 2}}},
    {I_DYE5, 2, ST_HAND, C_MAT, 0.5f, {{I_SHELL, 2}}},
    {I_DYE6, 2, ST_HAND, C_MAT, 0.5f, {{I_COAL, 2}}},
    {I_CWALL1, 4, ST_BENCH, C_BUILD, 0.8f, {{I_STONE, 4}, {I_DYE1, 1}}},
    {I_CWALL2, 4, ST_BENCH, C_BUILD, 0.8f, {{I_STONE, 4}, {I_DYE2, 1}}},
    {I_CWALL3, 4, ST_BENCH, C_BUILD, 0.8f, {{I_STONE, 4}, {I_DYE3, 1}}},
    {I_CWALL4, 4, ST_BENCH, C_BUILD, 0.8f, {{I_STONE, 4}, {I_DYE4, 1}}},
    {I_CWALL5, 4, ST_BENCH, C_BUILD, 0.8f, {{I_STONE, 4}, {I_DYE5, 1}}},
    {I_CWALL6, 4, ST_BENCH, C_BUILD, 0.8f, {{I_STONE, 4}, {I_DYE6, 1}}},
    {I_ROOF, 4, ST_BENCH, C_BUILD, 0.8f, {{I_BRICK, 3}, {I_CLAY, 1}}},
    {I_STAIRS, 2, ST_HAND, C_BUILD, 0.6f, {{I_STONE, 3}}},
    {I_SIGN, 1, ST_HAND, C_FURN, 0.6f, {{I_WOOD, 3}}},
    {I_BANNER, 1, ST_HAND, C_FURN, 0.6f, {{I_WOOL, 3}, {I_WOOD, 1}}},
    {I_LAMPPOST, 1, ST_BENCH, C_HOME, 1.2f, {{I_IRON, 2}, {I_TORCH, 2}, {I_GLASS, 1}}},
    {I_BRIDGE, 4, ST_BENCH, C_BUILD, 1.0f, {{I_WOOD, 4}, {I_FIBER, 2}}},
    {I_BELL, 1, ST_BENCH, C_HOME, 2.0f, {{I_GOLD, 4}, {I_IRON, 4}, {I_WOOD, 10}}},
    {I_BAG1, 1, ST_BENCH, C_TOOLS, 1.5f, {{I_LEATHER, 6}, {I_STRING, 4}}},
    {I_BAG2, 1, ST_BENCH, C_TOOLS, 2.0f, {{I_LEATHER, 10}, {I_WOOL, 6}, {I_IRON, 2}}},
    {I_BAG3, 1, ST_BENCH, C_TOOLS, 2.5f, {{I_LEATHER, 16}, {I_FUR, 6}, {I_GOLD, 3}}},
    {I_BOOKSHELF,1,ST_BENCH, C_FURN, 1.2f, {{I_WOOD, 6}, {I_LEATHER, 2}, {I_FIBER, 2}}},
    {I_SOFA,    1, ST_BENCH, C_FURN, 1.2f, {{I_WOOD, 4}, {I_WOOL, 4}}},
    {I_WARDROBE,1, ST_BENCH, C_FURN, 1.4f, {{I_WOOD, 10}, {I_IRON, 1}}},
    {I_BARREL,  1, ST_BENCH, C_FURN, 1.0f, {{I_WOOD, 6}, {I_IRON, 1}}},
    {I_PLANTPOT,1, ST_BENCH, C_FURN, 0.8f, {{I_CLAY, 2}, {I_SAPLING, 1}}},
    {I_PAINTING,1, ST_BENCH, C_FURN, 1.0f, {{I_WOOD, 2}, {I_WOOL, 1}, {I_BERRY, 2}}},
    {I_FIREPLACE,1,ST_BENCH, C_FURN, 1.8f, {{I_BRICK, 10}, {I_STONE, 6}, {I_IRON, 2}}},
    {I_CANDLE,  3, ST_HAND,  C_FURN, 0.5f, {{I_STRING, 1}, {I_COAL, 1}}},
    {I_NIGHTSTAND,1,ST_BENCH, C_FURN, 0.8f, {{I_WOOD, 4}}},
    {I_CLOCK,   1, ST_BENCH, C_FURN, 1.2f, {{I_GOLD, 2}, {I_IRON, 1}, {I_GLASS, 1}}},
    {I_BED,     1, ST_BENCH, C_FURN, 1.2f, {{I_WOOD, 6}, {I_WOOL, 3}}},
    {I_TABLE,   1, ST_BENCH, C_FURN, 0.8f, {{I_WOOD, 6}}},
    {I_CHAIR,   1, ST_BENCH, C_FURN, 0.6f, {{I_WOOD, 4}}},
    {I_CARPET,  3, ST_BENCH, C_FURN, 0.6f, {{I_WOOL, 2}}},
    {I_ENCHTABLE,1,ST_BENCH, C_HOME, 2.0f, {{I_OBSIDIAN, 4}, {I_AMETHYST, 4}, {I_DIAMOND, 2}, {I_LEATHER, 3}}},
    {I_SPIKES,2, ST_BENCH, C_DEFENSE, 0.8f, {{I_WOOD, 2}, {I_STONE, 2}}},
    {I_TOWER, 1, ST_BENCH, C_DEFENSE, 1.8f, {{I_WOOD, 8}, {I_STONE, 10}, {I_IRON, 2}}},
    {I_GOLEMCORE,1,ST_BENCH, C_DEFENSE, 2.0f, {{I_IRON, 10}, {I_GOLD, 2}, {I_DIAMOND, 1}}},
    {I_ALTAR, 1, ST_BENCH, C_DEFENSE, 1.5f, {{I_STONE, 15}, {I_GOLD, 3}, {I_BONE, 5}}},
    {I_TOTEMICE,1, ST_CAULDRON, C_DEFENSE, 2.0f, {{I_ICE, 20}, {I_DIAMOND, 2}, {I_FUR, 10}, {I_IRON, 8}}},
    {I_CRYSTAL,1, ST_CAULDRON, C_DEFENSE, 2.0f, {{I_ICECORE, 1}, {I_DIAMOND, 3}, {I_GOLD, 5}, {I_AMETHYST, 3}}},
    {I_BAIT,   1, ST_BENCH, C_DEFENSE, 2.0f, {{I_SPIDEREGG, 3}, {I_STRING, 12}, {I_RUBY, 2}, {I_RAWMEAT, 5}}},
    {I_DRAGONEGG,1,ST_CAULDRON, C_DEFENSE, 3.0f, {{I_CROWN, 1}, {I_ICECORE, 1}, {I_QUEENEYE, 1}, {I_OBSIDIAN, 10}}},
    {I_COOKED, 1, ST_FIRE, C_FOOD, 1.0f, {{I_RAWMEAT, 1}}},
    {I_COOKCHICK,1,ST_FIRE, C_FOOD, 1.0f, {{I_RAWCHICK, 1}}},
    {I_COOKFISH,1, ST_FIRE, C_FOOD, 1.0f, {{I_FISH, 1}}},
    {I_FRIEDEGG,1, ST_FIRE, C_FOOD, 0.8f, {{I_EGG, 1}}},
    {I_BAKEDPOTATO,1,ST_FIRE,C_FOOD,0.9f, {{I_POTATO, 1}}},
    {I_BREAD,  1, ST_FIRE, C_FOOD, 1.0f, {{I_WHEAT, 3}}},
    {I_SOUP,   1, ST_FIRE, C_FOOD, 1.0f, {{I_MUSHROOM, 3}}},
    {I_STEW,   1, ST_FIRE, C_FOOD, 1.4f, {{I_COOKED, 1}, {I_CARROT, 1}, {I_POTATO, 1}, {I_MUSHROOM, 1}}},
    {I_PIE,    1, ST_FIRE, C_FOOD, 1.4f, {{I_PUMPKIN, 1}, {I_SUGAR, 1}, {I_EGG, 1}}},
    {I_CAKE,   1, ST_FIRE, C_FOOD, 1.8f, {{I_WHEAT, 3}, {I_SUGAR, 2}, {I_EGG, 1}, {I_BUCKET_M, 1}}},
    {I_COOKIE, 6, ST_FIRE, C_FOOD, 1.0f, {{I_WHEAT, 2}, {I_SUGAR, 1}}},
    {I_SALAD,  1, ST_HAND, C_FOOD, 0.6f, {{I_APPLE, 1}, {I_BERRY, 2}, {I_BANANA, 1}}},
    {I_POT_HEAL, 1, ST_CAULDRON, C_MAGIC, 1.5f, {{I_BOTTLE, 1}, {I_BERRY, 3}, {I_MUSHROOM, 1}}},
    {I_POT_REGEN,1, ST_CAULDRON, C_MAGIC, 1.5f, {{I_BOTTLE, 1}, {I_APPLE, 1}, {I_SHROOMG, 1}}},
    {I_POT_SPEED,1, ST_CAULDRON, C_MAGIC, 1.5f, {{I_BOTTLE, 1}, {I_SUGAR, 2}, {I_FEATHER, 1}}},
    {I_POT_STR,  1, ST_CAULDRON, C_MAGIC, 1.5f, {{I_BOTTLE, 1}, {I_BONE, 2}, {I_RAWMEAT, 1}}},
    {I_POT_NIGHT,1, ST_CAULDRON, C_MAGIC, 1.5f, {{I_BOTTLE, 1}, {I_CARROT, 2}, {I_SHROOMG, 1}}},
    {I_POT_WARM, 1, ST_CAULDRON, C_MAGIC, 1.5f, {{I_BOTTLE, 1}, {I_COAL, 2}, {I_CACTUSF, 1}}},
    {I_ACC_WIND, 1, ST_CAULDRON, C_MAGIC, 2.0f, {{I_EMERALD, 2}, {I_GOLD, 2}, {I_FEATHER, 4}}},
    {I_ACC_LIFE, 1, ST_CAULDRON, C_MAGIC, 2.0f, {{I_GOLD, 3}, {I_DIAMOND, 1}, {I_APPLE, 3}}},
    {I_ACC_FIRE, 1, ST_CAULDRON, C_MAGIC, 2.0f, {{I_GOLD, 2}, {I_EMERALD, 1}, {I_COAL, 6}}},
    {I_ACC_OWL,  1, ST_CAULDRON, C_MAGIC, 2.0f, {{I_GOLD, 2}, {I_EMERALD, 1}, {I_SHROOMG, 4}}},
    {I_ACC_SEA,  1, ST_CAULDRON, C_MAGIC, 2.0f, {{I_SHELL, 5}, {I_STRING, 2}, {I_EMERALD, 1}}},
    {I_BANDAGE,1, ST_HAND, C_MAT, 0.6f, {{I_FIBER, 3}}},
    {I_MEDKIT, 1, ST_BENCH, C_MAT, 1.0f, {{I_BANDAGE, 2}, {I_APPLE, 1}, {I_BERRY, 3}}},
    {I_SUGAR,  1, ST_HAND, C_MAT, 0.4f, {{I_REED, 1}}},
    {I_IRON,   1, ST_FURNACE, C_MAT, 1.2f, {{I_IRONORE, 1}, {I_COAL, 1}}},
    {I_GOLD,   1, ST_FURNACE, C_MAT, 1.2f, {{I_GOLDORE, 1}, {I_COAL, 1}}},
    {I_COAL,   1, ST_FURNACE, C_MAT, 1.0f, {{I_WOOD, 3}}},
    {I_GLASS,  1, ST_FURNACE, C_MAT, 1.0f, {{I_SAND, 2}}},
    {I_BRICK,  2, ST_FURNACE, C_MAT, 1.0f, {{I_CLAY, 2}}},
    {I_BOTTLE, 2, ST_BENCH, C_MAT, 0.6f, {{I_GLASS, 1}}},
    {I_STRING, 1, ST_HAND, C_MAT, 0.5f, {{I_FIBER, 3}}},
    /* 6.2 */
    {I_BENCH, 1, ST_BENCH, C_FURN, 1.0f, {{I_WOOD, 6}}},
    {I_ARMCHAIR, 1, ST_BENCH, C_FURN, 1.2f, {{I_WOOD, 4}, {I_WOOL, 3}, {I_LEATHER, 1}}},
    {I_STOOL, 2, ST_BENCH, C_FURN, 0.8f, {{I_WOOD, 3}}},
    {I_DESK, 1, ST_BENCH, C_FURN, 1.2f, {{I_WOOD, 8}, {I_IRON, 1}}},
    {I_BATH, 1, ST_BENCH, C_FURN, 1.6f, {{I_IRON, 4}, {I_CLAY, 4}, {I_BUCKET_W, 1}}},
    {I_TOILET, 1, ST_BENCH, C_FURN, 1.2f, {{I_CLAY, 5}, {I_IRON, 1}}},
    {I_FLOORLAMP, 1, ST_BENCH, C_FURN, 1.0f, {{I_IRON, 2}, {I_GLASS, 1}, {I_TORCH, 1}}},
    {I_CHANDELIER, 1, ST_BENCH, C_FURN, 1.4f, {{I_GOLD, 2}, {I_CANDLE, 3}, {I_GLASS, 2}}},
    {I_PIANO, 1, ST_BENCH, C_FURN, 2.0f, {{I_WOOD, 12}, {I_IRON, 2}, {I_BONE, 4}}},
    {I_MIRROR, 1, ST_BENCH, C_FURN, 1.0f, {{I_GLASS, 3}, {I_GOLD, 1}}},
    {I_VASE, 1, ST_BENCH, C_FURN, 0.8f, {{I_CLAY, 2}}},
    {I_CABINET, 1, ST_BENCH, C_FURN, 1.0f, {{I_WOOD, 8}, {I_IRON, 1}}},
    {I_HORSESHOE, 1, ST_BENCH, C_TOOLS, 1.0f, {{I_IRON, 4}}},
    {I_HORSEARMOR, 1, ST_BENCH, C_TOOLS, 1.6f, {{I_IRON, 6}, {I_LEATHER, 4}}},
    {I_ABYSSKEY, 1, ST_CAULDRON, C_DEFENSE, 3.0f, {{I_CROWN, 1}, {I_ICECORE, 1}, {I_QUEENEYE, 1}, {I_DRAGONSCALE, 3}}},
    {I_ABYSSARMOR, 1, ST_BENCH, C_WEAPONS, 2.5f, {{I_ABYSSHEART, 1}, {I_ABYSSSHARD, 20}, {I_ARMORDRAGON, 1}}},
    {I_ABYSSPICK, 1, ST_BENCH, C_TOOLS, 2.0f, {{I_ABYSSSHARD, 14}, {I_PICK5, 1}}},
};
#define NRC ((int)(sizeof(RC) / sizeof(RC[0])))

/* ---------------- mobs ---------------- */
enum { M_NONE, M_ZOMBIE, M_RUNNER, M_BRUTE, M_SKELETON, M_SPIDER, M_WOLF, M_BEAR, M_BOSS,
       M_PIG, M_COW, M_SHEEP, M_CHICKEN, M_RABBIT, M_DEER, M_DOG, M_GOLEM,
       M_SLIME, M_FROG, M_CROC, M_PARROT, M_PANTHER, M_SCORPION, M_CAMEL, M_PENGUIN, M_MUMMY, M_ICEZOMBIE, M_TRADER,
       M_CAVESPIDER, M_MINER, M_BAT, M_ICEGOLEM, M_SPIDERQ, M_DRAGON, M_VILLAGER, M_SMITH, M_FARMER, M_PRIEST, M_HORSE,
       M_CAT, M_PIRATE, M_WARDEN, M_ABYSSLORD, M_DEMON, M_SHADE, M_BANDITCHIEF, M_SLIMEMOTHER, M_GHOSTKNIGHT, M_OLDBEAR, M_COUNT };
enum { K_PASSIVE, K_HOSTILE, K_NEUTRAL, K_ALLY, K_TRADER, K_VILLAGER };
static int isBoss(int t) { return t == M_BOSS || t == M_ICEGOLEM || t == M_SPIDERQ || t == M_DRAGON || t == M_ABYSSLORD; }
typedef struct { const char *name; int spr, spr2, scale, side; float hp, speed, dmg; int kind, undead; int drop[3][4]; } MobInfo;
static const MobInfo MI[M_COUNT] = {
    {""},
    {"Zombie", SPR_ZOMBIE, SPR_ZOMBIE2, 1, 0, 26, 2.3f, 8, K_HOSTILE, 1, {{I_RAWMEAT, 1, 1, 30}, {I_BONE, 1, 1, 25}, {I_IRONORE, 1, 1, 8}}},
    {"Szybki zombie", SPR_RUNNER, SPR_RUNNER2, 1, 0, 16, 3.9f, 6, K_HOSTILE, 1, {{I_BONE, 1, 1, 35}, {I_FEATHER, 1, 2, 30}}},
    {"Olbrzym", SPR_BRUTE, SPR_BRUTE2, 2, 0, 95, 1.7f, 18, K_HOSTILE, 1, {{I_IRONORE, 1, 3, 70}, {I_BONE, 2, 3, 100}, {I_EMERALD, 1, 1, 30}}},
    {"Szkielet", SPR_SKELETON, SPR_SKELETON2, 1, 0, 22, 2.2f, 7, K_HOSTILE, 1, {{I_BONE, 1, 2, 100}, {I_ARROW, 1, 3, 70}}},
    {"Pająk", SPR_SPIDER, SPR_SPIDER2, 1, 0, 18, 4.1f, 6, K_HOSTILE, 1, {{I_STRING, 1, 2, 100}}},
    {"Wilk", SPR_WOLF, SPR_WOLF2, 1, 1, 22, 4.0f, 6, K_NEUTRAL, 0, {{I_FUR, 1, 1, 60}, {I_BONE, 1, 1, 50}}},
    {"Niedźwiedź", SPR_BEAR, SPR_BEAR2, 1, 1, 60, 3.0f, 14, K_NEUTRAL, 0, {{I_RAWMEAT, 2, 3, 100}, {I_FUR, 2, 3, 100}}},
    {"Król Zombie", SPR_BOSS, SPR_BOSS, 2, 0, 2600, 2.7f, 28, K_HOSTILE, 0, {{I_KINGSWORD, 1, 1, 100}, {I_CROWN, 1, 1, 100}, {I_DIAMOND, 3, 5, 100}}},
    {"Świnia", SPR_PIG, SPR_PIG2, 1, 1, 10, 1.2f, 0, K_PASSIVE, 0, {{I_RAWMEAT, 1, 2, 100}, {I_LEATHER, 1, 1, 70}}},
    {"Krowa", SPR_COW, SPR_COW2, 1, 1, 16, 1.0f, 0, K_PASSIVE, 0, {{I_RAWMEAT, 2, 3, 100}, {I_LEATHER, 1, 2, 100}}},
    {"Owca", SPR_SHEEP, SPR_SHEEP2, 1, 1, 12, 1.1f, 0, K_PASSIVE, 0, {{I_WOOL, 1, 2, 100}, {I_RAWMEAT, 1, 1, 100}}},
    {"Kura", SPR_CHICKEN, SPR_CHICKEN2, 1, 1, 6, 1.3f, 0, K_PASSIVE, 0, {{I_RAWCHICK, 1, 1, 100}, {I_FEATHER, 1, 2, 100}, {I_EGG, 1, 1, 30}}},
    {"Królik", SPR_RABBIT, SPR_RABBIT2, 1, 1, 5, 1.6f, 0, K_PASSIVE, 0, {{I_RAWMEAT, 1, 1, 100}, {I_FUR, 1, 1, 30}}},
    {"Jeleń", SPR_DEER, SPR_DEER2, 1, 1, 14, 1.4f, 0, K_PASSIVE, 0, {{I_RAWMEAT, 2, 2, 100}, {I_LEATHER, 1, 2, 100}}},
    {"Pies", SPR_DOG, SPR_DOG2, 1, 1, 45, 4.6f, 7, K_ALLY, 0, {{0}}},
    {"Golem", SPR_GOLEM, SPR_GOLEM2, 1, 0, 170, 2.3f, 16, K_ALLY, 0, {{0}}},
    {"Szlam", SPR_SLIME, SPR_SLIME2, 1, 0, 18, 1.8f, 5, K_HOSTILE, 0, {{I_SLIMEBALL, 1, 2, 100}}},
    {"Żaba", SPR_FROG, SPR_FROG2, 1, 0, 4, 1.6f, 0, K_PASSIVE, 0, {{I_SLIMEBALL, 1, 1, 40}}},
    {"Krokodyl", SPR_CROC, SPR_CROC2, 1, 1, 45, 2.6f, 11, K_NEUTRAL, 0, {{I_LEATHER, 2, 3, 100}, {I_RAWMEAT, 1, 2, 100}}},
    {"Papuga", SPR_PARROT, SPR_PARROT2, 1, 1, 5, 1.8f, 0, K_PASSIVE, 0, {{I_FEATHER, 2, 3, 100}}},
    {"Pantera", SPR_PANTHER, SPR_PANTHER2, 1, 1, 32, 4.8f, 9, K_NEUTRAL, 0, {{I_FUR, 1, 2, 100}, {I_EMERALD, 1, 1, 15}}},
    {"Skorpion", SPR_SCORPION, SPR_SCORPION2, 1, 1, 16, 3.0f, 5, K_HOSTILE, 0, {{I_STRING, 1, 1, 60}, {I_BONE, 1, 1, 30}}},
    {"Wielbłąd", SPR_CAMEL, SPR_CAMEL2, 1, 1, 22, 1.2f, 0, K_PASSIVE, 0, {{I_LEATHER, 2, 2, 100}, {I_RAWMEAT, 2, 2, 100}}},
    {"Pingwin", SPR_PENGUIN, SPR_PENGUIN2, 1, 0, 6, 1.1f, 0, K_PASSIVE, 0, {{I_FEATHER, 1, 2, 100}, {I_FISH, 1, 1, 40}}},
    {"Mumia", SPR_MUMMY, SPR_MUMMY2, 1, 0, 36, 2.0f, 9, K_HOSTILE, 1, {{I_FIBER, 2, 4, 100}, {I_GOLD, 1, 1, 15}, {I_BANDAGE, 1, 1, 20}}},
    {"Lodowy zombie", SPR_ICEZOMBIE, SPR_ICEZOMBIE2, 1, 0, 30, 2.2f, 8, K_HOSTILE, 1, {{I_ICE, 1, 2, 80}, {I_BONE, 1, 1, 30}, {I_FUR, 1, 1, 15}}},
    {"Wędrowny kupiec", SPR_TRADER, SPR_TRADER2, 1, 0, 999, 1.0f, 0, K_TRADER, 0, {{0}}},
    {"Pająk jaskiniowy", SPR_CAVESPIDER, SPR_CAVESPIDER2, 1, 0, 24, 4.3f, 8, K_HOSTILE, 0, {{I_STRING, 1, 2, 100}, {I_SPIDEREGG, 1, 1, 8}, {I_AMETHYST, 1, 1, 6}}},
    {"Szkielet górnik", SPR_MINER, SPR_MINER2, 1, 0, 34, 2.4f, 11, K_HOSTILE, 1, {{I_BONE, 1, 3, 100}, {I_IRONORE, 1, 2, 50}, {I_COAL, 1, 3, 60}}},
    {"Nietoperz", SPR_BAT, SPR_BAT2, 1, 0, 8, 4.6f, 3, K_HOSTILE, 0, {{I_LEATHER, 1, 1, 40}}},
    {"Lodowy Golem", SPR_ICEGOLEM, SPR_ICEGOLEM2, 2, 0, 1500, 1.9f, 22, K_HOSTILE, 0, {{I_ICECORE, 2, 2, 100}, {I_ARMORICE, 1, 1, 100}, {I_DIAMOND, 2, 4, 100}}},
    {"Królowa Pająków", SPR_SPIDERQ, SPR_SPIDERQ2, 2, 0, 2400, 3.3f, 20, K_HOSTILE, 0, {{I_QUEENEYE, 1, 1, 100}, {I_QUEENBOW, 1, 1, 100}, {I_RUBY, 2, 4, 100}}},
    {"Smok", SPR_DRAGON, SPR_DRAGON2, 3, 0, 5500, 3.4f, 32, K_HOSTILE, 0, {{I_DRAGONSWORD, 1, 1, 100}, {I_ACC_WINGS, 1, 1, 100}, {I_DRAGONSCALE, 7, 10, 100}}},
    {"Mieszkaniec", SPR_VILLAGER, SPR_VILLAGER2, 1, 0, 40, 1.0f, 0, K_VILLAGER, 0, {{0}}},
    {"Kowal", SPR_SMITH, SPR_SMITH2, 1, 0, 60, 1.0f, 0, K_VILLAGER, 0, {{0}}},
    {"Rolnik", SPR_FARMER, SPR_FARMER2, 1, 0, 40, 1.0f, 0, K_VILLAGER, 0, {{0}}},
    {"Kapłan", SPR_PRIEST, SPR_PRIEST2, 1, 0, 40, 0.9f, 0, K_VILLAGER, 0, {{0}}},
    {"Koń", SPR_HORSE, SPR_HORSE2, 1, 1, 30, 1.6f, 0, K_PASSIVE, 0, {{I_LEATHER, 1, 3, 100}, {I_RAWMEAT, 1, 2, 100}}},
    {"Kot", SPR_CAT, SPR_CAT2, 1, 1, 14, 2.2f, 0, K_PASSIVE, 0, {{I_STRING, 1, 1, 30}}},
    {"Pirat", SPR_PIRATE, SPR_PIRATE2, 1, 0, 50, 2.5f, 12, K_HOSTILE, 0, {{I_GOLD, 1, 3, 100}, {I_EMERALD, 1, 2, 50}, {I_TREASUREMAP, 1, 1, 12}}},
    {"Strażnik Lochu", SPR_WARDEN, SPR_WARDEN2, 2, 0, 900, 2.4f, 20, K_HOSTILE, 1, {{I_DIAMOND, 3, 5, 100}, {I_TREASUREMAP, 1, 1, 100}, {I_STARMETAL, 2, 3, 100}}},
    {"Władca Otchłani", SPR_DRAGON, SPR_DRAGON2, 3, 0, 9000, 2.6f, 38, K_HOSTILE, 0, {{I_ABYSSHEART, 1, 1, 100}, {I_ABYSSBLADE, 1, 1, 100}, {I_ABYSSSHARD, 12, 20, 100}}},
    {"Demon", SPR_RUNNER, SPR_RUNNER2, 1, 0, 70, 4.2f, 16, K_HOSTILE, 0, {{I_ABYSSSHARD, 1, 2, 60}, {I_OBSIDIAN, 1, 2, 50}, {I_COAL, 1, 3, 60}}},
    {"Cień", SPR_SKELETON, SPR_SKELETON2, 1, 0, 55, 3.0f, 13, K_HOSTILE, 1, {{I_ABYSSSHARD, 1, 2, 50}, {I_MANADUST, 1, 3, 60}, {I_BONE, 1, 2, 60}}},
    /* 6.4 mini-bosses */
    {"Herszt Bandytów", SPR_PIRATE, SPR_PIRATE2, 2, 0, 420, 2.6f, 18, K_HOSTILE, 0, {{I_EMERALD, 6, 12, 100}, {I_GOLD, 3, 6, 100}, {I_SWORD3, 1, 1, 60}}},
    {"Matka Szlamów", SPR_SLIME, SPR_SLIME2, 3, 0, 380, 1.9f, 14, K_HOSTILE, 0, {{I_SLIMEBALL, 8, 14, 100}, {I_POT_SPEED, 1, 2, 80}, {I_EMERALD, 3, 6, 100}}},
    {"Upiorny Rycerz", SPR_SKELETON, SPR_SKELETON2, 2, 0, 520, 2.4f, 22, K_HOSTILE, 1, {{I_ARMOR3, 1, 1, 70}, {I_GOLD, 3, 6, 100}, {I_POT_NIGHT, 1, 2, 80}}},
    {"Stary Niedźwiedź", SPR_BEAR, SPR_BEAR2, 2, 1, 600, 2.9f, 26, K_HOSTILE, 0, {{I_FUR, 6, 10, 100}, {I_RAWMEAT, 4, 6, 100}}},
};

/* ---------------- trading ---------------- */
typedef struct { int give, gn, get, n; } Offer;
static const Offer OFFERS[] = {
    {I_EMERALD, 1, I_BREAD, 3}, {I_EMERALD, 1, I_ARROW, 12}, {I_EMERALD, 2, I_POT_HEAL, 1}, {I_EMERALD, 3, I_POT_SPEED, 1},
    {I_EMERALD, 4, I_DIAMOND, 1}, {I_EMERALD, 2, I_GOLD, 2}, {I_EMERALD, 1, I_IRON, 2}, {I_EMERALD, 3, I_BUCKET, 1},
    {I_EMERALD, 2, I_SEEDS, 8}, {I_EMERALD, 1, I_CARROT, 4}, {I_EMERALD, 2, I_LAMP, 2}, {I_EMERALD, 5, I_ACC_SEA, 1},
    {I_EMERALD, 4, I_POT_NIGHT, 1}, {I_EMERALD, 3, I_BOTTLE, 6}, {I_EMERALD, 6, I_GOLEMCORE, 1}, {I_EMERALD, 2, I_SAPLING, 6},
    {I_WOOD, 16, I_EMERALD, 1}, {I_LEATHER, 5, I_EMERALD, 1}, {I_FUR, 3, I_EMERALD, 1}, {I_BONE, 8, I_EMERALD, 1},
    {I_WOOL, 6, I_EMERALD, 1}, {I_STRING, 6, I_EMERALD, 1}, {I_COAL, 10, I_EMERALD, 1}, {I_SHELL, 4, I_EMERALD, 1},
    {I_COOKED, 5, I_EMERALD, 1}, {I_GOLD, 2, I_EMERALD, 1}, {I_PUMPKIN, 3, I_EMERALD, 1}, {I_FISH, 6, I_EMERALD, 1},
    /* 6.2: rare stock - one of these is always the trader's last offer */
    {I_EMERALD, 12, I_BAG1, 1}, {I_EMERALD, 6, I_SADDLE, 1}, {I_EMERALD, 5, I_HORSESHOE, 1}, {I_EMERALD, 7, I_ROD2, 1},
    {I_EMERALD, 10, I_MANACRYSTAL, 1}, {I_EMERALD, 8, I_TREASUREMAP, 1}, {I_EMERALD, 4, I_CHERRYSAP, 2}, {I_EMERALD, 9, I_HORSEARMOR, 1},
    {I_EMERALD, 6, I_POT_STR, 2}, {I_EMERALD, 15, I_ENCHTABLE, 1}, {I_EMERALD, 8, I_CHANDELIER, 1}, {I_EMERALD, 7, I_PIANO, 1},
};
#define NRARE 12
#define NOFFERS ((int)(sizeof(OFFERS) / sizeof(OFFERS[0])))

/* ---------------- effects ---------------- */
enum { EF_REGEN, EF_SPEED, EF_STR, EF_NIGHT, EF_WARM, EF_POISON, EF_CHILL, EF_BURN, EF_BLESS, NEF };
static const char *EFNAME[NEF] = {"Regeneracja", "Szybkość", "Siła", "Nocne widzenie", "Ciepło", "Zatrucie", "Spowolnienie", "Podpalenie", "Błogosławieństwo"};
static const uint32_t EFCOL[NEF] = {0xff60a0, 0x60e0ff, 0xff8030, 0x8080ff, 0xffb040, 0x60c040, 0xa0d0ff, 0xff5020, 0xffe080};

/* ---------------- structures ---------------- */
enum { SR_CABIN, SR_RUINS, SR_TEMPLE, SR_SWAMPHUT, SR_MINE, SR_CAMP, SR_VILLAGE, SR_ISLAND, SR_CAVE, SR_NEST, SR_DUNGEON, SR_SHIP, SR_WRECK, SR_TOWER, SR_FARM, SR_GRAVEYARD, SR_OASIS, SR_SHRINE, SR_GARDEN, SR_CASTLE, SR_BANDITS, SR_FISHVIL, NSTRUCT_T };
static const char *SRNAME[NSTRUCT_T] = {"Opuszczona chata", "Ruiny", "Świątynia", "Chatka wiedźmy", "Stara kopalnia", "Obóz", "Wioska", "Wyspa skarbów", "Skarb w jaskini", "Gniazdo pająków", "Loch", "Statek piratów", "Wrak", "Strażnica", "Farma", "Cmentarz", "Oaza", "Kamienny krąg", "Zaginiony ogród", "Zamek", "Obóz bandytów", "Wioska rybacka"};

/* ---------------- state ---------------- */
#define WW 2000         /* 5.8: 25x bigger - 5x5 regions of 400x400, generated when you get close */
#define WH 4000         /* rows 0..1999 surface, 2000..3999 caves */
#define SURF 2000
#define CAVE0 2000
#define RS 400          /* region size */
#define NREG 5          /* regions per side */
#define MAXMOB 220
#define MAXCHEST 4000
#define MAXSTRUCT 2600
#define MAXSTRUCT_OLD 64   /* 5.0 - 5.2 saves */
typedef struct { uint8_t item, cnt; uint16_t dur; uint8_t ench, lvl; } Slot;
typedef struct { uint8_t type, face, tame, seed; float x, y, vx, vy, hp, cd, wt, wx, wy, hurt, stuck, scared, hx, hy, anim, atk; float burn, slow, t1, t2; uint8_t flags, home, pad1, pad2; } Mob;
#define MF_RAID 1  /* more flag bits in v9_decl.h */
typedef struct { int16_t x, y; uint8_t used, looted; Slot s[18]; } Chest;
typedef struct { int16_t x, y; uint8_t type, found, data, pad; float t; } Struct;
#define MAXGRAVE 16
typedef struct { int16_t x, y; uint8_t used, pad; char owner[16]; Slot s[40]; } Grave;
enum { Q_STATS = 40 };
enum { ST_WOOD, ST_STONE, ST_DIAMOND, ST_TAMED, ST_BOSS, ST_FISH, ST_CROPS, ST_KILLS, ST_EMERALD, ST_TRADES, ST_LOOT, ST_POTIONS, ST_SHEAR, ST_STRUCTS,
       ST_DEATHS, ST_MINED, ST_CRAFTS, ST_DIST, ST_CAVES, ST_ENCHANTS, ST_UPGRADES, ST_VQUESTS, ST_RAIDS, ST_B_ICE, ST_B_KING, ST_B_QUEEN, ST_B_DRAGON,
       ST_RUBY, ST_AMETHYST, ST_RIDES, ST_SAIL, ST_ISLANDS, ST_PVPKILLS, ST_VILLAGES, ST_MAXUPG,
       ST_ELITES, ST_BRAIDS, ST_DELIVER, ST_COLONY, ST_REPMAX };
enum { SK_HP, SK_STR, SK_BOW, SK_MINE, SK_SURV, SK_LUCK, NSK };
typedef struct {
    uint32_t magic;
    uint8_t ground[WH][WW], obj[WH][WW];
    int16_t ohp[WH][WW];
    float px, py, hp, hunger, thirst, temp, toilet, time;
    int face, day, sel, diff, quest, rain, storm;
    Slot inv[36]; Slot armor, acc;
    Mob mob[MAXMOB];
    Chest chest[MAXCHEST];
    Struct st[MAXSTRUCT]; int nst;
    uint32_t rng;
    float spawnT, animalT, growT, weatherT, traderT;
    float eff[NEF];
    int stat[Q_STATS];
    uint8_t crafted[256];
    float spawnX, spawnY, bedX, bedY; int hasBed;
    uint8_t explored[WH][WW / 8];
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
    /* 5.8 */
    uint32_t worldSeed; uint8_t regionGen[NREG][NREG]; uint8_t padR[3];
    int legacyCenter;   /* an old 400x400 world sits in region (2,2) */
    /* 5.9: base raids and the player's own settlement (all zero in older saves) */
    int braidOn, braidWave, braidNext; float braidT;
    int colonyOn, colonyX, colonyY, colonyDay;
    struct { uint8_t type, seed, job, pad; } colonist[8];
    int reserved4[15];
    /* 5.9.6: backpacks (zero in older saves) */
    int bagLevel; Slot bag[27];
    /* 6.0: map markers, the last grave, chest names */
    int lastGraveOn, lastGraveX, lastGraveY, markTrack;
    struct { int16_t x, y; uint8_t used, col; char name[18]; } marks[16];
    char chestName[MAXCHEST][14];
    int tutStep, tutDone;   /* 6.0.4: beginner tasks */
    /* 6.2 (all zero in older saves) */
    int hardcore, fog, wind, abyssGen, abyssBoss, horseShoe, horseArmor, lastWeatherSeason;
    float windDir, fishRec[8], strikeT, fogLeft;
    int reserved5[31];
} State;
#include "state_v7.h"
static State S;
