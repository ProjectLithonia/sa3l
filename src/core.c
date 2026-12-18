#include "global.h"
#include "core.h"
#include "color.h"
#include "malloc_ewram.h"
#include "malloc_vram.h"
#include "multi_sio.h"
#include "sprite.h"
#include "task.h"
#include "flags.h"
#include "input_recorder.h"
#include "lib/m4a/m4a.h"
#include "lib/agb_flash/agb_flash.h"

// TODO: Better name
#define VBLANK_STAGE_COMPLETE 0xFF

typedef bool32 (*CoreVBlankStageFn)(void);

IrqHandler gIrqVectorTable[] = {};
u32 gIrqDispatcherRamCopy[] = {};
struct TaskNode gTaskSlots[] = {};
u16 gSpriteAffineScaleX ALIGNED(4) = Q(0);
PointS16 gSpriteViewShift ALIGNED(4) = {};
BgLayerState *gBgUploadQueue[] ALIGNED(16) = {};
u32 gCoreFlags = 0;
u8 gOamOrderHeads[] ALIGNED(16) = {};
IrqHandler gVBlankQueue[] = {};
u16 gHeldKeysRaw = 0;

void *gHBlankScrollFront = NULL;

u16 gVramHeapCapacityTiles = 0;
u8 gHBlankQueueCount ALIGNED(4) = 0;
union LinkPacketBlock gLinkSioInbox[4] = {};
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
u8 *gGbPlayerRumbleScript = 0;
#endif
u8 gHBlankActiveCount = 0;
struct BlendRegMirror gBlendRegs ALIGNED(8) = {};
u8 gOamNodeNext = 0;
struct TaskNode gNullTask ALIGNED(16) = {};

#if (ENGINE_REV_ACTIVE >= ENGINE_REV_3)
// NOTE: gAffineSlotNext introduced in SA3, unused before.
u8 gAffineSlotNext = 0;
#endif
BgAffineParams gBgAffineParams[AFFINE_BG_SLOTS] ALIGNED(16) = {};
void *gVramHeapBase = NULL;
u16 gSpriteAffineRotation ALIGNED(4) = 0;
u8 gVBlankActiveCount ALIGNED(4) = 0;
s16 gSpriteAffineOriginX ALIGNED(4) = 0;

#if (ENGINE_REV_ACTIVE >= ENGINE_REV_3)
u8 gGbPlayerRumbleFramesLeft ALIGNED(4) = 0;
#endif
u32 gLinkSioStatus = 0;
bool8 gLinkSioActive = FALSE;

struct TaskNode *gTaskSlotOrder[] ALIGNED(16) = {};
int_vcount gHBlankScrollBuffers[2][DISPLAY_HEIGHT][4] = {}; /* TODO: Find out how this is different from gHBlankScrollFront */
u16 gObjPaletteShadow[] = {};
TilemapAsset **gTilemapTable = NULL;
u32 gFrameCounter = 0;
winreg_t gWindowRegs[6] ALIGNED(16) = {};
s32 gTaskCount = 0;
u8 gBgFillRects[4][4] = {};
u16 gHeldKeys = 0;
#if (ENGINE_REV_ACTIVE >= ENGINE_REV_3)
s32 gCoreInitSentinel = 0;
struct TaskNode *gTaskReapNext = NULL;
#endif // (ENGINE_REV_ACTIVE >= ENGINE_REV_3)
u8 gKeyRepeatCountdown[] ALIGNED(16) = {};
void *gHBlankScrollBack = NULL;
u16 gBgControlRegs[] = {};
u16 gKeysAutoRepeat ALIGNED(4) = 0;
struct TaskNode *gTaskIterNext = NULL;
#if ((ENGINE_REV_ACTIVE == ENGINE_REV_1) || (ENGINE_REV_ACTIVE == ENGINE_REV_2))
// Only here in SA3
// struct GfxCopyDesc *gGfxUploadQueue[];
#else
struct GfxCopyDesc gGfxUploadQueue[] = {};
#endif
#if (ENGINE_REV_ACTIVE == ENGINE_REV_2)
void *gBgOffsetsSecondary = NULL;
#endif

OamData gOamNodePool[OAM_ENTRY_COUNT] ALIGNED(16) = {};

#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA2)
s16 gMosaicReg = 0;
#endif

HBlankHandler gHBlankQueue[4] ALIGNED(16) = {};
struct TaskNode *gRunningTask = NULL;
u8 gVBlankResumeStage = 0;
u8 gKeyRepeatInitialDelay[10] ALIGNED(16) = {};

u16 gKeysUp ALIGNED(4) = 0;
u8 gOamOrderScratch[] ALIGNED(16) = {};
u32 gCoreFlagsLatched = 0;
/* 0x03002794 */ const SpriteAssetSet *gSpriteTableBase = NULL;

#if PORTABLE
// TODO: Once SA3 works in PORTABLE, it can just use
// the regular gGfxUploadQueue[].
struct GfxCopyDesc gVramGraphicsCopyQueueBuffer[] = {};
#endif // PORTABLE
#if ((ENGINE_REV_ACTIVE == ENGINE_REV_1) || (ENGINE_REV_ACTIVE == ENGINE_REV_2))
struct GfxCopyDesc *gGfxUploadQueue[] ALIGNED(16) = {};
#else
// NOT here in SA3
// struct GfxCopyDesc gGfxUploadQueue[32] = {};
#endif

#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
PalettePostCopyFilterFn gPalettePostCopyFilter = NULL;
#endif
s16 gSpriteAffineOriginY = 0;
s16 gBgScrollShadow[][2] ALIGNED(16) = {};
u16 gDisplayControl = 0;
u8 gKeyRepeatHoldDelay[10] ALIGNED(16) = {};
union LinkPacketBlock gLinkSioOutbox ALIGNED(8) = {};
u8 gVCountIntrLine = 0;

void *gHBlankDmaDest ALIGNED(4) = NULL;

#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
// Name inferred from KATAM
ColorBits gColorChannelMap[COLOR_CHANNELS_RGB][2 * PAL_BANK_COLORS] __attribute__((aligned(4))) = {};
#endif // (ENGINE_REV_ACTIVE == ENGINE_REV_3)

