#include <math.h>
#include <stdbool.h>
#include <string.h>

#include <SDL.h>

#include "global.h"
#include "gba/defines.h"
#include "platform/shared/overlay_menu.h"
#include "platform/shared/settings.h"
#include "platform/android/touch_controls.h"
#ifdef __ANDROID__
#include <jni.h>
#endif

#define MAX_TOUCH_FINGERS 16
#define MENU_BTN_MASK     (1u << 15)

typedef struct {
    bool active;
    SDL_FingerID id;
    float nx; /* normalized [0, 1] */
    float ny; /* normalized [0, 1] */
} TouchPoint;

typedef struct {
    float cx;
    float cy;
    float r;
    float w;
    float h;
} TouchCircle;

typedef struct {
    float x;
    float y;
    float w;
    float h;
} TouchRect;

typedef struct {
    int width;
    int height;
    TouchCircle dpad;
    TouchCircle btnA;
    TouchCircle btnB;
    TouchCircle btnL;
    TouchCircle btnR;
    TouchRect btnSelect;
    TouchRect btnStart;
    TouchRect btnMenu;
} TouchLayout;

static TouchPoint sTouches[MAX_TOUCH_FINGERS];
static u16 sHeldGbaMask = 0;
static bool sHeldMenuBtn = false;
static int sLastTouchW = 1280;
static int sLastTouchH = 720;
static bool sCacheLost = false; /* render-target contents were dropped (app paused / GL reset) */
static bool sRendererLost = false; /* the renderer was destroyed, and the cached texture with it */

static bool IsAnyOverlayOpen(void)
{
    return (OverlayMenu_IsOpen() || OverlayMenu_IsPauseConfigOpen() || OverlayMenu_IsEmbeddedButtonConfig()
            || OverlayMenu_IsEmbeddedDisplayConfig() || OverlayMenu_IsEmbeddedModsConfig());
}

static int sSafeLeft = 0;
static int sSafeTop = 0;
static int sSafeRight = 0;
static int sSafeBottom = 0;
static int sInsetsCachedW = 0;
static int sInsetsCachedH = 0;

static void RefreshSafeInsets(int w, int h)
{
    if (w == sInsetsCachedW && h == sInsetsCachedH) {
        return;
    }
    sInsetsCachedW = w;
    sInsetsCachedH = h;
    sSafeLeft = 0;
    sSafeTop = 0;
    sSafeRight = 0;
    sSafeBottom = 0;
#ifdef __ANDROID__
    JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
    jobject activity = (jobject)SDL_AndroidGetActivity();
    if (env != NULL && activity != NULL) {
        jclass cls = (*env)->GetObjectClass(env, activity);
        if (cls != NULL) {
            jmethodID mid = (*env)->GetMethodID(env, cls, "getSafeInsets", "()[I");
            if (mid != NULL) {
                jintArray arr = (jintArray)(*env)->CallObjectMethod(env, activity, mid);
                if (!(*env)->ExceptionCheck(env) && arr != NULL) {
                    jint vals[4] = { 0, 0, 0, 0 };
                    jsize len = (*env)->GetArrayLength(env, arr);
                    if (len >= 4) {
                        (*env)->GetIntArrayRegion(env, arr, 0, 4, vals);
                        sSafeLeft = (vals[0] > 0) ? vals[0] : 0;
                        sSafeTop = (vals[1] > 0) ? vals[1] : 0;
                        sSafeRight = (vals[2] > 0) ? vals[2] : 0;
                        sSafeBottom = (vals[3] > 0) ? vals[3] : 0;
                    }
                    (*env)->DeleteLocalRef(env, arr);
                } else if ((*env)->ExceptionCheck(env)) {
                    (*env)->ExceptionClear(env);
                }
            } else if ((*env)->ExceptionCheck(env)) {
                (*env)->ExceptionClear(env);
            }
            (*env)->DeleteLocalRef(env, cls);
        }
        (*env)->DeleteLocalRef(env, activity);
    }
#endif
}

