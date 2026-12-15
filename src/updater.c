/* ================= Saves in %APPDATA%\Deepwild + automatic updates =================
   - All save / settings files live in %APPDATA%\Deepwild, so replacing or deleting the game folder never touches them.
     On the first start the old files from the game folder are copied there (the originals are kept as a backup).
   - The updater reads <UPDATE_BASE>/version.txt. If it is newer than GAME_VERSION the title screen offers an update:
     Deepwild.exe (and DeepwildServer.exe, if it sits next to the game) are downloaded and swapped, then the game restarts. */
#include <wininet.h>
#include <shlobj.h>
#include <shellapi.h>
#ifndef UPDATE_BASE
#define UPDATE_BASE "https://raw.githubusercontent.com/oskarytziomalo2/projkt-x-99213fosdf1/main/update"
#endif
static char exeDir[MAX_PATH], exePath[MAX_PATH], updBase[256], saveDirPath[MAX_PATH * 2];

static void copyIfMissing(const char *dstDir, const char *name) {
    char src[MAX_PATH * 2], dst[MAX_PATH * 2];
    snprintf(src, sizeof src, "%s\\%s", exeDir, name); snprintf(dst, sizeof dst, "%s\\%s", dstDir, name);
    if (GetFileAttributesA(dst) == INVALID_FILE_ATTRIBUTES) CopyFileA(src, dst, TRUE);
}
static void setupSaveDir(void) {
    char ad[MAX_PATH], dir[MAX_PATH * 2];
    if (SHGetFolderPathA(NULL, CSIDL_APPDATA, NULL, 0, ad) != S_OK) return;   /* fall back to the game folder */
    snprintf(dir, sizeof dir, "%s\\Deepwild", ad); CreateDirectoryA(dir, NULL);
    if (GetFileAttributesA(dir) == INVALID_FILE_ATTRIBUTES) return;
    static const char *PAT[] = {"minesurvival_*.dat", "minesurvival_*.txt", "serwer_*.txt", "discord_id*"};
    char sw[MAX_PATH * 2]; snprintf(sw, sizeof sw, "%s\\Swiaty", dir);
    int migrated = GetFileAttributesA(sw) != INVALID_FILE_ATTRIBUTES;   /* 5.7.2+: already organised into folders */
    for (int p = 0; p < 4 && !migrated; p++) {
        char q[MAX_PATH * 2]; snprintf(q, sizeof q, "%s\\%s", exeDir, PAT[p]);
        WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA(q, &fd);
        if (h == INVALID_HANDLE_VALUE) continue;
        do { if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) copyIfMissing(dir, fd.cFileName); } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    { char s[MAX_PATH * 2], d[MAX_PATH * 2]; snprintf(s, sizeof s, "%s\\steam_appid.txt", exeDir); snprintf(d, sizeof d, "%s\\steam_appid.txt", dir); CopyFileA(s, d, FALSE); }
    SetCurrentDirectoryA(dir);
    snprintf(saveDirPath, sizeof saveDirPath, "%s", dir);
    /* a shortcut next to the game: "Zapisy gry.url" opens the save folder */
    { char sc[MAX_PATH * 2]; snprintf(sc, sizeof sc, "%s\\Zapisy gry.url", exeDir); FILE *f = fopen(sc, "w");
      if (f) { char u[MAX_PATH * 2]; snprintf(u, sizeof u, "%s", dir); for (char *c = u; *c; c++) if (*c == '\\') *c = '/'; fprintf(f, "[InternetShortcut]\nURL=file:///%s\nIconFile=%s\nIconIndex=0\n", u, exePath); fclose(f); } }
}
static void openSaveFolder(void) { if (saveDirPath[0]) ShellExecuteA(NULL, "open", saveDirPath, NULL, NULL, SW_SHOWNORMAL); }
static int verNum(const char *v) { int a = 0, b = 0, c = 0; sscanf(v, "%d.%d.%d", &a, &b, &c); return a * 10000 + b * 100 + c; }