u8 gBgUploadQueueWrite = 0;
u16 gBgPaletteShadow[] ALIGNED(16) = {};

u8 gHBlankDmaBytes ALIGNED(4) = 0;

u8 gGfxUploadQueueWrite ALIGNED(4) = 0;
u16 gHeldKeysPrev ALIGNED(4) = 0;
u16 gSpriteTransformReservedA ALIGNED(4) = 0;

struct MultiBootParam gMbLoaderParams ALIGNED(8) = {};

u16 gKeysDown ALIGNED(4) = 0;
u8 gOamPausedCount ALIGNED(4) = 0;
u8 gBgUploadQueueRead ALIGNED(4) = 0;
HBlankHandler gHBlankActive[4] ALIGNED(16) = {};

u8 gIwramHeapArena[TASK_ARENA_BYTES] = {};

SpriteInstance *gBgSpriteList[] ALIGNED(16) = {};
u8 gVBlankQueueCount ALIGNED(4) = 0;
#if (ENGINE_REV_ACTIVE == ENGINE_REV_2)
void *gBgOffsetsPrimary = NULL;
#endif
u16 gSpriteTransformReservedB ALIGNED(4) = 0;
u8 gGfxUploadQueueRead ALIGNED(4) = 0;
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
u8 gGbPlayerRumbleCommand ALIGNED(4) = 0;
#endif
u8 gOamOrderTails[] ALIGNED(16) = {};
u8 gBgFillTiles[] = {};
OamData gOamShadow[] ALIGNED(16) = {};
u16 gVramHeapSegments[] = {};
u8 gBgSpriteListCount ALIGNED(4) = 0;
u16 gSpriteAffineScaleY ALIGNED(4) = Q(0);
s16 gSpriteTransformPositionScale ALIGNED(4) = Q(0);
IrqHandler gVBlankActive[] ALIGNED(16) = {};
const u8 *gInputTapeSource = NULL;
bool8 gSoundTickPending ALIGNED(4) = FALSE;
s32 gRngState = 0;

static void Core_PushScreenStateDma(void);
static void Core_PushScreenStateCpu(void);
static void Core_ResetFrameStateCpu(void);
static void Core_ResetFrameStateDma(void);
void Core_PollInput(void);
bool32 Core_FlushGraphicsCopyQueue(void);

static void Core_HandleVBlank(void);
static void Core_RunHBlankHandlers(void);
static void Core_AckVCountIrq(void);
static void Core_AckTimer0Irq(void);
static void Core_AckTimer1Irq(void);
static void Core_AckTimer2Irq(void);
static void Core_AckDma0Irq(void);
static void Core_AckDma1Irq(void);
static void Core_AckDma2Irq(void);
#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
void GbPlayer_HandleTimer3Interrupt(void);
#endif
static void Core_AckDma3Irq(void);
static void Core_AckKeypadIrq(void);
static void Core_AckGamepakIrq(void);

extern void IntrMain(void);

// Warning: array contains an empty slot which would have
// been used for a Core_AckTimer3Irq function, except for SA3.
// But in SA3, instead of using Core_AckTimer3Irq() below, extern GbPlayer_HandleTimer3Interrupt() gets set.
IrqHandler const kIrqVectorTemplate[] = {
#ifdef MULTI_SIO_DI_FUNC_FAST
    (void *)gLinkSioIrqRamCopy,
#else
    MultiSioIntr,
#endif
    Core_HandleVBlank,
    Core_RunHBlankHandlers,
    Core_AckVCountIrq,
    Core_AckTimer0Irq,
    Core_AckTimer1Irq,
    Core_AckTimer2Irq,
#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
    GbPlayer_HandleTimer3Interrupt,
#endif
    Core_AckDma0Irq,
    Core_AckDma1Irq,
    Core_AckDma2Irq,
    Core_AckDma3Irq,
    Core_AckKeypadIrq,
    Core_AckGamepakIrq,
#if (GAME_TITLE_ACTIVE != GAME_TITLE_SA3)
    NULL,
#endif
};

// Result of these:
// FALSE: Not currently in vblank
// TRUE:  Currently in VBlank /
CoreVBlankStageFn const kVBlankStages[] = {
    Core_FlushGraphicsCopyQueue,
    BgLayer_FillQueuedRects,
#ifndef COLLECT_RINGS_ROM
    BgLayer_DrawQueuedSprites,
#endif
    BgLayer_ProcessCopyQueue,
};

#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
// Multiboot area?
extern u8 gMultiBootAssetBlock[0xA000];
extern void PaletteFilter_ResetRgbMap(void);
extern void GbPlayer_UpdateFrame(void);
void Core_EnterSleepMode(void); // inside core.c in SA3

