#ifndef INC_GAME_SHARED_STAGE_WATER_EFFECTS_H
#define INC_GAME_SHARED_STAGE_WATER_EFFECTS_H

#include "core.h"

#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA1)
#define WATER_RUN_SUPPORTED FALSE
#elif (GAME_TITLE_ACTIVE >= GAME_TITLE_SA2)
#define WATER_RUN_SUPPORTED TRUE
#endif

#if defined(M2C) && (GAME_TITLE_ACTIVE == GAME_TITLE_SA1)
// M2C: Empty structs are not supported.
#else
// Additional "palette memory". Statically alloced in SA1!
typedef struct WaterPaletteStore {
#if (GAME_TITLE_ACTIVE >= GAME_TITLE_SA2)
    ColorBits shadowPals[32][16];
#endif
} WaterPaletteStore;
#endif

typedef struct {
#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA1)
#ifdef APPLY_ORIGINAL_BUGFIXES
    /* 0x00 */ bool8 isActive;
#endif
    /* 0x00 */ int_vcount latchedSurfaceScanline;
    /* 0x01 */ int_vcount surfaceScanline;
#elif (GAME_TITLE_ACTIVE >= GAME_TITLE_SA2)
    /* 0x00 */ bool8 isActive;
    /* 0x00 */ int_vcount latchedSurfaceScanline;
    /* 0x01 */ int_vcount surfaceScanline;
    /* 0x03 */ int_vcount pad03;
#endif
    /* 0x02|0x04 */ s16 surfaceY;
    /* 0x04|0x06 */ s16 goalSurfaceY;
    /* 0x08|0x08 */ u32 flags;
    /* 0x0C|0x0C */ u32 tintPair;
    /* 0x10 */ struct TaskNode *t; /* -> WaterPaletteStore |  size: SA1: 0x00, SA2: 0x400, SA3: *unused* */
    /* 0x14 */ SpriteInstance s;
#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
    /* 0x3C */ WaterPaletteStore palStore;
#endif
} WaterEffectState;

extern WaterEffectState gWater;

#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA2)
void InitWaterPalettes(void);
#endif

#if (WATER_RUN_SUPPORTED)
void CreateRunOnWaterEffect(void);
#endif // WATER_RUN_SUPPORTED

struct TaskNode *CreateWaterfallSurfaceHitEffect(s32 x, s32 y);
void LoadPalette423Anim(void);

#endif // INC_GAME_SHARED_STAGE_WATER_EFFECTS_H
