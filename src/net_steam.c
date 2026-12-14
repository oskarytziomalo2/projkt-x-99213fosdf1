/* Steam integration through the flat C API of steam_api64.dll, loaded at runtime.
   Uses AppID 480 (Spacewar, Valve's public test app) via steam_appid.txt next to the exe. */
static void net_on_lobby_created(uint64_t lobby);
static void net_on_lobby_entered(uint64_t lobby, uint64_t owner);
static void net_on_join_requested(uint64_t lobby);
static void net_on_member_left(uint64_t who);

static int steamOk = 0;
static char steamStatus[128] = "Steam: nie zainicjowano";
static char steamMyName[64] = "Gracz";
static uint64_t steamMe = 0, steamLobby = 0;
static int steamLobbyCount = 0, steamBusy = 0;
static uint64_t steamLobbies[32]; static char steamLobbyNames[32][48]; static int steamLobbyMembers[32];

#ifdef _WIN32
typedef int HSteamPipe_; typedef uint64_t SteamAPICall_;
typedef struct { int32_t user; int callback; uint8_t *param; int cubParam; } CallbackMsg;
typedef struct { int32_t result; uint64_t lobby; } LobbyCreated;            /* 513 */
typedef struct { uint64_t lobby; uint32_t perms; uint8_t locked; uint32_t response; } LobbyEnter; /* 504 */
typedef struct { uint64_t lobby; uint64_t friendId; } GameLobbyJoinRequested;   /* 333 */
typedef struct { uint32_t count; } LobbyMatchList;                             /* 510 */
typedef struct { uint64_t lobby, changed, making; uint32_t state; } LobbyChatUpdate; /* 506 */
typedef struct { uint64_t remote; } P2PSessionRequest;                         /* 1202 */
typedef struct { uint64_t call; int callback; uint32_t cub; } APICallCompleted; /* 703 */

static HMODULE sdll;
static int (*pInitFlat)(char *);
static void (*pShutdown)(void);
static HSteamPipe_ (*pGetPipe)(void);
static void (*pMDInit)(void), (*pMDRunFrame)(HSteamPipe_), (*pMDFree)(HSteamPipe_);
static uint8_t (*pMDNext)(HSteamPipe_, CallbackMsg *);
static uint8_t (*pMDResult)(HSteamPipe_, SteamAPICall_, void *, int, int, uint8_t *);
static void *(*pUser)(void), *(*pFriends)(void), *(*pMM)(void), *(*pNet)(void);
static uint64_t (*pGetSteamID)(void *);
static const char *(*pPersonaName)(void *);
static const char *(*pFriendName)(void *, uint64_t);
static void (*pInviteDlg)(void *, uint64_t);
static SteamAPICall_ (*pCreateLobby)(void *, int, int);
static SteamAPICall_ (*pJoinLobby)(void *, uint64_t);
static void (*pLeaveLobby)(void *, uint64_t);
static int (*pNumMembers)(void *, uint64_t);
static uint64_t (*pMemberByIndex)(void *, uint64_t, int);
static uint8_t (*pSetLobbyData)(void *, uint64_t, const char *, const char *);
static const char *(*pGetLobbyData)(void *, uint64_t, const char *);
static uint64_t (*pLobbyOwner)(void *, uint64_t);
static SteamAPICall_ (*pReqLobbyList)(void *);
static void (*pAddStrFilter)(void *, const char *, const char *, int);
static void (*pAddDistFilter)(void *, int);
static uint64_t (*pLobbyByIndex)(void *, int);
static uint8_t (*pSendP2P)(void *, uint64_t, const void *, uint32_t, int, int);
static uint8_t (*pP2PAvail)(void *, uint32_t *, int);
static uint8_t (*pReadP2P)(void *, void *, uint32_t, uint32_t *, uint64_t *, int);
static uint8_t (*pAcceptP2P)(void *, uint64_t);
static HSteamPipe_ steamPipe;
typedef struct { uint64_t gameID; uint32_t ip; uint16_t gport, qport; uint64_t lobby; } FriendGameInfo;
static int (*pFriendCount)(void *, int);
static uint64_t (*pFriendByIndex)(void *, int, int);
static uint8_t (*pFriendGame)(void *, uint64_t, FriendGameInfo *);
static int (*pFriendState)(void *, uint64_t);
static void *sUser, *sFriends, *sMM, *sNet;