// TODO: All DMAs are followed by a DmaWait(3) call in SA3... is this global and should be part of the macros?
void Core_BootEngine(void)
#else
// TODO: All DMAs are followed by a DmaWait(3) call in SA3... is this global and should be part of the macros?
void Core_BootEngine(void)
#endif
{
    s16 i;
    u16 errorIdentifying;

#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
#ifndef NON_MATCHING
    // TODO: Fake-match: shift GCSE expr_hash_table_size / pseudo order so
    // gBgUploadQueueWrite gets r8 and gGfxUploadQueueWrite gets ip (0 insns emitted).
    i = 0;
    i = 1;
    i = 2;
    i = 3;
    i = 4;
    i = 5;
    i = 6;
    i = 7;
    i = 8;
    i = 9;
    i = 10;
#endif
    REG_IME = 0;
#endif
    REG_WAITCNT = WAITCNT_PREFETCH_ENABLE | WAITCNT_WS0_S_1 | WAITCNT_WS0_N_3;
    gCoreFlags = 0;
    gCoreFlagsLatched = 0;
#if (ENGINE_REV_ACTIVE >= ENGINE_REV_3)
    gCoreInitSentinel = ~0;
#endif

#ifndef COLLECT_RINGS_ROM
    if ((REG_RCNT & 0xC000) != 0x8000) {
        gCoreFlags = FLAGS_SIO_ACTIVE_AT_BOOT;

#if (ENGINE_REV_ACTIVE != ENGINE_REV_3)
        DmaCopy16(3, (void *)OBJ_VRAM0, EWRAM_START + 0x3B000, 0x5000);
#else
        DmaCopy16(3, BG_SCREEN_ADDR(24), gMultiBootAssetBlock, sizeof(gMultiBootAssetBlock));
        DmaWait(3);
#endif
    }
#endif

    // Skip the intro if these
    // 4 buttons are pressed
    if (gHeldKeys == (START_BUTTON | SELECT_BUTTON | B_BUTTON | A_BUTTON)) {
        gCoreFlags |= SYS_FLAG_BYPASS_INTRO;
    } else {
#if (ENGINE_REV_ACTIVE != ENGINE_REV_3)
        gCoreFlags &= ~SYS_FLAG_BYPASS_INTRO;
#else
        gCoreFlags = 0;
#endif
    }

#if COLLECT_RINGS_ROM
    DmaCopy16(3, (void *)OBJ_VRAM0, (void *)(EWRAM_START + 0x3b000), 0x5000);
#else
    DmaFill32(3, 0, (void *)VRAM, VRAM_SIZE);
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    DmaWait(3);
#endif
#endif
    DmaFill32(3, 0, (void *)OAM, OAM_SIZE);
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    DmaWait(3);
#endif
    DmaFill32(3, 0, (void *)PLTT, PLTT_SIZE);
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    DmaWait(3);
#endif

#if (ENGINE_REV_ACTIVE != ENGINE_REV_3)
    gVBlankResumeStage = VBLANK_STAGE_COMPLETE;
    gBgUploadQueueRead = 0;
    gBgUploadQueueWrite = 0;
    gBgSpriteListCount = 0;
    gGfxUploadQueueRead = 0;
    gGfxUploadQueueWrite = 0;
#else
    gVBlankResumeStage = VBLANK_STAGE_COMPLETE;
    gBgUploadQueueRead = 0;
    gBgUploadQueueWrite = 0;
    gBgSpriteListCount = 0;
    gGfxUploadQueueRead = 0;
    gGfxUploadQueueWrite = 0;
#endif
    DmaFill32(3, 0, gBgFillRects, sizeof(gBgFillRects));
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    DmaWait(3);
#endif

    // TODO: sort out this type
    *(u32 *)gBgFillTiles = 0;

    DmaFill32(3, 0, gBgScrollShadow, sizeof(gBgScrollShadow));
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    DmaWait(3);
#endif

    gSpriteViewShift.x = 0;
    gSpriteViewShift.y = 0;

    gDisplayControl = DISPCNT_FORCED_BLANK;

    DmaFill32(3, 0, gGfxUploadQueue, sizeof(gGfxUploadQueue));
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    DmaWait(3);
#endif

    gOamNodeNext = 0;
    gOamPausedCount = 0;

    DmaFill16(3, 0x200, gOamShadow, sizeof(gOamShadow));
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    DmaWait(3);
#endif
    DmaFill16(3, 0x200, gOamNodePool, sizeof(gOamNodePool));
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    DmaWait(3);
#endif
    DmaFill32(3, ~0, gOamOrderHeads, sizeof(gOamOrderHeads));
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    DmaWait(3);
#endif
    DmaFill32(3, ~0, gOamOrderTails, sizeof(gOamOrderTails));
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    DmaWait(3);
#endif
    DmaFill32(3, 0, gObjPaletteShadow, sizeof(gObjPaletteShadow));
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    DmaWait(3);
#endif
    DmaFill32(3, 0, gBgPaletteShadow, sizeof(gBgPaletteShadow));
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    DmaWait(3);
    PaletteFilter_ResetRgbMap();
#endif

    // BG2
    gBgAffineParams[0].dxPerCol = 0x100;
    gBgAffineParams[0].dxPerRow = 0;
    gBgAffineParams[0].dyPerCol = 0;
    gBgAffineParams[0].pd = 0x100;
    gBgAffineParams[0].x = 0;
    gBgAffineParams[0].y = 0;

    // BG3
    gBgAffineParams[1].dxPerCol = 0x100;
    gBgAffineParams[1].dxPerRow = 0;
    gBgAffineParams[1].dyPerCol = 0;
    gBgAffineParams[1].pd = 0x100;
    gBgAffineParams[1].x = 0;
    gBgAffineParams[1].y = 0;

#if (ENGINE_REV_ACTIVE >= ENGINE_REV_3)
    gAffineSlotNext = 0;
#endif
    gSpriteAffineRotation = 0;
    gSpriteAffineScaleX = Q(1);
    gSpriteAffineScaleY = Q(1);
    gSpriteTransformReservedA = 0;
    gSpriteTransformReservedB = 0;
    gSpriteAffineOriginX = 0;
    gSpriteAffineOriginY = 0;
    gSpriteTransformPositionScale = Q(1);

    gWindowRegs[WINREG_WIN0H] = 0;
    gWindowRegs[WINREG_WIN1H] = 0;
    gWindowRegs[WINREG_WIN0V] = 0;
    gWindowRegs[WINREG_WIN1V] = 0;
    gWindowRegs[WINREG_WININ] = 0;
    gWindowRegs[WINREG_WINOUT] = 0;

    gBlendRegs.ctrlBits = 0;
    gBlendRegs.alphaWeights = 0;
    gBlendRegs.fadeAmount = 0;

#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA2)
    gMosaicReg = 0;
#endif

    gRngState = 0;

    for (i = 0; i < 10; i++) {
        gKeyRepeatInitialDelay[i] = 20;
        gKeyRepeatHoldDelay[i] = 8;
    }

#ifndef COLLECT_RINGS_ROM
    gInputTapeState.mode = INPUT_TAPE_IDLE;
    gHeldKeysRaw = 0;
    gInputTapeSource = NULL;
#endif
    gFrameCounter = 0;

#if defined(APPLY_ORIGINAL_BUGFIXES) && (defined(NON_MATCHING) || (ENGINE_REV_ACTIVE != ENGINE_REV_3))
    for (i = 0; i < ARRAY_COUNT(kIrqVectorTemplate); i++)
#else
    for (i = 0; i < 15; i++)
#endif
    {
        gIrqVectorTable[i] = (IrqHandler)kIrqVectorTemplate[i];
    }

    DmaFill32(3, 0, &gHBlankScrollBuffers, sizeof(gHBlankScrollBuffers));
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    DmaWait(3);
#endif

    gHBlankScrollFront = gHBlankScrollBuffers[0];
    gHBlankScrollBack = gHBlankScrollBuffers[1];
    gHBlankDmaDest = NULL;
    gHBlankDmaBytes = 0;
    gHBlankQueueCount = 0;
    gHBlankActiveCount = 0;

    DmaFill32(3, 0, gHBlankQueue, sizeof(gHBlankQueue));
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    DmaWait(3);
#endif
    DmaFill32(3, 0, gHBlankActive, sizeof(gHBlankQueue));
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    DmaWait(3);
#endif

    gVBlankQueueCount = 0;
    gVBlankActiveCount = 0;

    DmaFill32(3, 0, gVBlankQueue, sizeof(gVBlankQueue));
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    DmaWait(3);
#endif
    DmaFill32(3, 0, gVBlankActive, sizeof(gVBlankActive));
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    DmaWait(3);
#endif

    m4aSoundInit();
    m4aSoundMode(DEFAULT_SOUND_MODE);

    gSoundTickPending = TRUE;

    Tasks_Reset();
#ifndef COLLECT_RINGS_ROM
    EwramHeap_Setup();
#endif

    // TILE_HEAP_SEGMENT_TOTAL / 256 max useable segments
    gVramHeapCapacityTiles = TILE_HEAP_SEGMENT_TOTAL * TILE_HEAP_UNITS_PER_SEGMENT;
    gVramHeapBase = OBJ_VRAM1 - (TILE_HEAP_LEAD_TILES * TILE_SIZE_4BPP);

    VramHeap_ClearAll();

#if COLLECT_RINGS_ROM
    gCoreFlags |= SYS_FLAG_SAVE_UNAVAILABLE;
#else
    errorIdentifying = IdentifyFlash();
    if (errorIdentifying) {
        gCoreFlags |= SYS_FLAG_SAVE_UNAVAILABLE;
    } else {
        SetFlashTimerIntr(1, &gIrqVectorTable[5]);
    }
#endif

    // Setup interrupt vector
#if PLATFORM_GBA
    // On GBA the function gets pushed into IWRAM because executing it there is very,
    // very fast
    DmaCopy32(3, IntrMain, gIrqDispatcherRamCopy, sizeof(gIrqDispatcherRamCopy));
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    DmaWait(3);
#endif
    INTR_VECTOR = (void *)gIrqDispatcherRamCopy;
#else
    // On platforms where the whole program is in main RAM anyway, that is not necessary
    INTR_VECTOR = IntrMain;
#endif

#if (ENGINE_REV_ACTIVE != ENGINE_REV_3)
    REG_IME = INTR_FLAG_VBLANK;
    REG_IE = INTR_FLAG_VBLANK;
    REG_DISPSTAT = DISPSTAT_HBLANK_INTR | DISPSTAT_VBLANK_INTR;
#else
    REG_IE = INTR_FLAG_VBLANK;
    REG_DISPSTAT = DISPSTAT_HBLANK_INTR | DISPSTAT_VBLANK_INTR;
    REG_IME = INTR_FLAG_VBLANK;
#endif

    // Setup multi sio
    DmaFill32(3, 0, &gLinkSioOutbox, sizeof(gLinkSioOutbox));
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    DmaWait(3);
#endif
    DmaFill32(3, 0, gLinkSioInbox, sizeof(gLinkSioInbox));
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    DmaWait(3);
#endif
    gLinkSioStatus = 0;
    gLinkSioActive = FALSE;

    LinkSio_Setup(0);

#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    gGbPlayerRumbleCommand = 0;
    gGbPlayerRumbleScript = 0;
    gGbPlayerRumbleFramesLeft = 0;
#endif
}

