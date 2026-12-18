#include "global.h"
#include "malloc_vram.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    u8 pad34[8];
    /* 0x3C */ u8 direction;
    /* 0x3D */ u8 modeOrOutDirection;
    /* 0x3E */ u16 reserved3E;
    /* 0x40 */ s16 worldX;
    /* 0x42 */ s16 worldY;
} MazeEntity; /* 0x44 */

void MazeEnter_TaskCapturePlayers(void);
void MazeEnter_OnDestroy(struct TaskNode *);
void MazeCorner_TaskSteerPlayers(void);
void MazeCorner_OnDestroy(struct TaskNode *);
void MazeExit_TaskWatchPlayers(void);
void MazeExit_OnDestroy(struct TaskNode *);
void MazeEnter_InitSprite(SpriteInstance *, s16 i);
void MazeEnter_Draw(void);
void MazeCorner_SetPlayerDirection(PlayerActor *p, u8 kind, s16 worldX, s16 worldY);
void MazeCorner_InitSprite(SpriteInstance *, s16 i, s16 a);
void MazeCorner_Draw(void);
void MazeExit_InitSprite(SpriteInstance *, s16 i); // like MazeEnter_InitSprite, but for MazeC
void MazeExit_Draw(void);
void MazeEnter_CapturePlayer(PlayerActor *p, u8 kind, s16 worldX, s16 worldY);
void MazeExit_SetPlayerDirection(PlayerActor *p, u8 kind, s16 worldX, s16 worldY);
void sub_800B6C4(PlayerActor *p);
void sub_800B748(PlayerActor *p);

void MazeEnter_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(MazeEnter_TaskCapturePlayers, sizeof(MazeEntity), 0x2100, 0, MazeEnter_OnDestroy);
    MazeEntity *maze = TASK_PAYLOAD(t);
    SpriteInstance *s;
    s16 i;

    maze->base.regionX = regionX;
    maze->base.regionY = regionY;
    maze->base.placement = me;
    maze->base.savedPlacementX = me->x;
    maze->base.id = id;

    i = FIRST_SET_BIT(me->params.rawParams[4], 4);

    maze->direction = i;
    maze->modeOrOutDirection = 0;
    maze->reserved3E = 0;

    maze->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    maze->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

    s = &maze->s;
    s->x = maze->worldX - gCameraState.x;
    s->y = maze->worldY - gCameraState.y;

    MARK_PLACEMENT_SPAWNED(me);

    MazeEnter_InitSprite(s, i);
}

void MazeCorner_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(MazeCorner_TaskSteerPlayers, sizeof(MazeEntity), 0x2100, 0, MazeCorner_OnDestroy);
    MazeEntity *maze = TASK_PAYLOAD(t);
    SpriteInstance *s;
    s16 i;

    maze->base.regionX = regionX;
    maze->base.regionY = regionY;
    maze->base.placement = me;
    maze->base.savedPlacementX = me->x;
    maze->base.id = id;

    i = FIRST_SET_BIT(me->params.rawParams[4], 4);

    maze->direction = i;

    i = ({
        s16 bit;
        ({
            s32 res;
            for (bit = 0; bit < 4; bit++) {
                if (BIT_EXTRACT(me->params.rawParams[4], bit + 4)) {
                    break;
                }
            }
            res = bit;
        });
    });

    maze->modeOrOutDirection = i;
    maze->reserved3E = 0;
    maze->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    maze->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    s = &maze->s;
    s->x = maze->worldX - gCameraState.x;
    s->y = maze->worldY - gCameraState.y;

    MARK_PLACEMENT_SPAWNED(me);

    MazeCorner_InitSprite(s, maze->direction, maze->modeOrOutDirection);
}

