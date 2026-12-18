/* ================= Multiplayer: host-authoritative world, up to 4 players =================
   Transports: Steam P2P (lobbies, invites) and direct TCP (IP). Host simulates mobs/time/weather;
   players simulate themselves and send their world edits. */
/* ---------------- transport dispatch ---------------- */
static void netSendTo(int pid, WBuf *b, int reliable) {
    if (pid < 0 || pid >= MAXP) return;
    NetPlayer *p = &NP[pid];
    if (netMode == NM_CLIENT && pid == 0) {
        if (netHostKind == PK_TCP) tcp_send(netHostConn, b->d, b->n);
        else if (netHostKind == PK_STEAM) steam_send(netHostSid, b->d, b->n, reliable);
        return;
    }
    if (!p->active) return;
    if (p->kind == PK_TCP) tcp_send(p->conn, b->d, b->n);
    else if (p->kind == PK_STEAM) steam_send(p->sid, b->d, b->n, reliable);
}
static void netBroadcast(WBuf *b, int reliable, int except) {
    if (netMode != NM_HOST) return;
    for (int i = 1; i < MAXP; i++) if (NP[i].active && i != except) netSendTo(i, b, reliable);
}
static void netToHostOrAll(WBuf *b, int reliable) { if (netMode == NM_CLIENT) netSendTo(0, b, reliable); else netBroadcast(b, reliable, -1); }

/* ---------------- world snapshot (RLE) ---------------- */
static int rleEncode(const uint8_t *src, int n, uint8_t *dst) {
    int o = 0;
    for (int i = 0; i < n;) {
        int j = i; while (j < n && j - i < 255 && src[j] == src[i]) j++;
        dst[o++] = (uint8_t)(j - i); dst[o++] = src[i]; i = j;
    }
    return o;
}
static int rleDecode(const uint8_t *src, int n, uint8_t *dst, int max) {
    int o = 0;
    for (int i = 0; i + 1 < n && o < max; i += 2) { int c = src[i]; for (int k = 0; k < c && o < max; k++) dst[o++] = src[i + 1]; }
    return o;
}
/* 5.8: the world travels region by region - only regions that have been generated */
static int encodeRegion(int rx, int ry, uint8_t *out) {
    static uint8_t tmp[RS * RS];
    int o = 0;
    for (int L = 0; L < 2; L++) {
        int y0 = (L ? CAVE0 : 0) + ry * RS, x0 = rx * RS;
        for (int k = 0; k < 4; k++) {
            for (int j = 0; j < RS; j++) {
                if (k == 0) memcpy(tmp + j * RS, &S.ground[y0 + j][x0], RS);
                else if (k == 1) memcpy(tmp + j * RS, &S.obj[y0 + j][x0], RS);
                else for (int i = 0; i < RS; i++) tmp[j * RS + i] = (uint8_t)(((uint16_t)S.ohp[y0 + j][x0 + i]) >> ((k - 2) * 8));
            }
            int n = rleEncode(tmp, RS * RS, out + o + 4); int32_t nn = n; memcpy(out + o, &nn, 4); o += 4 + n;
        }
    }
    return o;
}
static int decodeRegion(int rx, int ry, const uint8_t *b, int len) {
    static uint8_t tmp[RS * RS];
    int o = 0;
    for (int L = 0; L < 2; L++) {
        int y0 = (L ? CAVE0 : 0) + ry * RS, x0 = rx * RS;
        for (int k = 0; k < 4; k++) {
            int32_t n; if (o + 4 > len) return -1; memcpy(&n, b + o, 4); o += 4;
            if (n < 0 || o + n > len) return -1;
            memset(tmp, 0, sizeof tmp); rleDecode(b + o, n, tmp, RS * RS); o += n;
            for (int j = 0; j < RS; j++) {
                if (k == 0) memcpy(&S.ground[y0 + j][x0], tmp + j * RS, RS);
                else if (k == 1) memcpy(&S.obj[y0 + j][x0], tmp + j * RS, RS);
                else for (int i = 0; i < RS; i++) { uint16_t v = (uint16_t)S.ohp[y0 + j][x0 + i]; v = k == 2 ? (uint16_t)((v & 0xff00) | tmp[j * RS + i]) : (uint16_t)((v & 0x00ff) | (tmp[j * RS + i] << 8)); S.ohp[y0 + j][x0 + i] = (int16_t)v; }
            }
            for (int j = 0; j < RS; j++) { memcpy(&shadowG[y0 + j][x0], &S.ground[y0 + j][x0], RS); memcpy(&shadowO[y0 + j][x0], &S.obj[y0 + j][x0], RS); }
        }
    }
    return o;
}
#define REGMAX (2 * 4 * (RS * RS * 2 + 4))
static uint8_t *buildWorldSnapshot(int *outLen) {
    int ng = 0; for (int j = 0; j < NREG; j++) for (int i = 0; i < NREG; i++) ng += S.regionGen[j][i] != 0;
    uint8_t *buf = malloc((size_t)ng * REGMAX + sizeof(Struct) * MAXSTRUCT + MAXCHEST * 18 + 65536);
    int o = 0;
    #define PUT(p, n) do { memcpy(buf + o, p, n); o += n; } while (0)
    int32_t hdr[8] = {MAGIC8, WW, WH, S.day, S.diff, S.rain, S.storm, S.nst};
    PUT(hdr, sizeof hdr); PUT(&S.time, 4); PUT(&S.spawnX, 4); PUT(&S.spawnY, 4); PUT(&S.worldSeed, 4);
    PUT(S.st, sizeof(Struct) * S.nst);
    PUT(&ng, 4);
    for (int j = 0; j < NREG; j++) for (int i = 0; i < NREG; i++) if (S.regionGen[j][i]) { uint8_t rr[2] = {(uint8_t)i, (uint8_t)j}; PUT(rr, 2); o += encodeRegion(i, j, buf + o); }
    /* chests: positions only (contents fetched on demand) */
    int nc = 0; for (int i = 0; i < MAXCHEST; i++) if (S.chest[i].used) nc++;
    PUT(&nc, 4);
    for (int i = 0; i < MAXCHEST; i++) if (S.chest[i].used) { int16_t xy[2] = {S.chest[i].x, S.chest[i].y}; PUT(xy, 4); }
    for (int i = 0; i < MAXCHEST; i++) if (S.chest[i].used) PUT(S.chestName[i], 14);
    #undef PUT
    *outLen = o; return buf;
}
static int applyWorldSnapshot(const uint8_t *b, int len) {
    int o = 0;
    #define GET(p, n) do { if (o + (n) > len) return 0; memcpy(p, b + o, n); o += n; } while (0)
    int32_t hdr[8]; GET(hdr, sizeof hdr);
    if (hdr[0] != (int32_t)MAGIC8 || hdr[1] != WW || hdr[2] != WH || hdr[7] < 0 || hdr[7] > MAXSTRUCT) return 0;
    S.day = hdr[3]; S.diff = hdr[4]; S.rain = hdr[5]; S.storm = hdr[6]; S.nst = hdr[7];
    GET(&S.time, 4); GET(&S.spawnX, 4); GET(&S.spawnY, 4); GET(&S.worldSeed, 4);
    GET(S.st, sizeof(Struct) * S.nst);
    for (int s = 0; s < S.nst; s++) S.st[s].found = 0;
    memset(shadowG, 0, sizeof shadowG); memset(shadowO, 0, sizeof shadowO);
    int ng; GET(&ng, 4); if (ng < 0 || ng > NREG * NREG) return 0;
    for (int k = 0; k < ng; k++) {
        uint8_t rr[2]; GET(rr, 2); if (rr[0] >= NREG || rr[1] >= NREG) return 0;
        int n = decodeRegion(rr[0], rr[1], b + o, len - o); if (n < 0) return 0; o += n;
        S.regionGen[rr[1]][rr[0]] = 1;
    }
    memset(S.chest, 0, sizeof S.chest);
    int nc = 0; GET(&nc, 4);
    for (int i = 0; i < nc && i < MAXCHEST; i++) { int16_t xy[2]; GET(xy, 4); S.chest[i].used = 1; S.chest[i].looted = 1; S.chest[i].x = xy[0]; S.chest[i].y = xy[1]; }
    for (int i = 0; i < nc && i < MAXCHEST; i++) { GET(S.chestName[i], 14); S.chestName[i][13] = 0; }
    #undef GET
    return 1;
}
/* host: a region was just generated - remember it as sent-state and push it to every client */
static uint8_t *regRxBuf; static int regRxLen, regRxGot;
static void netRegionGenerated(int rx, int ry) {
    int y0s = ry * RS, y0c = CAVE0 + ry * RS, x0 = rx * RS;
    for (int j = 0; j < RS; j++) {
        memcpy(&shadowG[y0s + j][x0], &S.ground[y0s + j][x0], RS); memcpy(&shadowO[y0s + j][x0], &S.obj[y0s + j][x0], RS);
        memcpy(&shadowG[y0c + j][x0], &S.ground[y0c + j][x0], RS); memcpy(&shadowO[y0c + j][x0], &S.obj[y0c + j][x0], RS);
    }
    if (netMode != NM_HOST) return;
    uint8_t *buf = malloc(REGMAX + sizeof(Struct) * MAXSTRUCT + MAXCHEST * 4 + 64); if (!buf) return;
    int o = 0;
    buf[o++] = (uint8_t)rx; buf[o++] = (uint8_t)ry;
    memcpy(buf + o, &S.nst, 4); o += 4; memcpy(buf + o, S.st, sizeof(Struct) * S.nst); o += sizeof(Struct) * S.nst;
    int ncPos = o, nc = 0; o += 4;
    for (int i = 0; i < MAXCHEST; i++) if (S.chest[i].used && S.chest[i].x >= x0 && S.chest[i].x < x0 + RS && ((S.chest[i].y >= y0s && S.chest[i].y < y0s + RS) || (S.chest[i].y >= y0c && S.chest[i].y < y0c + RS))) {
        int16_t xy[2] = {S.chest[i].x, S.chest[i].y}; memcpy(buf + o, xy, 4); o += 4; nc++; }
    memcpy(buf + ncPos, &nc, 4);
    o += encodeRegion(rx, ry, buf + o);
    for (int p = 0; p < MAXP; p++) if (p != myId && NP[p].active) {
        for (int off = 0; off < o; off += 60000) {
            int k = o - off < 60000 ? o - off : 60000;
            WBuf b; wb_init(&b, MSG_REGPART); wb_i32(&b, off); wb_i32(&b, o); wb_put(&b, buf + off, k); netSendTo(p, &b, 1);
        }
        WBuf b; wb_init(&b, MSG_REGEND); netSendTo(p, &b, 1);
    }
    free(buf);
}
static void applyRegionPacket(const uint8_t *b, int len) {
    if (len < 10) return;
    int o = 0, rx = b[o++], ry = b[o++]; if (rx >= NREG || ry >= NREG) return;
    int nst; memcpy(&nst, b + o, 4); o += 4; if (nst < 0 || nst > MAXSTRUCT || o + (int)sizeof(Struct) * nst + 4 > len) return;
    for (int k = 0; k < nst; k++) { uint8_t found = k < S.nst ? S.st[k].found : 0; memcpy(&S.st[k], b + o + k * sizeof(Struct), sizeof(Struct)); S.st[k].found = found; }
    S.nst = nst; o += sizeof(Struct) * nst;
    int nc; memcpy(&nc, b + o, 4); o += 4; if (nc < 0 || o + nc * 4 > len) return;
    for (int i = 0; i < nc; i++) { int16_t xy[2]; memcpy(xy, b + o + i * 4, 4); if (chestAt(xy[0], xy[1]) < 0) { int c = chestNew(xy[0], xy[1]); if (c >= 0) S.chest[c].looted = 1; } }
    o += nc * 4;
    if (decodeRegion(rx, ry, b + o, len - o) >= 0) S.regionGen[ry][rx] = 1;
}
static int netHostDedicatedFlag(void);

