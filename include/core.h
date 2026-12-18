#ifndef INC_CORE_H
#define INC_CORE_H

#if !GEN_CTX
#include <string.h> // memcpy
#endif

#include "global.h"
#include "color.h"
#include "sprite.h"
#include "task.h"
#include "tilemap.h"
#include "multi_sio.h" // for MULTI_SIO_BLOCK_SIZE
#include "input_recorder.h"
#include "data/sprite_data.h"
#include "animation_commands.h"
#include "constants/zones.h" // COURSE_ZONE_COUNT

#define TILE_HEAP_UNIT_BYTES         TILE_SIZE_4BPP
#define TILE_HEAP_SEGMENT_BYTES      (4 * TILE_HEAP_UNIT_BYTES)
#define TILE_HEAP_UNITS_PER_SEGMENT (TILE_HEAP_SEGMENT_BYTES / TILE_HEAP_UNIT_BYTES)

// TODO: Find out where these numbers come from
#if (ENGINE_REV_ACTIVE == ENGINE_REV_1)
#define TILE_HEAP_SEGMENT_TOTAL   156
#define TILE_HEAP_LEAD_TILES 112
#elif (ENGINE_REV_ACTIVE == ENGINE_REV_2)
#if COLLECT_RINGS_ROM
#define TILE_HEAP_SEGMENT_TOTAL   128
#define TILE_HEAP_LEAD_TILES 0
#else // !COLLECT_RINGS_ROM
#define TILE_HEAP_SEGMENT_TOTAL   140
#define TILE_HEAP_LEAD_TILES 48
#endif
#elif (ENGINE_REV_ACTIVE == ENGINE_REV_3)
#define TILE_HEAP_SEGMENT_TOTAL   188
#define TILE_HEAP_LEAD_TILES 240
#endif

struct LinkPacketHandshake {
    // id
    u16 packetId;
    // value
    u8 connectedMask;

    u8 slotIndex;
    u32 playerId;
    u16 payloadWords[3];
    u8 reserved0E;
    u8 slot0Character;
    u32 reserved10;
};

struct LinkPacketPosition {
    // id
    u16 packetId;
    // value
    u8 reserved02;

    u8 reserved03;

    u16 worldX;
    u16 worldY;

    u16 reserved08[3];
    u8 reserved0E;
    u8 reserved0F;
    u32 reserved10;
};
struct LinkPacketIdOnly {
    // id
    u8 idLowByte;
    u8 idHighByte;
    // value
    u8 reserved02;

    u8 reserved03;

    u16 reserved04;
    u16 reserved06;

    u16 reserved08[3];
    u8 reserved0E;
    u8 reserved0F;
    u32 reserved10;
};

struct LinkPacketMoveState {
    // id
    u16 packetId;
    // value
    u8 reserved02;

    u8 reserved03;

    u16 reserved04;
    u16 reserved06;

    u32 moveState;
    u16 reserved0C;
    u8 reserved0E;
    u8 reserved0F;
    u32 reserved10;
};

struct LinkPacketPlayerState {
    // id
    u16 packetId;
    // value
    s16 x;
    s16 y;
    u16 reserved06;
    u16 reserved08;
    u8 thirdPlayerWarpId;
    u8 fourthPlayerWarpId;
    u8 reserved0C;
    u8 reserved0D;

    // TODO: all values from unkE onwards appear to be 'RoomEvent' types?
    // This seems to apply to all 'MultiSioData_X_X' types?
    u8 reserved0E;
    u8 ringCount;
    u8 speedOrPauseOwner;
    u8 groundAngle;
    u8 eventHeader;
    u8 eventPayload;
};

struct LinkPacketMatchSetup {
    // id
    u16 packetId;
    // value
    s16 x;
    s16 y;

    u8 matchSetupBytes[0x9];
    u8 sioSlot;
    u8 reserved10;
    u8 reserved11;
    u8 reserved12;
    u8 reserved13;
};