void MazeExit_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(MazeExit_TaskWatchPlayers, sizeof(MazeEntity), 0x2100, 0, MazeExit_OnDestroy);
    MazeEntity *maze = TASK_PAYLOAD(t);
    SpriteInstance *s;
    s16 i;

    maze->base.regionX = regionX;
    maze->base.regionY = regionY;
    maze->base.placement = me;
    maze->base.savedPlacementX = me->x;
    maze->base.id = id;

    i = FIRST_SET_BIT(me->params.rawParams[4], 4);

    maze->direction = i;
    maze->reserved3E = 0;

    maze->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    maze->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

    s = &maze->s;
    s->x = maze->worldX - gCameraState.x;
    s->y = maze->worldY - gCameraState.y;

    MARK_PLACEMENT_SPAWNED(me);

    MazeExit_InitSprite(s, i);
}

void MazeEnter_TaskCapturePlayers(void)
{
    MazeEntity *maze = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &maze->s;
    s16 worldX = maze->worldX;
    s16 worldY = maze->worldY;
    s16 i;

    maze->modeOrOutDirection = ((maze->modeOrOutDirection + 1) % 256u) % 16u;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_A(i);

        if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                p->qWorldY -= Q(2);
            } else {
                p->qWorldY += Q(2);
            }
        }

        if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
            if ((p->stateFn == PlayerGimmick_StateMazeEntryVertical) || (p->stateFn == PlayerGimmick_StateMazeAimHorizontal) || (p->stateFn == PlayerGimmick_StateMazeTravel)) {
                if (p->identityBits.inputSource == 1) {
                    if ((p->qSpeedAirX < 0) || (p->qSpeedAirY < 0)) {
                        maze->modeOrOutDirection &= 0xF;
                        maze->modeOrOutDirection |= 0x10;
                    } else {
                        maze->modeOrOutDirection &= 0xF;
                        maze->modeOrOutDirection |= 0x20;
                    }
                }

                continue;
            } else if (Player_HitboxOverlapsSprite(s, worldX, worldY, 1, p, 0)) {
                MazeEnter_CapturePlayer(p, maze->direction, worldX, worldY);
                continue;
            }
        }

        if ((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) {
            if (!EntitiesManager_IsPlayerIntangible(p)) {
                u32 res = Player_CollideSolidSprite(s, worldX, worldY, p, 0);

                if (res & 0x10000) {
                    p->qWorldY += Q_8_8(res);
                } else if (res & 0x20000) {
                    p->qWorldY += Q_8_8(res);

                    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                        p->qWorldY -= Q(1);
                    } else {
                        p->qWorldY += Q(1);
                    }

                    p->qSpeedAirY = 0;
                    p->qSpeedGround = 0;
                }

                if (res & 0xC0000) {
                    p->qWorldX += Q((s16)res >> 8);

                    p->qSpeedAirX = 0;
                    p->qSpeedGround = 0;
                }
            }
        }
    }

    MazeEnter_Draw();
}

void MazeEnter_InitSprite(SpriteInstance *s, s16 i)
{
    u32 flags = 0;
    if (i & 0x2) {
        // Horizontal
        s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_MAZE, 3);
        s->animId = ANIMATION_MAZE;
        s->variant = 3;
        flags |= ((i & 0x1) ? FRAME_BIT_FIELD(Y_FLIP, 1) : FRAME_BIT_FIELD(Y_FLIP, 0));
    } else {
        // Vertical
        s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_MAZE, 0);
        s->animId = ANIMATION_MAZE;
        s->variant = 0;

        flags |= ((i & 0x1) ? FRAME_BIT_FIELD(X_FLIP, 1) : FRAME_BIT_FIELD(X_FLIP, 0));
    }

    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(12);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->hitboxSlots[1].index = -1;
    s->frameFlags = flags | FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);
}

