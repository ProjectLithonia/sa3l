#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <png.h>

#include "global.h"
#include "core.h"
#include "flags.h"
#include "constants/animations.h"
#include "game/save.h"
#include "game/sa3/stage/stage.h"
#include "platform/shared/mod_rules_api.h"
#include "platform/shared/controls_bridge.h"
#include "platform/shared/mod_events.h"
#include "platform/shared/mod_lua.h"
#include "platform/shared/mod_sprites.h"
#include "platform/shared/overlay_menu.h"
#include "platform/shared/sprite_store.h"
#include "platform/shared/ui_draw.h"

/*
 * Mod drawing (the "hud" object of the hud_render hook, and sa3.ui) and mod input (sa3.input).
 *
 * Everything a mod draws goes through one canvas: the overlay surface (BGR555, bit 15 = pixel
 * present), its 8-bit alpha plane, and a clip rectangle. Text and sprite frames are rendered
 * into a scratch surface first and then composited, so clipping and alpha apply to them too.
 */

#define MT_IMAGE "sa3.Image"
#define MT_FONT  "sa3.Font"

#define UI_MAX_IMAGE_DIM 2048
#define UI_FONT_MAX_CODE   0xFFFF /* a font's characters: codes 0..65,535 (text is UTF-8) */
#define UI_FONT_MAX_GLYPHS 0xFFFF /* the most glyphs one font can have (its table is sized by its glyphs) */

typedef struct {
    u16 *fb;
    int w, h;
    int clipX0, clipY0, clipX1, clipY1;
} Canvas;

typedef struct {
    int w, h;
    u16 *pixels; /* BGR555 */
    u8 *alpha;
} UiImage;

typedef struct {
    UiImage img;
    int cellW, cellH;
    int columns;
    int spacing;
    int lineHeight;
    /* character code -> glyph (bitmap font: cell index; sprite font: variant), sorted by code */
    struct UiFontCode {
        u16 code, glyph;
    } *codes;
    u32 codeCount;
    u32 glyphCount; /* the tables below hold this many */
    u16 *advance;
    /* sprite font: every glyph is one variant of a game or mod animation */
    bool8 isSprite;
    int anim;
    int spaceWidth;
    u16 *frame;
    s16 *offX, *offY;
    u16 *glyphW, *glyphH;
    /* glyph-list sprite font: every glyph names its own animation and variant */
    int *glyphAnim;
    u16 *glyphVariant;
    s16 *padX, *padY; /* where the glyph is drawn, relative to the pen */
} UiFont;

static inline int FontGlyphAnim(const UiFont *f, int g) { return (f->glyphAnim != NULL) ? f->glyphAnim[g] : f->anim; }
static inline int FontGlyphVariant(const UiFont *f, int g) { return (f->glyphVariant != NULL) ? f->glyphVariant[g] : g; }

static Canvas sCanvas;
static u16 *sScratch;
static size_t sScratchPixels;

/* ============================== Canvas ============================== */

void ModLuaUi_BeginCanvas(u16 *fb, int w, int h)
{
    sCanvas.fb = fb;
    sCanvas.w = w;
    sCanvas.h = h;
    sCanvas.clipX0 = 0;
    sCanvas.clipY0 = 0;
    sCanvas.clipX1 = w;
    sCanvas.clipY1 = h;
}

static inline void Plot(int x, int y, u16 color, u32 a)
{
    const Canvas *c = &sCanvas;
    if (x < c->clipX0 || x >= c->clipX1 || y < c->clipY0 || y >= c->clipY1) {
        return;
    }
    UiDraw_PutPxAlpha(c->fb, c->w, c->h, x, y, color, a);
}

static void FillRect(int x, int y, int w, int h, u16 color, u32 a)
{
    const Canvas *c = &sCanvas;
    int x0 = (x < c->clipX0) ? c->clipX0 : x;
    int y0 = (y < c->clipY0) ? c->clipY0 : y;
    int x1 = (x + w > c->clipX1) ? c->clipX1 : x + w;
    int y1 = (y + h > c->clipY1) ? c->clipY1 : y + h;
    for (int py = y0; py < y1; py++) {
        for (int px = x0; px < x1; px++) {
            Plot(px, py, color, a);
        }
    }
}

static u16 *Scratch(void)
{
    size_t need = (size_t)sCanvas.w * sCanvas.h;
    if (need > sScratchPixels) {
        u16 *grown = (u16 *)realloc(sScratch, need * sizeof(u16));
        if (grown == NULL) {
            return NULL;
        }
        sScratch = grown;
        sScratchPixels = need;
    }
    return sScratch;
}

/* Composites a rectangle of the scratch surface onto the canvas; tint >= 0 replaces its colours. */
static void CompositeScratchTint(int x0, int y0, int x1, int y1, u32 a, int tint);

static void CompositeScratch(int x0, int y0, int x1, int y1, u32 a) { CompositeScratchTint(x0, y0, x1, y1, a, -1); }

static void CompositeScratchTint(int x0, int y0, int x1, int y1, u32 a, int tint)
{
    const Canvas *c = &sCanvas;
    x0 = (x0 < c->clipX0) ? c->clipX0 : x0;
    y0 = (y0 < c->clipY0) ? c->clipY0 : y0;
    x1 = (x1 > c->clipX1) ? c->clipX1 : x1;
    y1 = (y1 > c->clipY1) ? c->clipY1 : y1;
    for (int y = y0; y < y1; y++) {
        const u16 *row = &sScratch[(size_t)y * c->w];
        for (int x = x0; x < x1; x++) {
            if (row[x] & UI_DRAW_OPAQUE) {
                Plot(x, y, (tint >= 0) ? (u16)tint : row[x], a);
            }
        }
    }
}

static void ClearScratchRows(int y0, int y1)
{
    y0 = (y0 < 0) ? 0 : y0;
    y1 = (y1 > sCanvas.h) ? sCanvas.h : y1;
    if (y1 > y0) {
        memset(&sScratch[(size_t)y0 * sCanvas.w], 0, (size_t)(y1 - y0) * sCanvas.w * sizeof(u16));
    }
}

/* ============================== Lua argument helpers ============================== */

extern void ModLuaApi_CheckHudScope(lua_State *L, int idx);

static void CheckCanvas(lua_State *L)
{
    ModLuaApi_CheckHudScope(L, 1);
    if (sCanvas.fb == NULL) {
        luaL_error(L, "the hud object is only valid inside the hud_render hook");
    }
}

static int IntArg(lua_State *L, int idx)
{
    lua_Number n = luaL_checknumber(L, idx);
    if (n < -32768) {
        return -32768;
    }
    if (n > 32767) {
        return 32767;
    }
    return (int)floor(n);
}

static u16 ColorArg(lua_State *L, int idx) { return (u16)(luaL_checkinteger(L, idx) & 0x7FFF); }

static u32 AlphaOpt(lua_State *L, int idx)
{
    if (lua_isnoneornil(L, idx)) {
        return 255;
    }
    lua_Number n = luaL_checknumber(L, idx);
    return (n <= 0) ? 0 : (n >= 255) ? 255 : (u32)n;
}

static bool32 OptField(lua_State *L, int tbl, const char *name)
{
    if (!lua_istable(L, tbl)) {
        return FALSE;
    }
    lua_getfield(L, tbl, name);
    if (lua_isnil(L, -1)) {
        lua_pop(L, 1);
        return FALSE;
    }
    return TRUE; /* value left on the stack */
}

static int OptInt(lua_State *L, int tbl, const char *name, int def)
{
    if (!OptField(L, tbl, name)) {
        return def;
    }
    if (!lua_isnumber(L, -1)) {
        luaL_error(L, "option '%s' must be a number", name);
    }
    int v = (int)floor(lua_tonumber(L, -1));
    lua_pop(L, 1);
    return v;
}

static lua_Number OptNum(lua_State *L, int tbl, const char *name, lua_Number def)
{
    if (!OptField(L, tbl, name)) {
        return def;
    }
    if (!lua_isnumber(L, -1)) {
        luaL_error(L, "option '%s' must be a number", name);
    }
    lua_Number v = lua_tonumber(L, -1);
    lua_pop(L, 1);
    return v;
}

static bool32 OptBool(lua_State *L, int tbl, const char *name)
{
    if (!OptField(L, tbl, name)) {
        return FALSE;
    }
    bool32 v = lua_toboolean(L, -1);
    lua_pop(L, 1);
    return v;
}

static bool32 OptBoolDef(lua_State *L, int tbl, const char *name, bool32 def)
{
    if (!OptField(L, tbl, name)) {
        return def;
    }
    bool32 v = lua_toboolean(L, -1);
    lua_pop(L, 1);
    return v;
}

/* ============================== Shapes ============================== */

static inline u16 LerpBgr555(u16 c0, u16 c1, float t, int x, int y, bool32 dither)
{
    static const float kBayer2x2[4] = { 0.125f, 0.625f, 0.875f, 0.375f };
    if (t <= 0.0f) {
        return (u16)(c0 & 0x7FFFu);
    }
    if (t >= 1.0f) {
        return (u16)(c1 & 0x7FFFu);
    }
    float bias = dither ? (kBayer2x2[((y & 1) << 1) | (x & 1)] - 0.5f) : 0.0f;
    float r = (float)(c0 & 31u) + ((float)(c1 & 31u) - (float)(c0 & 31u)) * t + bias;
    float g = (float)((c0 >> 5) & 31u) + ((float)((c1 >> 5) & 31u) - (float)((c0 >> 5) & 31u)) * t + bias;
    float b = (float)((c0 >> 10) & 31u) + ((float)((c1 >> 10) & 31u) - (float)((c0 >> 10) & 31u)) * t + bias;
    int ri = (int)(r + 0.5f);
    int gi = (int)(g + 0.5f);
    int bi = (int)(b + 0.5f);
    if (ri < 0) ri = 0;
    else if (ri > 31) ri = 31;
    if (gi < 0) gi = 0;
    else if (gi > 31) gi = 31;
    if (bi < 0) bi = 0;
    else if (bi > 31) bi = 31;
    return (u16)((u32)ri | ((u32)gi << 5) | ((u32)bi << 10));
}

static inline void PlotFast(u16 *fb, u8 *ap, int fbW, int fbH, int x, int y, u16 col, u32 alpha)
{
    if (alpha >= 255u) {
        size_t idx = (size_t)y * (size_t)fbW + (size_t)x;
        fb[idx] = (u16)(col | UI_DRAW_OPAQUE);
        if (ap != NULL) {
            ap[idx] = 255;
        }
    } else if (alpha > 0u) {
        UiDraw_PutPxAlpha(fb, fbW, fbH, x, y, col, alpha);
    }
}

