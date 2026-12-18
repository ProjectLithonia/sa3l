#include "global.h"
#include "core.h"
#include "flags.h"
#include "sprite.h"
#include "tilemap.h"
#include "trig.h"
#include "lib/m4a/m4a.h"

#include "animation_commands.h"

static AnimStepResult BgAnimCmd_UploadTiles(void *, SpriteInstance *);
static AnimStepResult BgAnimCmd_UploadPalette(void *, SpriteInstance *);
static AnimStepResult BgAnimCmd_LoopBack(void *, SpriteInstance *);
static AnimStepResult BgAnimCmd_Finish(void *, SpriteInstance *);
static AnimStepResult BgAnimCmd_TriggerSound(void *, SpriteInstance *);
static AnimStepResult BgAnimCmd_InstallHitbox(void *, SpriteInstance *);
static AnimStepResult BgAnimCmd_OffsetSprite(void *, SpriteInstance *);
static AnimStepResult BgAnimCmd_SkipOp8(void *, SpriteInstance *);
static AnimStepResult BgAnimCmd_SwitchAnim(void *, SpriteInstance *);
static AnimStepResult BgAnimCmd_SkipOp10(void *, SpriteInstance *);
static AnimStepResult BgAnimCmd_IgnorePriority(void *, SpriteInstance *);
static AnimStepResult BgAnimCmd_IgnoreOamOrder(void *, SpriteInstance *);

extern void PaletteFilter_UploadBgThroughMap(const u16 *pal, u8 paletteOffset, u16 palSize);

const AnimOpHandler kBgAnimCmdHandlers[12] = {
    BgAnimCmd_UploadTiles,        BgAnimCmd_UploadPalette, BgAnimCmd_LoopBack,          BgAnimCmd_Finish,
    BgAnimCmd_TriggerSound, BgAnimCmd_InstallHitbox,  BgAnimCmd_OffsetSprite,   BgAnimCmd_SkipOp8,
    BgAnimCmd_SwitchAnim, BgAnimCmd_SkipOp10,         BgAnimCmd_IgnorePriority, BgAnimCmd_IgnoreOamOrder,
};

#define ANIM_SCRIPT_AT(script, cursor) ((void *)(script) + (cursor * sizeof(s32)))

#define PTR_BYTE_OFFSET(ptr, index) (void *)&(((u8 *)(ptr))[(index)])

void BgLayer_RenderTilemap(BgLayerState *background)
{
    struct StageMapHeader *mapHeader = (struct StageMapHeader *)gTilemapTable[background->mapAssetId];
    const u16 *pal;
    const u8 *tiles;
    u32 palSize;
    u16 gfxSize;

    // Set tilemap (or tileset, for map chunks) dimensions and graphics
    background->srcMapTilesX = mapHeader->baseTilemap.widthTiles;
    background->srcMapTilesY = mapHeader->baseTilemap.heightTiles;
    tiles = mapHeader->baseTilemap.tiles;
    gfxSize = mapHeader->baseTilemap.tileBytes;

    if (!(background->flags & BGLAYER_SKIP_TILE_UPLOAD)) {
        VRAM_COPY_ENQUEUE(tiles, background->tileGfx.dstAddr, gfxSize);
        background->flags ^= BGLAYER_SKIP_TILE_UPLOAD;
    }

    pal = mapHeader->baseTilemap.paletteSrc;
    palSize = mapHeader->baseTilemap.paletteCount;
    background->paletteOffset = mapHeader->baseTilemap.paletteStart;

    if (!(background->flags & BGLAYER_SKIP_PALETTE_UPLOAD)) {
        if (gCoreFlags & 0x10000) {
            PaletteFilter_UploadBgThroughMap(pal, background->paletteOffset, palSize);
        } else {
            DmaCopy16(3, pal, gBgPaletteShadow + background->paletteOffset, palSize * sizeof(*pal));
            gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
        }

        background->flags ^= BGLAYER_SKIP_PALETTE_UPLOAD;
    }

    background->mapSrc = mapHeader->baseTilemap.mapEntries;

    if (background->flags & BGLAYER_FLAG_STAGE_METATILES) {
        background->metatileGrid = mapHeader->metatileGrid;
        background->gridWidth = mapHeader->widthMetatiles;
        background->gridHeight = mapHeader->heightMetatiles;
    }

    BG_UPDATE_ENQUEUE(background);
}