static void ComputeLayout(int w, int h, TouchLayout *out)
{
    int pw = (w > 0) ? w : 1280;
    int ph = (h > 0) ? h : 720;
    RefreshSafeInsets(pw, ph);

    float left = (float)sSafeLeft;
    float top = (float)sSafeTop;
    float right = (float)(pw - sSafeRight);
    float bottom = (float)(ph - sSafeBottom);
    float sw = (right - left > 100.0f) ? (right - left) : (float)pw;
    float sh = (bottom - top > 100.0f) ? (bottom - top) : (float)ph;
    if (right - left <= 100.0f) {
        left = 0.0f;
        right = (float)pw;
    }
    if (bottom - top <= 100.0f) {
        top = 0.0f;
        bottom = (float)ph;
    }

    float unit = (sh < sw * 0.58f) ? sh : (sw * 0.58f);
    float marginX = sw * 0.028f;
    float marginY = sh * 0.045f;
    float dpadR = unit * 0.19f;
    float abR = unit * 0.095f;
    float sysW = unit * 0.145f;
    float sysH = unit * 0.062f;
    float menuW = unit * 0.098f;
    float menuH = unit * 0.068f;

    out->width = pw;
    out->height = ph;

    out->dpad.cx = left + marginX + dpadR * 1.10f;
    out->dpad.cy = bottom - marginY - dpadR * 1.18f;
    out->dpad.r = dpadR;
    out->dpad.w = dpadR * 2.0f;
    out->dpad.h = dpadR * 2.0f;

    /* GBA-style angled A/B layout inside bottom-right safe area */
    out->btnA.cx = right - marginX - abR * 1.15f;
    out->btnA.cy = bottom - marginY - abR * 2.05f;
    out->btnA.r = abR;
    out->btnA.w = abR * 2.0f;
    out->btnA.h = abR * 2.0f;

    out->btnB.cx = right - marginX - abR * 3.12f;
    out->btnB.cy = bottom - marginY - abR * 1.18f;
    out->btnB.r = abR;
    out->btnB.w = abR * 2.0f;
    out->btnB.h = abR * 2.0f;

    /* L/R sit directly above B/A (same size) so the right thumb reaches all four without moving. */
    out->btnL.cx = out->btnB.cx;
    out->btnL.cy = out->btnB.cy - abR * 2.6f;
    out->btnL.r = abR;
    out->btnL.w = abR * 2.0f;
    out->btnL.h = abR * 2.0f;

    out->btnR.cx = out->btnA.cx;
    out->btnR.cy = out->btnA.cy - abR * 2.6f;
    out->btnR.r = abR;
    out->btnR.w = abR * 2.0f;
    out->btnR.h = abR * 2.0f;

    /* Place SEL/START tucked cleanly under left/right sides so bottom-center UI text stays clear */
    out->btnSelect.x = left + marginX + dpadR * 2.25f;
    out->btnSelect.y = bottom - marginY * 0.55f - sysH;
    out->btnSelect.w = sysW;
    out->btnSelect.h = sysH;

    out->btnStart.x = right - marginX - abR * 3.90f - sysW;
    out->btnStart.y = bottom - marginY * 0.55f - sysH;
    out->btnStart.w = sysW;
    out->btnStart.h = sysH;

    out->btnMenu.x = left + sw * 0.5f - menuW * 0.5f;
    out->btnMenu.y = top + marginY * 0.55f;
    out->btnMenu.w = menuW;
    out->btnMenu.h = menuH;
}

static bool PointInRect(float px, float py, const TouchRect *r, float pad)
{
    return px >= (r->x - pad) && px <= (r->x + r->w + pad) && py >= (r->y - pad) && py <= (r->y + r->h + pad);
}

static bool PointInCircle(float px, float py, const TouchCircle *c, float scale)
{
    float dx = px - c->cx;
    float dy = py - c->cy;
    float rr = c->r * scale;
    return (dx * dx + dy * dy) <= (rr * rr);
}