/* hud:draw_gradient(x, y, w, h, color_top, color_bottom [, opts]) */
static int Hud_DrawGradient(lua_State *L)
{
    CheckCanvas(L);
    int x = IntArg(L, 2), y = IntArg(L, 3), w = IntArg(L, 4), h = IntArg(L, 5);
    u16 cTop = ColorArg(L, 6), cBot = ColorArg(L, 7);
    int o = 8;
    bool32 hasMid = FALSE;
    u16 cMid = cTop;
    float midT = 0.5f;
    bool32 horiz = FALSE;
    u32 alpha = 255u;
    bool32 dither = TRUE;

    if (!lua_isnoneornil(L, o)) {
        luaL_checktype(L, o, LUA_TTABLE);
        if (OptField(L, o, "color_mid")) {
            cMid = (u16)(luaL_checkinteger(L, -1) & 0x7FFF);
            lua_pop(L, 1);
            hasMid = TRUE;
        }
        midT = (float)OptNum(L, o, "mid_t", 0.5);
        if (midT < 0.001f) midT = 0.001f;
        if (midT > 0.999f) midT = 0.999f;
        horiz = OptBool(L, o, "horizontal");
        int a = OptInt(L, o, "alpha", 255);
        alpha = (a < 0) ? 0u : (a > 255) ? 255u : (u32)a;
        dither = OptBoolDef(L, o, "dither", TRUE);
    }
    if (w <= 0 || h <= 0 || alpha == 0u) {
        return 0;
    }

    const Canvas *c = &sCanvas;
    int x0 = (x < c->clipX0) ? c->clipX0 : x;
    int y0 = (y < c->clipY0) ? c->clipY0 : y;
    int x1 = (x + w > c->clipX1) ? c->clipX1 : x + w;
    int y1 = (y + h > c->clipY1) ? c->clipY1 : y + h;
    if (x0 >= x1 || y0 >= y1) {
        return 0;
    }

    u16 *fb = c->fb;
    u8 *ap = UiDraw_AlphaPlaneFor(fb);
    float invSpan = horiz ? ((w > 1) ? (1.0f / (float)(w - 1)) : 0.0f)
                          : ((h > 1) ? (1.0f / (float)(h - 1)) : 0.0f);

    for (int py = y0; py < y1; py++) {
        if (!horiz) {
            float t = (float)(py - y) * invSpan;
            u16 ca = cTop, cb = cBot;
            float lt = t;
            if (hasMid) {
                if (t < midT) {
                    cb = cMid;
                    lt = t / midT;
                } else {
                    ca = cMid;
                    lt = (t - midT) / (1.0f - midT);
                }
            }
            if (!dither) {
                u16 col = LerpBgr555(ca, cb, lt, 0, py, FALSE);
                for (int px = x0; px < x1; px++) {
                    PlotFast(fb, ap, c->w, c->h, px, py, col, alpha);
                }
            } else {
                u16 col0 = LerpBgr555(ca, cb, lt, 0, py, TRUE);
                u16 col1 = LerpBgr555(ca, cb, lt, 1, py, TRUE);
                for (int px = x0; px < x1; px++) {
                    PlotFast(fb, ap, c->w, c->h, px, py, (px & 1) ? col1 : col0, alpha);
                }
            }
        } else {
            for (int px = x0; px < x1; px++) {
                float t = (float)(px - x) * invSpan;
                u16 ca = cTop, cb = cBot;
                float lt = t;
                if (hasMid) {
                    if (t < midT) {
                        cb = cMid;
                        lt = t / midT;
                    } else {
                        ca = cMid;
                        lt = (t - midT) / (1.0f - midT);
                    }
                }
                u16 col = LerpBgr555(ca, cb, lt, px, py, dither);
                PlotFast(fb, ap, c->w, c->h, px, py, col, alpha);
            }
        }
    }
    return 0;
}

/* hud:fill_ellipse(cx, cy, rx, ry, color [, alpha]) */
static int Hud_FillEllipse(lua_State *L)
{
    CheckCanvas(L);
    float cx = (float)luaL_checknumber(L, 2);
    float cy = (float)luaL_checknumber(L, 3);
    float rx = (float)luaL_checknumber(L, 4);
    float ry = (float)luaL_checknumber(L, 5);
    u16 color = ColorArg(L, 6);
    u32 alpha = AlphaOpt(L, 7);
    if (rx <= 0.0f || ry <= 0.0f || alpha == 0u) {
        return 0;
    }

    const Canvas *c = &sCanvas;
    int y0 = (int)floorf(cy - ry);
    int y1 = (int)ceilf(cy + ry);
    if (y0 < c->clipY0) y0 = c->clipY0;
    if (y1 > c->clipY1) y1 = c->clipY1;

    u16 *fb = c->fb;
    u8 *ap = UiDraw_AlphaPlaneFor(fb);
    float invRy = 1.0f / ry;

    for (int py = y0; py < y1; py++) {
        float ny = ((float)py + 0.5f - cy) * invRy;
        float rem = 1.0f - ny * ny;
        if (rem < 0.0f) {
            continue;
        }
        float halfW = rx * sqrtf(rem);
        int x0 = (int)ceilf(cx - halfW - 0.5f);
        int x1 = (int)floorf(cx + halfW - 0.5f) + 1;
        if (x0 < c->clipX0) x0 = c->clipX0;
        if (x1 > c->clipX1) x1 = c->clipX1;
        for (int px = x0; px < x1; px++) {
            PlotFast(fb, ap, c->w, c->h, px, py, color, alpha);
        }
    }
    return 0;
}

/*
 * Generic 1:1 native-pixel 3D curved-sphere / flat perspective plane renderer & matching projector.
 * Both `hud:draw_curved_plane(opts)` and `sa3.ui.project_curved_plane(wx, wy, opts [, wz])` share
 * `CurvedPlaneParams` so sprite projections stay locked to exact grid coordinates at any aspect ratio.
 */
typedef struct {
    int x, y, w, h;
    float camX, camY;
    float fx, fy, rx, ry;
    float radius;     /* > 0: 3D sphere radius in world units; <= 0: flat perspective plane */
    float camHeight;  /* camera elevation above surface in world units */
    float pitch;      /* downward camera pitch in radians */
    float cosP, sinP;
    float focalX, focalY;
    float centerX, horizonY;
    float tileScale;
    float tileOffX, tileOffY;
    u16 colorA, colorB;
    bool32 hasFar;
    u16 farColorA, farColorB;
    float farStart, farEnd;
    bool32 farStep;
    bool32 hasRim;
    u16 rimColor;
    float rimWidth;
    u32 rimAlpha;
    const UiImage *tex;
    float texScale;
    u32 alpha;
    bool32 dither;
} CurvedPlaneParams;

static void ParseCurvedPlaneOpts(lua_State *L, int tblIdx, int defW, int defH, CurvedPlaneParams *p)
{
    luaL_checktype(L, tblIdx, LUA_TTABLE);
    memset(p, 0, sizeof(*p));

    p->x = OptInt(L, tblIdx, "x", 0);
    p->y = OptInt(L, tblIdx, "y", 0);
    p->w = OptInt(L, tblIdx, "w", defW);
    p->h = OptInt(L, tblIdx, "h", defH);

    p->camX = (float)OptNum(L, tblIdx, "cam_x", 0.0);
    p->camY = (float)OptNum(L, tblIdx, "cam_y", 0.0);

    float yaw = (float)OptNum(L, tblIdx, "yaw", 0.0);
    p->fx = (float)OptNum(L, tblIdx, "fx", -sin((double)yaw));
    p->fy = (float)OptNum(L, tblIdx, "fy", -cos((double)yaw));
    p->rx = (float)OptNum(L, tblIdx, "rx",  cos((double)yaw));
    p->ry = (float)OptNum(L, tblIdx, "ry", -sin((double)yaw));

    p->radius = (float)OptNum(L, tblIdx, "radius", 12.0);
    if (p->radius < 0.0f) p->radius = 0.0f;

    p->camHeight = (float)OptNum(L, tblIdx, "cam_height", 2.2);
    if (p->camHeight < 0.05f) p->camHeight = 0.05f;

    p->pitch = (float)OptNum(L, tblIdx, "pitch", 0.36);
    p->cosP = cosf(p->pitch);
    p->sinP = sinf(p->pitch);

    double defFocal = (p->h > 0) ? (double)p->h : 160.0;
    double focal = OptNum(L, tblIdx, "focal", defFocal);
    p->focalX = (float)OptNum(L, tblIdx, "focal_x", focal);
    p->focalY = (float)OptNum(L, tblIdx, "focal_y", focal);
    if (p->focalX < 1.0f) p->focalX = 1.0f;
    if (p->focalY < 1.0f) p->focalY = 1.0f;

    p->centerX  = (float)OptNum(L, tblIdx, "center_x", (double)p->x + (double)p->w * 0.5);
    p->horizonY = (float)OptNum(L, tblIdx, "horizon_y", (double)p->y + (double)p->h * 0.25);

    p->tileScale = (float)OptNum(L, tblIdx, "tile_scale", 1.0);
    if (p->tileScale <= 0.0f) p->tileScale = 1.0f;
    p->tileOffX = (float)OptNum(L, tblIdx, "tile_offset_x", 0.5);
    p->tileOffY = (float)OptNum(L, tblIdx, "tile_offset_y", 0.5);

    p->colorA = (u16)(OptInt(L, tblIdx, "color_a", 0x7FFF) & 0x7FFF);
    p->colorB = (u16)(OptInt(L, tblIdx, "color_b", 0x0000) & 0x7FFF);

    if (OptField(L, tblIdx, "far_color_a")) {
        p->farColorA = (u16)(luaL_checkinteger(L, -1) & 0x7FFF);
        lua_pop(L, 1);
        p->hasFar = TRUE;
    } else {
        p->farColorA = p->colorA;
    }
    if (OptField(L, tblIdx, "far_color_b")) {
        p->farColorB = (u16)(luaL_checkinteger(L, -1) & 0x7FFF);
        lua_pop(L, 1);
        p->hasFar = TRUE;
    } else {
        p->farColorB = p->colorB;
    }
    p->farStart = (float)OptNum(L, tblIdx, "far_start", 6.0);
    p->farEnd   = (float)OptNum(L, tblIdx, "far_end", 10.5);
    p->farStep  = OptBool(L, tblIdx, "far_step");

    if (OptField(L, tblIdx, "rim_color")) {
        p->rimColor = (u16)(luaL_checkinteger(L, -1) & 0x7FFF);
        lua_pop(L, 1);
        p->hasRim = TRUE;
    }
    p->rimWidth = (float)OptNum(L, tblIdx, "rim_width", 0.065);
    if (p->rimWidth < 0.001f) p->rimWidth = 0.001f;
    int ra = OptInt(L, tblIdx, "rim_alpha", 220);
    p->rimAlpha = (ra < 0) ? 0u : (ra > 255) ? 255u : (u32)ra;

    if (OptField(L, tblIdx, "texture")) {
        p->tex = (const UiImage *)luaL_checkudata(L, -1, MT_IMAGE);
        lua_pop(L, 1);
    }
    p->texScale = (float)OptNum(L, tblIdx, "tex_scale", 1.0);
    if (p->texScale <= 0.0f) p->texScale = 1.0f;

    int a = OptInt(L, tblIdx, "alpha", 255);
    p->alpha = (a < 0) ? 0u : (a > 255) ? 255u : (u32)a;
    p->dither = OptBoolDef(L, tblIdx, "dither", TRUE);
}

static bool32 ProjectCurvedPlanePoint(const CurvedPlaneParams *p, float wx, float wy, float wz,
                                      float *outSx, float *outSy, float *outScale, float *outDepth)
{
    float dwx = wx - p->camX;
    float dwy = wy - p->camY;
    float u = dwx * p->rx + dwy * p->ry;
    float v = dwx * p->fx + dwy * p->fy;
    float px, py, pz;

    if (p->radius > 0.0f) {
        float R = p->radius;
        float oY = R + p->camHeight;
        float d = sqrtf(u * u + v * v);
        float ang = d / R;
        /* Horizon occlusion: hide points rotated past the geometric limb of the sphere. */
        float cosHor = R / oY;
        if (cosHor > 1.0f) cosHor = 1.0f;
        float maxAng = acosf(cosHor);
        if (wz > 0.0f) {
            float cosElev = R / (R + wz);
            if (cosElev > 1.0f) cosElev = 1.0f;
            maxAng += acosf(cosElev);
        }
        if (ang > maxAng) {
            return FALSE;
        }
        float Rp = R + wz;
        float ca = cosf(ang);
        if (d > 1e-6f) {
            float sa = sinf(ang) / d;
            px = Rp * u * sa;
            pz = Rp * v * sa;
        } else {
            px = 0.0f;
            pz = 0.0f;
        }
        py = Rp * ca - oY;
    } else {
        px = u;
        py = wz - p->camHeight;
        pz = v;
    }

    float xc = px;
    float yc =  py * p->cosP + pz * p->sinP;
    float zc = -py * p->sinP + pz * p->cosP;
    if (zc <= 0.05f) {
        return FALSE;
    }

    *outSx = p->centerX + p->focalX * (xc / zc);
    *outSy = p->horizonY - p->focalY * (yc / zc);
    *outScale = p->focalY / zc;
    *outDepth = zc;
    return TRUE;
}

