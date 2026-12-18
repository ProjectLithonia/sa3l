#include "global.h"
#include "core.h"
#include "flags.h"
#include "trig.h"
#include "color.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/water_effects.h"
#include "game/sa3/stage/stage.h"
#include "constants/anim_commands.h"
#include "constants/animations.h"

/* This module is certainly based on the SA2 code, but heavily modified in SA3. */

#ifndef NON_MATCHING
// NOTE: Water_CopyAnimPaletteColors() only matches using a constant 2
#define PAL_ENTRY_BYTES 2
#else
#define PAL_ENTRY_BYTES sizeof(ColorBits)
#endif

#define BG_PAL_COPY_BYTES  (16 * (PAL_BANK_COLORS * PAL_ENTRY_BYTES))
#define OBJ_PAL_COPY_BYTES (15 * (PAL_BANK_COLORS * PAL_ENTRY_BYTES))

void Water_BlendPaletteToTint(u32 *dst, u32 *src, u32 mask, s32 size);
void Water_TaskUpdateSurface(void);
bool16 Water_FindBoxInView(WaterEffectState *water);
void Water_OnDestroy(TaskNode *t);
void Water_VBlankLatchSurface(void);
void Water_VCountSwapPalettes(void);
void Water_InitNoOp(WaterEffectState *water);
void Water_CopyAnimPaletteColors(u16 *destPalette, AnimIndex anim, u16 numColors);

extern AnimIndex kWaterUnderwaterPlayerPalettes[PLAYABLE_COUNT][4];
extern AnimIndex kWaterUnderwaterSlot2Palettes[5];
extern AnimIndex kWaterUnderwaterObjPalettes[5];

#define WATER_KEEP_BITS_A 0x7BDE
#define WATER_KEEP_BITS_B 0x739C
#define WATER_KEEP_PAIR_A       ((WATER_KEEP_BITS_A << 16) | WATER_KEEP_BITS_A)
#define WATER_KEEP_PAIR_B       ((WATER_KEEP_BITS_B << 16) | WATER_KEEP_BITS_B)

#define WATER_SURFACE_TILE_COUNT ((DISPLAY_WIDTH + 16) / 16)

#define WATER_TINT_WORD(in, waterMask)                                                                                            \
    ({                                                                                                                                     \
        u32 temp1, temp2;                                                                                                                  \
        temp1 = (in);                                                                                                                      \
        temp2 = temp1;                                                                                                                     \
        temp2 = ((temp2 & WATER_KEEP_PAIR_A) + (((temp1 & WATER_KEEP_PAIR_B) + (WATER_KEEP_PAIR_B & (waterMask))) >> 1));                                 \
        temp2 >>= 1;                                                                                                                       \
    })

#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA2)
static const u16 kUnderwaterOneUpAnims[PLAYABLE_COUNT] = {
    SA2_ANIM_UNDERWATER_1UP_SONIC,    SA2_ANIM_UNDERWATER_1UP_CREAM, SA2_ANIM_UNDERWATER_1UP_TAILS,
    SA2_ANIM_UNDERWATER_1UP_KNUCKLES, SA2_ANIM_UNDERWATER_1UP_AMY,
};

static void inline CopyPalette(u32 *dst, u32 *src, s32 length)
{
    u32 r2 = length >> 4;

    while (r2-- > 0) {
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
    }
}
#endif

static inline void Water_BlendPaletteInline(u32 *dst, u32 *src, u32 mask, s32 size)
{
    u32 k = (size >> 4);
    while (k-- > 0) {
        *dst++ = WATER_TINT_WORD(*src++, mask);
        *dst++ = WATER_TINT_WORD(*src++, mask);
        *dst++ = WATER_TINT_WORD(*src++, mask);
        *dst++ = WATER_TINT_WORD(*src++, mask);
        *dst++ = WATER_TINT_WORD(*src++, mask);
        *dst++ = WATER_TINT_WORD(*src++, mask);
        *dst++ = WATER_TINT_WORD(*src++, mask);
        *dst++ = WATER_TINT_WORD(*src++, mask);
    }
}