/* ---------------- player profile for joining other worlds ---------------- */
#define MPFILE DIR_SET "/minesurvival_mp_gracz.dat"
typedef struct { uint32_t magic; Slot inv[36]; Slot armor, acc; float hp, hunger, thirst; int quest, stat[Q_STATS]; uint8_t crafted[256]; char name[24]; uint8_t explored[800][50]; float bedX, bedY; int hasBed;
                 int xp, level, skillPts, skill[8]; uint32_t ach[2]; int vqType, vqItem, vqNeed, vqHave, vqReward, vqVillage, riding, horseSeed;
                 int bagLevel; Slot bag[27];
                 int markTrack; struct { int16_t x, y; uint8_t used, col; char name[18]; } marks[16];
                 float px, py; int posOk, tutStep, tutDone; int reservedP[16]; } MPProfile;   /* 5.9.6: backpack at the end; older files are just shorter */
static void profileFromS(MPProfile *pp) {
    MPProfile p; memset(&p, 0, sizeof p); p.magic = MAGIC;
    memcpy(p.inv, S.inv, sizeof p.inv); p.armor = S.armor; p.acc = S.acc; p.hp = S.hp; p.hunger = S.hunger; p.thirst = S.thirst;
    p.quest = S.quest; memcpy(p.stat, S.stat, sizeof p.stat); memcpy(p.crafted, S.crafted, sizeof p.crafted); memcpy(p.name, myName, 24);
    p.bedX = S.bedX; p.bedY = S.bedY; p.hasBed = S.hasBed;
    p.xp = S.xp; p.level = S.level; p.skillPts = S.skillPts; memcpy(p.skill, S.skill, sizeof p.skill); memcpy(p.ach, S.ach, sizeof p.ach);
    p.vqType = S.vqType; p.vqItem = S.vqItem; p.vqNeed = S.vqNeed; p.vqHave = S.vqHave; p.vqReward = S.vqReward; p.vqVillage = S.vqVillage; p.riding = S.riding; p.horseSeed = S.horseSeed;
    p.bagLevel = S.bagLevel; memcpy(p.bag, S.bag, sizeof p.bag); p.markTrack = S.markTrack; memcpy(p.marks, S.marks, sizeof p.marks);
    p.px = S.px; p.py = S.py; p.posOk = playerDeadT <= 0; p.tutStep = S.tutStep; p.tutDone = S.tutDone;
    *pp = p;
}
/* 6.0.4: the host keeps every player's data, per world. The client sends it every 30 s and when leaving. */
static uint8_t *profPack(const MPProfile *p, int *outLen) {
    uint8_t *b = malloc(sizeof(MPProfile) * 2 + 16); int n = rleEncode((const uint8_t *)p, sizeof(MPProfile), b + 4); int32_t sz = sizeof(MPProfile); memcpy(b, &sz, 4); *outLen = n + 4; return b;
}
static int profUnpack(const uint8_t *b, int len, MPProfile *p) {
    if (len < 4) return 0; int32_t sz; memcpy(&sz, b, 4); if (sz <= 0 || sz > (int32_t)sizeof(MPProfile) * 2) return 0;
    uint8_t *tmp = calloc(1, sz > (int)sizeof(MPProfile) ? sz : (int)sizeof(MPProfile)); rleDecode(b + 4, len - 4, tmp, sz);
    memset(p, 0, sizeof *p); memcpy(p, tmp, sz < (int)sizeof(MPProfile) ? sz : (int)sizeof(MPProfile)); free(tmp);
    return p->magic == MAGIC;
}
static void profLocalSave(const MPProfile *p);
static void saveProfile(void) {
    if (netMode != NM_CLIENT || !netWorldReady || !profileReady) return;
    static MPProfile p; profileFromS(&p); profLocalSave(&p);
    int n; uint8_t *b = profPack(&p, &n);
    WBuf w; wb_init(&w, MSG_PROFSAVE); wb_put(&w, b, n); netSendTo(0, &w, 1); free(b);
}
static void profilePath(const char *name, char *out, int n) {
    char base[96]; snprintf(base, sizeof base, "%s", curSave); char *dot = strrchr(base, '.'); if (dot) *dot = 0;
    char safe[32]; int k = 0; for (const char *c = name; *c && k < 24; c++) { unsigned char ch = (unsigned char)*c; safe[k++] = (isalnum(ch) || ch == '-' || ch == '_') ? (char)ch : '_'; } safe[k] = 0; if (!k) snprintf(safe, sizeof safe, "Gracz");
    char dir[110]; snprintf(dir, sizeof dir, "%s_gracze", base); MKDIR(dir);
    snprintf(out, n, "%s/%s.dat", dir, safe);
}
static void profileToS(const MPProfile *pp);
static int loadProfile(void);
static void profilePathU(const char *name, const uint32_t *uid, char *out, int n) {
    profilePath(name, out, n);
    if (uid && (uid[0] || uid[1])) { char *dot = strrchr(out, '.'); if (dot) snprintf(dot, n - (int)(dot - out), "_%08x%08x.dat", uid[0], uid[1]); }
}
static int profEmpty(const MPProfile *p) {
    for (int i = 0; i < 36; i++) if (p->inv[i].item) return 0;
    for (int i = 0; i < 27; i++) if (p->bag[i].item) return 0;
    return !p->armor.item && !p->acc.item && p->level <= 1;
}
/* a player's things used to sit in "<name>.dat"; give that file to its owner once - unless the name is the shared default
   or someone with the same name is playing right now (then we cannot know whose it is) */
static void profileAdoptLegacy(int pid, const char *path) {
    FILE *f = fopen(path, "rb"); if (f) { fclose(f); return; }
    if (!NP[pid].uid[0] && !NP[pid].uid[1]) return;
    if (!strcmp(NP[pid].name, "Gracz")) return;
    for (int i = 1; i < MAXP; i++) if (i != pid && NP[i].active && !strcmp(NP[i].name, NP[pid].name)) return;
    char old[160]; profilePath(NP[pid].name, old, sizeof old);
    rename(old, path);
}
static void profLocalPath(char *out, int n) {
    char safe[40]; int k = 0; for (const char *c = S.worldName; *c && k < 30; c++) { unsigned char ch = (unsigned char)*c; safe[k++] = isalnum(ch) ? (char)ch : '_'; } safe[k] = 0;
    MKDIR(DIR_SET "/kopie_multiplayer");
    snprintf(out, n, DIR_SET "/kopie_multiplayer/swiat_%08x_%s.dat", S.worldSeed, safe);
}
static void profLocalSave(const MPProfile *p) {
    /* written even when empty (after a death the things are in the grave - restoring them would duplicate them) */
    char path[160], tmp[170]; profLocalPath(path, sizeof path); snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *f = fopen(tmp, "wb"); if (!f) return; int ok = fwrite(p, sizeof *p, 1, f) == 1; if (fclose(f) != 0) ok = 0;
    if (ok) { remove(path); rename(tmp, path); } else remove(tmp);
}
static int profLocalRestore(void) {
    char path[160]; profLocalPath(path, sizeof path);
    static MPProfile p; FILE *f = fopen(path, "rb"); if (!f) return 0;
    int ok = fread(&p, sizeof p, 1, f) == 1 && p.magic == MAGIC; fclose(f);
    if (!ok || profEmpty(&p)) return 0;
    profileToS(&p); return 1;
}
/* 6.1 moved the old shared file aside; a player who lost their things in 6.1 gets that copy back once */
static int profStaryRestore(void) {
    const char *old = DIR_SET "/minesurvival_mp_gracz_stary.dat";
    FILE *f = fopen(old, "rb"); if (!f) return 0; fclose(f);
    FILE *g = fopen(MPFILE, "rb"); if (g) { fclose(g); return 0; }
    if (rename(old, MPFILE) != 0) return 0;
    int ok = loadProfile();
    const char *used = DIR_SET "/minesurvival_mp_gracz_stary_uzyty.dat"; remove(used); rename(MPFILE, used);
    return ok;
}
static void uidInit(void) {
    FILE *f = fopen(DIR_SET "/gracz_id.txt", "r");
    if (f) { unsigned a = 0, b = 0; if (fscanf(f, "%x %x", &a, &b) == 2) { myUid[0] = a; myUid[1] = b; } fclose(f); }
    if (myUid[0] || myUid[1]) return;
    uint32_t t = (uint32_t)time(NULL); myUid[0] = (uint32_t)rand() ^ (t * 2654435761u) ^ ((uint32_t)rand() << 16); myUid[1] = ((uint32_t)rand() << 15) ^ (uint32_t)rand() ^ (uint32_t)(size_t)&t ^ (t >> 7);
    if (!myUid[0] && !myUid[1]) myUid[1] = 1;
    f = fopen(DIR_SET "/gracz_id.txt", "w"); if (f) { fprintf(f, "%08x %08x\n", myUid[0], myUid[1]); fclose(f); }
}
static void hostSaveProfile(int pid, const uint8_t *data, int len) {
    MPProfile p; if (pid <= 0 || pid >= MAXP || !profUnpack(data, len, &p)) return;
    char path[160]; profilePathU(NP[pid].name, NP[pid].uid, path, sizeof path);
    char tmp[170]; snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *f = fopen(tmp, "wb"); if (!f) return; int ok = fwrite(&p, sizeof p, 1, f) == 1; if (fclose(f) != 0) ok = 0;
    if (ok) { char bak[176]; snprintf(bak, sizeof bak, "%s.kopia", path); remove(bak); rename(path, bak); rename(tmp, path); } else remove(tmp);
}
static void hostSendProfile(int pid) {
    char path[160]; profilePathU(NP[pid].name, NP[pid].uid, path, sizeof path);
    profileAdoptLegacy(pid, path);
    static MPProfile p; memset(&p, 0, sizeof p); int has = 0;
    FILE *f = fopen(path, "rb");
    if (f) { fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET); if (sz > 0 && sz <= (long)sizeof p) has = fread(&p, sz, 1, f) == 1 && p.magic == MAGIC; fclose(f); }
    WBuf w; wb_init(&w, MSG_PROFILE); wb_u8(&w, has);
    if (has) { int n; uint8_t *b = profPack(&p, &n); wb_put(&w, b, n); free(b); }
    netSendTo(pid, &w, 1);
}
#define OLDPROF(N) typedef struct { uint32_t magic; Slot inv[36]; Slot armor, acc; float hp, hunger, thirst; int quest, stat[Q_STATS]; uint8_t crafted[N]; char name[24]; uint8_t explored[800][50]; float bedX, bedY; int hasBed; \
                 int xp, level, skillPts, skill[8]; uint32_t ach[2]; int vqType, vqItem, vqNeed, vqHave, vqReward, vqVillage, riding, horseSeed; } MPProfile##N;
