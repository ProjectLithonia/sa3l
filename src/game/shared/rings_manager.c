#include "global.h"
#include "core.h"
#include "malloc_ewram.h"
#include "rect.h"
#include "trig.h"
#include "sprite.h"
#include "lib/m4a/m4a.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/sa3/stage/stage.h"
#include "game/assets/compressed/entities.h"
#include "game/shared/rings_manager.h"
#include "constants/animations.h"
#include "constants/move_states.h"
#include "constants/zones.h"

void Rings_OnDestroy(TaskNode *);
void Rings_TaskExtraZoneScan();
void Rings_TaskStageScan();
void Rings_SpawnAttractedRing(s16 worldX, s16 worldY, PlayerActor *p);
void Rings_TaskAttractedRing();
void Rings_TaskCollectEffect();
extern const u8 *const kRingsLayoutByLevel[];
extern struct MP2KSongHeader kSong117;

typedef struct RingsLayoutState {
    /* 0x00 */ SpriteInstance s;
    /* 0x28 */ void *layoutData;
} RingsLayoutState;

typedef struct RingsCollectEffect {
    /* 0x00 */ SpriteInstance s;
    /* 0x28 */ u8 reserved28;
    /* 0x29 */ u8 reserved29;
} RingsCollectEffect;

typedef struct RingsAttractedRing {
    /* 0x00 */ SpriteInstance s;
    /* 0x28 */ PlayerActor *p;
    /* 0x2C */ s16 pullDistance;
} RingsAttractedRing;

#define RING_REGION_OFFSET(p, hrc, rx, ry) (*((u32 *)((((u8 *)(p)) + (((hrc) * (ry)) * (sizeof(u32)))) + ((rx) * (sizeof(u32))))))
#define RING_DATA_BASE(data)                 (void *)((u8 *)(data) - (sizeof(u32) * 2))

#define POS_TO_REGION(pos) ((pos) >> 8)

#define REGION_SPAN_MIN(posX, bound, offset)                                                                                                  \
    ({                                                                                                                                     \
        s32 a = (posX);                                                                                                                    \
        s32 b = (bound);                                                                                                                   \
        POS_TO_REGION(a + b + offset);                                                                                                         \
    })

// Swapped for the region upper calc??
#define REGION_SPAN_MAX(posX, bound, offset)                                                                                                  \
    ({                                                                                                                                     \
        s32 a = (posX);                                                                                                                    \
        s32 b = (bound);                                                                                                                   \
        POS_TO_REGION(b + a + offset);                                                                                                         \
    })

#ifndef COLLECT_RINGS_ROM
const u8 *const kRingsLayoutByLevel[LEVEL_ID_COUNT] = {
    NULL,
    kSonicFactoryRings,
    kZone1ZoneMapRings,
    kZone1Act1Rings,
    kZone1Act2Rings,
    kZone1Act3Rings,
    NULL,
    kZone1BossRings,
    kZone1BonusCapsuleRings,
    kZone1BonusEnemiesRings,
    NULL,
    kChaoPlaygroundRings,
    kZone2ZoneMapRings,
    kZone2Act1Rings,
    kZone2Act2Rings,
    kZone2Act3Rings,
    NULL,
    kZone2BossRings,
    kZone1BonusCapsuleRings,
    kZone2BonusEnemiesRings,
    NULL,
    NULL,
    kZone3ZoneMapRings,
    kZone3Act1Rings,
    kZone3Act2Rings,
    kZone3Act3Rings,
    NULL,
    kZone3BossRings,
    kZone1BonusCapsuleRings,
    kZone3BonusEnemiesRings,
    NULL,
    NULL,
    kZone4ZoneMapRings,
    kZone4Act1Rings,
    kZone4Act2Rings,
    kZone4Act3Rings,
    NULL,
    kZone4BossRings,
    kZone1BonusCapsuleRings,
    kZone4BonusEnemiesRings,
    NULL,
    NULL,
    kZone5ZoneMapRings,
    kZone5Act1Rings,
    kZone5Act2Rings,
    kZone5Act3Rings,
    NULL,
    kZone5BossRings,
    kZone1BonusCapsuleRings,
    kZone5BonusEnemiesRings,
    NULL,
    NULL,
    kZone6ZoneMapRings,
    kZone6Act1Rings,
    kZone6Act2Rings,
    kZone6Act3Rings,
    NULL,
    kZone6BossRings,
    kZone1BonusCapsuleRings,
    kZone6BonusEnemiesRings,
    NULL,
    NULL,
    kZone7ZoneMapRings,
    kZone7Act1Rings,
    kZone7Act2Rings,
    kZone7Act3Rings,
    NULL,
    kZone7BossRings,
    kZone1BonusCapsuleRings,
    kZone7BonusEnemiesRings,
    NULL,
    kAltarEmeraldRings,
    kNonaggressionRings,
};
#endif

