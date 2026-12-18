#include "global.h"
#include "core.h"
#include "sprite.h"
#include "trig.h"
#include "malloc_vram.h"
#include "lib/m4a/m4a.h"
#include "game/game_over.h"
#include "game/shared/entities_manager.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ SpriteInstance blockSprite;
    /* 0x5C */ s16 worldX;
    /* 0x5E */ s16 worldY;

    /* 0x60 */ s16 restX;
    /* 0x62 */ s16 restY;
    /* 0x64 */ s16 pushLimitX;
    /* 0x66 */ s16 pushLimitY;
    /* 0x68 */ s16 blockX; // s2X
    /* 0x6A */ s16 blockY; // s2Y
    /* 0x6C */ u8 releaseTimer : 6;
    /* 0x6C */ u8 pushStepDelay : 2;
    /* 0x6D */ u8 state;
    /* 0x6E */ u8 launchStrength;
    /* 0x6F */ u8 orientation;
} CrankBlock;

void WindupBlock_TaskWindAndRelease(void);
void WindupBlock_OnDestroy(struct TaskNode *t);
void WindupBlock_InitSprites(CrankBlock *block);
void WindupBlock_DisplayOrDestroy(void);

// TODO: Would "Charge Launcher" be a better name for this entity?

void WindupBlock_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(WindupBlock_TaskWindAndRelease, sizeof(CrankBlock), 0x2100, 0, WindupBlock_OnDestroy);
    CrankBlock *block = TASK_PAYLOAD(t);
    s32 worldX, worldY;
    SpriteInstance *s;

    block->base.regionX = regionX;
    block->base.regionY = regionY;
    block->base.placement = me;
    block->base.savedPlacementX = me->x;
    block->base.id = id;

    worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    block->worldX = worldX;
    block->pushLimitX = worldX;
    block->blockX = worldX;

    worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    block->worldY = worldY;
    block->pushLimitY = worldY;
    block->blockY = worldY;
    block->releaseTimer = 0;
    block->launchStrength = 0;
    block->orientation = me->params.rawParams[4] & 0x3;
    block->state = 0;

    if (block->orientation & 0x1) {
        block->blockY -= 0x60;
        block->pushLimitY -= 0x10;
    } else if (!(block->orientation & 0x2)) {
        block->blockX += 0x60;
        block->pushLimitX += 0x10;
    } else {
        block->blockX -= 0x60;
        block->pushLimitX -= 0x10;
    }

    block->restX = block->blockX;
    block->restY = block->blockY;

    s = &block->s;
    s->x = block->worldX - gCameraState.x;
    s->y = block->worldY - gCameraState.y;

    s = &block->blockSprite;
    s->x = block->blockX - gCameraState.x;
    s->y = block->blockY - gCameraState.y;

    MARK_PLACEMENT_SPAWNED(me);

    WindupBlock_InitSprites(block);
}