/* hud:draw_curved_plane(opts) */
static int Hud_DrawCurvedPlane(lua_State *L)
{
    CheckCanvas(L);
    const Canvas *c = &sCanvas;
    CurvedPlaneParams p;
    ParseCurvedPlaneOpts(L, 2, c->w, c->h, &p);

    if (p.w <= 0 || p.h <= 0 || p.alpha == 0u) {
        return 0;
    }

    int x0 = (p.x < c->clipX0) ? c->clipX0 : p.x;
    int y0 = (p.y < c->clipY0) ? c->clipY0 : p.y;
    int x1 = (p.x + p.w > c->clipX1) ? c->clipX1 : p.x + p.w;
    int y1 = (p.y + p.h > c->clipY1) ? c->clipY1 : p.y + p.h;
    if (x0 >= x1 || y0 >= y1) {
        return 0;
    }

    u16 *fb = c->fb;
    u8 *ap = UiDraw_AlphaPlaneFor(fb);
    float invFocalX = 1.0f / p.focalX;
    float invFocalY = 1.0f / p.focalY;
    float invFarSpan = (p.farEnd > p.farStart + 1e-4f) ? (1.0f / (p.farEnd - p.farStart)) : 0.0f;
    bool32 hasTex = (p.tex != NULL && p.tex->pixels != NULL && p.tex->w > 0 && p.tex->h > 0);

    if (p.radius > 0.0f) {
        float R = p.radius;
        float invR = 1.0f / R;
        float oY = R + p.camHeight;
        float oY2 = oY * oY;
        float cConst = p.camHeight * (2.0f * R + p.camHeight);
        float invRimW = 1.0f / p.rimWidth;

        for (int py = y0; py < y1; py++) {
            float dcy = -((float)py + 0.5f - p.horizonY) * invFocalY;
            float dy = dcy * p.cosP - p.sinP;
            float dz = dcy * p.sinP + p.cosP;
            if (dy >= -1e-6f) {
                continue;
            }
            float dyzSq = dy * dy + dz * dz;
            /* Exact scanline intersection span of the sphere silhouette: dx^2 <= (oY^2 * dy^2)/cConst - dyzSq */
            float maxDxSq = (oY2 * dy * dy) / cConst - dyzSq;
            if (maxDxSq < 0.0f) {
                continue;
            }
            float maxDx = sqrtf(maxDxSq);
            int sx0 = (int)floorf(p.centerX - maxDx * p.focalX);
            int sx1 = (int)ceilf(p.centerX + maxDx * p.focalX);
            if (sx0 < x0) sx0 = x0;
            if (sx1 > x1) sx1 = x1;

            for (int px = sx0; px < sx1; px++) {
                float dx = ((float)px + 0.5f - p.centerX) * invFocalX;
                float invLen = 1.0f / sqrtf(dx * dx + dyzSq);
                float b = oY * (dy * invLen);
                float disc = b * b - cConst;
                if (disc < 0.0f) {
                    continue;
                }
                float sDisc = sqrtf(disc);
                float t = -b - sDisc;
                if (t <= 0.0f) {
                    continue;
                }
                float tInv = t * invLen;
                float hitX = dx * tInv;
                float hitY = oY + dy * tInv;
                float hitZ = dz * tInv;
                float rXz = sqrtf(hitX * hitX + hitZ * hitZ);
                float ang = atan2f(rXz, hitY);
                float geoDist = R * ang;
                float u, v;
                if (rXz > 1e-6f) {
                    float s = geoDist / rXz;
                    u = hitX * s;
                    v = hitZ * s;
                } else {
                    u = 0.0f;
                    v = 0.0f;
                }
                float wx = p.camX + v * p.fx + u * p.rx;
                float wy = p.camY + v * p.fy + u * p.ry;

                u16 col;
                u32 pxAlpha = p.alpha;
                if (hasTex) {
                    float tu = (wx * p.texScale) - floorf(wx * p.texScale);
                    float tv = (wy * p.texScale) - floorf(wy * p.texScale);
                    int ix = (int)(tu * (float)p.tex->w);
                    int iy = (int)(tv * (float)p.tex->h);
                    if (ix >= p.tex->w) ix = p.tex->w - 1;
                    if (iy >= p.tex->h) iy = p.tex->h - 1;
                    size_t ti = (size_t)iy * (size_t)p.tex->w + (size_t)ix;
                    col = p.tex->pixels[ti];
                    pxAlpha = (p.tex->alpha[ti] * p.alpha + 127u) / 255u;
                    if (pxAlpha == 0u) {
                        continue;
                    }
                } else {
                    int gx = (int)floorf(wx * p.tileScale + p.tileOffX);
                    int gy = (int)floorf(wy * p.tileScale + p.tileOffY);
                    int parity = (gx + gy) & 1;
                    u16 nearC = (parity == 0) ? p.colorA : p.colorB;
                    if (p.hasFar && geoDist > p.farStart) {
                        u16 farC = (parity == 0) ? p.farColorA : p.farColorB;
                        if (p.farStep || invFarSpan <= 0.0f) {
                            col = farC;
                        } else {
                            float ft = (geoDist - p.farStart) * invFarSpan;
                            col = LerpBgr555(nearC, farC, ft, px, py, p.dither);
                        }
                    } else {
                        col = nearC;
                    }
                }

                if (p.hasRim) {
                    float limb = sDisc * invR;
                    if (limb < p.rimWidth) {
                        float rt = (1.0f - limb * invRimW) * ((float)p.rimAlpha / 255.0f);
                        col = LerpBgr555(col, p.rimColor, rt, px, py, p.dither);
                    }
                }

                PlotFast(fb, ap, c->w, c->h, px, py, col, pxAlpha);
            }
        }
    } else {
        /* Infinite flat perspective (Mode-7 style) plane at y = 0 */
        for (int py = y0; py < y1; py++) {
            float dcy = -((float)py + 0.5f - p.horizonY) * invFocalY;
            float dy = dcy * p.cosP - p.sinP;
            float dz = dcy * p.sinP + p.cosP;
            if (dy >= -1e-4f) {
                continue;
            }
            float t = -p.camHeight / dy;
            if (t <= 0.0f) {
                continue;
            }
            float v = t * dz;
            if (v < 0.0f) {
                continue;
            }
            float uStep = t * invFocalX;
            float u = (((float)x0 + 0.5f - p.centerX) * invFocalX) * t;
            float baseWx = p.camX + v * p.fx;
            float baseWy = p.camY + v * p.fy;

            for (int px = x0; px < x1; px++, u += uStep) {
                float wx = baseWx + u * p.rx;
                float wy = baseWy + u * p.ry;
                float dist = sqrtf(u * u + v * v);
                u16 col;
                u32 pxAlpha = p.alpha;
                if (hasTex) {
                    float tu = (wx * p.texScale) - floorf(wx * p.texScale);
                    float tv = (wy * p.texScale) - floorf(wy * p.texScale);
                    int ix = (int)(tu * (float)p.tex->w);
                    int iy = (int)(tv * (float)p.tex->h);
                    if (ix >= p.tex->w) ix = p.tex->w - 1;
                    if (iy >= p.tex->h) iy = p.tex->h - 1;
                    size_t ti = (size_t)iy * (size_t)p.tex->w + (size_t)ix;
                    col = p.tex->pixels[ti];
                    pxAlpha = (p.tex->alpha[ti] * p.alpha + 127u) / 255u;
                    if (pxAlpha == 0u) {
                        continue;
                    }
                } else {
                    int gx = (int)floorf(wx * p.tileScale + p.tileOffX);
                    int gy = (int)floorf(wy * p.tileScale + p.tileOffY);
                    int parity = (gx + gy) & 1;
                    u16 nearC = (parity == 0) ? p.colorA : p.colorB;
                    if (p.hasFar && dist > p.farStart) {
                        u16 farC = (parity == 0) ? p.farColorA : p.farColorB;
                        if (p.farStep || invFarSpan <= 0.0f) {
                            col = farC;
                        } else {
                            float ft = (dist - p.farStart) * invFarSpan;
                            col = LerpBgr555(nearC, farC, ft, px, py, p.dither);
                        }
                    } else {
                        col = nearC;
                    }
                }
                PlotFast(fb, ap, c->w, c->h, px, py, col, pxAlpha);
            }
        }
    }
    return 0;
}

/* sa3.ui.project_curved_plane(wx, wy, opts [, wz]) -> sx, sy, scale, depth (or nil) */
static int Ui_ProjectCurvedPlane(lua_State *L)
{
    float wx = (float)luaL_checknumber(L, 1);
    float wy = (float)luaL_checknumber(L, 2);
    int defW = (sCanvas.w > 0) ? sCanvas.w : (int)gDisplayWidth;
    int defH = (sCanvas.h > 0) ? sCanvas.h : (int)gDisplayHeight;
    CurvedPlaneParams p;
    ParseCurvedPlaneOpts(L, 3, defW, defH, &p);
    float wz = (float)luaL_optnumber(L, 4, 0.0);

    float sx, sy, scale, depth;
    if (!ProjectCurvedPlanePoint(&p, wx, wy, wz, &sx, &sy, &scale, &depth)) {
        lua_pushnil(L);
        return 1;
    }
    lua_pushnumber(L, (lua_Number)sx);
    lua_pushnumber(L, (lua_Number)sy);
    lua_pushnumber(L, (lua_Number)scale);
    lua_pushnumber(L, (lua_Number)depth);
    return 4;
}

static int Hud_FillRect(lua_State *L)
{
    CheckCanvas(L);
    FillRect(IntArg(L, 2), IntArg(L, 3), IntArg(L, 4), IntArg(L, 5), ColorArg(L, 6), AlphaOpt(L, 7));
    return 0;
}

static int Hud_DrawRect(lua_State *L)
{
    CheckCanvas(L);
    int x = IntArg(L, 2), y = IntArg(L, 3), w = IntArg(L, 4), h = IntArg(L, 5);
    u16 color = ColorArg(L, 6);
    u32 a = AlphaOpt(L, 7);
    if (w <= 0 || h <= 0) {
        return 0;
    }
    FillRect(x, y, w, 1, color, a);
    if (h > 1) {
        FillRect(x, y + h - 1, w, 1, color, a);
    }
    if (h > 2) {
        FillRect(x, y + 1, 1, h - 2, color, a);
        if (w > 1) {
            FillRect(x + w - 1, y + 1, 1, h - 2, color, a);
        }
    }
    return 0;
}

static int Hud_DrawLine(lua_State *L)
{
    CheckCanvas(L);
    int x0 = IntArg(L, 2), y0 = IntArg(L, 3), x1 = IntArg(L, 4), y1 = IntArg(L, 5);
    u16 color = ColorArg(L, 6);
    u32 a = AlphaOpt(L, 7);
    int dx = abs(x1 - x0), sx = (x0 < x1) ? 1 : -1;
    int dy = -abs(y1 - y0), sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        Plot(x0, y0, color, a);
        if (x0 == x1 && y0 == y1) {
            break;
        }
        int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
    return 0;
}

static int Hud_DrawPixel(lua_State *L)
{
    CheckCanvas(L);
    Plot(IntArg(L, 2), IntArg(L, 3), ColorArg(L, 4), AlphaOpt(L, 5));
    return 0;
}

static int Hud_SetClip(lua_State *L)
{
    CheckCanvas(L);
    int x = IntArg(L, 2), y = IntArg(L, 3), w = IntArg(L, 4), h = IntArg(L, 5);
    int x1 = x + w, y1 = y + h;
    sCanvas.clipX0 = (x < 0) ? 0 : (x > sCanvas.w) ? sCanvas.w : x;
    sCanvas.clipY0 = (y < 0) ? 0 : (y > sCanvas.h) ? sCanvas.h : y;
    sCanvas.clipX1 = (x1 < sCanvas.clipX0) ? sCanvas.clipX0 : (x1 > sCanvas.w) ? sCanvas.w : x1;
    sCanvas.clipY1 = (y1 < sCanvas.clipY0) ? sCanvas.clipY0 : (y1 > sCanvas.h) ? sCanvas.h : y1;
    return 0;
}