#define LOADF(var, name) do { *(FARPROC *)&var = GetProcAddress(sdll, name); if (!var) { snprintf(steamStatus, sizeof steamStatus, "Steam: brak funkcji %s", name); return 0; } } while (0)

static int steam_init(void) {
    if (steamOk) return 1;
    sdll = LoadLibraryA("steam_api64.dll");
    if (!sdll) { snprintf(steamStatus, sizeof steamStatus, "Steam: brak pliku steam_api64.dll obok gry"); return 0; }
    /* make sure steam_appid.txt exists (AppID 480 = Spacewar test app) */
    FILE *f = fopen("steam_appid.txt", "r"); if (f) fclose(f); else { f = fopen("steam_appid.txt", "w"); if (f) { fputs("480", f); fclose(f); } }
    LOADF(pInitFlat, "SteamAPI_InitFlat"); LOADF(pShutdown, "SteamAPI_Shutdown"); LOADF(pGetPipe, "SteamAPI_GetHSteamPipe");
    LOADF(pMDInit, "SteamAPI_ManualDispatch_Init"); LOADF(pMDRunFrame, "SteamAPI_ManualDispatch_RunFrame");
    LOADF(pMDNext, "SteamAPI_ManualDispatch_GetNextCallback"); LOADF(pMDFree, "SteamAPI_ManualDispatch_FreeLastCallback");
    LOADF(pMDResult, "SteamAPI_ManualDispatch_GetAPICallResult");
    LOADF(pUser, "SteamAPI_SteamUser_v023"); LOADF(pFriends, "SteamAPI_SteamFriends_v018"); LOADF(pMM, "SteamAPI_SteamMatchmaking_v009"); LOADF(pNet, "SteamAPI_SteamNetworking_v006");
    LOADF(pGetSteamID, "SteamAPI_ISteamUser_GetSteamID"); LOADF(pPersonaName, "SteamAPI_ISteamFriends_GetPersonaName");
    LOADF(pFriendName, "SteamAPI_ISteamFriends_GetFriendPersonaName"); LOADF(pInviteDlg, "SteamAPI_ISteamFriends_ActivateGameOverlayInviteDialog");
    LOADF(pCreateLobby, "SteamAPI_ISteamMatchmaking_CreateLobby"); LOADF(pJoinLobby, "SteamAPI_ISteamMatchmaking_JoinLobby");
    LOADF(pLeaveLobby, "SteamAPI_ISteamMatchmaking_LeaveLobby"); LOADF(pNumMembers, "SteamAPI_ISteamMatchmaking_GetNumLobbyMembers");
    LOADF(pMemberByIndex, "SteamAPI_ISteamMatchmaking_GetLobbyMemberByIndex"); LOADF(pSetLobbyData, "SteamAPI_ISteamMatchmaking_SetLobbyData");
    LOADF(pGetLobbyData, "SteamAPI_ISteamMatchmaking_GetLobbyData"); LOADF(pLobbyOwner, "SteamAPI_ISteamMatchmaking_GetLobbyOwner");
    LOADF(pReqLobbyList, "SteamAPI_ISteamMatchmaking_RequestLobbyList"); LOADF(pAddStrFilter, "SteamAPI_ISteamMatchmaking_AddRequestLobbyListStringFilter");
    LOADF(pAddDistFilter, "SteamAPI_ISteamMatchmaking_AddRequestLobbyListDistanceFilter"); LOADF(pLobbyByIndex, "SteamAPI_ISteamMatchmaking_GetLobbyByIndex");
    LOADF(pSendP2P, "SteamAPI_ISteamNetworking_SendP2PPacket"); LOADF(pP2PAvail, "SteamAPI_ISteamNetworking_IsP2PPacketAvailable");
    LOADF(pReadP2P, "SteamAPI_ISteamNetworking_ReadP2PPacket"); LOADF(pAcceptP2P, "SteamAPI_ISteamNetworking_AcceptP2PSessionWithUser");
    /* non-Steam shortcuts set their own ids; force the Spacewar test app (480) */
    SetEnvironmentVariableA("SteamAppId", "480"); SetEnvironmentVariableA("SteamGameId", "480");
    static char err[1024]; err[0] = 0;
    int r = pInitFlat(err);
    if (r != 0) {
        snprintf(steamStatus, sizeof steamStatus, r == 2 ? "Steam: uruchom Steam i zaloguj się" : "Steam: błąd inicjalizacji (%d) %.60s", r, err);
        return 0;
    }
    pMDInit(); steamPipe = pGetPipe();
    sUser = pUser(); sFriends = pFriends(); sMM = pMM(); sNet = pNet();
    if (!sUser || !sFriends || !sMM || !sNet) { snprintf(steamStatus, sizeof steamStatus, "Steam: brak interfejsów"); return 0; }
    steamMe = pGetSteamID(sUser);
    *(FARPROC *)&pFriendCount = GetProcAddress(sdll, "SteamAPI_ISteamFriends_GetFriendCount");
    *(FARPROC *)&pFriendByIndex = GetProcAddress(sdll, "SteamAPI_ISteamFriends_GetFriendByIndex");
    *(FARPROC *)&pFriendGame = GetProcAddress(sdll, "SteamAPI_ISteamFriends_GetFriendGamePlayed");
    *(FARPROC *)&pFriendState = GetProcAddress(sdll, "SteamAPI_ISteamFriends_GetFriendPersonaState");
    const char *nm = pPersonaName(sFriends); if (nm && nm[0]) snprintf(steamMyName, sizeof steamMyName, "%s", nm);
    snprintf(steamStatus, sizeof steamStatus, "Steam: połączono jako %s", steamMyName);
    steamOk = 1; return 1;
}
static void steamDispatch(int id, void *p) {
    switch (id) {
    case 513: { LobbyCreated *c = p; steamBusy = 0;
        if (c->result == 1) { steamLobby = c->lobby; net_on_lobby_created(c->lobby); }
        else snprintf(steamStatus, sizeof steamStatus, "Steam: nie udało się utworzyć lobby (%d)", c->result); break; }
    case 504: { LobbyEnter *c = p; steamBusy = 0;
        if (c->response == 1) { steamLobby = c->lobby; net_on_lobby_entered(c->lobby, pLobbyOwner(sMM, c->lobby)); }
        else snprintf(steamStatus, sizeof steamStatus, "Steam: nie można dołączyć do lobby (%u)", c->response); break; }
    case 333: { GameLobbyJoinRequested *c = p; net_on_join_requested(c->lobby); break; }
    case 510: { LobbyMatchList *c = p; steamBusy = 0; steamLobbyCount = 0;
        for (uint32_t i = 0; i < c->count && steamLobbyCount < 32; i++) {
            uint64_t l = pLobbyByIndex(sMM, (int)i); const char *nm = pGetLobbyData(sMM, l, "name");
            steamLobbies[steamLobbyCount] = l; snprintf(steamLobbyNames[steamLobbyCount], 48, "%s", nm && nm[0] ? nm : "Świat");
            steamLobbyMembers[steamLobbyCount] = pNumMembers(sMM, l); steamLobbyCount++;
        }
        break; }
    case 506: { LobbyChatUpdate *c = p; if (c->state & (0x2 | 0x4 | 0x8 | 0x10)) net_on_member_left(c->changed); break; }
    case 1202: { P2PSessionRequest *c = p; pAcceptP2P(sNet, c->remote); break; }
    }
}
static void steam_tick(void) {
    if (!steamOk) return;
    pMDRunFrame(steamPipe);
    CallbackMsg m;
    while (pMDNext(steamPipe, &m)) {
        if (m.callback == 703) {
            APICallCompleted *cc = (APICallCompleted *)m.param;
            void *tmp = malloc(cc->cub + 16); uint8_t failed = 0;
            if (tmp && pMDResult(steamPipe, cc->call, tmp, (int)cc->cub, cc->callback, &failed) && !failed) steamDispatch(cc->callback, tmp);
            else if (cc->callback == 513 || cc->callback == 504 || cc->callback == 510) { steamBusy = 0; snprintf(steamStatus, sizeof steamStatus, "Steam: błąd połączenia z usługą"); }
            free(tmp);
        } else steamDispatch(m.callback, m.param);
        pMDFree(steamPipe);
    }
}
static void steam_create_lobby(void) { if (!steamOk) return; steamBusy = 1; pCreateLobby(sMM, 2 /* public */, MAXP); }
static void steam_join_lobby(uint64_t l) { if (!steamOk) return; steamBusy = 1; pJoinLobby(sMM, l); }
static void steam_leave(void) { if (steamOk && steamLobby) pLeaveLobby(sMM, steamLobby); steamLobby = 0; }
static void steam_invite(void) { if (steamOk && steamLobby) pInviteDlg(sFriends, steamLobby); }
static void steam_set_lobby_data(const char *k, const char *v) { if (steamOk && steamLobby) pSetLobbyData(sMM, steamLobby, k, v); }
static void steam_request_lobbies(void) {
    if (!steamOk) return;
    steamBusy = 1; steamLobbyCount = 0;
    pAddStrFilter(sMM, "game", "MineSurvivalPC", 0); pAddDistFilter(sMM, 3 /* worldwide */);
    pReqLobbyList(sMM);
}
static const char *steam_friend_name(uint64_t id) { return steamOk ? pFriendName(sFriends, id) : "?"; }
static void steam_list_friends(void) {
    steamFriendCount = 0;
    if (!steamOk || !pFriendCount || !pFriendByIndex || !pFriendState) return;
    int n = pFriendCount(sFriends, 4 /* immediate */);
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < n && steamFriendCount < 64; i++) {
        uint64_t id = pFriendByIndex(sFriends, i, 4);
        int st = pFriendState(sFriends, id); if (st == 0) continue;
        FriendGameInfo g; memset(&g, 0, sizeof g);
        int playing = pFriendGame && pFriendGame(sFriends, id, &g) && (g.gameID & 0xffffff) == 480;
        if (playing != (pass == 0)) continue;
        int k = steamFriendCount++;
        steamFriendId[k] = id; steamFriendLobby[k] = playing ? g.lobby : 0; steamFriendState[k] = playing ? 2 : 1;
        const char *nm = pFriendName(sFriends, id); snprintf(steamFriendName[k], 32, "%s", nm ? nm : "?");
    }
}
static int steam_send(uint64_t to, const void *d, int n, int reliable) {
    if (!steamOk) return 0;
    if (!reliable && n > 1100) reliable = 1;
    return pSendP2P(sNet, to, d, (uint32_t)n, reliable ? 2 : 1, 0);
}
static int steam_poll(uint64_t *from, uint8_t *buf, int max) {
    if (!steamOk) return 0;
    uint32_t sz = 0;
    if (!pP2PAvail(sNet, &sz, 0)) return 0;
    if ((int)sz > max) { uint8_t tmp[16]; uint32_t got; uint64_t id; pReadP2P(sNet, tmp, sizeof tmp, &got, &id, 0); return 0; }
    uint32_t got = 0; uint64_t id = 0;
    if (!pReadP2P(sNet, buf, (uint32_t)max, &got, &id, 0)) return 0;
    *from = id; return (int)got;
}
static void steam_shutdown(void) { if (steamOk) { steam_leave(); pShutdown(); steamOk = 0; } }
#else
/* non-Windows build (tests): Steam is unavailable */
static int steam_init(void) { snprintf(steamStatus, sizeof steamStatus, "Steam: niedostępny na tej platformie"); return 0; }
static void steam_tick(void) {}
static void steam_create_lobby(void) {}
static void steam_join_lobby(uint64_t l) { (void)l; }
static void steam_leave(void) {}
static void steam_invite(void) {}
static void steam_set_lobby_data(const char *k, const char *v) { (void)k; (void)v; }
static void steam_request_lobbies(void) {}
static const char *steam_friend_name(uint64_t id) { (void)id; return "?"; }
static void steam_list_friends(void) { steamFriendCount = 0; }
static int steam_send(uint64_t to, const void *d, int n, int reliable) { (void)to; (void)d; (void)n; (void)reliable; return 0; }
static int steam_poll(uint64_t *from, uint8_t *buf, int max) { (void)from; (void)buf; (void)max; return 0; }
static void steam_shutdown(void) {}
#endif
