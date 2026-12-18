#include "global.h"
#include "core.h"
#include "trig.h"
#include "malloc_vram.h"
#include "lib/m4a/m4a.h"
#include "game/sa3/stage/stage.h" // gStageData
#include "game/shared/stage/camera.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/stage/terrain_collision.h"
#include "game/sa3/bosses/eggman_escape.h"
#include "constants/animations.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

typedef struct {
    /* 0x00 */ SpriteInstance s;
    /* 0x28 */ u16 framesLeft;
    /* 0x2A */ u8 useBgAnim;
} BossPalAnim;

typedef struct {
    /* 0x00 */ u16 timer;
    /* 0x04 */ s32 worldPos[3][2];
    /* 0: sprEggman
       1: sprEggMobile
       2: sprGemerl */
    /* 0x1C */ SpriteInstanceHb3 sprites[3];
    /* 0xC4 */ NoArgCallback finishCallback;
} EggmanEscape;

typedef struct {
    /* 0x00 */ s32 qWorldX;
    /* 0x04 */ s32 qWorldY;
    /* 0x08 */ s16 qVelX;
    /* 0x0A */ s16 qVelY;
    /* 0x0C */ s16 qGravity;
    /* 0x0E */ u8 framesLeft;
    /* 0x0F */ bool8 ownsHeapTiles;
    /* 0x10 */ SpriteInstance s;
} BossParticle;

typedef struct {
    /* 0x00 */ AnimIndex animId;
    /* 0x02 */ u8 animVariant;
    /* 0x04 */ u32 tileBudget;
    /* 0x08 */ u32 vramSlotOffset;
} BossParticleKind;

void EggmanEscape_Create(s32 *positions, NoArgCallback fn);
void Gemerl_HandleCoopMessage(u8 *param0, s16 param1);
void Boss1_HandleLinkMessage(u8 *param0, s16 param1);
void Boss2_ApplySyncPacket(u8 *param0, s16 param1);
void Boss3_HandleLinkMessage(u8 *param0, s16 param1);
void Boss4_HandleCoopMessage(u8 *param0, s16 param1);
void Boss5_HandleCoopEvent(u8 *eventData, s16 senderIndex);
void Boss6_HandleLinkMessage(u8 *param0, s16 param1);
void Boss7_HandleSyncCommand(u8 *param0, s16 param1);
void BossFinal_HandleLinkMessage(u8 *packet, s16 unusedLength);
void BossExtra_HandleNetMessage(u8 *param0, s16 param1);
void BossPalAnim_TaskUpdate(void);
void BossParticle_TaskUpdate(void);
void EggmanEscape_TaskWaitThenFlee(void);
void EggmanEscape_TaskRiseDefault(void);
void EggmanEscape_TaskRiseHanging(void);
void EggmanEscape_TaskRiseHovering(void);
void EggmanEscape_TaskRiseThenFinish(void);
void EggmanEscape_TaskRiseLong(void);
void EggmanEscape_TaskFlyAway(void);
void BossParticle_OnDestroy(struct TaskNode *t);
void EggmanEscape_OnDestroy(struct TaskNode *t);

extern void MpSync_QueueCoopSyncEvent();
extern void MpSync_QueueRegroupEvent(s16 screenX, s16 screenY);
extern void BgLayer_QueueSprite(SpriteInstance *s);
extern void BgLayer_TransformSprite(SpriteInstance *s, SpriteAffineParams *transform, BgAffineParams *affine);

extern const BossParticleKind kBossParticleKinds[10];
extern const u8 kEggmanEscapeUnitScale[4];
extern const u16 kEggmanEscapeExitX[7];
extern const s16 kBossCommonPartnerRect[4];

typedef struct {
    /* 0x00 */ u16 animId;
    /* 0x02 */ u8 variant;
    /* 0x03 */ u8 tileCount;
    /* 0x04 */ u32 tiles;
} EggmanEscapeAnimEntry;

typedef struct {
    /* 0x00 */ u16 animId;
    /* 0x02 */ u8 variant;
    /* 0x03 */ u8 reserved3;
    /* 0x04 */ u32 reserved4;
    /* 0x08 */ u8 reserved8[0xC];
    /* 0x14 */ s32 reserved14;
    /* 0x18 */ s32 reserved18;
} EggmanEscapeSpriteTemplate;

typedef struct EggmanEscapeRigNode {
    /* 0x00 */ u8 reserved0;
    /* 0x01 */ u8 reserved1;
    /* 0x02 */ u8 childCount;
    /* 0x03 */ u8 reserved3;
    /* 0x04 */ u32 spriteAttrs;
    union {
        struct {
            /* 0x08 */ u16 reserved8;
            /* 0x0A */ u16 initRotation;
            /* 0x0C */ s16 initOffsetX;
            /* 0x0E */ s16 initOffsetY;
        } setup;
        struct {
            /* 0x08 */ s32 qWorldY;
            /* 0x0C */ s32 qWorldX;
        } pos;
    } layout;
    /* 0x10 */ s16 qVelX;
    /* 0x12 */ s16 qVelY;
    /* 0x14 */ SpriteInstance *spritePtr;
    /* 0x18 */ const EggmanEscapeSpriteTemplate *spriteTemplate;
    /* 0x1C */ s32 *reserved1C;
    /* 0x20 */ EggmanEscapeAnimEntry *animEntry;
    /* 0x24 */ s32 *reserved24;
    /* 0x28 */ s32 reserved28;
    /* 0x2C */ s16 rotation;
    /* 0x2E */ u16 reserved2E;
    /* 0x30 */ struct EggmanEscapeRigNode *children[0];
} EggmanEscapeRigNode;