void Rings_StartLayoutTask(void)
{
    TaskNode *t;
    s32 unusedIntA;
    s32 unusedIntB;
    u16 unusedHalfword;
    u32 **unusedTablePtr;
    u32 **ringsArray;
    u32 **ringsCompressed;
    void (*unusedFuncPtr)();
    RingsLayoutState *mgr;
    s16 mapIndex = gStageData.mapId;
    void *ringLayout;
    SpriteInstance *s;

    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        if (mapIndex != 72) {
            t = Tasks_Spawn(Rings_TaskStageScan, sizeof(RingsLayoutState), 0x2800U, 0U, Rings_OnDestroy);
        } else {
            t = Tasks_Spawn(Rings_TaskExtraZoneScan, sizeof(RingsLayoutState), 0x2800U, 0U, Rings_OnDestroy);
        }

        // NOTE: First 4 byte of RL-compressed data contains uncompressed size.
        ringsArray = (u32 **)kRingsLayoutByLevel;
        ringsCompressed = &ringsArray[mapIndex];
        ringLayout = EwramHeap_Acquire(**ringsCompressed >> 8);
        RLUnCompWram(*ringsCompressed, ringLayout);
    }
    mgr = TASK_PAYLOAD(t);
    mgr->layoutData = ringLayout;
    s = &mgr->s;
    if (PLAY_MODE_IS_SOLO_OR_COOP(ACTIVE_PLAY_MODE)) {
        s->tiles = OBJ_VRAM0 + 0x4180;
    } else if (ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) {
        s->tiles = OBJ_VRAM0 + 0x41A0;
    }

    s->frameFlags = 0x41200;
    s->animId = ANIMATION_RING;
    s->x = DISPLAY_CENTER_X;
    s->y = DISPLAY_CENTER_Y;
    s->oamOrderBits = 0x280;
    s->qFrameTimer = 0;
    s->lastAnimId = 0xFFFF;
    s->variant = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
}

void Rings_PlayPickupSound(void)
{
    if ((ACTIVE_PLAY_MODE != GAME_MODE_CREDITS_DEMO)
        && (((gStageData.stageState != STAGE_STATE_CUTSCENE) && (gStageData.stageState != STAGE_STATE_FROZEN) && (gStageData.stageState != STAGE_STATE_FINISHED) && (gStageData.stageState != STAGE_STATE_RESULTS))
            || (gStageData.zone != 7))) {
        if (gStageData.ringCount & 1) {
            MPlayStart(&gMPlayInfo_SE2, &kSong117);
            m4aMPlayImmInit(&gMPlayInfo_SE2);
            m4aMPlayVolumeControl(&gMPlayInfo_SE2, 0xFFFFU, 128);
            m4aMPlayPanpotControl(&gMPlayInfo_SE2, 0xFFFFU, -64);
        } else {
            MPlayStart(&gMPlayInfo_SE1, &kSong117);
            m4aMPlayImmInit(&gMPlayInfo_SE1);
            m4aMPlayVolumeControl(&gMPlayInfo_SE1, 0xFFFFU, 128);
            m4aMPlayPanpotControl(&gMPlayInfo_SE1, 0xFFFFU, +64);
        }
    }
}

void Rings_SpawnCollectFx(s32 inWorldX, s32 inWorldY)
{
    // NOTE: Needs to be like this for matching, because:
    //       In enemy/bu_bu.c, Rings_SpawnCollectFx() gets called,
    //       without casting down to s16 on the call-site.
    //
    //       But EVERYTHING points at Rings_SpawnCollectFx taking two s16 values,
    //       so something must have gone wrong at the linking stage originally.
    //       To remedy this, we cast input values of Rings_SpawnCollectFx() down everywhere in this module.
    // TODO: ^^^ Find a better solution for this, if possible! ^^^
    s16 worldX = inWorldX;
    s16 worldY = inWorldY;

    RingsCollectEffect *effect;
    SpriteInstance *s;
    s32 unusedWord;
    u16 unusedHalfword;

    if (gStageData.ringCollectFxCount < 8) {
        effect = TASK_PAYLOAD(Tasks_Spawn(Rings_TaskCollectEffect, sizeof(RingsCollectEffect), 0x2810U, 0U, NULL));
        effect->reserved29 = 0;
        effect->reserved28 = (s8)(1 & gStageData.ringCount);
        s = &effect->s;
        if (PLAY_MODE_IS_SOLO_OR_COOP(ACTIVE_PLAY_MODE)) {
            s->tiles = OBJ_VRAM0 + 0x4380;
        } else if (ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) {
            s->tiles = OBJ_VRAM0 + 0x43A0;
        }
        s->frameFlags = 0x41200;
        s->animId = ANIMATION_RING_COLLECT_EFFECT;
        // NOTE: Initializing sprite pos to world pos
        s->x = worldX;
        s->y = worldY;
        s->oamOrderBits = 0x280;
        s->qFrameTimer = 0;
        s->lastAnimId = 0xFFFF;
        s->variant = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        gStageData.ringCollectFxCount++;
        Rings_PlayPickupSound();
    }
}