static int Hud_ClearClip(lua_State *L)
{
    CheckCanvas(L);
    sCanvas.clipX0 = 0;
    sCanvas.clipY0 = 0;
    sCanvas.clipX1 = sCanvas.w;
    sCanvas.clipY1 = sCanvas.h;
    return 0;
}

/* ============================== Images ============================== */

static void FreeImage(UiImage *img)
{
    free(img->pixels);
    free(img->alpha);
    img->pixels = NULL;
    img->alpha = NULL;
}

/* Any PNG (palette, grey, RGB, with or without alpha) -> BGR555 + 8-bit alpha. */
static bool32 LoadPngRgba(const char *path, UiImage *out, char *err, size_t errSize)
{
    png_image png;
    memset(&png, 0, sizeof(png));
    png.version = PNG_IMAGE_VERSION;
    if (!png_image_begin_read_from_file(&png, path)) {
        snprintf(err, errSize, "%s", png.message);
        return FALSE;
    }
    if (png.width == 0 || png.height == 0 || png.width > UI_MAX_IMAGE_DIM || png.height > UI_MAX_IMAGE_DIM) {
        snprintf(err, errSize, "image is %ux%u; the limit is %dx%d", png.width, png.height, UI_MAX_IMAGE_DIM, UI_MAX_IMAGE_DIM);
        png_image_free(&png);
        return FALSE;
    }
    png.format = PNG_FORMAT_RGBA;
    size_t count = (size_t)png.width * png.height;
    u8 *rgba = (u8 *)malloc(count * 4);
    out->pixels = (u16 *)malloc(count * sizeof(u16));
    out->alpha = (u8 *)malloc(count);
    if (rgba == NULL || out->pixels == NULL || out->alpha == NULL) {
        snprintf(err, errSize, "out of memory");
        png_image_free(&png);
        free(rgba);
        FreeImage(out);
        return FALSE;
    }
    if (!png_image_finish_read(&png, NULL, rgba, 0, NULL)) {
        snprintf(err, errSize, "%s", png.message);
        png_image_free(&png);
        free(rgba);
        FreeImage(out);
        return FALSE;
    }
    for (size_t i = 0; i < count; i++) {
        out->pixels[i] = UI_DRAW_RGB(rgba[i * 4], rgba[i * 4 + 1], rgba[i * 4 + 2]);
        out->alpha[i] = rgba[i * 4 + 3];
    }
    out->w = (int)png.width;
    out->h = (int)png.height;
    free(rgba);
    return TRUE;
}

static bool32 LoadModImage(lua_State *L, const char *rel, UiImage *out)
{
    char path[1024];
    char err[128];
    int mod = ModLua_CurrentMod();
    if (mod < 0 || !ModLua_ResolveModPath(mod, rel, path, sizeof(path))) {
        luaL_error(L, "'%s' is not a path inside this mod", rel);
    }
    if (!LoadPngRgba(path, out, err, sizeof(err))) {
        luaL_error(L, "cannot load image '%s': %s", rel, err);
    }
    return TRUE;
}

static int Ui_LoadImage(lua_State *L)
{
    const char *rel = luaL_checkstring(L, 1);
    UiImage *img = (UiImage *)lua_newuserdatauv(L, sizeof(UiImage), 0);
    memset(img, 0, sizeof(*img));
    luaL_setmetatable(L, MT_IMAGE); /* before loading: __gc then owns whatever was allocated */
    LoadModImage(L, rel, img);
    return 1;
}

static int Image_Gc(lua_State *L)
{
    FreeImage((UiImage *)luaL_checkudata(L, 1, MT_IMAGE));
    return 0;
}

static int Image_Index(lua_State *L)
{
    UiImage *img = (UiImage *)luaL_checkudata(L, 1, MT_IMAGE);
    const char *k = luaL_checkstring(L, 2);
    if (strcmp(k, "width") == 0) {
        lua_pushinteger(L, img->w);
    } else if (strcmp(k, "height") == 0) {
        lua_pushinteger(L, img->h);
    } else {
        lua_pushnil(L);
    }
    return 1;
}

/*
 * Draws the source rectangle of an image scaled to dw x dh (nearest neighbour).
 * tint >= 0 replaces the image's colours (its alpha is kept): how bitmap fonts get coloured.
 */
static void BlitImage(const UiImage *img, int sx, int sy, int sw, int sh, int dx, int dy, int dw, int dh, bool32 flipX, bool32 flipY, u32 alpha,
                      int tint)
{
    if (img->pixels == NULL || sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0) {
        return;
    }
    const Canvas *c = &sCanvas;
    int x0 = (dx < c->clipX0) ? c->clipX0 : dx;
    int y0 = (dy < c->clipY0) ? c->clipY0 : dy;
    int x1 = (dx + dw > c->clipX1) ? c->clipX1 : dx + dw;
    int y1 = (dy + dh > c->clipY1) ? c->clipY1 : dy + dh;
    for (int y = y0; y < y1; y++) {
        int v = (int)(((long long)(y - dy) * sh) / dh);
        if (flipY) {
            v = sh - 1 - v;
        }
        int srcY = sy + v;
        if (srcY < 0 || srcY >= img->h) {
            continue;
        }
        for (int x = x0; x < x1; x++) {
            int u = (int)(((long long)(x - dx) * sw) / dw);
            if (flipX) {
                u = sw - 1 - u;
            }
            int srcX = sx + u;
            if (srcX < 0 || srcX >= img->w) {
                continue;
            }
            size_t si = (size_t)srcY * img->w + srcX;
            u32 a = (img->alpha[si] * alpha + 127) / 255;
            if (a == 0u) {
                continue;
            }
            Plot(x, y, (tint >= 0) ? (u16)tint : img->pixels[si], a);
        }
    }
}

/* hud:draw_image(image, x, y [, opts]) */
static int Hud_DrawImage(lua_State *L)
{
    CheckCanvas(L);
    const UiImage *img = (const UiImage *)luaL_checkudata(L, 2, MT_IMAGE);
    int x = IntArg(L, 3), y = IntArg(L, 4);
    int o = 5;
    if (!lua_isnoneornil(L, o)) {
        luaL_checktype(L, o, LUA_TTABLE);
    }
    int sx = OptInt(L, o, "src_x", 0);
    int sy = OptInt(L, o, "src_y", 0);
    int sw = OptInt(L, o, "src_w", img->w - sx);
    int sh = OptInt(L, o, "src_h", img->h - sy);
    lua_Number scale = OptNum(L, o, "scale", 1.0);
    if (scale <= 0 || scale > 64) {
        return luaL_error(L, "option 'scale' must be greater than 0 and at most 64");
    }
    int dw = OptInt(L, o, "w", (int)lround(sw * scale));
    int dh = OptInt(L, o, "h", (int)lround(sh * scale));
    u32 alpha = (u32)OptInt(L, o, "alpha", 255);
    alpha = (alpha > 255) ? 255 : alpha;
    int tint = OptInt(L, o, "tint", -1);
    BlitImage(img, sx, sy, sw, sh, x, y, dw, dh, OptBool(L, o, "flip_x"), OptBool(L, o, "flip_y"), alpha, (tint >= 0) ? (tint & 0x7FFF) : -1);
    return 0;
}

/*
 * hud:draw_sprite(id, frame, x, y [, alpha])
 * hud:draw_sprite(id, frame, x, y, { variant =, alpha =, flip_x = })
 * One frame of any game or mod animation, with the frame's anchor at x/y.
 */
static int Hud_DrawSprite(lua_State *L)
{
    CheckCanvas(L);
    const char *animId = luaL_checkstring(L, 2);
    int anim = SpriteStore_FindAnim(animId);
    int frame = (int)luaL_checkinteger(L, 3);
    int x = IntArg(L, 4), y = IntArg(L, 5);
    int variant = 0;
    u32 a = 255;
    bool32 flipX = FALSE;
    if (lua_istable(L, 6)) {
        variant = OptInt(L, 6, "variant", 0);
        int alpha = OptInt(L, 6, "alpha", 255);
        a = (alpha < 0) ? 0 : (alpha > 255) ? 255 : (u32)alpha;
        flipX = OptBool(L, 6, "flip_x");
    } else {
        a = AlphaOpt(L, 6);
    }
    if (anim < 0 || ModSprite_VariantCount(anim) <= 0) {
        return luaL_error(L, "hud:draw_sprite: there is no animation '%s'", animId);
    }
    if (variant < 0 || variant >= ModSprite_VariantCount(anim)) {
        return luaL_error(L, "hud:draw_sprite: animation '%s' has no variant %d", animId, variant);
    }
    luaL_argcheck(L, frame >= 0, 3, "frame must be 0 or more");
    if (Scratch() == NULL) {
        return luaL_error(L, "out of memory");
    }
    ClearScratchRows(0, sCanvas.h);
    ModSprite_BlitFrameVariantEx(sScratch, sCanvas.w, sCanvas.h, x, y, anim, variant, frame, flipX, UI_DRAW_OPAQUE);
    CompositeScratch(0, 0, sCanvas.w, sCanvas.h, a);
    return 0;
}

/* ============================== Fonts & text ============================== */

/* The length of the UTF-8 character at s[0] (at most `left` bytes); 1 for a byte that does not
 * start a whole one (read as that byte's code, so Latin-1 text still shows). */
static size_t CodeLen(const char *s, size_t left)
{
    u8 c = (u8)s[0];
    size_t len = (c < 0x80) ? 1 : ((c & 0xE0) == 0xC0) ? 2 : ((c & 0xF0) == 0xE0) ? 3 : ((c & 0xF8) == 0xF0) ? 4 : 1;
    if (len > left) {
        return 1;
    }
    for (size_t k = 1; k < len; k++) {
        if (((u8)s[k] & 0xC0) != 0x80) {
            return 1;
        }
    }
    return len;
}

/* The character code at s[*i], moving *i past it. */
static u32 NextCode(const char *s, size_t n, size_t *i)
{
    size_t len = CodeLen(s + *i, n - *i);
    const u8 *b = (const u8 *)s + *i;
    u32 c;
    *i += len;
    switch (len) {
        case 2: c = ((u32)(b[0] & 0x1F) << 6) | (b[1] & 0x3F); break;
        case 3: c = ((u32)(b[0] & 0x0F) << 12) | ((u32)(b[1] & 0x3F) << 6) | (b[2] & 0x3F); break;
        case 4: c = ((u32)(b[0] & 0x07) << 18) | ((u32)(b[1] & 0x3F) << 12) | ((u32)(b[2] & 0x3F) << 6) | (b[3] & 0x3F); break;
        default: c = b[0]; break;
    }
    return c;
}

