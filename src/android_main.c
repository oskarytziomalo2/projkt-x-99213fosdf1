/* Deepwild for Android: NativeActivity + software framebuffer blitted to the window, AAudio sound, touch input. */
#include <android_native_app_glue.h>
#include <android/log.h>
#include <android/native_window.h>
#include <aaudio/AAudio.h>
#include <jni.h>
#include <unistd.h>
#include <time.h>
#include <pthread.h>
#include "game.c"

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "Deepwild", __VA_ARGS__)

static uint32_t fb[SW * SH];
static Input in;
static struct android_app *APP;
static int winW, winH, bufW, bufH, offX, offY, scale, haveWindow, focused = 1;
static int ptrId[8], ptrX[8], ptrY[8], ptrN;
static AAudioStream *astream;
static int kbShown = 0;

/* ---------------- audio ---------------- */
static aaudio_data_callback_result_t audioCb(AAudioStream *s, void *ud, void *data, int32_t n) {
    (void)s; (void)ud; audio_render((int16_t *)data, n); return AAUDIO_CALLBACK_RESULT_CONTINUE;
}
static void audioStart(void) {
    AAudioStreamBuilder *b; if (AAudio_createStreamBuilder(&b) != AAUDIO_OK) return;
    AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_I16); AAudioStreamBuilder_setChannelCount(b, 2); AAudioStreamBuilder_setSampleRate(b, AR);
    AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY); AAudioStreamBuilder_setDataCallback(b, audioCb, NULL);
    if (AAudioStreamBuilder_openStream(b, &astream) == AAUDIO_OK) AAudioStream_requestStart(astream); else astream = NULL;
    AAudioStreamBuilder_delete(b);
}
static void audioStop(void) { if (astream) { AAudioStream_requestStop(astream); AAudioStream_close(astream); astream = NULL; } }

/* ---------------- soft keyboard via JNI ---------------- */
static void showKeyboard(int show) {
    JavaVM *vm = APP->activity->vm; JNIEnv *env; (*vm)->AttachCurrentThread(vm, &env, NULL);
    jobject act = APP->activity->clazz; jclass ac = (*env)->GetObjectClass(env, act);
    jclass ctx = (*env)->FindClass(env, "android/content/Context");
    jfieldID fid = (*env)->GetStaticFieldID(env, ctx, "INPUT_METHOD_SERVICE", "Ljava/lang/String;");
    jobject svcName = (*env)->GetStaticObjectField(env, ctx, fid);
    jobject imm = (*env)->CallObjectMethod(env, act, (*env)->GetMethodID(env, ac, "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;"), svcName);
    jclass immc = (*env)->GetObjectClass(env, imm);
    jobject win = (*env)->CallObjectMethod(env, act, (*env)->GetMethodID(env, ac, "getWindow", "()Landroid/view/Window;"));
    jclass wc = (*env)->GetObjectClass(env, win);
    jobject view = (*env)->CallObjectMethod(env, win, (*env)->GetMethodID(env, wc, "getDecorView", "()Landroid/view/View;"));
    if (show) (*env)->CallBooleanMethod(env, imm, (*env)->GetMethodID(env, immc, "showSoftInput", "(Landroid/view/View;I)Z"), view, 0);
    else {
        jclass vc = (*env)->GetObjectClass(env, view);
        jobject tok = (*env)->CallObjectMethod(env, view, (*env)->GetMethodID(env, vc, "getWindowToken", "()Landroid/os/IBinder;"));
        (*env)->CallBooleanMethod(env, imm, (*env)->GetMethodID(env, immc, "hideSoftInputFromWindow", "(Landroid/os/IBinder;I)Z"), tok, 0);
    }
    if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    (*vm)->DetachCurrentThread(vm);
}
/* the typed character of a key event (handles Polish letters too) */
static int unicodeOf(AInputEvent *e) {
    JavaVM *vm = APP->activity->vm; JNIEnv *env; (*vm)->AttachCurrentThread(vm, &env, NULL);
    jclass kc = (*env)->FindClass(env, "android/view/KeyEvent");
    jobject ke = (*env)->NewObject(env, kc, (*env)->GetMethodID(env, kc, "<init>", "(II)V"), AKeyEvent_getAction(e), AKeyEvent_getKeyCode(e));
    int u = (*env)->CallIntMethod(env, ke, (*env)->GetMethodID(env, kc, "getUnicodeChar", "(I)I"), AKeyEvent_getMetaState(e));
    if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); u = 0; }
    (*vm)->DetachCurrentThread(vm);
    return u;
}
static void typeChar(int u) {
    char b[4]; int n = 0;
    if (u < 0x80) b[n++] = (char)u;
    else if (u < 0x800) { b[n++] = (char)(0xC0 | (u >> 6)); b[n++] = (char)(0x80 | (u & 63)); }
    else { b[n++] = (char)(0xE0 | (u >> 12)); b[n++] = (char)(0x80 | ((u >> 6) & 63)); b[n++] = (char)(0x80 | (u & 63)); }
    for (int k = 0; k < n && in.ntext < 63; k++) in.text[in.ntext++] = b[k];
}
/* immersive full screen (hides the navigation bar) */
static void immersive(void) {
    JavaVM *vm = APP->activity->vm; JNIEnv *env; (*vm)->AttachCurrentThread(vm, &env, NULL);
    jobject act = APP->activity->clazz; jclass ac = (*env)->GetObjectClass(env, act);
    jobject win = (*env)->CallObjectMethod(env, act, (*env)->GetMethodID(env, ac, "getWindow", "()Landroid/view/Window;"));
    jobject view = (*env)->CallObjectMethod(env, win, (*env)->GetMethodID(env, (*env)->GetObjectClass(env, win), "getDecorView", "()Landroid/view/View;"));
    (*env)->CallVoidMethod(env, view, (*env)->GetMethodID(env, (*env)->GetObjectClass(env, view), "setSystemUiVisibility", "(I)V"), 0x1000 | 0x4 | 0x2 | 0x200 | 0x400 | 0x100);
    if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    (*vm)->DetachCurrentThread(vm);
}