void Core_RunFrameLoop(void)
{
#if !PLATFORM_WIN32
    while (TRUE)
#endif
    {
        gSoundTickPending = FALSE;
#if (ENGINE_REV_ACTIVE != ENGINE_REV_3)
        if (!(gCoreFlags & FLAGS_NO_DMA_NO_SOUND)) {
            m4aSoundMain();
        }
#else
        if (gCoreFlags & FLAGS_REQUEST_SLEEP_MODE) {
            Core_EnterSleepMode();
        }
#endif

        if (gVBlankResumeStage == VBLANK_STAGE_COMPLETE) {
            Core_PollInput();

            if (gLinkSioActive) {
                gLinkSioStatus = LinkSio_Poll(&gLinkSioOutbox, gLinkSioInbox, 0);
            }
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
            else if ((gCoreFlags & (SYS_FLAG_GB_PLAYER_HOST | FLAGS_PALETTE_FILTER_BG)) == SYS_FLAG_GB_PLAYER_HOST) {
                GbPlayer_UpdateFrame();
            }
#endif

            Tasks_RunAll();
        }

        gCoreFlagsLatched = gCoreFlags;
        VBlankIntrWait();

#if (ENGINE_REV_ACTIVE >= ENGINE_REV_3)
        gAffineSlotNext = 0;
#endif
#ifndef COLLECT_RINGS_ROM
        if (gCoreFlags & FLAGS_NO_DMA_NO_SOUND) {
            Core_PushScreenStateCpu();

            if (!(gCoreFlags & SYS_FLAG_GAME_PAUSED)) {
                Core_ResetFrameStateCpu();
            }
        } else
#endif
        {
            Core_PushScreenStateDma();

            if (!(gCoreFlags & SYS_FLAG_GAME_PAUSED)) {
                Core_ResetFrameStateDma();
            }
        }

        if (gCoreFlags & SYS_FLAG_GAME_PAUSED) {
            gCoreFlags |= FLAGS_PAUSE_LATCHED;
        } else {
            gCoreFlags &= ~FLAGS_PAUSE_LATCHED;
        }
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
        if (!(gCoreFlags & FLAGS_NO_DMA_NO_SOUND)) {
            m4aSoundMain();
        }
#endif

        // Wait for vblank to finish
        while (REG_DISPSTAT & DISPSTAT_VBLANK)
            ;
    };
}

