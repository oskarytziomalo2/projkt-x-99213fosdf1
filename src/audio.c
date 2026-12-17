/* Audio engine: streamed OGG music with crossfades, ambience loops, positional sound effects.
   Platform independent; the platform calls audio_render() from its audio thread. */
#include "assets_audio.h"
#include "assets_audio2.h"
#define AR 44100

volatile int musicMood = 0;          /* 0 menu, 1 day, 2 night, 3 boss */
volatile int musicVol = 6, sfxVol = 8; /* 0..10 */
volatile float ambTarget[10];        /* day, night, rain, swamp, jungle, desert, cave, snow, sea, fire */
volatile int musicBiome = 0;         /* 0 temperate, 1 desert, 2 jungle, 3 cave, 4 snow, 5 sea */

enum { SFX_CHOP, SFX_MINE, SFX_BREAKWOOD, SFX_BREAKSTONE, SFX_BREAKPLANT, SFX_STEP_GRASS, SFX_STEP_SAND, SFX_STEP_SNOW,
       SFX_STEP_STONE, SFX_STEP_WOOD, SFX_PICKUP, SFX_CRAFT, SFX_HIT, SFX_SWING, SFX_HURT, SFX_GROAN, SFX_RATTLE, SFX_HISS,
       SFX_ROAR, SFX_GROWL, SFX_EAT, SFX_DRINK, SFX_SPLASH, SFX_PLOP, SFX_PLACE_WOOD, SFX_PLACE_STONE, SFX_CLICK, SFX_BAG,
       SFX_BOW, SFX_ARROWHIT, SFX_QUEST, SFX_TAME, SFX_DEATH, SFX_BOSSAPPEAR,
       SFX_SLIME, SFX_FROG, SFX_THUNDER, SFX_POTION, SFX_COIN, SFX_SHEARS, SFX_DISCOVER, SFX_TRADER, SFX_BIGSPLASH,
       SFX_CAST_FIRE, SFX_CAST_ICE, SFX_ZAP, SFX_HEAL, SFX_MANA, SFX_HORN, SFX_BELL, SFX_ELITE, SFX_COUNT };
static const char *SFXFILES[SFX_COUNT] = {
    "chop0,chop1,chop2", "mine0,mine1,mine2", "breakwood", "breakstone", "breakplant", "step_grass0,step_grass1",
    "step_sand0,step_sand1", "step_snow0,step_snow1", "step_stone0,step_stone1", "step_wood0,step_wood1", "pickup", "craft",
    "hit0,hit1", "swing", "hurt0,hurt1", "groan0,groan1,groan2", "rattle", "hiss", "roar", "growl", "eat", "drink", "splash",
    "plop", "place_wood", "place_stone", "click", "bag", "bow", "arrowhit", "quest", "tame", "death", "bossappear",
    "slime0,slime1", "frog0,frog1", "thunder0,thunder1", "potion", "coin", "shears", "discover", "trader", "bigsplash",
    "cast_fire", "cast_ice", "zap", "heal", "mana", "horn", "bell", "elite"};

typedef struct { int16_t *pcm; int len; } Sample;
static Sample SMP[96]; static int nSmp;
static int grpIdx[SFX_COUNT][4], grpN[SFX_COUNT];
static int audioReady = 0;

static const AudioAsset *findAsset(const char *name) {
    for (int i = 0; i < N_AUDIO_ASSETS; i++) if (!strcmp(AUDIO_ASSETS[i].name, name)) return &AUDIO_ASSETS[i];
    for (int i = 0; i < N_AUDIO_ASSETS2; i++) if (!strcmp(AUDIO_ASSETS2[i].name, name)) return &AUDIO_ASSETS2[i];
    return 0;
}