struct LinkPacketMenuChoice {
    u8 headerBytes[0x4];
    u8 cursorCharacter;
    u8 stageChoiceBytes[0xA];
    u8 slotCharacters[4];
    u8 reserved13;
};

struct MultiSioStageOutcomePacket {
    u16 packetId;
    s16 x;
    s16 y;
    u8 reserved06[0x9];
    u8 sioSlot;
    u8 reserved10;
    u8 reserved11;
    u8 outcomeBits;
    u8 reserved13;
    s16 stageTimer;
};

struct LinkPacketSaveShare {
    u16 packetId;
    u8 connectedMask;
    u8 charactersOpen;
    u8 zonesOpen;
    u8 saveByte36;
    u8 stagesOpen[COURSE_ZONE_COUNT];
    u8 progressValid;
    u8 difficulty;
    u8 disableTimeLimit;
    u8 emeraldMask;
    u8 saveByte34;
};

// NOTE: VERY TEMP!!!
struct LinkPacketSaveShareAlt {
    u16 packetId;
    u8 connectedMask;
    u8 charactersOpen;
    u8 zonesOpen;
    u8 playerChoices[7];
    u8 progressValid;
    u8 difficulty;
    u8 disableTimeLimit;
    u8 emeraldMask;
    u8 saveByte34;
};

union LinkPacketBlock {
    struct LinkPacketHandshake handshake;
    struct LinkPacketPosition position;
    struct LinkPacketIdOnly idOnly;
    struct LinkPacketMoveState moveState;
    struct LinkPacketPlayerState playerState;
    struct LinkPacketMatchSetup matchSetup;
    struct LinkPacketMenuChoice menuChoice;
    struct MultiSioStageOutcomePacket stageOutcome;
    struct LinkPacketSaveShare saveShare;
    struct LinkPacketSaveShareAlt saveShareAlt;

    u8 bytes[MULTI_SIO_BLOCK_SIZE];
}; /* TODO: size = MULTI_SIO_BLOCK_SIZE */

// TODO: Have we defined this somewhere else already?
#define TERRAIN_MAP_LAYERS 2

#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA1)
typedef u16 TerrainDimension;
#else
typedef u32 TerrainDimension;
#endif

// Thanks @MainMemory_ for figuring out how collision is stored!
typedef struct {
    /* 0x00 */ const s8 *heightProfiles;
    /* 0x04 */ const u8 *tileAngles;
    /* 0x08 */ const u16 *blockDefs;
    /* 0x0C */ const MetatileIndexType *layerMaps[TERRAIN_MAP_LAYERS];
    /* 0x14 */ const u16 *flags;
    /* 0x18 */ u16 mapColumns, mapRows;
    /* 0x1C */ TerrainDimension widthPx, heightPx;

    // unk20/unk22 are not in SA1
} TerrainCollisionData;

struct SpriteFrameDimsBase {
    u16 oamIndex, numSubframes, width, height;
    s16 offsetX, offsetY;
}; /* size = 0xC */

struct SpriteFrameDimsExt {
    struct SpriteFrameDimsBase base;
    u32 tileRunRef;
}; /* size = 0x10 */

union SpriteFrameDimsRef {
    const struct SpriteFrameDimsBase *baseView;
    const struct SpriteFrameDimsExt *extView;
};

struct SpriteTablesUntyped {
    const union SpriteAnimCmdOpaque *const *animations;
    const union SpriteFrameDimsRef *dimensions;
    const u16 *const *oamData;
    const void *palettes;
    const void *tiles4bpp;
    const void *tiles8bpp;
    const s32 *frameTileIndices;
}; /* size = 0x1C */

typedef struct {
    /* 0x00 */ const AnimOpRecord **const *animations;
    /* 0x04 */ const SpriteFrameInfo *const *dimensions;
    /* 0x08 */ const u16 **const oamData;
    /* 0x0C */ const u16 *const palettes;
    /* 0x10 */ const u8 *const tileData4;
    /* 0x14 */ const u8 *const tileData8;
#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
    /* 0x18 */ const u32 *const frameTileIndices;
#endif
} SpriteAssetSet;