static u16 EvaluateTouchMask(const TouchLayout *layout, bool *outMenuHeld)
{
    u16 mask = 0;
    bool menuHeld = false;

    for (int i = 0; i < MAX_TOUCH_FINGERS; i++) {
        if (!sTouches[i].active) {
            continue;
        }
        float px = sTouches[i].nx * (float)layout->width;
        float py = sTouches[i].ny * (float)layout->height;

        if (PointInRect(px, py, &layout->btnMenu, 10.0f)) {
            menuHeld = true;
            continue;
        }
        if (PointInCircle(px, py, &layout->btnL, 1.25f)) {
            mask |= L_BUTTON;
        }
        if (PointInCircle(px, py, &layout->btnR, 1.25f)) {
            mask |= R_BUTTON;
        }
        if (PointInRect(px, py, &layout->btnSelect, 8.0f)) {
            mask |= SELECT_BUTTON;
        }
        if (PointInRect(px, py, &layout->btnStart, 8.0f)) {
            mask |= START_BUTTON;
        }
        if (PointInCircle(px, py, &layout->btnA, 1.25f)) {
            mask |= A_BUTTON;
        }
        if (PointInCircle(px, py, &layout->btnB, 1.25f)) {
            mask |= B_BUTTON;
        }
        if (PointInCircle(px, py, &layout->dpad, 1.35f)) {
            float dx = px - layout->dpad.cx;
            float dy = py - layout->dpad.cy;
            float dead = layout->dpad.r * 0.20f;
            if (dx * dx + dy * dy >= dead * dead) {
                float ax = fabsf(dx);
                float ay = fabsf(dy);
                /* Generous diagonal band for smooth Sonic play */
                if (ax >= ay * 0.414f) {
                    mask |= (dx > 0.0f) ? DPAD_RIGHT : DPAD_LEFT;
                }
                if (ay >= ax * 0.414f) {
                    mask |= (dy > 0.0f) ? DPAD_DOWN : DPAD_UP;
                }
            }
        }
    }

    if (outMenuHeld != NULL) {
        *outMenuHeld = menuHeld;
    }
    return mask;
}

static void DispatchMenuKeys(u16 pressed, bool menuPressed, SDL_Window *window, SDL_Renderer *renderer, u32 *fullScreenFlags)
{
    if (menuPressed) {
        OverlayMenu_HandleKeyDown(SDLK_F1, FALSE, window, renderer, fullScreenFlags);
        return;
    }
    if (!IsAnyOverlayOpen()) {
        return;
    }
    if (pressed & DPAD_UP) {
        OverlayMenu_HandleKeyDown(SDLK_UP, FALSE, window, renderer, fullScreenFlags);
    }
    if (pressed & DPAD_DOWN) {
        OverlayMenu_HandleKeyDown(SDLK_DOWN, FALSE, window, renderer, fullScreenFlags);
    }
    if (pressed & DPAD_LEFT) {
        OverlayMenu_HandleKeyDown(SDLK_LEFT, FALSE, window, renderer, fullScreenFlags);
    }
    if (pressed & DPAD_RIGHT) {
        OverlayMenu_HandleKeyDown(SDLK_RIGHT, FALSE, window, renderer, fullScreenFlags);
    }
    if (pressed & A_BUTTON) {
        OverlayMenu_HandleKeyDown(SDLK_RETURN, FALSE, window, renderer, fullScreenFlags);
    }
    if (pressed & B_BUTTON) {
        OverlayMenu_HandleKeyDown(SDLK_ESCAPE, FALSE, window, renderer, fullScreenFlags);
    }
    if (pressed & L_BUTTON) {
        OverlayMenu_HandleKeyDown(SDLK_q, FALSE, window, renderer, fullScreenFlags);
    }
    if (pressed & R_BUTTON) {
        OverlayMenu_HandleKeyDown(SDLK_e, FALSE, window, renderer, fullScreenFlags);
    }
    if (pressed & START_BUTTON) {
        OverlayMenu_HandleKeyDown(SDLK_RETURN, FALSE, window, renderer, fullScreenFlags);
    }
}

void TouchControls_Init(void)
{
    TouchControls_Clear();
}

void TouchControls_Clear(void)
{
    memset(sTouches, 0, sizeof(sTouches));
    sHeldGbaMask = 0;
    sHeldMenuBtn = false;
}

/* The SDL renderer was destroyed (lost GL context): its textures are gone. */
void TouchControls_RendererLost(void)
{
    sRendererLost = true;
    sCacheLost = true;
}

static int FindTouchSlot(SDL_FingerID id)
{
    for (int i = 0; i < MAX_TOUCH_FINGERS; i++) {
        if (sTouches[i].active && sTouches[i].id == id) {
            return i;
        }
    }
    return -1;
}

static int AllocTouchSlot(SDL_FingerID id)
{
    int idx = FindTouchSlot(id);
    if (idx >= 0) {
        return idx;
    }
    for (int i = 0; i < MAX_TOUCH_FINGERS; i++) {
        if (!sTouches[i].active) {
            sTouches[i].active = true;
            sTouches[i].id = id;
            return i;
        }
    }
    return -1;
}