/* ---------------- streaming decoder ---------------- */
typedef struct { stb_vorbis *v; int ch; int loop; } Stream;
static int streamOpen(Stream *s, const char *name, int loop) {
    const AudioAsset *a = findAsset(name); int err = 0;
    if (s->v) { stb_vorbis_close(s->v); s->v = 0; }
    if (!a) return 0;
    s->v = stb_vorbis_open_memory(a->data, a->len, &err, NULL);
    if (!s->v) return 0;
    s->ch = stb_vorbis_get_info(s->v).channels; s->loop = loop;
    return 1;
}
/* reads n stereo frames as float; returns frames read before end (if not looping) */
static int streamRead(Stream *s, float *out, int n) {
    short tmp[2048 * 2]; int got = 0;
    while (got < n && s->v) {
        int want = n - got; if (want > 2048) want = 2048;
        int r = stb_vorbis_get_samples_short_interleaved(s->v, 2, tmp, want * 2);
        if (r <= 0) { if (s->loop) { stb_vorbis_seek_start(s->v); continue; } break; }
        for (int i = 0; i < r * 2; i++) out[got * 2 + i] = tmp[i] / 32768.f;
        got += r;
    }
    for (int i = got * 2; i < n * 2; i++) out[i] = 0;
    return got;
}

/* ---------------- music director ---------------- */
enum { TR_MENU, TR_DAY1, TR_DAY2, TR_NIGHT, TR_BOSS, TR_DESERT, TR_JUNGLE, TR_CAVE, TR_SNOW, TR_SEA };
static const char *TRNAME[10] = {"m_menu", "m_day1", "m_day2", "m_night", "m_boss", "m_desert", "m_jungle", "m_cave", "m_snow", "m_sea"};
typedef struct { Stream st; int track, active; float gain, target, fadeRate; int loopsLeft; } MPlayer;
static MPlayer MP[2];
static int curMood = -1, nextDay = 0;
static double gapLeft = 0;  /* seconds of silence before next track */
static uint32_t arng = 0x2468ace1;
static float arnd(void) { arng ^= arng << 13; arng ^= arng >> 17; arng ^= arng << 5; return (arng & 0xffffff) / (float)0x1000000; }

static void mpStart(int track, float fadeIn) {
    MPlayer *p = !MP[0].active ? &MP[0] : !MP[1].active ? &MP[1] : (MP[0].target < MP[1].target ? &MP[0] : &MP[1]);
    if (!streamOpen(&p->st, TRNAME[track], 0)) return;
    p->track = track; p->active = 1; p->gain = fadeIn > 0 ? 0 : 1; p->target = 1; p->fadeRate = fadeIn > 0 ? 1.f / fadeIn : 1000;
    p->loopsLeft = track == TR_MENU || track == TR_BOSS ? 1000000 : (track >= TR_DESERT ? 3 : 2);
}
static void mpFadeAll(float sec) { for (int i = 0; i < 2; i++) if (MP[i].active) { MP[i].target = 0; MP[i].fadeRate = 1.f / sec; } }
static int moodTrack(int mood) {
    if (mood == 0) return TR_MENU; if (mood == 3) return TR_BOSS;
    if (musicBiome == 3) return TR_CAVE;
    if (mood == 2) return TR_NIGHT;
    if (musicBiome == 4) return TR_SNOW;
    if (musicBiome == 5) return TR_SEA;
    if (musicBiome == 1) return TR_DESERT;
    if (musicBiome == 2) return TR_JUNGLE;
    int t = nextDay ? TR_DAY2 : TR_DAY1; nextDay = !nextDay; return t;
}
static void directorTick(int frames) {
    int mood = musicMood;
    static int curCave = -1; int cave = musicBiome == 3;
    if (curMood > 0 && curMood != 3 && cave != curCave && curCave >= 0) curMood = -2;   /* entering / leaving caves switches music */
    curCave = cave;
    { static int curB = -1; if (curMood == 1 && curB >= 0 && musicBiome != curB) curMood = -2; curB = musicBiome; }   /* 6.4: the music follows the biome */
    if (mood != curMood) {
        int wasMenu = curMood == 0; curMood = mood;
        mpFadeAll(mood == 3 ? 0.8f : 2.5f);
        gapLeft = (mood == 1 && !wasMenu) ? 4 + arnd() * 6 : 0.6;  /* dawn: short breath, then day music */
        if (mood == 2) gapLeft = 3;
    }
    int playing = (MP[0].active && MP[0].target > 0) || (MP[1].active && MP[1].target > 0);
    if (!playing) {
        gapLeft -= frames / (double)AR;
        if (gapLeft <= 0) { mpStart(moodTrack(curMood), curMood == 3 ? 0.3f : 2.0f); gapLeft = 0; }
    }
}