void WindupBlock_TaskWindAndRelease(void)
{
    CrankBlock *block = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s2 = &block->blockSprite;
    PlayerActor *p;
    s16 i;

#ifndef NON_MATCHING
    // TODO: Fake-match: shifts agbcc GCSE hash table size to match [sp, #0xc..0x14] spill slot order
    // (dead-code-eliminated by flow after GCSE; emits 0 instructions)
    i = 0; i = 1; i = 2; i = 3; i = 4; i = 5; i = 6; i = 7;
    i = 8; i = 9; i = 10; i = 11; i = 12;
#endif

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        s32 res;

        p = PLAYER_FROM_SLOT_A(i);
        if (EntitiesManager_IsPlayerIntangible(p)) {
            continue;
        }

        res = Player_CollideSolidSprite(s2, block->blockX, block->blockY, p, 0);

        if (block->orientation & 0x1) {
            if (block->state != 2) {
                if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s2)) {
                    bool32 pushing = FALSE;

                    if (PLAY_MODE_IS_SOLO(ACTIVE_PLAY_MODE)) {
                        if ((p->identityBits.animState == PAS_LOOK_DOWN) || (p->identityBits.animState == PAS_TAG_ACTION_LOOK_DOWN)) {
                            pushing = TRUE;
                        }
                    } else {
                        u16 animOffset = p->identityBits.animIndex - kPlayerCharAnimBases[p->identityBits.character];

                        if ((animOffset == 2) || (animOffset == 5)) {
                            pushing = TRUE;
                        }
                    }

                    if (pushing) {
                        block->pushStepDelay--;
                        if (block->pushStepDelay == 0) {
                            block->blockY += 2;
                            block->pushStepDelay = 3;
                        }

                        p->qWorldY += Q(3);
                        block->releaseTimer = 4;
                        block->state = 1;

                        if (block->blockY < block->pushLimitY) {
                            StageAudio_PlaySongOrContinue(SFX_WINDUP_BLOCK_PUSH);
                        }
                    }
                }

                if (res & 0x10000) {
                    p->qWorldY += Q_8_8(res);
                } else if (res & 0x20000) {
                    p->qWorldY += Q(1) + Q_8_8(res);
                    p->qSpeedAirY = Q(0);
                }

                if (res & 0xC0000) {
                    p->qSpeedAirX = Q(0);
                    p->qSpeedGround = Q(0);
                }
            } else if (Player_HitboxOverlapsSprite(s2, block->blockX, block->blockY, 0, p, 0)) {
                p->qSpeedAirY = -((block->launchStrength + 8) * Q(0.4375));
                p->qWorldY -= Q(8);

                PlayerTag_AbortCharge(p);

                p->qLookShiftY = 0;
                p->moveState &= ~MOVE_FLAG_PUSHING;
                p->moveState |= MOVE_FLAG_IN_AIR;

                PlayerState_AssignHandler(p, Player_EnterSpinFall);
            }
        } else {
            if (res & 0x10000) {
                p->qWorldY += Q_8_8(res);
                p->qSpeedAirY = Q(0);
            } else if (res & 0x20000) {
                p->qWorldY += Q(1) + Q_8_8(res);
                p->qSpeedAirY = Q(0);
            }

            if (!(res & 0xC0000)) {
                continue;
            }

            if (block->state != 2) {
                if (!(block->orientation & 0x2)) {
                    if ((res & 0x40000) && (block->blockX > block->pushLimitX)) {
                        p->qWorldX += Q((s8)((u32)res >> 8));

                        if (!(p->moveState & MOVE_FLAG_IN_AIR)
                            && ((p->identityBits.animState == PAS_IDLE) || (p->identityBits.animState == PAS_RUN) || (p->identityBits.animState == PAS_PUSH)
                                || (p->identityBits.animState == PAS_TAG_ACTION_RUN))) {
                            block->blockX -= (s8)((u32)res >> 8) >> 1;

                            if ((p->heldKeys & DPAD_LEFT) || (p->identityBits.inputSource == 3)) {
                                block->releaseTimer = 15;
                                p->qWorldX -= Q(1);
                                p->moveState |= MOVE_FLAG_PUSHING;
                            }

                            block->state = 1;
                            StageAudio_PlaySongOrContinue(SFX_WINDUP_BLOCK_PUSH);
                        }
                    } else {
                        p->qWorldX += Q((s8)(res >> 8));
                    }
                } else {
                    if ((res & 0x80000) && (block->blockX < block->pushLimitX)) {
                        p->qWorldX += Q((s8)((u32)res >> 8));

                        if (!(p->moveState & MOVE_FLAG_IN_AIR)
                            && ((p->identityBits.animState == PAS_IDLE) || (p->identityBits.animState == PAS_RUN) || (p->identityBits.animState == PAS_PUSH)
                                || (p->identityBits.animState == PAS_TAG_ACTION_RUN))) {
                            block->blockX -= (s8)((u32)res >> 8) >> 1;

                            if ((p->heldKeys & DPAD_RIGHT) || (p->identityBits.inputSource == 3)) {
                                block->releaseTimer = 15;
                                p->qWorldX += Q(1);
                                p->moveState |= MOVE_FLAG_PUSHING;
                            }

                            block->state = 1;
                            StageAudio_PlaySongOrContinue(SFX_WINDUP_BLOCK_PUSH);
                        }
                    } else {
                        p->qWorldX += Q((s8)(res >> 8));
                    }
                }

                p->qSpeedAirX = Q(0);
                p->qSpeedGround = Q(0);

                if (!(p->moveState & MOVE_FLAG_IN_AIR)
                    && ((p->identityBits.animState == PAS_IDLE) || (p->identityBits.animState == PAS_RUN) || (p->identityBits.animState == PAS_PUSH)
                        || (p->identityBits.animState == PAS_TAG_ACTION_RUN))) {
                    if (res & 0x40000) {
                        if ((p->heldKeys & DPAD_LEFT) || (p->identityBits.inputSource == 3)) {
                            if (!(block->orientation & 0x2)) {
                                block->releaseTimer = 15;
                            }
                            p->qWorldX -= Q(1);
                            p->moveState |= MOVE_FLAG_PUSHING;
                        }
                    } else if (res & 0x80000) {
                        if ((p->heldKeys & DPAD_RIGHT) || (p->identityBits.inputSource == 3)) {
                            if (block->orientation & 0x2) {
                                block->releaseTimer = 15;
                            }
                            p->qWorldX += Q(1);
                            p->moveState |= MOVE_FLAG_PUSHING;
                        }
                    }
                }
            } else if (Player_HitboxOverlapsSprite(s2, block->blockX, block->blockY, 0, p, 0)) {
                p->qSpeedGround = block->launchStrength << 7;

                if (block->orientation & 0x2) {
                    p->qSpeedGround *= -1;
                    p->moveState |= MOVE_FLAG_FACING_LEFT;
                } else {
                    p->moveState &= ~MOVE_FLAG_FACING_LEFT;
                }

                p->qWorldX += Q((s8)(res >> 8)) * 2;
                p->moveState &= ~MOVE_FLAG_PUSHING;

                PlayerState_AssignHandler(p, Player_EnterRoll);
            }
        }
    }

    if (block->orientation & 0x1) {
        if (block->blockY > block->pushLimitY) {
            block->blockY = block->pushLimitY;
            StageAudio_StopSong(SFX_WINDUP_BLOCK_PUSH);
        }
    } else if (!(block->orientation & 0x2)) {
        if (block->blockX <= block->pushLimitX) {
            block->blockX = block->pushLimitX;
            StageAudio_StopSong(SFX_WINDUP_BLOCK_PUSH);
        }
    } else {
        if (block->blockX >= block->pushLimitX) {
            block->blockX = block->pushLimitX;
            StageAudio_StopSong(SFX_WINDUP_BLOCK_PUSH);
        }
    }

    if (block->releaseTimer != 0) {
        block->releaseTimer--;
    }

    if ((block->releaseTimer == 0) && (block->state == 1)) {
        s32 maxDiff;

        StageAudio_StopSong(SFX_WINDUP_BLOCK_PUSH);
        block->state = 2;

        if (ABS(block->blockX - block->restX) > ABS(block->blockY - block->restY)) {
            maxDiff = ABS(block->blockX - block->restX);
        } else {
            maxDiff = ABS(block->blockY - block->restY);
        }

        block->launchStrength = (maxDiff >> 2) + 1;
    }

    if (block->state == 2) {
        if (*(s32 *)&block->blockX == *(s32 *)&block->restX) {
            block->state = 0;
        } else {
            if (block->blockX < block->restX) {
                block->blockX += 16;
                if (block->blockX > block->restX) {
                    block->blockX = block->restX;
                }
            } else if (block->blockX > block->restX) {
                block->blockX -= 16;
                if (block->blockX < block->restX) {
                    block->blockX = block->restX;
                }
            }

            if (block->blockY < block->restY) {
                block->blockY += 16;
                if (block->blockY > block->restY) {
                    block->blockY = block->restY;
                }
            } else if (block->blockY > block->restY) {
                block->blockY -= 16;
                if (block->blockY < block->restY) {
                    block->blockY = block->restY;
                }
            }
        }
    }

    WindupBlock_DisplayOrDestroy();
}