OLDPROF(146)
OLDPROF(156)
#define CONVPROF(N) if (sz == (long)sizeof(MPProfile##N)) { static MPProfile##N o; if (fread(&o, sizeof o, 1, f) == 1 && o.magic == MAGIC) { \
    p.magic = o.magic; memcpy(p.inv, o.inv, sizeof p.inv); p.armor = o.armor; p.acc = o.acc; p.hp = o.hp; p.hunger = o.hunger; p.thirst = o.thirst; p.quest = o.quest; memcpy(p.stat, o.stat, sizeof p.stat); \
    memcpy(p.crafted, o.crafted, N); memcpy(p.name, o.name, 24); memcpy(p.explored, o.explored, sizeof p.explored); p.bedX = o.bedX; p.bedY = o.bedY; p.hasBed = o.hasBed; p.xp = o.xp; p.level = o.level; \
    p.skillPts = o.skillPts; memcpy(p.skill, o.skill, sizeof p.skill); memcpy(p.ach, o.ach, sizeof p.ach); p.vqType = o.vqType; p.vqItem = o.vqItem; p.vqNeed = o.vqNeed; p.vqHave = o.vqHave; \
    p.vqReward = o.vqReward; p.vqVillage = o.vqVillage; p.riding = o.riding; p.horseSeed = o.horseSeed; ok = 1; } }
static void profileToS(const MPProfile *pp) {
    const MPProfile p0 = *pp; const MPProfile *pq = &p0;
#define p (*pq)
    memcpy(S.inv, p.inv, sizeof p.inv); S.armor = p.armor; S.acc = p.acc; S.hp = p.hp > 10 ? p.hp : 100; S.hunger = p.hunger; S.thirst = p.thirst;
    S.quest = p.quest; memcpy(S.stat, p.stat, sizeof p.stat); memcpy(S.crafted, p.crafted, sizeof p.crafted);
    S.bedX = p.bedX; S.bedY = p.bedY; S.hasBed = p.hasBed;
    S.xp = p.xp; S.level = p.level < 1 ? 1 : p.level; S.skillPts = p.skillPts; memcpy(S.skill, p.skill, sizeof p.skill); memcpy(S.ach, p.ach, sizeof p.ach);
    S.vqType = p.vqType; S.vqItem = p.vqItem; S.vqNeed = p.vqNeed; S.vqHave = p.vqHave; S.vqReward = p.vqReward; S.vqVillage = p.vqVillage; S.riding = p.riding; S.horseSeed = p.horseSeed;
    S.bagLevel = p.bagLevel >= 0 && p.bagLevel <= 3 ? p.bagLevel : 0; memcpy(S.bag, p.bag, sizeof S.bag);
    S.markTrack = p.markTrack; memcpy(S.marks, p.marks, sizeof S.marks);
    if (S.hp > maxHp()) S.hp = maxHp();
#undef p
    if (pp->posOk && inW((int)pp->px, (int)pp->py)) { S.px = pp->px; S.py = pp->py; }
    S.tutStep = pp->tutStep; S.tutDone = pp->tutDone;
}
static int loadProfile(void) {
    static MPProfile p; FILE *f = fopen(MPFILE, "rb"); if (!f) return 0;
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    int ok = 0; memset(&p, 0, sizeof p);
    if (sz == (long)sizeof p) ok = fread(&p, sizeof p, 1, f) == 1 && p.magic == MAGIC;
    else if (sz == (long)offsetof(MPProfile, bagLevel) || sz == (long)offsetof(MPProfile, markTrack) || sz == (long)offsetof(MPProfile, px)) ok = fread(&p, sz, 1, f) == 1 && p.magic == MAGIC;   /* older, shorter files */
    else { CONVPROF(146) CONVPROF(156) }
    fclose(f);
    if (!ok) return 0;
    profileToS(&p);
    return 1;
}

/* ---------------- session control ---------------- */
static int netHostDedicated = 0;
static int netHostDedicatedFlag(void) { return netHostDedicated; }
static void netReset(void) {
    netHostDedicated = 0; netCfg = srvCfg; netCfg.mapMarkers = 1; netCfg.farPlayers = 1; netCfg.keepInv = 0;
    memset(NP, 0, sizeof NP); netConnecting = 0; netWorldReady = 0; profileReady = 0; netHostConn = -1; netHostKind = PK_NONE; netHostSid = 0;
    free(netWorldBuf); netWorldBuf = 0; netWorldLen = netWorldGot = 0; chestWaitX = chestWaitY = -1;
}
static void netStop(int sendBye) {
    if (netMode == NM_NONE) return;
    if (netMode == NM_HOST) { upnpClose(); if (pubIPState >= 2) pubIPState = 0; }
    if (netMode == NM_CLIENT) saveProfile();   /* the host stores our things before we say goodbye */
    if (sendBye) { WBuf b; wb_init(&b, MSG_BYE); netToHostOrAll(&b, 1); }
    tcp_drain(400);
    tcp_shutdown(); steam_leave();
    netMode = NM_NONE; netReset();
}
static void netHostBegin(void) {
    netReset(); netMode = NM_HOST; myId = 0;
    netCfg = srvCfg; S.pvp = srvCfg.pvp || srvCfg.factions;
    NP[0].active = !dedicated; snprintf(NP[0].name, 24, "%s", myName);
    memcpy(shadowG, S.ground, sizeof shadowG); memcpy(shadowO, S.obj, sizeof shadowO);
    if (!tcp_host_start(srvCfg.port > 0 ? srvCfg.port : TCP_PORT)) chatAdd("Nie udało się otworzyć portu - może inny serwer już działa?", 0xff8080);
    if (steamOk && !dedicated) steam_create_lobby();
    chatAdd(dedicated ? "Serwer uruchomiony." : "Serwer uruchomiony. Znajomi mogą dołączyć!", 0x90ff90);
}
static void netSendCfg(int pid) {
    WBuf b; wb_init(&b, MSG_CFG); wb_put(&b, netCfg.name, 32); wb_put(&b, netCfg.motd, 64);
    wb_u8(&b, netCfg.pvp | netCfg.mapMarkers << 1 | netCfg.farPlayers << 2 | netCfg.keepInv << 3 | netCfg.mobs << 4 | netCfg.factions << 5); wb_u8(&b, netCfg.maxPlayers); wb_u8(&b, dedicated);
    if (pid < 0) netBroadcast(&b, 1, -1); else netSendTo(pid, &b, 1);
}
static int netPlayerCount(void) { int c = 0; for (int i = 0; i < MAXP; i++) if (NP[i].active) c++; return c; }
static void netSendHello(void) {
    WBuf b; wb_init(&b, MSG_HELLO); wb_u8(&b, NET_VER); wb_put(&b, myName, 24); wb_u8(&b, skinShirt); wb_u8(&b, skinHair); wb_u8(&b, skinSkin); wb_i32(&b, (int)myUid[0]); wb_i32(&b, (int)myUid[1]); netSendTo(0, &b, 1);
}
static int netJoinTcp(const char *ip) {
    netReset(); netMode = NM_CLIENT; netConnecting = 1; netError[0] = 0;
    char host[80]; int port; splitHostPort(ip, host, sizeof host, &port);
    int c = tcp_connect(host, port);
    if (c < 0) { snprintf(netError, sizeof netError, "Nie można połączyć z serwerem (sprawdź, czy jest włączony)."); netMode = NM_NONE; netConnecting = 0; return 0; }
    netHostKind = PK_TCP; netHostConn = c; netLastHost = netTime;
    netSendHello(); return 1;
}
/* steam callbacks */
static void net_on_lobby_created(uint64_t lobby) {
    char b[64]; snprintf(b, sizeof b, "Świat gracza %s", myName);
    steam_set_lobby_data("game", "MineSurvivalPC"); steam_set_lobby_data("name", b);
    chatAdd("Lobby Steam gotowe. Zaproś znajomych (pauza -> Zaproś).", 0x90ff90);
    (void)lobby;
}
static void net_on_lobby_entered(uint64_t lobby, uint64_t owner) {
    (void)lobby;
    if (netMode == NM_HOST) return;
    if (owner == steamMe) return;
    netReset(); netMode = NM_CLIENT; netConnecting = 1; netHostKind = PK_STEAM; netHostSid = owner; netLastHost = netTime;
    netSendHello();
}
static void net_on_join_requested(uint64_t lobby) {
    if (netMode != NM_NONE) netStop(1);
    steam_join_lobby(lobby);
}
static void net_on_member_left(uint64_t who) {
    if (netMode == NM_HOST) { for (int i = 1; i < MAXP; i++) if (NP[i].active && NP[i].kind == PK_STEAM && NP[i].sid == who) {
        char b[64]; snprintf(b, sizeof b, "%s opuścił grę.", NP[i].name); chatAdd(b, 0xffa060); NP[i].active = 0; } }
    else if (netMode == NM_CLIENT && who == netHostSid) { snprintf(netError, sizeof netError, "Gospodarz zakończył grę."); netStop(0); mode = MODE_TITLE; }
}

