#include <string.h> // memcpy
#include "global.h"
#include "trig.h"
#include "malloc_vram.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/entities_manager.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"

typedef struct {
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x04 */ u16 regionX;
    /* 0x06 */ u16 regionY;
    /* 0x08 */ u8 savedEntryX;
    /* 0x09 */ u8 id;
    /* 0x0A */ s16 worldX;
    /* 0x0C */ s16 worldY;
    /* 0x10 */ PlayerActor *playerRefs[SOLO_TEAM_SIZE];
    /* 0x18 */ SpriteInstance s;
} AirBubblesState; /* 0x40 */

typedef struct {
    /* 0x00 */ s32 qWorldX;
    /* 0x04 */ s32 qWorldY;
    /* 0x08 */ u8 ageTicks;
    /* 0x0C */ PlayerActor *playerRefs[SOLO_TEAM_SIZE];
    /* 0x14 */ SpriteInstance s;
} BigAirBubbleState; /* 0x3C */

void AirBubbles_TaskEmit(void);
void AirBubbles_DrawBubbleStream(void);
void AirBubbles_SpawnBigBubble(s16 worldX, s16 worldY, u8 variant);
void BigAirBubble_TaskFloat(void);
void AirBubbles_OnDestroy(struct TaskNode *);
void BigAirBubble_Draw(void);
void BigAirBubble_OnDestroy(struct TaskNode *);

void AirBubbles_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(AirBubbles_TaskEmit, sizeof(AirBubblesState), 0x2100, 0, AirBubbles_OnDestroy);
    AirBubblesState *bubbles = TASK_PAYLOAD(t);
    SpriteInstance *s;

    bubbles->regionX = regionX;
    bubbles->regionY = regionY;
    bubbles->mapEntry = me;
    bubbles->savedEntryX = me->x;
    bubbles->id = id;
    bubbles->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    bubbles->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    bubbles->playerRefs[0] = &gPlayers[gStageData.playerIndex];
    bubbles->playerRefs[1] = &gPlayers[bubbles->playerRefs[0]->identityBits.partnerIndex];

    s = &bubbles->s;
    s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_AIR_BUBBLES, 1);
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(12);
    s->animId = ANIMATION_AIR_BUBBLES;
    s->variant = 1;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->x = 0;
    s->y = 0;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);

    MARK_PLACEMENT_SPAWNED(me);
}

void AirBubbles_TaskEmit(void)
{
    bool32 playerNearby = FALSE;
    AirBubblesState *bubbles = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = bubbles->mapEntry;
    s16 worldX, worldY;
    u8 i;

    worldX = bubbles->worldX;
    worldY = bubbles->worldY;

    if (!EntitiesManager_IsWorldOrScreenPtActive(worldX, worldY, worldX - gCameraState.x, worldY - gCameraState.y)) {
        MARK_PLACEMENT_PENDING(me, bubbles->savedEntryX);
        Tasks_Kill(gRunningTask);
        return;
    }

    for (i = 0; i < (s32)ARRAY_COUNT(bubbles->playerRefs); i++) {
        PlayerActor *p = bubbles->playerRefs[i];
        s16 playerX;

        playerX = I(p->qWorldX);

        if ((playerX - 40 < worldX) && (playerX + 40 > worldX)) {
            playerNearby = TRUE;
        }
    }

    if (((gStageData.timer % 256u) == 0) && playerNearby) {
        AirBubbles_SpawnBigBubble(worldX, worldY, 2);
    } else if ((gStageData.timer % 128u) == 0) {
        AirBubbles_SpawnBigBubble(worldX, worldY, 1);
    }

    AirBubbles_DrawBubbleStream();
}

void AirBubbles_DrawBubbleStream(void)
{
    AirBubblesState *bubbles = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &bubbles->s;
    u16 timer7;
    u16 timer21;
    s16 screenX, screenY;
    u16 i;
    u16 j;
    u16 k;

    screenX = bubbles->worldX - gCameraState.x;
    screenY = bubbles->worldY - gCameraState.y;

    timer7 = TRIG_WRAP_ANGLE(gStageData.timer * 7);
    timer21 = TRIG_WRAP_ANGLE(gStageData.timer * 21);

    // Required for match??
    timer21 %= 1024u;

    SpriteAnim_Step(s);

    for (k = 0, j = 0, i = 0; i < 8; i++, j += 0x80, k += 0x138) {
        s32 sx, sy;

        sx = (SIN(TRIG_WRAP_ANGLE(timer7 + j)));
        s->x = screenX + (sx >> 11);
        sy = (COS(TRIG_WRAP_ANGLE(timer21 + k)) * 5);
        s->y = screenY + (s16)(sy >> 14);
        SpriteDraw_Emit(s);
    }
}