void BossPalAnim_Create(s16 anim, s8 pattern, s16 param2, bool8 param3)
{
    BossPalAnim *strc2C = TASK_PAYLOAD(Tasks_Spawn(BossPalAnim_TaskUpdate, sizeof(BossPalAnim), 0xF000U, 0U, NULL));
    SpriteInstance *s = &strc2C->s;

    strc2C->framesLeft = param2;
    strc2C->useBgAnim = param3;

    s->tiles = 0;
    s->oamOrderBits = 0;
    s->animId = anim;
    s->variant = pattern;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(10. / 16.);
    s->paletteSlot = 0;
    s->x = 0;
    s->y = 0;
    s->frameFlags = 0x80000;
}

void EggmanEscape_Create(s32 *positions, NoArgCallback fn)
{
    s32 unusedS32;
    u8 *vram;
    u8 *unusedBytePtrA;
    u8 *unusedBytePtrB;
    u8 axisIndex;
    u8 actorIndex;
    EggmanEscape *strcC8 = TASK_PAYLOAD(Tasks_Spawn(EggmanEscape_TaskWaitThenFlee, 0xC8U, 0x2100U, 0U, EggmanEscape_OnDestroy));
    SpriteInstance *s, *s2, *s3;
    strcC8->timer = 0;
    strcC8->finishCallback = fn;

    for (actorIndex = 0; actorIndex < 3; actorIndex++) {
        for (axisIndex = 0; axisIndex < 2; axisIndex++) {
            if (actorIndex != 2) {
                strcC8->worldPos[actorIndex][axisIndex] = positions[axisIndex + 0];
            } else {
                strcC8->worldPos[actorIndex][axisIndex] = positions[axisIndex + 2];
            }
        }
    }

    vram = VramHeap_Acquire(88);

    s = (SpriteInstance *)&strcC8->sprites[0];
    s->tiles = vram;
    s->oamOrderBits = 0x4C0;
    s->animId = ANIMATION_EGGMAN_SIDE;
    s->variant = 4;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->x = positions[0];
    s->y = positions[1];
    s->frameFlags = 0x2000;
    vram += 16 * TILE_SIZE_4BPP;

    s2 = (SpriteInstance *)&strcC8->sprites[1];
    s2->tiles = vram;
    s2->oamOrderBits = 0x500;
    s2->animId = ANIMATION_NEO_EGGMOBILE;
    s2->variant = 0;
    s2->qFrameTimer = 0;
    s2->lastVariantId = -1;
    s2->playbackRate = 0x10;
    s2->paletteSlot = 9;
    s2->x = positions[0];
    s2->y = positions[1];
    s2->frameFlags = 0x2000;
    vram += 36 * TILE_SIZE_4BPP;

    s = (SpriteInstance *)&strcC8->sprites[2];
    s->tiles = vram;
    s->oamOrderBits = 0x480;
    s->animId = ANIMATION_GEMERL_IDLE;
    s->variant = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->x = positions[0];
    s->y = positions[1];
    s->frameFlags = 0x2000;
}

void EggescRig_LayoutNodes(EggmanEscapeRigNode **nodes, u8 nodeCount, PointS32 *screenPos, s16 *scale, s16 rotation, u8 *counter)
{
    s16 localScale[2];
    PointS32 localPos;
    s16 localRot;
    s16 i;

    for (i = nodeCount - 1; i >= 0; i--) {
        EggmanEscapeRigNode *data = nodes[i];
        u8 j;

        DmaCopy32(3, &data->qVelX, localScale, 4);

        if (rotation != 0) {
            localPos.x = ((COS(rotation) * data->layout.setup.initOffsetX) >> 6) - ((SIN(rotation) * data->layout.setup.initOffsetY) >> 6);
            localPos.y = ((SIN(rotation) * data->layout.setup.initOffsetX) >> 6) + ((COS(rotation) * data->layout.setup.initOffsetY) >> 6);
        } else {
            localPos.x = Q(data->layout.setup.initOffsetX);
            localPos.y = Q(data->layout.setup.initOffsetY);
        }

        if ((scale[0] != Q(1)) || (scale[1] != Q(1))) {
            localPos.x = (scale[0] * localPos.x) >> 8;
            localPos.y = (scale[1] * localPos.y) >> 8;
            j = 0;
            do {
                localScale[j] = (scale[j] * localScale[j]) >> 8;
                j++;
            } while (j <= 1);
        }

        localPos.x += screenPos->x;
        localPos.y += screenPos->y;
        {
            s32 t = rotation + data->layout.setup.initRotation;
            localRot = t & 0x3FF;
        }
        data->rotation = localRot;

        if (data->childCount != 0) {
            EggescRig_LayoutNodes(data->children, data->childCount, &localPos, localScale, localRot, counter);
        }

        (*counter)++;
        data->layout.pos.qWorldX = localPos.x + Q(gCameraState.x);
        data->layout.pos.qWorldY = localPos.y + Q(gCameraState.y);

        if ((i + *counter) & 2) {
            data->qVelX = COS(localRot) >> 4;
        } else {
            data->qVelX = -COS(localRot) >> 4;
        }

        if ((i + *counter) & 4) {
            data->qVelY = SIN(localRot) >> 4;
        } else {
            data->qVelY = -SIN(localRot) >> 4;
        }
    }
}