/* ---------------- sending ---------------- */
static void netSendPInfo(void) {
    WBuf b; wb_init(&b, MSG_PINFO);
    NP[0].skin[0] = netMode == NM_HOST ? skinShirt : NP[0].skin[0]; NP[0].skin[1] = netMode == NM_HOST ? skinHair : NP[0].skin[1]; NP[0].skin[2] = netMode == NM_HOST ? skinSkin : NP[0].skin[2];
    for (int i = 0; i < MAXP; i++) { wb_u8(&b, NP[i].active); wb_put(&b, NP[i].name, 24); wb_u8(&b, NP[i].skin[0]); wb_u8(&b, NP[i].skin[1]); wb_u8(&b, NP[i].skin[2]); }
    netBroadcast(&b, 1, -1);
}
static void netSendPState(void) {
    WBuf b; wb_init(&b, MSG_PSTATE);
    if (netMode == NM_CLIENT) {
        wb_u8(&b, 1); wb_u8(&b, myId); wb_f32(&b, S.px); wb_f32(&b, S.py); wb_u8(&b, S.face); wb_u8(&b, walkT > 0 ? ((int)walkT & 1) + 1 : 0);
        wb_u8(&b, selSlot()->item); wb_u8(&b, S.armor.item); wb_u8(&b, playerDeadT > 0 ? 0 : (int)clampf(S.hp * 100 / maxHp(), 1, 100));
        wb_u8(&b, (playerOnWater() && !S.riding ? 1 : 0) | (S.riding ? 2 : 0) | (sitting ? 4 : 0)); wb_u8(&b, S.level); wb_u8(&b, S.armor.ench); wb_u16(&b, myPing);
        netSendTo(0, &b, 0);
    } else {
        if (!dedicated) { NP[0].x = S.px; NP[0].y = S.py; } NP[0].face = S.face; NP[0].walk = walkT > 0 ? ((int)walkT & 1) + 1 : 0; NP[0].held = selSlot()->item; NP[0].armor = S.armor.item; NP[0].hp = playerDeadT > 0 ? 0 : (int)clampf(S.hp * 100 / maxHp(), 1, 100);
        NP[0].pflags = (playerOnWater() && !S.riding ? 1 : 0) | (S.riding ? 2 : 0) | (sitting ? 4 : 0); NP[0].level = S.level; NP[0].armorEnch = S.armor.ench;
        int n = 0; for (int i = 0; i < MAXP; i++) if (NP[i].active) n++;
        wb_u8(&b, n);
        for (int i = 0; i < MAXP; i++) if (NP[i].active) {
            wb_u8(&b, i); wb_f32(&b, NP[i].x); wb_f32(&b, NP[i].y); wb_u8(&b, NP[i].face); wb_u8(&b, (int)NP[i].walk);
            wb_u8(&b, NP[i].held); wb_u8(&b, NP[i].armor); wb_u8(&b, NP[i].hp); wb_u8(&b, NP[i].pflags); wb_u8(&b, NP[i].level); wb_u16(&b, i == 0 ? 0 : NP[i].ping);
        }
        netBroadcast(&b, 0, -1);
    }
}
static void netSendMobs(void) {
    int idx[MAXMOB], n = 0;
    for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type) idx[n++] = i;
    int chunks = (n + 59) / 60; if (chunks == 0) chunks = 1;
    for (int c = 0; c < chunks; c++) {
        WBuf b; wb_init(&b, MSG_MOBS);
        wb_u8(&b, c); wb_u8(&b, c == chunks - 1); wb_f32(&b, S.time); wb_i32(&b, S.day); wb_u8(&b, S.rain | (S.storm << 1) | (lightningT > 0.3f ? 4 : 0) | (S.pvp ? 8 : 0) | (S.raidOn ? 16 : 0) | (S.creative ? 32 : 0) | (S.fog ? 64 : 0) | (S.wind ? 128 : 0)); wb_u8(&b, S.braidOn ? S.braidWave : 0);
        int from = c * 60, to = from + 60 > n ? n : from + 60;
        wb_u8(&b, to - from);
        for (int k = from; k < to; k++) {
            Mob *m = &S.mob[idx[k]];
            wb_u8(&b, idx[k]); wb_u8(&b, m->type); wb_u16(&b, (int)(m->x * 16)); wb_u16(&b, (int)(m->y * 16));
            wb_u16(&b, (int)clampf(m->hp, 0, 65535)); wb_u8(&b, m->face | (m->tame << 1) | (m->hurt > 0 ? 4 : 0) | (m->burn > 0 ? 8 : 0) | (m->slow > 0 ? 16 : 0) | (m->flags & MF_RAID ? 32 : 0) | (m->flags & MF_BABY ? 64 : 0) | (m->flags & MF_PET ? 128 : 0)); wb_u8(&b, m->seed); wb_u16(&b, (int)clampf(isBoss(m->type) ? m->atk * 100 : m->atk, 0, 65535)); wb_u8(&b, eliteOf(m)); wb_u8(&b, m->pad1);
        }
        netBroadcast(&b, 0, -1);
    }
    { WBuf b; wb_init(&b, MSG_FX); wb_f32(&b, S.tornX); wb_f32(&b, S.tornY); wb_f32(&b, S.tornT); wb_f32(&b, meteorX); wb_f32(&b, meteorY); wb_f32(&b, meteorT); netBroadcast(&b, 0, -1); }
}
/* only the area around players is compared - the world is far too big to scan every tick.
   Changes far away are sent once somebody comes close. */
static void netScanBox(WBuf *b, int *cnt, float px_, float py_) {
    int cx = (int)px_, cy = (int)py_, R = 44;
    int x0 = cx - R < 0 ? 0 : cx - R, x1 = cx + R >= WW ? WW - 1 : cx + R;
    int lo = cy >= CAVE0 ? CAVE0 : 0, hi = cy >= CAVE0 ? WH : SURF;
    int y0 = cy - R < lo ? lo : cy - R, y1 = cy + R >= hi ? hi - 1 : cy + R;
    for (int y = y0; y <= y1 && *cnt < 3000; y++) {
        if (!memcmp(&shadowG[y][x0], &S.ground[y][x0], x1 - x0 + 1) && !memcmp(&shadowO[y][x0], &S.obj[y][x0], x1 - x0 + 1)) continue;
        for (int x = x0; x <= x1 && *cnt < 3000; x++) if (shadowG[y][x] != S.ground[y][x] || shadowO[y][x] != S.obj[y][x]) {
            shadowG[y][x] = S.ground[y][x]; shadowO[y][x] = S.obj[y][x];
            wb_u16(b, x); wb_u16(b, y); wb_u8(b, S.ground[y][x]); wb_u8(b, S.obj[y][x]); wb_u16(b, (uint16_t)S.ohp[y][x]); (*cnt)++;
        }
    }
}
static void netSendTiles(void) {
    WBuf b; wb_init(&b, MSG_TILES); int cntPos = b.n; wb_u16(&b, 0); int cnt = 0;
    if (!(netMode == NM_HOST && netHostDedicated)) netScanBox(&b, &cnt, S.px, S.py);
    if (netMode == NM_HOST) for (int p = 0; p < MAXP; p++) if (p != myId && NP[p].active) netScanBox(&b, &cnt, NP[p].x, NP[p].y);
    if (!cnt) return;
    uint16_t c16 = (uint16_t)cnt; memcpy(b.d + cntPos, &c16, 2);
    netToHostOrAll(&b, 1);
}
/* 5.9.1: one player at a time per chest - otherwise two copies of the contents existed and both could be taken */
static uint8_t chestLock[MAXCHEST];
static int chestLockedByOther(int c, int pid) {
    int l = chestLock[c];
    if (l && (l - 1 == myId || (l - 1 > 0 && l - 1 < MAXP && NP[l - 1].active)) && l - 1 != pid) return 1;
    if (l && l - 1 != pid) chestLock[c] = 0;   /* the holder left */
    if (pid != myId && netMode == NM_HOST && mode == MODE_INV && openChest == c) return 1;   /* the host has it open */
    return 0;
}
static int chestLockedByOtherFwd(int c) { return chestLockedByOther(c, myId); }
static void netSendChest(int pid, int c, int type) {
    WBuf b; wb_init(&b, type); wb_u16(&b, S.chest[c].x); wb_u16(&b, S.chest[c].y);
    for (int i = 0; i < 18; i++) wb_slot(&b, &S.chest[c].s[i]);
    if (type == MSG_CHESTPUT) netSendTo(0, &b, 1); else netSendTo(pid, &b, 1);
}
/* client: every change in an open chest goes to the host at once (close = 1 releases the chest) */
static Slot chestSent[18];
static void netChestSync(int close) {
    if (netMode != NM_CLIENT || openChest < 0) return;
    Chest *ch = &S.chest[openChest];
    if (!close && !memcmp(chestSent, ch->s, sizeof chestSent)) return;
    WBuf b; wb_init(&b, MSG_CHESTPUT); wb_u16(&b, ch->x); wb_u16(&b, ch->y);
    for (int i = 0; i < 18; i++) wb_slot(&b, &ch->s[i]);
    wb_u8(&b, close); netSendTo(0, &b, 1);
    memcpy(chestSent, ch->s, sizeof chestSent);
}
static void netGive(int pid, int item, int n, float x, float y) {
    if (pid == NK_WORLD) { dropItemN(item, n, 0, x, y); return; }
    if (pid == myId || netMode != NM_HOST) { giveItem(item, n, x, y); return; }
    WBuf b; wb_init(&b, MSG_GIVE); wb_u8(&b, item); wb_u8(&b, n); wb_f32(&b, x); wb_f32(&b, y); wb_u16(&b, 0); wb_u8(&b, 0); wb_u8(&b, 0); netSendTo(pid, &b, 1);
}
static void netGiveSlot(int pid, const Slot *s, float x, float y) {
    if (pid == myId || netMode != NM_HOST) { giveSlotLocal(s, x, y); return; }
    WBuf b; wb_init(&b, MSG_GIVE); wb_u8(&b, s->item); wb_u8(&b, s->cnt); wb_f32(&b, x); wb_f32(&b, y); wb_u16(&b, s->dur); wb_u8(&b, s->ench); wb_u8(&b, s->lvl); netSendTo(pid, &b, 1);
}
static void netGiveXP(int pid, int xp, int flags) {
    if (pid <= 0 || pid >= MAXP) return;
    if (pid == myId || netMode != NM_HOST) { applyRemoteXP(xp, flags, S.px, S.py); return; }
    if (pid <= 0 || pid >= MAXP || !NP[pid].active) return;
    WBuf b; wb_init(&b, MSG_XP); wb_u16(&b, xp); wb_u8(&b, flags); netSendTo(pid, &b, 1);
}
static void netSendProj(int a) {
    Arrow *r = &arrows[a];
    WBuf b; wb_init(&b, MSG_PROJ); wb_f32(&b, r->x); wb_f32(&b, r->y); wb_f32(&b, r->vx); wb_f32(&b, r->vy); wb_u8(&b, r->kind); wb_f32(&b, r->t); netBroadcast(&b, 0, -1);
}
static void netDamage(int pid, float amt, float fx, float fy, int eff) {
    if (pid == myId) {
        if (S.creative) return;
        if (netAttacker != 255) { lastHitBy = netAttacker; lastHitT = gtime; }
        damagePlayer(amt, fx, fy);
        if (eff & 1) { if (S.eff[EF_POISON] < 6) S.eff[EF_POISON] = 6; }
        if (eff & 2) { if (S.eff[EF_CHILL] < 4) S.eff[EF_CHILL] = 4; }
        if ((eff & 4) && S.armor.item != I_ARMORDRAGON) { if (S.eff[EF_BURN] < 4) S.eff[EF_BURN] = 4; }
        return;
    }
    WBuf b; wb_init(&b, MSG_DMG); wb_f32(&b, amt); wb_f32(&b, fx); wb_f32(&b, fy); wb_u8(&b, eff); wb_u8(&b, netAttacker); netSendTo(pid, &b, 1);
}
static void netChatSend(const char *text) {
    WBuf b; wb_init(&b, MSG_CHAT); wb_u8(&b, myId); wb_put(&b, text, (int)strlen(text) + 1);
    char line[128]; snprintf(line, sizeof line, "%s: %s", myName, text); chatAdd(line, PCOL[myId] | 0x404040);
    netToHostOrAll(&b, 1);
}
static void netMobAct(int act, int idx, float x, float y) {
    WBuf b; wb_init(&b, MSG_MOBACT); wb_u8(&b, act); wb_u8(&b, idx); wb_f32(&b, x); wb_f32(&b, y); netSendTo(0, &b, 1);
}