static int ActiveFingerCount(void)
{
    int count = 0;
    for (int i = 0; i < MAX_TOUCH_FINGERS; i++) {
        if (sTouches[i].active) {
            count++;
        }
    }
    return count;
}

bool32 TouchControls_HandleEvent(const SDL_Event *event, SDL_Window *window, SDL_Renderer *renderer, u32 *fullScreenFlags)
{
    if (event == NULL) {
        return FALSE;
    }
    if (event->type == SDL_RENDER_TARGETS_RESET || event->type == SDL_RENDER_DEVICE_RESET) {
        sCacheLost = true;
        return FALSE;
    }
    if (event->type != SDL_FINGERDOWN && event->type != SDL_FINGERMOTION && event->type != SDL_FINGERUP) {
        return FALSE;
    }

    int rw = sLastTouchW;
    int rh = sLastTouchH;
    if (renderer != NULL) {
        SDL_GetRendererOutputSize(renderer, &rw, &rh);
        if (rw > 0 && rh > 0) {
            sLastTouchW = rw;
            sLastTouchH = rh;
        }
    }

    TouchLayout layout;
    ComputeLayout(rw, rh, &layout);

    if (event->type == SDL_FINGERDOWN || event->type == SDL_FINGERMOTION) {
        int slot = AllocTouchSlot(event->tfinger.fingerId);
        if (slot >= 0) {
            sTouches[slot].nx = event->tfinger.x;
            sTouches[slot].ny = event->tfinger.y;
        }
    } else if (event->type == SDL_FINGERUP) {
        int slot = FindTouchSlot(event->tfinger.fingerId);
        if (slot >= 0) {
            sTouches[slot].active = false;
        }
    }

    if (!gUserSettings.touchControls) {
        /* Keep an escape hatch when touch overlay is turned off:
         * tapping the top-center menu hotspot or a 2-finger tap opens Quick Menu. */
        if (event->type == SDL_FINGERDOWN) {
            float px = event->tfinger.x * (float)layout.width;
            float py = event->tfinger.y * (float)layout.height;
            if (PointInRect(px, py, &layout.btnMenu, 14.0f) || ActiveFingerCount() >= 2) {
                OverlayMenu_HandleKeyDown(SDLK_F1, FALSE, window, renderer, fullScreenFlags);
                return TRUE;
            }
        }
        sHeldGbaMask = 0;
        sHeldMenuBtn = false;
        return FALSE;
    }

    bool menuHeld = false;
    u16 newMask = EvaluateTouchMask(&layout, &menuHeld);
    u16 newlyPressed = (u16)(newMask & (u16)(~sHeldGbaMask));
    bool menuNewlyPressed = (menuHeld && !sHeldMenuBtn);

    sHeldGbaMask = newMask;
    sHeldMenuBtn = menuHeld;

    DispatchMenuKeys(newlyPressed, menuNewlyPressed, window, renderer, fullScreenFlags);
    return TRUE;
}

u16 TouchControls_GetGbaKeyMask(void)
{
    if (!gUserSettings.touchControls) {
        return 0;
    }
    return sHeldGbaMask;
}

/* ---------- Minimal SDL_Renderer Vector Drawing Helpers ---------- */

static void FillCircle(SDL_Renderer *ren, int cx, int cy, int r)
{
    for (int dy = -r; dy <= r; dy++) {
        int dx = (int)sqrtf((float)(r * r - dy * dy));
        SDL_RenderDrawLine(ren, cx - dx, cy + dy, cx + dx, cy + dy);
    }
}

static void DrawCircleRing(SDL_Renderer *ren, int cx, int cy, int r, int thickness)
{
    int inner = r - thickness;
    if (inner < 0) {
        inner = 0;
    }
    int r2 = r * r;
    int i2 = inner * inner;
    for (int dy = -r; dy <= r; dy++) {
        int outerDx = (int)sqrtf((float)(r2 - dy * dy));
        if (abs(dy) >= inner) {
            SDL_RenderDrawLine(ren, cx - outerDx, cy + dy, cx + outerDx, cy + dy);
        } else {
            int innerDx = (int)sqrtf((float)(i2 - dy * dy));
            SDL_RenderDrawLine(ren, cx - outerDx, cy + dy, cx - innerDx, cy + dy);
            SDL_RenderDrawLine(ren, cx + innerDx, cy + dy, cx + outerDx, cy + dy);
        }
    }
}