void Water_StartStageTask(s32 packedBlendColors, u32 flags)
{
    WaterEffectState *water;
    void *unusedTaskData;
    SpriteInstance *s;

    gCameraState.waterTask = Tasks_Spawn(Water_TaskUpdateSurface, sizeof(WaterEffectState), 0xFFFE, 0, &Water_OnDestroy);
    water = TASK_PAYLOAD(gCameraState.waterTask);
    water->surfaceY = -1;
    water->goalSurfaceY = -1;
    water->surfaceScanline = -1;
    water->latchedSurfaceScanline = -1;
    water->flags = flags & 0x100;
    water->tintPair = packedBlendColors;
    Water_InitNoOp(water);
    s = &water->s;
    s->tiles = OBJ_VRAM0 + 0x4D80;
    s->animId = ANIMATION_WATER_SURFACE;
    s->variant = 0;
    s->lastVariantId = -1;
    s->oamOrderBits = 0;
    s->qFrameTimer = 0;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->frameFlags = 0;
    SpriteAnim_Step(s);
}

void Water_BlendPaletteToTint(u32 *dst, u32 *src, u32 mask, s32 size)
{
    u32 k = (size >> 4);
    while (k-- > 0) {
        *dst++ = WATER_TINT_WORD(*src++, mask);
        *dst++ = WATER_TINT_WORD(*src++, mask);
        *dst++ = WATER_TINT_WORD(*src++, mask);
        *dst++ = WATER_TINT_WORD(*src++, mask);
        *dst++ = WATER_TINT_WORD(*src++, mask);
        *dst++ = WATER_TINT_WORD(*src++, mask);
        *dst++ = WATER_TINT_WORD(*src++, mask);
        *dst++ = WATER_TINT_WORD(*src++, mask);
    }
}

void Water_HalveColorChannels(ColorBits *dst, ColorBits *src, u32 unusedMask, s32 count)
{
    while ((count--) != 0) {
        ColorBits color = ((*src) >> 0x0) & 0x1F;
        u8 g = ((*src) >> 0x5) & 0x1F;
        u8 b = ((*src) >> 0xA) & 0x1F;

        color = (color >> 1) & 0x1F;
        g = (g >> 1) & 0x1F;
        color |= g << 5;
        b = (b >> 1) & 0x1F;
        color |= b << 10;
        *dst = color;

        dst++;
        src++;
    }
}