void AirBubbles_SpawnBigBubble(s16 worldX, s16 worldY, u8 variant)
{
    struct TaskNode *t = Tasks_Spawn(BigAirBubble_TaskFloat, sizeof(BigAirBubbleState), 0x2100, 0, BigAirBubble_OnDestroy);
    BigAirBubbleState *bubble = TASK_PAYLOAD(t);
    SpriteInstance *s;
    void *tiles;

    bubble->qWorldX = Q(worldX);
    bubble->qWorldY = Q(worldY);

    bubble->playerRefs[0] = &gPlayers[gStageData.playerIndex];
    bubble->playerRefs[1] = &gPlayers[bubble->playerRefs[0]->identityBits.partnerIndex];

    bubble->ageTicks = 0;

    tiles = ANIM_VRAM_RESERVE(ANIMATION_AIR_BUBBLES);
    s = &bubble->s;
    s->tiles = tiles;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(12);
    s->animId = ANIMATION_AIR_BUBBLES;
    s->variant = variant;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->x = 0;
    s->y = 0;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);
}

void BigAirBubble_TaskFloat(void)
{
    BigAirBubbleState *bubble = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &bubble->s;
    u8 collected = 0;
    PlayerActor *p;
    s16 worldX, worldY;

    worldX = I(bubble->qWorldX);
    worldY = I(bubble->qWorldY);

    if (s->variant != 1) {
        if (!Water_ContainsPoint(worldX, worldY - 8, NULL)) {
            Tasks_Kill(gRunningTask);
            return;
        }
        p = bubble->playerRefs[0];

        {
            s8 playerBounds[4] = { -p->spriteOffsetX, -p->spriteOffsetY, +p->spriteOffsetX, +p->spriteOffsetY };

            if (!EntitiesManager_IsPlayerOutOfLocalPlay(p) && (p->moveState & MOVE_FLAG_IN_AIR)) {
                if (Player_CalcHitboxContact(s, 0, worldX, worldY, (HitRect8 *)&playerBounds, p, collected)) {
                    collected = 1;
                    Player_InhaleAirBubble(p);
                }
            }
        }
        // _08043C82

        if (collected == 0) {
            if (bubble->ageTicks < 5) {
                bubble->ageTicks++;

                if (bubble->ageTicks == 5) {
                    s->variant = collected;
                    s->lastVariantId = -1;
                }
            }
            // _08043CA2

            if (gStageData.stageState != STAGE_STATE_FROZEN) {
                // _08043CA2+0x8
                s8 timeVal = (gStageData.timer * 3);
                s32 qWorldY = bubble->qWorldY - Q(0.6875);
                bubble->qWorldY = qWorldY - timeVal;

                // goto _08043D14_sine
#ifndef NON_MATCHING
                // TODO: Fake-match (prevent agbcc from hoisting kTrigSineSamples before gStageData.timer)
                {
                    s32 idx = gStageData.timer * 27;
                    asm("" : "+r"(idx));
                    idx %= TRIG_STEPS_PER_TURN;
                    bubble->qWorldX += SIN_AS_Q8(idx);
                }
#else
                bubble->qWorldX += SIN_AS_Q8((gStageData.timer * 27) % TRIG_STEPS_PER_TURN);
#endif
            }
        } else {
            Tasks_Kill(gRunningTask);
            return;
        }
    } else {
        // _08043CD4

        if (!Water_ContainsPoint(worldX, worldY, NULL)) {
            Tasks_Kill(gRunningTask);
            return;
        }
        // _08043CF0

        if (gStageData.stageState != STAGE_STATE_FROZEN) {
            // _08043CA2+0x8
            s8 timeVal = (gStageData.timer * 7);
            s32 qWorldY = bubble->qWorldY - Q(0.6875);
            bubble->qWorldY = qWorldY - timeVal;

            // goto _08043D14_sine
#ifndef NON_MATCHING
            // TODO: Fake-match (prevent agbcc from hoisting kTrigSineSamples before gStageData.timer)
            {
                s32 idx = gStageData.timer * 57;
                asm("" : "+r"(idx));
                idx %= TRIG_STEPS_PER_TURN;
                bubble->qWorldX += SIN_AS_Q8(idx);
            }
#else
            bubble->qWorldX += SIN_AS_Q8((gStageData.timer * 57) % TRIG_STEPS_PER_TURN);
#endif
        }
    }
    // _08043D2A
    worldX = I(bubble->qWorldX);
    worldY = I(bubble->qWorldY);
#ifndef NON_MATCHING
    asm("" : "+r"(worldX), "+r"(worldY));
#endif
    if (!EntitiesManager_IsWorldOrScreenPtActive(worldX, worldY, worldX - gCameraState.x, worldY - gCameraState.y)) {
        Tasks_Kill(gRunningTask);
        return;
    }

    BigAirBubble_Draw();
}

void AirBubbles_OnDestroy(struct TaskNode *t)
{
    AirBubblesState *bubbles = TASK_PAYLOAD(t);
    VramHeap_Release(bubbles->s.tiles);
}

void BigAirBubble_Draw()
{
    BigAirBubbleState *bubble = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &bubble->s;

    s->x = I(bubble->qWorldX) - gCameraState.x;
    s->y = I(bubble->qWorldY) - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void BigAirBubble_OnDestroy(struct TaskNode *t)
{
    BigAirBubbleState *bubble = TASK_PAYLOAD(t);
    VramHeap_Release(bubble->s.tiles);
}