// No idea why this exists when there is a
// better random number generator in the math
// module
#define LCG_NEXT_U32()                                                                                                                   \
    ({                                                                                                                                     \
        gRngState = (gRngState * 0x196225) + 0x3C6EF35F;                                                                           \
        gRngState;                                                                                                                     \
    })

#define LCG_NEXT_LINK_U32()                                                                                                        \
    ({                                                                                                                                     \
        gMultiplayerPseudoRandom = (gMultiplayerPseudoRandom * 0x196225) + 0x3C6EF35F;                                                     \
        gMultiplayerPseudoRandom;                                                                                                          \
    })
#define LCG_MASKED_RANGE(min, max) ((LCG_NEXT_U32() & ((-min) + (max))) + (min))

extern u32 gCoreFlags;
extern u32 gCoreFlagsLatched;

extern u32 gFrameCounter;

#define INTR_INDEX_SIO     0
#define INTR_INDEX_VBLANK  1
#define INTR_INDEX_HBLANK  2
#define INTR_INDEX_VCOUNT  3
#define INTR_INDEX_TIMER0  4
#define INTR_INDEX_TIMER1  5
#define INTR_INDEX_TIMER2  6
#define INTR_INDEX_DMA0    7
#define INTR_INDEX_DMA1    8
#define INTR_INDEX_DMA2    9
#define INTR_INDEX_DMA3    10
#define INTR_INDEX_KEYPAD  11
#define INTR_INDEX_GAMEPAK 12
extern IrqHandler gIrqVectorTable[16];
extern IrqHandler const kIrqVectorTemplate[14];
extern u32 gIrqDispatcherRamCopy[0x80];

extern struct TaskNode *gRunningTask;
extern struct TaskNode gTaskSlots[TASK_SLOT_LIMIT];
extern struct TaskNode *gTaskSlotOrder[TASK_SLOT_LIMIT];
extern struct TaskNode *gTaskIterNext;
extern struct TaskNode gNullTask;
extern s32 gTaskCount;

extern u16 gHeldKeys;
extern u16 gHeldKeysPrev;
extern u16 gHeldKeysRaw;
extern u16 gKeysUp;
extern u16 gKeysAutoRepeat;
extern u16 gKeysDown;
extern u8 gKeyRepeatInitialDelay[10];
extern u8 gKeyRepeatCountdown[10];
extern u8 gKeyRepeatHoldDelay[10];

extern const u8 *gInputTapeSource;
extern struct InputTapeState gInputTapeState;
extern u16 *gInputTapeBuffer;

extern union LinkPacketBlock gLinkSioOutbox;
extern union LinkPacketBlock gLinkSioInbox[4];
extern u32 gLinkSioStatus;
extern bool8 gLinkSioActive;

extern HBlankHandler gHBlankActive[4];
extern HBlankHandler gHBlankQueue[4];
extern u8 gHBlankQueueCount;
extern u8 gHBlankActiveCount;

extern void *gVramHeapBase;
extern u16 gVramHeapCapacityTiles;
extern u16 gVramHeapSegments[256];

extern bool8 gSoundTickPending;

extern u16 gDisplayControl;

// NOTE(Jace): Use WIN_RANGE with WINxH / WINxV !
#define WINREG_WIN0H  0
#define WINREG_WIN1H  1
#define WINREG_WIN0V  2
#define WINREG_WIN1V  3
#define WINREG_WININ  4
#define WINREG_WINOUT 5