void Water_TaskUpdateSurface(void)
{
    u16 keptObjPal15Colors[6];
    u16 keptObjPal8Colors[16];
    PointS16 surfaceSpritePositions[15];
    struct CameraState *cam;
    SpriteInstance *s;
    WaterEffectState *water;
    PointS16 *unusedPosPtr;
    PointS16 *posCursor;
    s16 unusedS16A;
    s16 zone;
    s16 unusedS16B;
    s16 playerPalCount;
    s32 unusedS32;
    s8 unusedS8;
    u16 unusedU16A;
    u16 unusedU16B;
    u16 unusedU16C;
    u32 unusedU32A;
    u32 unusedU32B;
    u32 unusedU32C;
    s16 i;
    s16 line;
    s16 sprIdx;
    s16 zonePalOffset;
    u8 unusedU8;
    u16 *hofsCursor;

    water = TASK_PAYLOAD(gRunningTask);
    cam = &gCameraState;
    zonePalOffset = 0;
    if (Water_FindBoxInView(water)) {
        water->isActive = TRUE;
        cam->waterVisible = 1;
    } else {
        water->isActive = FALSE;
        cam->waterVisible = 0;
    }
    if (!water->isActive) {
        gCoreFlags &= ~FLAGS_ENABLE_VCOUNT_INTR;
        return;
    }

    {
        s16 surfaceScreenY = (water->surfaceY - gCameraState.y);
        if (PLAY_MODE_IS_SOLO(ACTIVE_PLAY_MODE)) {
            u32 timer = ((u32)(gStageData.timer & 0x1FF) >> 1);
            gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;
            gHBlankDmaDest = (void *)&REG_BG3HOFS;
            gHBlankDmaBytes = 2;
            hofsCursor = gHBlankScrollFront;

            for (line = 0; line < DISPLAY_HEIGHT; line++) {
                if (surfaceScreenY < line) {
                    *hofsCursor = (SIN(((timer + (line * 2)) * 0x10) & TRIG_INDEX_MASK) >> 0xC) + 8;
                } else {
                    *hofsCursor = (u16)gBgScrollShadow[3][0];
                }
                hofsCursor++;
            }
        }
    }

    zone = (gStageData.zone - 1);
    DmaCopy16(3, &gObjPaletteShadow[249], keptObjPal15Colors, ARRAY_COUNT(keptObjPal15Colors) * PAL_ENTRY_BYTES);
    DmaCopy16(3, &gObjPaletteShadow[128], keptObjPal8Colors, ARRAY_COUNT(keptObjPal8Colors) * PAL_ENTRY_BYTES);

    if (gStageData.zone == 4 && gStageData.act == 9) {
        zonePalOffset++;
    }
    if (ACTIVE_PLAY_MODE != GAME_MODE_MP_MULTI_PACK) {
        playerPalCount = 3;
    } else {
        playerPalCount = 4;
    }
    Water_CopyAnimPaletteColors(water->palStore.shadowPals[0], kWaterUnderwaterObjPalettes[zone + zonePalOffset], 0x100U);
    for (i = 0; i < playerPalCount; i++) {
        Water_CopyAnimPaletteColors(&water->palStore.shadowPals[i][0], kWaterUnderwaterPlayerPalettes[gPlayers[i].identityBits.character][zone], PAL_BANK_COLORS);
    }

    if (PLAY_MODE_IS_SOLO_OR_COOP(ACTIVE_PLAY_MODE)) {
        Water_CopyAnimPaletteColors(&water->palStore.shadowPals[2][0], kWaterUnderwaterSlot2Palettes[gPlayers[gStageData.playerIndex].identityBits.character], 0x10U);
    }

    DmaCopy16(3, keptObjPal15Colors, &water->palStore.shadowPals[15][9], ARRAY_COUNT(keptObjPal15Colors) * PAL_ENTRY_BYTES);
    DmaWait(3);

    DmaCopy16(3, keptObjPal8Colors, &water->palStore.shadowPals[8], ARRAY_COUNT(keptObjPal8Colors) * PAL_ENTRY_BYTES);
    DmaWait(3);

    Water_BlendPaletteToTint((u32 *)&water->palStore.shadowPals[16][0], (u32 *)gBgPaletteShadow, water->tintPair, 0x100);

    gVBlankQueue[gVBlankQueueCount++] = Water_VBlankLatchSurface;
    gCoreFlags |= SYS_FLAG_VBLANK_HOOKS_ON;

    if (water->surfaceY <= cam->y) {
        water->surfaceScanline = 0;
    } else if (water->surfaceY < (cam->y + DISPLAY_HEIGHT)) {
        water->surfaceScanline = water->surfaceY - cam->y;
    } else {
        water->surfaceScanline = -1;
    }

    if ((int_vcount)(water->latchedSurfaceScanline - 1) < (DISPLAY_HEIGHT - 1)) {
        s32 theX;
        s32 theY;
        s16 baseX;
        s = &water->s;
        theX = cam->x;
        theX += (gStageData.timer >> 2);
        theX &= 7;
        theX = -theX;
        s->x = theX;
        baseX = theX;
        theY = s->y = water->surfaceScanline + 1;

        s->frameFlags |= (FRAME_BIT_MASK_SKIP_TILE_LOAD | FRAME_BIT_MASK_SKIP_PALETTE_LOAD);
        SpriteAnim_Step(s);

        if (gStageData.timer & 0x2) {
            posCursor = &surfaceSpritePositions[0];
            SpriteDraw_Emit(s);

            for (sprIdx = ARRAY_COUNT(surfaceSpritePositions); sprIdx > 0; sprIdx--, posCursor++) {
                baseX += 16;
                posCursor->x = baseX;
                posCursor->y = theY;
            }

            SpriteDraw_EmitAtOffsets(s, surfaceSpritePositions, ARRAY_COUNT(surfaceSpritePositions));
        }
    }

    if ((int_vcount)(water->surfaceScanline - 1) < (DISPLAY_HEIGHT - 1)) {
        REG_IME = 0;
        gIrqVectorTable[INTR_INDEX_VCOUNT] = Water_VCountSwapPalettes;
        REG_IME = 1;
        gVCountIntrLine = water->surfaceScanline - 1;
        gCoreFlags |= FLAGS_ENABLE_VCOUNT_INTR;
    } else {
        REG_IME = 0;
        gIrqVectorTable[INTR_INDEX_VCOUNT] = kIrqVectorTemplate[INTR_INDEX_VCOUNT];
        REG_IME = 1;

        gCoreFlags &= ~FLAGS_ENABLE_VCOUNT_INTR;
    }
}

