#include "global.h"
#include "core.h"
#include "flags.h"
#include "game/sa3/stage/stage.h"

typedef struct BgPaletteAnimState {
    u8 pad00;
    u8 animSet;
    u8 frameIndices[0x10];
    u8 pad12[0x2];
    u32 frameStartTimes[16];
} BgPaletteAnimState; /* 0x54 */

typedef struct BgPaletteAnimDef {
    u16 paletteOffset;
    u16 numColors;
    u16 numFrames;
    u16 *frameData;
} BgPaletteAnimDef;

extern u16 kBgPaletteAnimDefCounts[];
extern BgPaletteAnimDef *kBgPaletteAnimSets[];

void BgPaletteAnim_TaskUpdate();
void BgPaletteAnim_OnDestroy(TaskNode *);
extern void PaletteFilter_UploadBgThroughMap(const u16 *pal, u8 paletteOffset, u16 palSize);

// (98%+ reg-swap) https://decomp.me/scratch/Wfgwn
void BgPaletteAnim_TaskUpdate(void)
{
    u32 animSet;
    s32 numFrames;
    s32 frameDuration;
    u32 paletteOffset;
    u32 numColors;
    u16 frameOffset;
    u8 newFrame;
    u8 slot;
    BgPaletteAnimDef *animDefs;

    BgPaletteAnimState *mgr = TASK_PAYLOAD(gRunningTask);
    animSet = mgr->animSet;

    for (slot = 0; slot < kBgPaletteAnimDefCounts[animSet]; slot++) {
#ifndef NON_MATCHING
        // TODO: Fake-match
        register u32 curFrame asm("r6");
#else
        u32 curFrame;
#endif
        animDefs = kBgPaletteAnimSets[animSet];
        paletteOffset = kBgPaletteAnimSets[animSet][slot].paletteOffset;
        numColors = animDefs[slot].numColors;
        numFrames = animDefs[slot].numFrames;
        curFrame = mgr->frameIndices[slot];
        frameOffset = curFrame * (numColors + 1);
        frameDuration = animDefs[slot].frameData[frameOffset];
        if ((u32)(gStageData.timer - mgr->frameStartTimes[slot]) > (frameDuration + 1)) {
            s32 next;
            gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
            frameOffset += 1 + animDefs[slot].numColors;
            next = (s32)curFrame + 1;
#ifndef NON_MATCHING
            // TODO: Fake-match
            asm("" : : "r"(curFrame));
#endif
            if (next >= numFrames) {
                frameOffset = 0;
            }
            if (FLAGS_PALETTE_FILTER_BG & gCoreFlags) {
                PaletteFilter_UploadBgThroughMap(&animDefs[slot].frameData[frameOffset + 1], (u8)paletteOffset, numColors);
            } else {
                DmaSet(3, &animDefs[slot].frameData[frameOffset + 1], &gBgPaletteShadow[paletteOffset], 0x80000000 | numColors);
                gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
            }
            mgr->frameStartTimes[slot] = gStageData.timer;

            newFrame = next;
            if (newFrame >= (u32)numFrames) {
                newFrame = 0;
            }
            mgr->frameIndices[slot] = newFrame;
        }
    }
}

// This task gets created when entering any stage (except for Sonic Factory & Chao Garden)
void BgPaletteAnim_Create(u8 animSet)
{
    BgPaletteAnimState *mgr;
    StageSession *stageData = &gStageData;

    mgr = TASK_PAYLOAD(Tasks_Spawn(BgPaletteAnim_TaskUpdate, sizeof(BgPaletteAnimState), 0x2100U, 0U, BgPaletteAnim_OnDestroy));
    mgr->animSet = animSet;
    CpuFill16(stageData->timer, &mgr->frameStartTimes[0], sizeof(mgr->frameStartTimes));
    CpuFill16(0, &mgr->frameIndices[0], sizeof(mgr->frameIndices));
}

void BgPaletteAnim_OnDestroy(TaskNode *t) { }