static void netSendGrave(int x, int y, Slot *items) {
    WBuf b; wb_init(&b, MSG_GRAVE); wb_u16(&b, x); wb_u16(&b, y);
    for (int i = 0; i < 40; i++) wb_slot(&b, &items[i]);
    netSendTo(0, &b, 1);
}
/* host / singleplayer: the boss leaves when every player is dead */
static void bossAllDeadCheck(void) {
    int bt = anyBoss();
    if (netMode == NM_CLIENT || !bt) return;
    if (playerDeadT <= 0) return;
    if (netMode == NM_HOST) for (int i = 1; i < MAXP; i++) if (NP[i].active && NP[i].hp > 0) return;
    for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type && isBoss(S.mob[i].type)) { burst(S.mob[i].x, S.mob[i].y - 1, 0x6a2a8a, 40, 4); S.mob[i].type = 0; }
    char t[96]; snprintf(t, sizeof t, "Wszyscy zginęli - %s odchodzi...", MI[bt].name);
    setMsgC(t, 0xff8080); chatAdd(t, 0xff8080);
    if (netMode == NM_HOST) { WBuf c; wb_init(&c, MSG_CHAT); wb_u8(&c, 255); wb_put(&c, t, (int)strlen(t) + 1); netBroadcast(&c, 1, -1); }
}

/* nearest player (host side) for mob AI */
static int nearestPlayer(float x, float y, float *ox, float *oy) {
    int best = -1; float bd = 1e9f;
    for (int i = 0; i < MAXP; i++) {
        if (i == myId) { if ((mode != MODE_PLAY && mode != MODE_INV && mode != MODE_PAUSE && mode != MODE_MAP && mode != MODE_ACH) || playerDeadT > 0) continue; }
        else if (!NP[i].active || netMode != NM_HOST || NP[i].hp <= 0) continue;
        float px_ = i == myId ? S.px : NP[i].x, py_ = i == myId ? S.py : NP[i].y;
        if (layerOf(py_) != layerOf(y)) continue;
        float d = hypotf(px_ - x, py_ - y); if (d < bd) { bd = d; best = i; if (ox) *ox = px_; if (oy) *oy = py_; }
    }
    if (best < 0) { if (ox) *ox = S.px; if (oy) *oy = S.py; }
    return best;
}

/* ---------------- receiving ---------------- */
static int netPidForTcp(int conn) { for (int i = 1; i < MAXP; i++) if (NP[i].active && NP[i].kind == PK_TCP && NP[i].conn == conn) return i; return -1; }
static int netPidForSteam(uint64_t sid) { for (int i = 1; i < MAXP; i++) if (NP[i].active && NP[i].kind == PK_STEAM && NP[i].sid == sid) return i; return -1; }