static void DrawRectBorder(SDL_Renderer *ren, const SDL_Rect *r, int thickness)
{
    SDL_Rect top = { r->x, r->y, r->w, thickness };
    SDL_Rect bot = { r->x, r->y + r->h - thickness, r->w, thickness };
    SDL_Rect left = { r->x, r->y + thickness, thickness, r->h - 2 * thickness };
    SDL_Rect right = { r->x + r->w - thickness, r->y + thickness, thickness, r->h - 2 * thickness };
    SDL_RenderFillRect(ren, &top);
    SDL_RenderFillRect(ren, &bot);
    SDL_RenderFillRect(ren, &left);
    SDL_RenderFillRect(ren, &right);
}

/* 3x5 bitmap font glyphs for crisp overlay labels without external fonts. */
static const u8 *GlyphBits(char ch)
{
    static const u8 gA[5] = { 0x2, 0x5, 0x7, 0x5, 0x5 };
    static const u8 gB[5] = { 0x6, 0x5, 0x6, 0x5, 0x6 };
    static const u8 gC[5] = { 0x3, 0x4, 0x4, 0x4, 0x3 };
    static const u8 gE[5] = { 0x7, 0x4, 0x6, 0x4, 0x7 };
    static const u8 gL[5] = { 0x4, 0x4, 0x4, 0x4, 0x7 };
    static const u8 gR[5] = { 0x6, 0x5, 0x6, 0x5, 0x5 };
    static const u8 gS[5] = { 0x3, 0x4, 0x2, 0x1, 0x6 };
    static const u8 gT[5] = { 0x7, 0x2, 0x2, 0x2, 0x2 };
    switch (ch) {
        case 'A': return gA;
        case 'B': return gB;
        case 'C': return gC;
        case 'E': return gE;
        case 'L': return gL;
        case 'R': return gR;
        case 'S': return gS;
        case 'T': return gT;
        default:  return NULL;
    }
}

static void DrawBitmapTextCentered(SDL_Renderer *ren, int cx, int cy, const char *text, int scale)
{
    int len = (int)strlen(text);
    if (len <= 0 || scale <= 0) {
        return;
    }
    int charW = 3 * scale;
    int gap = scale;
    int totalW = len * charW + (len - 1) * gap;
    int totalH = 5 * scale;
    int x0 = cx - totalW / 2;
    int y0 = cy - totalH / 2;

    for (int i = 0; i < len; i++) {
        const u8 *rows = GlyphBits(text[i]);
        if (rows == NULL) {
            continue;
        }
        int gx = x0 + i * (charW + gap);
        for (int r = 0; r < 5; r++) {
            for (int c = 0; c < 3; c++) {
                if (rows[r] & (1u << (2 - c))) {
                    SDL_Rect px = { gx + c * scale, y0 + r * scale, scale, scale };
                    SDL_RenderFillRect(ren, &px);
                }
            }
        }
    }
}

static void DrawRoundButton(SDL_Renderer *ren, const TouchCircle *c, const char *label, bool pressed, u8 baseR, u8 baseG, u8 baseB)
{
    int cx = (int)c->cx;
    int cy = (int)c->cy;
    int r = (int)c->r;
    int stroke = (r / 14 > 2) ? (r / 14) : 2;
    int textScale = (r / 9 > 2) ? (r / 9) : 2;

    SDL_SetRenderDrawColor(ren, baseR, baseG, baseB, pressed ? 185 : 96);
    FillCircle(ren, cx, cy, r);

    SDL_SetRenderDrawColor(ren, 255, 255, 255, pressed ? 240 : 165);
    DrawCircleRing(ren, cx, cy, r, stroke);

    SDL_SetRenderDrawColor(ren, 255, 255, 255, pressed ? 250 : 220);
    DrawBitmapTextCentered(ren, cx, cy, label, textScale);
}