// Code copy-pasted from SA2
// 2026, July 6th
#ifndef NON_MATCHING // TODO: Fake-match
bool32 BgLayer_ProcessCopyQueue(void)
{
    volatile u32 slotSrcRowTiles, slotWrapScreenOffset, slotBytesPerTileIndex, slotVramRowBytes, slotSrcTileX, slotSrcTileY, slotMetatileX, slotTileXInMetatile, slotSpanBytes, slotScrollMetatileX, slotScrollTileXInMetatile, slotScrollSpanBytes, slotWrapTilesX, slotScrollNextTileX, slotNextTileX, slotDstEntry, slotDmaSrc;
    u32 bgId;
    u32 affine;

    asm("" : "=m"(slotSrcRowTiles), "=m"(slotWrapScreenOffset), "=m"(slotBytesPerTileIndex), "=m"(slotVramRowBytes), "=m"(slotSrcTileX), "=m"(slotSrcTileY), "=m"(slotMetatileX), "=m"(slotTileXInMetatile));
    asm("" : "=m"(slotSpanBytes), "=m"(slotScrollMetatileX), "=m"(slotScrollTileXInMetatile), "=m"(slotScrollSpanBytes), "=m"(slotWrapTilesX), "=m"(slotScrollNextTileX), "=m"(slotNextTileX), "=m"(slotDstEntry), "=m"(slotDmaSrc));
    slotWrapScreenOffset = 0;

    {
        register vu8 *cursor_r3 asm("r3");
        register vu8 *index_r4 asm("r4");
        {
            register vu8 *c0 asm("r0") = &gBgUploadQueueRead;
            register vu8 *i1 asm("r1") = &gBgUploadQueueWrite;
            register u32 cval asm("r2") = *c0;
            asm("" : "+r"(c0), "+r"(i1), "+r"(cval));
            cursor_r3 = c0;
            index_r4 = i1;
            {
                register u32 ival asm("r1") = *index_r4;
                asm("" : "+r"(ival));
                if (cval == ival)
                    goto ret_true;
            }
        }
    loop_top:;
        {
            BgLayerState *bg;
            register u32 b_r0 asm("r0");
            register u32 flags asm("r2");
            register u32 bgId_r4 asm("r4");

#if !PORTABLE
            if (!(REG_DISPSTAT & DISPSTAT_VBLANK))
                return FALSE;
#endif

            REG_VCOUNT;
            {
                BgLayerState **backgrounds = &gBgUploadQueue[0];
                s32 index = *cursor_r3;
                bg = backgrounds[index];
                *cursor_r3 = (index + 1) % ARRAY_COUNT(gBgUploadQueue);
            }
            flags = bg->flags;
            if ((flags & BACKGROUND_FLAG_REDRAW_ON_SCROLL) && (bg->scrollX == bg->lastScrollX) && (bg->scrollY == bg->lastScrollY))
                goto loop_check;

            {
                register u32 xt asm("r3") = bg->srcMapTilesX;
                slotSrcRowTiles = xt;
            }
            {
                u32 keptSrcRowTiles;
                {
                    register u32 mask3 asm("r3") = BGLAYER_FLAGS_SLOT_MASK;
                    asm("" : "+r"(mask3));
                    bgId_r4 = mask3 & flags;
                    keptSrcRowTiles = slotSrcRowTiles;
                    if (bgId_r4 >= 2) {
                        register u32 disp_r1 asm("r1") = gDisplayControl;
                        register u32 tmp_r0 asm("r0") = mask3;
                        asm("" : "+r"(tmp_r0) : "r"(mask3));
                        if ((tmp_r0 & disp_r1) > DISPCNT_MODE_0) {
                            register const u16 *regs_r1 asm("r1") = gBgControlRegs;
                            register u32 off_r0 asm("r0") = bgId_r4 << 1;
                            register u32 val_r0 asm("r0") = *(u16 *)(off_r0 + (u32)regs_r1);
                            register u32 aff_r3 asm("r3") = val_r0 >> 14;
                            slotVramRowBytes = (u16)(0x10 << aff_r3);
                            b_r0 = 1;
                            asm("" : "+r"(b_r0));
                            goto L_d2;
                        }
                    }
                }
        asm volatile(
            ".syntax unified\n\t"
                ".LcopyQueue_01:\n\t"
                "movs r1, #0x20\n\t"
                "str r1, [sp, #0xc]\n\t"
                "ldr r0, .LcopyQueuePool_01\n\t"
                "lsls r1, r4, #1\n\t"
                "adds r1, r1, r0\n\t"
                "ldrh r0, [r1]\n\t"
                "lsrs r3, r0, #0xe\n\t"
                "cmp r3, #1\n\t"
                "beq .LcopyQueue_02\n\t"
                "cmp r3, #3\n\t"
                "bne .LcopyQueue_03\n\t"
                ".LcopyQueue_02:\n\t"
                "movs r2, #0x80\n\t"
                "lsls r2, r2, #4\n\t"
                "str r2, [sp, #4]\n\t"
                ".LcopyQueue_03:\n\t"
            "movs %0, #2\n\t"
            ".syntax divided"
            : "=r"(b_r0) : "r"(bg) : "r1", "r2", "r3", "r4", "r5", "r7", "memory"
        );
    L_d2:
        asm volatile(
            ".syntax unified\n\t"
            "str %0, [sp, #8]\n\t"
                "ldr r1, [sp, #0xc]\n\t"
                "ldr r2, [sp, #8]\n\t"
                "adds r0, r1, #0\n\t"
                "muls r0, r2, r0\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r0, r0, #0x10\n\t"
                "str r0, [sp, #0xc]\n\t"
                "ldrh r2, [r6, #0x2e]\n\t"
                "movs r0, #0x20\n\t"
                "mov r9, r0\n\t"
                "ands r0, r2\n\t"
                "cmp r0, #0\n\t"
                "beq .LcopyQueue_04\n\t"
                "b .LcopyQueue_35\n\t"
                ".LcopyQueue_04:\n\t"
                "movs r0, #0x40\n\t"
                "ands r0, r2\n\t"
                "cmp r0, #0\n\t"
                "beq .LcopyQueue_05\n\t"
                "b .LcopyQueue_27\n\t"
                ".LcopyQueue_05:\n\t"
                "ldrh r0, [r6, #0x24]\n\t"
                "ldr r1, [sp, #0xc]\n\t"
                "muls r0, r1, r0\n\t"
                "ldr r1, [r6, #0xc]\n\t"
                "adds r1, r1, r0\n\t"
                "ldrh r4, [r6, #0x22]\n\t"
                "mov r8, r4\n\t"
                "ldr r4, [sp, #8]\n\t"
                "mov r0, r8\n\t"
                "muls r0, r4, r0\n\t"
                "adds r4, r1, r0\n\t"
                "ldrh r5, [r6, #0x28]\n\t"
                "movs r1, #0x80\n\t"
                "lsls r1, r1, #1\n\t"
                "adds r0, r1, #0\n\t"
                "ands r0, r2\n\t"
                "cmp r0, #0\n\t"
                "bne .LcopyQueue_06\n\t"
                "b .LcopyQueue_16\n\t"
                ".LcopyQueue_06:\n\t"
                "movs r0, #0x80\n\t"
                "ands r0, r2\n\t"
                "cmp r0, #0\n\t"
                "beq .LcopyQueue_11\n\t"
                "ldrh r0, [r6, #0x20]\n\t"
                "adds r0, r0, r5\n\t"
                "subs r0, #1\n\t"
                "muls r0, r7, r0\n\t"
                "ldr r2, [sp, #8]\n\t"
                "muls r0, r2, r0\n\t"
                "ldr r2, [r6, #0x10]\n\t"
                "adds r2, r2, r0\n\t"
                "ldrh r0, [r6, #0x1e]\n\t"
                "ldrh r1, [r6, #0x26]\n\t"
                "adds r0, r0, r1\n\t"
                "subs r0, #1\n\t"
                "ldr r3, [sp, #8]\n\t"
                "muls r0, r3, r0\n\t"
                "adds r2, r2, r0\n\t"
                "subs r0, r5, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "ldr r7, .LcopyQueuePool_02\n\t"
                "cmp r5, r7\n\t"
                "bne .LcopyQueue_07\n\t"
                "bl .LcopyQueue_87\n\t"
                ".LcopyQueue_07:\n\t"
                "ldr r1, [sp]\n\t"
                "adds r0, r1, #0\n\t"
                "muls r0, r3, r0\n\t"
                "mov r8, r0\n\t"
                "adds r3, r7, #0\n\t"
                "mov sl, r3\n\t"
                ".LcopyQueue_08:\n\t"
                "movs r3, #0\n\t"
                "subs r7, r5, #1\n\t"
                "ldr r0, [sp, #0xc]\n\t"
                "adds r5, r4, r0\n\t"
                "ldrh r1, [r6, #0x26]\n\t"
                "cmp r3, r1\n\t"
                "bhs .LcopyQueue_10\n\t"
                "movs r0, #0xc0\n\t"
                "lsls r0, r0, #4\n\t"
                "mov r9, r0\n\t"
                ".LcopyQueue_09:\n\t"
                "lsls r0, r3, #1\n\t"
                "adds r1, r0, r4\n\t"
                "mov ip, r1\n\t"
                "subs r0, r2, r0\n\t"
                "ldrh r0, [r0]\n\t"
                "mov r1, r9\n\t"
                "eors r0, r1\n\t"
                "mov r1, ip\n\t"
                "strh r0, [r1]\n\t"
                "adds r0, r3, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r3, r0, #0x10\n\t"
                "ldrh r0, [r6, #0x26]\n\t"
                "cmp r3, r0\n\t"
                "blo .LcopyQueue_09\n\t"
                ".LcopyQueue_10:\n\t"
                "adds r4, r5, #0\n\t"
                "mov r1, r8\n\t"
                "subs r2, r2, r1\n\t"
                "lsls r0, r7, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "cmp r5, sl\n\t"
                "bne .LcopyQueue_08\n\t"
                "bl .LcopyQueue_87\n\t"
                ".align 2, 0\n\t"
                ".LcopyQueuePool_01: .4byte gBgControlRegs\n\t"
                ".LcopyQueuePool_02: .4byte 0x0000FFFF\n\t"
                ".LcopyQueue_11:\n\t"
                "ldrh r0, [r6, #0x20]\n\t"
                "muls r0, r7, r0\n\t"
                "ldr r2, [sp, #8]\n\t"
                "muls r0, r2, r0\n\t"
                "ldr r2, [r6, #0x10]\n\t"
                "adds r2, r2, r0\n\t"
                "ldrh r0, [r6, #0x1e]\n\t"
                "ldrh r1, [r6, #0x26]\n\t"
                "adds r0, r0, r1\n\t"
                "subs r0, #1\n\t"
                "ldr r3, [sp, #8]\n\t"
                "muls r0, r3, r0\n\t"
                "adds r2, r2, r0\n\t"
                "subs r0, r5, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "ldr r7, .LcopyQueuePool_03\n\t"
                "cmp r5, r7\n\t"
                "bne .LcopyQueue_12\n\t"
                "bl .LcopyQueue_87\n\t"
                ".LcopyQueue_12:\n\t"
                "ldr r1, [sp]\n\t"
                "adds r0, r1, #0\n\t"
                "muls r0, r3, r0\n\t"
                "mov r8, r0\n\t"
                "adds r3, r7, #0\n\t"
                "mov sl, r3\n\t"
                ".LcopyQueue_13:\n\t"
                "movs r3, #0\n\t"
                "subs r7, r5, #1\n\t"
                "ldr r0, [sp, #0xc]\n\t"
                "adds r5, r4, r0\n\t"
                "ldrh r1, [r6, #0x26]\n\t"
                "cmp r3, r1\n\t"
                "bhs .LcopyQueue_15\n\t"
                "movs r0, #0x80\n\t"
                "lsls r0, r0, #3\n\t"
                "mov r9, r0\n\t"
                ".LcopyQueue_14:\n\t"
                "lsls r0, r3, #1\n\t"
                "adds r1, r0, r4\n\t"
                "mov ip, r1\n\t"
                "subs r0, r2, r0\n\t"
                "ldrh r0, [r0]\n\t"
                "mov r1, r9\n\t"
                "eors r0, r1\n\t"
                "mov r1, ip\n\t"
                "strh r0, [r1]\n\t"
                "adds r0, r3, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r3, r0, #0x10\n\t"
                "ldrh r0, [r6, #0x26]\n\t"
                "cmp r3, r0\n\t"
                "blo .LcopyQueue_14\n\t"
                ".LcopyQueue_15:\n\t"
                "adds r4, r5, #0\n\t"
                "add r2, r8\n\t"
                "lsls r0, r7, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "cmp r5, sl\n\t"
                "bne .LcopyQueue_13\n\t"
                "bl .LcopyQueue_87\n\t"
                ".align 2, 0\n\t"
                ".LcopyQueuePool_03: .4byte 0x0000FFFF\n\t"
                ".LcopyQueue_16:\n\t"
                "movs r0, #0x80\n\t"
                "ands r0, r2\n\t"
                "cmp r0, #0\n\t"
                "beq .LcopyQueue_21\n\t"
                "ldrh r0, [r6, #0x20]\n\t"
                "adds r0, r0, r5\n\t"
                "subs r0, #1\n\t"
                "muls r0, r7, r0\n\t"
                "ldr r1, [sp, #8]\n\t"
                "muls r0, r1, r0\n\t"
                "ldr r1, [r6, #0x10]\n\t"
                "adds r1, r1, r0\n\t"
                "ldrh r0, [r6, #0x1e]\n\t"
                "ldr r2, [sp, #8]\n\t"
                "muls r0, r2, r0\n\t"
                "adds r2, r1, r0\n\t"
                "subs r0, r5, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "ldr r3, .LcopyQueuePool_04\n\t"
                "cmp r5, r3\n\t"
                "bne .LcopyQueue_17\n\t"
                "bl .LcopyQueue_87\n\t"
                ".LcopyQueue_17:\n\t"
                "ldr r0, [sp]\n\t"
                "ldr r1, [sp, #8]\n\t"
                "adds r7, r0, #0\n\t"
                "muls r7, r1, r7\n\t"
                "mov r8, r7\n\t"
                "mov sl, r3\n\t"
                ".LcopyQueue_18:\n\t"
                "movs r3, #0\n\t"
                "subs r7, r5, #1\n\t"
                "ldr r0, [sp, #0xc]\n\t"
                "adds r5, r4, r0\n\t"
                "ldrh r1, [r6, #0x26]\n\t"
                "cmp r3, r1\n\t"
                "bhs .LcopyQueue_20\n\t"
                "movs r0, #0x80\n\t"
                "lsls r0, r0, #4\n\t"
                "mov r9, r0\n\t"
                ".LcopyQueue_19:\n\t"
                "lsls r0, r3, #1\n\t"
                "adds r1, r0, r4\n\t"
                "mov ip, r1\n\t"
                "adds r0, r0, r2\n\t"
                "ldrh r0, [r0]\n\t"
                "mov r1, r9\n\t"
                "eors r0, r1\n\t"
                "mov r1, ip\n\t"
                "strh r0, [r1]\n\t"
                "adds r0, r3, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r3, r0, #0x10\n\t"
                "ldrh r0, [r6, #0x26]\n\t"
                "cmp r3, r0\n\t"
                "blo .LcopyQueue_19\n\t"
                ".LcopyQueue_20:\n\t"
                "adds r4, r5, #0\n\t"
                "mov r1, r8\n\t"
                "subs r2, r2, r1\n\t"
                "lsls r0, r7, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "cmp r5, sl\n\t"
                "bne .LcopyQueue_18\n\t"
                "bl .LcopyQueue_87\n\t"
                ".align 2, 0\n\t"
                ".LcopyQueuePool_04: .4byte 0x0000FFFF\n\t"
                ".LcopyQueue_21:\n\t"
                "movs r0, #1\n\t"
                "ands r3, r0\n\t"
                "cmp r3, #0\n\t"
                "beq .LcopyQueue_24\n\t"
                "ldr r2, [sp, #8]\n\t"
                "cmp r2, #2\n\t"
                "bne .LcopyQueue_24\n\t"
                "mov r3, r9\n\t"
                "mov r0, r8\n\t"
                "subs r3, r3, r0\n\t"
                "mov r9, r3\n\t"
                "cmp r3, #0\n\t"
                "ble .LcopyQueue_24\n\t"
                "ldrh r0, [r6, #0x26]\n\t"
                "add r0, r8\n\t"
                "adds r3, r0, #0\n\t"
                "subs r3, #0x20\n\t"
                "cmp r3, #0\n\t"
                "ble .LcopyQueue_24\n\t"
                "ldrh r0, [r6, #0x20]\n\t"
                "muls r0, r7, r0\n\t"
                "lsls r0, r0, #1\n\t"
                "ldr r1, [r6, #0x10]\n\t"
                "adds r1, r1, r0\n\t"
                "ldrh r0, [r6, #0x1e]\n\t"
                "lsls r0, r0, #1\n\t"
                "adds r2, r1, r0\n\t"
                "mov r1, r9\n\t"
                "lsls r1, r1, #1\n\t"
                "mov r9, r1\n\t"
                "lsls r3, r3, #1\n\t"
                "subs r0, r5, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "ldr r7, .LcopyQueuePool_05\n\t"
                "cmp r5, r7\n\t"
                "bne .LcopyQueue_22\n\t"
                "bl .LcopyQueue_87\n\t"
                ".LcopyQueue_22:\n\t"
                "ldr r1, .LcopyQueuePool_06\n\t"
                "mov r0, r9\n\t"
                "asrs r0, r0, #1\n\t"
                "mov r8, r0\n\t"
                "movs r0, #0x80\n\t"
                "lsls r0, r0, #0x18\n\t"
                "mov r7, r8\n\t"
                "orrs r7, r0\n\t"
                "mov r8, r7\n\t"
                "asrs r3, r3, #1\n\t"
                "mov ip, r3\n\t"
                "orrs r3, r0\n\t"
                "mov ip, r3\n\t"
                ".LcopyQueue_23:\n\t"
                "str r2, [r1]\n\t"
                "str r4, [r1, #4]\n\t"
                "mov r7, r8\n\t"
                "str r7, [r1, #8]\n\t"
                "ldr r0, [r1, #8]\n\t"
                "mov r3, r9\n\t"
                "adds r0, r2, r3\n\t"
                "str r0, [r1]\n\t"
                "ldr r7, [sp, #4]\n\t"
                "adds r0, r4, r7\n\t"
                "str r0, [r1, #4]\n\t"
                "mov r0, ip\n\t"
                "str r0, [r1, #8]\n\t"
                "ldr r0, [r1, #8]\n\t"
                "ldr r3, [sp, #0xc]\n\t"
                "adds r4, r4, r3\n\t"
                "ldr r0, [sp]\n\t"
                "ldr r3, [sp, #8]\n\t"
                "adds r7, r0, #0\n\t"
                "muls r7, r3, r7\n\t"
                "mov sl, r7\n\t"
                "add r2, sl\n\t"
                "subs r0, r5, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "ldr r7, .LcopyQueuePool_05\n\t"
                "cmp r5, r7\n\t"
                "bne .LcopyQueue_23\n\t"
                "b .LcopyQueue_87\n\t"
                ".align 2, 0\n\t"
                ".LcopyQueuePool_05: .4byte 0x0000FFFF\n\t"
                ".LcopyQueuePool_06: .4byte 0x040000D4\n\t"
                ".LcopyQueue_24:\n\t"
                "ldrh r0, [r6, #0x20]\n\t"
                "muls r0, r7, r0\n\t"
                "ldr r1, [sp, #8]\n\t"
                "muls r0, r1, r0\n\t"
                "ldr r1, [r6, #0x10]\n\t"
                "adds r1, r1, r0\n\t"
                "ldrh r0, [r6, #0x1e]\n\t"
                "ldr r2, [sp, #8]\n\t"
                "muls r0, r2, r0\n\t"
                "adds r2, r1, r0\n\t"
                "subs r0, r5, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "ldr r3, .LcopyQueuePool_07\n\t"
                "cmp r5, r3\n\t"
                "bne .LcopyQueue_25\n\t"
                "b .LcopyQueue_87\n\t"
                ".LcopyQueue_25:\n\t"
                "ldr r1, .LcopyQueuePool_08\n\t"
                "movs r7, #0x80\n\t"
                "lsls r7, r7, #0x18\n\t"
                "mov r8, r7\n\t"
                "mov r9, r3\n\t"
                "ldr r0, [sp]\n\t"
                "ldr r7, [sp, #8]\n\t"
                "adds r3, r0, #0\n\t"
                "muls r3, r7, r3\n\t"
                ".LcopyQueue_26:\n\t"
                "str r2, [r1]\n\t"
                "str r4, [r1, #4]\n\t"
                "ldrh r0, [r6, #0x26]\n\t"
                "ldr r7, [sp, #8]\n\t"
                "muls r0, r7, r0\n\t"
                "asrs r0, r0, #1\n\t"
                "mov r7, r8\n\t"
                "orrs r0, r7\n\t"
                "str r0, [r1, #8]\n\t"
                "ldr r0, [r1, #8]\n\t"
                "ldr r0, [sp, #0xc]\n\t"
                "adds r4, r4, r0\n\t"
                "adds r2, r2, r3\n\t"
                "subs r0, r5, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "cmp r5, r9\n\t"
                "bne .LcopyQueue_26\n\t"
                "b .LcopyQueue_87\n\t"
                ".align 2, 0\n\t"
                ".LcopyQueuePool_07: .4byte 0x0000FFFF\n\t"
                ".LcopyQueuePool_08: .4byte 0x040000D4\n\t"
                ".LcopyQueue_27:\n\t"
                "ldrh r1, [r6, #0x1e]\n\t"
                "str r1, [sp, #0x10]\n\t"
                "ldrh r2, [r6, #0x20]\n\t"
                "str r2, [sp, #0x14]\n\t"
                "movs r3, #0\n\t"
                "mov sl, r3\n\t"
                "ldrh r4, [r6, #0x26]\n\t"
                "cmp sl, r4\n\t"
                "blt .LcopyQueue_28\n\t"
                "b .LcopyQueue_87\n\t"
                ".LcopyQueue_28:\n\t"
                "ldr r4, [sp, #0x10]\n\t"
                "add r4, sl\n\t"
                "ldrh r1, [r6, #0x14]\n\t"
                "adds r0, r4, #0\n\t"
                "bl Div\n\t"
                "str r0, [sp, #0x18]\n\t"
                "ldrh r1, [r6, #0x14]\n\t"
                "adds r7, r0, #0\n\t"
                "adds r0, r7, #0\n\t"
                "muls r0, r1, r0\n\t"
                "subs r4, r4, r0\n\t"
                "str r4, [sp, #0x1c]\n\t"
                "ldrh r0, [r6, #0x28]\n\t"
                "mov r8, r0\n\t"
                "ldrh r0, [r6, #0x26]\n\t"
                "mov r2, sl\n\t"
                "subs r0, r0, r2\n\t"
                "subs r1, r1, r4\n\t"
                "cmp r1, r0\n\t"
                "ble .LcopyQueue_29\n\t"
                "adds r1, r0, #0\n\t"
                ".LcopyQueue_29:\n\t"
                "ldr r4, [sp, #8]\n\t"
                "adds r3, r1, #0\n\t"
                "muls r3, r4, r3\n\t"
                "str r3, [sp, #0x20]\n\t"
                "movs r7, #0\n\t"
                "mov r9, r7\n\t"
                "add r1, sl\n\t"
                "str r1, [sp, #0x38]\n\t"
                "cmp r9, r8\n\t"
                "bge .LcopyQueue_34\n\t"
                ".LcopyQueue_30:\n\t"
                "ldr r4, [sp, #0x14]\n\t"
                "add r4, r9\n\t"
                "ldrh r1, [r6, #0x16]\n\t"
                "adds r0, r4, #0\n\t"
                "bl Div\n\t"
                "ldrh r3, [r6, #0x16]\n\t"
                "adds r1, r0, #0\n\t"
                "muls r1, r3, r1\n\t"
                "subs r4, r4, r1\n\t"
                "subs r5, r3, r4\n\t"
                "ldrh r1, [r6, #0x3c]\n\t"
                "lsls r1, r1, #1\n\t"
                "muls r1, r0, r1\n\t"
                "ldr r0, [sp, #0x18]\n\t"
                "lsls r2, r0, #1\n\t"
                "ldr r0, [r6, #0x38]\n\t"
                "adds r0, r0, r1\n\t"
                "adds r0, r0, r2\n\t"
                "ldrh r0, [r0]\n\t"
                "ldrh r2, [r6, #0x14]\n\t"
                "muls r0, r2, r0\n\t"
                "adds r1, r0, #0\n\t"
                "muls r1, r3, r1\n\t"
                "adds r0, r4, #0\n\t"
                "muls r0, r2, r0\n\t"
                "ldr r2, [sp, #0x1c]\n\t"
                "adds r0, r0, r2\n\t"
                "adds r1, r1, r0\n\t"
                "ldr r3, [sp, #8]\n\t"
                "muls r1, r3, r1\n\t"
                "ldr r0, [r6, #0x10]\n\t"
                "adds r0, r0, r1\n\t"
                "str r0, [sp, #0x40]\n\t"
                "ldrh r1, [r6, #0x24]\n\t"
                "ldr r0, [r6, #0xc]\n\t"
                "adds r0, r0, r1\n\t"
                "ldr r4, [sp, #0xc]\n\t"
                "mov r1, r9\n\t"
                "muls r1, r4, r1\n\t"
                "adds r0, r0, r1\n\t"
                "ldrh r7, [r6, #0x22]\n\t"
                "adds r0, r0, r7\n\t"
                "mov r1, sl\n\t"
                "muls r1, r3, r1\n\t"
                "adds r3, r0, r1\n\t"
                "add r9, r5\n\t"
                "cmp r5, r8\n\t"
                "ble .LcopyQueue_31\n\t"
                "mov r5, r8\n\t"
                ".LcopyQueue_31:\n\t"
                "mov r0, r8\n\t"
                "subs r0, r0, r5\n\t"
                "mov r8, r0\n\t"
                "adds r0, r5, #0\n\t"
                "subs r5, #1\n\t"
                "cmp r0, #0\n\t"
                "beq .LcopyQueue_33\n\t"
                "ldr r2, .LcopyQueuePool_09\n\t"
                "ldr r1, [sp, #0x20]\n\t"
                "lsrs r0, r1, #0x1f\n\t"
                "adds r0, r1, r0\n\t"
                "asrs r1, r0, #1\n\t"
                "movs r0, #0x80\n\t"
                "lsls r0, r0, #0x18\n\t"
                "orrs r1, r0\n\t"
                "ldr r7, [sp]\n\t"
                "ldr r0, [sp, #8]\n\t"
                "adds r4, r7, #0\n\t"
                "muls r4, r0, r4\n\t"
                "mov ip, r4\n\t"
                ".LcopyQueue_32:\n\t"
                "ldr r4, [sp, #0x40]\n\t"
                "str r4, [r2]\n\t"
                "str r3, [r2, #4]\n\t"
                "str r1, [r2, #8]\n\t"
                "ldr r0, [r2, #8]\n\t"
                "ldr r7, [sp, #0xc]\n\t"
                "adds r3, r3, r7\n\t"
                "add r4, ip\n\t"
                "str r4, [sp, #0x40]\n\t"
                "adds r0, r5, #0\n\t"
                "subs r5, #1\n\t"
                "cmp r0, #0\n\t"
                "bne .LcopyQueue_32\n\t"
                ".LcopyQueue_33:\n\t"
                "ldrh r0, [r6, #0x28]\n\t"
                "cmp r9, r0\n\t"
                "blt .LcopyQueue_30\n\t"
                ".LcopyQueue_34:\n\t"
                "ldr r1, [sp, #0x38]\n\t"
                "mov sl, r1\n\t"
                "ldrh r2, [r6, #0x26]\n\t"
                "cmp sl, r2\n\t"
                "blt .LcopyQueue_28\n\t"
                "b .LcopyQueue_87\n\t"
                ".align 2, 0\n\t"
                ".LcopyQueuePool_09: .4byte 0x040000D4\n\t"
                ".LcopyQueue_35:\n\t"
                "movs r0, #0x40\n\t"
                "ands r0, r2\n\t"
                "ldrh r3, [r6, #0x30]\n\t"
                "ldr r1, .LcopyQueuePool_10\n\t"
                "mov r9, r1\n\t"
                "lsls r4, r4, #2\n\t"
                "mov r8, r4\n\t"
                "cmp r0, #0\n\t"
                "bne .LcopyQueue_39\n\t"
                "adds r2, r7, #0\n\t"
                "lsls r0, r7, #3\n\t"
                "ldrh r4, [r6, #0x16]\n\t"
                "ldrh r5, [r6, #0x32]\n\t"
                "cmp r3, r0\n\t"
                "blt .LcopyQueue_37\n\t"
                ".LcopyQueue_36:\n\t"
                "lsls r1, r2, #3\n\t"
                "ldrh r0, [r6, #0x30]\n\t"
                "subs r0, r0, r1\n\t"
                "strh r0, [r6, #0x30]\n\t"
                "ldrh r1, [r6, #0x30]\n\t"
                "adds r2, r7, #0\n\t"
                "lsls r0, r7, #3\n\t"
                "cmp r1, r0\n\t"
                "bge .LcopyQueue_36\n\t"
                ".LcopyQueue_37:\n\t"
                "adds r2, r4, #0\n\t"
                "lsls r0, r2, #3\n\t"
                "ldrh r3, [r6, #0x30]\n\t"
                "cmp r5, r0\n\t"
                "blt .LcopyQueue_39\n\t"
                ".LcopyQueue_38:\n\t"
                "lsls r1, r2, #3\n\t"
                "ldrh r0, [r6, #0x32]\n\t"
                "subs r0, r0, r1\n\t"
                "strh r0, [r6, #0x32]\n\t"
                "ldrh r1, [r6, #0x32]\n\t"
                "adds r2, r4, #0\n\t"
                "lsls r0, r2, #3\n\t"
                "cmp r1, r0\n\t"
                "bge .LcopyQueue_38\n\t"
                ".LcopyQueue_39:\n\t"
                "mov r0, r8\n\t"
                "add r0, r9\n\t"
                "movs r2, #7\n\t"
                "ands r3, r2\n\t"
                "strh r3, [r0]\n\t"
                "mov r1, r9\n\t"
                "adds r1, #2\n\t"
                "add r1, r8\n\t"
                "ldrh r0, [r6, #0x32]\n\t"
                "ands r0, r2\n\t"
                "strh r0, [r1]\n\t"
                "ldrh r0, [r6, #0x34]\n\t"
                "ldrh r4, [r6, #0x30]\n\t"
                "lsrs r2, r4, #3\n\t"
                "lsrs r0, r0, #3\n\t"
                "cmp r0, r2\n\t"
                "bne .LcopyQueue_40\n\t"
                "ldrh r1, [r6, #0x36]\n\t"
                "ldrh r0, [r6, #0x32]\n\t"
                "lsrs r1, r1, #3\n\t"
                "lsrs r0, r0, #3\n\t"
                "cmp r1, r0\n\t"
                "bne .LcopyQueue_40\n\t"
                "b .LcopyQueue_87\n\t"
                ".LcopyQueue_40:\n\t"
                "ldrh r1, [r6, #0x2e]\n\t"
                "movs r0, #0x40\n\t"
                "ands r0, r1\n\t"
                "adds r3, r1, #0\n\t"
                "cmp r0, #0\n\t"
                "beq .LcopyQueue_41\n\t"
                "b .LcopyQueue_79\n\t"
                ".LcopyQueue_41:\n\t"
                "ldrh r0, [r6, #0x1e]\n\t"
                "adds r0, r0, r2\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r0, r0, #0x10\n\t"
                "str r0, [sp, #0x10]\n\t"
                "ldrh r0, [r6, #0x32]\n\t"
                "lsrs r0, r0, #3\n\t"
                "ldrh r2, [r6, #0x20]\n\t"
                "adds r0, r0, r2\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r0, r0, #0x10\n\t"
                "str r0, [sp, #0x14]\n\t"
                "ldrh r0, [r6, #0x24]\n\t"
                "ldr r4, [sp, #0xc]\n\t"
                "muls r0, r4, r0\n\t"
                "ldr r1, [r6, #0xc]\n\t"
                "adds r1, r1, r0\n\t"
                "ldrh r0, [r6, #0x22]\n\t"
                "ldr r7, [sp, #8]\n\t"
                "muls r0, r7, r0\n\t"
                "adds r4, r1, r0\n\t"
                "ldrh r0, [r6, #0x26]\n\t"
                "ldr r1, [sp, #0x10]\n\t"
                "adds r2, r1, r0\n\t"
                "adds r1, r2, #1\n\t"
                "ldrh r7, [r6, #0x14]\n\t"
                "mov r9, r0\n\t"
                "cmp r1, r7\n\t"
                "ble .LcopyQueue_42\n\t"
                "subs r0, r7, #1\n\t"
                "subs r0, r2, r0\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r0, r0, #0x10\n\t"
                "mov r8, r0\n\t"
                "b .LcopyQueue_43\n\t"
                ".align 2, 0\n\t"
                ".LcopyQueuePool_10: .4byte gBgScrollShadow\n\t"
                ".LcopyQueue_42:\n\t"
                "movs r2, #0\n\t"
                "mov r8, r2\n\t"
                ".LcopyQueue_43:\n\t"
                "ldrh r0, [r6, #0x28]\n\t"
                "adds r0, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "movs r1, #0x80\n\t"
                "lsls r1, r1, #1\n\t"
                "adds r0, r1, #0\n\t"
                "ands r0, r3\n\t"
                "cmp r0, #0\n\t"
                "bne .LcopyQueue_44\n\t"
                "b .LcopyQueue_54\n\t"
                ".LcopyQueue_44:\n\t"
                "movs r0, #0x80\n\t"
                "ands r0, r3\n\t"
                "cmp r0, #0\n\t"
                "beq .LcopyQueue_49\n\t"
                "ldrh r0, [r6, #0x20]\n\t"
                "adds r0, r0, r5\n\t"
                "subs r0, #1\n\t"
                "muls r0, r7, r0\n\t"
                "ldr r2, [sp, #8]\n\t"
                "muls r0, r2, r0\n\t"
                "ldr r1, [r6, #0x10]\n\t"
                "adds r1, r1, r0\n\t"
                "ldrh r0, [r6, #0x1e]\n\t"
                "add r0, r9\n\t"
                "subs r0, #1\n\t"
                "muls r0, r2, r0\n\t"
                "adds r2, r1, r0\n\t"
                "subs r0, r5, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "mov r3, r8\n\t"
                "lsls r3, r3, #0x10\n\t"
                "mov sl, r3\n\t"
                "ldr r7, .LcopyQueuePool_11\n\t"
                "cmp r5, r7\n\t"
                "bne .LcopyQueue_45\n\t"
                "b .LcopyQueue_60\n\t"
                ".LcopyQueue_45:\n\t"
                "ldr r1, [sp]\n\t"
                "ldr r3, [sp, #8]\n\t"
                "adds r0, r1, #0\n\t"
                "muls r0, r3, r0\n\t"
                "mov r8, r0\n\t"
                "mov ip, r7\n\t"
                ".LcopyQueue_46:\n\t"
                "movs r3, #0\n\t"
                "subs r7, r5, #1\n\t"
                "ldr r0, [sp, #0xc]\n\t"
                "adds r5, r4, r0\n\t"
                "ldrh r1, [r6, #0x26]\n\t"
                "cmp r3, r1\n\t"
                "bhs .LcopyQueue_48\n\t"
                "movs r0, #0xc0\n\t"
                "lsls r0, r0, #4\n\t"
                "mov r9, r0\n\t"
                ".LcopyQueue_47:\n\t"
                "lsls r0, r3, #1\n\t"
                "adds r1, r0, r4\n\t"
                "str r1, [sp, #0x3c]\n\t"
                "subs r0, r2, r0\n\t"
                "ldrh r0, [r0]\n\t"
                "mov r1, r9\n\t"
                "eors r0, r1\n\t"
                "ldr r1, [sp, #0x3c]\n\t"
                "strh r0, [r1]\n\t"
                "adds r0, r3, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r3, r0, #0x10\n\t"
                "ldrh r0, [r6, #0x26]\n\t"
                "cmp r3, r0\n\t"
                "blo .LcopyQueue_47\n\t"
                ".LcopyQueue_48:\n\t"
                "adds r4, r5, #0\n\t"
                "mov r1, r8\n\t"
                "subs r2, r2, r1\n\t"
                "lsls r0, r7, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "cmp r5, ip\n\t"
                "bne .LcopyQueue_46\n\t"
                "b .LcopyQueue_60\n\t"
                ".align 2, 0\n\t"
                ".LcopyQueuePool_11: .4byte 0x0000FFFF\n\t"
                ".LcopyQueue_49:\n\t"
                "ldrh r0, [r6, #0x20]\n\t"
                "muls r0, r7, r0\n\t"
                "ldr r2, [sp, #8]\n\t"
                "muls r0, r2, r0\n\t"
                "ldr r1, [r6, #0x10]\n\t"
                "adds r1, r1, r0\n\t"
                "ldrh r0, [r6, #0x1e]\n\t"
                "add r0, r9\n\t"
                "subs r0, #1\n\t"
                "muls r0, r2, r0\n\t"
                "adds r2, r1, r0\n\t"
                "subs r0, r5, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "mov r3, r8\n\t"
                "lsls r3, r3, #0x10\n\t"
                "mov sl, r3\n\t"
                "ldr r7, .LcopyQueuePool_12\n\t"
                "cmp r5, r7\n\t"
                "bne .LcopyQueue_50\n\t"
                "b .LcopyQueue_60\n\t"
                ".LcopyQueue_50:\n\t"
                "ldr r1, [sp]\n\t"
                "ldr r3, [sp, #8]\n\t"
                "adds r0, r1, #0\n\t"
                "muls r0, r3, r0\n\t"
                "mov r8, r0\n\t"
                "mov ip, r7\n\t"
                ".LcopyQueue_51:\n\t"
                "movs r3, #0\n\t"
                "subs r7, r5, #1\n\t"
                "ldr r0, [sp, #0xc]\n\t"
                "adds r5, r4, r0\n\t"
                "ldrh r1, [r6, #0x26]\n\t"
                "cmp r3, r1\n\t"
                "bhs .LcopyQueue_53\n\t"
                "movs r0, #0x80\n\t"
                "lsls r0, r0, #3\n\t"
                "mov r9, r0\n\t"
                ".LcopyQueue_52:\n\t"
                "lsls r0, r3, #1\n\t"
                "adds r1, r0, r4\n\t"
                "str r1, [sp, #0x3c]\n\t"
                "subs r0, r2, r0\n\t"
                "ldrh r0, [r0]\n\t"
                "mov r1, r9\n\t"
                "eors r0, r1\n\t"
                "ldr r1, [sp, #0x3c]\n\t"
                "strh r0, [r1]\n\t"
                "adds r0, r3, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r3, r0, #0x10\n\t"
                "ldrh r0, [r6, #0x26]\n\t"
                "cmp r3, r0\n\t"
                "blo .LcopyQueue_52\n\t"
                ".LcopyQueue_53:\n\t"
                "adds r4, r5, #0\n\t"
                "add r2, r8\n\t"
                "lsls r0, r7, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "cmp r5, ip\n\t"
                "bne .LcopyQueue_51\n\t"
                "b .LcopyQueue_60\n\t"
                ".align 2, 0\n\t"
                ".LcopyQueuePool_12: .4byte 0x0000FFFF\n\t"
                ".LcopyQueue_54:\n\t"
                "movs r0, #0x80\n\t"
                "ands r0, r3\n\t"
                "cmp r0, #0\n\t"
                "beq .LcopyQueue_58\n\t"
                "ldr r1, [sp, #0x14]\n\t"
                "adds r0, r1, r5\n\t"
                "subs r0, #1\n\t"
                "muls r0, r7, r0\n\t"
                "ldr r2, [sp, #8]\n\t"
                "adds r1, r0, #0\n\t"
                "muls r1, r2, r1\n\t"
                "ldr r0, [r6, #0x10]\n\t"
                "adds r0, r0, r1\n\t"
                "ldr r3, [sp, #0x10]\n\t"
                "adds r1, r3, #0\n\t"
                "muls r1, r2, r1\n\t"
                "adds r2, r0, r1\n\t"
                "subs r0, r5, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "mov r7, r8\n\t"
                "lsls r7, r7, #0x10\n\t"
                "mov sl, r7\n\t"
                "ldr r0, .LcopyQueuePool_13\n\t"
                "cmp r5, r0\n\t"
                "beq .LcopyQueue_60\n\t"
                "ldr r3, [sp]\n\t"
                "ldr r7, [sp, #8]\n\t"
                "adds r1, r3, #0\n\t"
                "muls r1, r7, r1\n\t"
                "mov r8, r1\n\t"
                "mov ip, r0\n\t"
                ".LcopyQueue_55:\n\t"
                "movs r3, #0\n\t"
                "subs r7, r5, #1\n\t"
                "ldr r0, [sp, #0xc]\n\t"
                "adds r5, r4, r0\n\t"
                "ldrh r1, [r6, #0x26]\n\t"
                "cmp r3, r1\n\t"
                "bhs .LcopyQueue_57\n\t"
                "movs r0, #0x80\n\t"
                "lsls r0, r0, #4\n\t"
                "mov r9, r0\n\t"
                ".LcopyQueue_56:\n\t"
                "lsls r0, r3, #1\n\t"
                "adds r1, r0, r4\n\t"
                "str r1, [sp, #0x3c]\n\t"
                "adds r0, r0, r2\n\t"
                "ldrh r0, [r0]\n\t"
                "mov r1, r9\n\t"
                "eors r0, r1\n\t"
                "ldr r1, [sp, #0x3c]\n\t"
                "strh r0, [r1]\n\t"
                "adds r0, r3, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r3, r0, #0x10\n\t"
                "ldrh r0, [r6, #0x26]\n\t"
                "cmp r3, r0\n\t"
                "blo .LcopyQueue_56\n\t"
                ".LcopyQueue_57:\n\t"
                "adds r4, r5, #0\n\t"
                "mov r1, r8\n\t"
                "subs r2, r2, r1\n\t"
                "lsls r0, r7, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "cmp r5, ip\n\t"
                "bne .LcopyQueue_55\n\t"
                "b .LcopyQueue_60\n\t"
                ".align 2, 0\n\t"
                ".LcopyQueuePool_13: .4byte 0x0000FFFF\n\t"
                ".LcopyQueue_58:\n\t"
                "ldr r2, [sp, #0x14]\n\t"
                "adds r0, r2, #0\n\t"
                "muls r0, r7, r0\n\t"
                "ldr r3, [sp, #8]\n\t"
                "adds r1, r0, #0\n\t"
                "muls r1, r3, r1\n\t"
                "ldr r0, [r6, #0x10]\n\t"
                "adds r0, r0, r1\n\t"
                "ldr r7, [sp, #0x10]\n\t"
                "adds r1, r7, #0\n\t"
                "muls r1, r3, r1\n\t"
                "adds r2, r0, r1\n\t"
                "subs r0, r5, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "mov r0, r8\n\t"
                "lsls r0, r0, #0x10\n\t"
                "mov sl, r0\n\t"
                "ldr r1, .LcopyQueuePool_14\n\t"
                "cmp r5, r1\n\t"
                "beq .LcopyQueue_60\n\t"
                "ldr r3, .LcopyQueuePool_15\n\t"
                "asrs r0, r0, #0x10\n\t"
                "subs r0, #1\n\t"
                "mov r8, r0\n\t"
                "mov ip, r1\n\t"
                "movs r7, #0x80\n\t"
                "lsls r7, r7, #0x18\n\t"
                "mov r9, r7\n\t"
                "ldr r1, [sp]\n\t"
                "ldr r7, [sp, #8]\n\t"
                "adds r0, r1, #0\n\t"
                "muls r0, r7, r0\n\t"
                "str r0, [sp, #0x40]\n\t"
                ".LcopyQueue_59:\n\t"
                "str r2, [r3]\n\t"
                "str r4, [r3, #4]\n\t"
                "ldrh r0, [r6, #0x26]\n\t"
                "mov r1, r8\n\t"
                "subs r0, r0, r1\n\t"
                "ldr r7, [sp, #8]\n\t"
                "muls r0, r7, r0\n\t"
                "lsrs r1, r0, #0x1f\n\t"
                "adds r0, r0, r1\n\t"
                "asrs r0, r0, #1\n\t"
                "mov r1, r9\n\t"
                "orrs r0, r1\n\t"
                "str r0, [r3, #8]\n\t"
                "ldr r0, [r3, #8]\n\t"
                "ldr r7, [sp, #0xc]\n\t"
                "adds r4, r4, r7\n\t"
                "ldr r0, [sp, #0x40]\n\t"
                "adds r2, r2, r0\n\t"
                "subs r0, r5, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "cmp r5, ip\n\t"
                "bne .LcopyQueue_59\n\t"
                ".LcopyQueue_60:\n\t"
                "mov r1, sl\n\t"
                "asrs r7, r1, #0x10\n\t"
                "cmp r7, #0\n\t"
                "bne .LcopyQueue_61\n\t"
                "b .LcopyQueue_87\n\t"
                ".LcopyQueue_61:\n\t"
                "ldrh r0, [r6, #0x24]\n\t"
                "ldr r2, [sp, #0xc]\n\t"
                "muls r0, r2, r0\n\t"
                "ldr r1, [r6, #0xc]\n\t"
                "adds r1, r1, r0\n\t"
                "ldrh r0, [r6, #0x22]\n\t"
                "ldrh r2, [r6, #0x14]\n\t"
                "adds r0, r0, r2\n\t"
                "ldr r3, [sp, #0x10]\n\t"
                "subs r0, r0, r3\n\t"
                "ldr r4, [sp, #8]\n\t"
                "muls r0, r4, r0\n\t"
                "adds r4, r1, r0\n\t"
                "ldrh r0, [r6, #0x28]\n\t"
                "adds r0, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "ldrh r1, [r6, #0x2e]\n\t"
                "movs r3, #0x80\n\t"
                "lsls r3, r3, #1\n\t"
                "adds r0, r3, #0\n\t"
                "ands r0, r1\n\t"
                "cmp r0, #0\n\t"
                "beq .LcopyQueue_71\n\t"
                "movs r0, #0x80\n\t"
                "ands r0, r1\n\t"
                "cmp r0, #0\n\t"
                "beq .LcopyQueue_66\n\t"
                "ldr r1, [sp, #0x14]\n\t"
                "adds r0, r1, r5\n\t"
                "subs r0, #1\n\t"
                "muls r0, r2, r0\n\t"
                "ldr r2, [sp, #8]\n\t"
                "muls r0, r2, r0\n\t"
                "ldr r1, [r6, #0x10]\n\t"
                "adds r1, r1, r0\n\t"
                "subs r0, r7, #1\n\t"
                "muls r0, r2, r0\n\t"
                "adds r2, r1, r0\n\t"
                "subs r0, r5, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "ldr r3, .LcopyQueuePool_14\n\t"
                "cmp r5, r3\n\t"
                "bne .LcopyQueue_62\n\t"
                "b .LcopyQueue_87\n\t"
                ".LcopyQueue_62:\n\t"
                "ldr r0, [sp]\n\t"
                "ldr r1, [sp, #8]\n\t"
                "adds r7, r0, #0\n\t"
                "muls r7, r1, r7\n\t"
                "mov r8, r7\n\t"
                "mov sl, r3\n\t"
                ".LcopyQueue_63:\n\t"
                "movs r3, #0\n\t"
                "subs r7, r5, #1\n\t"
                "ldr r0, [sp, #0xc]\n\t"
                "adds r5, r4, r0\n\t"
                "ldrh r1, [r6, #0x26]\n\t"
                "cmp r3, r1\n\t"
                "bhs .LcopyQueue_65\n\t"
                "movs r0, #0xc0\n\t"
                "lsls r0, r0, #4\n\t"
                "mov r9, r0\n\t"
                ".LcopyQueue_64:\n\t"
                "lsls r0, r3, #1\n\t"
                "adds r1, r0, r4\n\t"
                "mov ip, r1\n\t"
                "subs r0, r2, r0\n\t"
                "ldrh r0, [r0]\n\t"
                "mov r1, r9\n\t"
                "eors r0, r1\n\t"
                "mov r1, ip\n\t"
                "strh r0, [r1]\n\t"
                "adds r0, r3, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r3, r0, #0x10\n\t"
                "ldrh r0, [r6, #0x26]\n\t"
                "cmp r3, r0\n\t"
                "blo .LcopyQueue_64\n\t"
                ".LcopyQueue_65:\n\t"
                "adds r4, r5, #0\n\t"
                "mov r1, r8\n\t"
                "subs r2, r2, r1\n\t"
                "lsls r0, r7, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "cmp r5, sl\n\t"
                "bne .LcopyQueue_63\n\t"
                "b .LcopyQueue_87\n\t"
                ".align 2, 0\n\t"
                ".LcopyQueuePool_14: .4byte 0x0000FFFF\n\t"
                ".LcopyQueuePool_15: .4byte 0x040000D4\n\t"
                ".LcopyQueue_66:\n\t"
                "ldr r3, [sp, #0x14]\n\t"
                "adds r0, r3, #0\n\t"
                "muls r0, r2, r0\n\t"
                "ldr r1, [sp, #8]\n\t"
                "muls r0, r1, r0\n\t"
                "ldr r1, [r6, #0x10]\n\t"
                "adds r1, r1, r0\n\t"
                "subs r0, r7, #1\n\t"
                "ldr r2, [sp, #8]\n\t"
                "muls r0, r2, r0\n\t"
                "adds r2, r1, r0\n\t"
                "subs r0, r5, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "ldr r3, .LcopyQueuePool_16\n\t"
                "cmp r5, r3\n\t"
                "bne .LcopyQueue_67\n\t"
                "b .LcopyQueue_87\n\t"
                ".LcopyQueue_67:\n\t"
                "ldr r0, [sp]\n\t"
                "ldr r1, [sp, #8]\n\t"
                "adds r7, r0, #0\n\t"
                "muls r7, r1, r7\n\t"
                "mov r8, r7\n\t"
                "mov sl, r3\n\t"
                ".LcopyQueue_68:\n\t"
                "movs r3, #0\n\t"
                "subs r7, r5, #1\n\t"
                "ldr r0, [sp, #0xc]\n\t"
                "adds r5, r4, r0\n\t"
                "ldrh r1, [r6, #0x26]\n\t"
                "cmp r3, r1\n\t"
                "bhs .LcopyQueue_70\n\t"
                "movs r0, #0x80\n\t"
                "lsls r0, r0, #3\n\t"
                "mov r9, r0\n\t"
                ".LcopyQueue_69:\n\t"
                "lsls r0, r3, #1\n\t"
                "adds r1, r0, r4\n\t"
                "mov ip, r1\n\t"
                "subs r0, r2, r0\n\t"
                "ldrh r0, [r0]\n\t"
                "mov r1, r9\n\t"
                "eors r0, r1\n\t"
                "mov r1, ip\n\t"
                "strh r0, [r1]\n\t"
                "adds r0, r3, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r3, r0, #0x10\n\t"
                "ldrh r0, [r6, #0x26]\n\t"
                "cmp r3, r0\n\t"
                "blo .LcopyQueue_69\n\t"
                ".LcopyQueue_70:\n\t"
                "adds r4, r5, #0\n\t"
                "add r2, r8\n\t"
                "lsls r0, r7, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "cmp r5, sl\n\t"
                "bne .LcopyQueue_68\n\t"
                "b .LcopyQueue_87\n\t"
                ".align 2, 0\n\t"
                ".LcopyQueuePool_16: .4byte 0x0000FFFF\n\t"
                ".LcopyQueue_71:\n\t"
                "movs r0, #0x80\n\t"
                "ands r0, r1\n\t"
                "cmp r0, #0\n\t"
                "beq .LcopyQueue_76\n\t"
                "ldr r1, [sp, #0x14]\n\t"
                "adds r0, r1, r5\n\t"
                "subs r0, #1\n\t"
                "muls r0, r2, r0\n\t"
                "ldr r2, [sp, #8]\n\t"
                "adds r1, r0, #0\n\t"
                "muls r1, r2, r1\n\t"
                "ldr r0, [r6, #0x10]\n\t"
                "adds r2, r0, r1\n\t"
                "subs r0, r5, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "ldr r3, .LcopyQueuePool_17\n\t"
                "cmp r5, r3\n\t"
                "bne .LcopyQueue_72\n\t"
                "b .LcopyQueue_87\n\t"
                ".LcopyQueue_72:\n\t"
                "mov r0, sl\n\t"
                "str r0, [sp, #0x30]\n\t"
                "mov sl, r7\n\t"
                "ldr r3, [sp]\n\t"
                "ldr r7, [sp, #8]\n\t"
                "adds r1, r3, #0\n\t"
                "muls r1, r7, r1\n\t"
                "mov r8, r1\n\t"
                ".LcopyQueue_73:\n\t"
                "movs r3, #0\n\t"
                "subs r7, r5, #1\n\t"
                "ldr r0, [sp, #0xc]\n\t"
                "adds r5, r4, r0\n\t"
                "cmp r3, sl\n\t"
                "bge .LcopyQueue_75\n\t"
                "movs r1, #0x80\n\t"
                "lsls r1, r1, #4\n\t"
                "mov r9, r1\n\t"
                "ldr r0, [sp, #0x30]\n\t"
                "asrs r0, r0, #0x10\n\t"
                "mov ip, r0\n\t"
                ".LcopyQueue_74:\n\t"
                "lsls r0, r3, #1\n\t"
                "adds r1, r0, r4\n\t"
                "str r1, [sp, #0x3c]\n\t"
                "adds r0, r0, r2\n\t"
                "ldrh r0, [r0]\n\t"
                "mov r1, r9\n\t"
                "eors r0, r1\n\t"
                "ldr r1, [sp, #0x3c]\n\t"
                "strh r0, [r1]\n\t"
                "adds r0, r3, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r3, r0, #0x10\n\t"
                "cmp r3, ip\n\t"
                "blt .LcopyQueue_74\n\t"
                ".LcopyQueue_75:\n\t"
                "adds r4, r5, #0\n\t"
                "mov r3, r8\n\t"
                "subs r2, r2, r3\n\t"
                "lsls r0, r7, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "ldr r7, .LcopyQueuePool_17\n\t"
                "cmp r5, r7\n\t"
                "bne .LcopyQueue_73\n\t"
                "b .LcopyQueue_87\n\t"
                ".align 2, 0\n\t"
                ".LcopyQueuePool_17: .4byte 0x0000FFFF\n\t"
                ".LcopyQueue_76:\n\t"
                "ldr r1, [sp, #0x14]\n\t"
                "adds r0, r1, #0\n\t"
                "muls r0, r2, r0\n\t"
                "ldr r2, [sp, #8]\n\t"
                "adds r1, r0, #0\n\t"
                "muls r1, r2, r1\n\t"
                "ldr r0, [r6, #0x10]\n\t"
                "adds r2, r0, r1\n\t"
                "subs r0, r5, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "ldr r3, .LcopyQueuePool_18\n\t"
                "cmp r5, r3\n\t"
                "bne .LcopyQueue_77\n\t"
                "b .LcopyQueue_87\n\t"
                ".LcopyQueue_77:\n\t"
                "ldr r3, .LcopyQueuePool_19\n\t"
                "ldr r1, [sp, #8]\n\t"
                "adds r0, r7, #0\n\t"
                "muls r0, r1, r0\n\t"
                "lsrs r1, r0, #0x1f\n\t"
                "adds r0, r0, r1\n\t"
                "asrs r0, r0, #1\n\t"
                "mov r8, r0\n\t"
                "movs r0, #0x80\n\t"
                "lsls r0, r0, #0x18\n\t"
                "mov r7, r8\n\t"
                "orrs r7, r0\n\t"
                "mov r8, r7\n\t"
                "ldr r1, [sp]\n\t"
                "ldr r7, [sp, #8]\n\t"
                "adds r0, r1, #0\n\t"
                "muls r0, r7, r0\n\t"
                "mov r9, r0\n\t"
                ".LcopyQueue_78:\n\t"
                "str r2, [r3]\n\t"
                "str r4, [r3, #4]\n\t"
                "mov r0, r8\n\t"
                "str r0, [r3, #8]\n\t"
                "ldr r0, [r3, #8]\n\t"
                "ldr r1, [sp, #0xc]\n\t"
                "adds r4, r4, r1\n\t"
                "add r2, r9\n\t"
                "subs r0, r5, #1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r5, r0, #0x10\n\t"
                "ldr r7, .LcopyQueuePool_18\n\t"
                "cmp r5, r7\n\t"
                "bne .LcopyQueue_78\n\t"
                "b .LcopyQueue_87\n\t"
                ".align 2, 0\n\t"
                ".LcopyQueuePool_18: .4byte 0x0000FFFF\n\t"
                ".LcopyQueuePool_19: .4byte 0x040000D4\n\t"
                ".LcopyQueue_79:\n\t"
                "lsrs r0, r4, #3\n\t"
                "ldrh r1, [r6, #0x1e]\n\t"
                "adds r0, r0, r1\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r0, r0, #0x10\n\t"
                "str r0, [sp, #0x10]\n\t"
                "ldrh r0, [r6, #0x32]\n\t"
                "lsrs r0, r0, #3\n\t"
                "ldrh r2, [r6, #0x20]\n\t"
                "adds r0, r0, r2\n\t"
                "lsls r0, r0, #0x10\n\t"
                "lsrs r0, r0, #0x10\n\t"
                "str r0, [sp, #0x14]\n\t"
                "movs r3, #0\n\t"
                "mov sl, r3\n\t"
                "ldrh r4, [r6, #0x26]\n\t"
                "cmp sl, r4\n\t"
                "bge .LcopyQueue_87\n\t"
                ".LcopyQueue_80:\n\t"
                "ldr r4, [sp, #0x10]\n\t"
                "add r4, sl\n\t"
                "ldrh r1, [r6, #0x14]\n\t"
                "adds r0, r4, #0\n\t"
                "bl Div\n\t"
                "str r0, [sp, #0x24]\n\t"
                "ldrh r1, [r6, #0x14]\n\t"
                "adds r7, r0, #0\n\t"
                "adds r0, r7, #0\n\t"
                "muls r0, r1, r0\n\t"
                "subs r4, r4, r0\n\t"
                "str r4, [sp, #0x28]\n\t"
                "ldrh r0, [r6, #0x28]\n\t"
                "mov r8, r0\n\t"
                "ldrh r0, [r6, #0x26]\n\t"
                "mov r2, sl\n\t"
                "subs r0, r0, r2\n\t"
                "subs r1, r1, r4\n\t"
                "cmp r1, r0\n\t"
                "ble .LcopyQueue_81\n\t"
                "adds r1, r0, #0\n\t"
                ".LcopyQueue_81:\n\t"
                "ldr r4, [sp, #8]\n\t"
                "adds r3, r1, #0\n\t"
                "muls r3, r4, r3\n\t"
                "str r3, [sp, #0x2c]\n\t"
                "movs r7, #0\n\t"
                "mov r9, r7\n\t"
                "add r1, sl\n\t"
                "str r1, [sp, #0x34]\n\t"
                "cmp r9, r8\n\t"
                "bge .LcopyQueue_86\n\t"
                ".LcopyQueue_82:\n\t"
                "ldr r4, [sp, #0x14]\n\t"
                "add r4, r9\n\t"
                "ldrh r1, [r6, #0x16]\n\t"
                "adds r0, r4, #0\n\t"
                "bl Div\n\t"
                "ldrh r3, [r6, #0x16]\n\t"
                "adds r1, r0, #0\n\t"
                "muls r1, r3, r1\n\t"
                "subs r4, r4, r1\n\t"
                "subs r5, r3, r4\n\t"
                "ldrh r1, [r6, #0x3c]\n\t"
                "lsls r1, r1, #1\n\t"
                "muls r1, r0, r1\n\t"
                "ldr r0, [sp, #0x24]\n\t"
                "lsls r2, r0, #1\n\t"
                "ldr r0, [r6, #0x38]\n\t"
                "adds r0, r0, r1\n\t"
                "adds r0, r0, r2\n\t"
                "ldrh r0, [r0]\n\t"
                "ldrh r2, [r6, #0x14]\n\t"
                "muls r0, r2, r0\n\t"
                "adds r1, r0, #0\n\t"
                "muls r1, r3, r1\n\t"
                "adds r0, r4, #0\n\t"
                "muls r0, r2, r0\n\t"
                "ldr r2, [sp, #0x28]\n\t"
                "adds r0, r0, r2\n\t"
                "adds r1, r1, r0\n\t"
                "ldr r3, [sp, #8]\n\t"
                "muls r1, r3, r1\n\t"
                "ldr r0, [r6, #0x10]\n\t"
                "adds r0, r0, r1\n\t"
                "str r0, [sp, #0x40]\n\t"
                "ldrh r1, [r6, #0x24]\n\t"
                "ldr r0, [r6, #0xc]\n\t"
                "adds r0, r0, r1\n\t"
                "ldr r4, [sp, #0xc]\n\t"
                "mov r1, r9\n\t"
                "muls r1, r4, r1\n\t"
                "adds r0, r0, r1\n\t"
                "ldrh r7, [r6, #0x22]\n\t"
                "adds r0, r0, r7\n\t"
                "mov r1, sl\n\t"
                "muls r1, r3, r1\n\t"
                "adds r3, r0, r1\n\t"
                "add r9, r5\n\t"
                "cmp r5, r8\n\t"
                "ble .LcopyQueue_83\n\t"
                "mov r5, r8\n\t"
                ".LcopyQueue_83:\n\t"
                "mov r0, r8\n\t"
                "subs r0, r0, r5\n\t"
                "mov r8, r0\n\t"
                "adds r0, r5, #0\n\t"
                "subs r5, #1\n\t"
                "cmp r0, #0\n\t"
                "beq .LcopyQueue_85\n\t"
            "\n\t.syntax divided"
            : : "r"(b_r0), "r"(bg), "l"(keptSrcRowTiles) : "r1", "r2", "r3", "r4", "r5", "r7", "r8", "r9", "r10", "r12", "lr", "memory"
        );
            }
        {
            register u32 dma_r2 asm("r2") = (u32)&REG_DMA3SAD;
            asm volatile(
                ".syntax unified\n\t"
                "ldr r1, [sp, #0x2c]\n\t"
                "lsrs r0, r1, #0x1f\n\t"
                "adds r0, r1, r0\n\t"
                "asrs r1, r0, #1\n\t"
                "movs r0, #0x80\n\t"
                "lsls r0, r0, #0x18\n\t"
                "orrs r1, r0\n\t"
                "ldr r7, [sp]\n\t"
                "ldr r0, [sp, #8]\n\t"
                "adds r4, r7, #0\n\t"
                "muls r4, r0, r4\n\t"
                "mov ip, r4\n\t"
                ".LcopyQueue_84:\n\t"
                "ldr r4, [sp, #0x40]\n\t"
                "str r4, [r2]\n\t"
                "str r3, [r2, #4]\n\t"
                "str r1, [r2, #8]\n\t"
                "ldr r0, [r2, #8]\n\t"
                "ldr r7, [sp, #0xc]\n\t"
                "adds r3, r3, r7\n\t"
                "add r4, ip\n\t"
                "str r4, [sp, #0x40]\n\t"
                "adds r0, r5, #0\n\t"
                "subs r5, #1\n\t"
                "cmp r0, #0\n\t"
                "bne .LcopyQueue_84\n\t"
                ".LcopyQueue_85:\n\t"
                "ldrh r0, [r6, #0x28]\n\t"
                "cmp r9, r0\n\t"
                "blt .LcopyQueue_82\n\t"
                ".LcopyQueue_86:\n\t"
                "ldr r1, [sp, #0x34]\n\t"
                "mov sl, r1\n\t"
                "ldrh r2, [r6, #0x26]\n\t"
                "cmp sl, r2\n\t"
                "blt .LcopyQueue_80\n\t"
                ".LcopyQueue_87:\n\t"
                "\n\t.syntax divided"
                : : "r"(dma_r2), "r"(bg) : "r0", "r1", "r3", "r4", "r5", "r7", "r8", "r9", "r10", "r12", "lr", "memory"
            );
        }
        {
            register u32 vc asm("r0") = (u32)&REG_VCOUNT;
            asm("" : "+r"(vc));
            (void)*(vu16 *)vc;
        }
        bg->lastScrollX = bg->scrollX;
        bg->lastScrollY = bg->scrollY;
        cursor_r3 = &gBgUploadQueueRead;
        index_r4 = &gBgUploadQueueWrite;
    loop_check:
        {
            register u32 c0 asm("r0") = *cursor_r3;
            register u32 iv asm("r7");
            asm("ldrb %0, [%1]" : "=l"(iv) : "l"(index_r4));
            asm("" : "+r"(c0));
            if (c0 != iv)
                goto loop_top;
        }
        }
    }
ret_true:
    return TRUE;
}
#else
bool32 BgLayer_ProcessCopyQueue(void)
{
    u16 srcRowTiles;
    s32 wrapScreenOffset = 0;
    s32 bytesPerTileIndex;
    u16 vramRowBytes; // line-size ?
    u16 srcTileX;
    u16 srcTileY;
    u32 affine; // -> r3
    u32 bgId; // -> r5 = (bg->flags & BGLAYER_FLAGS_SLOT_MASK)
    s32 rowSpanBytes;
    u32 dmaSize;
    s32 i;
    s32 j;
    u16 k;

#if (GAME_TITLE_ACTIVE <= GAME_TITLE_SA2)
    // TODO: RENDERER #defines in SA3
#if (RENDERER == RENDERER_OPENGL)
    // TEMP
    Platform_ProcessBackgroundsCopyQueue();
    return TRUE;
#endif
#endif

    while (gBgUploadQueueRead != gBgUploadQueueWrite) {
        BgLayerState *bg;

#if !PORTABLE
        // TODO: This #if should not be required.
        if (!(REG_DISPSTAT & DISPSTAT_VBLANK))
            return FALSE;
#endif

        // _08002B64
        REG_VCOUNT;
        {
            BgLayerState **backgrounds = &gBgUploadQueue[0];
            s32 index = gBgUploadQueueRead;
            bg = backgrounds[index];
            gBgUploadQueueRead = (gBgUploadQueueRead + 1) % ARRAY_COUNT(gBgUploadQueue);

            if ((bg->flags & BACKGROUND_FLAG_REDRAW_ON_SCROLL) && (bg->scrollX == bg->lastScrollX) && bg->scrollY == bg->lastScrollY)
                continue;
        }
        // NOTE: register r4 = sp00
        srcRowTiles = bg->srcMapTilesX;

        bgId = (bg->flags & BGLAYER_FLAGS_SLOT_MASK);
        if (bgId >= 2 && (gDisplayControl & (DISPCNT_MODE_1 | DISPCNT_MODE_2)) > DISPCNT_MODE_0) {
            affine = (gBgControlRegs[bgId] >> 14);
            vramRowBytes = (0x10 << affine);
            bytesPerTileIndex = 1;
        } else {
            // _08002BD8
#if WIDESCREEN_HACK
            if (bg->flags & BGLAYER_FLAG_STAGE_METATILES) {
                if (gBgControlRegs[bgId] & BGCNT_TXT512x256) {
                    vramRowBytes = 64;
                } else {
                    vramRowBytes = 32;
                }
            } else {
                vramRowBytes = 32;
            }
#else
            vramRowBytes = 32;
#endif
            affine = (gBgControlRegs[bgId] >> 14);
            if ((affine == 1) || (affine == 3)) {
                // HACK: fixes the course select map
#if NON_MATCHING
                vramRowBytes = 64;
#endif
                wrapScreenOffset = 0x800;
            }
            bytesPerTileIndex = 2;
        }

        // _08002BF8
        vramRowBytes = (u16)(vramRowBytes * bytesPerTileIndex);

        if (!(bg->flags & BACKGROUND_FLAG_REDRAW_ON_SCROLL)) {
            if (!(bg->flags & BGLAYER_FLAG_STAGE_METATILES)) {
                // _08002C20
                u8 *vramRowBase = PTR_BYTE_OFFSET(bg->vramMap, bg->destTileY * vramRowBytes);
                u16 *vramRow = PTR_BYTE_OFFSET(vramRowBase, bg->destTileX * bytesPerTileIndex);
                u16 rowsLeft = bg->viewTilesY;
                u16 k;

                // r2 <- bg->flags
                // r3 <- affine
                // r4 <- sp00
                // r5 <- bg->targetTilesY
                // sb = 0x20
                if (bg->flags & BACKGROUND_FLAG_FLIP_X) {
                    // _08002C46
                    if (bg->flags & BACKGROUND_FLAG_FLIP_Y) {
                        u32 srcRowOffset = (((bg->srcTileY + rowsLeft) - 1) * srcRowTiles) * bytesPerTileIndex;
                        void *r2Ptr = PTR_BYTE_OFFSET(bg->mapSrc, srcRowOffset);
                        u16 *srcRow = PTR_BYTE_OFFSET(r2Ptr, ((bg->srcTileX + bg->viewTilesX) - 1) * bytesPerTileIndex);

                        // _08002C7C
                        while (rowsLeft-- != 0) {

                            // _08002C9A
                            for (k = 0; k < bg->viewTilesX; k++) {
                                vramRow[k] = (*(srcRow - k) ^ TILEREF_HVFLIP_BITS);
                            }

                            vramRow = PTR_BYTE_OFFSET(vramRow, vramRowBytes);
                            srcRow = (void *)(((u8 *)srcRow) - (srcRowTiles * bytesPerTileIndex));
                        }
                    } else {
                        // _08002CD4
                        u32 srcRowTileIndex = (bg->srcTileY * srcRowTiles);
                        void *r2Ptr = PTR_BYTE_OFFSET(bg->mapSrc, srcRowTileIndex * bytesPerTileIndex);
                        u32 index2 = ((bg->srcTileX + bg->viewTilesX) - 1);
                        u16 *srcRow = PTR_BYTE_OFFSET(r2Ptr, index2 * bytesPerTileIndex);

                        // _08002D08
                        while (rowsLeft-- != 0) {
                            for (k = 0; k < bg->viewTilesX; k++) {
                                vramRow[k] = (*(srcRow - k) ^ TILEREF_HFLIP_BIT);
                            }

                            vramRow = PTR_BYTE_OFFSET(vramRow, vramRowBytes);
                            srcRow = PTR_BYTE_OFFSET(srcRow, (srcRowTiles * bytesPerTileIndex));
                        }
                    }
                } else {
                    u16 *srcRow;
                    // r2 <- bg->flags
                    // r3 <- affine
                    // r4 <- sp00
                    // r5 <- r5 = bg->targetTilesY
                    // sb = 0x20
                    // _08002D50
                    if (bg->flags & BACKGROUND_FLAG_FLIP_Y) {
                        u32 srcRowOffset = (((bg->srcTileY + rowsLeft) - 1) * srcRowTiles);
                        void *r1Ptr = PTR_BYTE_OFFSET(bg->mapSrc, srcRowOffset * bytesPerTileIndex);
                        srcRow = PTR_BYTE_OFFSET(r1Ptr, bg->srcTileX * bytesPerTileIndex);

                        while (rowsLeft-- != 0) {
                            u16 i;
                            rowSpanBytes = srcRowTiles * bytesPerTileIndex;

                            for (i = 0; i < bg->viewTilesX; i++) {
                                vramRow[i] = srcRow[i] ^ 0x800;
                            }

                            vramRow = PTR_BYTE_OFFSET(vramRow, vramRowBytes);

                            srcRow = (u16 *)(((u8 *)srcRow) - rowSpanBytes);
                        }
                    } else {
// _08002DD4
// HACK: with this block enabled, the map is unreadable off the screen
#ifndef NON_MATCHING
                        if ((affine & 1) && (bytesPerTileIndex == 2) && ((32 - bg->unk22) > 0)
                            && ((bg->targetTilesX + bg->unk22 - 32) > 0)) {
                            s32 vR2;
                            // __08002DF8
                            srcRow = (u16 *)(&bg->layout[bg->unk20 * srcRowTiles] + bg->unk1E);
                            rowSpanBytes = (32 - bg->unk22) * 2;
                            vR2 = (bg->targetTilesX + bg->unk22 - 32) * 2;

                            while (rowsLeft-- != 0) {
                                // _08002E1C
                                // r7 <- bytesPerTileIndex
                                DmaCopy16(3, srcRow, vramRow, rowSpanBytes);
                                DmaCopy16(3, PTR_BYTE_OFFSET(srcRow, rowSpanBytes), PTR_BYTE_OFFSET(vramRow, wrapScreenOffset), vR2);

                                vramRow = PTR_BYTE_OFFSET(vramRow, vramRowBytes);
                                srcRow = PTR_BYTE_OFFSET(srcRow, (srcRowTiles * bytesPerTileIndex));
                            }

                        } else
#endif
                        {
                            // __08002E74
                            u32 srcRowOffset = bg->srcTileY * srcRowTiles * bytesPerTileIndex;
                            void *r1Ptr = PTR_BYTE_OFFSET(bg->mapSrc, srcRowOffset);
                            void *srcRow = PTR_BYTE_OFFSET(r1Ptr, bg->srcTileX * bytesPerTileIndex);

                            // r0 = r0Index
                            // r1 = r1Ptr
                            // r2 = sp00
                            // r4 = r4Ptr
                            // r6 = bg
                            // r7 =
                            while (rowsLeft-- != 0) {
                                // _08002EA4
                                DmaCopy16(3, srcRow, vramRow, (s32)(bg->viewTilesX * bytesPerTileIndex));
                                vramRow = PTR_BYTE_OFFSET(vramRow, vramRowBytes);
                                srcRow = PTR_BYTE_OFFSET(srcRow, srcRowTiles * bytesPerTileIndex);
                            }
                        }
                    }
                }
            } else {
                // ( (bg->flags & BGLAYER_FLAG_STAGE_METATILES) != 0)

                // r3 = affine
                // r6 = bg
                // _08002ED4
                s32 metatileX;
                s32 tileXInMetatile;
                u32 spanBytes;
                s32 spanTilesX;
                srcTileX = bg->srcTileX;
                srcTileY = bg->srcTileY;

                // _08002EE8
                for (i = 0; i < bg->viewTilesX; i += spanTilesX) {
                    s32 metatileXCopy;
                    s32 stripRowsLeft;
                    s32 absTileX = srcTileX + i;
                    s32 colsLeft;

                    metatileX = Div(absTileX, bg->srcMapTilesX);
                    spanTilesX = bg->srcMapTilesX;
                    metatileXCopy = metatileX;

                    tileXInMetatile = absTileX - metatileXCopy * bg->srcMapTilesX;

                    stripRowsLeft = bg->viewTilesY;
                    colsLeft = (bg->viewTilesX - i);
                    spanTilesX -= tileXInMetatile;
                    if (spanTilesX > colsLeft)
                        spanTilesX = (bg->viewTilesX - i);

                    spanBytes = spanTilesX * bytesPerTileIndex;

                    // _08002F28
                    // sb = j
                    for (j = 0; j < bg->viewTilesY;) {
                        void *dmaSrc, *dmaDest;
                        s32 rowsLeft;
#ifndef NON_MATCHING
                        register const u16 *r1Ptr asm("r1");
                        register void *r2Ptr asm("r2");
                        register void *r0Ptr asm("r0");
#else
                        const u16 *r1Ptr;
                        void *r2Ptr;
                        void *r0Ptr;
#endif
                        s32 metatileColOffset;
                        u32 v;
                        s32 tileYInMetatile = srcTileY + j;
                        s32 result = Div(tileYInMetatile, bg->srcMapTilesY);
                        tileYInMetatile -= result * bg->srcMapTilesY;
                        rowsLeft = bg->srcMapTilesY - tileYInMetatile;

                        result *= bg->gridWidth;
                        r2Ptr = (void *)bg->metatileGrid;
                        metatileColOffset = metatileX << 1;
                        r0Ptr = PTR_BYTE_OFFSET(r2Ptr, result * 2);
                        r1Ptr = PTR_BYTE_OFFSET(r0Ptr, metatileColOffset);

                        // r1 = v
                        v = *((u16 *)r1Ptr) * bg->srcMapTilesX * bg->srcMapTilesY;
                        v += tileYInMetatile * bg->srcMapTilesX + tileXInMetatile;
                        v *= bytesPerTileIndex;

                        dmaSrc = ((u8 *)bg->mapSrc) + v;

                        {
                            void *vramCursor;
                            vramCursor = PTR_BYTE_OFFSET(bg->vramMap, bg->destTileY);
                            vramCursor = PTR_BYTE_OFFSET(vramCursor, vramRowBytes * j);
                            vramCursor = PTR_BYTE_OFFSET(vramCursor, bg->destTileX);
                            dmaDest = PTR_BYTE_OFFSET(vramCursor, i * bytesPerTileIndex);
                        }

                        j += rowsLeft;

                        if (rowsLeft > stripRowsLeft)
                            rowsLeft = stripRowsLeft;

                        stripRowsLeft -= rowsLeft;

                        while (rowsLeft-- != 0) {
                            DmaCopy16(3, dmaSrc, dmaDest, (s32)spanBytes);
                            dmaDest += vramRowBytes;
                            dmaSrc += srcRowTiles * bytesPerTileIndex;
                        }
                    }
                }
                // _08002FD6
            }
        } else {
            // r2 <- bg->flags
            // r3 <- bg->unk30
            // r4 <- sp00 == bg->xTiles
            // r5 <- bgId
            // _08002FE8
            if (!(bg->flags & BGLAYER_FLAG_STAGE_METATILES)) {
                // u32 vR2 = bg->xTiles;
                while (bg->scrollX >= srcRowTiles * 8)
                    bg->scrollX -= srcRowTiles * 8;

                while (bg->scrollY >= bg->srcMapTilesY * 8) {
                    bg->scrollY -= bg->srcMapTilesY * 8;
                }
            }
            //_08003034
            gBgScrollShadow[bgId][0] = bg->scrollX & 0x7;
            gBgScrollShadow[bgId][1] = bg->scrollY & 0x7;

            // If a new line of tiles has to be loaded on either axis...
            if ((bg->lastScrollX >> 3 != bg->scrollX >> 3) || (bg->lastScrollY >> 3 != bg->scrollY >> 3)) {
                if (!(bg->flags & BGLAYER_FLAG_STAGE_METATILES)) {
                    // _08003072
                    // TODO: EggescRigHeader'S wrong with the types here (r2 should be s16?)
                    u16 *dstRow;
                    s16 wrapTilesX;
                    u16 rowsLeft;
                    u16 *dstEntry;
                    u32 dstRowOffset;
                    srcTileX = (u16)((bg->scrollX >> 3) + bg->srcTileX);
                    srcTileY = (u16)((bg->scrollY >> 3) + bg->srcTileY);

                    dstRowOffset = (bg->destTileY * vramRowBytes);
                    dstRow = PTR_BYTE_OFFSET(bg->vramMap, dstRowOffset);
                    dstRow = PTR_BYTE_OFFSET(dstRow, bg->destTileX * bytesPerTileIndex);

                    if (((bg->viewTilesX + srcTileX) + 1) > bg->srcMapTilesX) {
                        wrapTilesX = (bg->viewTilesX + srcTileX) - (bg->srcMapTilesX - 1);
                    } else {
                        wrapTilesX = 0;
                    }

                    rowsLeft = bg->viewTilesY + 1;
                    if (bg->flags & BACKGROUND_FLAG_FLIP_X) {
                        // _080030D4
                        if (bg->flags & BACKGROUND_FLAG_FLIP_Y) {
                            // _080030DC
                            u32 index = ((bg->srcTileY + rowsLeft) - 1) * bg->srcMapTilesX;
                            u16 *r1Ptr = PTR_BYTE_OFFSET(bg->mapSrc, index * bytesPerTileIndex);
                            u32 index2 = ((bg->srcTileX + bg->viewTilesX) - 1);
                            u16 *srcRow = PTR_BYTE_OFFSET(r1Ptr, index2 * bytesPerTileIndex);

                            while (rowsLeft-- != 0) {
                                // _08003108
                                for (k = 0; k < bg->viewTilesX; k++) {
                                    u32 mask = TILEREF_HVFLIP_BITS;
                                    // _08003126
                                    dstEntry = &dstRow[k];
                                    *dstEntry = (srcRow[0 - k] ^ mask);
                                }
                                dstRow = PTR_BYTE_OFFSET(dstRow, vramRowBytes);
                                srcRow = (u16 *)(((u8 *)srcRow) - srcRowTiles * bytesPerTileIndex);
                            }
                        } else {
                            // _08003158
                            u32 index;
                            u16 *r1Ptr;
                            u32 index2;
                            u16 *srcRow;
                            index = bg->srcTileY * bg->srcMapTilesX;
                            index *= bytesPerTileIndex;
                            r1Ptr = (u16 *)&((u8 *)bg->mapSrc)[index];
                            index2 = bg->srcTileX + bg->viewTilesX - 1;
                            srcRow = PTR_BYTE_OFFSET(r1Ptr, index2 * bytesPerTileIndex);

                            while (rowsLeft-- != 0) {
                                // _08003180
                                for (k = 0; k < bg->viewTilesX; k++) {
                                    // _0800319E
                                    dstEntry = &dstRow[k];
                                    *dstEntry = (srcRow[0 - k] ^ TILEREF_HFLIP_BIT);
                                }
                                dstRow = PTR_BYTE_OFFSET(dstRow, vramRowBytes);
                                srcRow = PTR_BYTE_OFFSET(srcRow, srcRowTiles * bytesPerTileIndex);
                            }
                        }
                    } else {
                        // _080031D0
                        if (bg->flags & BACKGROUND_FLAG_FLIP_Y) {
                            // _080031D8
                            u32 index = ((srcTileY + rowsLeft) - 1) * bg->srcMapTilesX;
                            u16 *r0Ptr = (u16 *)&((u8 *)bg->mapSrc)[index * bytesPerTileIndex];
                            u32 index2 = srcTileX;
                            u16 *srcRow = PTR_BYTE_OFFSET(r0Ptr, index2 * bytesPerTileIndex);

                            while (rowsLeft-- != 0) {
                                u16 k;

                                for (k = 0; k < bg->viewTilesX; k++) {
                                    dstEntry = &dstRow[k];
                                    *dstEntry = srcRow[k] ^ TILEREF_VFLIP_BIT;
                                }
                                dstRow = PTR_BYTE_OFFSET(dstRow, vramRowBytes);
                                srcRow = (void *)(((u8 *)srcRow) - srcRowTiles * bytesPerTileIndex);
                            }
                        } else {
                            // _08003254
                            u32 index = (srcTileY * bg->srcMapTilesX);
                            u16 *r0Ptr = PTR_BYTE_OFFSET(bg->mapSrc, index * bytesPerTileIndex);
                            u32 index2 = srcTileX;
                            u16 *srcRow = PTR_BYTE_OFFSET(r0Ptr, index2 * bytesPerTileIndex);

                            // _08003298
                            while (rowsLeft-- != 0) {
                                s32 wrapTilesXLessOne = wrapTilesX - 1;
                                DmaCopy16(3, srcRow, dstRow, (s32)({
                                              dmaSize = bg->viewTilesX - wrapTilesXLessOne;
                                              dmaSize *= bytesPerTileIndex;
                                              dmaSize;
                                          }));

                                dstRow = PTR_BYTE_OFFSET(dstRow, vramRowBytes);
                                srcRow = PTR_BYTE_OFFSET(srcRow, srcRowTiles * bytesPerTileIndex);
                            }
                        }
                    }
                    // _080032C4
                    if (wrapTilesX != 0) {
                        // _080032CE
                        u8 *wrapRowBase = PTR_BYTE_OFFSET(bg->vramMap, bg->destTileY * vramRowBytes); // <- r1
                        u32 displayTile = bg->destTileX + bg->srcMapTilesX - srcTileX; // <- r0
                        u16 *dstRow = PTR_BYTE_OFFSET(wrapRowBase, displayTile * bytesPerTileIndex);
                        u16 rowsLeft = (bg->viewTilesY + 1);

                        if (bg->flags & BACKGROUND_FLAG_FLIP_X) {
                            if (bg->flags & BACKGROUND_FLAG_FLIP_Y) {
                                // _08003306
                                u32 index = ((srcTileY + rowsLeft) - 1) * bg->srcMapTilesX;
                                u16 *r1Ptr = PTR_BYTE_OFFSET(bg->mapSrc, index * bytesPerTileIndex);
                                u16 *srcRow = PTR_BYTE_OFFSET(r1Ptr, (wrapTilesX - 1) * bytesPerTileIndex);

                                while (--rowsLeft != (u16)-1) {
                                    for (k = 0; k < bg->viewTilesX; k++) {
                                        dstRow[k] = *(srcRow - k) ^ TILEREF_HVFLIP_BITS;
                                    }
                                    dstRow = PTR_BYTE_OFFSET(dstRow, vramRowBytes);
                                    srcRow = (u16 *)(((u8 *)srcRow) - srcRowTiles * bytesPerTileIndex);
                                }
                            } else {
                                // _08003380
                                u32 index;
                                u16 *srcRow;
                                index = srcTileY * bg->srcMapTilesX;
                                index *= bytesPerTileIndex;
                                wrapRowBase = &((u8 *)bg->mapSrc)[index];
                                srcRow = (u16 *)&wrapRowBase[(wrapTilesX - 1) * bytesPerTileIndex];

                                while (--rowsLeft != (u16)-1) {
                                    for (k = 0; k < bg->viewTilesX; k++) {
                                        dstRow[k] = *(srcRow - k) ^ TILEREF_HFLIP_BIT;
                                    }
                                    dstRow = PTR_BYTE_OFFSET(dstRow, vramRowBytes);
                                    srcRow = PTR_BYTE_OFFSET(srcRow, srcRowTiles * bytesPerTileIndex);
                                }
                            }
                        } else {
                            // _080033F4
                            if (bg->flags & BACKGROUND_FLAG_FLIP_Y) {
                                // _080033FC
                                u32 index = ((srcTileY + rowsLeft) - 1) * bg->srcMapTilesX;
                                u16 *srcRow = (u16 *)&((u8 *)bg->mapSrc)[index * bytesPerTileIndex];

                                // u32 sp30 = r2;
                                while (--rowsLeft != (u16)-1) {
                                    for (k = 0; k < wrapTilesX; k++) {
                                        u16 *dstEntry = &dstRow[k];
                                        *dstEntry = srcRow[k] ^ TILEREF_VFLIP_BIT;
                                    }
                                    dstRow = PTR_BYTE_OFFSET(dstRow, vramRowBytes);
                                    srcRow = (u16 *)(((u8 *)srcRow) - srcRowTiles * bytesPerTileIndex);
                                }
                            } else {
                                // _08003474
                                u32 index = (srcTileY * bg->srcMapTilesX);
                                u16 *srcRow = PTR_BYTE_OFFSET(bg->mapSrc, index * bytesPerTileIndex);

                                while (rowsLeft-- != 0) {
                                    dmaSize = bytesPerTileIndex * wrapTilesX;
                                    // _08003492
                                    DmaCopy16(3, srcRow, dstRow, (s32)dmaSize);

                                    dstRow = PTR_BYTE_OFFSET(dstRow, vramRowBytes);
                                    srcRow = PTR_BYTE_OFFSET(srcRow, srcRowTiles * bytesPerTileIndex);
                                }
                            }
                        }
                    }
                } else {
                    // TilemapAsset is Level Map

                    // _080034DC
                    srcTileX = (bg->scrollX / 8) + bg->srcTileX;
                    srcTileY = (bg->scrollY / 8) + bg->srcTileY;

                    for (i = 0; i < bg->viewTilesX;) {
                        // _08003500
                        s32 scrollAbsTileX = srcTileX + i;
                        s32 scrollMetatileX = Div(scrollAbsTileX, bg->srcMapTilesX);
                        s32 spanTilesX = bg->srcMapTilesX;
                        s32 scrollTileXInMetatile = scrollAbsTileX - (scrollMetatileX * spanTilesX);
                        s32 scrollSpanBytes;
                        // s32 sp34;
                        s32 stripRowsLeft = bg->viewTilesY;
                        s32 remainingX = bg->viewTilesX - i;
                        spanTilesX = spanTilesX - scrollTileXInMetatile;

                        if (spanTilesX > remainingX)
                            spanTilesX = remainingX;

                        // _0800352E
                        scrollSpanBytes = spanTilesX * bytesPerTileIndex;

                        for (j = 0; j < bg->viewTilesY;) {
                            // _08003542
                            s32 divident = srcTileY + j;
                            s32 yPos = Div(divident, bg->srcMapTilesY);
                            s32 scrollTileYInMetatile = divident - (yPos * bg->srcMapTilesY);
                            s32 rowsLeft = bg->srcMapTilesY - scrollTileYInMetatile;
                            { // _0800355C
                                s32 metatileIndex;
                                s32 layoutTileIndex;
                                const u16 *r1Ptr = PTR_BYTE_OFFSET(PTR_BYTE_OFFSET((void *)bg->metatileGrid, (yPos * bg->gridWidth) * 2), scrollMetatileX << 1);
                                s32 mtIndex = *r1Ptr;
#if NON_MATCHING
                                // TEMP: Crash-Fix
                                // 1024: 2^10, max. metatile num
                                // the other 6 bits in a metatile index are used for tile flipping and the palette
                                if (mtIndex >= 1024) {
                                    mtIndex = 0;
                                }
#endif
                                metatileIndex = mtIndex * bg->srcMapTilesX * bg->srcMapTilesY;

                                layoutTileIndex = scrollTileYInMetatile * bg->srcMapTilesX;
                                layoutTileIndex += scrollTileXInMetatile;
                                layoutTileIndex += metatileIndex;

                                {
                                    // r4 <- dmaSrc
                                    u8 *dmaSrc;
                                    u8 *dmaDest;
                                    u8 *destPtr;
                                    // u32 destIndex;
                                    dmaSrc = PTR_BYTE_OFFSET(bg->mapSrc, layoutTileIndex * bytesPerTileIndex);
                                    destPtr = PTR_BYTE_OFFSET(bg->vramMap, bg->destTileY);
                                    destPtr += vramRowBytes * j;
                                    destPtr += +bg->destTileX;
                                    dmaDest = PTR_BYTE_OFFSET(destPtr, i * bytesPerTileIndex);

                                    j += rowsLeft;

                                    if (rowsLeft > stripRowsLeft)
                                        rowsLeft = stripRowsLeft;
                                    stripRowsLeft -= rowsLeft;

                                    // _080035A4
                                    while (rowsLeft-- != 0) {
                                        dmaSize = scrollSpanBytes;
                                        DmaCopy16(3, dmaSrc, dmaDest, (s32)dmaSize);
                                        dmaDest += vramRowBytes;
                                        dmaSrc += srcRowTiles * bytesPerTileIndex;
                                    }
                                }
                            }
                        }

                        i += spanTilesX;
                    }
                }
            }
        }
        // _080035FA
        REG_VCOUNT;
        bg->lastScrollX = bg->scrollX;
        bg->lastScrollY = bg->scrollY;
    }

    return 1;
}
#endif

// Matches in SA2!
// (99.89%) https://decomp.me/scratch/renVB
void BgLayer_StreamAnimFrames(BgLayerState *bg)
{
    TilemapAsset *tilemap = (TilemapAsset *)gTilemapTable[bg->mapAssetId];
    const u8 *tiles;

    if (tilemap->animFrames > 0) {
        if (tilemap->animDelay <= ++bg->animTicksLeft) {
            u32 animTileSize;

            bg->animTicksLeft = 0;

            if (tilemap->animFrames <= ++bg->animFrameIdx)
                bg->animFrameIdx = 0;

            animTileSize = tilemap->animFrameBytes;

            if (!(bg->flags & BGLAYER_FLAG_ANIMATE_TILES)) {
                if (bg->animFrameIdx == 0) {
                    tiles = tilemap->tiles;
                } else {
                    u32 tilesSize;
                    const u8 *_tiles = tilemap->tiles;
                    tilesSize = tilemap->tileBytes;
                    _tiles += tilesSize;
                    tiles = _tiles + (bg->animFrameIdx - 1) * animTileSize;
                }

                VRAM_COPY_ENQUEUE(tiles, bg->tileGfx.dstAddr, animTileSize);
            } else {
#ifndef NON_MATCHING
                register BgLayerState *_bg asm("r4");
                u8 *_tiles;
                asm("" : "=r"(_bg) : "0"(bg));
                _tiles = _bg->tileGfx.dstAddr;
#else
                // TODO: Fake-match
                u8 *_tiles = bg->tileGfx.dstAddr;
#endif
                _tiles += tilemap->tileBytes;
                tiles = _tiles + (bg->animFrameIdx * animTileSize);
                VRAM_COPY_ENQUEUE(tiles, bg->tileGfx.dstAddr, animTileSize);
            }
        }
    }
}

// Differences to SpriteAnim_Step:
// - SPRITE_RESTART_IF_ANIM_CHANGED gets executed *after* the if, in SA1|SA2.
// - Uses kBgAnimCmdHandlers instead of kSpriteAnimCmdHandlers
AnimStepResult BgAnim_StepSprite(SpriteInstance *s)
{
#if (ENGINE_REV_ACTIVE >= ENGINE_REV_1 && ENGINE_REV_ACTIVE <= ENGINE_REV_2)
    if (s->frameFlags & FRAME_BIT_MASK_ANIM_OVER)
        return ANIM_STEP_FINISHED;

    SPRITE_RESTART_IF_ANIM_CHANGED(s);
#elif (ENGINE_REV_ACTIVE == ENGINE_REV_3)
    SPRITE_RESTART_IF_ANIM_CHANGED(s);

    if (s->frameFlags & FRAME_BIT_MASK_ANIM_OVER) {
        return ANIM_STEP_FINISHED;
    }
#endif

    if (s->qFrameTimer > 0)
        s->qFrameTimer -= s->playbackRate * 16;
    else {
        AnimStepResult ret;
        const AnimOpRecord *cmd;
        const AnimOpRecord *script;
        const AnimOpRecord **variants;

        // Handle all the "regular" Animation commands with an ID < 0
        variants = gSpriteTableBase->animations[s->animId];
        script = variants[s->variant];
        cmd = ANIM_SCRIPT_AT(script, s->scriptPos);
        while (cmd->id < 0) {
            // TODO: Fix types to make these const
            ret = kBgAnimCmdHandlers[~cmd->id]((void *)cmd, s);
            if (ret != 1) {
#ifndef NON_MATCHING
                register const AnimOpRecord *newScript asm("r1");
#else
                AnimOpRecord *newScript;
#endif
                if (ret != -1) {
                    return ret;
                }

                // animation has changed
                variants = gSpriteTableBase->animations[s->animId];
                newScript = (AnimOpRecord *)variants[s->variant];
                // reset cursor
                s->scriptPos = 0;
                // load the new script
                script = newScript;
            }
            cmd = ANIM_SCRIPT_AT(script, s->scriptPos);
        }

        // Display the image 'index' for 'delay' frames
        s->qFrameTimer += (((AnimOpHoldFrame *)cmd)->holdFrames << 8);
        s->qFrameTimer -= s->playbackRate * 16;

#if (ENGINE_REV_ACTIVE <= ENGINE_REV_2)
        {
            s32 frame = ((AnimOpHoldFrame *)cmd)->index;
            if (frame != -1) {
                const SpriteAssetSet *sprTables = gSpriteTableBase;

                s->dimensions = &sprTables->dimensions[s->anim][frame];
            } else {
                s->dimensions = (void *)-1;
            }
        }
#endif

#if (ENGINE_REV_ACTIVE == ENGINE_REV_3)
        // TODO: These are in SpriteAnim_Step() in SA1|SA2, but not in SA3!?
        s->frameIdx = ((AnimOpHoldFrame *)cmd)->index;
        s->frameFlags |= FRAME_BIT_MASK_FRAME_TILES_PENDING;
#endif
        s->scriptPos += 2;
    }
    return ANIM_STEP_CONTINUE;
}

s32 BgLayer_SeekSpriteAnimation(SpriteInstance *s, u16 seekFrames)
{
    s32 framesLeft = seekFrames;
    s32 res;
    s32 elapsedFrames = 0;
    s32 loopFrames = elapsedFrames;

    s->lastVariantId = s->variant;
    s->lastAnimId = s->animId;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    FRAME_BIT_LOWER(s, ANIM_OVER);

    {
        const AnimOpRecord *cmd;
        const AnimOpRecord *script;
        const AnimOpRecord **variants;

        // Handle all the "regular" Animation commands with an ID < 0
        variants = gSpriteTableBase->animations[s->animId];
        script = variants[s->variant];

        if (framesLeft >= 0) {
            const AnimOpHandler *tbl;
            do {
                s32 cmdId;
                cmd = ANIM_SCRIPT_AT(script, s->scriptPos);
                cmdId = cmd->id;

                if (cmdId < 0) {
                    tbl = kBgAnimCmdHandlers;
                    do {
                        // TODO: Fix types to make these const
                        if (cmdId == -3) {
                            loopFrames = elapsedFrames;
                        }
                        res = tbl[~cmdId]((void *)cmd, s);
                        if (res != 1) {
                            AnimOpRecord *newScript;

                            if (res != -1) {
                                return res;
                            }

                            // animation has changed
                            variants = gSpriteTableBase->animations[s->animId];
                            newScript = (AnimOpRecord *)variants[s->variant];
                            // reset cursor
                            s->scriptPos = 0;
                            // load the new script
                            script = newScript;
                        }

                        cmd = ANIM_SCRIPT_AT(script, s->scriptPos);
                        cmdId = cmd->id;
                    } while (cmdId < 0);
                }

                // Display the image 'index' for 'delay' frames
                s->qFrameTimer = (((AnimOpHoldFrame *)cmd)->holdFrames << 8);
                framesLeft = (framesLeft - (((AnimOpHoldFrame *)cmd)->holdFrames));
                s->qFrameTimer = -FIXED_SHL_SHORT(framesLeft);

                if ((loopFrames != 0) && framesLeft > 0) {
                    framesLeft = Mod(framesLeft, loopFrames);
                } else {
                    elapsedFrames += ((AnimOpHoldFrame *)cmd)->holdFrames;
                }

                s->frameIdx = ((AnimOpHoldFrame *)cmd)->index;
                s->frameFlags |= FRAME_BIT_MASK_FRAME_TILES_PENDING;
                s->scriptPos += 2;
            } while (framesLeft >= 0);
        }
    }

    return 1;
}

// (-1)
// No differences to animCmd_GetTiles
static AnimStepResult BgAnimCmd_UploadTiles(void *cursor, SpriteInstance *s)
{
    AnimOpLoadTiles *cmd = (AnimOpLoadTiles *)cursor;
    s->scriptPos += ANIM_OP_WORD_COUNT(*cmd);

    if ((s->frameFlags & FRAME_BIT_MASK_SKIP_TILE_LOAD) == 0) {
        s32 tileIndex = cmd->tileIndex;
        const void *tiles;
        u16 size;

        if (tileIndex < 0) {
#ifdef APPLY_ORIGINAL_BUGFIXES
            // Compilers *should* optimize the multiplication with a '<< 6', clearing the
            // high-bit. But if they don't, it could underflow.
            tileIndex &= ~0x80000000;
#endif
            tiles = &gSpriteTableBase->tileData8[tileIndex * TILE_SIZE_8BPP];
            size = cmd->tileCount * TILE_SIZE_8BPP;
        } else {
            tiles = &gSpriteTableBase->tileData4[tileIndex * TILE_SIZE_4BPP];
            size = cmd->tileCount * TILE_SIZE_4BPP;
        }

        VRAM_COPY_ENQUEUE(tiles, s->tiles, size);
    }

    return 1;
}

// (-2)
// This is different to animCmd_GetPalette in that:
// - gBgPaletteShadow is used instead of gObjPaletteShadow
// - gCoreFlags ->  SYS_FLAG_BG_PAL_DIRTY
//   instead of SYS_FLAG_OBJ_PAL_DIRTY
static AnimStepResult BgAnimCmd_UploadPalette(void *cursor, SpriteInstance *s)
{
    AnimOpLoadPalette *cmd = (AnimOpLoadPalette *)cursor;
    s->scriptPos += ANIM_OP_WORD_COUNT(*cmd);

    if (!(s->frameFlags & FRAME_BIT_MASK_SKIP_PALETTE_LOAD)) {
        s32 paletteIndex = cmd->paletteIndex;

        if (gCoreFlags & FLAGS_PALETTE_FILTER_BG) {
            PaletteFilter_UploadBgThroughMap(&gSpriteTableBase->palettes[paletteIndex * 16], (u8)((s->paletteSlot * 16) + (cmd->destColorOffset & 0xFF)),
                                cmd->numColors);
        } else {
            DmaCopy16(3, &gSpriteTableBase->palettes[paletteIndex * 16], &gBgPaletteShadow[s->paletteSlot * 16 + cmd->destColorOffset],
                      cmd->numColors * 2);
            gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
        }
    }

    return 1;
}

static AnimStepResult BgAnimCmd_InstallHitbox(void *cursor, SpriteInstance *s)
{
    AnimOpAddHitbox *cmd = (AnimOpAddHitbox *)cursor;
    s32 index = cmd->hitbox.index & 0xF;
    s->scriptPos += ANIM_OP_WORD_COUNT(*cmd);

    DmaCopy32(3, &cmd->hitbox, &s->hitboxSlots[index].index, sizeof(HitboxSlot));

    if ((cmd->hitbox.bounds.xMin == 0) && (cmd->hitbox.bounds.yMin == 0) && (cmd->hitbox.bounds.xMax == 0) && (cmd->hitbox.bounds.yMax == 0)) {
        s->hitboxSlots[index].index = -1;
    } else {
        if (s->frameFlags & FRAME_BIT_MASK_Y_FLIP) {
            SWAP_BYTES_XOR(s->hitboxSlots[index].bounds.yMin, s->hitboxSlots[index].bounds.yMax);
        }

        if (s->frameFlags & FRAME_BIT_MASK_X_FLIP) {
            SWAP_BYTES_XOR(s->hitboxSlots[index].bounds.xMin, s->hitboxSlots[index].bounds.xMax);
        }
    }

    return 1;
}

void BgLayer_QueueSprite(SpriteInstance *s)
{
    const SpriteFrameInfo *dims;
    u32 bgId;

    gBgSpriteList[gBgSpriteListCount] = s;
    gBgSpriteListCount++;

    if (s->frameIdx != -1) {
        if ((s->frameIdx >> 28) == 0) {
            dims = &gSpriteTableBase->dimensions[s->animId][s->frameIdx];
        } else {
            dims = (const SpriteFrameInfo *)&((const SpriteFrameInfoRef *)gSpriteTableBase->dimensions[s->animId])[s->frameIdx];
        }

        bgId = FRAME_BIT_GET(s, BG_ID);
        if ((bgId <= 1) || ((gDisplayControl & 0x3) != DISPCNT_MODE_1)) {
            gBgScrollShadow[bgId][0] = Mod(dims->offsetX - s->x, 16);
            gBgScrollShadow[bgId][1] = Mod(dims->offsetY - s->y, 8);
        }

        gBgControlRegs[bgId] &= ~BGCNT_PRIORITY(3);
        gBgControlRegs[bgId] |= FRAME_BIT_GET(s, PRIORITY);

        if ((s->frameIdx >> 28) == 1) {
            if (s->frameFlags & FRAME_BIT_MASK_FRAME_TILES_PENDING) {
                u32 packedTileList;
                u32 idx;
                u32 count;
                const s32 *tilePtr;
                u16 tileSize;
                const u8 *tilesBase;
                u16 copySize;
                const u8 *src;
                u8 *dst;
                u8 i;

                FRAME_BIT_LOWER(s, FRAME_TILES_PENDING);

                packedTileList = ((const SpriteFrameInfoRef *)dims)->tileListRef;
                idx = packedTileList & 0x00FFFFFF;
                count = packedTileList >> 24;
                tilePtr = (const s32 *)&gSpriteTableBase->frameTileIndices[idx];

                if (*tilePtr >= 0) {
                    tileSize = 32;
                    tilesBase = gSpriteTableBase->tileData4;
                } else {
                    tileSize = 64;
                    tilesBase = gSpriteTableBase->tileData8;
                }

                copySize = tileSize;
                src = tilesBase + (*tilePtr++ * copySize);
                dst = s->tiles;

                for (i = 1; i < count; i++) {
                    const u8 *nextSrc = tilesBase + (*tilePtr++ * tileSize);
                    if (src + copySize == nextSrc) {
                        copySize += tileSize;
                    } else {
                        VRAM_COPY_ENQUEUE(src, dst, copySize);
                        dst += copySize;
                        copySize = tileSize;
                        src = nextSrc;
                    }
                }

                VRAM_COPY_ENQUEUE(src, dst, copySize);
            }
        }
    }
}

#ifndef NON_MATCHING // TODO: Fake-match
bool32 BgLayer_DrawQueuedSprites(void)
{
    volatile OamData oam;
    volatile u32 slotSubframe, slotSprite, slotBgStride, slotCharBase, slotScreenBase, slotOamSub, slotTilesX, slotHalfwordBuf, slotTileShift, slotStepX, slotRowStride, slotRowStrideSigned, slotColumnOffset, slotNextSpriteIndex, slotNextSubframe;
    u8 i;
    SpriteInstance *s;
    register const SpriteFrameInfo *dims asm("sl");

    asm("" : "=m"(oam));
    asm("" : "=m"(slotSubframe), "=m"(slotSprite), "=m"(slotBgStride), "=m"(slotCharBase), "=m"(slotScreenBase), "=m"(slotOamSub), "=m"(slotTilesX), "=m"(slotHalfwordBuf));
    slotTileShift = 5;
    asm("" : "=m"(slotStepX), "=m"(slotRowStride), "=m"(slotRowStrideSigned), "=m"(slotColumnOffset), "=m"(slotNextSpriteIndex), "=m"(slotNextSubframe));

#if !PORTABLE
    if (!(REG_DISPSTAT & DISPSTAT_VBLANK)) {
        return FALSE;
    }
#endif

    if (gBgSpriteListCount != 0) {
        const SpriteAssetSet * const *tables;
        i = 0;
        if (i < gBgSpriteListCount) {
        { u32 frameNum;
        loop_top:
            {
                register u32 off_r0 asm("r0") = (u32)i << 2;
                register SpriteInstance * const *base_r1 asm("r1") = gBgSpriteList;
                s = *(SpriteInstance **)(off_r0 + (u32)base_r1);
            }
            slotSprite = (u32)s;
            frameNum = s->frameIdx;
            {
                register s32 neg1 asm("r0") = -1;
                register u32 next_i asm("r2") = i + 1;
                asm("" : "+r"(neg1));
                slotNextSpriteIndex = next_i;
                if ((s32)frameNum == neg1) {
                    goto next_iter;
                }
            }
            asm("" :: "r"(i), "r"(i), "r"(i), "r"(i), "r"(i), "r"(i), "r"(i), "r"(i), "r"(i), "r"(i));
            asm("" :: "r"(i), "r"(i), "r"(i), "r"(i), "r"(i), "r"(i), "r"(i), "r"(i), "r"(i), "r"(i));
            asm("" :: "r"(i), "r"(i), "r"(i), "r"(i), "r"(i), "r"(i), "r"(i), "r"(i), "r"(i), "r"(i));
            asm("" :: "r"(i), "r"(i), "r"(i), "r"(i), "r"(i), "r"(i), "r"(i), "r"(i), "r"(i), "r"(i));
            if ((frameNum >> 28) == 0) {
                register const SpriteAssetSet * const *t4 asm("r4") = &gSpriteTableBase;
                const SpriteAssetSet *td = *t4;
                register SpriteInstance *s5 asm("r5") = (SpriteInstance *)slotSprite;
                register u32 anim2 asm("r2") = s5->animId;
                dims = &td->dimensions[anim2][frameNum];
                tables = t4;
                asm("" :: "r"(tables), "r"(anim2));
            } else {
                asm volatile(
                    "ldr r7, =gSpriteTableBase\n\t"
                    "ldr r0, [r7, #0]\n\t"
                    "ldr r1, [sp, #12]\n\t"
                    "ldrh r2, [r1, #12]\n\t"
                    "ldr r1, [r0, #4]\n\t"
                    "lsl r0, r2, #2\n\t"
                    "add r0, r0, r1\n\t"
                    "lsl r1, %2, #4\n\t"
                    "ldr r0, [r0, #0]\n\t"
                    "add r0, r0, r1\n\t"
                    "mov sl, r0"
                    : "=r"(dims), "=r"(tables) : "r"(frameNum) : "r0", "r1", "r2"
                );
            }
            asm volatile(
                "ldr r3, [sp, #12]\n\t"
                "ldr r0, [r3, #8]\n\t"
                "mov r1, #192\n\t"
                "lsl r1, r1, #9\n\t"
                "and r0, r1\n\t"
                "lsr r4, r0, #15\n\t"
                "lsl r0, r4, #1\n\t"
                "ldr r5, =gBgControlRegs\n\t"
                "add r0, r0, r5\n\t"
                "ldrh r3, [r0, #0]\n\t"
                "mov r0, #12\n\t"
                "and r0, r3\n\t"
                "lsl r0, r0, #12\n\t"
                "mov r1, #192\n\t"
                "lsl r1, r1, #19\n\t"
                "add r0, r0, r1\n\t"
                "str r0, [sp, #20]\n\t"
                "mov r0, #248\n\t"
                "lsl r0, r0, #5\n\t"
                "and r0, r3\n\t"
                "lsl r0, r0, #3\n\t"
                "add r0, r0, r1\n\t"
                "str r0, [sp, #24]\n\t"
                "mov r0, #128\n\t"
                "and r0, r3\n\t"
                "cmp r0, #0\n\t"
                "beq 3f\n\t"
                "mov r0, #6\n\t"
                "str r0, [sp, #40]\n"
                "3:\n\t"
                "cmp r4, #1\n\t"
                "bhi 4f\n\t"
                "b 10f\n"
                "4:\n\t"
                "ldr r0, =gDisplayControl\n\t"
                "ldrh r1, [r0, #0]\n\t"
                "mov r0, #3\n\t"
                "and r0, r1\n\t"
                "cmp r0, #0\n\t"
                "bne 5f\n\t"
                "b 10f\n"
                "5:\n\t"
                "lsr r1, r3, #14\n\t"
                "mov r0, #128\n\t"
                "lsl r0, r0, #13\n\t"
                "lsl r0, r1\n\t"
                "lsr r0, r0, #16\n\t"
                "str r0, [sp, #16]\n\t"
                "ldr r0, [%1, #0]\n\t"
                "ldr r1, [r0, #8]\n\t"
                "lsl r0, r2, #2\n\t"
                "add r0, r0, r1\n\t"
                "ldr r0, [r0, #0]\n\t"
                "str r0, [sp, #28]\n\t"
                "mov r1, sl\n\t"
                "ldrh r0, [r1, #0]\n\t"
                "ldr r1, =0x00003FFF\n\t"
                "and r1, r0\n\t"
                "lsl r0, r1, #1\n\t"
                "add r0, r0, r1\n\t"
                "lsl r0, r0, #1\n\t"
                "ldr r2, [sp, #28]\n\t"
                "add r2, r2, r0\n\t"
                "str r2, [sp, #28]\n\t"
                "mov r3, #0\n\t"
                "str r3, [sp, #8]\n\t"
                "add %2, #1\n\t"
                "str %2, [sp, #60]\n\t"
                "mov r4, sl\n\t"
                "ldrh r4, [r4, #2]\n\t"
                "cmp r3, r4\n\t"
                "bcc 1f\n\t"
                "b 99f\n"
                "1:\n\t"
                : : "r"(dims), "r"(tables), "r"(i) : "r0", "r1", "r2", "r3", "r4", "r5", "memory"
            );
            asm volatile(
                "mov r9, sp\n\t"
                "ldr r5, [sp, #16]\n\t"
                "lsl r0, r5, #24\n\t"
                "lsr r0, r0, #24\n\t"
                "str r0, [sp, #48]\n"
                "6:\n\t"
                "ldr r1, =0x040000D4\n\t"
                "ldr r6, [sp, #28]\n\t"
                "str r6, [r1, #0]\n\t"
                "mov r7, sp\n\t"
                "str r7, [r1, #4]\n\t"
                "ldr r0, =0x80000003\n\t"
                "str r0, [r1, #8]\n\t"
                "ldr r0, [r1, #8]\n\t"
                "add r6, #6\n\t"
                "str r6, [sp, #28]\n\t"
                "mov r0, r9\n\t"
                "ldrh r3, [r0, #0]\n\t"
                "mov r1, #192\n\t"
                "lsl r1, r1, #8\n\t"
                "and r1, r3\n\t"
                "lsr r1, r1, #12\n\t"
                "ldrh r2, [r0, #2]\n\t"
                "mov r0, #192\n\t"
                "lsl r0, r0, #8\n\t"
                "and r0, r2\n\t"
                "lsr r0, r0, #14\n\t"
                "orr r1, r0\n\t"
                "lsl r1, r1, #1\n\t"
                "ldr r2, =kSpriteOamShapeDims\n\t"
                "add r0, r1, r2\n\t"
                "ldrb r0, [r0, #0]\n\t"
                "lsr r0, r0, #3\n\t"
                "str r0, [sp, #32]\n\t"
                "ldr r4, =kSpriteOamShapeDims + 1\n\t"
                "add r1, r1, r4\n\t"
                "ldrb r0, [r1, #0]\n\t"
                "lsr r0, r0, #3\n\t"
                "mov ip, r0\n\t"
                "mov r4, ip\n\t"
                "ldr r5, [sp, #12]\n\t"
                "mov r6, #18\n\t"
                "ldrsh r1, [r5, r6]\n\t"
                "mov r7, sl\n\t"
                "mov r2, #10\n\t"
                "ldrsh r0, [r7, r2]\n\t"
                "sub r5, r1, r0\n\t"
                "ldr r6, [sp, #12]\n\t"
                "mov r7, #16\n\t"
                "ldrsh r1, [r6, r7]\n\t"
                "mov r2, sl\n\t"
                "mov r6, #8\n\t"
                "ldrsh r0, [r2, r6]\n\t"
                "sub r1, r1, r0\n\t"
                "mov r8, r1\n\t"
                "mov r0, #16\n\t"
                "neg r0, r0\n\t"
                "mov r7, r8\n\t"
                "and r7, r0\n\t"
                "mov r8, r7\n\t"
                "mov r0, #255\n\t"
                "and r0, r3\n\t"
                "add r0, r5, r0\n\t"
                "asr r0, r0, #3\n\t"
                "ldr r1, [sp, #16]\n\t"
                "mul r0, r1\n\t"
                "ldr r2, [sp, #24]\n\t"
                "add r7, r2, r0\n\t"
                "ldr r3, [sp, #12]\n\t"
                "ldr r1, [r3, #0]\n\t"
                "ldr r5, [sp, #20]\n\t"
                "sub r1, r1, r5\n\t"
                "ldr r6, [sp, #40]\n\t"
                "lsr r1, r6\n\t"
                "mov r0, r9\n\t"
                "ldrh r2, [r0, #4]\n\t"
                "ldr r0, =0x000003FF\n\t"
                "and r0, r2\n\t"
                "add r5, r1, r0\n\t"
                "mov r1, #255\n\t"
                "and r5, r1\n\t"
                "sub r0, r4, #1\n\t"
                "lsl r0, r0, #24\n\t"
                "lsr r0, r0, #24\n\t"
                "mov ip, r0\n\t"
                "ldr r2, [sp, #8]\n\t"
                "add r2, #1\n\t"
                "str r2, [sp, #64]\n\t"
                "cmp r4, #0\n\t"
                "beq 9f\n"
                "ldr r3, [sp, #48]\n\t"
                "lsl r0, r3, #24\n\t"
                "asr r0, r0, #24\n\t"
                "str r0, [sp, #52]\n"
                "7:\n\t"
                "mov r4, r9\n\t"
                "ldrh r0, [r4, #2]\n\t"
                "ldr r1, =0x000001FF\n\t"
                "and r1, r0\n\t"
                "add r1, r8\n\t"
                "asr r1, r1, #3\n\t"
                "add r2, r7, r1\n\t"
                "ldr r0, [sp, #32]\n\t"
                "sub r0, #1\n\t"
                "lsl r0, r0, #24\n\t"
                "lsr r3, r0, #24\n\t"
                "mov r6, ip\n\t"
                "sub r6, #1\n\t"
                "ldr r0, [sp, #32]\n\t"
                "cmp r0, #0\n\t"
                "beq 8f\n\t"
                "mov r4, #1\n"
                "20:\n\t"
                "add r0, r2, #0\n\t"
                "and r0, r4\n\t"
                "cmp r0, #0\n\t"
                "bne 21f\n\t"
                "str r5, [sp, #36]\n\t"
                "b 22f\n\t"
                ".align 2, 0\n\t"
                ".ltorg\n"
                "21:\n\t"
                "lsl r0, r5, #8\n\t"
                "ldr r1, [sp, #36]\n\t"
                "orr r1, r0\n\t"
                "lsl r0, r1, #16\n\t"
                "lsr r0, r0, #16\n\t"
                "str r0, [sp, #36]\n\t"
                "strh r0, [r2, #0]\n"
                "22:\n\t"
                "add r0, r5, #1\n\t"
                "lsl r0, r0, #16\n\t"
                "lsr r5, r0, #16\n\t"
                "add r2, #1\n\t"
                "add r1, r3, #0\n\t"
                "sub r0, r1, #1\n\t"
                "lsl r0, r0, #24\n\t"
                "lsr r3, r0, #24\n\t"
                "cmp r1, #0\n\t"
                "bne 20b\n"
                "8:\n\t"
                "add r0, r2, #0\n\t"
                "mov r1, #1\n\t"
                "and r0, r1\n\t"
                "cmp r0, #0\n\t"
                "beq 23f\n\t"
                "ldrh r1, [r2, #0]\n\t"
                "mov r0, #255\n\t"
                "lsl r0, r0, #8\n\t"
                "and r0, r1\n\t"
                "ldr r3, [sp, #36]\n\t"
                "orr r0, r3\n\t"
                "strh r0, [r2, #0]\n"
                "23:\n\t"
                "ldr r4, [sp, #52]\n\t"
                "add r7, r7, r4\n\t"
                "mov r1, ip\n\t"
                "lsl r0, r6, #24\n\t"
                "lsr r0, r0, #24\n\t"
                "mov ip, r0\n\t"
                "cmp r1, #0\n\t"
                "bne 7b\n"
                "9:\n\t"
                "ldr r5, [sp, #64]\n\t"
                "lsl r0, r5, #24\n\t"
                "lsr r0, r0, #24\n\t"
                "str r0, [sp, #8]\n\t"
                "mov r6, sl\n\t"
                "ldrh r6, [r6, #2]\n\t"
                "cmp r0, r6\n\t"
                "bcs 98f\n\t"
                "b 6b\n"
                "98:\n\t"
                "b 99f\n"
                "10:\n\t"
                "mov r0, #0x20\n\t"
                "str r0, [sp, #0x10]\n\t"
                "lsl r0, r4, #1\n\t"
                "add r0, r0, r5\n\t"
                "ldrh r0, [r0]\n\t"
                "lsr r1, r0, #0xe\n\t"
                "sub r0, r1, #2\n\t"
                "lsl r0, r0, #0x18\n\t"
                "lsr r0, r0, #0x18\n\t"
                "cmp r0, #1\n\t"
                "bhi .LdrawQueued_01\n\t"
                "mov r1, #0x40\n\t"
                "str r1, [sp, #0x10]\n\t"
                ".LdrawQueued_01:\n\t"
                "ldr r0, [r7]\n\t"
                "ldr r1, [r0, #8]\n\t"
                "lsl r0, r2, #2\n\t"
                "add r0, r0, r1\n\t"
                "ldr r0, [r0]\n\t"
                "str r0, [sp, #0x1c]\n\t"
                "mov r2, sl\n\t"
                "ldrh r0, [r2]\n\t"
                "ldr r1, =0x00003FFF\n\t"
                "and r1, r0\n\t"
                "lsl r0, r1, #1\n\t"
                "add r0, r0, r1\n\t"
                "lsl r0, r0, #1\n\t"
                "ldr r3, [sp, #0x1c]\n\t"
                "add r3, r3, r0\n\t"
                "str r3, [sp, #0x1c]\n\t"
                "mov r4, #0\n\t"
                "str r4, [sp, #8]\n\t"
                "add r6, #1\n\t"
                "str r6, [sp, #0x3c]\n\t"
                "ldrh r5, [r2, #2]\n\t"
                "cmp r4, r5\n\t"
                "blo .LdrawQueued_02\n\t"
                "b 99f\n\t"
                ".LdrawQueued_02:\n\t"
                "mov r9, sp\n\t"
                ".LdrawQueued_03:\n\t"
                "ldr r1, =0x040000D4\n\t"
                "ldr r6, [sp, #0x1c]\n\t"
                "str r6, [r1]\n\t"
                "mov r7, sp\n\t"
                "str r7, [r1, #4]\n\t"
                "ldr r0, =0x80000003\n\t"
                "str r0, [r1, #8]\n\t"
                "ldr r0, [r1, #8]\n\t"
                "add r6, #6\n\t"
                "str r6, [sp, #0x1c]\n\t"
                "mov r0, r9\n\t"
                "ldrh r2, [r0]\n\t"
                "mov r1, #0xc0\n\t"
                "lsl r1, r1, #8\n\t"
                "and r1, r2\n\t"
                "lsr r1, r1, #0xc\n\t"
                "ldrh r3, [r0, #2]\n\t"
                "mov r0, #0xc0\n\t"
                "lsl r0, r0, #8\n\t"
                "and r0, r3\n\t"
                "lsr r0, r0, #0xe\n\t"
                "orr r1, r0\n\t"
                "lsl r1, r1, #1\n\t"
                "ldr r4, =kSpriteOamShapeDims\n\t"
                "add r0, r1, r4\n\t"
                "ldrb r0, [r0]\n\t"
                "lsr r0, r0, #3\n\t"
                "str r0, [sp, #0x20]\n\t"
                "ldr r5, =kSpriteOamShapeDims+1\n\t"
                "add r1, r1, r5\n\t"
                "ldrb r0, [r1]\n\t"
                "lsr r0, r0, #3\n\t"
                "mov ip, r0\n\t"
                "ldr r4, =0x000001FF\n\t"
                "and r4, r3\n\t"
                "mov r6, #0xff\n\t"
                "and r6, r2\n\t"
                "ldr r7, [sp, #0xc]\n\t"
                "ldrb r0, [r7, #0x1f]\n\t"
                "lsl r0, r0, #0xc\n\t"
                "mov r1, r9\n\t"
                "ldrh r1, [r1, #4]\n\t"
                "add r0, r0, r1\n\t"
                "mov r2, r9\n\t"
                "strh r0, [r2, #4]\n\t"
                "ldr r1, [r7, #8]\n\t"
                "lsr r1, r1, #0xb\n\t"
                "mov r5, #1\n\t"
                "and r1, r5\n\t"
                "mov r7, sl\n\t"
                "ldrh r0, [r7]\n\t"
                "lsr r0, r0, #0xf\n\t"
                "cmp r1, r0\n\t"
                "beq .LdrawQueued_06\n\t"
                "mov r1, #0x80\n\t"
                "lsl r1, r1, #6\n\t"
                "add r0, r1, #0\n\t"
                "eor r0, r3\n\t"
                "strh r0, [r2, #2]\n\t"
                "ldrh r1, [r7]\n\t"
                "mov r0, #0x80\n\t"
                "lsl r0, r0, #7\n\t"
                "and r0, r1\n\t"
                "cmp r0, #0\n\t"
                "beq .LdrawQueued_04\n\t"
                "ldr r2, [sp, #0xc]\n\t"
                "mov r3, #0x12\n\t"
                "ldrsh r0, [r2, r3]\n\t"
                "mov r5, #0xa\n\t"
                "ldrsh r1, [r7, r5]\n\t"
                "b .LdrawQueued_05\n\t"
                ".align 2, 0\n\t"
                ".ltorg\n\t"
                ".LdrawQueued_04:\n\t"
                "ldr r7, [sp, #0xc]\n\t"
                "mov r1, #0x12\n\t"
                "ldrsh r0, [r7, r1]\n\t"
                "mov r2, sl\n\t"
                "ldrh r1, [r2, #6]\n\t"
                "mov r3, #0xa\n\t"
                "ldrsh r2, [r2, r3]\n\t"
                "sub r1, r1, r2\n\t"
                ".LdrawQueued_05:\n\t"
                "add r0, r0, r1\n\t"
                "add r5, r0, #0\n\t"
                "sub r5, #8\n\t"
                "lsl r0, r6, #0x10\n\t"
                "neg r0, r0\n\t"
                "lsr r6, r0, #0x10\n\t"
                "b .LdrawQueued_07\n\t"
                ".LdrawQueued_06:\n\t"
                "ldr r5, [sp, #0xc]\n\t"
                "mov r7, #0x12\n\t"
                "ldrsh r1, [r5, r7]\n\t"
                "mov r2, sl\n\t"
                "mov r3, #0xa\n\t"
                "ldrsh r0, [r2, r3]\n\t"
                "sub r5, r1, r0\n\t"
                ".LdrawQueued_07:\n\t"
                "ldr r7, [sp, #0xc]\n\t"
                "ldr r1, [r7, #8]\n\t"
                "lsr r1, r1, #0xa\n\t"
                "mov r2, sl\n\t"
                "ldrh r0, [r2]\n\t"
                "lsr r0, r0, #0xe\n\t"
                "eor r0, r1\n\t"
                "mov r3, #1\n\t"
                "and r0, r3\n\t"
                "cmp r0, #0\n\t"
                "beq .LdrawQueued_10\n\t"
                "mov r7, r9\n\t"
                "ldrh r0, [r7, #2]\n\t"
                "mov r2, #0x80\n\t"
                "lsl r2, r2, #5\n\t"
                "add r1, r2, #0\n\t"
                "eor r0, r1\n\t"
                "strh r0, [r7, #2]\n\t"
                "mov r3, sl\n\t"
                "ldrh r1, [r3]\n\t"
                "mov r0, #0x80\n\t"
                "lsl r0, r0, #7\n\t"
                "and r0, r1\n\t"
                "cmp r0, #0\n\t"
                "beq .LdrawQueued_08\n\t"
                "ldr r7, [sp, #0xc]\n\t"
                "mov r1, #0x10\n\t"
                "ldrsh r0, [r7, r1]\n\t"
                "mov r2, #8\n\t"
                "ldrsh r1, [r3, r2]\n\t"
                "b .LdrawQueued_09\n\t"
                ".LdrawQueued_08:\n\t"
                "ldr r3, [sp, #0xc]\n\t"
                "mov r7, #0x10\n\t"
                "ldrsh r0, [r3, r7]\n\t"
                "mov r2, sl\n\t"
                "ldrh r1, [r2, #4]\n\t"
                "mov r3, #8\n\t"
                "ldrsh r2, [r2, r3]\n\t"
                "sub r1, r1, r2\n\t"
                ".LdrawQueued_09:\n\t"
                "add r0, r0, r1\n\t"
                "sub r0, #8\n\t"
                "mov r8, r0\n\t"
                "lsl r0, r4, #0x10\n\t"
                "neg r0, r0\n\t"
                "lsr r4, r0, #0x10\n\t"
                "b .LdrawQueued_11\n\t"
                ".LdrawQueued_10:\n\t"
                "ldr r7, [sp, #0xc]\n\t"
                "mov r0, #0x10\n\t"
                "ldrsh r1, [r7, r0]\n\t"
                "mov r2, sl\n\t"
                "mov r3, #8\n\t"
                "ldrsh r0, [r2, r3]\n\t"
                "sub r1, r1, r0\n\t"
                "mov r8, r1\n\t"
                ".LdrawQueued_11:\n\t"
                "mov r0, #0x10\n\t"
                "neg r0, r0\n\t"
                "mov r7, r8\n\t"
                "and r7, r0\n\t"
                "mov r8, r7\n\t"
                "add r0, #8\n\t"
                "and r5, r0\n\t"
                "mov r0, r9\n\t"
                "ldrh r1, [r0, #2]\n\t"
                "mov r0, #0x80\n\t"
                "lsl r0, r0, #5\n\t"
                "and r0, r1\n\t"
                "mov r2, #2\n\t"
                "str r2, [sp, #0x2c]\n\t"
                "cmp r0, #0\n\t"
                "beq .LdrawQueued_12\n\t"
                "mov r3, #0xfe\n\t"
                "str r3, [sp, #0x2c]\n\t"
                ".LdrawQueued_12:\n\t"
                "mov r0, #0x80\n\t"
                "lsl r0, r0, #6\n\t"
                "and r0, r1\n\t"
                "cmp r0, #0\n\t"
                "beq .LdrawQueued_13\n\t"
                "ldr r7, [sp, #0x10]\n\t"
                "lsl r0, r7, #0x19\n\t"
                "neg r0, r0\n\t"
                "b .LdrawQueued_14\n\t"
                ".LdrawQueued_13:\n\t"
                "ldr r1, [sp, #0x10]\n\t"
                "lsl r0, r1, #0x19\n\t"
                ".LdrawQueued_14:\n\t"
                "lsr r0, r0, #0x18\n\t"
                "str r0, [sp, #0x30]\n\t"
                "lsl r0, r6, #0x10\n\t"
                "asr r0, r0, #0x10\n\t"
                "add r0, r5, r0\n\t"
                "asr r0, r0, #2\n\t"
                "ldr r2, [sp, #0x10]\n\t"
                "mul r0, r2, r0\n\t"
                "ldr r3, [sp, #0x18]\n\t"
                "add r7, r3, r0\n\t"
                "ldr r5, [sp, #0xc]\n\t"
                "ldr r1, [r5]\n\t"
                "ldr r6, [sp, #0x14]\n\t"
                "sub r1, r1, r6\n\t"
                "ldr r0, [sp, #0x28]\n\t"
                "lsr r1, r0\n\t"
                "mov r3, r9\n\t"
                "ldrh r2, [r3, #4]"
                : : : "r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "r8", "r9", "r12", "memory"
            );
            {
                register u32 f3ff asm("r0") = 0xF3FF;
                asm volatile(
                "and %0, r2\n\t"
                "add r1, r1, r0\n\t"
                "ldrh r2, [r3, #2]\n\t"
                "mov r0, #0xc0\n\t"
                "lsl r0, r0, #6\n\t"
                "and r0, r2\n\t"
                "lsr r0, r0, #2\n\t"
                "add r1, r1, r0\n\t"
                "lsl r1, r1, #0x10\n\t"
                "lsr r5, r1, #0x10\n\t"
                "mov r1, ip\n\t"
                "sub r0, r1, #1\n\t"
                "lsl r0, r0, #0x18\n\t"
                "lsr r0, r0, #0x18\n\t"
                "mov ip, r0\n\t"
                "ldr r6, [sp, #8]\n\t"
                "add r6, #1\n\t"
                "str r6, [sp, #0x40]\n\t"
                "cmp r1, #0\n\t"
                "beq .LdrawQueued_18\n\t"
                "lsl r0, r4, #0x10\n\t"
                "asr r0, r0, #0x10\n\t"
                "add r0, r8\n\t"
                "asr r0, r0, #2\n\t"
                "str r0, [sp, #0x38]\n\t"
                "ldr r1, [sp, #0x30]\n\t"
                "lsl r0, r1, #0x18\n\t"
                "asr r0, r0, #0x18\n\t"
                "mov r8, r0\n\t"
                ".LdrawQueued_15:\n\t"
                "ldr r3, [sp, #0x38]\n\t"
                "add r2, r7, r3\n\t"
                "ldr r0, [sp, #0x20]\n\t"
                "sub r0, #1\n\t"
                "lsl r0, r0, #0x18\n\t"
                "lsr r3, r0, #0x18\n\t"
                "mov r6, ip\n\t"
                "sub r6, #1\n\t"
                "ldr r4, [sp, #0x20]\n\t"
                "cmp r4, #0\n\t"
                "beq .LdrawQueued_17\n\t"
                "ldr r1, [sp, #0x2c]\n\t"
                "lsl r0, r1, #0x18\n\t"
                "asr r4, r0, #0x18\n\t"
                ".LdrawQueued_16:\n\t"
                "add r1, r5, #0\n\t"
                "add r0, r1, #1\n\t"
                "lsl r0, r0, #0x10\n\t"
                "lsr r5, r0, #0x10\n\t"
                "strh r1, [r2]\n\t"
                "add r2, r2, r4\n\t"
                "add r1, r3, #0\n\t"
                "sub r0, r1, #1\n\t"
                "lsl r0, r0, #0x18\n\t"
                "lsr r3, r0, #0x18\n\t"
                "cmp r1, #0\n\t"
                "bne .LdrawQueued_16\n\t"
                ".LdrawQueued_17:\n\t"
                "add r7, r8\n\t"
                "mov r1, ip\n\t"
                "lsl r0, r6, #0x18\n\t"
                "lsr r0, r0, #0x18\n\t"
                "mov ip, r0\n\t"
                "cmp r1, #0\n\t"
                "bne .LdrawQueued_15\n\t"
                ".LdrawQueued_18:\n\t"
                "ldr r2, [sp, #0x40]\n\t"
                "lsl r0, r2, #0x18\n\t"
                "lsr r0, r0, #0x18\n\t"
                "str r0, [sp, #8]\n\t"
                "mov r3, sl\n\t"
                "ldrh r3, [r3, #2]\n\t"
                "cmp r0, r3\n\t"
                "bhs 99f\n\t"
                "b .LdrawQueued_03\n\t"
                "99:"
                : : "r"(f3ff) : "r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "r8", "r9", "r12", "memory"
            );
            }
        next_iter:
            {
                register u32 r4_i asm("r4") = slotNextSpriteIndex;
                register u32 lim asm("r5");
                i = r4_i;
                asm("" :: "r"(r4_i));
                asm("ldrb %0, [%0]" : "=l"(lim) : "0"(&gBgSpriteListCount));
                if (i < lim) {
                    goto loop_top;
                }
            }
        }
        }
        {
            register u32 zero asm("r0") = 0;
            register vu8 *cnt asm("r6");
            asm("" : "+r"(zero));
            cnt = &gBgSpriteListCount;
            *cnt = zero;
        }
    }

    return TRUE;
}
#else
bool32 BgLayer_DrawQueuedSprites(void)
{
    OamData oam;
    u8 i;
    u8 subframe;
    u16 shapeAndSize;
    SpriteInstance *s;
    const SpriteFrameInfo *dims;
    u32 bgStride;
    void *bgVram;
    u8 *bgBase;
    const OamDataShort *oamSub;
    u32 tilesX;
    s32 xPos;
    s32 yPos;
    u16 oamX, oamY;
    u16 halfwordBuf;
    s32 tileShift = 5;
    s8 xStep;
    s8 yStep;

#if !PORTABLE
    if (!(REG_DISPSTAT & DISPSTAT_VBLANK)) {
        return FALSE;
    }
#endif

    if (gBgSpriteListCount != 0) {
        for (i = 0; i < gBgSpriteListCount; i++) {
            u32 bgId;
            u16 bgCnt;

            s = gBgSpriteList[i];
            if (s->frameIdx == -1) {
                continue;
            }

            if ((s->frameIdx >> 28) == 0) {
                dims = &gSpriteTableBase->dimensions[s->animId][s->frameIdx];
            } else {
                dims = (const SpriteFrameInfo *)&((const SpriteFrameInfoRef *)gSpriteTableBase->dimensions[s->animId])[s->frameIdx];
            }

            bgId = FRAME_BIT_GET(s, BG_ID);
            bgCnt = gBgControlRegs[bgId];
            bgVram = (void *)VRAM + ((bgCnt & BGCNT_CHARBASE(3)) << 12);
            bgBase = (u8 *)VRAM + ((bgCnt & BGCNT_SCREENBASE_MASK) << 3);

            if (bgCnt & BGCNT_256COLOR) {
                tileShift = 6;
            }

            if ((bgId >= 2) && ((gDisplayControl & 0x3) != DISPCNT_MODE_0)) {
                u16 affine = (bgCnt & BGCNT_AFF1024x1024) >> 14;
                u8 rowStride;
                bgStride = ((u32)((1024 * 1024) << affine)) >> 16;
                oamSub = (const OamDataShort *)gSpriteTableBase->oamData[s->animId];
                oamSub = &oamSub[dims->oamIndex & 0x3FFF];

                for (subframe = 0; subframe < dims->numSubframes; subframe++) {
                    u8 *rowPtr;
                    u32 tileId;
                    u16 shrunkTileId;
                    u8 yt;

                    DmaCopy16(3, oamSub, &oam, sizeof(OamDataShort));
                    rowStride = bgStride;
                    oamSub++;

                    shapeAndSize = ((oam.all.attr0 & 0xC000) >> 12) | ((oam.all.attr1 & 0xC000) >> 14);
                    tilesX = kSpriteOamShapeDims[shapeAndSize][0] >> 3;
                    yt = kSpriteOamShapeDims[shapeAndSize][1] >> 3;

                    yPos = s->y - dims->offsetY;
                    xPos = (s->x - dims->offsetX) & ~0xF;
                    rowPtr = bgBase + (((yPos + (oam.all.attr0 & 0xFF)) >> 3) * bgStride);
                    tileId = ((uintptr_t)s->tiles - (uintptr_t)bgVram) >> tileShift;
                    shrunkTileId = (tileId + (oam.all.attr2 & 0x3FF)) & 0xFF;

                    while (yt-- > 0) {
                        u8 *dst = rowPtr + ((xPos + (oam.all.attr1 & 0x1FF)) >> 3);
                        u8 rowTiles = tilesX;

                        while (rowTiles-- > 0) {
                            if (!((uintptr_t)dst & 1)) {
                                halfwordBuf = shrunkTileId;
                            } else {
                                halfwordBuf |= (shrunkTileId << 8);
                                *(u16 *)dst = halfwordBuf;
                            }
                            shrunkTileId++;
                            dst++;
                        }

                        if ((uintptr_t)dst & 1) {
                            *(u16 *)dst = (*(u16 *)dst & 0xFF00) | halfwordBuf;
                        }

                        rowPtr += (s8)rowStride;
                    }
                }
            } else {
                bgStride = 32;
                if ((u8)((gBgControlRegs[bgId] >> 14) - 2) <= 1) {
                    bgStride = 64;
                }

                oamSub = (const OamDataShort *)gSpriteTableBase->oamData[s->animId];
                oamSub = &oamSub[dims->oamIndex & 0x3FFF];

                for (subframe = 0; subframe < dims->numSubframes; subframe++) {
                    u8 *rowPtr;
                    u16 tileEntry;
                    u8 yt;

                    DmaCopy16(3, oamSub, &oam, sizeof(OamDataShort));
                    oamSub++;

                    shapeAndSize = ((oam.all.attr0 & 0xC000) >> 12) | ((oam.all.attr1 & 0xC000) >> 14);
                    tilesX = kSpriteOamShapeDims[shapeAndSize][0] >> 3;
                    yt = kSpriteOamShapeDims[shapeAndSize][1] >> 3;
                    oamX = oam.all.attr1 & 0x1FF;
                    oamY = oam.all.attr0 & 0xFF;
                    oam.all.attr2 += s->paletteSlot << 12;

                    if (((s->frameFlags >> FRAME_BIT_POS_Y_FLIP) & 1) != (dims->oamIndex >> 15)) {
                        oam.all.attr1 ^= 0x2000;
                        yPos = ((dims->oamIndex & 0x4000) ? (s->y + dims->offsetY) : (s->y + (dims->height - dims->offsetY)));
                        yPos -= 8;
                        oamY = (u16)(-((s32)oamY << 16) >> 16);
                    } else {
                        yPos = s->y - dims->offsetY;
                    }

                    if (((s->frameFlags >> FRAME_BIT_POS_X_FLIP) ^ (dims->oamIndex >> 14)) & 1) {
                        oam.all.attr1 ^= 0x1000;
                        xPos = ((dims->oamIndex & 0x4000) ? (s->x + dims->offsetX) : (s->x + (dims->width - dims->offsetX)));
                        xPos -= 8;
                        oamX = (u16)(-((s32)oamX << 16) >> 16);
                    } else {
                        xPos = s->x - dims->offsetX;
                    }

                    xPos &= ~0xF;
                    yPos &= ~0x7;

                    if (oam.all.attr1 & 0x1000) {
                        xStep = -2;
                    } else {
                        xStep = 2;
                    }

                    if (oam.all.attr1 & 0x2000) {
                        yStep = -(bgStride * 2);
                    } else {
                        yStep = bgStride * 2;
                    }

                    rowPtr = bgBase + (((yPos + (s16)oamY) >> 2) * bgStride);
                    tileEntry = (((uintptr_t)s->tiles - (uintptr_t)bgVram) >> tileShift)
                              + (oam.all.attr2 & 0xF3FF)
                              + ((oam.all.attr1 & 0x3000) >> 2);

                    while (yt-- > 0) {
                        u8 *dst = rowPtr + ((xPos + (s16)oamX) >> 2);
                        u8 rowTiles = tilesX;

                        while (rowTiles-- > 0) {
                            *(u16 *)dst = tileEntry++;
                            dst += xStep;
                        }

                        rowPtr += yStep;
                    }
                }
            }
        }

        gBgSpriteListCount = 0;
    }

    return TRUE;
}
#endif

void BgLayer_ComputeAffineReg(u16 rotation, s16 qScaleX, s16 qScaleY, s16 pivotX, s16 pivotY, s16 screenX, s16 screenY, BgAffineParams *affine)
{
    affine->dxPerCol = (COS_AS_Q8(rotation) * (s16)Div(0x10000, qScaleX)) >> 8;
    affine->dxPerRow = (SIN_AS_Q8(rotation) * (s16)Div(0x10000, qScaleX)) >> 8;
    affine->dyPerCol = ((-SIN(rotation) >> 6) * (s16)Div(0x10000, qScaleY)) >> 8;
    affine->pd = (COS_AS_Q8(rotation) * (s16)Div(0x10000, qScaleY)) >> 8;

    screenX *= -1;
    screenY *= -1;
    {
        // reference point X
        s32 termX = (s16)affine->dxPerCol * screenX;
        s32 termY = (s16)affine->dxPerRow * screenY;

        affine->x = (termX + termY) + pivotX * 256;
    }
    {
        // reference point Y
        s32 termX = (s16)affine->dyPerCol * screenX;
        s32 termY = (s16)affine->pd * screenY;

        affine->y = (termX + termY) + pivotY * 256;
    }
}

// Not in SA2
void BgLayer_TransformSprite(SpriteInstance *s, SpriteAffineParams *transform, BgAffineParams *affine)
{
    const SpriteFrameInfo *dimensions;
    u32 frameNum = s->frameIdx;

    if ((frameNum >> 28) == 0) {
        dimensions = &gSpriteTableBase->dimensions[s->animId][frameNum];
    } else {
        dimensions = (const SpriteFrameInfo *)(((u8 *)gSpriteTableBase->dimensions[s->animId]) + frameNum * 16);
    }

    s->x = dimensions->offsetX;
    s->y = dimensions->offsetY;

    affine->dxPerCol = (COS_AS_Q8(transform->rotation) * (s16)Div(0x10000, transform->qScaleX)) >> 8;
    affine->dxPerRow = (SIN_AS_Q8(transform->rotation) * (s16)Div(0x10000, transform->qScaleX)) >> 8;
    affine->dyPerCol = ((-SIN(transform->rotation) >> 6) * (s16)Div(0x10000, transform->qScaleY)) >> 8;
    affine->pd = (COS_AS_Q8(transform->rotation) * (s16)Div(0x10000, transform->qScaleY)) >> 8;

    affine->x = ((s16)affine->dxPerCol * -transform->x + (s16)affine->dxPerRow * -transform->y) + (s->x << 8);
    affine->y = ((s16)affine->dyPerCol * -transform->x + (s16)affine->pd * -transform->y) + (s->y << 8);
}

u32 BgLayer_FillQueuedRects(void)
{
    u8 bgIndex = 0;

    for (; bgIndex < 4; bgIndex++) {
        u16 bgCnt;
        u8 *vramBase;
        u8 tileY;
        s32 leftTileX;
        u8 *vram;

        if ((gBgFillRects[bgIndex][1] == gBgFillRects[bgIndex][3])
            && (gBgFillRects[bgIndex][0] == gBgFillRects[bgIndex][2]))
            continue;

        bgCnt = gBgControlRegs[bgIndex];
        vram = (u8 *)VRAM;
        vramBase = vram + ((bgCnt & BGCNT_SCREENBASE_MASK) << 3);
        tileY = gBgFillRects[bgIndex][1];
        leftTileX = gBgFillRects[bgIndex][0];

        if ((bgIndex > 1) && (gDisplayControl & (DISPCNT_MODE_2 | DISPCNT_MODE_1 | DISPCNT_MODE_0))) {
            u16 bgSize;
            vramBase += leftTileX;
#ifndef NON_MATCHING // TODO: Fake-match
            {
                register u32 s asm("r2") = bgCnt >> 14;
                bgSize = (0x10 << s);
            }
#else
            bgSize = (0x10 << (bgCnt >> 14));
#endif

            if (gBgFillRects[bgIndex][3] == 0xFF) {
                u16 v = gBgFillTiles[bgIndex];
                u8 *dest;
                v |= v << 8;
                dest = vramBase + tileY * bgSize;
                DmaFill16(3, v, dest, (gBgFillRects[bgIndex][3] - tileY) * bgSize);
            } else {
                for (; tileY <= gBgFillRects[bgIndex][3]; tileY++) {
                    u16 v = gBgFillTiles[bgIndex];
                    u8 *dest;
                    v |= v << 8;
                    dest = vramBase + tileY * bgSize;
                    DmaFill16(3, v, dest, (gBgFillRects[bgIndex][2] - leftTileX + 1) >> 1);
                }
            }
        } else {
            s32 tileSize;
            vramBase += leftTileX * 2;
            tileSize = 32;

#ifndef NON_MATCHING // TODO: Fake-match
            {
                register u32 r asm("r0") = gBgControlRegs[bgIndex];
                register u32 s asm("r2") = r >> 14;
                register u32 d asm("r0") = (u8)(s - 2);
                if (d <= 1)
                    tileSize = 64;
            }

            asm(""
                ::"r"(tileSize),
                "r"(tileSize), "r"(tileSize), "r"(tileSize), "r"(tileSize), "r"(tileSize), "r"(tileSize), "r"(tileSize));
#else
            if ((u8)((gBgControlRegs[bgIndex] >> 14) - 2) <= 1)
                tileSize = 64;
#endif

            if (gBgFillRects[bgIndex][2] == 0xFF) {
                u16 v = gBgFillTiles[bgIndex];
                s32 stride = tileSize * 2;
                u8 *dest = vramBase + stride * tileY;
                DmaFill16(3, v, dest, ((gBgFillRects[bgIndex][3] - tileY) * tileSize) << 1);
            } else {
                for (; tileY <= gBgFillRects[bgIndex][3]; tileY++) {
                    u16 v = gBgFillTiles[bgIndex];
#ifndef NON_MATCHING // TODO: Fake-match
                    u8 *dest = vramBase + tileY * (tileSize << 1);
#else
                    u8 *dest = vramBase + tileY * (tileSize * 2);
#endif
                    DmaFill16(3, v, dest, (gBgFillRects[bgIndex][2] - leftTileX + 1) * 2);
                }
            }
        }

        DmaFill32(3, 0, &gBgFillRects[bgIndex], ARRAY_COUNT(gBgFillRects[bgIndex]));
    }

    return 1;
}

// Copies the font to VRAM and displays the input text by using it as tileset.
s32 BgText_DrawString(void *dest, const void *font, u16 x, u16 y, u8 bg, const char *text, u8 palette)
{
    u8 i = 0;

    u16 *vramTiles = (void *)BG_CHAR_ADDR_FROM_BGCNT(bg);

    u16 layoutBase = (gBgControlRegs[bg] & BGCNT_SCREENBASE_MASK) << 3;
    u16 *vramLayout = ({ (u16 *)(VRAM + (layoutBase)); }) + y * 32 + x;

    for (; text[i] != 0; i++) {
        u16 *copyDest = dest + (i * TILE_SIZE_4BPP);
        u16 tile;
        u16 *addr;
        CpuFastCopy(font + (text[i] * TILE_SIZE_4BPP), copyDest, TILE_SIZE_4BPP);

        tile = (copyDest - vramTiles) / 16u;
#ifndef NON_MATCHING
        vramLayout++;
        vramLayout--;
#endif

        addr = &vramLayout[i];

        *addr = (palette << 12) | tile;
    }

    return i * TILE_SIZE_4BPP;
}

// (-3)
AnimStepResult BgAnimCmd_LoopBack(void *cursor, SpriteInstance *s)
{
    AnimOpRewind *cmd = cursor;
    s->scriptPos -= cmd->offset;

    return 1;
}

// (-4)
static AnimStepResult BgAnimCmd_Finish(void *cursor, SpriteInstance *s)
{
    FRAME_BIT_RAISE(s, ANIM_OVER);

    return 0;
}

// (-5)
static AnimStepResult BgAnimCmd_TriggerSound(void *cursor, SpriteInstance *s)
{
    AnimOpPlaySound *cmd = cursor;
    s->scriptPos += ANIM_OP_WORD_COUNT(*cmd);

    m4aSongNumStart(cmd->songNumber);

    return 1;
}

// (-7)
static AnimStepResult BgAnimCmd_OffsetSprite(void *cursor, SpriteInstance *s)
{
    AnimOpShiftSprite *cmd = cursor;
    s->scriptPos += ANIM_OP_WORD_COUNT(*cmd);

    s->x += cmd->x;
    s->y += cmd->y;

    return 1;
}

// (-8)
static AnimStepResult BgAnimCmd_SkipOp8(void *cursor, SpriteInstance *s)
{
    AnimOpNoopTwoOperands *cmd = cursor;
    s->scriptPos += ANIM_OP_WORD_COUNT(*cmd);

    return 1;
}

static AnimStepResult BgAnimCmd_SwitchAnim(void *cursor, SpriteInstance *s)
{
    AnimOpSwitchAnim *cmd = cursor;
    s->scriptPos += ANIM_OP_WORD_COUNT(*cmd);

    s->animId = cmd->animId;
    s->lastVariantId = 0xFF;
    s->variant = cmd->variant;

    return -1;
}

static AnimStepResult BgAnimCmd_SkipOp10(void *cursor, SpriteInstance *s)
{
    AnimOpNoopThreeOperands *cmd = cursor;
    s->scriptPos += ANIM_OP_WORD_COUNT(*cmd);

#ifdef APPLY_ORIGINAL_BUGFIXES
    return 1; // I think this should be the correct behavior?
#else
    return (s32)cursor;
#endif
}

// This is not a NOP-instruction in the regular version
static AnimStepResult BgAnimCmd_IgnorePriority(void *cursor, SpriteInstance *s)
{
    AnimOpSetLayerPriority *cmd = cursor;
    s->scriptPos += ANIM_OP_WORD_COUNT(*cmd);
    return 1;
}

// This is not a NOP-instruction in the regular version
static AnimStepResult BgAnimCmd_IgnoreOamOrder(void *cursor, SpriteInstance *s)
{
    AnimOpSetDrawOrder *cmd = cursor;
    s->scriptPos += ANIM_OP_WORD_COUNT(*cmd);
    return 1;
}

#if (GAME_TITLE_ACTIVE >= GAME_TITLE_SA3)
void BgLayer_CopyMetatileRegion(BgLayerState *bg, u16 srcTileX, u16 srcTileY, u8 bytesPerTileIndex, u16 vramRowBytes, u16 srcRowTiles)
{
    s32 colsDone = 0;

    while (colsDone < bg->viewTilesX) {
        s32 absTileX = srcTileX + colsDone;
        s32 metatileX = Div(absTileX, bg->srcMapTilesX);
        s32 tileXInMetatile = absTileX - metatileX * bg->srcMapTilesX;
        s32 remY = bg->viewTilesY;
        s32 remX = bg->viewTilesX - colsDone;
        s32 spanX = bg->srcMapTilesX - tileXInMetatile;
        s32 dmaBytes;
        s32 rowsDone;
        s32 nextColsDone;

        if (spanX > remX) {
            spanX = remX;
        }
        dmaBytes = spanX * bytesPerTileIndex;
        rowsDone = 0;
        nextColsDone = colsDone + spanX;

        if (rowsDone < remY) {
            do {
                s32 absTileY = srcTileY + rowsDone;
                s32 metatileY = Div(absTileY, bg->srcMapTilesY);
                s32 tileYInMetatile = absTileY - metatileY * bg->srcMapTilesY;
                s32 spanY = bg->srcMapTilesY - tileYInMetatile;
                u16 metatile = *(const u16 *)((const u8 *)bg->metatileGrid + metatileY * (bg->gridWidth << 1) + (metatileX << 1));
                s32 tileIndex = (metatile * bg->srcMapTilesX * bg->srcMapTilesY) + (tileYInMetatile * bg->srcMapTilesX + tileXInMetatile);
                u8 *src = (u8 *)bg->mapSrc + (tileIndex * bytesPerTileIndex);
                u8 *dst = (u8 *)bg->vramMap + bg->destTileY + (rowsDone * vramRowBytes) + bg->destTileX + (colsDone * bytesPerTileIndex);

                rowsDone += spanY;
                if (spanY > remY) {
                    spanY = remY;
                }
                remY -= spanY;

                if (spanY-- != 0) {
#ifndef NON_MATCHING
                    vu32 *dmaRegs = (vu32 *)&REG_DMA3SAD;
                    u32 cnt = (dmaBytes / 2) | 0x80000000;
                    s32 srcStep = srcRowTiles * bytesPerTileIndex;

                    do {
                        dmaRegs[0] = (vu32)src;
                        dmaRegs[1] = (vu32)dst;
                        dmaRegs[2] = cnt;
                        dmaRegs[2];
                        dst += vramRowBytes;
                        src += srcStep;
                    } while (spanY-- != 0);
#else
                    s32 srcStep = srcRowTiles * bytesPerTileIndex;
                    do {
                        DmaCopy16(3, src, dst, dmaBytes);
                        dst += vramRowBytes;
                        src += srcStep;
                    } while (spanY-- != 0);
#endif
                }
            } while (rowsDone < bg->viewTilesY);
        }
        colsDone = nextColsDone;
    }
}
#endif