/* ---------------- ambience ---------------- */
static Stream AMB[10]; static float ambGain[10];
static const char *AMBNAME[10] = {"amb_day", "amb_night", "amb_rain", "amb_swamp", "amb_jungle", "amb_desert", "amb_cave", "amb_snow", "amb_sea", "amb_fire"};

/* ---------------- sound effects ---------------- */
typedef struct { int smp; double pos, step; float vl, vr; int on; } SVoice;
static SVoice SV[32];
typedef struct { int group; float vol, pitch, pan; } SfxEv;
static SfxEv sfxq[128]; static volatile int sfxHead = 0, sfxTail = 0;
static float lastPlayT[SFX_COUNT]; static double audioTime = 0;
void sfx_play_pan(int group, float vol, float pitch, float pan) {
    if (!audioReady || sfxVol <= 0 || vol <= 0.01f || group < 0 || group >= SFX_COUNT) return;
    int h = sfxHead, n = (h + 1) & 127;
    if (n == sfxTail) return;
    sfxq[h].group = group; sfxq[h].vol = vol; sfxq[h].pitch = pitch; sfxq[h].pan = pan;
    sfxHead = n;
}
void sfx_play(int group, float vol, float pitch) { sfx_play_pan(group, vol, pitch, 0); }

static int decodeAll(const char *name, Sample *s) {
    const AudioAsset *a = findAsset(name); if (!a) return 0;
    int ch = 0, rate = 0; short *out = 0;
    int n = stb_vorbis_decode_memory(a->data, a->len, &ch, &rate, &out);
    if (n <= 0 || !out) return 0;
    s->pcm = malloc(sizeof(int16_t) * n); s->len = n;
    for (int i = 0; i < n; i++) s->pcm[i] = ch == 2 ? (int16_t)((out[i * 2] + out[i * 2 + 1]) / 2) : out[i * ch];
    free(out); return 1;
}
void audio_init(void) {
    if (audioReady) return;
    for (int g = 0; g < SFX_COUNT; g++) {
        char buf[128]; snprintf(buf, sizeof buf, "%s", SFXFILES[g]);
        for (char *tok = strtok(buf, ","); tok && grpN[g] < 4; tok = strtok(0, ",")) {
            if (nSmp < 96 && decodeAll(tok, &SMP[nSmp])) grpIdx[g][grpN[g]++] = nSmp++;
        }
    }
    for (int i = 0; i < 10; i++) streamOpen(&AMB[i], AMBNAME[i], 1);
    audioReady = 1;
}

static void sfxDrain(void) {
    while (sfxTail != sfxHead) {
        SfxEv e = sfxq[sfxTail]; sfxTail = (sfxTail + 1) & 127;
        if (!grpN[e.group]) continue;
        /* avoid machine-gun repeats of the same sound within 30 ms */
        if (audioTime - lastPlayT[e.group] < 0.03) continue;
        lastPlayT[e.group] = (float)audioTime;
        int smp = grpIdx[e.group][(int)(arnd() * grpN[e.group]) % grpN[e.group]];
        int best = -1; double bp = -1;
        for (int i = 0; i < 32; i++) { if (!SV[i].on) { best = i; break; } double p = SV[i].pos / SMP[SV[i].smp].len; if (p > bp) { bp = p; best = i; } }
        float pan = e.pan < -1 ? -1 : e.pan > 1 ? 1 : e.pan;
        float pitch = e.pitch * (0.97f + arnd() * 0.06f);
        SV[best] = (SVoice){smp, 0, pitch, e.vol * sqrtf(0.5f * (1 - pan)) * 1.41f, e.vol * sqrtf(0.5f * (1 + pan)) * 1.41f, 1};
    }
}