static void DrawPillButton(SDL_Renderer *ren, const TouchRect *tr, const char *label, bool pressed)
{
    SDL_Rect rect = { (int)tr->x, (int)tr->y, (int)tr->w, (int)tr->h };
    int stroke = (rect.h / 12 > 1) ? (rect.h / 12) : 1;
    int textScale = (rect.h / 9 > 1) ? (rect.h / 9) : 1;

    SDL_SetRenderDrawColor(ren, pressed ? 100 : 24, pressed ? 190 : 32, pressed ? 255 : 46, pressed ? 175 : 92);
    SDL_RenderFillRect(ren, &rect);

    SDL_SetRenderDrawColor(ren, 255, 255, 255, pressed ? 235 : 150);
    DrawRectBorder(ren, &rect, stroke);

    SDL_SetRenderDrawColor(ren, 255, 255, 255, pressed ? 250 : 205);
    DrawBitmapTextCentered(ren, rect.x + rect.w / 2, rect.y + rect.h / 2, label, textScale);
}

static void DrawMenuButton(SDL_Renderer *ren, const TouchRect *tr, bool pressed)
{
    SDL_Rect rect = { (int)tr->x, (int)tr->y, (int)tr->w, (int)tr->h };
    int stroke = (rect.h / 12 > 1) ? (rect.h / 12) : 1;
    SDL_SetRenderDrawColor(ren, pressed ? 100 : 24, pressed ? 190 : 32, pressed ? 255 : 46, pressed ? 175 : 86);
    SDL_RenderFillRect(ren, &rect);
    SDL_SetRenderDrawColor(ren, 255, 255, 255, pressed ? 230 : 145);
    DrawRectBorder(ren, &rect, stroke);

    int barW = rect.w * 56 / 100;
    int barH = (rect.h / 9 > 2) ? (rect.h / 9) : 2;
    int bx = rect.x + (rect.w - barW) / 2;
    int gap = rect.h / 4;
    int cy = rect.y + rect.h / 2;
    SDL_SetRenderDrawColor(ren, 255, 255, 255, pressed ? 250 : 205);
    for (int i = -1; i <= 1; i++) {
        SDL_Rect bar = { bx, cy + i * gap - barH / 2, barW, barH };
        SDL_RenderFillRect(ren, &bar);
    }
}

static void DrawDpad(SDL_Renderer *ren, const TouchCircle *dpad, u16 mask)
{
    int cx = (int)dpad->cx;
    int cy = (int)dpad->cy;
    int r = (int)dpad->r;
    int arm = r * 88 / 100;
    int thick = r * 54 / 100;
    int halfT = thick / 2;
    int stroke = (r / 28 > 1) ? (r / 28) : 2;

    /* Soft outer halo */
    SDL_SetRenderDrawColor(ren, 12, 18, 28, 52);
    FillCircle(ren, cx, cy, r);
    SDL_SetRenderDrawColor(ren, 255, 255, 255, 70);
    DrawCircleRing(ren, cx, cy, r, stroke);

    /* Base cross arms */
    SDL_Rect horiz = { cx - arm, cy - halfT, arm * 2, thick };
    SDL_Rect vert = { cx - halfT, cy - arm, thick, arm * 2 };
    SDL_SetRenderDrawColor(ren, 28, 36, 50, 96);
    SDL_RenderFillRect(ren, &horiz);
    SDL_RenderFillRect(ren, &vert);

    /* Highlighted pressed directional quadrants */
    SDL_SetRenderDrawColor(ren, 90, 195, 255, 165);
    if (mask & DPAD_UP) {
        SDL_Rect up = { cx - halfT, cy - arm, thick, arm - halfT / 2 };
        SDL_RenderFillRect(ren, &up);
    }
    if (mask & DPAD_DOWN) {
        SDL_Rect dn = { cx - halfT, cy + halfT / 2, thick, arm - halfT / 2 };
        SDL_RenderFillRect(ren, &dn);
    }
    if (mask & DPAD_LEFT) {
        SDL_Rect lf = { cx - arm, cy - halfT, arm - halfT / 2, thick };
        SDL_RenderFillRect(ren, &lf);
    }
    if (mask & DPAD_RIGHT) {
        SDL_Rect rt = { cx + halfT / 2, cy - halfT, arm - halfT / 2, thick };
        SDL_RenderFillRect(ren, &rt);
    }

    /* Cross outline */
    SDL_SetRenderDrawColor(ren, 255, 255, 255, 145);
    DrawRectBorder(ren, &horiz, stroke);
    DrawRectBorder(ren, &vert, stroke);

    /* Center dot */
    SDL_SetRenderDrawColor(ren, 255, 255, 255, 95);
    FillCircle(ren, cx, cy, halfT / 3);
}