void Core_PushScreenStateDma(void)
{
    u8 i, j = 0;
    REG_DISPCNT = gDisplayControl;
    DmaCopy32(3, gBgControlRegs, (void *)REG_ADDR_BG0CNT, sizeof(gBgControlRegs));

    if (gCoreFlags & SYS_FLAG_BG_PAL_DIRTY) {
        DmaCopy32(3, gBgPaletteShadow, (void *)BG_PLTT, BG_PLTT_SIZE);
        gCoreFlags ^= SYS_FLAG_BG_PAL_DIRTY;
    }

    if (gCoreFlags & SYS_FLAG_OBJ_PAL_DIRTY) {
        DmaCopy32(3, gObjPaletteShadow, (void *)OBJ_PLTT, OBJ_PLTT_SIZE);
        gCoreFlags ^= SYS_FLAG_OBJ_PAL_DIRTY;
    }

    DmaCopy32(3, gWindowRegs, (void *)REG_ADDR_WIN0H, sizeof(gWindowRegs));
    DmaCopy16(3, &gBlendRegs, (void *)REG_ADDR_BLDCNT, 6);
#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA2)
#ifdef APPLY_ORIGINAL_BUGFIXES
    DmaCopy16(3, &gMosaicReg, (void *)REG_ADDR_MOSAIC, sizeof(gMosaicReg));
#else
    // BUG: For some reason, even though the var
    // is only 2 they chose to copy 4 bytes, oops
    DmaCopy16(3, &gMosaicReg, (void *)REG_ADDR_MOSAIC, 4);
#endif
#endif
    DmaCopy16(3, gBgScrollShadow, (void *)REG_ADDR_BG0HOFS, sizeof(gBgScrollShadow));
    DmaCopy32(3, &gBgAffineParams, (void *)REG_ADDR_BG2PA, sizeof(gBgAffineParams));

    if (gCoreFlags & SYS_FLAG_HBLANK_HOOKS_ON) {
        REG_IE |= INTR_FLAG_HBLANK;
        DmaFill32(3, 0, gHBlankActive, sizeof(gHBlankActive));
        if (gHBlankQueueCount != 0) {
            DmaCopy32(3, gHBlankQueue, gHBlankActive, gHBlankQueueCount * sizeof(HBlankHandler));
        }
        gHBlankActiveCount = gHBlankQueueCount;
    } else {
        REG_IE &= ~INTR_FLAG_HBLANK;
        gHBlankActiveCount = 0;
    }

    if (gCoreFlags & SYS_FLAG_HBLANK_BUFFER_COPY) {

        DmaCopy16(3, gHBlankScrollFront, gHBlankDmaDest, gHBlankDmaBytes);
    }

    if (gVBlankResumeStage == VBLANK_STAGE_COMPLETE) {
        SpriteOam_FlushOrdered();
        DmaCopy16(3, gOamShadow + (OAM_ENTRY_COUNT / 4) * 0, (void *)OAM + (OAM_ENTRY_COUNT * (OAM_DATA_SIZE_AFFINE / 4) * 0),
                  OAM_SIZE / 4);
        DmaCopy16(3, gOamShadow + (OAM_ENTRY_COUNT / 4) * 1, (void *)OAM + (OAM_ENTRY_COUNT * (OAM_DATA_SIZE_AFFINE / 4) * 1),
                  OAM_SIZE / 4);
        DmaCopy16(3, gOamShadow + (OAM_ENTRY_COUNT / 4) * 2, (void *)OAM + (OAM_ENTRY_COUNT * (OAM_DATA_SIZE_AFFINE / 4) * 2),
                  OAM_SIZE / 4);
        DmaCopy16(3, gOamShadow + (OAM_ENTRY_COUNT / 4) * 3, (void *)OAM + (OAM_ENTRY_COUNT * (OAM_DATA_SIZE_AFFINE / 4) * 3),
                  OAM_SIZE / 4);
    }

    for (i = 0; i < gVBlankActiveCount; i++) {
#ifdef APPLY_ORIGINAL_BUGFIXES
        if (gVBlankActive[i] != NULL)
#endif
        {
            gVBlankActive[i]();
        }
    }

    if (gCoreFlags & SYS_FLAG_VBLANK_HOOKS_ON) {
        DmaFill32(3, 0, gVBlankActive, sizeof(gVBlankActive));
        if (gVBlankQueueCount != 0) {
            DmaCopy32(3, gVBlankQueue, gVBlankActive, gVBlankQueueCount * sizeof(IrqHandler));
        }
        gVBlankActiveCount = gVBlankQueueCount;
    } else {
        gVBlankActiveCount = 0;
    }

    j = gVBlankResumeStage;
    if (j == VBLANK_STAGE_COMPLETE) {
        j = 0;
    }

    gVBlankResumeStage = VBLANK_STAGE_COMPLETE;

#if PORTABLE
    // TEMP/HACK: Always call all funcs
    //            Remove #if when all kVBlankStages match
    j = 0;
#endif

    for (; j < ARRAY_COUNT(kVBlankStages); j++) {
#if PORTABLE
        // TEMP/HACK
        kVBlankStages[j]();
#else
        if (kVBlankStages[j]() == 0) {
            gVBlankResumeStage = j;
            break;
        }
#endif
    }
}

