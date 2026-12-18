#include "global.h"
#include "trig.h"
#include "game/interactables/platform_shared.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/sa3/stage/stage.h"

u16 PlatformShared_ComputePhase(u8 kind, s32 worldX, s32 worldY, EntityPlacement *me)
{
    s32 pathStart;
    s32 worldPos;
    s32 halfExtent;
    s16 qRelativePos;
    bool32 isVertical;
    u16 i;

    // TODO(Jace): This was likely not written this way, and might actually be a bug?
    //             I don't think EntityPlacement structs are always aligned in memory.
    u32 data = *((u32 *)&me->params.rawParams[1]);
    if (data & 0x00FFFF00) {
        if (me->params.rawParams[3] < me->params.rawParams[2]) {
            halfExtent = (me->params.rawParams[2] * (TILE_WIDTH / 2));
            worldPos = worldX;
            pathStart = worldX + (me->params.signedParams[0] * TILE_WIDTH);
            isVertical = FALSE;
        } else {
            halfExtent = (me->params.rawParams[3] * (TILE_WIDTH / 2));
            worldPos = worldY;
            pathStart = worldY + (me->params.signedParams[1] * TILE_WIDTH);
            isVertical = TRUE;
        }

        qRelativePos = ((worldPos - (pathStart + halfExtent)) << 14) / halfExtent;
        if (qRelativePos >= 0) {
            for (i = 0; (i < Q(1)) && (qRelativePos > SIN(i));) {
                i += 4;
            }

            switch (kind) {
                case 0: {
                    return Q(2) - i;
                } break;

                case 1: {
                    if (isVertical) {
                        return i;
                    } else {
                        return Q(2) - i;
                    }
                } break;

                case 2: {
                    if (!isVertical) {
                        return i;
                    } else {
                        return Q(2) - i;
                    }
                } break;

                default: {
                    return i;
                }
            }

        } else {
            for (i = Q(2); (i < Q(3)) && (qRelativePos < SIN(i));) {
                i += 4;
            }

            switch (kind) {
                case 0: {
                    return i;
                } break;

                case 1: {
                    if (!isVertical) {
                        return i;
                    } else {
                        return Q(6) - i;
                    }
                } break;

                case 2: {
                    if (isVertical) {
                        return i;
                    } else {
                        return Q(6) - i;
                    }
                } break;

                case 3: {
                    return Q(6) - i;
                } break;
            }
        }
    }

    return 0;
}

void PlatformShared_UpdatePosition(PlatformMover *platform)
{
    s32 sinVal;
    u32 unk2A = platform->speedMultiplier;
    u16 theta = platform->phase;
    s32 qMiddleX = platform->qCenterX;
    s32 qMiddleY = platform->qCenterY;
    s32 qHalfWidth = platform->qExtentX;
    s32 qHalfHeight = platform->qExtentY;

    if (unk2A) {
        theta = (theta + (unk2A * gStageData.timer)) & TRIG_INDEX_MASK;
    } else {
        s32 timer = gStageData.timer;
        theta = (((timer + (theta >> 2)) % (TRIG_STEPS_PER_TURN >> 2)) * 4);
    }

    sinVal = SIN(theta);

    platform->qWorldX = qMiddleX + ((qHalfWidth * sinVal) >> 14);
    platform->qWorldY = qMiddleY + ((qHalfHeight * sinVal) >> 14);
}

void PlatformShared_Draw(PlatformMover *platform, SpriteInstance *s)
{
    s16 worldX, worldY;
    worldX = s->x = I(platform->qWorldX) - gCameraState.x;
    worldY = s->y = I(platform->qWorldY) - gCameraState.y;

    SpriteAnim_Step(s);

    if ((worldX > -31) && (worldX < (DISPLAY_WIDTH + 32))) {
        if (worldY > -32) {
            if (worldY < DISPLAY_HEIGHT + 32) {
                SpriteDraw_Emit(s);
            }
        }
    }
}