/* The glyph of a character code, -1 when the font has none. */
static int GlyphOf(const UiFont *f, u32 code)
{
    u32 lo = 0, hi = f->codeCount;
    if (code > UI_FONT_MAX_CODE) {
        return -1;
    }
    while (lo < hi) {
        u32 mid = (lo + hi) / 2;
        if (f->codes[mid].code == code) {
            return f->codes[mid].glyph;
        }
        if (f->codes[mid].code < code) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return -1;
}

static void FreeFontTables(UiFont *f)
{
    free(f->codes);
    free(f->advance);
    free(f->frame);
    free(f->offX);
    free(f->offY);
    free(f->glyphW);
    free(f->glyphH);
    free(f->glyphAnim);
    free(f->glyphVariant);
    free(f->padX);
    free(f->padY);
    f->padX = f->padY = NULL;
    f->glyphAnim = NULL;
    f->glyphVariant = NULL;
    f->codes = NULL;
    f->advance = f->frame = f->glyphW = f->glyphH = NULL;
    f->offX = f->offY = NULL;
    f->codeCount = f->glyphCount = 0;
}

/* The font's tables for `glyphs` glyphs and up to `codes` character codes (zeroed). */
static void AllocFontTables(lua_State *L, UiFont *f, u32 glyphs, u32 codes, bool32 sprite)
{
    f->glyphCount = glyphs;
    f->codes = (struct UiFontCode *)calloc(codes ? codes : 1, sizeof(*f->codes));
    f->advance = (u16 *)calloc(glyphs ? glyphs : 1, sizeof(u16));
    if (sprite) {
        f->frame = (u16 *)calloc(glyphs ? glyphs : 1, sizeof(u16));
        f->offX = (s16 *)calloc(glyphs ? glyphs : 1, sizeof(s16));
        f->offY = (s16 *)calloc(glyphs ? glyphs : 1, sizeof(s16));
        f->glyphW = (u16 *)calloc(glyphs ? glyphs : 1, sizeof(u16));
        f->glyphH = (u16 *)calloc(glyphs ? glyphs : 1, sizeof(u16));
    }
    if (f->codes == NULL || f->advance == NULL
        || (sprite && (f->frame == NULL || f->offX == NULL || f->offY == NULL || f->glyphW == NULL || f->glyphH == NULL))) {
        luaL_error(L, "out of memory for a font of %u glyphs", (unsigned)glyphs);
    }
}

static int CompareCodes(const void *a, const void *b)
{
    const struct UiFontCode *x = (const struct UiFontCode *)a, *y = (const struct UiFontCode *)b;
    if (x->code != y->code) {
        return (x->code > y->code) - (x->code < y->code);
    }
    return (x->glyph > y->glyph) - (x->glyph < y->glyph);
}

/* Character `code` is drawn with glyph `glyph` (the later of two for one code wins, as before). */
static void MapCode(UiFont *f, u32 code, u32 glyph)
{
    if (code <= UI_FONT_MAX_CODE) {
        f->codes[f->codeCount].code = (u16)code;
        f->codes[f->codeCount].glyph = (u16)glyph;
        f->codeCount++;
    }
}

/* Sorts the codes; for a code given twice, the later glyph stays (glyphs are given in rising
 * order, so it is the larger one). */
static void FinishCodes(UiFont *f)
{
    u32 out = 0;
    qsort(f->codes, f->codeCount, sizeof(*f->codes), CompareCodes);
    for (u32 i = 0; i < f->codeCount; i++) {
        if (out > 0 && f->codes[out - 1].code == f->codes[i].code) {
            f->codes[out - 1] = f->codes[i];
        } else {
            f->codes[out++] = f->codes[i];
        }
    }
    f->codeCount = out;
}

/* sa3.ui.load_font(path, { cell_w =, cell_h =, chars =, first =, spacing =, line_height =, monospace = }) */
static int Ui_LoadFont(lua_State *L)
{
    const char *rel = luaL_checkstring(L, 1);
    luaL_checktype(L, 2, LUA_TTABLE);
    UiFont *font = (UiFont *)lua_newuserdatauv(L, sizeof(UiFont), 0);
    memset(font, 0, sizeof(*font));
    luaL_setmetatable(L, MT_FONT);
    LoadModImage(L, rel, &font->img);

    font->cellW = OptInt(L, 2, "cell_w", 0);
    font->cellH = OptInt(L, 2, "cell_h", 0);
    if (font->cellW < 1 || font->cellH < 1 || font->cellW > font->img.w || font->cellH > font->img.h) {
        return luaL_error(L, "font needs cell_w and cell_h (the size of one glyph cell), no larger than the image");
    }
    font->columns = font->img.w / font->cellW;
    int cells = font->columns * (font->img.h / font->cellH);
    font->spacing = OptInt(L, 2, "spacing", 1);
    font->lineHeight = OptInt(L, 2, "line_height", font->cellH + 1);
    font->spaceWidth = OptInt(L, 2, "space_width", (font->cellW + 1) / 2);
    bool32 mono = OptBool(L, 2, "monospace");

    /* the glyph table holds the cells a character uses: chars[i] (UTF-8, codes 0..65,535) is cell i,
     * or without chars, code first + i is cell i up to code 65,535 */
    if (OptField(L, 2, "chars")) {
        size_t n, i = 0;
        u32 count = 0;
        const char *chars = luaL_checklstring(L, -1, &n);
        while (i < n) {
            NextCode(chars, n, &i);
            count++;
        }
        if (count > (u32)cells) {
            count = (u32)cells;
        }
        if (count > UI_FONT_MAX_GLYPHS) {
            return luaL_error(L, "font: %u characters; a font has at most %d glyphs", (unsigned)count, UI_FONT_MAX_GLYPHS);
        }
        cells = (int)count;
        AllocFontTables(L, font, count, count, FALSE);
        i = 0;
        for (u32 g = 0; g < count; g++) {
            MapCode(font, NextCode(chars, n, &i), g);
        }
        lua_pop(L, 1);
    } else {
        int first = OptInt(L, 2, "first", 32);
        int start = (first < 0) ? -first : 0; /* the cells before code 0 are not characters */
        int last = cells;
        if (first > UI_FONT_MAX_CODE) {
            last = start;
        } else if (first + last - 1 > UI_FONT_MAX_CODE) {
            last = UI_FONT_MAX_CODE - first + 1;
        }
        if (last < start) {
            last = start;
        }
        cells = last;
        AllocFontTables(L, font, (u32)cells, (u32)(last - start), FALSE);
        for (int g = start; g < last; g++) {
            MapCode(font, (u32)(first + g), (u32)g);
        }
    }
    FinishCodes(font);
    /* proportional width: up to the right-most pixel of each glyph */
    for (int g = 0; g < cells; g++) {
        int gx = (g % font->columns) * font->cellW;
        int gy = (g / font->columns) * font->cellH;
        int right = -1;
        for (int y = 0; y < font->cellH; y++) {
            for (int x = font->cellW - 1; x > right; x--) {
                if (font->img.alpha[(size_t)(gy + y) * font->img.w + gx + x] >= 128) {
                    right = x;
                    break;
                }
            }
        }
        int width = mono ? font->cellW : (right < 0) ? font->spaceWidth : right + 1;
        int adv = width + font->spacing;
        font->advance[g] = (u16)((adv < 0) ? 0 : (adv > 0xFFFF) ? 0xFFFF : adv);
    }
    return 1;
}

/*
 * A font whose glyphs are the variants of an animation (how the game stores its own lettering).
 * chars[i] is drawn with variant first_variant + i.
 */
static int BuildSpriteFont(lua_State *L, int anim, const char *chars, size_t nChars, int firstVariant, int spacing, int spaceWidth,
                           int lineHeight)
{
    UiFont *font = (UiFont *)lua_newuserdatauv(L, sizeof(UiFont), 0);
    memset(font, 0, sizeof(*font));
    luaL_setmetatable(L, MT_FONT);
    font->isSprite = TRUE;
    font->anim = anim;
    font->spacing = spacing;
    int variants = ModSprite_VariantCount(anim);
    if (variants <= 0) {
        return luaL_error(L, "unknown animation id %d", anim);
    }
    /* the glyph table: one entry per variant of the animation; chars is UTF-8, codes 0..65,535 */
    u32 codes = 0;
    for (size_t k = 0; k < nChars; codes++) {
        NextCode(chars, nChars, &k);
    }
    AllocFontTables(L, font, (u32)variants, codes, TRUE);
    int found = 0;
    size_t at = 0;
    for (u32 i = 0; i < codes; i++) {
        u32 code = NextCode(chars, nChars, &at);
        int v = firstVariant + (int)i;
        int frame = 0;
        const SpriteFrame *f = NULL;
        if (v < 0 || v >= variants || code > UI_FONT_MAX_CODE || !ModSprite_VariantFirstFrame(anim, v, &frame, &f) || f == NULL) {
            continue; /* this character has no glyph */
        }
        struct {
            s16 offsetX, offsetY;
            u16 width, height;
        } dim = { f->originX, f->originY, f->width, f->height }; /* drawn origin-first: the glyph's top left lands on x */
        MapCode(font, code, (u32)v);
        font->frame[v] = (u16)frame;
        font->offX[v] = dim.offsetX;
        font->offY[v] = dim.offsetY;
        font->glyphW[v] = dim.width;
        font->glyphH[v] = dim.height;
        int adv = dim.width + spacing;
        font->advance[v] = (u16)((adv < 0) ? 0 : (adv > 0xFFFF) ? 0xFFFF : adv);
        if (dim.width > font->cellW) {
            font->cellW = dim.width;
        }
        if (dim.height > font->cellH) {
            font->cellH = dim.height;
        }
        found++;
    }
    if (found == 0) {
        return luaL_error(L, "animation '%s' has none of the requested glyph variants", SpriteStore_AnimName(anim));
    }
    FinishCodes(font);
    font->spaceWidth = (spaceWidth >= 0) ? spaceWidth : (font->cellW + 1) / 2;
    font->lineHeight = (lineHeight > 0) ? lineHeight : font->cellH + 1;
    return 1;
}

/*
 * sa3.ui.sprite_font({ glyphs = { { char =, anim =, variant =, advance =, offset_x =, offset_y = }, ... }, spacing =, space_width =, line_height = })
 * A font whose glyphs come from any number of animations: each entry draws one character with one
 * variant. advance defaults to the glyph's width plus spacing; offset_x / offset_y shift where it
 * is drawn.
 */
static int BuildGlyphListFont(lua_State *L, int listIdx)
{
    int spacing = OptInt(L, 1, "spacing", 0);
    int spaceWidth = OptInt(L, 1, "space_width", -1);
    int lineHeight = OptInt(L, 1, "line_height", 0);
    lua_Integer count = luaL_len(L, listIdx);
    if (count <= 0 || count > UI_FONT_MAX_CODE) {
        return luaL_error(L, "sprite_font: glyphs needs 1 to %d entries", UI_FONT_MAX_CODE);
    }
    UiFont *font = (UiFont *)lua_newuserdatauv(L, sizeof(UiFont), 0);
    memset(font, 0, sizeof(*font));
    luaL_setmetatable(L, MT_FONT);
    font->isSprite = TRUE;
    font->anim = -1;
    font->spacing = spacing;
    AllocFontTables(L, font, (u32)count, (u32)count, TRUE);
    font->glyphAnim = (int *)calloc((size_t)count, sizeof(int));
    font->glyphVariant = (u16 *)calloc((size_t)count, sizeof(u16));
    font->padX = (s16 *)calloc((size_t)count, sizeof(s16));
    font->padY = (s16 *)calloc((size_t)count, sizeof(s16));
    if (font->glyphAnim == NULL || font->glyphVariant == NULL || font->padX == NULL || font->padY == NULL) {
        return luaL_error(L, "out of memory for a font of %d glyphs", (int)count);
    }
    int found = 0;
    for (lua_Integer i = 1; i <= count; i++) {
        u32 g = (u32)(i - 1);
        lua_rawgeti(L, listIdx, i);
        if (!lua_istable(L, -1)) {
            return luaL_error(L, "sprite_font: glyphs[%d] is not a table", (int)i);
        }
        int ent = lua_gettop(L);
        size_t n = 0, at = 0;
        lua_getfield(L, ent, "char");
        const char *c = luaL_checklstring(L, -1, &n);
        u32 code = (n > 0) ? NextCode(c, n, &at) : 0;
        lua_getfield(L, ent, "anim");
        int anim = SpriteStore_FindAnim(luaL_checkstring(L, -1));
        int variant = OptInt(L, ent, "variant", 0);
        int frame = 0;
        const SpriteFrame *f = NULL;
        if (n == 0 || code > UI_FONT_MAX_CODE || anim < 0 || variant < 0 || variant > 0xFFFF
            || !ModSprite_VariantFirstFrame(anim, variant, &frame, &f) || f == NULL) {
            lua_settop(L, ent - 1);
            continue; /* this character has no glyph */
        }
        MapCode(font, code, g);
        font->glyphAnim[g] = anim;
        font->glyphVariant[g] = (u16)variant;
        font->frame[g] = (u16)frame;
        font->offX[g] = f->originX;
        font->padX[g] = (s16)OptInt(L, ent, "offset_x", 0);
        font->padY[g] = (s16)OptInt(L, ent, "offset_y", 0);
        font->offY[g] = f->originY;
        font->glyphW[g] = f->width;
        font->glyphH[g] = f->height;
        int adv = OptInt(L, ent, "advance", f->width + spacing);
        font->advance[g] = (u16)((adv < 0) ? 0 : (adv > 0xFFFF) ? 0xFFFF : adv);
        if (f->width > font->cellW) {
            font->cellW = f->width;
        }
        if (f->height > font->cellH) {
            font->cellH = f->height;
        }
        found++;
        lua_settop(L, ent - 1);
    }
    if (found == 0) {
        return luaL_error(L, "sprite_font: none of the glyphs name an existing animation variant");
    }
    FinishCodes(font);
    font->spaceWidth = (spaceWidth >= 0) ? spaceWidth : (font->cellW + 1) / 2;
    font->lineHeight = (lineHeight > 0) ? lineHeight : font->cellH + 1;
    return 1;
}

/* sa3.ui.sprite_font({ anim = id, chars =, first_variant = 0, spacing = 0, space_width =, line_height = }) */
static int Ui_SpriteFont(lua_State *L)
{
    luaL_checktype(L, 1, LUA_TTABLE);
    lua_getfield(L, 1, "glyphs");
    if (lua_istable(L, -1)) {
        return BuildGlyphListFont(L, lua_gettop(L));
    }
    lua_pop(L, 1);
    int anim = -1;
    if (OptField(L, 1, "anim")) {
        const char *id = luaL_checkstring(L, -1);
        anim = SpriteStore_FindAnim(id);
        if (anim < 0) {
            return luaL_error(L, "sprite_font: there is no animation '%s'", id);
        }
        lua_pop(L, 1);
    }
    if (!OptField(L, 1, "chars")) {
        return luaL_error(L, "sprite_font needs chars: the characters of the variants, in order");
    }
    size_t n;
    const char *chars = luaL_checklstring(L, -1, &n);
    return BuildSpriteFont(L, anim, chars, n, OptInt(L, 1, "first_variant", 0), OptInt(L, 1, "spacing", 0), OptInt(L, 1, "space_width", -1),
                           OptInt(L, 1, "line_height", 0));
}

/* sa3.ui.game_font(name): fonts that are in the game itself */
static int Ui_GameFont(lua_State *L)
{
    const char *name = luaL_checkstring(L, 1);
    if (strcmp(name, "ascii") == 0) {
        /* the HUD / results lettering: '!' .. '~', variant 1 onwards */
        char chars[ANIMATION_NUM_ASCII_CHARS + 1];
        for (int i = 0; i < ANIMATION_NUM_ASCII_CHARS; i++) {
            chars[i] = (char)(ANIMATION_ASCII_FIRST_CHAR + i);
        }
        return BuildSpriteFont(L, ANIMATION_ASCII, chars, ANIMATION_NUM_ASCII_CHARS, 1, 0, -1, 0);
    }
    return luaL_error(L, "unknown game font '%s' (available: \"ascii\")", name);
}

static int Font_Gc(lua_State *L)
{
    UiFont *font = (UiFont *)luaL_checkudata(L, 1, MT_FONT);
    FreeImage(&font->img);
    FreeFontTables(font);
    return 0;
}

/* font:has(char): whether the font has a glyph for this character */
static int Font_Has(lua_State *L)
{
    UiFont *font = (UiFont *)luaL_checkudata(L, 1, MT_FONT);
    size_t n, i = 0;
    const char *c = luaL_checklstring(L, 2, &n);
    u32 code = (n > 0) ? NextCode(c, n, &i) : 0;
    lua_pushboolean(L, n > 0 && i == n && GlyphOf(font, code) >= 0);
    return 1;
}

static int Font_Index(lua_State *L)
{
    UiFont *font = (UiFont *)luaL_checkudata(L, 1, MT_FONT);
    const char *k = luaL_checkstring(L, 2);
    if (strcmp(k, "height") == 0) {
        lua_pushinteger(L, font->cellH);
    } else if (strcmp(k, "has") == 0) {
        lua_pushcfunction(L, Font_Has);
    } else if (strcmp(k, "line_height") == 0) {
        lua_pushinteger(L, font->lineHeight);
    } else {
        lua_pushnil(L);
    }
    return 1;
}

static int LineHeight(const UiFont *font) { return (font != NULL) ? font->lineHeight : UI_DRAW_FONT_HEIGHT + 1; }

static int MeasureRun(const UiFont *font, const char *s, size_t n)
{
    if (font == NULL) {
        char buf[256];
        int total = 0;
        while (n > 0) {
            size_t part = (n < sizeof(buf) - 1) ? n : sizeof(buf) - 1;
            memcpy(buf, s, part);
            buf[part] = '\0';
            total += UiDraw_MeasureText(buf);
            s += part;
            n -= part;
        }
        return total;
    }
    int total = 0;
    for (size_t i = 0; i < n;) {
        int g = GlyphOf(font, NextCode(s, n, &i));
        total += (g >= 0) ? font->advance[g] : font->spaceWidth + font->spacing;
    }
    return total;
}

/*
 * Splits text into lines: at every '\n', and (wrap > 0) at the last space that keeps a line
 * within wrap pixels; a single word wider than wrap is broken where it must be.
 * Calls emit(start, length, lineIndex) per line; returns the line count.
 */
typedef void (*LineFn)(const char *s, size_t n, int line, void *ctx);

static int LayoutText(const UiFont *font, const char *text, int wrap, LineFn emit, void *ctx)
{
    int line = 0;
    const char *p = text;
    for (;;) {
        const char *end = p;
        const char *lastSpace = NULL;
        while (*end != '\0' && *end != '\n') {
            /* a font's text is UTF-8: a line breaks between whole characters */
            size_t len = (font != NULL) ? CodeLen(end, 4) : 1; /* stops at the text's end: NUL is no continuation byte */
            if (wrap > 0 && end > p && MeasureRun(font, p, (size_t)(end - p) + len) > wrap) {
                if (lastSpace != NULL) {
                    end = lastSpace;
                }
                break;
            }
            if (*end == ' ') {
                lastSpace = end;
            }
            end += len;
        }
        if (emit != NULL) {
            emit(p, (size_t)(end - p), line, ctx);
        }
        line++;
        if (*end == '\0') {
            break;
        }
        p = end;
        if (*p == '\n' || *p == ' ') {
            p++; /* the break character itself is not drawn */
        }
    }
    return line;
}

typedef struct {
    const UiFont *font;
    int maxWidth;
} MeasureCtx;

static void MeasureLine(const char *s, size_t n, int line, void *ctxv)
{
    MeasureCtx *ctx = (MeasureCtx *)ctxv;
    int w = MeasureRun(ctx->font, s, n);
    (void)line;
    if (w > ctx->maxWidth) {
        ctx->maxWidth = w;
    }
}

typedef struct {
    const UiFont *font;
    int x, y;
    int align; /* 0 left, 1 center, 2 right */
    int boxWidth;
    int color; /* -1: bitmap font keeps its own colours */
    bool32 outline;
    u16 outlineColor;
    u32 alpha;
} DrawCtx;

static void DrawLine(const char *s, size_t n, int line, void *ctxv)
{
    DrawCtx *ctx = (DrawCtx *)ctxv;
    int width = MeasureRun(ctx->font, s, n);
    int x = ctx->x;
    int y = ctx->y + line * LineHeight(ctx->font);
    if (ctx->align == 1) {
        x += (ctx->boxWidth - width) / 2;
    } else if (ctx->align == 2) {
        x += ctx->boxWidth - width;
    }
    if (n == 0 || y >= sCanvas.clipY1 || y + LineHeight(ctx->font) + 1 <= sCanvas.clipY0) {
        return;
    }
    if (ctx->font != NULL && ctx->font->isSprite) {
        const UiFont *f = ctx->font;
        if (Scratch() == NULL) {
            return;
        }
        for (size_t i = 0; i < n;) {
            int g = GlyphOf(f, NextCode(s, n, &i));
            if (g < 0) {
                x += f->spaceWidth + f->spacing;
                continue;
            }
            int gy = y + (f->cellH - f->glyphH[g]) + ((f->padY != NULL) ? f->padY[g] : 0); /* glyphs sit on a common baseline */
            int pen = x;
            x += (f->padX != NULL) ? f->padX[g] : 0;
            if (x < sCanvas.clipX1 && x + f->glyphW[g] > sCanvas.clipX0) {
                ClearScratchRows(gy - 1, gy + f->glyphH[g] + 1);
                ModSprite_BlitFrameVariant(sScratch, sCanvas.w, sCanvas.h, x + f->offX[g], gy + f->offY[g], FontGlyphAnim(f, g),
                                           FontGlyphVariant(f, g), f->frame[g], UI_DRAW_OPAQUE);
                if (ctx->outline) {
                    /* outline: the glyph's silhouette shifted by one pixel in four directions */
                    static const s8 kOff[4][2] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };
                    for (int k = 0; k < 4; k++) {
                        for (int py = gy; py < gy + f->glyphH[g]; py++) {
                            for (int px = x; px < x + f->glyphW[g]; px++) {
                                if (px >= 0 && py >= 0 && px < sCanvas.w && py < sCanvas.h
                                    && (sScratch[(size_t)py * sCanvas.w + px] & UI_DRAW_OPAQUE)) {
                                    Plot(px + kOff[k][0], py + kOff[k][1], ctx->outlineColor, ctx->alpha);
                                }
                            }
                        }
                    }
                }
                CompositeScratchTint(x, gy, x + f->glyphW[g], gy + f->glyphH[g], ctx->alpha, ctx->color);
            }
            x = pen;
            x += f->advance[g];
        }
        return;
    }
    if (ctx->font != NULL) {
        const UiFont *f = ctx->font;
        for (size_t i = 0; i < n;) {
            int g = GlyphOf(f, NextCode(s, n, &i));
            if (g < 0) {
                x += f->spaceWidth + f->spacing;
                continue;
            }
            int gx = (g % f->columns) * f->cellW;
            int gy = (g / f->columns) * f->cellH;
            if (ctx->outline) {
                static const s8 kOff[4][2] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };
                for (int k = 0; k < 4; k++) {
                    BlitImage(&f->img, gx, gy, f->cellW, f->cellH, x + kOff[k][0], y + kOff[k][1], f->cellW, f->cellH, FALSE, FALSE, ctx->alpha,
                              ctx->outlineColor);
                }
            }
            BlitImage(&f->img, gx, gy, f->cellW, f->cellH, x, y, f->cellW, f->cellH, FALSE, FALSE, ctx->alpha, ctx->color);
            x += f->advance[g];
        }
        return;
    }
    /* built-in game font: render the line into the scratch surface, then composite */
    if (Scratch() == NULL) {
        return;
    }
    ClearScratchRows(y - 1, y + UI_DRAW_FONT_HEIGHT + 1);
    char buf[256];
    int cx = x;
    u16 color = (u16)((ctx->color >= 0) ? ctx->color : 0x7FFF);
    while (n > 0) {
        size_t part = (n < sizeof(buf) - 1) ? n : sizeof(buf) - 1;
        memcpy(buf, s, part);
        buf[part] = '\0';
        UiDraw_Text(sScratch, sCanvas.w, sCanvas.h, cx, y, sCanvas.w, buf, color, color, ctx->outlineColor, ctx->outline != 0, UI_DRAW_OPAQUE);
        cx += UiDraw_MeasureText(buf);
        s += part;
        n -= part;
    }
    CompositeScratch(x - 1, y - 1, cx + 1, y + UI_DRAW_FONT_HEIGHT + 1, ctx->alpha);
}