/* ---------------- window + drawing ---------------- */
static void setupWindow(void) {
    ANativeWindow *w = APP->window; if (!w) return;
    winW = ANativeWindow_getWidth(w); winH = ANativeWindow_getHeight(w);
    /* keep the buffer small (the compositor scales it), with the screen's aspect so nothing is stretched */
    scale = winH / SH; if (scale < 1) scale = 1; if (scale > 3) scale = 3;
    bufH = SH * scale; bufW = (int)((long long)bufH * winW / winH); if (bufW < SW * scale) { bufW = SW * scale; bufH = (int)((long long)bufW * winH / winW); }
    ANativeWindow_setBuffersGeometry(w, bufW, bufH, WINDOW_FORMAT_RGBX_8888);
    offX = (bufW - SW * scale) / 2; offY = (bufH - SH * scale) / 2;
    haveWindow = 1;
}
static void present(void) {
    ANativeWindow *w = APP->window; if (!w || !haveWindow) return;
    ANativeWindow_Buffer b; if (ANativeWindow_lock(w, &b, NULL) != 0) return;
    if (b.width != bufW || b.height != bufH) { ANativeWindow_unlockAndPost(w); return; }
    uint32_t *dst = (uint32_t *)b.bits;
    for (int y = 0; y < b.height; y++) memset(dst + (size_t)y * b.stride, 0, (size_t)b.width * 4);
    for (int y = 0; y < SH; y++) {
        uint32_t *row = dst + (size_t)(offY + y * scale) * b.stride + offX; const uint32_t *src = fb + y * SW;
        for (int x = 0; x < SW; x++) {
            uint32_t c = src[x], p = 0xff000000u | ((c & 0xff) << 16) | (c & 0xff00) | ((c >> 16) & 0xff);   /* RGB -> RGBX */
            for (int k = 0; k < scale; k++) row[x * scale + k] = p;
        }
        for (int k = 1; k < scale; k++) memcpy(row + (size_t)k * b.stride, row, (size_t)SW * scale * 4);
    }
    ANativeWindow_unlockAndPost(w);
}
static void toGame(float sx, float sy, int *gx, int *gy) {
    float bx = sx * bufW / (float)winW, by = sy * bufH / (float)winH;
    *gx = (int)((bx - offX) / scale); *gy = (int)((by - offY) / scale);
    if (*gx < 0) *gx = 0; if (*gx >= SW) *gx = SW - 1; if (*gy < 0) *gy = 0; if (*gy >= SH) *gy = SH - 1;
}