void Core_ResetFrameStateDma(void)
{
    gHBlankQueueCount = 0;

    gCoreFlags &= ~SYS_FLAG_HBLANK_HOOKS_ON;
    if (!(gCoreFlags & FLAGS_FREEZE_HBLANK_BUFFERS)) {
#if ((GAME_TITLE_ACTIVE == GAME_TITLE_SA1) || (GAME_TITLE_ACTIVE == GAME_TITLE_SA3))
        if (gHBlankScrollFront == gHBlankScrollBuffers[0]) {
            gHBlankScrollFront = gHBlankScrollBuffers[1];
            gHBlankScrollBack = gHBlankScrollBuffers[0];
        } else {
            gHBlankScrollFront = gHBlankScrollBuffers[0];
            gHBlankScrollBack = gHBlankScrollBuffers[1];
        }
#else
        if (gHBlankScrollFront == gBgOffsetsPrimary) {
            gHBlankScrollFront = gBgOffsetsSecondary;
            gHBlankScrollBack = gBgOffsetsPrimary;
        } else {
            gHBlankScrollFront = gBgOffsetsPrimary;
            gHBlankScrollBack = gBgOffsetsSecondary;
        }
#endif
    }
    gCoreFlags &= ~SYS_FLAG_HBLANK_BUFFER_COPY;
    DmaFill16(3, 0x200, gOamShadow + (OAM_ENTRY_COUNT / 4) * 0, OAM_SIZE / 4);
    DmaFill16(3, 0x200, gOamShadow + (OAM_ENTRY_COUNT / 4) * 1, OAM_SIZE / 4);
    DmaFill16(3, 0x200, gOamShadow + (OAM_ENTRY_COUNT / 4) * 2, OAM_SIZE / 4);
    DmaFill16(3, 0x200, gOamShadow + (OAM_ENTRY_COUNT / 4) * 3, OAM_SIZE / 4);

    gVBlankQueueCount = 0;
    gCoreFlags &= ~SYS_FLAG_VBLANK_HOOKS_ON;
}

#ifndef COLLECT_RINGS_ROM
void Core_PushScreenStateCpu(void)
{
    u8 i, j = 0;
    REG_DISPCNT = gDisplayControl;
    CpuCopy32(gBgControlRegs, (void *)REG_ADDR_BG0CNT, sizeof(gBgControlRegs));

    if (gCoreFlags & SYS_FLAG_BG_PAL_DIRTY) {
        CpuFastCopy(gBgPaletteShadow, (void *)BG_PLTT, BG_PLTT_SIZE);
        gCoreFlags ^= SYS_FLAG_BG_PAL_DIRTY;
    }

    if (gCoreFlags & SYS_FLAG_OBJ_PAL_DIRTY) {
        CpuFastCopy(gObjPaletteShadow, (void *)OBJ_PLTT, OBJ_PLTT_SIZE);
        gCoreFlags ^= SYS_FLAG_OBJ_PAL_DIRTY;
    }

    CpuCopy32(gWindowRegs, (void *)REG_ADDR_WIN0H, sizeof(gWindowRegs));
    CpuCopy16(&gBlendRegs, (void *)REG_ADDR_BLDCNT, 6);
#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA2)
#ifdef APPLY_ORIGINAL_BUGFIXES
    CpuCopy16(&gMosaicReg, (void *)REG_ADDR_MOSAIC, sizeof(gMosaicReg));
#else
    // BUG: For some reason, even though the var
    // is only 2 they chose to copy 4 bytes, oops
    CpuCopy16(&gMosaicReg, (void *)REG_ADDR_MOSAIC, 4);
#endif
#endif
    CpuCopy16(gBgScrollShadow, (void *)REG_ADDR_BG0HOFS, sizeof(gBgScrollShadow));
    CpuCopy32(&gBgAffineParams, (void *)REG_ADDR_BG2PA, sizeof(gBgAffineParams));

    if (gCoreFlags & SYS_FLAG_HBLANK_HOOKS_ON) {
        REG_IE |= INTR_FLAG_HBLANK;
        CpuFastFill(NULL, gHBlankActive, sizeof(gHBlankActive));
        if (gHBlankQueueCount != 0) {
            CpuFastSet(gHBlankQueue, gHBlankActive, gHBlankQueueCount);
        }
        gHBlankActiveCount = gHBlankQueueCount;
    } else {
        REG_IE &= ~INTR_FLAG_HBLANK;
        gHBlankActiveCount = 0;
    }

    if (gVBlankResumeStage == VBLANK_STAGE_COMPLETE) {
        SpriteOam_FlushOrdered();
        CpuFastCopy(gOamShadow, (void *)OAM, OAM_SIZE);
    }

    for (i = 0; i < gVBlankActiveCount; i++) {
        gVBlankActive[i]();
    }

    if (gCoreFlags & 0x10) {
        CpuFastFill(NULL, gVBlankActive, sizeof(gVBlankActive));
        if (gVBlankQueueCount != 0) {
            CpuFastSet(gVBlankQueue, gVBlankActive, gVBlankQueueCount);
        }
        gVBlankActiveCount = gVBlankQueueCount;
    } else {
        gVBlankActiveCount = 0;
    }

    j = gVBlankResumeStage;
    if (j == VBLANK_STAGE_COMPLETE) {
        j = 0;
    }

    gVBlankResumeStage = VBLANK_STAGE_COMPLETE;
    for (; j < ARRAY_COUNT(kVBlankStages); j++) {
        if (kVBlankStages[j]() == FALSE) {
            gVBlankResumeStage = j;
            break;
        }
    }
}
#endif