// Like Rings_SpawnCollectFx(), just no sound effect.
void Rings_SpawnCollectFxSilent(s16 worldX, s16 worldY)
{
    RingsCollectEffect *effect;
    SpriteInstance *s;
    s32 unusedWord;
    u16 unusedHalfword;

    if (gStageData.ringCollectFxCount < 8) {
        effect = TASK_PAYLOAD(Tasks_Spawn(Rings_TaskCollectEffect, sizeof(RingsCollectEffect), 0x2810U, 0U, NULL));
        effect->reserved29 = 0;
        effect->reserved28 = (s8)(1 & gStageData.ringCount);
        s = &effect->s;
        if (PLAY_MODE_IS_SOLO_OR_COOP(ACTIVE_PLAY_MODE)) {
            s->tiles = OBJ_VRAM0 + 0x4380;
        } else if (ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) {
            s->tiles = OBJ_VRAM0 + 0x43A0;
        }
        s->frameFlags = 0x41200;
        s->animId = ANIMATION_RING_COLLECT_EFFECT;
        // NOTE: Initializing sprite pos to world pos
        s->x = worldX;
        s->y = worldY;
        s->oamOrderBits = 0x280;
        s->qFrameTimer = 0;
        s->lastAnimId = 0xFFFF;
        s->variant = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        gStageData.ringCollectFxCount++;
    }
}