void EggescRig_StepNodes(EggmanEscapeRigNode **nodes, u8 nodeCount, u8 shouldDraw, u8 *particleVram)
{
    s16 localScale[2];
    SpriteAffineParams transform;
    s16 localRot;
    s16 i;

    memcpy(localScale, kEggmanEscapeUnitScale, sizeof(localScale));
    *(u16 *)&localRot = 4;

    i = nodeCount - 1;
    while (i >= 0) {
            EggmanEscapeRigNode *node = nodes[i];
            s32 qX = node->layout.pos.qWorldX;
            s32 qY = node->layout.pos.qWorldY;
            s32 res;
            s32 screenX;
            s32 camX;
            SpriteInstance *s;

            node->qVelY += 0x40;
            qX += node->qVelX;
            qY += node->qVelY;

            res = Terrain_MeasureTileDistanceAngle(I(qY), I(qX), 1, 8, NULL, Terrain_ProbeTileAngleAlongY);
            if ((res < 0) && (node->qVelY > 0)) {
                node->qVelY = (node->qVelY - (node->qVelY << 6)) >> 6;
                node->qVelX = ((node->qVelX << 6) - node->qVelX) >> 6;
                qY += Q(res + 1);
            }

            camX = gCameraState.x;
#ifndef NON_MATCHING // TODO: Fake-match
            asm("" : "+r"(qX));
#endif
            screenX = I(qX);
            if (((camX > screenX) && (node->qVelX < 0)) || (((camX + DISPLAY_WIDTH) < screenX) && (node->qVelX > 0))) {
                node->qVelX *= -1;
            }

            node->layout.pos.qWorldX = qX;
#ifndef NON_MATCHING // TODO: Fake-match
            asm("" :: "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX));
            asm("" :: "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX));
            asm("" :: "r"(qY), "r"(qY), "r"(qY), "r"(qY), "r"(qY), "r"(qY), "r"(qY), "r"(qY), "r"(qY), "r"(qY));
#endif
            node->layout.pos.qWorldY = qY;

            if (((gStageData.timer + (i * 8)) & 0x1F) == 0) {
                BossParticle_Create(6, screenX, I(qY), 0, 0, 0x14, 0, particleVram);
            }

            qX -= Q(gCameraState.x);
            qY -= Q(gCameraState.y);

            if (node->childCount != 0) {
                EggescRig_StepNodes(node->children, node->childCount, shouldDraw, particleVram);
            }

            if (node->rotation != 0) {
#ifndef NON_MATCHING // TODO: Fake-match
                *(u16 *)&localRot = *(volatile u16 *)&node->rotation;
#else
                s32 v = node->rotation;
                *(u16 *)&localRot = v;
#endif
            }

            s = node->spritePtr;
            if (s != NULL) {
                const u32 *templateFlags = (const u32 *)node->spriteTemplate;
                if (!(*templateFlags & 4) || !(s->frameFlags & FRAME_BIT_MASK_ANIM_OVER)) {
                    u32 flags = s->frameFlags & ~FRAME_BIT_MASK_PRIORITY;
                    s->frameFlags = flags;
                    s->frameFlags = flags | ((((node->spriteAttrs & 0xC00000) >> 22) + ((*templateFlags & 0xC00000) >> 22)) << 12);
                    s->oamOrderBits = ((((node->spriteAttrs & 0x3FE000) >> 13) + ((*templateFlags & 0x3FE000) >> 13)) << 6);

                    if ((*(const u32 *)node->spriteTemplate & 8)
                        && ((localRot != 0) || ((FRAME_BIT_GET(node->spritePtr, BG_ID) > 1) && (gDisplayControl & 3)))) {
                        SpriteInstance *s2 = node->spritePtr;
                        u32 ff = s2->frameFlags & ~FRAME_BIT_MASK_ROT_SCALE;
                        s2->frameFlags = ff;
                        s2->frameFlags = ff | (FRAME_BIT_MASK_ROT_SCALE_ENABLE | gAffineSlotNext);
                        gAffineSlotNext++;
                        node->spritePtr->frameFlags |= FRAME_BIT_MASK_ROT_SCALE_DOUBLE_SIZE;

                        transform.rotation = localRot;
                        transform.qScaleX = localScale[0];
                        transform.qScaleY = localScale[1];
                        transform.x = I(qX);
                        transform.y = I(qY);

                        if (node->animEntry->tiles & 0xF0000000) {
                            SpriteInstance *spr = node->spritePtr;
                            BgLayer_TransformSprite(spr, &transform, &gBgAffineParams[(spr->frameFlags >> 15) - 2]);
                        } else {
                            SpriteXform_Apply(node->spritePtr, &transform);
                        }
                    } else {
                        SpriteInstance *s2;
                        node->spritePtr->x = I(qX);
                        node->spritePtr->y = I(qY);
                        s2 = node->spritePtr;
                        s2->frameFlags &= ~FRAME_BIT_MASK_ROT_SCALE_ENABLE;
                        if (node->spriteAttrs & 1) {
                            s2->frameFlags |= FRAME_BIT_MASK_X_FLIP;
                        }
                        if (node->spriteAttrs & 2) {
                            node->spritePtr->frameFlags |= FRAME_BIT_MASK_Y_FLIP;
                        }
                    }

                    if (shouldDraw != 0) {
                        if (node->spritePtr->frameFlags & FRAME_BIT_MASK_BG_ID) {
                            BgLayer_QueueSprite(node->spritePtr);
                        } else {
                            SpriteDraw_Emit(node->spritePtr);
                        }
                    }
                }
            }
        i--;
    }
}

void EggescRig_StepNodesBounded(EggmanEscapeRigNode **nodes, u8 nodeCount, u8 shouldDraw, u8 *particleVram)
{
    s16 localScale[2];
    SpriteAffineParams transform;
    s16 localRot;
    s16 i;

    memcpy(localScale, kEggmanEscapeUnitScale, sizeof(localScale));
    *(u16 *)&localRot = 4;

    i = nodeCount - 1;
    while (i >= 0) {
            EggmanEscapeRigNode *node = nodes[i];
            s32 qX = node->layout.pos.qWorldX;
            s32 qY = node->layout.pos.qWorldY;
            s32 res;
            s32 screenX;
            s32 camX;
            SpriteInstance *s;

            node->qVelY += 0x40;
            qX += node->qVelX;
            qY += node->qVelY;

            if (node->qVelY < -0x400) {
                node->qVelY += 0x400;
            }

            res = Terrain_MeasureTileDistanceAngle(I(qY), I(qX), 1, 8, NULL, Terrain_ProbeTileAngleAlongY);
            if ((res < 0) && (node->qVelY > 0)) {
                node->qVelY = (node->qVelY - (node->qVelY << 6)) >> 6;
                node->qVelX = ((node->qVelX << 6) - node->qVelX) >> 6;
                qY += Q(res + 1);
            }

            camX = gCameraState.x;
#ifndef NON_MATCHING // TODO: Fake-match
            {
                s32 camLeft = camX + 16;
                asm("" : "+r"(qX), "+r"(camLeft));
                screenX = I(qX);
                if (((camLeft > screenX) && (node->qVelX < 0)) || (((camX + (DISPLAY_WIDTH - 16)) < screenX) && (node->qVelX > 0))) {
                    node->qVelX *= -1;
                }
            }
#else
            screenX = I(qX);
            if ((((camX + 16) > screenX) && (node->qVelX < 0)) || (((camX + (DISPLAY_WIDTH - 16)) < screenX) && (node->qVelX > 0))) {
                node->qVelX *= -1;
            }
#endif

            node->layout.pos.qWorldX = qX;
#ifndef NON_MATCHING // TODO: Fake-match
            asm("" :: "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX));
            asm("" :: "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX), "r"(qX));
            asm("" :: "r"(qY), "r"(qY), "r"(qY), "r"(qY), "r"(qY), "r"(qY), "r"(qY), "r"(qY), "r"(qY), "r"(qY));
#endif
            node->layout.pos.qWorldY = qY;

            if (((gStageData.timer + (i * 8)) & 0x1F) == 0) {
                BossParticle_Create(6, screenX, I(qY), 0, 0, 0x14, 0, particleVram);
            }

            qX -= Q(gCameraState.x);
            qY -= Q(gCameraState.y);

            if (node->childCount != 0) {
                EggescRig_StepNodes(node->children, node->childCount, shouldDraw, particleVram);
            }

            if (node->rotation != 0) {
#ifndef NON_MATCHING // TODO: Fake-match
                *(u16 *)&localRot = *(volatile u16 *)&node->rotation;
#else
                s32 v = node->rotation;
                *(u16 *)&localRot = v;
#endif
            }

            s = node->spritePtr;
            if (s != NULL) {
                const u32 *templateFlags = (const u32 *)node->spriteTemplate;
                if (!(*templateFlags & 4) || !(s->frameFlags & FRAME_BIT_MASK_ANIM_OVER)) {
                    u32 flags = s->frameFlags & ~FRAME_BIT_MASK_PRIORITY;
                    s->frameFlags = flags;
                    s->frameFlags = flags | ((((node->spriteAttrs & 0xC00000) >> 22) + ((*templateFlags & 0xC00000) >> 22)) << 12);
                    s->oamOrderBits = ((((node->spriteAttrs & 0x3FE000) >> 13) + ((*templateFlags & 0x3FE000) >> 13)) << 6);

                    if ((*(const u32 *)node->spriteTemplate & 8)
                        && ((localRot != 0) || ((FRAME_BIT_GET(node->spritePtr, BG_ID) > 1) && (gDisplayControl & 3)))) {
                        SpriteInstance *s2 = node->spritePtr;
                        u32 ff = s2->frameFlags & ~FRAME_BIT_MASK_ROT_SCALE;
                        s2->frameFlags = ff;
                        s2->frameFlags = ff | (FRAME_BIT_MASK_ROT_SCALE_ENABLE | gAffineSlotNext);
                        gAffineSlotNext++;
                        node->spritePtr->frameFlags |= FRAME_BIT_MASK_ROT_SCALE_DOUBLE_SIZE;

                        transform.rotation = localRot;
                        transform.qScaleX = localScale[0];
                        transform.qScaleY = localScale[1];
                        transform.x = I(qX);
                        transform.y = I(qY);

                        if (node->animEntry->tiles & 0xF0000000) {
                            SpriteInstance *spr = node->spritePtr;
                            BgLayer_TransformSprite(spr, &transform, &gBgAffineParams[(spr->frameFlags >> 15) - 2]);
                        } else {
                            SpriteXform_Apply(node->spritePtr, &transform);
                        }
                    } else {
                        SpriteInstance *s2;
                        node->spritePtr->x = I(qX);
                        node->spritePtr->y = I(qY);
                        s2 = node->spritePtr;
                        s2->frameFlags &= ~FRAME_BIT_MASK_ROT_SCALE_ENABLE;
                        if (node->spriteAttrs & 1) {
                            s2->frameFlags |= FRAME_BIT_MASK_X_FLIP;
                        }
                        if (node->spriteAttrs & 2) {
                            node->spritePtr->frameFlags |= FRAME_BIT_MASK_Y_FLIP;
                        }
                    }

                    if (shouldDraw != 0) {
                        if (node->spritePtr->frameFlags & FRAME_BIT_MASK_BG_ID) {
                            BgLayer_QueueSprite(node->spritePtr);
                        } else {
                            SpriteDraw_Emit(node->spritePtr);
                        }
                    }
                }
            }
        i--;
    }
}

struct TaskNode *BossParticle_Create(u8 stateIndex, s16 x, s16 y, s16 speed, u16 angle, u8 lifetime, s16 gravity, u8 *vram)
{
    TaskNode *unusedTaskA;
    TaskNode *unusedTaskB;
    s16 unusedS16;
    s32 unusedS32A;
    s32 unusedS32B;
    u8 *vramTarget;
    void *unusedPtr;
    struct TaskNode *t = Tasks_Spawn(BossParticle_TaskUpdate, sizeof(BossParticle), 0x2100U, 0U, BossParticle_OnDestroy);
    BossParticle *strc38 = TASK_PAYLOAD(t);
    SpriteInstance *s = &strc38->s;
    strc38->framesLeft = lifetime;
    strc38->qVelX = ((COS(angle % TRIG_STEPS_PER_TURN) * speed) >> 14);
    strc38->qVelY = ((SIN(angle % TRIG_STEPS_PER_TURN) * speed) >> 14);
    strc38->qGravity = gravity;

    if (vram != NULL) {
        strc38->ownsHeapTiles = FALSE;
        vramTarget = (vram + kBossParticleKinds[stateIndex].vramSlotOffset);
    } else {
        strc38->ownsHeapTiles = TRUE;
        vramTarget = VramHeap_Acquire(kBossParticleKinds[stateIndex].tileBudget);
    }
    s->tiles = vramTarget;
    s->oamOrderBits = 0x200;
    s->animId = kBossParticleKinds[stateIndex].animId;
    s->variant = kBossParticleKinds[stateIndex].animVariant;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->x = 0;
    s->y = 0;
    s->frameFlags = 0x1000;

    strc38->qWorldX = Q(x);
    strc38->qWorldY = Q(y);

    return t;
}

void BossParticle_TaskUpdate(void)
{
    s32 unusedS32;
    BossParticle *strc38 = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc38->s;

    if (strc38->framesLeft == 0) {
        Tasks_Kill(gRunningTask);
        return;
    }

    strc38->framesLeft--;
    strc38->qVelY += strc38->qGravity;
    strc38->qWorldX += strc38->qVelX;
    strc38->qWorldY += strc38->qVelY;

    s->x = I(strc38->qWorldX) - gCameraState.x;
    s->y = I(strc38->qWorldY) - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void EggmanEscape_TaskWaitThenFlee(void)
{
    SpriteInstance *s;
    u8 i;

    EggmanEscape *strcC8 = TASK_PAYLOAD(gRunningTask);

    for (i = 0; i < ARRAY_COUNT(strcC8->sprites); i++) {
        s = (SpriteInstance *)&strcC8->sprites[i];
        s->x = strcC8->worldPos[i][0] - gCameraState.x;
        s->y = strcC8->worldPos[i][1] - gCameraState.y;
    }

    if (++strcC8->timer > 150) {
        strcC8->timer = 0;

        switch (gStageData.zone) {
            case ZONE_INDEX_1: {
                s = (SpriteInstance *)&strcC8->sprites[2];
                s->animId = ANIMATION_GEMERL_HOVER_AWAY;
                s->variant = 0;
                s->lastVariantId = -1;
                gRunningTask->entryFn = EggmanEscape_TaskRiseHovering;
            } break;

            case ZONE_INDEX_3: {
                s = (SpriteInstance *)&strcC8->sprites[2];
                s->animId = ANIMATION_GEMERL_HANGING;
                s->variant = 0;
                s->lastVariantId = -1;
                s->frameFlags |= 0x400;

                gRunningTask->entryFn = EggmanEscape_TaskRiseHanging;
            } break;

            case ZONE_INDEX_5: {
                s = (SpriteInstance *)&strcC8->sprites[0];
                s->oamOrderBits = 0x2C0;
                s->frameFlags = 0;

                s = (SpriteInstance *)&strcC8->sprites[1];
                s->oamOrderBits = 0x300;
                s->frameFlags = 0;

                s = (SpriteInstance *)&strcC8->sprites[2];
                s->animId = ANIMATION_GEMERL_HOVER_AWAY;
                s->variant = 0;
                s->lastVariantId = -1;
                s->oamOrderBits = 0x280;
                s->frameFlags = 0;

                gRunningTask->entryFn = EggmanEscape_TaskRiseThenFinish;
            } break;

            case ZONE_INDEX_4: {
                s = (SpriteInstance *)&strcC8->sprites[0];
                s->oamOrderBits = 0x2C0;
                s->frameFlags = 0;

                s = (SpriteInstance *)&strcC8->sprites[1];
                s->oamOrderBits = 0x300;
                s->frameFlags = 0;

                s = (SpriteInstance *)&strcC8->sprites[2];
                s->animId = ANIMATION_GEMERL_HOVER_AWAY;
                s->variant = 0;
                s->lastVariantId = -1;
                s->oamOrderBits = 0x280;
                s->frameFlags = 0;

                gRunningTask->entryFn = EggmanEscape_TaskRiseLong;
            } break;

            case ZONE_INDEX_0:
            case ZONE_INDEX_2:
            case ZONE_INDEX_6:
            case ZONE_INDEX_FINALE:
            case ZONE_INDEX_EXTRA:
            default: {
                gRunningTask->entryFn = EggmanEscape_TaskRiseDefault;
            } break;
        }
    }

    for (i = 0; i < ARRAY_COUNT(strcC8->sprites); i++) {
        s = (SpriteInstance *)&strcC8->sprites[i];
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void EggmanEscape_TaskRiseDefault(void)
{
    SpriteInstance *s;
    s32 *unusedPtrA;
    s32 *unusedPtrB;
    s32 unusedS32;
    u16 unusedU16;
    EggmanEscape *strcC8 = TASK_PAYLOAD(gRunningTask);
    u8 spriteIndex;

    for (spriteIndex = 0; spriteIndex < 3; spriteIndex++) {
        if (spriteIndex != 2) {
            strcC8->worldPos[spriteIndex][1] -= 1;
        }

        s = (SpriteInstance *)&strcC8->sprites[spriteIndex];
        s->x = strcC8->worldPos[spriteIndex][0] - gCameraState.x;
        s->y = strcC8->worldPos[spriteIndex][1] - gCameraState.y;
    }

    if (++strcC8->timer > 0x32U) {
        s = (SpriteInstance *)&strcC8->sprites[0];
        s->variant = 8;
        s->lastVariantId = -1;
        s->frameFlags |= 0x400;
        s = (SpriteInstance *)&strcC8->sprites[1];
        s->frameFlags |= 0x400;
        s = (SpriteInstance *)&strcC8->sprites[2];
        s->animId = ANIMATION_GEMERL_HOVER_AWAY;
        s->variant = 0;
        s->lastVariantId = -1;
        s->frameFlags |= 0x400;
        strcC8->timer = 0;
        gRunningTask->entryFn = EggmanEscape_TaskFlyAway;
    }

    for (spriteIndex = 0; spriteIndex < 3; spriteIndex++) {
        s = (SpriteInstance *)&strcC8->sprites[spriteIndex];
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void EggmanEscape_TaskRiseHanging(void)
{
    SpriteInstance *s;
    s32 *unusedPtr;
    s32 unusedS32;
    u16 unusedU16;
    EggmanEscape *strcC8 = TASK_PAYLOAD(gRunningTask);
    u8 i;
    for (i = 0; i < 3; i++) {
        strcC8->worldPos[i][1]--;
        s = (SpriteInstance *)&strcC8->sprites[i];
        s->x = strcC8->worldPos[i][0] - gCameraState.x;
        s->y = strcC8->worldPos[i][1] - gCameraState.y;
    }

    if (++strcC8->timer > 140) {
        s = (SpriteInstance *)&strcC8->sprites[0];
        s->variant = 8;
        s->lastVariantId = -1;
        s->frameFlags |= 0x400;
        s = (SpriteInstance *)&strcC8->sprites[1];
        s->frameFlags |= 0x400;
        s = (SpriteInstance *)&strcC8->sprites[2];
        s->frameFlags &= ~0x400;
        strcC8->timer = 0;
        gRunningTask->entryFn = EggmanEscape_TaskFlyAway;
    }

    for (i = 0; i < 3; i++) {
        s = (SpriteInstance *)&strcC8->sprites[i];
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void EggmanEscape_TaskRiseHovering(void)
{
    SpriteInstance *s;
    s32 *unusedPtr;
    s32 unusedS32;
    u16 unusedU16;
    EggmanEscape *strcC8 = TASK_PAYLOAD(gRunningTask);
    u8 i;
    for (i = 0; i < 3; i++) {
        strcC8->worldPos[i][1]--;
        s = (SpriteInstance *)&strcC8->sprites[i];
        s->x = strcC8->worldPos[i][0] - gCameraState.x;
        s->y = strcC8->worldPos[i][1] - gCameraState.y;
    }

    if (++strcC8->timer > 100) {
        s = (SpriteInstance *)&strcC8->sprites[0];
        s->variant = 8;
        s->lastVariantId = -1;
        s->frameFlags |= 0x400;
        s = (SpriteInstance *)&strcC8->sprites[1];
        s->frameFlags |= 0x400;
        s = (SpriteInstance *)&strcC8->sprites[2];
        s->animId = ANIMATION_GEMERL_HOVER_AWAY;
        s->variant = 0;
        s->lastVariantId = -1;
        s->frameFlags |= 0x400;
        strcC8->timer = 0;
        gRunningTask->entryFn = EggmanEscape_TaskFlyAway;
    }

    for (i = 0; i < 3; i++) {
        s = (SpriteInstance *)&strcC8->sprites[i];
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void EggmanEscape_TaskRiseThenFinish(void)
{
    SpriteInstance *s;
    u8 i;
    EggmanEscape *strcC8 = TASK_PAYLOAD(gRunningTask);

    for (i = 0; i < ARRAY_COUNT(strcC8->sprites); i++) {
        strcC8->worldPos[i][1] -= 1;
        s = (SpriteInstance *)&strcC8->sprites[i];
        s->x = strcC8->worldPos[i][0] - gCameraState.x;
        s->y = strcC8->worldPos[i][1] - gCameraState.y;
    }

    if (++strcC8->timer > 0x0190) {
        if (strcC8->finishCallback != NULL) {
            strcC8->finishCallback();
        }

        Tasks_Kill(gRunningTask);
        return;
    }

    if (strcC8->timer == 160) {
        m4aSongNumStart(SFX_VOICE_EGGMAN_YOURE_GOING_TO_PAY_FOR_THIS);
    }

    for (i = 0; i < ARRAY_COUNT(strcC8->sprites); i++) {
        s = (SpriteInstance *)&strcC8->sprites[i];
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void EggmanEscape_TaskRiseLong(void)
{
    SpriteInstance *s;
    s32 *unusedPtr;
    s32 unusedS32;
    u16 unusedU16;
    EggmanEscape *strcC8 = TASK_PAYLOAD(gRunningTask);
    u8 i;
    for (i = 0; i < 3; i++) {
        strcC8->worldPos[i][1]--;
        s = (SpriteInstance *)&strcC8->sprites[i];
        s->x = strcC8->worldPos[i][0] - gCameraState.x;
        s->y = strcC8->worldPos[i][1] - gCameraState.y;
    }

    if (++strcC8->timer > 0xB4U) {
        s = (SpriteInstance *)&strcC8->sprites[0];
        s->variant = 8;
        s->lastVariantId = -1;
        s->frameFlags |= 0x400;
        s = (SpriteInstance *)&strcC8->sprites[1];
        s->frameFlags |= 0x400;
        s = (SpriteInstance *)&strcC8->sprites[2];
        s->animId = ANIMATION_GEMERL_HOVER_AWAY;
        s->variant = 0;
        s->lastVariantId = -1;
        s->frameFlags |= 0x400;
        strcC8->timer = 0;
        gRunningTask->entryFn = EggmanEscape_TaskFlyAway;
    }

    for (i = 0; i < 3; i++) {
        s = (SpriteInstance *)&strcC8->sprites[i];
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void EggmanEscape_TaskFlyAway(void)
{
    s32 *unusedPtrA;
    SpriteInstance *s;
    s16 unusedS16;
    s32 *unusedPtrB;
    s32 unusedS32A;
    s32 unusedS32B;
    u8 i;
    bool32 allPastExit = 1;
    EggmanEscape *strcC8 = TASK_PAYLOAD(gRunningTask);

    if (strcC8->timer == 0) {
        m4aSongNumStart(SFX_VOICE_EGGMAN_YOURE_GOING_TO_PAY_FOR_THIS);
        strcC8->timer = 1;
    }
    for (i = 0; i < 3; i++) {
        strcC8->worldPos[i][0]++;
        s = (SpriteInstance *)&strcC8->sprites[i];
        s->x = strcC8->worldPos[i][0] - gCameraState.x;
        s->y = strcC8->worldPos[i][1] - gCameraState.y;
        if (gStageData.zone == 1) {
            if (s->x < 0x140) {
                allPastExit = 0;
            }
        } else if ((s->x + gCameraState.x) < kEggmanEscapeExitX[gStageData.zone]) {
            allPastExit = 0;
        }
    }

    if (allPastExit != 0) {
        if (strcC8->finishCallback != NULL) {
            strcC8->finishCallback();
        }
        Tasks_Kill(gRunningTask);
        return;
    }
    for (i = 0; i < 3; i++) {
        s = (SpriteInstance *)&strcC8->sprites[i];
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

u8 BossCommon_BeginCoopRegroup(void)
{

    if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
        if (gStageData.coopRegroupState == 0) {
            PlayerActor *p = &gPlayers[gStageData.playerIndex];
            gStageData.coopSyncCounter = gStageData.coopRegroupState;
            gStageData.coopRegroupState = 1;
            MpSync_QueueRegroupEvent(gCameraState.x, gCameraState.y);
            if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
                PlayerTag_AbortCharge(p);
                Player_EnterIdle(p);
            }
        }
        gStageData.coopSyncCounter = 0;
        return 1U;
    }
    return 0U;
}

u8 BossCommon_PollCoopRegroup(void)
{
    u8 regroupReady = 0;

    if ((u32)(u8)(gStageData.stageState - 6) <= 2U) {
        return 0U;
    }
    if (gStageData.playerIndex == 0) {
        switch (gStageData.coopSyncCounter) {
            case 0: {
                MpSync_QueueCoopSyncEvent();
                gStageData.coopSyncCounter = 2;
            } break;

            case 1: {
                regroupReady = 1;
                gStageData.coopSyncCounter = gStageData.playerIndex;
                gStageData.coopRegroupState = gStageData.playerIndex;
            } break;

            default: {
                gStageData.coopSyncCounter = (gStageData.coopSyncCounter + 1) & 7;
            } break;
        }
    } else if (gStageData.coopSyncCounter != 0) {
        regroupReady = 1;
        gStageData.coopSyncCounter = 0;
        gStageData.coopRegroupState = 0;
        MpSync_QueueCoopSyncEvent();
    }
    return regroupReady;
}

void BossCommon_DispatchCoopEvent(u8 *param0, s16 param1)
{
    switch (gStageData.zone) {
        case 0:
            if (!(0x80 & param0[2])) {
                Boss1_HandleLinkMessage(param0, param1);
                break;
            }

            Gemerl_HandleCoopMessage(param0, param1);
            break;
        case 1:
            if (!(0x80 & param0[2])) {
                Boss2_ApplySyncPacket(param0, param1);
                return;
            }
            Gemerl_HandleCoopMessage(param0, param1);
            break;
        case 2:
            Boss3_HandleLinkMessage(param0, param1);
            return;
        case 3:
            if (!(0x80 & param0[2])) {
                Boss4_HandleCoopMessage(param0, param1);
            } else {
                Gemerl_HandleCoopMessage(param0, param1);
            }
            break;
        case 4:
            Boss5_HandleCoopEvent(param0, param1);
            return;
        case 5:
            if (!(0x80 & param0[2])) {
                Boss6_HandleLinkMessage(param0, param1);
            } else {
                Gemerl_HandleCoopMessage(param0, param1);
            }
            break;
        case 6:
            Boss7_HandleSyncCommand(param0, param1);
            break;
        case 7:
            if (0x80 & param0[2]) {
                Gemerl_HandleCoopMessage(param0, param1);
            } else {
                BossFinal_HandleLinkMessage(param0, param1);
            }
            break;
        case 8:
            BossExtra_HandleNetMessage(param0, param1);
            break;

        default:
            break;
    }
}

// TODO: Rename for consistency with collision modules?
bool32 BossCommon_IsCheeseColliding(SpriteInstance *s)
{
    bool32 isColliding = 0;
    CheeseFollower *cheese = TASK_PAYLOAD(gStageData.cheeseTask);
    SpriteInstance *sprCheese = (SpriteInstance *)&cheese->s;

    if ((s->hitboxSlots[0].index != -1) && (sprCheese->hitboxSlots[1].index != -1)) {
        if (DBOX_OVERLAP(s->x, s->y, s->hitboxSlots[0].bounds, sprCheese->x, sprCheese->y, sprCheese->hitboxSlots[1].bounds)) {
            isColliding = 1;
        }
    }

    return isColliding;
}

bool32 BossCommon_RecallPartner(void)
{
    s16 unusedS16A;
    s16 unusedS16B;
    s32 unusedS32A;
    s32 unusedS32B;
    s32 unusedS32C;
    s32 unusedS32D;
    s16 screenRect[4]; // = { 8, 8, 224, 144 };
    memcpy(screenRect, &kBossCommonPartnerRect, sizeof(screenRect));

    if (ACTIVE_PLAY_MODE == PLAY_MODE_SOLO) {
        PlayerActor *player = &gPlayers[PLAYER_SLOT_A];
        PlayerActor *partner = &gPlayers[PLAYER_SLOT_B];

        if (!(player->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) && !(MOVE_FLAG_TAG_SUMMONED & partner->moveState)
            && ((MOVE_FLAG_DEAD & partner->moveState) || ((gCameraState.x + screenRect[0] > I(partner->qWorldX)))
                || ((gCameraState.x + screenRect[0] + (screenRect[2] - screenRect[0])) < I(partner->qWorldX)) || ((gCameraState.y + screenRect[1] > I(partner->qWorldY)))
                || ((gCameraState.y + screenRect[1] + (screenRect[3] - screenRect[1])) < I(partner->qWorldY)))) {
            partner->moveState &= ~MOVE_FLAG_DEAD;
            PlayerState_AssignHandler(partner, Player_EnterIdle);
            partner->qWorldX = player->qWorldX;
            partner->qWorldY = player->qWorldY;
            partner->layer = player->layer;
            return 1;
        }
    }
    return 0;
}

void BossCommon_ReleasePlayers(void)
{
    u8 i;

    gCameraState.maxX += 480;
    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_B(i);
        p->moveState &= ~MOVE_FLAG_IGNORE_INPUT;
    }
}

typedef struct {
    u8 reserved0[0x30];
    EggescRigHeader rigHeader;
} EggescRigBlock;

void *EggescRig_FindNodeByAnim(EggescRigHeader **arr, u8 arrCount, AnimIndex anim, u8 pattern, u8 *remaining)
{
    u8 i;
    SpriteInstance *s;
    EggescRigHeader *node;
    void *result = NULL;

    if (*remaining == 0) {
        return NULL;
    }

    for (i = 0; i < arrCount; i++) {
        node = arr[i];

        if (result != NULL) {
            break;
        }

        s = (SpriteInstance *)node->spriteRef;
        if (s->animId != anim) {
            if (node->childCount != 0) {
                result = EggescRig_FindNodeByAnim((void *)(node + 1), node->childCount, anim, pattern, remaining);
                if (result != NULL) {
                    return result;
                }
            }
        } else if ((s->variant != pattern) || (--*remaining != 0)) {
            if (node->childCount != 0) {
                result = EggescRig_FindNodeByAnim((void *)(node + 1), node->childCount, anim, pattern, remaining);
                if (result != NULL) {
                    return result;
                }
            }
        } else {
            result = node;
        }
    }

    return result;
}

void BossCommon_PlayEggmanHitVoice(void)
{
    if (LCG_NEXT_U32() & 1) {
        m4aSongNumStart(SFX_VOICE_EGGMAN_OW);
    } else {
        m4aSongNumStart(SFX_VOICE_EGGMAN_YOU_LITTLE);
    }
}

void BossCommon_ResetCoopSync(void)
{
    gStageData.coopSyncCounter = 0;
    gStageData.coopRegroupState = 0;
}

void BossCommon_SeedCoopRandom(void)
{
    if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
        u32 zone = gStageData.zone;
        // NOTE: (zone * 1001) does not match, results in a mul instead!
        u32 fixedRng = (zone * 1000) + zone;
        gRngState = fixedRng;
    }
}

void BossParticle_OnDestroy(TaskNode *t)
{
    BossParticle *strc = TASK_PAYLOAD(t);

    if (strc->ownsHeapTiles) {
        VramHeap_Release(strc->s.tiles);
    }
}

void EggmanEscape_OnDestroy(TaskNode *t)
{
    EggmanEscape *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->sprites[0].tiles);
}

void BossPalAnim_TaskUpdate(void)
{
    BossPalAnim *strc2C = TASK_PAYLOAD(gRunningTask);
    s32 unusedS32;
    u16 unusedU16;

    if (--strc2C->framesLeft == 0) {
        Tasks_Kill(gRunningTask);
        return;
    }
    if (strc2C->useBgAnim != 0) {
        BgAnim_StepSprite(&strc2C->s);
        gCoreFlags |= 1;
    } else {
        SpriteAnim_Step(&strc2C->s);
        gCoreFlags |= 2;
    }
}