static void DrawTouchControls(SDL_Renderer *renderer, const TouchLayout *layout)
{
    DrawDpad(renderer, &layout->dpad, sHeldGbaMask);
    DrawRoundButton(renderer, &layout->btnA, "A", (sHeldGbaMask & A_BUTTON) != 0, 56, 152, 255);
    DrawRoundButton(renderer, &layout->btnB, "B", (sHeldGbaMask & B_BUTTON) != 0, 235, 86, 108);
    DrawRoundButton(renderer, &layout->btnL, "L", (sHeldGbaMask & L_BUTTON) != 0, 120, 128, 160);
    DrawRoundButton(renderer, &layout->btnR, "R", (sHeldGbaMask & R_BUTTON) != 0, 120, 128, 160);
    DrawPillButton(renderer, &layout->btnSelect, "SEL", (sHeldGbaMask & SELECT_BUTTON) != 0);
    DrawPillButton(renderer, &layout->btnStart, "START", (sHeldGbaMask & START_BUTTON) != 0);
    DrawMenuButton(renderer, &layout->btnMenu, sHeldMenuBtn);
}

void TouchControls_Render(SDL_Renderer *renderer)
{
    if (renderer == NULL || !gUserSettings.touchControls) {
        return;
    }

    int rw = 0;
    int rh = 0;
    SDL_GetRendererOutputSize(renderer, &rw, &rh);
    if (rw <= 0 || rh <= 0) {
        return;
    }
    sLastTouchW = rw;
    sLastTouchH = rh;

    TouchLayout layout;
    ComputeLayout(rw, rh, &layout);

    /* Draw in physical screen pixels regardless of logical scaling. */
    int prevLogW = 0;
    int prevLogH = 0;
    SDL_RenderGetLogicalSize(renderer, &prevLogW, &prevLogH);
    if (prevLogW > 0 || prevLogH > 0) {
        SDL_RenderSetLogicalSize(renderer, 0, 0);
    }

    /* The controls are drawn once into a texture and redrawn only when the screen size or a pressed state changes. */
    {
        static SDL_Texture *sCache = NULL;
        static SDL_Renderer *sCacheRen = NULL;
        static int sCacheW = 0, sCacheH = 0;
        static u16 sCacheMask = 0xFFFF;
        static bool sCacheMenu = false;
        static SDL_BlendMode sPremul = SDL_BLENDMODE_INVALID;
        bool redraw = false;
        if (sRendererLost) {
            /* never destroy it: it went with its renderer, and a new renderer can sit at the old one's address */
            sRendererLost = false;
            sCache = NULL;
            sCacheRen = NULL;
        }
        if (sCache == NULL || sCacheRen != renderer || sCacheW != rw || sCacheH != rh) {
            if (sCache != NULL && sCacheRen == renderer) {
                SDL_DestroyTexture(sCache);
            }
            sCache = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_TARGET, rw, rh);
            sCacheRen = renderer;
            sCacheW = rw;
            sCacheH = rh;
            redraw = true;
            if (sPremul == SDL_BLENDMODE_INVALID) {
                /* the texture holds colour already multiplied by its alpha */
                sPremul = SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD,
                                                     SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD);
            }
            if (sCache != NULL && SDL_SetTextureBlendMode(sCache, sPremul) != 0) {
                SDL_SetTextureBlendMode(sCache, SDL_BLENDMODE_BLEND);
            }
        }
        if (sCacheMask != sHeldGbaMask || sCacheMenu != sHeldMenuBtn || sCacheLost) {
            sCacheLost = false;
            redraw = true;
        }
        if (sCache != NULL && redraw) {
            SDL_Texture *prevTarget = SDL_GetRenderTarget(renderer);
            SDL_SetRenderTarget(renderer, sCache);
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
            SDL_RenderClear(renderer);
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            DrawTouchControls(renderer, &layout);
            SDL_SetRenderTarget(renderer, prevTarget);
            sCacheMask = sHeldGbaMask;
            sCacheMenu = sHeldMenuBtn;
        }
        if (sCache != NULL) {
            SDL_RenderCopy(renderer, sCache, NULL, NULL);
        } else {
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            DrawTouchControls(renderer, &layout);
        }
    }

    if (prevLogW > 0 || prevLogH > 0) {
        SDL_RenderSetLogicalSize(renderer, prevLogW, prevLogH);
    }
}