static void netHandle(int from, int kind, int conn, uint64_t sid, const uint8_t *d, int n) {
    RBuf r = {d, n, 0};
    int type = rb_u8(&r);
    if (netMode == NM_HOST) {
        if (type == MSG_PING) {
            WBuf b; wb_init(&b, MSG_PONG); wb_u8(&b, NET_VER); char nm[32]; memset(nm, 0, 32); snprintf(nm, 32, "%s", netCfg.name); wb_put(&b, nm, 32);
            wb_u8(&b, netPlayerCount()); wb_u8(&b, netCfg.maxPlayers); wb_u8(&b, S.creative); wb_u8(&b, S.pvp); wb_u8(&b, dedicated); wb_i32(&b, S.day);
            if (kind == PK_TCP) tcp_send(conn, b.d, b.n); else steam_send(sid, b.d, b.n, 1);
            return;
        }
        if (type == MSG_HELLO) {
            int ver = rb_u8(&r); char nm[24]; rb_get(&r, nm, 24); nm[23] = 0; int sk0 = rb_u8(&r) % 10, sk1 = rb_u8(&r) % 8, sk2 = rb_u8(&r) % 4;
            if (from < 0 && netPlayerCount() < netCfg.maxPlayers) { for (int i = 1; i < MAXP; i++) if (!NP[i].active) { from = i; break; } }
            if (from < 0 || ver != NET_VER) {
                WBuf b; wb_init(&b, MSG_FULL); wb_u8(&b, ver != NET_VER);
                if (kind == PK_TCP) tcp_send(conn, b.d, b.n); else steam_send(sid, b.d, b.n, 1);
                return;
            }
            NetPlayer *p = &NP[from]; memset(p, 0, sizeof *p);
            p->active = 1; p->kind = kind; p->conn = conn; p->sid = sid; p->lastSeen = netTime; p->hp = 100;
            snprintf(p->name, 24, "%s", nm[0] ? nm : "Gracz");
            if (r.p + 8 <= r.n) { p->uid[0] = (uint32_t)rb_i32(&r); p->uid[1] = (uint32_t)rb_i32(&r); }
            if (p->sid && !p->uid[0] && !p->uid[1]) { p->uid[0] = (uint32_t)(p->sid >> 32); p->uid[1] = (uint32_t)p->sid; }
            float sx0 = dedicated ? S.spawnX : S.px + 1, sy0 = dedicated ? S.spawnY : S.py;
            p->x = p->tx = sx0; p->y = p->ty = sy0; p->skin[0] = sk0; p->skin[1] = sk1; p->skin[2] = sk2; p->level = 1;
            int len; uint8_t *snap = buildWorldSnapshot(&len);
            WBuf b; wb_init(&b, MSG_WELCOME); wb_u8(&b, from); wb_f32(&b, sx0); wb_f32(&b, sy0); wb_i32(&b, len); netSendTo(from, &b, 1);
            for (int o = 0; o < len; o += 60000) {
                int k = len - o < 60000 ? len - o : 60000;
                wb_init(&b, MSG_WORLD); wb_i32(&b, o); wb_put(&b, snap + o, k); netSendTo(from, &b, 1);
            }
            wb_init(&b, MSG_WORLDEND); netSendTo(from, &b, 1);
            free(snap);
            hostSendProfile(from); factionJoin(from);
            netSendPInfo(); netSendCfg(from);
            if (netCfg.motd[0]) { WBuf m; wb_init(&m, MSG_CHAT); wb_u8(&m, 255); wb_put(&m, netCfg.motd, (int)strlen(netCfg.motd) + 1); netSendTo(from, &m, 1); }
            char line[64]; snprintf(line, sizeof line, "%s dołączył do gry!", p->name); chatAdd(line, 0x90ff90);
            WBuf c; wb_init(&c, MSG_CHAT); wb_u8(&c, 255); wb_put(&c, line, (int)strlen(line) + 1); netBroadcast(&c, 1, from);
            sfx_play(SFX_DISCOVER, 0.7f, 1.2f);
            return;
        }
        if (from < 0) return;
        NetPlayer *p = &NP[from]; p->lastSeen = netTime;
        switch (type) {
        case MSG_PSTATE: { rb_u8(&r); rb_u8(&r); p->tx = rb_f32(&r); p->ty = rb_f32(&r); p->face = rb_u8(&r); p->walk = rb_u8(&r); p->held = rb_u8(&r); p->armor = rb_u8(&r); p->hp = rb_u8(&r);
            p->pflags = rb_u8(&r); p->level = rb_u8(&r); p->armorEnch = rb_u8(&r); p->ping = rb_u16(&r);
            if (!isfinite(p->tx) || !isfinite(p->ty) || !inW((int)p->tx, (int)p->ty)) { p->tx = p->x; p->ty = p->y; }
            if (hypotf(p->tx - p->x, p->ty - p->y) > 8) { p->x = p->tx; p->y = p->ty; } break; }
        case MSG_TILES: {
            int cnt = rb_u16(&r);
            WBuf b; wb_init(&b, MSG_TILES); wb_u16(&b, cnt);
            for (int k = 0; k < cnt; k++) {
                int x = rb_u16(&r), y = rb_u16(&r), g = rb_u8(&r), o = rb_u8(&r), h = rb_u16(&r);
                if (!inW(x, y) || g >= G_COUNT || o >= O_COUNT) continue;
                int old = S.obj[y][x];
                if (isStorage(old) && !isStorage(o)) { int c = chestAt(x, y); if (c >= 0) { for (int i = 0; i < 18; i++) if (S.chest[c].s[i].item) netGiveSlot(from, &S.chest[c].s[i], x + 0.5f, y + 0.5f); S.chest[c].used = 0; } }
                if (isStorage(o) && !isStorage(old) && chestAt(x, y) < 0) { int c = chestNew(x, y); if (c >= 0) S.chest[c].looted = 1; }
                S.ground[y][x] = shadowG[y][x] = g; S.obj[y][x] = shadowO[y][x] = o; S.ohp[y][x] = (int16_t)h;
                wb_u16(&b, x); wb_u16(&b, y); wb_u8(&b, g); wb_u8(&b, o); wb_u16(&b, h);
            }
            netBroadcast(&b, 1, from);
            break; }
        case MSG_HIT: {
            int idx = rb_u8(&r); float dmg = rb_f32(&r), kx = rb_f32(&r), ky = rb_f32(&r); int bt = rb_u8(&r), st = rb_u8(&r);
            if (idx < MAXMOB && S.mob[idx].type && MI[S.mob[idx].type].kind != K_ALLY && MI[S.mob[idx].type].kind != K_TRADER && MI[S.mob[idx].type].kind != K_VILLAGER) {
                Mob *hm = &S.mob[idx]; if (bt > hm->burn) hm->burn = bt > 8 ? 8 : bt; if (st > hm->slow) hm->slow = st > 5 ? 5 : st;
                netKiller = from; hurtMob(hm, clampf(dmg, 0, 120), kx, ky); netKiller = 0; }
            break; }
        case MSG_SIGN: netRecvSign(&r, from); break;
        case MSG_ARROW: { float x = rb_f32(&r), y = rb_f32(&r), tx = rb_f32(&r), ty = rb_f32(&r), dmg = rb_f32(&r); int k = rb_u8(&r); shootArrow(x, y, tx, ty, 16, clampf(dmg, 0, 60), 0); arrows[lastArrow].owner = from; arrows[lastArrow].kind = k <= PJ_FIREARROW ? k : 0; break; }
        case MSG_PVPHIT: { int t = rb_u8(&r); float dmg = clampf(rb_f32(&r), 0, 100); if (!S.pvp || t >= MAXP) break;
            netAttacker = from;
            if (t == myId) { if (playerDeadT <= 0) netDamage(myId, dmg * 0.6f, p->x, p->y, 0); }
            else if (NP[t].active) netDamage(t, dmg * 0.6f, p->x, p->y, 0);
            netAttacker = 255; break; }
        case MSG_PVPKILL: { int a = rb_u8(&r);
            if (a == myId) { S.stat[ST_PVPKILLS]++; setMsgC("Pokonałeś gracza w PvP!", 0xffd060); sfx_play(SFX_QUEST, 0.8f, 1.2f); }
            else if (a < MAXP && NP[a].active) { WBuf w; wb_init(&w, MSG_PVPKILL); wb_u8(&w, a); netSendTo(a, &w, 1); }
            break; }
        case MSG_CHESTREQ: { int x = rb_u16(&r), y = rb_u16(&r); int c = chestAt(x, y); if (c < 0 && inW(x, y) && isStorage(S.obj[y][x])) c = chestNew(x, y); if (c < 0) break;
            if (chestLockedByOther(c, from)) { WBuf w; wb_init(&w, MSG_CHESTBUSY); netSendTo(from, &w, 1); break; }
            chestLock[c] = (uint8_t)(from + 1); netSendChest(from, c, MSG_CHESTDATA); break; }
        case MSG_CHESTPUT: { int x = rb_u16(&r), y = rb_u16(&r); int c = chestAt(x, y); if (c < 0) break;
            Slot tmp[18]; for (int i = 0; i < 18; i++) rb_slot(&r, &tmp[i]);
            int close = r.p < r.n ? rb_u8(&r) : 1;
            if (chestLock[c] != from + 1) break;   /* not the one who opened it: an old copy must not overwrite the chest */
            memcpy(S.chest[c].s, tmp, sizeof tmp);
            if (close) chestLock[c] = 0;
            break; }
        case MSG_MOBACT: {
            int act = rb_u8(&r), idx = rb_u8(&r); float x = rb_f32(&r), y = rb_f32(&r);
            Mob *m = idx < MAXMOB ? &S.mob[idx] : 0;
            if (act == MA_TAME && m && m->type == M_WOLF) { if (frand() < 0.4f) { m->type = M_DOG; m->hp = MI[M_DOG].hp; m->atk = 0; burst(m->x, m->y - 0.5f, 0xff6080, 14, 2); } }
            else if (act == MA_SHEAR && m && m->type == M_SHEEP && !m->tame) { m->tame = 1; m->atk = 150; netGive(from, I_WOOL, irand(1, 3), m->x, m->y); }
            else if (act == MA_EGG && m && m->type == M_CHICKEN && m->atk <= 0) { m->atk = 60; netGive(from, I_EGG, 1, m->x, m->y); }
            else if (act == MA_GOLEM) spawnMob(M_GOLEM, x, y);
            else if (act == MA_BOSS && !anyBoss()) { int bt = idx && isBoss(idx) ? idx : M_BOSS; spawnBossT(bt, x, y); sfx_play(SFX_BOSSAPPEAR, 1, 1);
                char line[80]; snprintf(line, sizeof line, "%s przywołał bossa: %s!", p->name, MI[bt].name); broadcastChat(line, 0xff8060); }
            else if (act == MA_MOUNT && m && m->type == M_HORSE) m->type = 0;
            else if (act == MA_HORSE) { Mob *h = spawnMob(M_HORSE, x, y); if (h) h->tame = 1; }
            else if (act == MA_FEED && m && m->type) v9Feed(m, (int)x, from);
            else if (act == MA_SPAWN) v9SpawnEgg(idx, x, y);
            break; }
        case MSG_CHAT: { rb_u8(&r); char t[96]; int k = 0; while (k < 95 && r.p < r.n) { t[k] = (char)rb_u8(&r); if (!t[k]) break; k++; } t[k] = 0;
            char line[128]; snprintf(line, sizeof line, "%s: %s", p->name, t); chatAdd(line, PCOL[from] | 0x404040);
            WBuf b; wb_init(&b, MSG_CHAT); wb_u8(&b, 255); wb_put(&b, line, (int)strlen(line) + 1); netBroadcast(&b, 1, from); break; }
        case MSG_GRAVE: {
            int x = rb_u16(&r), y = rb_u16(&r); Slot items[40];
            for (int i = 0; i < 40; i++) rb_slot(&r, &items[i]);
            int tx = x, ty = y;
            if (!inW(x, y) || (S.obj[y][x] != O_NONE && !isSoftPlant(S.obj[y][x]))) if (!freeTileNear(x, y, &tx, &ty)) break;
            int g = graveNew(tx, ty, p->name); memcpy(S.graves[g].s, items, sizeof items); S.obj[ty][tx] = O_GRAVE; S.ohp[ty][tx] = 0;
            break; }
        case MSG_DROPADD: dropRecvAdd(&r, from); break;
        case MSG_PROFSAVE: hostSaveProfile(from, d + r.p, n - r.p); break;
        case MSG_TEAM: { int t = rb_u8(&r); if (t < 2) factionSetTeam(from, t); break; }
        case MSG_CHESTNAME: netRecvChestName(&r, from); break;
        case MSG_RTT: { float t = rb_f32(&r); WBuf w; wb_init(&w, MSG_RTTR); wb_f32(&w, t); netSendTo(from, &w, 1); break; }
        case MSG_DROPTAKE: dropRecvTake(&r, from); break;
        case MSG_GRAVETAKE: {
            int x = rb_u16(&r), y = rb_u16(&r), g = graveAt(x, y);
            if (g < 0) { if (inW(x, y) && S.obj[y][x] == O_GRAVE) S.obj[y][x] = O_NONE; break; }
            for (int i = 0; i < 40; i++) if (S.graves[g].s[i].item) netGiveSlot(from, &S.graves[g].s[i], x + 0.5f, y + 0.5f);
            S.graves[g].used = 0; S.obj[y][x] = O_NONE;
            break; }
        case MSG_PINFO: { p->skin[0] = rb_u8(&r) % 10; p->skin[1] = rb_u8(&r) % 8; p->skin[2] = rb_u8(&r) % 4; netSendPInfo(); break; }
        case MSG_BYE: { char line[64]; snprintf(line, sizeof line, "%s opuścił grę.", p->name); chatAdd(line, 0xffa060); p->active = 0; netSendPInfo(); break; }
        }
        return;
    }
    /* ---------- client ---------- */
    netLastHost = netTime;
    switch (type) {
    case MSG_FULL: snprintf(netError, sizeof netError, rb_u8(&r) ? "Inna wersja gry niż u gospodarza." : "Serwer jest pełny."); netStop(0); mode = MODE_TITLE; break;
    case MSG_WELCOME: {
        myId = rb_u8(&r); float x = rb_f32(&r), y = rb_f32(&r); netWorldLen = rb_i32(&r);
        if (netWorldLen <= 0 || netWorldLen > 128 * 1024 * 1024) { netStop(0); break; }
        free(netWorldBuf); netWorldBuf = malloc(netWorldLen); netWorldGot = 0;
        S.px = x; S.py = y; break; }
    case MSG_WORLD: { int o = rb_i32(&r), k = n - r.p; if (netWorldBuf && o >= 0 && o + k <= netWorldLen) { memcpy(netWorldBuf + o, d + r.p, k); netWorldGot += k; } break; }
    case MSG_REGPART: { int o = rb_i32(&r), tot = rb_i32(&r), k = n - r.p;
        if (tot <= 0 || tot > 16 * 1024 * 1024) break;
        if (o == 0 || !regRxBuf || regRxLen != tot) { free(regRxBuf); regRxBuf = malloc(tot); regRxLen = tot; regRxGot = 0; }
        if (regRxBuf && o >= 0 && o + k <= regRxLen) { memcpy(regRxBuf + o, d + r.p, k); regRxGot += k; }
        break; }
    case MSG_REGEND: if (regRxBuf && regRxGot >= regRxLen) applyRegionPacket(regRxBuf, regRxLen); free(regRxBuf); regRxBuf = 0; regRxLen = regRxGot = 0; break;
    case MSG_WORLDEND: {
        float px0 = S.px, py0 = S.py;
        Slot inv[36]; memcpy(inv, S.inv, sizeof inv);
        memset(&S, 0, sizeof S); S.rng = (uint32_t)rand() | 1;
        if (!netWorldBuf || !applyWorldSnapshot(netWorldBuf, netWorldLen)) { snprintf(netError, sizeof netError, "Błąd pobierania świata."); netStop(1); mode = MODE_TITLE; break; }
        free(netWorldBuf); netWorldBuf = 0;
        S.px = px0; S.py = py0; S.hp = 100; S.hunger = 100; S.thirst = 100; S.temp = 80; S.magic = MAGIC;
        S.level = 1;   /* the player's data for this world comes from the host (MSG_PROFILE) */
        profileReady = 0;
        netConnecting = 0; netWorldReady = 1; mode = MODE_PLAY; held.item = 0;
        chatAdd("Połączono! T - czat", 0x90ff90);
        break; }
    case MSG_PINFO: for (int i = 0; i < MAXP; i++) { int a = rb_u8(&r); char nm[24]; rb_get(&r, nm, 24); nm[23] = 0; int s0 = rb_u8(&r) % 10, s1 = rb_u8(&r) % 8, s2 = rb_u8(&r) % 4; if (i == myId) continue; NP[i].active = a; snprintf(NP[i].name, 24, "%s", nm); NP[i].skin[0] = s0; NP[i].skin[1] = s1; NP[i].skin[2] = s2; } break;
    case MSG_PSTATE: {
        int cnt = rb_u8(&r);
        for (int k = 0; k < cnt; k++) {
            int id = rb_u8(&r); float x = rb_f32(&r), y = rb_f32(&r); int face = rb_u8(&r), walk = rb_u8(&r), held_ = rb_u8(&r), arm = rb_u8(&r), hp = rb_u8(&r), pf = rb_u8(&r), lv = rb_u8(&r), pg = rb_u16(&r);
            if (id >= MAXP || id == myId) continue;
            NP[id].ping = pg;
            NetPlayer *p = &NP[id]; p->active = 1; p->tx = x; p->ty = y; p->face = face; p->walk = walk; p->held = held_; p->armor = arm; p->hp = hp; p->pflags = pf; p->level = lv;
            if (hypotf(p->tx - p->x, p->ty - p->y) > 8) { p->x = x; p->y = y; }
        }
        break; }
    case MSG_MOBS: {
        static uint8_t seen[MAXMOB];
        int chunk = rb_u8(&r), last = rb_u8(&r); float t = rb_f32(&r); int day = rb_i32(&r), wx = rb_u8(&r);
        if (fabsf(t - S.time) > 0.002f && fabsf(t - S.time) < 0.9f) S.time = t; else if (fabsf(t - S.time) >= 0.9f) S.time = t;
        S.day = day; S.rain = wx & 1; S.storm = (wx >> 1) & 1; if (wx & 4) { lightningT = 0.35f; thunderDelay = 0.6f; } S.pvp = (wx >> 3) & 1; S.raidOn = (wx >> 4) & 1; S.creative = (wx >> 5) & 1; S.fog = (wx >> 6) & 1; S.wind = (wx >> 7) & 1; S.windDir = (S.day & 1) ? 1 : -1;
        { int bw = rb_u8(&r); S.braidOn = bw != 0; S.braidWave = bw; }
        if (chunk == 0) memset(seen, 0, sizeof seen);
        int cnt = rb_u8(&r);
        for (int k = 0; k < cnt; k++) {
            int idx = rb_u8(&r), type = rb_u8(&r); float x = rb_u16(&r) / 16.f, y = rb_u16(&r) / 16.f; int hp = rb_u16(&r), fl = rb_u8(&r), seed = rb_u8(&r), atk = rb_u16(&r), el = rb_u8(&r), p1 = rb_u8(&r);
            if (idx >= MAXMOB || type >= M_COUNT) continue;
            Mob *m = &S.mob[idx]; seen[idx] = 1;
            if (m->type != type) { memset(m, 0, sizeof *m); m->type = type; m->x = x; m->y = y; }
            m->hx = x; m->hy = y;
            if (hypotf(x - m->x, y - m->y) > 6) { m->x = x; m->y = y; }
            if (hp < m->hp && m->hp > 0) m->hurt = 0.2f;
            m->hp = hp; m->face = fl & 1; m->tame = (fl >> 1) & 1; if (fl & 4) m->hurt = 0.15f; m->seed = seed; m->atk = isBoss(type) ? atk / 100.f : atk;
            m->burn = fl & 8 ? 0.5f : 0; m->slow = fl & 16 ? 0.5f : 0; m->flags = (fl & 32 ? MF_RAID : 0) | (fl & 64 ? MF_BABY : 0) | (fl & 128 ? MF_PET : 0);
            m->pad2 = (uint8_t)el; if (!(m->flags & MF_PET)) m->pad1 = (uint8_t)p1;
            if (isBoss(type) && hp > bossMaxSeen) bossMaxSeen = hp;
        }
        if (last) for (int i = 0; i < MAXMOB; i++) if (!seen[i] && S.mob[i].type) {
            if (S.mob[i].type && hypotf(S.mob[i].x - S.px, S.mob[i].y - S.py) < 20) burst(S.mob[i].x, S.mob[i].y - 0.3f, MI[S.mob[i].type].undead ? 0x3f6b3a : 0xc02020, 8, 3);
            S.mob[i].type = 0;
        }
        break; }
    case MSG_FX: {
        S.tornX = rb_f32(&r); S.tornY = rb_f32(&r); S.tornT = rb_f32(&r);
        float mx = rb_f32(&r), my = rb_f32(&r), mt = rb_f32(&r);
        if (mt > 0 && meteorFxT <= 0) meteorFxT = mt;
        meteorX = mx; meteorY = my; meteorT = mt;
        break; }
    case MSG_TILES: {
        int cnt = rb_u16(&r);
        for (int k = 0; k < cnt; k++) {
            int x = rb_u16(&r), y = rb_u16(&r), g = rb_u8(&r), o = rb_u8(&r), h = rb_u16(&r);
            if (!inW(x, y) || g >= G_COUNT || o >= O_COUNT) continue;
            if (isStorage(o) && chestAt(x, y) < 0) { int c = chestNew(x, y); if (c >= 0) S.chest[c].looted = 1; }
            if (!isStorage(o) && isStorage(S.obj[y][x])) { int c = chestAt(x, y); if (c >= 0) { S.chest[c].used = 0; if (c == openChest) { openChest = -1; if (mode == MODE_INV) mode = MODE_PLAY; setMsgC("Skrzynia została zniszczona.", 0xffb060); } } }
            if (S.obj[y][x] != o && o == O_NONE && hypotf(x - S.px, y - S.py) < 16) burst(x + 0.5f, y + 0.5f, 0x8a7a5a, 6, 2);
            S.ground[y][x] = shadowG[y][x] = g; S.obj[y][x] = shadowO[y][x] = o; S.ohp[y][x] = (int16_t)h;
        }
        break; }
    case MSG_DMG: { float a = rb_f32(&r), fx = rb_f32(&r), fy = rb_f32(&r); int eff = rb_u8(&r), att = rb_u8(&r); if (!isfinite(a) || a < 0 || a > 2000 || !isfinite(fx) || !isfinite(fy)) break; netAttacker = att < MAXP ? att : 255; netDamage(myId, a, fx, fy, eff); netAttacker = 255; break; }
    case MSG_GIVE: { Slot s; memset(&s, 0, sizeof s); s.item = rb_u8(&r); s.cnt = rb_u8(&r); float x = rb_f32(&r), y = rb_f32(&r); s.dur = rb_u16(&r); s.ench = rb_u8(&r); s.lvl = rb_u8(&r);
        if (s.cnt > IT[s.item].stack) s.cnt = (uint8_t)IT[s.item].stack;
        if (s.item > 0 && s.item < I_COUNT && s.cnt) { if (!s.dur && !s.ench && !s.lvl) giveItem(s.item, s.cnt, x, y); else giveSlotLocal(&s, x, y); } break; }
    case MSG_SIGN: netRecvSign(&r, 0); break;
    case MSG_CFG: { rb_get(&r, netCfg.name, 32); netCfg.name[31] = 0; rb_get(&r, netCfg.motd, 64); netCfg.motd[63] = 0; int f = rb_u8(&r);
        netCfg.pvp = f & 1; netCfg.mapMarkers = (f >> 1) & 1; netCfg.farPlayers = (f >> 2) & 1; netCfg.keepInv = (f >> 3) & 1; netCfg.mobs = (f >> 4) & 1; netCfg.factions = (f >> 5) & 1;
        netCfg.maxPlayers = rb_u8(&r); netHostDedicated = rb_u8(&r); break; }
    case MSG_XP: { int xp = rb_u16(&r), fl = rb_u8(&r); if (xp > 3000) xp = 3000; applyRemoteXP(xp, fl, S.px, S.py); break; }
    case MSG_PROJ: { float x = rb_f32(&r), y = rb_f32(&r), vx = rb_f32(&r), vy = rb_f32(&r); int k = rb_u8(&r); float t = rb_f32(&r);
        for (int a = 0; a < 96; a++) if (arrows[a].t <= 0) { arrows[a] = (Arrow){x, y, vx, vy, t, 0, 1, 255, k}; break; } break; }
    case MSG_FACTION: factionRecv(&r); break;
    case MSG_PVPKILL: { S.stat[ST_PVPKILLS]++; setMsgC("Pokonałeś gracza w PvP!", 0xffd060); sfx_play(SFX_QUEST, 0.8f, 1.2f); break; }
    case MSG_DROPS: dropRecvList(&r); break;
    case MSG_PROFILE: {
        int has = rb_u8(&r); static MPProfile pr;
        int got = has && profUnpack(d + r.p, n - r.p, &pr);
        if (got && !profEmpty(&pr)) { profileToS(&pr); chatAdd("Wczytano twoje rzeczy z tego świata.", 0x90e0ff); }
        else if (profLocalRestore()) chatAdd("Odzyskano twoje rzeczy z kopii zapisanej na twoim komputerze.", 0x90ff90);
        else if (got) { profileToS(&pr); chatAdd("Wczytano twoje rzeczy z tego świata.", 0x90e0ff); }
        else if (profStaryRestore()) chatAdd("Odzyskano twoje rzeczy sprzed aktualizacji 6.1.", 0x90ff90);
        else if (loadProfile()) {   /* first time after the update: bring the old shared profile here once, then retire it */
            char old[96]; snprintf(old, sizeof old, DIR_SET "/minesurvival_mp_gracz_stary.dat"); remove(old); rename(MPFILE, old);
            chatAdd("Przeniesiono twoje stare rzeczy z multiplayera do tego świata.", 0x90e0ff);
        } else chatAdd("Nowy gracz w tym świecie - powodzenia!", 0x90e0ff);
        S.hp = S.hp > 0 ? S.hp : maxHp(); if (S.hunger <= 0) S.hunger = 100; if (S.thirst <= 0) S.thirst = 100;
        profileReady = 1; saveProfile();
        break; }
    case MSG_CHESTNAME: netRecvChestName(&r, 0); break;
    case MSG_RTTR: { float t = rb_f32(&r); int ms = (int)((netTime - t) * 1000); if (ms >= 0 && ms < 60000) myPing = myPing ? (myPing * 2 + ms) / 3 : ms; break; }
    case MSG_CHESTBUSY: chestWaitX = chestWaitY = -1; setMsgC("Ktoś inny przegląda teraz tę skrzynię.", 0xffb060); break;
    case MSG_CHESTDATA: {
        int x = rb_u16(&r), y = rb_u16(&r); int c = chestAt(x, y); if (c < 0) c = chestNew(x, y); if (c < 0) break;
        for (int i = 0; i < 18; i++) rb_slot(&r, &S.chest[c].s[i]);
        if (x == chestWaitX && y == chestWaitY) { openChest = c; openInventory(1); chestWaitX = chestWaitY = -1; memcpy(chestSent, S.chest[c].s, sizeof chestSent); }
        break; }
    case MSG_CHAT: { rb_u8(&r); char t[128]; int k = 0; while (k < 127 && r.p < r.n) { t[k] = (char)rb_u8(&r); if (!t[k]) break; k++; } t[k] = 0; chatAdd(t, 0xe0e0ff); break; }
    case MSG_SLEEP: break;
    case MSG_BYE: snprintf(netError, sizeof netError, "Gospodarz zakończył grę."); netStop(0); mode = MODE_TITLE; break;
    }
}