/* ---------- system text: the engine's own menus, in the current language's font ---------- */

/* The font of the current language (sa3.languages: its `font`, else its fallback's), or NULL. */
static const UiFont *SystemFont(void)
{
    lua_State *L = ModLua_State();
    const UiFont *font = NULL;
    if (L != NULL && ModLanguages_PushField(L, "font")) {
        font = (const UiFont *)luaL_testudata(L, -1, MT_FONT);
        lua_pop(L, 1); /* the language's definition keeps it alive */
    }
    return font;
}

bool32 ModLuaUi_SystemTextMeasure(const char *str, int *outWidth)
{
    const UiFont *f = SystemFont();
    if (f == NULL || str == NULL) {
        return FALSE;
    }
    size_t n = strlen(str);
    int total = 0;
    for (size_t i = 0; i < n;) {
        u32 code = NextCode(str, n, &i);
        int g = GlyphOf(f, code);
        if (g >= 0) {
            total += f->advance[g];
        } else if (code > ' ' && code <= SA3_UI_FONT_LAST) {
            char one[2] = { (char)code, '\0' };
            total += UiDraw_MeasureText(one);
        } else {
            total += f->spaceWidth + f->spacing;
        }
    }
    *outWidth = total;
    return TRUE;
}

#define SYS_GLYPH_MAX 48