void Core_HandleVBlank(void)
{
    u16 keys;
    DmaStop(0);
    m4aSoundVSync();
    INTR_CHECK |= 1;
    gSoundTickPending = TRUE;

    if (gCoreFlagsLatched & SYS_FLAG_HBLANK_BUFFER_COPY) {
        REG_IE |= INTR_FLAG_HBLANK;
        DmaWait(0);

        DmaCopy16(0, gHBlankScrollFront, gHBlankDmaDest, gHBlankDmaBytes);
        DmaSet(0, gHBlankScrollFront + gHBlankDmaBytes, gHBlankDmaDest,
               ((DMA_ENABLE | DMA_START_HBLANK | DMA_REPEAT | DMA_DEST_RELOAD) << 16) | (gHBlankDmaBytes >> 1));

    } else if (gHBlankDmaDest) {
        REG_IE &= ~INTR_FLAG_HBLANK;
        gHBlankDmaDest = NULL;
    }

    if (gCoreFlagsLatched & FLAGS_ENABLE_VCOUNT_INTR) {
        REG_DISPSTAT |= DISPSTAT_VCOUNT_INTR;
        REG_DISPSTAT &= 0xff;
        REG_DISPSTAT |= gVCountIntrLine << 8;
        REG_DISPSTAT &= ~DISPSTAT_VCOUNT;
        REG_DISPSTAT |= DISPSTAT_VCOUNT_INTR;
        REG_IE |= INTR_FLAG_VCOUNT;
    } else {
        REG_DISPSTAT &= ~DISPSTAT_VCOUNT;
        REG_DISPSTAT &= ~DISPSTAT_VCOUNT_INTR;
        REG_IE &= ~INTR_FLAG_VCOUNT;
    }

#ifndef COLLECT_RINGS_ROM
    if (!(gCoreFlagsLatched & FLAGS_BLOCK_SOFT_RESET)) {
        keys = ~REG_KEYINPUT & (START_BUTTON | SELECT_BUTTON | B_BUTTON | A_BUTTON);
        if (keys == (START_BUTTON | SELECT_BUTTON | B_BUTTON | A_BUTTON)) {
            gCoreFlags |= FLAGS_BLOCK_SOFT_RESET;
            REG_IE = 0;
            REG_IME = 0;
            REG_DISPSTAT = DISPCNT_MODE_0;
#if (ENGINE_REV_ACTIVE != ENGINE_REV_3)
            // TODO: Maybe APPLY_ORIGINAL_BUGFIXES?
            m4aMPlayAllStop();
            m4aSoundVSyncOff();
#endif
            gCoreFlags &= ~SYS_FLAG_HBLANK_BUFFER_COPY;
            DmaStop(0);
            DmaStop(1);
            DmaStop(2);
            DmaStop(3);
            gHeldKeys = keys;
            SoftReset(0x20);
        }
    }
#endif

    gFrameCounter++;
    REG_IF = INTR_FLAG_VBLANK;
}

// TODO: Fix Core_FlushGraphicsCopyQueue so no need to cast
struct CoreCopyJob {
    uintptr_t src;
    uintptr_t dstAddr;
    u16 byteCount;
};

#define GFX_COPY_SLICE_BYTES 1024

bool32 Core_FlushGraphicsCopyQueue(void)
{
    u32 offset;
#ifndef NON_MATCHING
    struct CoreCopyJob *graphics;
#else
    struct GfxCopyDesc *graphics;
#endif

    while (gGfxUploadQueueRead != gGfxUploadQueueWrite) {
#if (ENGINE_REV_ACTIVE != ENGINE_REV_3)
        graphics = (void *)gGfxUploadQueue[gGfxUploadQueueRead];
#else
        graphics = (void *)&gGfxUploadQueue[gGfxUploadQueueRead];
#endif

        if (graphics->byteCount != 0) {
            for (offset = 0; graphics->byteCount > 0; offset += GFX_COPY_SLICE_BYTES) {
                if (graphics->byteCount > GFX_COPY_SLICE_BYTES) {
#ifdef APPLY_ORIGINAL_BUGFIXES
                    if ((graphics->src != 0) && (graphics->dstAddr != 0))
#endif
                    {
#if (RENDERER == RENDERER_SOFTWARE)
                        DmaCopy16(3, (void *)(graphics->src + offset), (void *)(graphics->dstAddr + offset), GFX_COPY_SLICE_BYTES);
#endif
                        graphics->byteCount -= GFX_COPY_SLICE_BYTES;
                    }
#ifdef APPLY_ORIGINAL_BUGFIXES
                    else {
                        graphics->byteCount = 0;
                    }
#endif
                } else {
#ifdef APPLY_ORIGINAL_BUGFIXES
                    if ((graphics->src != 0) && (graphics->dstAddr != 0))
#endif
                    {
#if (RENDERER == RENDERER_SOFTWARE)
                        DmaCopy16(3, (void *)(graphics->src + offset), (void *)(graphics->dstAddr + offset), graphics->byteCount);
#endif
                    }
                    graphics->byteCount = 0;
                }
            }
        }
#if (defined(APPLY_ORIGINAL_BUGFIXES) && (ENGINE_REV_ACTIVE != ENGINE_REV_3))
        // NOTE: Technically not necessary, but it's a bit cleaner this way.
        if (graphics->size == 0) {
            gGfxUploadQueue[gGfxUploadQueueRead] = NULL;
        }
#endif

        VRAM_COPY_CURSOR_ADVANCE(gGfxUploadQueueRead);

        // TODO: Once REG_DISPSTAT gets set correctly, and all graphics functions match, remove this #if.
        //       Otherwise graphics will not get copied properly.
#if !PORTABLE
        if (!(REG_DISPSTAT & DISPSTAT_VBLANK)) {
            return FALSE;
        }
#endif
    }

    return TRUE;
}

void Core_PollInput(void)
{
    s8 i;
    u8 *repeatKeyCounters = gKeyRepeatCountdown, *firstIntervals = gKeyRepeatInitialDelay,
       *continuedHoldIntervals = gKeyRepeatHoldDelay;

    gHeldKeys = (~REG_KEYINPUT & KEYS_MASK);

    // My guess is that whilst the input recorder
    // is running we still want to know the actual
    // input. For example; to be able to know when
    // to exit the demo
    gHeldKeysRaw = gHeldKeys;

#ifndef COLLECT_RINGS_ROM
    if (gInputTapeState.mode == INPUT_TAPE_WRITING) {
        InputTape_Append(gHeldKeys);
    } else if (gInputTapeState.mode == INPUT_TAPE_READING) {
        gHeldKeys = InputTape_ReadNext();
    }
#endif

    gKeysDown = (gHeldKeys ^ gHeldKeysPrev) & gHeldKeys;
    gKeysUp = (gHeldKeys ^ gHeldKeysPrev) & gHeldKeysPrev;
    gHeldKeysPrev = gHeldKeys;

    // Repeated keys will be the currently pressed keys
    gKeysAutoRepeat = gKeysDown;

    // Calculate the next repeated state for every key
    for (i = 0; i < 10; i++) {
        if (!BIT_EXTRACT(gHeldKeys, i)) {
            // If a key is not pressed, reset its counter
            // to the settings for that key's
            // first repeat interval
            repeatKeyCounters[i] = firstIntervals[i];
        } else if (repeatKeyCounters[i] > 0) {
            // If the key is not yet ready to be repeated
            // continue to wait
            repeatKeyCounters[i]--;
        } else {
            // If the key is ready to be repeated,
            // add the key to the repeated keys
            gKeysAutoRepeat |= 1 << i;
            // And reset its counter to the settings
            // for continued hold interval
            repeatKeyCounters[i] = continuedHoldIntervals[i];
        }
    }
}