static uint8_t netRx[1 << 20 | 1024];
static void netPoll(void) {
    steam_tick();
    if (netMode == NM_NONE) return;
    int conn, n, guard = 0;
    while ((n = tcp_poll(&conn, netRx, sizeof netRx)) != 0 && guard++ < 400) {
        if (n == -2) continue;   /* new connection: wait for HELLO */
        if (n == -1) {
            if (netMode == NM_HOST) { int pid = netPidForTcp(conn); if (pid > 0) { char b[64]; snprintf(b, sizeof b, "%s rozłączył się.", NP[pid].name); chatAdd(b, 0xffa060); NP[pid].active = 0; netSendPInfo(); } }
            else if (conn == netHostConn) { snprintf(netError, sizeof netError, "Utracono połączenie z gospodarzem."); netStop(0); mode = MODE_TITLE; return; }
            continue;
        }
        netHandle(netMode == NM_HOST ? netPidForTcp(conn) : 0, PK_TCP, conn, 0, netRx, n);
        if (netMode == NM_NONE) return;
    }
    uint64_t sid; guard = 0;
    while ((n = steam_poll(&sid, netRx, sizeof netRx)) > 0 && guard++ < 400) {
        if (netMode == NM_CLIENT && sid != netHostSid) continue;
        netHandle(netMode == NM_HOST ? netPidForSteam(sid) : 0, PK_STEAM, -1, sid, netRx, n);
        if (netMode == NM_NONE) return;
    }
}