static float mbuf[2048 * 2], abuf[2048 * 2];
void audio_render(int16_t *out, int n) {
    if (!audioReady) { memset(out, 0, n * 4); return; }
    while (n > 0) {
        int m = n > 2048 ? 2048 : n;
        float mix[2048 * 2]; memset(mix, 0, sizeof(float) * m * 2);
        directorTick(m);
        float mv = musicVol / 10.f * 1.05f, sv = sfxVol / 10.f;
        /* music */
        for (int k = 0; k < 2; k++) {
            MPlayer *p = &MP[k]; if (!p->active) continue;
            int got = streamRead(&p->st, mbuf, m);
            if (got < m) {
                if (--p->loopsLeft > 0) { stb_vorbis_seek_start(p->st.v); streamRead(&p->st, mbuf + got * 2, m - got); }
                else { p->active = 0; gapLeft = curMood == 1 ? 25 + arnd() * 35 : curMood == 2 ? 15 + arnd() * 15 : 1; }
            }
            for (int i = 0; i < m; i++) {
                if (p->gain < p->target) { p->gain += p->fadeRate / AR; if (p->gain > p->target) p->gain = p->target; }
                else if (p->gain > p->target) { p->gain -= p->fadeRate / AR; if (p->gain < p->target) p->gain = p->target; }
                float g = p->gain * p->gain * mv;
                mix[i * 2] += mbuf[i * 2] * g; mix[i * 2 + 1] += mbuf[i * 2 + 1] * g;
            }
            if (p->target == 0 && p->gain <= 0) p->active = 0;
        }
        /* ambience */
        for (int k = 0; k < 10; k++) {
            float tg = ambTarget[k]; if (tg < 0) tg = 0; if (tg > 1) tg = 1;
            if (ambGain[k] < 0.001f && tg < 0.001f) continue;
            streamRead(&AMB[k], abuf, m);
            for (int i = 0; i < m; i++) {
                ambGain[k] += (tg - ambGain[k]) * (1.f / (AR * 1.5f));
                float g = ambGain[k] * sv * 0.9f;
                mix[i * 2] += abuf[i * 2] * g; mix[i * 2 + 1] += abuf[i * 2 + 1] * g;
            }
        }
        /* effects */
        sfxDrain();
        for (int v = 0; v < 32; v++) {
            SVoice *s = &SV[v]; if (!s->on) continue;
            const Sample *sm = &SMP[s->smp];
            float vl = s->vl * sv, vr = s->vr * sv;
            for (int i = 0; i < m; i++) {
                int p = (int)s->pos; if (p + 1 >= sm->len) { s->on = 0; break; }
                float fr = (float)(s->pos - p), x = (sm->pcm[p] * (1 - fr) + sm->pcm[p + 1] * fr) / 32768.f;
                mix[i * 2] += x * vl; mix[i * 2 + 1] += x * vr;
                s->pos += s->step;
            }
        }
        for (int i = 0; i < m * 2; i++) {
            float y = mix[i];
            if (y > 0.8f) y = 0.8f + (y - 0.8f) / (1 + (y - 0.8f) * 5); else if (y < -0.8f) y = -0.8f + (y + 0.8f) / (1 - (y + 0.8f) * 5);
            if (y > 1) y = 1; if (y < -1) y = -1;
            out[i] = (int16_t)(y * 32000);
        }
        audioTime += m / (double)AR;
        out += m * 2; n -= m;
    }
}