void MazeEnter_Draw(void)
{
    MazeEntity *maze = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &maze->s;
    EntityPlacement *me = maze->base.placement;
    s16 worldX, worldY;
    s32 kind;
    u8 variant;

    worldX = maze->worldX;
    worldY = maze->worldY;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        MARK_PLACEMENT_PENDING(me, maze->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    kind = maze->modeOrOutDirection >> 4;
    switch (kind) {
        case 0: {
            // Entry
            s->variant = (maze->direction & 0x2) ? 3 : 0;
        } break;

        case 1: {
            // Corner
            s->variant = (maze->direction & 0x2) ? 4 : 1;
        } break;

        case 2: {
            // Exit
            s->variant = (maze->direction & 0x2) ? 5 : 2;
        } break;
    }

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;

    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void MazeCorner_TaskSteerPlayers(void)
{
    MazeEntity *maze = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &maze->s;
    s16 worldX, worldY;
    s16 i;

    worldX = maze->worldX;
    worldY = maze->worldY;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_A(i);

        if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
            // TODO/BUG: Either this should only check for PlayerGimmick_StateMazeTravel
            //           or the 2nd part is inverted.
            if ((p->stateFn == PlayerGimmick_StateMazeTravel) && (p->stateFn != PlayerGimmick_StateMazeCornerTurn)) {
                if (Player_HitboxOverlapsSprite(s, worldX, worldY, 1, p, 0)) {
                    MazeCorner_SetPlayerDirection(p, maze->modeOrOutDirection, worldX, worldY);
                }
            }
        }
    }

    MazeCorner_Draw();
}

void MazeCorner_SetPlayerDirection(PlayerActor *p, u8 direction, s16 worldX, s16 worldY)
{
    p->qAnchorX = Q(worldX);
    p->qAnchorY = Q(worldY);
    p->qSpeedGround = Q(0);

    switch (direction) {
        case 0: {
            p->qSpeedAirX = -Q(8);
            p->qSpeedAirY = Q(0);
        } break;

        case 1: {
            p->qSpeedAirX = +Q(8);
            p->qSpeedAirY = Q(0);
        } break;

        case 2: {
            p->qSpeedAirX = Q(0);
            p->qSpeedAirY = -Q(8);
        } break;

        case 3: {
            p->qSpeedAirX = Q(0);
            p->qSpeedAirY = +Q(8);
        } break;
    }

    PlayerState_AssignHandler(p, PlayerGimmick_EnterMazeCorner);
}

void MazeCorner_InitSprite(SpriteInstance *s, s16 i, s16 outDirection)
{
    u32 flags = 0;

    switch (i) {
        case 0: {
            flags |= FRAME_BIT_FIELD(X_FLIP, 1);
            if (outDirection == 2) {
                flags |= FRAME_BIT_FIELD(Y_FLIP, 1);
            }
        } break;

        case 1: {
            if (outDirection == 2) {
                flags |= FRAME_BIT_FIELD(Y_FLIP, 1);
            }
        } break;

        case 2: {
            flags |= FRAME_BIT_FIELD(Y_FLIP, 1);

            if (outDirection == 0) {
                flags |= FRAME_BIT_FIELD(X_FLIP, 1);
            }
        } break;

        case 3: {
            if (outDirection == 0) {
                flags |= FRAME_BIT_FIELD(X_FLIP, 1);
            }
        } break;
    }

    s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_MAZE, 6);
    s->animId = ANIMATION_MAZE;
    s->variant = 6;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = flags | FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);
}

void MazeCorner_Draw(void)
{
    MazeEntity *maze = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &maze->s;
    EntityPlacement *me = maze->base.placement;
    s16 worldX, worldY;

    worldX = WORLD_FROM_REGION_TILE(maze->base.savedPlacementX, maze->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, maze->base.regionY);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        MARK_PLACEMENT_PENDING(me, maze->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

// TODO: Match without goto!
void MazeExit_TaskWatchPlayers(void)
{
    MazeEntity *maze = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &maze->s;
    s16 worldX = maze->worldX;
    s16 worldY = maze->worldY;
    s16 i;

    maze->modeOrOutDirection = ((maze->modeOrOutDirection + 1) % 256u) % 16u;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_A(i);

        if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                p->qWorldY -= Q(2);
            } else {
                p->qWorldY += Q(2);
            }
        }

        if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
            if (p->stateFn != PlayerGimmick_StateMazeTravel) {
                if ((p->stateFn != PlayerGimmick_StateMazeExitApproach) && (p->stateFn != PlayerGimmick_StateMazeExitPop)) {
                    goto lbl;
                } else {
                    continue;
                }
            } else {
                if (Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0)) {
                    MazeExit_SetPlayerDirection(p, maze->direction, worldX, worldY);
                }

                continue;
            }
        }
    lbl:

        if ((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) {
            if (!EntitiesManager_IsPlayerIntangible(p)) {
                u32 res = Player_CollideSolidSprite(s, worldX, worldY, p, 0);

                if (res & 0x10000) {
                    p->qWorldY += Q_8_8(res);
                } else if (res & 0x20000) {
                    p->qWorldY += Q_8_8(res);

                    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                        p->qWorldY -= Q(1);
                    } else {
                        p->qWorldY += Q(1);
                    }

                    p->qSpeedAirY = 0;
                    p->qSpeedGround = 0;
                }

                if (res & 0xC0000) {
                    p->qWorldX += Q((s16)res >> 8);

                    p->qSpeedAirX = 0;
                    p->qSpeedGround = 0;
                }
            }
        }
    }

    MazeExit_Draw();
}