static void netTick(float dt) {
    netTime += dt;
    netPoll();
    for (int i = 0; i < 8; i++) if (chat[i].t > 0) chat[i].t -= dt;
    if (netMode == NM_NONE) return;
    if (netMode == NM_CLIENT && netTime - netLastHost > 15) { snprintf(netError, sizeof netError, "Brak odpowiedzi od gospodarza."); netStop(0); mode = MODE_TITLE; return; }
    if (netMode == NM_HOST) for (int i = 1; i < MAXP; i++) if (NP[i].active && netTime - NP[i].lastSeen > 20) { char b[64]; snprintf(b, sizeof b, "%s - przekroczono czas.", NP[i].name); chatAdd(b, 0xffa060); NP[i].active = 0; netSendPInfo(); }
    if (netMode == NM_CLIENT && (rttT -= dt) <= 0) { rttT = 2; WBuf w; wb_init(&w, MSG_RTT); wb_f32(&w, (float)netTime); netSendTo(0, &w, 1); }
    /* smooth remote players and (client) mobs */
    float k = 1 - powf(0.0005f, dt);
    for (int i = 0; i < MAXP; i++) if (NP[i].active && i != myId) { NP[i].x += (NP[i].tx - NP[i].x) * k * 0.9f; NP[i].y += (NP[i].ty - NP[i].y) * k * 0.9f; }
    if (netMode == NM_CLIENT && netWorldReady) for (int i = 0; i < MAXMOB; i++) if (S.mob[i].type) {
        Mob *m = &S.mob[i]; float ox = m->x, oy = m->y;
        m->x += (m->hx - m->x) * k * 0.8f; m->y += (m->hy - m->y) * k * 0.8f;
        m->anim += (fabsf(m->x - ox) + fabsf(m->y - oy)) * 3;
        if (m->hurt > 0) m->hurt -= dt;
        if (m->x != ox && MI[m->type].side) m->face = m->x < ox;
    }
    if (netMode == NM_CLIENT && !netWorldReady) return;
    netSendT -= dt; netMobT -= dt; netTileT -= dt;
    if (netSendT <= 0) { netSendT = 0.05f; netSendPState(); }
    if (netMode == NM_HOST && netMobT <= 0) { netMobT = 0.08f; int any = 0; for (int i = 1; i < MAXP; i++) any |= NP[i].active; if (any) netSendMobs(); }
    if (netTileT <= 0) { netTileT = 0.1f; netSendTiles(); }
    if (netMode == NM_CLIENT) { static float pt; if (!profileReady) pt = 0; pt += dt; if (pt > 30) { pt = 0; saveProfile(); } }
}

/* draw other players */
static void drawRemotePlayer(int id, int icx, int icy) {
    NetPlayer *p = &NP[id];
    if (p->hp <= 0) return;
    int frame = p->walk == 2;
    int id2 = p->face == 0 ? (frame ? SPR_P_DOWN2 : SPR_P_DOWN) : p->face == 1 ? (frame ? SPR_P_UP2 : SPR_P_UP) : (frame ? SPR_P_SIDE2 : SPR_P_SIDE);
    int sx = (int)(p->x * TS) - icx - 8, sy = (int)(p->y * TS) - icy - 13;
    if (sx < -20 || sy < -30 || sx > SW + 20 || sy > SH + 20) return;
    ellipseA(sx + 8, sy + 13, 5, 2, 0, 90);
    if (p->pflags & 4) sy += 3;
    else if (p->pflags & 2) { drawMount(sx + 8, sy + 16, 1, p->face, 0, frame); sy -= 7; }
    else if (p->pflags & 1) { drawMount(sx + 8, sy + 15, 0, p->face, 0, 0); sy += 2; }
    drawChar(id2, sx, sy, 1, p->face == 2, p->skin[0], p->skin[1], p->skin[2], 0, 0);
    if (p->armor) { uint32_t ac = itemHead(p->armor); for (int j = 6; j <= 10; j++) for (int i = 4; i <= 11; i++) { int X = sx + i, Y = sy + j; if ((unsigned)X < SW && (unsigned)Y < SH) FB[Y * SW + X] = mixc(FB[Y * SW + X], ac, 90); } }
    if (p->held && p->held < I_COUNT) {
        const ItemInfo *I = &IT[p->held]; const uint8_t *d = SPRDATA + SPROFF[I->spr]; int w = SPRW[I->spr], h = SPRH[I->spr];
        int hx = p->face == 2 ? sx - 4 : sx + 10, hy = sy + 3;
        for (int j = 0; j < h; j += 2) for (int k = 0; k < w; k += 2) { uint8_t v = d[j * w + k]; if (!v) continue; uint32_t c = v == SPAL_H ? itemHead(p->held) : v == SPAL_J ? itemHeadD(p->held) : SPAL[v]; px(hx + (p->face == 2 ? 7 - k / 2 : k / 2), hy + j / 2, c); }
    }
}
static void drawRemoteTags(void) {
    if (netMode == NM_NONE) return;
    int icx = (int)floorf(camx), icy = (int)floorf(camy);
    for (int id = 0; id < MAXP; id++) if (id != myId && NP[id].active) {
        NetPlayer *p = &NP[id];
        if (p->hp <= 0) continue;
        int sx = (int)(p->x * TS) - icx - 8, sy = (int)(p->y * TS) - icy - 13;
        if (sx < -40 || sy < -30 || sx > SW + 40 || sy > SH + 20) {
            if (!netCfg.farPlayers) continue;
            /* off-screen arrow pointing to the friend */
            float dx = p->x * TS - icx - SW / 2, dy = p->y * TS - icy - SH / 2, l = hypotf(dx, dy) + 0.001f;
            int ax = SW / 2 + (int)(dx / l * (SH / 2 - 30)), ay = SH / 2 + (int)(dy / l * (SH / 2 - 30));
            rect(ax - 3, ay - 3, 7, 7, 0x101010); rect(ax - 2, ay - 2, 5, 5, SHIRTC[p->skin[0] % 10]);
            char b[48]; if (layerOf(p->y) != layerOf(S.py)) snprintf(b, sizeof b, "%s (%s)", p->name, layerOf(p->y) ? "w jaskini" : "na powierzchni"); else snprintf(b, sizeof b, "%s %dm", p->name, (int)(l / TS));
            textC(b, ax, ay + 6, 1, mixc(SHIRTC[p->skin[0] % 10], 0xffffff, 100));
            continue;
        }
        if (layerOf(p->y) != layerOf(S.py)) continue;
        char tag[40]; snprintf(tag, sizeof tag, "%s [%d]", p->name, p->level < 1 ? 1 : p->level);
        int w = textLen(tag); if (p->pflags & 2) sy -= 7;
        rectA(sx + 8 - w / 2 - 2, sy - 12, w + 4, 11, 0, 150);
        textS(tag, sx + 8 - w / 2, sy - 11, 1, mixc(SHIRTC[p->skin[0] % 10], 0xffffff, 110));
        if (p->hp < 100) { rect(sx + 2, sy - 2, 12, 2, 0x400000); rect(sx + 2, sy - 2, p->hp * 12 / 100, 2, 0x50e050); }
    }
}

static void netSendPInfoSkin(void) {
    if (netMode == NM_HOST) { netSendPInfo(); return; }
    if (netMode != NM_CLIENT) return;
    WBuf b; wb_init(&b, MSG_PINFO); wb_u8(&b, skinShirt); wb_u8(&b, skinHair); wb_u8(&b, skinSkin); wb_i32(&b, (int)myUid[0]); wb_i32(&b, (int)myUid[1]); netSendTo(0, &b, 1);
}