bool16 Water_FindBoxInView(WaterEffectState *water)
{
    WaterBox *waterRange;
    s16 i;
    s32 count = gStageData.waterBoxCount;

    if (count == 0) {
        return FALSE;
    }

    {
        u16 camMinX, camMaxX, camMinY, camMaxY;
        u16 rMinX, rMaxX, rMinY, rMaxY;
        camMinX = gCameraState.x;
        camMaxX = camMinX + DISPLAY_WIDTH;
        camMinY = gCameraState.y;
        camMaxY = camMinY + DISPLAY_HEIGHT;

        for (waterRange = gStageData.waterBoxes, i = 0; i < gStageData.waterBoxCount; i++, waterRange++) {
            rMinX = waterRange->leftEdge;
            rMinY = waterRange->topEdge;
            rMaxX = waterRange->maxX;
            rMaxY = waterRange->bottomEdge;

            if ((rMinX < camMaxX) && (rMinY < camMaxY) && (rMaxX > camMinX) && (rMaxY > camMinY)) {
                water->surfaceY = waterRange->topEdge;
                water->goalSurfaceY = waterRange->topEdge;
                return TRUE;
            }
        }
    }

    return FALSE;
}

void Water_OnDestroy(TaskNode *t)
{
    gCoreFlags &= ~FLAGS_ENABLE_VCOUNT_INTR;
    REG_IME = 0;
    gIrqVectorTable[INTR_INDEX_VCOUNT] = kIrqVectorTemplate[INTR_INDEX_VCOUNT];
    REG_IME = 1;
    gCameraState.waterTask = NULL;
}

void Water_VBlankLatchSurface(void)
{
    WaterEffectState *water = TASK_PAYLOAD(gCameraState.waterTask);
    water->latchedSurfaceScanline = water->surfaceScanline;
    water->flags &= ~1;

    if (water->surfaceScanline == 0) {
        DmaCopy32(3, &water->palStore.shadowPals[16][0], BG_PLTT, BG_PAL_COPY_BYTES);
        DmaCopy32(3, &water->palStore.shadowPals[0][0], OBJ_PLTT, OBJ_PAL_COPY_BYTES);
        gCoreFlags |= (SYS_FLAG_BG_PAL_DIRTY | SYS_FLAG_OBJ_PAL_DIRTY);
    }
}

// DMAs the entire BG Palette and 15/16 OBJ palettes (not the last one) into internal Palette RAM
// TODO: Find out why it's not the whole thing!
void Water_VCountSwapPalettes(void)
{
    WaterEffectState *water = TASK_PAYLOAD(gCameraState.waterTask);
    ColorBits *paletteOBJ = &water->palStore.shadowPals[0][0];

    DmaCopy32(3, &water->palStore.shadowPals[16][0], BG_PLTT, BG_PAL_COPY_BYTES);
    DmaCopy32(3, paletteOBJ, OBJ_PLTT, OBJ_PAL_COPY_BYTES);
    gCoreFlags |= (SYS_FLAG_BG_PAL_DIRTY | SYS_FLAG_OBJ_PAL_DIRTY);

    REG_IF = INTR_FLAG_VCOUNT;
}

void Water_InitNoOp(WaterEffectState *water) { }

void Water_CopyAnimPaletteColors(u16 *destPalette, AnimIndex anim, u16 numColors)
{
    const AnimOpRecord **animData;
    s32 *animDataPattern0;

    animData = kAnimCmdLists[anim];
    animDataPattern0 = (s32 *)*animData;
    if (*animDataPattern0++ == ANIMATION_CMD_PALETTE) {
        s32 paletteId = *animDataPattern0;
        DmaCopy32(3, &gSpriteTableBase->palettes[paletteId * PAL_BANK_COLORS], destPalette, numColors * PAL_ENTRY_BYTES);
        gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
    }
}
