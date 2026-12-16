/* ================= touch controls (6.3, Android) =================
   The platform layer only reports where fingers are (in game-screen pixels). Here they become what the rest of the
   game already understands: WASD from a virtual stick, mouse position/clicks from taps, keys from on-screen buttons. */
enum { TR_NONE, TR_JOY, TR_WORLD, TR_UI, TR_BTN, TR_X };
enum { TB_ATTACK, TB_USE, TB_DODGE, TB_INV, TB_CRAFT, TB_MAP, TB_PAUSE, TB_CHAT, TB_DROP, NTB };
typedef struct { int id, role, btn, sx, sy, x, y, moved, longDone, seen; float t; } Finger;
static Finger fingers[8];
static int touchUsed = 0, textWanted = 0, touchLastMx = -1, touchLastMy = -1;
static float joyDX = 0, joyDY = 0, lastDirX = 0, lastDirY = 1, touchUiScroll = 0;
static int tbHeld[NTB];
typedef struct { int x, y, r; const char *lbl; } TBtn;
static TBtn tbtn(int b) {
    switch (b) {
    case TB_ATTACK: return (TBtn){SW - 50, SH - 62, 26, "Atak"};
    case TB_USE:    return (TBtn){SW - 106, SH - 34, 19, "Użyj"};
    case TB_DODGE:  return (TBtn){SW - 30, SH - 118, 16, "Unik"};
    case TB_INV:    return (TBtn){SW - 92, SH - 92, 14, "Plecak"};
    case TB_CRAFT:  return (TBtn){SW - 132, SH - 76, 13, "Craft"};
    case TB_MAP:    return (TBtn){SW - 132, 14, 11, "Mapa"};
    case TB_PAUSE:  return (TBtn){SW - 156, 14, 11, "II"};
    case TB_CHAT:   return (TBtn){SW - 180, 14, 11, "Czat"};
    case TB_DROP:   return (TBtn){SW - 72, SH - 138, 12, "Wyrzuć"};
    }
    return (TBtn){0, 0, 0, ""};
}
/* a big X in the corner closes any window - phones have no Esc key (and the back gesture is easy to miss) */
static int closeBtnVisible(void) {
    if (mode == MODE_TITLE || mode == MODE_LOADING || mode == MODE_DEAD) return 0;
    if (mode == MODE_PLAY) return chatOpen;
    return 1;
}
#define CLX (SW - 15)
#define CLY 15
static int tbVisible(int b) { if (b == TB_CHAT) return netMode != NM_NONE; return 1; }
static int tbAt(int x, int y) {
    for (int b = 0; b < NTB; b++) { if (!tbVisible(b)) continue; TBtn t = tbtn(b); int r = t.r + 5; if ((x - t.x) * (x - t.x) + (y - t.y) * (y - t.y) <= r * r) return b; }
    return -1;
}
/* hotbar / hud areas that behave like buttons while playing */
static int onHudUi(int x, int y) {
    int hx = SW / 2 - 9 * 26 / 2, hy = SH - 30;
    if (y >= hy - 4 && x >= hx - 66 && x <= hx + 9 * 26 + 66) return 1;
    return 0;
}
static int hotbarSlotAt(int x, int y) {
    int hx = SW / 2 - 9 * 26 / 2, hy = SH - 30;
    if (y < hy - 2 || y > hy + 26) return -1;
    for (int i = 0; i < 9; i++) if (x >= hx + i * 26 && x < hx + i * 26 + 24) return i;
    return -1;
}
/* where "Use" and "Attack" aim when the player does not point anywhere */
static void autoAim(int attack, float *wx, float *wy) {
    float best = attack ? 4.5f : 2.6f; int found = 0;
    if (attack) for (int i = 0; i < MAXMOB; i++) {
        Mob *m = &S.mob[i]; if (!m->type || MI[m->type].kind != K_HOSTILE) continue;
        float d = hypotf(m->x - S.px, m->y - S.py); if (d < best && layerOf(m->y) == layerOf(S.py)) { best = d; *wx = m->x; *wy = m->y - 0.3f; found = 1; }
    }
    if (found) return;
    if (!attack) {   /* something to use nearby: chest, bed, door, station, animal, villager */
        for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) {
            int tx = (int)S.px + dx, ty = (int)S.py + dy; if (!inW(tx, ty)) continue; int o = S.obj[ty][tx]; if (!o) continue;
            int useful = isStorage(o) || o == O_BED || o == O_WORKBENCH || o == O_FURNACE || o == O_CAULDRON || o == O_DOOR || isSeat(o) || o == O_BATH || o == O_PIANO ||
                         o == O_MIRROR || o == O_SIGN || o == O_ALTAR || o == O_ABYSSALTAR || o == O_ABYSSPORTAL || o == O_BELL || o == O_CAVEDOWN || o == O_CAVEUP || o == O_STOVE || o == O_ENCHANT;
            float d = hypotf(tx + 0.5f - S.px, ty + 0.5f - S.py);
            if (useful && d < best) { best = d; *wx = tx + 0.5f; *wy = ty + 0.5f; found = 1; }
        }
        for (int i = 0; i < MAXMOB; i++) { Mob *m = &S.mob[i]; if (!m->type || MI[m->type].kind == K_HOSTILE) continue; float d = hypotf(m->x - S.px, m->y - S.py); if (d < best) { best = d; *wx = m->x; *wy = m->y - 0.3f; found = 1; } }
        if (found) return;
    }
    /* the tile in front of the player (where they last walked) */
    float l = hypotf(lastDirX, lastDirY); float ux = l > 0 ? lastDirX / l : 0, uy = l > 0 ? lastDirY / l : 1;
    *wx = S.px + ux * 1.1f; *wy = S.py - 0.2f + uy * 1.1f;
    /* prefer a harvestable thing right there */
    for (int k = 1; k <= 2; k++) { int tx = (int)(S.px + ux * k), ty = (int)(S.py - 0.2f + uy * k); if (inW(tx, ty) && S.obj[ty][tx]) { *wx = tx + 0.5f; *wy = ty + 0.5f; return; } }
}
static void worldToScreen(float wx, float wy, int *sx, int *sy) { *sx = (int)(wx * TS - camx); *sy = (int)(wy * TS - camy); }
static void touchApply(Input *in, float dt) {
    if (!in->touchDevice) return;
    touchUsed = 1;
    int playing = mode == MODE_PLAY && playerDeadT <= 0 && !chatOpen;
    /* forget fingers that lifted; remember who is new */
    for (int f = 0; f < 8; f++) fingers[f].seen = 0;
    int lifted[8], nl = 0;
    for (int k = 0; k < in->tn && k < 8; k++) {
        int id = in->tid[k], f = -1;
        for (int q = 0; q < 8; q++) if (fingers[q].role != TR_NONE && fingers[q].id == id) { f = q; break; }
        if (f < 0) {   /* a new finger: decide what it is for */
            for (int q = 0; q < 8; q++) if (fingers[q].role == TR_NONE) { f = q; break; }
            if (f < 0) continue;
            Finger *F = &fingers[f]; memset(F, 0, sizeof *F); F->id = id; F->sx = F->x = in->tx[k]; F->sy = F->y = in->ty[k];
            if (closeBtnVisible() && (F->x - CLX) * (F->x - CLX) + (F->y - CLY) * (F->y - CLY) <= 22 * 22) { F->role = TR_X; in->pressed[K_ESC] = 1; sfx_play(SFX_CLICK, 0.5f, 1.2f); }
            int b = playing && F->role != TR_X ? tbAt(F->x, F->y) : -1;
            if (F->role == TR_X) {}
            else if (b >= 0) { F->role = TR_BTN; F->btn = b; }
            else if (playing && onHudUi(F->x, F->y)) F->role = TR_UI;
            else if (playing && F->x < SW * 0.38f && F->y > SH * 0.45f) F->role = TR_JOY;
            else F->role = playing ? TR_WORLD : TR_UI;
            if (F->role == TR_BTN) { tbHeld[b] = 1; if (b == TB_ATTACK || b == TB_USE) { float wx, wy; autoAim(b == TB_ATTACK, &wx, &wy); worldToScreen(wx, wy, &in->mx, &in->my); } }
            if (F->role == TR_BTN) switch (b) {
                case TB_DODGE: in->pressed[' '] = in->down[' '] = 1; break;
                case TB_INV: in->pressed['E'] = 1; break;
                case TB_CRAFT: in->pressed['C'] = 1; break;
                case TB_MAP: in->pressed['M'] = 1; break;
                case TB_PAUSE: in->pressed[K_ESC] = 1; break;
                case TB_CHAT: in->pressed['T'] = 1; break;
                case TB_DROP: in->pressed['Q'] = in->down['Q'] = 1; break;
                case TB_USE: in->rmbp = 1; in->rmb = 1; break;
                case TB_ATTACK: in->lmbp = 1; in->lmb = 1; break;
            }
            if (F->role == TR_WORLD) { in->mx = F->x; in->my = F->y; in->lmbp = 1; in->lmb = 1; }
            if (F->role == TR_UI) { in->mx = F->x; in->my = F->y; }
        } else { Finger *F = &fingers[f]; F->x = in->tx[k]; F->y = in->ty[k]; }
        Finger *F = &fingers[f]; F->seen = 1; F->t += dt;
        if (abs(F->x - F->sx) + abs(F->y - F->sy) > 7) F->moved = 1;
    }
    for (int f = 0; f < 8; f++) if (fingers[f].role != TR_NONE && !fingers[f].seen) lifted[nl++] = f;
    /* held fingers */
    joyDX = joyDY = 0;
    for (int f = 0; f < 8; f++) {
        Finger *F = &fingers[f]; if (F->role == TR_NONE || !F->seen) continue;
        if (F->role == TR_JOY) {
            float dx = F->x - F->sx, dy = F->y - F->sy, l = hypotf(dx, dy);
            if (l > 40) { F->sx = (int)(F->x - dx / l * 40); F->sy = (int)(F->y - dy / l * 40); dx = F->x - F->sx; dy = F->y - F->sy; l = 40; }   /* the base follows the finger */
            joyDX = dx / 40; joyDY = dy / 40;
            if (l > 6) {
                float a = atan2f(dy, dx);   /* 8 directions */
                float cx = cosf(a), cy = sinf(a);
                if (cx > 0.38f) in->down['D'] = 1; if (cx < -0.38f) in->down['A'] = 1;
                if (cy > 0.38f) in->down['S'] = 1; if (cy < -0.38f) in->down['W'] = 1;
                if (l > 34) in->down[K_SHIFT] = 1;
                lastDirX = cx; lastDirY = cy;
            }
        } else if (F->role == TR_BTN) {
            if (F->btn == TB_ATTACK) { float wx, wy; autoAim(1, &wx, &wy); worldToScreen(wx, wy, &in->mx, &in->my); in->lmb = 1; }
            if (F->btn == TB_USE) { in->rmb = 1; }
            if (F->btn == TB_DODGE) in->down[' '] = 1;
            if (F->btn == TB_DROP) in->down['Q'] = 1;
        } else if (F->role == TR_WORLD) {
            in->mx = F->x; in->my = F->y; in->lmb = 1;
            if (!F->moved && F->t > 0.45f && !F->longDone) { F->longDone = 1; in->rmbp = 1; in->rmb = 1; in->lmb = 0; }   /* long press = right click */
            if (F->longDone) in->lmb = 0;
        } else if (F->role == TR_UI) {
            in->mx = F->x; in->my = F->y; touchLastMx = F->x; touchLastMy = F->y;
            if (mode == MODE_MAP) { if (F->moved) in->lmb = 1; }   /* the map pans by dragging */
            /* dragging scrolls lists */
            else if (F->moved) { touchUiScroll += (float)(F->y - F->sy); F->sy = F->y; while (touchUiScroll > 16) { in->wheel++; touchUiScroll -= 16; } while (touchUiScroll < -16) { in->wheel--; touchUiScroll += 16; } }
            if (!F->moved && F->t > 0.45f && !F->longDone) { F->longDone = 1; in->rmbp = 1; in->rmb = 1; }
        }
    }
    /* two fingers on the map: pinch to zoom */
    { static float pinch0 = 0; int a = -1, b = -1;
      for (int f = 0; f < 8; f++) if (fingers[f].role == TR_UI && fingers[f].seen) { if (a < 0) a = f; else if (b < 0) b = f; }
      if (mode == MODE_MAP && a >= 0 && b >= 0) {
          float d = hypotf(fingers[a].x - fingers[b].x, fingers[a].y - fingers[b].y);
          if (pinch0 <= 0) pinch0 = d; else if (d > pinch0 * 1.35f) { in->wheel++; pinch0 = d; } else if (d < pinch0 / 1.35f) { in->wheel--; pinch0 = d; }
          in->lmb = 0; fingers[a].longDone = fingers[b].longDone = 1;
      } else pinch0 = 0; }
    /* lifted fingers: a short tap on UI is a click */
    for (int k = 0; k < nl; k++) {
        Finger *F = &fingers[lifted[k]];
        if (F->role == TR_UI && !F->moved && !F->longDone) {
            int hs = playing ? hotbarSlotAt(F->x, F->y) : -1;
            if (hs >= 0) { if (S.sel == hs && selSlot()->item) { /* second tap on the selected slot uses it */ in->rmbp = 1; } S.sel = hs; sfx_play(SFX_CLICK, 0.4f, 1.3f); }
            else { in->mx = F->x; in->my = F->y; in->lmbp = 1; in->lmb = 1; }
        }
        if (F->role == TR_BTN) tbHeld[F->btn] = 0;
        F->role = TR_NONE;
    }
    if (in->lmb || in->rmb || in->lmbp || in->rmbp) { touchLastMx = in->mx; touchLastMy = in->my; }
    else if (playing) { /* nothing pointing: keep the aim box in front of the player */
        float wx, wy; autoAim(0, &wx, &wy); worldToScreen(wx, wy, &in->mx, &in->my);
    } else if (touchLastMx >= 0) { in->mx = touchLastMx; in->my = touchLastMy; }
}
static void touchDrawClose(void) {
    if (!touchUsed || !closeBtnVisible()) return;
    ellipseA(CLX, CLY, 14, 14, 0, 120); ellipseA(CLX, CLY, 12, 12, 0xa83228, 230);
    for (int k = -5; k <= 5; k++) { rect(CLX + k - 1, CLY + k - 1, 3, 3, 0xffffff); rect(CLX + k - 1, CLY - k - 1, 3, 3, 0xffffff); }
}
static void touchDraw(void) {
    if (!touchUsed || mode != MODE_PLAY || playerDeadT > 0) return;
    /* virtual stick */
    int joy = -1; for (int f = 0; f < 8; f++) if (fingers[f].role == TR_JOY && fingers[f].seen) joy = f;
    int bx = 74, by = SH - 84;
    if (joy >= 0) { bx = fingers[joy].sx; by = fingers[joy].sy; }
    ellipseA(bx, by, 42, 42, 0x000000, 70); ellipseA(bx, by, 40, 40, 0xffffff, 28);
    for (int k = 0; k < 64; k++) { float a = k * 0.0982f; px(bx + (int)(cosf(a) * 40), by + (int)(sinf(a) * 40), 0xd0d0d0); }
    int kx = bx + (int)(joyDX * 40), ky = by + (int)(joyDY * 40);
    ellipseA(kx, ky, 17, 17, 0xffffff, joy >= 0 ? 150 : 90); ellipseA(kx - 4, ky - 4, 7, 7, 0xffffff, 70);
    if (joy >= 0 && hypotf(joyDX, joyDY) > 0.85f) textC("Bieg", bx, by - 54, 1, 0xffe080);
    /* buttons */
    for (int b = 0; b < NTB; b++) {
        if (!tbVisible(b)) continue;
        TBtn t = tbtn(b); int held = tbHeld[b];
        uint32_t c = b == TB_ATTACK ? 0xc03a2a : b == TB_USE ? 0x3a8a3a : b == TB_DODGE ? 0x3a6aa8 : 0x4a4438;
        ellipseA(t.x, t.y, t.r + 2, t.r + 2, 0, 90); ellipseA(t.x, t.y, t.r, t.r, held ? mixc(c, 0xffffff, 80) : c, held ? 230 : 170);
        for (int k = 0; k < 48; k++) { float a = k * 0.1309f; px(t.x + (int)(cosf(a) * t.r), t.y + (int)(sinf(a) * t.r), mixc(c, 0xffffff, 120)); }
        if (b == TB_ATTACK) { Slot *s = selSlot(); if (s->item) itemIcon(s->item, t.x - 16, t.y - 18, 2); else spr(SPR_I_SWORD, t.x - 8, t.y - 10); textC(t.lbl, t.x, t.y + 10, 1, 0xffffff); }
        else textC(t.lbl, t.x, t.y - 3, 1, 0xffffff);
    }
    /* the aim box target */
}