// TODO: Use these everywhere in SA3!
#define PAL_BANK_COLORS                                    16u
#define OBJ_PAL_ENTRY(_paletteId, _colorId)         gObjPaletteShadow[(_paletteId)*PAL_BANK_COLORS + (_colorId)]
#define BG_PAL_ENTRY(_paletteId, _colorId)          gBgPaletteShadow[(_paletteId)*PAL_BANK_COLORS + (_colorId)]
#define OBJ_PAL_STORE(_paletteId, _colorId, _color) OBJ_PAL_ENTRY(_paletteId, _colorId) = (_color);
#define BG_PAL_STORE(_paletteId, _colorId, _color)  BG_PAL_ENTRY(_paletteId, _colorId) = (_color);

extern winreg_t gWindowRegs[6];
extern struct BlendRegMirror gBlendRegs;
extern BgAffineParams gBgAffineParams[AFFINE_BG_SLOTS];
extern u16 gObjPaletteShadow[OBJ_PLTT_SIZE / sizeof(u16)];
extern u16 gBgPaletteShadow[BG_PLTT_SIZE / sizeof(u16)];
extern u16 gBgControlRegs[4];

// TODO: Turn this into a struct-array?
//       [4]{s16 x, s16 y}
extern s16 gBgScrollShadow[BG_SLOT_COUNT][2];

extern OamData gOamNodePool[OAM_ENTRY_COUNT];
extern OamData gOamShadow[OAM_ENTRY_COUNT];

// NOTE(Jace): This could be u16[2][DISPLAY_HEIGHT][2] (or unsigned PointS16?)
extern int_vcount gHBlankScrollBuffers[2][DISPLAY_HEIGHT][4];
extern BgLayerState *gBgUploadQueue[16];

// This is used to buffer the xy-shift for each background scanline
extern void *gHBlankScrollFront;

extern u16 gSpriteAffineScaleX;
extern PointS16 gSpriteViewShift;
extern u8 gOamOrderHeads[32];
extern IrqHandler gVBlankQueue[4];

extern u8 gOamNodeNext;
extern u16 gSpriteAffineRotation;
extern u8 gVBlankActiveCount;
extern s16 gSpriteAffineOriginX;

extern TilemapAsset **gTilemapTable;
extern u8 gBgFillRects[4][4];
extern u8 gBgFillTiles[16];

#define TRACE_VRAM_COPY_QUEUE !TRUE
#if (!PLATFORM_GBA && TRACE_VRAM_COPY_QUEUE)
#define VRAM_COPY_TRACE_PUSH(gfx)                                                                                                             \
    printf("GFX %d: src 0x%p, dst 0x%p, size 0x%04X\n", gGfxUploadQueueWrite, (gfx)->src,                                           \
           (void *)((intptr_t)(gfx)->dest - (intptr_t)VRAM), (gfx)->size);
#else
#define VRAM_COPY_TRACE_PUSH(gfx)
#endif
#if ((ENGINE_REV_ACTIVE == ENGINE_REV_1) || (ENGINE_REV_ACTIVE == ENGINE_REV_2))
extern struct GfxCopyDesc *gGfxUploadQueue[32];
#else
extern struct GfxCopyDesc gGfxUploadQueue[32];
#endif
extern u8 gGfxUploadQueueWrite;
// Because the graphics in the queue only get copied if
// (gGfxUploadQueueRead != gGfxUploadQueueWrite),
// just making them equal will pause the queue.
#define VRAM_COPY_QUEUE_STALL() gGfxUploadQueueRead = gGfxUploadQueueWrite;

#define VRAM_COPY_CURSOR_ADVANCE(cursor) cursor = (cursor + 1) % ARRAY_COUNT(gGfxUploadQueue);