/* ---------------- input ---------------- */
static int32_t onInput(struct android_app *app, AInputEvent *e) {
    (void)app;
    if (AInputEvent_getType(e) == AINPUT_EVENT_TYPE_MOTION) {
        int act = AMotionEvent_getAction(e), a = act & AMOTION_EVENT_ACTION_MASK, idx = (act & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
        int n = (int)AMotionEvent_getPointerCount(e);
        ptrN = 0;
        for (int i = 0; i < n && ptrN < 8; i++) {
            if ((a == AMOTION_EVENT_ACTION_POINTER_UP && i == idx) || a == AMOTION_EVENT_ACTION_UP || a == AMOTION_EVENT_ACTION_CANCEL) continue;
            ptrId[ptrN] = AMotionEvent_getPointerId(e, i);
            toGame(AMotionEvent_getX(e, i), AMotionEvent_getY(e, i), &ptrX[ptrN], &ptrY[ptrN]); ptrN++;
        }
        return 1;
    }
    if (AInputEvent_getType(e) == AINPUT_EVENT_TYPE_KEY) {
        int kc = AKeyEvent_getKeyCode(e), down = AKeyEvent_getAction(e) == AKEY_EVENT_ACTION_DOWN;
        if (kc == AKEYCODE_BACK) { if (down) in.pressed[K_ESC] = 1; return 1; }
        if (kc == AKEYCODE_VOLUME_UP || kc == AKEYCODE_VOLUME_DOWN) return 0;
        if (!down) return 1;
        if (kc == AKEYCODE_DEL) { in.pressed[8] = 1; return 1; }
        if (kc == AKEYCODE_ENTER) { in.pressed[K_ENTER] = 1; return 1; }
        int u = unicodeOf(e); if (u >= 32) typeChar(u);
        return 1;
    }
    return 0;
}
static int playingMode(void) { return mode == MODE_PLAY || mode == MODE_INV || mode == MODE_PAUSE || mode == MODE_MAP || mode == MODE_ACH; }
static void onCmd(struct android_app *app, int32_t cmd) {
    (void)app;
    switch (cmd) {
    case APP_CMD_INIT_WINDOW: setupWindow(); immersive(); break;
    case APP_CMD_WINDOW_RESIZED: case APP_CMD_CONFIG_CHANGED: if (APP->window) setupWindow(); break;
    case APP_CMD_TERM_WINDOW: haveWindow = 0; break;
    case APP_CMD_GAINED_FOCUS: focused = 1; immersive(); if (!astream) audioStart(); break;
    case APP_CMD_LOST_FOCUS: focused = 0; break;
    case APP_CMD_PAUSE: case APP_CMD_SAVE_STATE: case APP_CMD_STOP:
        /* Android may kill us in the background: save now */
        if (playingMode() && netMode != NM_CLIENT) saveGame();
        if (netMode == NM_CLIENT) saveProfile();
        if (cmd == APP_CMD_PAUSE && mode == MODE_PLAY && netMode == NM_NONE) mode = MODE_PAUSE;
        if (cmd == APP_CMD_STOP) audioStop();
        break;
    case APP_CMD_DESTROY: game_on_close(); break;
    }
}
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }

void android_main(struct android_app *app) {
    APP = app; app->onAppCmd = onCmd; app->onInputEvent = onInput;
    const char *dir = app->activity->externalDataPath ? app->activity->externalDataPath : app->activity->internalDataPath;
    if (dir) { mkdir(dir, 0755); chdir(dir); }
    srand((unsigned)time(NULL));
    in.touchDevice = 1;
    game_init();
    audioStart();
    double last = now();
    for (;;) {
        int events; struct android_poll_source *src;
        while (ALooper_pollAll(haveWindow && focused ? 0 : 200, NULL, &events, (void **)&src) >= 0) {
            if (src) src->process(app, src);
            if (app->destroyRequested) { audioStop(); return; }
        }
        double t = now(); float dt = (float)(t - last); last = t; if (dt > 0.05f) dt = 0.05f;
        if (!haveWindow) continue;
        in.tn = ptrN; for (int i = 0; i < ptrN; i++) { in.tid[i] = ptrId[i]; in.tx[i] = ptrX[i]; in.ty[i] = ptrY[i]; }
        memset(in.down, 0, sizeof in.down); in.lmb = in.rmb = 0;   /* touch.c rebuilds held keys every frame */
        game_frame(&in, dt, fb);
        if (textWanted != kbShown) { kbShown = textWanted; showKeyboard(kbShown); }
        memset(in.pressed, 0, sizeof in.pressed); in.lmbp = in.rmbp = 0; in.wheel = 0; in.ntext = 0;
        present();
        if (game_wants_quit()) { game_on_close(); ANativeActivity_finish(app->activity); }
        double spent = now() - t; if (spent < 1.0 / 60) usleep((useconds_t)((1.0 / 60 - spent) * 1e6));
    }
}