void WindupBlock_InitSprites(CrankBlock *block)
{
    u32 mask = 0;
    SpriteInstance *s = &block->s;

    if (block->orientation & 0x1) {
        if (gStageData.zone == ZONE_INDEX_6) {
            s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_WINDUP_BLOCK_7, 3);
            s->animId = ANIMATION_WINDUP_BLOCK_7;
            s->variant = 3;
        } else {
            s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_WINDUP_BLOCK, 1);
            s->animId = ANIMATION_WINDUP_BLOCK;
            s->variant = 3;
        }

        if (!(block->orientation & 0x2)) {
            mask = FRAME_BIT_FIELD(X_FLIP, 1);
        }

    } else {
        if (gStageData.zone == ZONE_INDEX_6) {
            s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_WINDUP_BLOCK_7, 1);
            s->animId = ANIMATION_WINDUP_BLOCK_7;
            s->variant = 1;
        } else {
            s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_WINDUP_BLOCK, 1);
            s->animId = ANIMATION_WINDUP_BLOCK;
            s->variant = 1;
        }
    }

    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1) | mask;
    SpriteAnim_Step(s);

    s = &block->blockSprite;

    if (block->orientation & 0x1) {
        if ((gStageData.zone == ZONE_INDEX_6) && (gStageData.act != ACT_SLOT_BONUS_ENEMIES)) {
            s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_WINDUP_BLOCK_7, 2);
            s->animId = ANIMATION_WINDUP_BLOCK_7;
            s->variant = 2;

        } else {
            s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_WINDUP_BLOCK, 2);
            s->animId = ANIMATION_WINDUP_BLOCK;
            s->variant = 2;
        }
    } else {
        if ((gStageData.zone == ZONE_INDEX_6) && (gStageData.act != ACT_SLOT_BONUS_ENEMIES)) {
            s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_WINDUP_BLOCK_7, 0);
            s->animId = ANIMATION_WINDUP_BLOCK_7;
            s->variant = 0;
        } else {
            s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_WINDUP_BLOCK, 0);
            s->animId = ANIMATION_WINDUP_BLOCK;
            s->variant = 0;
        }
    }

    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1) | mask;
    SpriteAnim_Step(s);
}

void WindupBlock_DisplayOrDestroy(void)
{
    CrankBlock *block = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = block->base.placement;
    SpriteInstance *s2 = &block->blockSprite;
    s16 i;

    s2->x = block->blockX - gCameraState.x;
    s2->y = block->blockY - gCameraState.y;

    if (!EntitiesManager_IsWorldOrScreenPtActive(block->worldX, block->worldY, s2->x, s2->y)) {
        StageAudio_StopSong(SFX_WINDUP_BLOCK_PUSH);

        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);
            PlayerCollision_DetachFromSprite(s2, p);
        }

        MARK_PLACEMENT_PENDING(me, block->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        SpriteInstance *s;

        SpriteAnim_Step(s2);
        SpriteDraw_Emit(s2);

        s = &block->s;
        s->x = block->worldX - gCameraState.x;
        s->y = block->worldY - gCameraState.y;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void WindupBlock_OnDestroy(struct TaskNode *t)
{
    CrankBlock *block = TASK_PAYLOAD(t);
    VramHeap_Release(block->s.tiles);
    VramHeap_Release(block->blockSprite.tiles);
}