#if (ENGINE_REV_ACTIVE <= ENGINE_REV_2)
#if PORTABLE
// On the GBA we use a fixed heap to allocate memory
// but on other OS's we malloc and free memory which
// the graphics queue may be referring to. Instead we
// make a separate copy of the graphics queue with the
// pointers we need to copy so that a race condition
// happens where sprite has been freed but the copy
// has not happened we don't get invalid memory access
extern GfxCopyDesc gVramGraphicsCopyQueueBuffer[32];
#define VRAM_COPY_ENQUEUE(gfx)                                                                                                         \
    memcpy(&gVramGraphicsCopyQueueBuffer[gGfxUploadQueueWrite], gfx, sizeof(GfxCopyDesc));                                         \
    gGfxUploadQueue[gGfxUploadQueueWrite] = &gVramGraphicsCopyQueueBuffer[gGfxUploadQueueWrite];                      \
    /* Log has to happen before gGfxUploadQueueWrite increment */                                                                   \
    VRAM_COPY_TRACE_PUSH(gfx)                                                                                                                 \
    VRAM_COPY_CURSOR_ADVANCE(gGfxUploadQueueWrite);
#else
#define VRAM_COPY_ENQUEUE(gfx)                                                                                                         \
    gGfxUploadQueue[gGfxUploadQueueWrite] = gfx;                                                                             \
    /* Log has to happen before gGfxUploadQueueWrite increment */                                                                   \
    VRAM_COPY_TRACE_PUSH(gfx)                                                                                                                 \
    VRAM_COPY_CURSOR_ADVANCE(gGfxUploadQueueWrite);
#endif
#else // (ENGINE_REV_ACTIVE == ENGINE_REV_3)
#define VRAM_COPY_ENQUEUE(_src, _dest, _size)                                                                                          \
    gGfxUploadQueue[gGfxUploadQueueWrite].src = _src;                                                                        \
    gGfxUploadQueue[gGfxUploadQueueWrite].dstAddr = _dest;                                                                      \
    gGfxUploadQueue[gGfxUploadQueueWrite].byteCount = _size;                                                                      \
    VRAM_COPY_CURSOR_ADVANCE(gGfxUploadQueueWrite);

#endif

#define BG_UPDATE_QUEUE_STALL() gBgUploadQueueRead = gBgUploadQueueWrite;

#define BG_UPDATE_CURSOR_ADVANCE(cursor) cursor = (cursor + 1) % ARRAY_COUNT(gBgUploadQueue);

#define BG_UPDATE_ENQUEUE(_bg)                                                                                                      \
    gBgUploadQueue[gBgUploadQueueWrite] = _bg;                                                                               \
    BG_UPDATE_CURSOR_ADVANCE(gBgUploadQueueWrite);

extern void *gHBlankScrollBack;
#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA2)
extern s16 gMosaicReg;
#endif
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
typedef void (*PalettePostCopyFilterFn)(ColorBits *palette, u8 destObjPaletteOffset, u16 numColors);
extern PalettePostCopyFilterFn gPalettePostCopyFilter;
#endif
extern s16 gSpriteAffineOriginY;
extern u8 gVCountIntrLine; // gVCountSetting
extern void *gHBlankDmaDest;
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
// Name inferred from KATAM
extern ColorBits gColorChannelMap[COLOR_CHANNELS_RGB][2 * PAL_BANK_COLORS];
#endif
extern u8 gBgUploadQueueWrite;
extern u8 gHBlankDmaBytes;
extern u16 gSpriteTransformReservedA;
//// When paused, the previously-active OAM elements get moved to the end
//// of the OAM. This is the index of the first currently-inactive element
extern u8 gOamPausedCount;
extern u8 gBgUploadQueueRead;
extern SpriteInstance *gBgSpriteList[16];
extern u8 gVBlankQueueCount;
extern void *gBgOffsetsPrimary;
extern u16 gSpriteTransformReservedB;
extern u8 gGfxUploadQueueRead;
extern u8 gOamOrderTails[0x20];
extern u8 gBgSpriteListCount;
extern u16 gSpriteAffineScaleY;
extern s16 gSpriteTransformPositionScale;
extern IrqHandler gVBlankActive[4];
extern s32 gRngState;
extern u8 gOamOrderScratch[128];
extern struct MultiBootParam gMbLoaderParams;

extern const SpriteAssetSet *gSpriteTableBase;

void Core_BootEngine(void);
void Core_RunFrameLoop(void);

#endif // INC_CORE_H