#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
void Core_EnterSleepMode(void)
{
    volatile u16 savedDispCnt;
    volatile u16 savedIe;
    volatile u32 savedFlagsPreVBlank;
    volatile u16 savedDispStat;

    m4aMPlayAllStop();
    m4aSoundVSyncOff();
    savedFlagsPreVBlank = gCoreFlagsLatched;
    gCoreFlagsLatched |= 0x8000;
    savedDispCnt = REG_DISPCNT;
    savedDispStat = REG_DISPSTAT;
    REG_DISPCNT = 0x80U;
    REG_KEYCNT = 0x8304;
    REG_IME = 0;
    REG_DISPSTAT = 0;
    savedIe = REG_IE;
    REG_IE = INTR_FLAG_KEYPAD;
    REG_IE |= INTR_FLAG_GAMEPAK;
    REG_IME = 1;
    SoundBiasReset();
    Stop();
    SoundBiasSet();
    REG_IME = 0;
    REG_IE = savedIe;
    REG_IME = 1;
    REG_DISPSTAT = savedDispStat;
    VBlankIntrWait();
    REG_DISPCNT = savedDispCnt;
    gCoreFlagsLatched = savedFlagsPreVBlank;
    gCoreFlags &= ~FLAGS_REQUEST_SLEEP_MODE;
    m4aSoundVSyncOn();
}
#endif // (ENGINE_REV_ACTIVE == ENGINE_REV_3)

static void Core_RunHBlankHandlers(void)
{
    u8 i;
    int_vcount vcount = *(volatile int_vcount *)&REG_VCOUNT;

    if (vcount < DISPLAY_HEIGHT) {
        for (i = 0; i < gHBlankActiveCount; i++) {
            gHBlankActive[i](vcount);
        }
    }

    REG_IF = INTR_FLAG_HBLANK;
}

static void Core_AckVCountIrq(void) { REG_IF = INTR_FLAG_VCOUNT; }
static void Core_AckDma0Irq(void) { REG_IF = INTR_FLAG_DMA0; }
static void Core_AckDma1Irq(void) { REG_IF = INTR_FLAG_DMA1; }
static void Core_AckDma2Irq(void) { REG_IF = INTR_FLAG_DMA2; }
static void Core_AckDma3Irq(void) { REG_IF = INTR_FLAG_DMA3; }
static void Core_AckTimer0Irq(void) { REG_IF = INTR_FLAG_TIMER0; }
static void Core_AckTimer1Irq(void) { REG_IF = INTR_FLAG_TIMER1; }
static void Core_AckTimer2Irq(void) { REG_IF = INTR_FLAG_TIMER2; }
#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
static void Core_AckTimer3Irq(void) { REG_IF = INTR_FLAG_TIMER3; }
#endif
static void Core_AckKeypadIrq(void) { REG_IF = INTR_FLAG_KEYPAD; }
static void Core_AckGamepakIrq(void) { REG_IF = INTR_FLAG_GAMEPAK; }
static void Core_NoOp(void) { }

#if ((GAME_TITLE_ACTIVE == GAME_TITLE_SA1) || (GAME_TITLE_ACTIVE == GAME_TITLE_SA3))
static void Core_ResetFrameStateCpu(void)
{
    gHBlankQueueCount = 0;

    gCoreFlags &= ~SYS_FLAG_HBLANK_HOOKS_ON;
    if (!(gCoreFlags & FLAGS_FREEZE_HBLANK_BUFFERS)) {
        if (gHBlankScrollFront == gHBlankScrollBuffers) {
            gHBlankScrollFront = &gHBlankScrollBuffers[1];
            gHBlankScrollBack = &gHBlankScrollBuffers[0];
        } else {
            gHBlankScrollFront = &gHBlankScrollBuffers[0];
            gHBlankScrollBack = &gHBlankScrollBuffers[1];
        }
    }
    gCoreFlags &= ~SYS_FLAG_HBLANK_BUFFER_COPY;
    CpuFastFill(0x200, gOamShadow, sizeof(gOamShadow));
    gVBlankQueueCount = 0;
    gCoreFlags &= ~SYS_FLAG_VBLANK_HOOKS_ON;
}
#else
#ifndef COLLECT_RINGS_ROM
static void Core_ResetFrameStateCpu(void)
{
    gHBlankQueueCount = 0;

    gCoreFlags &= ~SYS_FLAG_HBLANK_HOOKS_ON;
    if (!(gCoreFlags & FLAGS_FREEZE_HBLANK_BUFFERS)) {
        if (gHBlankScrollFront == gBgOffsetsPrimary) {
            gHBlankScrollFront = gBgOffsetsSecondary;
            gHBlankScrollBack = gBgOffsetsPrimary;
        } else {
            gHBlankScrollFront = gBgOffsetsPrimary;
            gHBlankScrollBack = gBgOffsetsSecondary;
        }
    }
    gCoreFlags &= ~SYS_FLAG_HBLANK_BUFFER_COPY;
    CpuFastFill(0x200, gOamShadow, sizeof(gOamShadow));
    gVBlankQueueCount = 0;
    gCoreFlags &= ~SYS_FLAG_VBLANK_HOOKS_ON;
}
#endif
#endif