/* One glyph, recoloured like the built-in font: the colour that borders the glyph is its outline,
 * everything else its body. A glyph of many colours (a painted font) keeps its own. */
static void SystemGlyph(u16 *fb, int fbW, int fbH, int x, int y, const u16 *px, const u8 *al, int w, int h, int stride, u16 bodyTop,
                        u16 bodyBot, u16 outlineCol, bool drawOutline, u16 opaqueMask)
{
    u16 colors[4];
    int edge[4] = { 0, 0, 0, 0 };
    int nColors = 0;
    bool32 painted = FALSE;
    for (int py = 0; py < h && !painted; py++) {
        for (int pxx = 0; pxx < w; pxx++) {
            if (!al[py * stride + pxx]) {
                continue;
            }
            u16 c = px[py * stride + pxx] & 0x7FFF;
            int k = 0;
            while (k < nColors && colors[k] != c) {
                k++;
            }
            if (k == nColors) {
                if (nColors == 4) {
                    painted = TRUE;
                    break;
                }
                colors[nColors++] = c;
            }
            if (pxx == 0 || py == 0 || pxx == w - 1 || py == h - 1 || !al[py * stride + pxx - 1] || !al[py * stride + pxx + 1]
                || !al[(py - 1) * stride + pxx] || !al[(py + 1) * stride + pxx]) {
                edge[k]++;
            }
        }
    }
    int outlineIdx = -1;
    if (!painted && nColors >= 2) {
        outlineIdx = 0;
        for (int k = 1; k < nColors; k++) {
            if (edge[k] > edge[outlineIdx]) {
                outlineIdx = k;
            }
        }
    }
    for (int py = 0; py < h; py++) {
        for (int pxx = 0; pxx < w; pxx++) {
            if (!al[py * stride + pxx]) {
                continue;
            }
            u16 c = px[py * stride + pxx] & 0x7FFF;
            if (painted) {
                UiDraw_PutPx(fb, fbW, fbH, x + pxx, y + py, c, opaqueMask);
            } else if (outlineIdx >= 0 && c == colors[outlineIdx]) {
                if (drawOutline) {
                    UiDraw_PutPx(fb, fbW, fbH, x + pxx, y + py, outlineCol, opaqueMask);
                }
            } else {
                UiDraw_PutPx(fb, fbW, fbH, x + pxx, y + py, (py * 2 >= h) ? bodyBot : bodyTop, opaqueMask);
            }
        }
    }
}

bool32 ModLuaUi_SystemTextDraw(u16 *fb, int fbW, int fbH, int x, int y, int maxRightX, const char *str, u16 bodyTop, u16 bodyBot,
                               u16 outlineCol, bool32 drawOutline, u16 opaqueMask)
{
    const UiFont *f = SystemFont();
    if (f == NULL || str == NULL) {
        return FALSE;
    }
    static u16 tile[SYS_GLYPH_MAX * SYS_GLYPH_MAX];
    static u8 mask[SYS_GLYPH_MAX * SYS_GLYPH_MAX];
    size_t n = strlen(str);
    /* the menus lay out for the built-in font's height: centre this font's line on it */
    int top = y - (f->cellH - UI_DRAW_FONT_HEIGHT) / 2;
    for (size_t i = 0; i < n;) {
        u32 code = NextCode(str, n, &i);
        int g = GlyphOf(f, code);
        if (g < 0) {
            if (code > ' ' && code <= SA3_UI_FONT_LAST) {
                char one[2] = { (char)code, '\0' };
                int w = UiDraw_MeasureText(one);
                if (x + w > maxRightX) {
                    break;
                }
                UiDraw_Text(fb, fbW, fbH, x, y, maxRightX, one, bodyTop, bodyBot, outlineCol, drawOutline != 0, opaqueMask);
                x += w;
            } else {
                x += f->spaceWidth + f->spacing;
            }
            continue;
        }
        if (x + f->advance[g] > maxRightX) {
            break;
        }
        if (f->isSprite) {
            int w = f->glyphW[g], h = f->glyphH[g];
            if (w > 0 && h > 0 && w <= SYS_GLYPH_MAX && h <= SYS_GLYPH_MAX) {
                memset(tile, 0, sizeof(tile));
                ModSprite_BlitFrameVariant(tile, SYS_GLYPH_MAX, SYS_GLYPH_MAX, f->offX[g], f->offY[g], FontGlyphAnim(f, g),
                                           FontGlyphVariant(f, g), f->frame[g], UI_DRAW_OPAQUE);
                for (int k = 0; k < SYS_GLYPH_MAX * SYS_GLYPH_MAX; k++) {
                    mask[k] = (tile[k] & UI_DRAW_OPAQUE) ? 1 : 0;
                }
                SystemGlyph(fb, fbW, fbH, x + ((f->padX != NULL) ? f->padX[g] : 0), top + (f->cellH - h) + ((f->padY != NULL) ? f->padY[g] : 0), tile, mask, w, h, SYS_GLYPH_MAX, bodyTop,
                            bodyBot, outlineCol, drawOutline != 0, opaqueMask);
            }
        } else if (f->img.pixels != NULL && f->cellW <= SYS_GLYPH_MAX && f->cellH <= SYS_GLYPH_MAX) {
            int gx = (g % f->columns) * f->cellW;
            int gy = (g / f->columns) * f->cellH;
            for (int py = 0; py < f->cellH; py++) {
                for (int pxx = 0; pxx < f->cellW; pxx++) {
                    size_t src = (size_t)(gy + py) * f->img.w + gx + pxx;
                    tile[py * SYS_GLYPH_MAX + pxx] = f->img.pixels[src];
                    mask[py * SYS_GLYPH_MAX + pxx] = (f->img.alpha != NULL && f->img.alpha[src] < 128) ? 0 : 1;
                }
            }
            SystemGlyph(fb, fbW, fbH, x, top, tile, mask, f->cellW, f->cellH, SYS_GLYPH_MAX, bodyTop, bodyBot, outlineCol,
                        drawOutline != 0, opaqueMask);
        }
        x += f->advance[g];
    }
    return TRUE;
}

int ModLuaUi_TextWidth(const char *str)
{
    int w = 0;
    return ModLuaUi_SystemTextMeasure(str, &w) ? w : UiDraw_MeasureText(str);
}

void ModLuaUi_Text(u16 *fb, int fbW, int fbH, int x, int y, int maxRightX, const char *str, u16 bodyTop, u16 bodyBot, u16 outlineCol,
                   bool32 drawOutline, u16 opaqueMask)
{
    if (!ModLuaUi_SystemTextDraw(fb, fbW, fbH, x, y, maxRightX, str, bodyTop, bodyBot, outlineCol, drawOutline, opaqueMask)) {
        UiDraw_Text(fb, fbW, fbH, x, y, maxRightX, str, bodyTop, bodyBot, outlineCol, drawOutline != 0, opaqueMask);
    }
}

static const UiFont *OptFont(lua_State *L, int tbl)
{
    const UiFont *font = NULL;
    if (OptField(L, tbl, "font")) {
        font = (const UiFont *)luaL_checkudata(L, -1, MT_FONT);
        lua_pop(L, 1); /* still referenced by the options table */
    }
    return font;
}

/*
 * hud:draw_text(x, y, text [, color [, outline]])
 * hud:draw_text(x, y, text, { color =, outline =, font =, align =, wrap =, width =, alpha = })
 * Returns the width and height of the drawn block.
 */
static int Hud_DrawText(lua_State *L)
{
    CheckCanvas(L);
    DrawCtx ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.x = IntArg(L, 2);
    ctx.y = IntArg(L, 3);
    const char *text = luaL_checkstring(L, 4);
    ctx.alpha = 255;
    ctx.color = -1;
    int wrap = 0;
    if (lua_istable(L, 5)) {
        ctx.font = OptFont(L, 5);
        int color = OptInt(L, 5, "color", -1);
        ctx.color = (color >= 0) ? (color & 0x7FFF) : -1;
        int outline = OptInt(L, 5, "outline", -1);
        ctx.outline = outline >= 0;
        ctx.outlineColor = (u16)(outline & 0x7FFF);
        wrap = OptInt(L, 5, "wrap", 0);
        ctx.boxWidth = OptInt(L, 5, "width", wrap);
        int alpha = OptInt(L, 5, "alpha", 255);
        ctx.alpha = (alpha < 0) ? 0 : (alpha > 255) ? 255 : (u32)alpha;
        if (OptField(L, 5, "align")) {
            const char *align = luaL_checkstring(L, -1);
            if (strcmp(align, "center") == 0) {
                ctx.align = 1;
            } else if (strcmp(align, "right") == 0) {
                ctx.align = 2;
            } else if (strcmp(align, "left") != 0) {
                return luaL_error(L, "option 'align' must be \"left\", \"center\" or \"right\"");
            }
            lua_pop(L, 1);
        }
    } else {
        if (!lua_isnoneornil(L, 5)) {
            ctx.color = ColorArg(L, 5);
        }
        if (!lua_isnoneornil(L, 6)) {
            ctx.outline = TRUE;
            ctx.outlineColor = ColorArg(L, 6);
        }
    }
    if (ctx.font == NULL && ctx.color < 0) {
        ctx.color = 0x7FFF;
    }
    MeasureCtx m = { ctx.font, 0 };
    LayoutText(ctx.font, text, wrap, MeasureLine, &m);
    if (ctx.boxWidth <= 0) {
        ctx.boxWidth = m.maxWidth; /* aligning without a box: relative to the widest line */
    }
    int lines = LayoutText(ctx.font, text, wrap, DrawLine, &ctx);
    lua_pushinteger(L, m.maxWidth);
    lua_pushinteger(L, lines * LineHeight(ctx.font));
    return 2;
}

/* hud:measure_text(text [, { font =, wrap = }]) -> width, height, lines (also sa3.ui.measure_text) */
static int Hud_MeasureText(lua_State *L)
{
    int first = (lua_type(L, 1) == LUA_TSTRING) ? 1 : 2;
    const char *text = luaL_checkstring(L, first);
    const UiFont *font = OptFont(L, first + 1);
    int wrap = OptInt(L, first + 1, "wrap", 0);
    MeasureCtx m = { font, 0 };
    int lines = LayoutText(font, text, wrap, MeasureLine, &m);
    lua_pushinteger(L, m.maxWidth);
    lua_pushinteger(L, lines * LineHeight(font));
    lua_pushinteger(L, lines);
    return 3;
}