void MazeExit_InitSprite(SpriteInstance *s, s16 i)
{
    u32 flags = 0;
    if (i & 0x2) {
        // Horizontal
        s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_MAZE, 7);
        s->animId = ANIMATION_MAZE;
        s->variant = 7;
        flags |= ((i & 0x1) ? FRAME_BIT_FIELD(Y_FLIP, 0) : FRAME_BIT_FIELD(Y_FLIP, 1));
    } else {
        // Vertical
        s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_MAZE, 8);
        s->animId = ANIMATION_MAZE;
        s->variant = 8;

        flags |= ((i & 0x1) ? FRAME_BIT_FIELD(X_FLIP, 0) : FRAME_BIT_FIELD(X_FLIP, 1));
    }

    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(12);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = flags | FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);
}

void MazeExit_Draw(void)
{
    MazeEntity *maze = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &maze->s;
    EntityPlacement *me = maze->base.placement;
    s16 worldX, worldY;
    s16 i;

    worldX = WORLD_FROM_REGION_TILE(maze->base.savedPlacementX, maze->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, maze->base.regionY);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        for (i = 0; i < 2; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);

            PlayerCollision_DetachFromSprite(s, p);
        }

        MARK_PLACEMENT_PENDING(me, maze->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void MazeEnter_OnDestroy(struct TaskNode *t)
{
    MazeEntity *maze = TASK_PAYLOAD(t);
    VramHeap_Release(maze->s.tiles);
}
void MazeCorner_OnDestroy(struct TaskNode *t)
{
    MazeEntity *maze = TASK_PAYLOAD(t);
    VramHeap_Release(maze->s.tiles);
}
void MazeExit_OnDestroy(struct TaskNode *t)
{
    MazeEntity *maze = TASK_PAYLOAD(t);
    VramHeap_Release(maze->s.tiles);
}

void MazeEnter_CapturePlayer(PlayerActor *p, u8 kind, s16 worldX, s16 worldY)
{
    p->qAnchorX = Q(worldX);
    p->qAnchorY = Q(worldY);

    p->qSpeedGround = Q(0);
    p->qSpeedAirX = Q(0);
    p->qSpeedAirY = Q(0);

    switch (kind) {
        case 0:
        case 1: {
            PlayerState_AssignHandler(p, PlayerGimmick_EnterMazeAimVertical);
        } break;

        case 2:
        case 3: {
            PlayerState_AssignHandler(p, PlayerGimmick_EnterMazeAimHorizontal);
        } break;
    }
}

void MazeExit_SetPlayerDirection(PlayerActor *p, u8 direction, s16 worldX, s16 worldY)
{
    p->qAnchorX = Q(worldX);
    p->qAnchorY = Q(worldY);

    switch (direction) {
        case 0: {
            p->qSpeedAirX = -Q(8);
            p->qSpeedAirY = Q(0);
        } break;

        case 1: {
            p->qSpeedAirX = +Q(8);
            p->qSpeedAirY = Q(0);
        } break;

        case 2: {
            p->qSpeedAirX = Q(0);
            p->qSpeedAirY = -Q(8);
        } break;

        case 3: {
            p->qSpeedAirX = Q(0);
            p->qSpeedAirY = +Q(8);
        } break;
    }

    PlayerState_AssignHandler(p, PlayerGimmick_EnterMazeExit);
}