/* download a URL into memory (or a file when out != NULL); progress goes to updProg */
static int httpGet(const char *url, char *mem, int memMax, const char *out, int *got) {
    *got = 0;
    HINTERNET net = InternetOpenA("Deepwild-Updater", INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0); if (!net) return 0;
    DWORD to = 15000; InternetSetOptionA(net, INTERNET_OPTION_CONNECT_TIMEOUT, &to, sizeof to); InternetSetOptionA(net, INTERNET_OPTION_RECEIVE_TIMEOUT, &to, sizeof to);
    HINTERNET u = InternetOpenUrlA(net, url, NULL, 0, INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_SECURE | INTERNET_FLAG_NO_UI, 0);
    if (!u) { InternetCloseHandle(net); return 0; }
    DWORD code = 0, cl = sizeof code; HttpQueryInfoA(u, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER, &code, &cl, NULL);
    DWORD total = 0; cl = sizeof total; HttpQueryInfoA(u, HTTP_QUERY_CONTENT_LENGTH | HTTP_QUERY_FLAG_NUMBER, &total, &cl, NULL);
    int ok = code == 200; FILE *f = 0;
    if (ok && out) { f = fopen(out, "wb"); if (!f) ok = 0; }
    char buf[16384]; DWORD r;
    while (ok && InternetReadFile(u, buf, sizeof buf, &r) && r) {
        if (f) { if (fwrite(buf, 1, r, f) != r) ok = 0; }
        else { if (*got + (int)r > memMax - 1) { ok = 0; break; } memcpy(mem + *got, buf, r); }
        *got += r; if (total) updProg = clampf(*got / (float)total, 0, 1);
    }
    if (mem && !out) mem[*got] = 0;
    if (f) fclose(f);
    if (ok && total && *got != (int)total) ok = 0;
    InternetCloseHandle(u); InternetCloseHandle(net);
    return ok;
}
static int isExe(const char *path) { FILE *f = fopen(path, "rb"); if (!f) return 0; char m[2] = {0}; fread(m, 1, 2, f); fseek(f, 0, SEEK_END); long sz = ftell(f); fclose(f); return m[0] == 'M' && m[1] == 'Z' && sz > 500000; }
static int swapExe(const char *name, int required) {
    char url[512], newp[MAX_PATH * 2], cur[MAX_PATH * 2], old[MAX_PATH * 2]; int got;
    snprintf(cur, sizeof cur, "%s\\%s", exeDir, name);
    if (!required && GetFileAttributesA(cur) == INVALID_FILE_ATTRIBUTES) return 1;   /* server not installed: skip */
    snprintf(url, sizeof url, "%s/%s", updBase, name);
    snprintf(newp, sizeof newp, "%s\\%s.new", exeDir, name); snprintf(old, sizeof old, "%s\\%s.old", exeDir, name);
    if (!httpGet(url, NULL, 0, newp, &got) || !isExe(newp)) { DeleteFileA(newp); return 0; }
    DeleteFileA(old);
    if (!MoveFileA(cur, old) && GetFileAttributesA(cur) != INVALID_FILE_ATTRIBUTES) { DeleteFileA(newp); return 0; }   /* a running exe can be renamed */
    if (!MoveFileA(newp, cur)) { MoveFileA(old, cur); return 0; }
    return 1;
}
static DWORD WINAPI updCheckThread(LPVOID a) {
    (void)a; char buf[256]; int got; char url[512]; snprintf(url, sizeof url, "%s/version.txt", updBase);
    if (!httpGet(url, buf, sizeof buf, NULL, &got)) { updState = 0; return 0; }
    char v[32] = ""; sscanf(buf, " %31s", v);
    if (v[0] && verNum(v) > verNum(GAME_VERSION)) { snprintf(updVer, sizeof updVer, "%s", v); updState = 1; } else updState = 0;
    return 0;
}
static DWORD WINAPI updRunThread(LPVOID a) {
    (void)a; updProg = 0;
    if (!swapExe("Deepwild.exe", 1)) { updState = 4; return 0; }
    updProg = 0; swapExe("DeepwildServer.exe", 0);
    updState = 3; return 0;
}
static void platformUpdateGo(void) { if (updState == 1 || updState == 4) { updState = 2; CreateThread(NULL, 0, updRunThread, NULL, 0, NULL); } }
static void updaterStart(void) {
    char p[MAX_PATH]; DWORD n = GetModuleFileNameA(NULL, p, MAX_PATH);
    if (n > 0 && n < MAX_PATH) { snprintf(exePath, sizeof exePath, "%s", p); char *s = strrchr(p, '\\'); if (s) *s = 0; snprintf(exeDir, sizeof exeDir, "%s", p); }
    { char o[MAX_PATH * 2]; snprintf(o, sizeof o, "%s\\Deepwild.exe.old", exeDir); DeleteFileA(o); snprintf(o, sizeof o, "%s\\DeepwildServer.exe.old", exeDir); DeleteFileA(o); }
    snprintf(updBase, sizeof updBase, "%s", UPDATE_BASE);
    { char f[MAX_PATH * 2]; snprintf(f, sizeof f, "%s\\aktualizacje_url.txt", exeDir); FILE *fp = fopen(f, "r"); if (fp) { char b[256] = ""; if (fgets(b, sizeof b, fp)) { b[strcspn(b, "\r\n ")] = 0; if (!strncmp(b, "https://", 8)) snprintf(updBase, sizeof updBase, "%s", b); } fclose(fp); } }
    size_t L = strlen(updBase); while (L && updBase[L - 1] == '/') updBase[--L] = 0;
    setupSaveDir();
    platformOpenSaves = openSaveFolder;
    platformUpdate = platformUpdateGo;
    if (updBase[0]) CreateThread(NULL, 0, updCheckThread, NULL, 0, NULL);
}
static void updaterRestart(void) {   /* start the new exe and quit */
    STARTUPINFOA si = {0}; PROCESS_INFORMATION pi; si.cb = sizeof si;
    char cmd[MAX_PATH * 2 + 4]; snprintf(cmd, sizeof cmd, "\"%s\\Deepwild.exe\"", exeDir);
    if (CreateProcessA(NULL, cmd, NULL, NULL, FALSE, 0, NULL, exeDir, &si, &pi)) { CloseHandle(pi.hProcess); CloseHandle(pi.hThread); }
}