void Rings_TaskStageScan(void)
{
    s8 rect[4];
    SpriteInstance *s;
    u32 *rings;
    const SpriteFrameInfo *dimensions;
    s32 rx, ry;
    RingsLayoutState *mgr;
    u16 h_regionCount, v_regionCount;
    u8 drawCount; // sp18
    u16 regionX, regionY;
    u8 i;
    PlayerActor *p;
    RingPlacement *meRing;

    mgr = TASK_PAYLOAD(gRunningTask);
    s = &mgr->s;
    rings = mgr->layoutData;
    drawCount = 0;
#ifndef NON_MATCHING
    // TODO: Fake-match — shift agbcc GCSE expr_hash_table_size (473 -> 479) so spill slots 0x34..0x44 match
    rx = 0;
    rx = 1;
    rx = 2;
    rx = 3;
    rx = 4;
    rx = 5;
    rx = 6;
    rx = 7;
    rx = 8;
    rx = 9;
    rx = 10;
    rx = 11;
#endif
    SpriteAnim_Step(s);
    if ((s->frameIdx >> 28) == 0) {
        // Default behavior from SA1 / SA2
        dimensions = &gSpriteTableBase->dimensions[s->animId][s->frameIdx];
    } else {
        // Extended SpriteFrameInfoRef lookup when frameNum top nibble is non-zero
        dimensions = (const SpriteFrameInfo *)&((const SpriteFrameInfoRef *)gSpriteTableBase->dimensions[s->animId])[s->frameIdx];
    }
    rings++;

    h_regionCount = (u16)*rings++;
    v_regionCount = (u16)*rings++;

    if ((PLAY_MODE_IS_SOLO(ACTIVE_PLAY_MODE) || (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP))) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_A(i);

            if (!(p->moveState & MOVE_FLAG_DEAD) && (p->identityBits.animState != PAS_HURT) && (p->ringCollectBlocked == 0)) {
                if ((p->identityBits.inputSource != 2) || !(gPlayers[p->identityBits.partnerIndex].moveState & MOVE_FLAG_DEAD)) {
                    rect[0] = -p->spriteOffsetX;
                    rect[1] = -p->spriteOffsetY;
                    rect[2] = +p->spriteOffsetX;
                    rect[3] = +p->spriteOffsetY;
                    // Handle collisions (SA3 uses +1/+2 tile margins in REGION_SPAN_MAX)
                    for (regionY = REGION_SPAN_MIN(I(p->qWorldY), rect[1], 0);
                         regionY <= REGION_SPAN_MAX(I(p->qWorldY), rect[3], +(1 * TILE_WIDTH)) && regionY < v_regionCount; regionY++) {

                        for (regionX = REGION_SPAN_MIN(I(p->qWorldX), rect[0], -TILE_WIDTH);
                             regionX <= REGION_SPAN_MAX(I(p->qWorldX), rect[2], (2 * TILE_WIDTH)) && regionX < h_regionCount; regionX++) {

                            u32 offset = RING_REGION_OFFSET(rings, h_regionCount, regionX, regionY);
                            if (offset) {
                                meRing = RING_DATA_BASE(rings) + offset;

                                while (meRing->x != (u8)PLACEMENT_MARK_LIST_END) {
                                    if (meRing->x == (u8)PLACEMENT_MARK_SPAWNED) {
                                        meRing++;
                                        continue;
                                    }

                                    rx = WORLD_FROM_REGION_TILE(meRing->x, regionX);
                                    ry = WORLD_FROM_REGION_TILE(meRing->y, regionY);

                                    if (RING_HITS_RECT(I(p->qWorldX), I(p->qWorldY), rx, ry, (HitRect8 *)rect)) {
                                        if ((i == 0) || (p->identityBits.inputSource == 2)) {
                                            StageStats_AddRings(1);
                                        }
                                        Rings_SpawnCollectFx((s16)rx, (s16)ry);

                                        meRing->x = (u8)PLACEMENT_MARK_SPAWNED;
                                    }

                                    meRing++;
                                }
                            }
                        }
                    }

                    // if(p->unk13C & 0x20)
                    regionY = POS_TO_REGION(gCameraState.y);
                    if (p->shieldFlags & 0x20) {
                        for (; WORLD_FROM_REGION_TILE(0, regionY) < gCameraState.y + DISPLAY_HEIGHT && regionY < v_regionCount; regionY++) {
#if (!defined(NON_MATCHING) && (GAME_TITLE_ACTIVE <= GAME_TITLE_SA2))
                            while (0)
                                ;
#endif
                            for (regionX = POS_TO_REGION(gCameraState.x); WORLD_FROM_REGION_TILE(0, regionX) < gCameraState.x + DISPLAY_WIDTH; regionX++) {
                                u32 offset = RING_REGION_OFFSET(rings, h_regionCount, regionX, regionY);

                                if (regionX >= h_regionCount) {
                                    break;
                                }

                                if (offset != 0) {
                                    meRing = RING_DATA_BASE(rings) + offset;
                                    while (meRing->x != (u8)PLACEMENT_MARK_LIST_END) {
                                        if (meRing->x == (u8)PLACEMENT_MARK_SPAWNED) {
                                            meRing++;
                                            continue;
                                        }

                                        rx = WORLD_FROM_REGION_TILE(meRing->x, regionX);
                                        ry = WORLD_FROM_REGION_TILE(meRing->y, regionY);

                                        if (rx - gCameraState.x < -TILE_WIDTH || (rx - gCameraState.x) + TILE_WIDTH > DISPLAY_WIDTH + 2 * TILE_WIDTH
                                            || ry - gCameraState.y < 0 || (ry - gCameraState.y) - 2 * TILE_WIDTH > DISPLAY_HEIGHT) {
                                            meRing++;
                                        } else if ((((rx - 64) <= I(p->qWorldX)) && (rx + 64) >= I(p->qWorldX))
                                                   && (((ry - 72) <= I(p->qWorldY)) && ((ry + 56) >= I(p->qWorldY)))) {
                                            Rings_SpawnAttractedRing(rx, ry, p);
                                            meRing->x = (u8)PLACEMENT_MARK_SPAWNED;
                                            meRing++;
                                        } else {
                                            meRing++;

                                            if ((drawCount == 0) || s->oamFirstSlot == 0xFF) {
                                                s->oamFirstSlot = 0xFF;
                                                s->x = rx - gCameraState.x;
                                                s->y = ry - gCameraState.y;
                                                SpriteDraw_Emit(s);
                                            } else {
                                                OamData *oamDat = &gOamNodePool[s->oamFirstSlot];
                                                OamData *oamAllocated = SpriteOam_Claim(SPRITE_READ_OAM_ORDER(s));

                                                if (iwram_end == oamAllocated)
                                                    return;

                                                DmaCopy16(3, oamDat, oamAllocated, sizeof(OamDataShort));

#if !EXTENDED_OAM
                                                oamAllocated->all.attr1 &= 0xFE00;
                                                oamAllocated->all.attr0 &= 0xFF00;
                                                oamAllocated->all.attr0 += ((ry - gCameraState.y) - dimensions->offsetY) & 0xFF;
                                                oamAllocated->all.attr1 += ((rx - gCameraState.x) - dimensions->offsetX) & 0x1FF;
#else
                                                oamAllocated->split.x = ((rx - gCameraState.x) - dimensions->offsetX);
                                                oamAllocated->split.y = ((ry - gCameraState.y) - dimensions->offsetY);
#endif
                                            }

                                            drawCount++;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    } else {
        for (i = 0; i < 4; i++) {
            u8 isLocalTeam = 0;
            p = &gPlayers[i];
            if (p->identityBits.inputSource != 5 && p->identityBits.inputSource != 2) {
                if (p == PLAYER_FROM_SLOT_A(PLAYER_SLOT_A) || p == &gPlayers[PLAYER_FROM_SLOT_A(PLAYER_SLOT_A)->identityBits.partnerIndex]) {
                    isLocalTeam = 1;
                }
                if (!(p->moveState & MOVE_FLAG_DEAD) && (p->identityBits.animState != PAS_HURT) && (p->ringCollectBlocked == 0)) {
                    rect[0] = -p->spriteOffsetX;
                    rect[1] = -p->spriteOffsetY;
                    rect[2] = +p->spriteOffsetX;
                    rect[3] = +p->spriteOffsetY;

                    // Handle collisions
                    for (regionY = REGION_SPAN_MIN(I(p->qWorldY), rect[1], 0);
                         regionY <= REGION_SPAN_MAX(I(p->qWorldY), rect[3], +(1 * TILE_WIDTH)) && regionY < v_regionCount; regionY++) {
                        for (regionX = REGION_SPAN_MIN(I(p->qWorldX), rect[0], -TILE_WIDTH);
                             regionX <= REGION_SPAN_MAX(I(p->qWorldX), rect[2], (2 * TILE_WIDTH)) && regionX < h_regionCount; regionX++) {

                            u32 offset = RING_REGION_OFFSET(rings, h_regionCount, regionX, regionY);
                            if (offset) {
                                meRing = RING_DATA_BASE(rings) + offset;

                                while (meRing->x != (u8)PLACEMENT_MARK_LIST_END) {
                                    if (meRing->x == (u8)PLACEMENT_MARK_SPAWNED) {
                                        meRing++;
                                        continue;
                                    }

                                    rx = WORLD_FROM_REGION_TILE(meRing->x, regionX);
                                    ry = WORLD_FROM_REGION_TILE(meRing->y, regionY);

                                    if (RING_HITS_RECT(I(p->qWorldX), I(p->qWorldY), rx, ry, (HitRect8 *)rect)) {
                                        if (isLocalTeam != 0) {
                                            if (gStageData.playerIndex == i) {
                                                StageStats_AddRings(1);
                                                Rings_SpawnCollectFx((s16)rx, (s16)ry);
                                            } else {
                                                Rings_SpawnCollectFxSilent((s16)rx, (s16)ry);
                                            }
                                        } else {
                                            Rings_SpawnCollectFxSilent((s16)rx, (s16)ry);
                                        }
                                        meRing->x = (u8)PLACEMENT_MARK_SPAWNED;
                                    }

                                    meRing++;
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    for (regionY = POS_TO_REGION(gCameraState.y); WORLD_FROM_REGION_TILE(0, regionY) < gCameraState.y + DISPLAY_HEIGHT && regionY < v_regionCount; regionY++) {
#if (!defined(NON_MATCHING) && (GAME_TITLE_ACTIVE <= GAME_TITLE_SA2))
        while (0)
            ;
#endif
        for (regionX = POS_TO_REGION(gCameraState.x); WORLD_FROM_REGION_TILE(0, regionX) < gCameraState.x + DISPLAY_WIDTH && regionX < h_regionCount; regionX++) {
            u32 offset = RING_REGION_OFFSET(rings, h_regionCount, regionX, regionY);

            if (offset != 0) {
                meRing = RING_DATA_BASE(rings) + offset;
                while (meRing->x != (u8)PLACEMENT_MARK_LIST_END) {
                    if (meRing->x == (u8)PLACEMENT_MARK_SPAWNED) {
                        meRing++;
                        continue;
                    }

                    rx = WORLD_FROM_REGION_TILE(meRing->x, regionX);
                    ry = WORLD_FROM_REGION_TILE(meRing->y, regionY);

                    if (rx - gCameraState.x < -TILE_WIDTH || (rx - gCameraState.x) + TILE_WIDTH > DISPLAY_WIDTH + 2 * TILE_WIDTH || ry - gCameraState.y < 0
                        || (ry - gCameraState.y) - 2 * TILE_WIDTH > DISPLAY_HEIGHT) {
                        meRing++;
                    } else {
                        meRing++;

                        if ((drawCount == 0) || s->oamFirstSlot == 0xFF) {
                            s->oamFirstSlot = 0xFF;
                            s->x = rx - gCameraState.x;
                            s->y = ry - gCameraState.y;
                            SpriteDraw_Emit(s);
                        } else {
                            OamData *oamDat = &gOamNodePool[s->oamFirstSlot];
                            OamData *oamAllocated = SpriteOam_Claim(SPRITE_READ_OAM_ORDER(s));

                            if (iwram_end == oamAllocated)
                                return;

                            DmaCopy16(3, oamDat, oamAllocated, sizeof(OamDataShort));

#if !EXTENDED_OAM
                            oamAllocated->all.attr1 &= 0xFE00;
                            oamAllocated->all.attr0 &= 0xFF00;
                            oamAllocated->all.attr0 += ((ry - gCameraState.y) - dimensions->offsetY) & 0xFF;
                            oamAllocated->all.attr1 += ((rx - gCameraState.x) - dimensions->offsetX) & 0x1FF;
#else
                            oamAllocated->split.x = ((rx - gCameraState.x) - dimensions->offsetX);
                            oamAllocated->split.y = ((ry - gCameraState.y) - dimensions->offsetY);
#endif
                        }

                        drawCount++;
                    }
                }
            }
        }
    }
}

void Rings_TaskExtraZoneScan(void)
{
    s8 rect[4];
    SpriteInstance *s;
    u16 regionX, regionY;
    bool32 canCollect = TRUE; // not sp+8 in SA3!
    u32 *rings;
    const SpriteFrameInfo *dimensions;
    RingsLayoutState *mgr;
    u32 h_regionCount, v_regionCount;
    OamData *oamAllocated;
    OamData *oamDat;
    PlayerActor *p;
    s32 rx, ry;
    struct CameraState *cam;
    RingPlacement *meRing;
    u8 pid;
    s16 mapIndex;
    u8 drawCount;
    s16 leftIndex;

    mgr = TASK_PAYLOAD(gRunningTask);
    s = &mgr->s;

    rings = mgr->layoutData;
    mapIndex = gStageData.mapId;
    drawCount = 0;
    if (gCameraState.wrapDeltaX != 0) {
        RLUnCompWram(kRingsLayoutByLevel[mapIndex], rings);
    }
    if ((gStageData.zone == 8) && (gStageData.stageState != STAGE_STATE_PLAYING)) {
        return;
    }
    rect[0] = -10;
    rect[1] = -10;
    rect[2] = +10;
    rect[3] = +10;
    SpriteAnim_Step(s);
    if ((s->frameIdx >> 28) == 0) {
        // Default behavior from SA1 / SA2
        dimensions = &gSpriteTableBase->dimensions[s->animId][s->frameIdx];
    } else {
        // TODO: WTF!?!?
        dimensions = (const SpriteFrameInfo *)&((const SpriteFrameInfoRef *)gSpriteTableBase->dimensions[s->animId])[s->frameIdx];
    }

    rings++;

    h_regionCount = (u16)*rings++;
    v_regionCount = (u16)*rings++;

    for (pid = 0; pid < SOLO_TEAM_SIZE; pid++) {
        p = PLAYER_FROM_SLOT_A(pid);

#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
        if (p->moveState & MOVE_FLAG_DEAD)
            continue;
#endif

#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
        if ((p->identityBits.animState != PAS_HURT) && (p->ringCollectBlocked == 0))
#endif // (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
        {
            // Handle collisions
            for (regionY = REGION_SPAN_MIN(I(p->qWorldY), rect[1], 0);
                 // TODO: Check, why both uses of REGION_SPAN_MAX() only match like this in SA3!
                 //       (Should in theory be roughly in-line with SA1/SA2...)
                 regionY <= REGION_SPAN_MAX(I(p->qWorldY), 0, rect[3] - (2 * TILE_WIDTH)) && regionY < v_regionCount; regionY++) {

                for (regionX = REGION_SPAN_MIN(I(p->qWorldX), rect[0], -TILE_WIDTH);
                     regionX <= REGION_SPAN_MAX(I(p->qWorldX), 0, rect[2] - TILE_WIDTH) && regionX < h_regionCount; regionX++) {

                    u32 offset = RING_REGION_OFFSET(rings, h_regionCount, regionX, regionY);
                    if (offset) {
                        meRing = RING_DATA_BASE(rings) + offset;

                        while (meRing->x != (u8)PLACEMENT_MARK_LIST_END) {
                            if (meRing->x == (u8)PLACEMENT_MARK_SPAWNED) {
                                meRing++;
                                continue;
                            }

                            rx = WORLD_FROM_REGION_TILE(meRing->x, regionX);
                            ry = WORLD_FROM_REGION_TILE(meRing->y, regionY);

                            if (canCollect != FALSE
#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA2)
                                || (gCurrentLevel != LEVEL_ID_OF(ZONE_INDEX_FINALE, ACT_FINALE_EXTRA_SA2) && !(p->moveState & MOVE_FLAG_SPINNING))
#endif
                            ) {
                                if (RING_HITS_RECT(I(p->qWorldX), I(p->qWorldY), rx, ry, (HitRect8 *)rect)) {
#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
                                    StageStats_AddRings(1);
#else
#ifndef COLLECT_RINGS_ROM
                                    RINGS_ADD(1);
#else
                                    {
                                        s32 prevLives, newLives;
                                        s32 oldRings = gRingCount;
                                        gRingCount += 1;
                                        if (!(LEVEL_IS_EXTRA(ACTIVE_LEVEL_ID(0)))) {
                                            newLives = Div(gRingCount, 100);
                                            prevLives = Div(oldRings, 100);
                                            if ((newLives != prevLives) && (gGameMode == PLAY_MODE_SOLO)) {
                                                if (gNumLives < 255) {
                                                    gNumLives++;
                                                };
                                            }
                                        }
                                    }
#endif // COLLECT_RINGS_ROM
                                    if (gGameMode == GAME_MODE_MULTI_PLAYER_COLLECT_RINGS && gRingCount > 255) {
                                        gRingCount = 255;
                                    }
#endif // (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)

                                    Rings_SpawnCollectFx((s16)rx, (s16)ry);
                                    meRing->x = (u8)PLACEMENT_MARK_SPAWNED;
                                }
                            }

                            meRing++;
                        }
                    }
                }
            }
        }
    }

    for (regionY = POS_TO_REGION(gCameraState.y); WORLD_FROM_REGION_TILE(0, regionY) < gCameraState.y + DISPLAY_HEIGHT && regionY < v_regionCount; regionY++) {
#if (!defined(NON_MATCHING) && (GAME_TITLE_ACTIVE <= GAME_TITLE_SA2))
        while (0)
            ;
#endif
        for (regionX = POS_TO_REGION(gCameraState.x); WORLD_FROM_REGION_TILE(0, regionX) < gCameraState.x + DISPLAY_WIDTH && regionX < h_regionCount; regionX++) {
            u32 offset = RING_REGION_OFFSET(rings, h_regionCount, regionX, regionY);

            if (offset != 0) {
                meRing = RING_DATA_BASE(rings) + offset;
                while (meRing->x != (u8)PLACEMENT_MARK_LIST_END) {
                    if (meRing->x == (u8)PLACEMENT_MARK_SPAWNED) {
                        meRing++;
                        continue;
                    }

                    rx = WORLD_FROM_REGION_TILE(meRing->x, regionX);
                    ry = WORLD_FROM_REGION_TILE(meRing->y, regionY);

                    if (rx - gCameraState.x < -TILE_WIDTH || (rx - gCameraState.x) + TILE_WIDTH > DISPLAY_WIDTH + 2 * TILE_WIDTH || ry - gCameraState.y < 0
                        || (ry - gCameraState.y) - 2 * TILE_WIDTH > DISPLAY_HEIGHT) {
                        meRing++;
                    } else {
                        meRing++;

                        if ((drawCount == 0) || s->oamFirstSlot == 0xFF) {
                            s->oamFirstSlot = 0xFF;
                            s->x = rx - gCameraState.x;
                            s->y = ry - gCameraState.y;
                            SpriteDraw_Emit(s);
                        } else {
                            OamData *oamDat = &gOamNodePool[s->oamFirstSlot];
                            OamData *oamAllocated = SpriteOam_Claim(SPRITE_READ_OAM_ORDER(s));

                            if (iwram_end == oamAllocated)
                                return;

                            DmaCopy16(3, oamDat, oamAllocated, sizeof(OamDataShort));

#if !EXTENDED_OAM
                            oamAllocated->all.attr1 &= 0xFE00;
                            oamAllocated->all.attr0 &= 0xFF00;
                            oamAllocated->all.attr0 += ((ry - gCameraState.y) - dimensions->offsetY) & 0xFF;
                            oamAllocated->all.attr1 += ((rx - gCameraState.x) - dimensions->offsetX) & 0x1FF;
#else
                            oamAllocated->split.x = ((rx - gCameraState.x) - dimensions->offsetX);
                            oamAllocated->split.y = ((ry - gCameraState.y) - dimensions->offsetY);
#endif
                        }

                        drawCount++;
                    }
                }
            }
        }
    }
}

void Rings_SpawnAttractedRing(s16 worldX, s16 worldY, PlayerActor *p)
{
    u16 unusedHalfword;
    RingsAttractedRing *ring;
    SpriteInstance *s;

    ring = TASK_PAYLOAD(Tasks_Spawn(Rings_TaskAttractedRing, sizeof(RingsAttractedRing), 0x2000U, 0U, NULL));
    s = &ring->s;
    ring->p = p;
    ring->pullDistance = 0;
    s->x = worldX;
    s->y = worldY;
    s->tiles = OBJ_VRAM0 + 0x4180;
    s->oamOrderBits = 0x280;
    s->animId = ANIMATION_RING;
    s->variant = 0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0x41200;
}

void Rings_TaskAttractedRing(void)
{
    RingsAttractedRing *ring;
    s16 angle;
    s32 sxMinus8;
    s16 tempY;
    s16 tempX;
    PlayerDrawBlock *unusedSpriteInfo;
    PlayerDrawBlock *psiPlayer;
    PlayerActor *p;
    SpriteInstance *s;
    s16 dx, dy;

    ring = TASK_PAYLOAD(gRunningTask);
    p = ring->p;
    s = &ring->s;
    dx = I(p->qWorldX) - s->x;
    dy = I(p->qWorldY) - s->y;
    angle = Sprite_CalcVectorAngle(dy, dx);
    ring->pullDistance += 64;
    s->x += (ring->pullDistance * COS(angle)) >> 0x16;
    s->y += (ring->pullDistance * SIN(angle)) >> 0x16;
    tempY = s->y;
    tempX = s->x;

    if (((((s->x - 8) <= DBOX_EDGE_MIN_X(I(p->qWorldX), p->bodyDraw->s.hitboxSlots[0].bounds))
          && ((s->x + 8) >= DBOX_EDGE_MIN_X(I(p->qWorldX), p->bodyDraw->s.hitboxSlots[0].bounds)))
         || (((s->x - 8) >= DBOX_EDGE_MIN_X(I(p->qWorldX), p->bodyDraw->s.hitboxSlots[0].bounds))
             && (DBOX_EDGE_MAX_X(I(p->qWorldX), p->bodyDraw->s.hitboxSlots[0].bounds) >= (s->x - 8))))
        && (((tempY - 16 <= DBOX_EDGE_MIN_Y(I(p->qWorldY), p->bodyDraw->s.hitboxSlots[0].bounds))
             && (tempY >= DBOX_EDGE_MIN_Y(I(p->qWorldY), p->bodyDraw->s.hitboxSlots[0].bounds)))
            || ((tempY - 16 >= DBOX_EDGE_MIN_Y(I(p->qWorldY), p->bodyDraw->s.hitboxSlots[0].bounds))
                && (DBOX_EDGE_MAX_Y(I(p->qWorldY), p->bodyDraw->s.hitboxSlots[0].bounds) >= tempY - 16)))) {
        if (!(p->moveState & MOVE_FLAG_DEAD)) {
            StageStats_AddRings(1);
            Rings_SpawnCollectFx(tempX, tempY);
        }
        Tasks_Kill(gRunningTask);
        return;
    }

    s->x -= gCameraState.x;
    s->y -= gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
    s->x = tempX;
    s->y = tempY;
}

void Rings_TaskCollectEffect(void)
{
    RingsCollectEffect *effect = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &effect->s;
    s16 tempX = s->x;
    s16 tempY = s->y;

    s->x -= gCameraState.x;
    s->y -= gCameraState.y;
    if (SpriteAnim_Step(s) == ANIM_STEP_FINISHED) {
        SpriteDraw_Emit(s);
        gStageData.ringCollectFxCount -= 1;
        Tasks_Kill(gRunningTask);
        return;
    }
    SpriteDraw_Emit(s);
    s->x = tempX;
    s->y = tempY;
}

void Rings_OnDestroy(TaskNode *t)
{
    RingsLayoutState *mgr = TASK_PAYLOAD(t);
    EwramHeap_Release(mgr->layoutData);
}