static int Hud_TextWidth(lua_State *L)
{
    int first = (lua_type(L, 1) == LUA_TSTRING) ? 1 : 2;
    size_t n;
    const char *text = luaL_checklstring(L, first, &n);
    const UiFont *font = lua_isnoneornil(L, first + 1) ? NULL : (const UiFont *)luaL_checkudata(L, first + 1, MT_FONT);
    lua_pushinteger(L, MeasureRun(font, text, n));
    return 1;
}

static const luaL_Reg kHudMethods[] = {
    { "fill_rect", Hud_FillRect },     { "draw_rect", Hud_DrawRect },         { "draw_line", Hud_DrawLine },     { "draw_pixel", Hud_DrawPixel },
    { "draw_gradient", Hud_DrawGradient }, { "fill_ellipse", Hud_FillEllipse }, { "draw_curved_plane", Hud_DrawCurvedPlane },
    { "set_clip", Hud_SetClip },       { "clear_clip", Hud_ClearClip },       { "draw_image", Hud_DrawImage },   { "draw_sprite", Hud_DrawSprite },
    { "draw_text", Hud_DrawText },     { "measure_text", Hud_MeasureText },   { "text_width", Hud_TextWidth },   { NULL, NULL },
};

bool32 ModLuaUi_HudGet(lua_State *L, const char *k)
{
    for (const luaL_Reg *r = kHudMethods; r->name != NULL; r++) {
        if (strcmp(k, r->name) == 0) {
            lua_pushcfunction(L, r->func);
            return TRUE;
        }
    }
    return FALSE;
}

/* ============================== Input ============================== */

#define REPEAT_FIRST 20
#define REPEAT_NEXT  5

static u16 sRawHeld, sRawPrev, sRawPressed, sRawReleased, sRawRepeated;
static u8 sRepeatTimer[10];
static int sCaptureMod = -1;
static u16 sInjectKeys;
static u16 sInjectFrames;

/*
 * Called by Core_PollInput() with the keys the game is about to see. Mods always read the real
 * keys; while a mod has captured input (its own menu is open) the game sees none.
 */
u16 ModInput_Process(u16 keys)
{
    sRawPrev = sRawHeld;
    sRawHeld = keys;
    sRawPressed = (u16)((sRawHeld ^ sRawPrev) & sRawHeld);
    sRawReleased = (u16)((sRawHeld ^ sRawPrev) & sRawPrev);
    sRawRepeated = sRawPressed;
    for (int i = 0; i < 10; i++) {
        if (!(sRawHeld & (1u << i))) {
            sRepeatTimer[i] = REPEAT_FIRST;
        } else if (sRepeatTimer[i] > 0) {
            sRepeatTimer[i]--;
        } else {
            sRawRepeated |= (u16)(1u << i);
            sRepeatTimer[i] = REPEAT_NEXT;
        }
    }
    if (sCaptureMod >= 0 && !ModLua_IsModActive(sCaptureMod)) {
        sCaptureMod = -1;
    }
    u16 out = (sCaptureMod >= 0) ? 0 : keys;
    if (sInjectFrames > 0) {
        out |= sInjectKeys;
        if (--sInjectFrames == 0) {
            sInjectKeys = 0;
        }
    }
    return out;
}

bool32 ModInput_IsCaptured(void) { return sCaptureMod >= 0; }

static u16 KeyMaskArg(lua_State *L, int idx)
{
    if (lua_type(L, idx) == LUA_TSTRING) {
        const char *s = lua_tostring(L, idx);
        if (strcmp(s, "a") == 0 || strcmp(s, "A") == 0) return A_BUTTON;
        if (strcmp(s, "b") == 0 || strcmp(s, "B") == 0) return B_BUTTON;
        if (strcmp(s, "select") == 0 || strcmp(s, "SELECT") == 0) return SELECT_BUTTON;
        if (strcmp(s, "start") == 0 || strcmp(s, "START") == 0) return START_BUTTON;
        if (strcmp(s, "right") == 0 || strcmp(s, "RIGHT") == 0) return DPAD_RIGHT;
        if (strcmp(s, "left") == 0 || strcmp(s, "LEFT") == 0) return DPAD_LEFT;
        if (strcmp(s, "up") == 0 || strcmp(s, "UP") == 0) return DPAD_UP;
        if (strcmp(s, "down") == 0 || strcmp(s, "DOWN") == 0) return DPAD_DOWN;
        if (strcmp(s, "r") == 0 || strcmp(s, "R") == 0) return R_BUTTON;
        if (strcmp(s, "l") == 0 || strcmp(s, "L") == 0) return L_BUTTON;
        return (u16)luaL_argerror(L, idx, "expected button name (a, b, select, start, right, left, up, down, r, l) or keymask");
    }
    return (u16)(luaL_checkinteger(L, idx) & KEYS_MASK);
}

static int Input_Held(lua_State *L)
{
    lua_pushboolean(L, (sRawHeld & KeyMaskArg(L, 1)) != 0);
    return 1;
}

static int Input_Pressed(lua_State *L)
{
    lua_pushboolean(L, (sRawPressed & KeyMaskArg(L, 1)) != 0);
    return 1;
}

static int Input_Released(lua_State *L)
{
    lua_pushboolean(L, (sRawReleased & KeyMaskArg(L, 1)) != 0);
    return 1;
}

static int Input_Repeated(lua_State *L)
{
    lua_pushboolean(L, (sRawRepeated & KeyMaskArg(L, 1)) != 0);
    return 1;
}

static int Input_Keys(lua_State *L)
{
    lua_pushinteger(L, sRawHeld);
    return 1;
}

static int Input_GameKeys(lua_State *L)
{
    lua_pushinteger(L, gHeldKeys); /* what the game itself received this frame */
    return 1;
}

/* Action names follow the player's button configuration (Options > Button Config). */
static u16 ActionMask(lua_State *L, int idx)
{
    static const struct {
        const char *name;
        u16 mask;
    } kFixed[] = {
        { "left", DPAD_LEFT },      { "right", DPAD_RIGHT },     { "up", DPAD_UP }, { "down", DPAD_DOWN }, { "start", START_BUTTON },
        { "select", SELECT_BUTTON }, { "confirm", A_BUTTON },     { "cancel", B_BUTTON },
    };
    const char *name = luaL_checkstring(L, idx);
    if (strcmp(name, "jump") == 0) {
        return gStageData.padLayout.keyJump;
    }
    if (strcmp(name, "attack") == 0) {
        return gStageData.padLayout.attack;
    }
    if (strcmp(name, "trick") == 0 || strcmp(name, "tag") == 0) {
        return gStageData.padLayout.keyTrick;
    }
    for (size_t i = 0; i < ARRAY_COUNT(kFixed); i++) {
        if (strcmp(name, kFixed[i].name) == 0) {
            return kFixed[i].mask;
        }
    }
    return (u16)luaL_error(L, "unknown input action '%s'", name);
}

static int Input_Action(lua_State *L)
{
    lua_pushinteger(L, ActionMask(L, 1));
    return 1;
}

static int Input_ActionHeld(lua_State *L)
{
    lua_pushboolean(L, (sRawHeld & ActionMask(L, 1)) != 0);
    return 1;
}

static int Input_ActionPressed(lua_State *L)
{
    lua_pushboolean(L, (sRawPressed & ActionMask(L, 1)) != 0);
    return 1;
}

static int Input_ActionReleased(lua_State *L)
{
    lua_pushboolean(L, (sRawReleased & ActionMask(L, 1)) != 0);
    return 1;
}

/* sa3.input.capture(on): the game stops receiving input until this mod releases it or the mods are reloaded at reset */
static int Input_Capture(lua_State *L)
{
    ModLua_DenyInAudioScope(L, "sa3.input.capture");
    luaL_checktype(L, 1, LUA_TBOOLEAN);
    int mod = ModLua_CurrentMod();
    if (lua_toboolean(L, 1)) {
        if (sCaptureMod >= 0 && sCaptureMod != mod && ModLua_IsModActive(sCaptureMod)) {
            lua_pushboolean(L, 0); /* another mod holds it */
            return 1;
        }
        sCaptureMod = mod;
    } else if (sCaptureMod == mod) {
        sCaptureMod = -1;
    }
    lua_pushboolean(L, 1);
    return 1;
}

static int Input_IsCaptured(lua_State *L)
{
    lua_pushboolean(L, sCaptureMod >= 0);
    if (sCaptureMod >= 0) {
        lua_pushstring(L, ModLua_ModId(sCaptureMod));
        return 2;
    }
    return 1;
}

/* sa3.input.inject(keys [, frames = 1]): the game sees these keys as held for the next frames */
static int Input_Inject(lua_State *L)
{
    ModLua_DenyInAudioScope(L, "sa3.input.inject");
    u16 keys = KeyMaskArg(L, 1);
    lua_Integer frames = luaL_optinteger(L, 2, 1);
    luaL_argcheck(L, frames >= 1 && frames <= 600, 2, "frames must be 1..600");
    sInjectKeys = keys;
    sInjectFrames = (u16)frames;
    return 0;
}

/* ============================== Install ============================== */

static void NewType(lua_State *L, const char *name, lua_CFunction index, lua_CFunction gc)
{
    luaL_newmetatable(L, name);
    lua_pushcfunction(L, index);
    lua_setfield(L, -2, "__index");
    lua_pushcfunction(L, gc);
    lua_setfield(L, -2, "__gc");
    lua_pushboolean(L, 0);
    lua_setfield(L, -2, "__metatable");
    lua_pop(L, 1);
}

static int Ui_OpenEngineSettings(lua_State *L)
{
    ModLua_DenyInAudioScope(L, "sa3.ui.open_engine_settings");
    if (gCoreFlags & SYS_FLAG_GAME_PAUSED) {
        if (!OverlayMenu_IsPauseConfigOpen()) {
            OverlayMenu_OnPauseConfigEnter();
        }
        lua_pushboolean(L, OverlayMenu_IsPauseConfigOpen() ? 1 : 0);
        return 1;
    }
    if (!OverlayMenu_IsOpen()) {
        OverlayMenu_Toggle();
    }
    lua_pushboolean(L, OverlayMenu_IsOpen() ? 1 : 0);
    return 1;
}

/* The sa3 table is on top of the stack. */
void ModLuaUi_Install(lua_State *L)
{
    NewType(L, MT_IMAGE, Image_Index, Image_Gc);
    NewType(L, MT_FONT, Font_Index, Font_Gc);

    static const luaL_Reg kUi[] = {
        { "load_image", Ui_LoadImage }, { "load_font", Ui_LoadFont }, { "sprite_font", Ui_SpriteFont }, { "game_font", Ui_GameFont }, { "measure_text", Hud_MeasureText }, { "text_width", Hud_TextWidth }, { "open_engine_settings", Ui_OpenEngineSettings }, { "project_curved_plane", Ui_ProjectCurvedPlane },
        { NULL, NULL },
    };
    luaL_newlib(L, kUi);
    lua_pushinteger(L, UI_DRAW_FONT_HEIGHT);
    lua_setfield(L, -2, "font_height");
    lua_setfield(L, -2, "ui");

    static const luaL_Reg kInput[] = {
        { "held", Input_Held },
        { "pressed", Input_Pressed },
        { "released", Input_Released },
        { "repeated", Input_Repeated },
        { "keys", Input_Keys },
        { "game_keys", Input_GameKeys },
        { "action", Input_Action },
        { "action_held", Input_ActionHeld },
        { "action_pressed", Input_ActionPressed },
        { "action_released", Input_ActionReleased },
        { "capture", Input_Capture },
        { "is_captured", Input_IsCaptured },
        { "inject", Input_Inject },
        { NULL, NULL },
    };
    luaL_newlib(L, kInput);
    lua_setfield(L, -2, "input");
}

void ModLuaUi_Reset(void)
{
    sCaptureMod = -1;
    sInjectKeys = 0;
    sInjectFrames = 0;
    sCanvas.fb = NULL;
}
