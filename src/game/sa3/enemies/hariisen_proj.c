#include "global.h"
#include "core.h"
#include "flags.h"
#include "trig.h"
#include "malloc_vram.h"
#include "palette_filter.h"
#include "game/shared/stage/camera.h"
#include "game/enemies/hariisen.h"
#include "game/badnik_common.h"
#include "game/shared/stage/entity.h"
#include "game/sa3/stage/stage.h"

/* NOTE: Hariisen_TaskInflate hits one of the rare occasions where agbcc generates different code when a function is in the beginning of a module
 * vs. in the middle. */

void Hariisen_TaskInflate(void)
{
    HariisenNeedleLaunch launch;
    SpriteInstanceHb2 *s;
    u32 needlesReady;
    u8 i;
    AnimStepResult acmdRes;

    HariisenState *enemy = TASK_PAYLOAD(gRunningTask);

    needlesReady = Hariisen_ExtendNeedles(enemy, 1U);
    Hariisen_CheckNeedleContact(enemy);
    acmdRes = Hariisen_UpdateBodySprite(enemy);
    Hariisen_UpdateNeedleSprites(enemy);
    Hariisen_UpdateFlashPalette(enemy);
    if (gStageData.stageState != STAGE_STATE_INTRO && gStageData.stageState != STAGE_STATE_WAIT_START && gStageData.stageState != STAGE_STATE_FROZEN) {
        if ((acmdRes == ANIM_STEP_FINISHED) && (needlesReady == 1)) {
            if (++enemy->stateTimer == 80) {
                s = &enemy->s;
                s->animId = kHariisenSprites[2].animId;
                s->variant = kHariisenSprites[2].variant;
                s->frameFlags &= ~0x40000;
                launch.qPos.x = enemy->qPos.x;
                launch.qPos.y = enemy->qPos.y;
                launch.region.x = enemy->region[0];
                launch.region.y = enemy->region[1];
                launch.needleProgress[0] = enemy->vertNeedleProgress;
                launch.needleProgress[1] = enemy->diagNeedleProgress;
                HariisenNeedle_Create(launch);

                for (i = 0; i < 2; i++) {
                    enemy->qVertNeedleOffsets[i].x = 0;
                    enemy->qVertNeedleOffsets[i].y = 0;
                    enemy->vertNeedleProgress[i] = 0;
                }

                for (i = 0; i < 4; i++) {
                    enemy->qDiagNeedleOffsets[i].x = 0;
                    enemy->qDiagNeedleOffsets[i].y = 0;
                    enemy->diagNeedleProgress[i] = 0;
                }

                enemy->stateTimer = 0;
                enemy->flashState[0] = 0;
                enemy->flashState[1] = 0;
                gRunningTask->entryFn = Hariisen_TaskShoot;
                return;
            }
        }
        if (Hariisen_CheckDefeatOrDespawn(enemy) == 1) {
            Tasks_Kill(gRunningTask);
        }
    }
}

void Hariisen_TaskRegrowNeedles(void)
{
    HariisenState *enemy = TASK_PAYLOAD(gRunningTask);

    Hariisen_UpdateBodySprite(enemy);
    Hariisen_CheckNeedleContact(enemy);

    if (gStageData.stageState != STAGE_STATE_INTRO && gStageData.stageState != STAGE_STATE_WAIT_START && gStageData.stageState != STAGE_STATE_FROZEN) {
        if ((enemy->stateTimer >= 300) || (++enemy->stateTimer >= 300)) {
            Hariisen_UpdateNeedleSprites(enemy);

            if (Hariisen_ExtendNeedles(enemy, 0U) == 1) {
                enemy->stateTimer = 0;
                gRunningTask->entryFn = Hariisen_TaskIdle;
                return;
            }
        }

        if (Hariisen_CheckDefeatOrDespawn(enemy) == 1) {
            Tasks_Kill(gRunningTask);
        }
    }
}

bool32 Hariisen_IsPlayerNearby(HariisenState *enemy)
{
    u8 i;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = Badnik_GetPlayer(i);
        if (p == NULL)
            break;

        {
            s32 dy = p->qWorldY - Q(WORLD_FROM_REGION_TILE(0, enemy->region[1]));
            if (ABS(dy - enemy->qPos.y) <= Q(DISPLAY_CENTER_X)) {
                s32 dx = p->qWorldX - Q(WORLD_FROM_REGION_TILE(0, enemy->region[0]));
                if (ABS(dx - enemy->qPos.x) <= Q(DISPLAY_CENTER_X)) {
                    return TRUE;
                }
            }
        }

#ifndef NON_MATCHING
        { // NOTE: This is just the exact same check as above.
            s32 dy = p->qWorldY - Q(WORLD_FROM_REGION_TILE(0, enemy->region[1]));
            if (ABS(dy - enemy->qPos.y) <= Q(DISPLAY_CENTER_X)) {
                s32 dx = p->qWorldX - Q(WORLD_FROM_REGION_TILE(0, enemy->region[0]));
                if (ABS(dx - enemy->qPos.x) <= Q(DISPLAY_CENTER_X)) {
                    return TRUE;
                }
            }
        }
#endif
    }

    return FALSE;
}

bool32 Hariisen_ExtendNeedles(HariisenState *enemy, u8 inflating)
{
    PointS32 qStartEnd[2];
    s32 stepShift;
    u32 maxProgress;
    u16 theta;
    u8 i;
    s32 shift = 6;
    u8 doneCount;

    doneCount = 0;
    for (i = 0; i < 2; i++) {
        qStartEnd[0].x = 0;
        qStartEnd[0].y = 0;
        theta = kHariisenVertNeedleAngles[i];
        qStartEnd[1].x = (SIN_AS_Q8(((theta & 0xFF) * 4)) * 16) + (SIN_AS_Q8(((theta & 0xFF) * 4)) << 1);
        qStartEnd[1].y = (COS_AS_Q8(((theta & 0xFF) * 4)) * 16) + (COS_AS_Q8(((theta & 0xFF) * 4)) << 1);
        if (i != 0) {
            qStartEnd[1].y += 0x100;
        }
        enemy->qVertNeedleOffsets[i].y = qStartEnd[0].y;
        enemy->qVertNeedleOffsets[i].x = qStartEnd[0].x;
        enemy->qVertNeedleOffsets[i].y += ((qStartEnd[1].y - qStartEnd[0].y) >> shift) * ((enemy->vertNeedleProgress[i]) >> 6);
        enemy->qVertNeedleOffsets[i].x += ((qStartEnd[1].x - qStartEnd[0].x) >> shift) * ((enemy->vertNeedleProgress[i]) >> 6);

        if (inflating == 1) {
            maxProgress = 0x48;
            stepShift = 1;
        } else {
            maxProgress = 0x40;
            stepShift = 4;
        }

        if ((u32)(enemy->vertNeedleProgress[i] >> 6) < maxProgress) {
            enemy->vertNeedleProgress[i] += (1 << (stepShift + 3));
        } else {
            enemy->vertNeedleProgress[i] = maxProgress << 6;
            doneCount += 1;
        }
    }

    for (i = 0; i < 4; i++) {
        qStartEnd[0].x = 0;
        qStartEnd[0].y = 0;
        theta = kHariisenDiagNeedleAngles[i];
        qStartEnd[1].x = (SIN_AS_Q8(((theta & 0xFF) * 4)) << 3) + (SIN_AS_Q8(((theta & 0xFF) * 4)) << 2);
        qStartEnd[1].y = (COS_AS_Q8(((theta & 0xFF) * 4)) << 3) + (COS_AS_Q8(((theta & 0xFF) * 4)) << 2);

        if (i < 2) {
            qStartEnd[1].x += 0x200;
        }
        if ((i == 0) || (i == 3)) {
            qStartEnd[1].y += 0x200;
        }

        enemy->qDiagNeedleOffsets[i].y = qStartEnd[0].y;
        enemy->qDiagNeedleOffsets[i].x = qStartEnd[0].x;
        enemy->qDiagNeedleOffsets[i].y += ((qStartEnd[1].y - qStartEnd[0].y) >> shift) * (enemy->diagNeedleProgress[i] >> 6);
        enemy->qDiagNeedleOffsets[i].x += ((qStartEnd[1].x - qStartEnd[0].x) >> shift) * (enemy->diagNeedleProgress[i] >> 6);

        if (inflating == 1) {
            maxProgress = 0x54;
            stepShift = 1;
        } else {
            maxProgress = 0x40;
            stepShift = 4;
        }

        if ((enemy->diagNeedleProgress[i] >> 6) < maxProgress) {
            enemy->diagNeedleProgress[i] += (1 << (stepShift + 3));
        } else {
            enemy->diagNeedleProgress[i] = maxProgress << 6;
            doneCount += 1;
        }
    }

    if (doneCount == 6) {
        return TRUE;
    }

    return FALSE;
}

bool32 Hariisen_UpdateFlashPalette(HariisenState *enemy)
{
    if (++enemy->flashState[0] > kHariisenFlashIntervals[enemy->flashState[1]]) {
        enemy->flashState[0] = 0;

        if (gObjPaletteShadow[12 * PAL_BANK_COLORS + 8] == kHariisenPalette[8]) {
            if (FLAGS_PALETTE_FILTER_OBJ & gCoreFlags) {
                PaletteFilter_UploadObjThroughMap(kHariisenFlashPalette, 12 * PAL_BANK_COLORS, PAL_BANK_COLORS);
            } else {
                DmaCopy16(3, kHariisenFlashPalette, &gObjPaletteShadow[12 * PAL_BANK_COLORS], sizeof(kHariisenFlashPalette));
                gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
            }
            if (enemy->flashState[1] < 8) {
                enemy->flashState[1]++;
            }
        } else if (FLAGS_PALETTE_FILTER_OBJ & gCoreFlags) {
            PaletteFilter_UploadObjThroughMap(kHariisenPalette, 12 * PAL_BANK_COLORS, PAL_BANK_COLORS);
        } else {
            DmaCopy16(3, kHariisenPalette, &gObjPaletteShadow[12 * PAL_BANK_COLORS], sizeof(kHariisenPalette));
            gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
        }
    }

    return FALSE;
}

bool32 Hariisen_CheckNeedleContact(HariisenState *enemy)
{
    PlayerActor *p;
    SpriteInstanceHb2 *s;
    s32 worldX, worldY;
    u8 j;
    s32 j2;
    u8 i;

    p = NULL;
    for (j = 0; j < 6; j++) {
        if (j < HARIISEN_VERT_NEEDLE_COUNT) {
            s = &enemy->sprVertNeedle;
            worldX = I(enemy->qVertNeedleOffsets[j].x) + I(enemy->qPos.x);
            worldY = I(enemy->qVertNeedleOffsets[j].y) + I(enemy->qPos.y);
        } else {
            s = &enemy->sprDiagNeedle;
            j2 = j - HARIISEN_VERT_NEEDLE_COUNT;
            worldX = I(enemy->qDiagNeedleOffsets[j2].x) + I(enemy->qPos.x);
            worldY = I(enemy->qDiagNeedleOffsets[j2].y) + I(enemy->qPos.y);
        }

        worldX = WORLD_FROM_REGION_PX(worldX, enemy->region[0]);
        worldY = WORLD_FROM_REGION_PX(worldY, enemy->region[1]);

        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_A(i);

            if (!EntitiesManager_IsPlayerOutOfLocalPlay(p) && (Player_HitboxOverlapsSprite((SpriteInstance *)s, worldX, worldY, 1, p, 0) != 0)) {
                if (p->starPowerFrames == 0) {
                    Player_HurtOnSpriteHitbox((SpriteInstance *)s, worldX, worldY, 1U, p);
                }
                return TRUE;
            }
        }
    }

    return FALSE;
}

AnimStepResult Hariisen_UpdateNeedleSprites(HariisenState *enemy)
{
    SpriteInstanceHb2 *s;
    AnimStepResult acmdRes;
    u8 i;

    for (i = 0; i < HARIISEN_VERT_NEEDLE_COUNT; i++) {
        s = &enemy->sprVertNeedle;
        s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
        s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
        s->x += I(enemy->qVertNeedleOffsets[i].x);
        s->y += I(enemy->qVertNeedleOffsets[i].y);

        if (i != 0) {
            FRAME_BIT_LOWER(s, Y_FLIP);
            s->y += 2;
        } else {
            FRAME_BIT_RAISE(s, Y_FLIP);
            s->y -= 2;
        }

        SpriteAnim_Step((SpriteInstance *)s);
        SpriteDraw_Emit((SpriteInstance *)s);
    }

    for (i = 0; i < HARIISEN_DIAG_NEEDLE_COUNT; i++) {
        s = &enemy->sprDiagNeedle;

        if (i == 0) {
            FRAME_BIT_RAISE(s, X_FLIP);
            FRAME_BIT_RAISE(s, Y_FLIP);
        } else if (i == 1) {
            FRAME_BIT_RAISE(s, X_FLIP);
            FRAME_BIT_LOWER(s, Y_FLIP);
        } else if (i == 2) {
            FRAME_BIT_LOWER(s, Y_FLIP);
            FRAME_BIT_LOWER(s, X_FLIP);
        } else if (i == 3) {
            FRAME_BIT_RAISE(s, Y_FLIP);
            FRAME_BIT_LOWER(s, X_FLIP);
        }

        s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
        s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
        s->x += I(enemy->qDiagNeedleOffsets[i].x);
        s->y += I(enemy->qDiagNeedleOffsets[i].y);

        acmdRes = SpriteAnim_Step((SpriteInstance *)s);
        SpriteDraw_Emit((SpriteInstance *)s);
    }

    return acmdRes;
}

void HariisenNeedle_Create(HariisenNeedleLaunch launch)
{
    HariisenNeedles *proj;
    u8 i;

    proj = TASK_PAYLOAD(Tasks_Spawn(HariisenNeedle_TaskFly, sizeof(HariisenNeedles), 0x4040U, 0U, HariisenNeedle_OnDestroy));
    for (i = 0; i < HARIISEN_VERT_NEEDLE_COUNT; i++) {
        proj->qVertNeedleOffsets[i].x = 0;
        proj->qVertNeedleOffsets[i].y = 0;
        proj->vertNeedleActive[i] = 1;
        proj->vertNeedleProgress[i] = launch.needleProgress[0][i];
    }

    for (i = 0; i < HARIISEN_DIAG_NEEDLE_COUNT; i++) {
        proj->qDiagNeedleOffsets[i].x = 0;
        proj->qDiagNeedleOffsets[i].y = 0;
        proj->diagNeedleActive[i] = 1;
        proj->diagNeedleProgress[i] = launch.needleProgress[1][i];
    }

    proj->qPos.x = launch.qPos.x;
    proj->qPos.y = launch.qPos.y;
    proj->region[0] = launch.region.x;
    proj->region[1] = launch.region.y;
    CpuFill16(0, &proj->s.hitboxSlots[1].bounds, sizeof(proj->s.hitboxSlots[1].bounds));
    CpuFill16(0, &proj->sprDiagNeedle.hitboxSlots[1].bounds, sizeof(proj->s.hitboxSlots[1].bounds));

    HariisenNeedle_InitSprites(proj);
}

void HariisenNeedle_InitSprites(HariisenNeedles *enemy)
{
    u8 *vram = VramHeap_Acquire(2U);
    SpriteInstanceHb2 *s = &enemy->s;

    s->tiles = vram;
    vram += (kHariisenSprites[3].tileCount * TILE_SIZE_4BPP);
    s->animId = kHariisenSprites[3].animId;
    s->variant = kHariisenSprites[3].variant;
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    s->oamOrderBits = 0x4C0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0x1000;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step((SpriteInstance *)s);

    s = &enemy->sprDiagNeedle;
    s->tiles = vram;
    s->animId = kHariisenSprites[4].animId;
    s->variant = kHariisenSprites[4].variant;
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    s->oamOrderBits = 0x4C0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0x1000;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step((SpriteInstance *)s);
}

bool32 HariisenNeedle_MoveOutward(HariisenNeedles *proj)
{
    PointS32 qStartEnd[2];
    u8 i;
    s32 three = 3;
    s32 shift = 6;

    for (i = 0; i < HARIISEN_VERT_NEEDLE_COUNT; i++) {
        if (proj->vertNeedleActive[i] != 0) {
            qStartEnd[0].x = 0;
            qStartEnd[0].y = 0;
            qStartEnd[1].x = (SIN_AS_Q8((kHariisenVertNeedleAngles[i] & 0xFF) * 4) << 4) + (SIN_AS_Q8((kHariisenVertNeedleAngles[i] & 0xFF) * 4) << 1);
            qStartEnd[1].y = (COS_AS_Q8((kHariisenVertNeedleAngles[i] & 0xFF) * 4) << 4) + (COS_AS_Q8((kHariisenVertNeedleAngles[i] & 0xFF) * 4) << 1);
            if (i != 0) {
                qStartEnd[1].y += 0x100;
            }
            proj->qVertNeedleOffsets[i].y = qStartEnd[0].y;
            proj->qVertNeedleOffsets[i].x = qStartEnd[0].x;
            proj->qVertNeedleOffsets[i].y += ((qStartEnd[1].y - qStartEnd[0].y) >> shift) * (proj->vertNeedleProgress[i] >> 6);
            proj->qVertNeedleOffsets[i].x += ((qStartEnd[1].x - qStartEnd[0].x) >> shift) * (proj->vertNeedleProgress[i] >> 6);
            proj->vertNeedleProgress[i] += three << 8;
        }
    }

    for (i = 0; i < HARIISEN_DIAG_NEEDLE_COUNT; i++) {
        if (proj->diagNeedleActive[i] != 0) {
            qStartEnd[0].x = 0;
            qStartEnd[0].y = 0;
            qStartEnd[1].x = (SIN_AS_Q8((kHariisenDiagNeedleAngles[i] & 0xFF) * 4) << 3) + (SIN_AS_Q8((kHariisenDiagNeedleAngles[i] & 0xFF) * 4) << 2);
            qStartEnd[1].y = (COS_AS_Q8((kHariisenDiagNeedleAngles[i] & 0xFF) * 4) << 3) + (COS_AS_Q8((kHariisenDiagNeedleAngles[i] & 0xFF) * 4) << 2);

            if ((i == 0) || (i == 1)) {
                qStartEnd[1].x += 0x200;
            }

            // TODO: Is this a copy-paste bug?
            //       My gut feeling says this should be 2 and 3...
            if ((i == 0) || (i == 3)) {
                qStartEnd[1].y += 0x200;
            }

            proj->qDiagNeedleOffsets[i].y = qStartEnd[0].y;
            proj->qDiagNeedleOffsets[i].x = qStartEnd[0].x;
            proj->qDiagNeedleOffsets[i].y += ((qStartEnd[1].y - qStartEnd[0].y) >> shift) * (proj->diagNeedleProgress[i] >> 6);
            proj->qDiagNeedleOffsets[i].x += ((qStartEnd[1].x - qStartEnd[0].x) >> shift) * (proj->diagNeedleProgress[i] >> 6);
            proj->diagNeedleProgress[i] += three << 8;
        }
    }

    return FALSE;
}

bool32 HariisenNeedle_CullOffscreen(HariisenNeedles *proj)
{
    u8 i;
    u8 total;
    s16 screenX, screenY;

    total = 0;
    for (i = 0; i < HARIISEN_VERT_NEEDLE_COUNT; i++) {
        screenX = WORLD_FROM_REGION_PX(I(proj->qPos.x), proj->region[0]) - gCameraState.x;
        screenX += I(proj->qVertNeedleOffsets[i].x);
        screenY = WORLD_FROM_REGION_PX(I(proj->qPos.y), proj->region[1]) - gCameraState.y;
        screenY += I(proj->qVertNeedleOffsets[i].y);

        if ((ABS(proj->qVertNeedleOffsets[i].y) >= Q(200)) || (screenX < 0 || screenX > DISPLAY_WIDTH) || (screenY < 0 || screenY > DISPLAY_HEIGHT)
            || (proj->vertNeedleActive[i] == 0)) {
            proj->vertNeedleActive[i] = 0;
            total += 1;
        }
    }

    for (i = 0; i < HARIISEN_DIAG_NEEDLE_COUNT; i++) {
        screenX = WORLD_FROM_REGION_PX(I(proj->qPos.x), proj->region[0]) - gCameraState.x;
        screenX += I(proj->qDiagNeedleOffsets[i].x);
        screenY = WORLD_FROM_REGION_PX(I(proj->qPos.y), proj->region[1]) - gCameraState.y;
        screenY += I(proj->qDiagNeedleOffsets[i].y);

        if (((ABS(proj->qDiagNeedleOffsets[i].y) >= Q(140)) && (ABS(proj->qDiagNeedleOffsets[i].x) >= Q(140)))
            || ((screenX < 0 || screenX > DISPLAY_WIDTH) || (screenY < 0 || screenY > DISPLAY_HEIGHT) || (proj->diagNeedleActive[i] == 0))) {
            proj->diagNeedleActive[i] = 0;
            total += 1;
        }
    }

    if (total == 6) {
        return TRUE;
    }

    return FALSE;
}

bool32 HariisenNeedle_CheckPlayerContact(HariisenNeedles *proj)
{
    PlayerActor *p;
    SpriteInstanceHb2 *s;
    s32 worldX;
    s32 worldY;
    u8 needle;
    u8 active;
    u8 i, pid;

    p = NULL;
    for (needle = 0; needle < 6; needle++) {
        if (needle < HARIISEN_VERT_NEEDLE_COUNT) {
            s = &proj->s;
            worldX = I(proj->qVertNeedleOffsets[needle].x) + I(proj->qPos.x);
            worldY = I(proj->qVertNeedleOffsets[needle].y) + I(proj->qPos.y);
            active = proj->vertNeedleActive[needle];
        } else {
            s = &proj->sprDiagNeedle;
            worldX = I(proj->qDiagNeedleOffsets[needle - HARIISEN_VERT_NEEDLE_COUNT].x) + I(proj->qPos.x);
            worldY = I(proj->qDiagNeedleOffsets[needle - HARIISEN_VERT_NEEDLE_COUNT].y) + I(proj->qPos.y);
            active = proj->diagNeedleActive[needle - HARIISEN_VERT_NEEDLE_COUNT];
        }

        worldX = WORLD_FROM_REGION_PX(worldX, proj->region[0]);
        worldY = WORLD_FROM_REGION_PX(worldY, proj->region[1]);

        if (active != 0) {
            for (pid = 0; pid < SOLO_TEAM_SIZE; pid++) {
                p = PLAYER_FROM_SLOT_A(pid);
                if (!EntitiesManager_IsPlayerOutOfLocalPlay(p) && Player_HitboxOverlapsSprite((SpriteInstance *)s, worldX, worldY, 1, p, 0)) {
                    if (p->starPowerFrames == 0) {
                        Player_HurtOnSpriteHitbox((SpriteInstance *)s, worldX, worldY, 1U, p);
                    }

                    return TRUE;
                }
            }
        }
    }

    return FALSE;
}

AnimStepResult HariisenNeedle_UpdateSprites(HariisenNeedles *proj)
{
    SpriteInstanceHb2 *s;
    AnimStepResult acmdRes;
    u8 i;

    acmdRes = ANIM_STEP_CONTINUE;
    for (i = 0; i < HARIISEN_VERT_NEEDLE_COUNT; i++) {
        if (proj->vertNeedleActive[i] != 0) {
            s = &proj->s;
            s->x = WORLD_FROM_REGION_PX(I(proj->qPos.x), proj->region[0]) - gCameraState.x;
            s->y = WORLD_FROM_REGION_PX(I(proj->qPos.y), proj->region[1]) - gCameraState.y;
            s->x += I(proj->qVertNeedleOffsets[i].x);
            s->y += I(proj->qVertNeedleOffsets[i].y);
            if (i != 0) {
                FRAME_BIT_LOWER(s, Y_FLIP);
                s->y += 2;
            } else {
                FRAME_BIT_RAISE(s, Y_FLIP);
                s->y -= 2;
            }
            acmdRes = SpriteAnim_Step((SpriteInstance *)s);
            SpriteDraw_Emit((SpriteInstance *)s);
        }
    }

    for (i = 0; i < HARIISEN_DIAG_NEEDLE_COUNT; i++) {
        if (proj->diagNeedleActive[i] != 0) {
            s = &proj->sprDiagNeedle;

            if (i == 0) {
                FRAME_BIT_RAISE(s, X_FLIP);
                FRAME_BIT_RAISE(s, Y_FLIP);
            } else if (i == 1) {
                FRAME_BIT_RAISE(s, X_FLIP);
                FRAME_BIT_LOWER(s, Y_FLIP);
            } else if (i == 2) {
                FRAME_BIT_LOWER(s, Y_FLIP);
                FRAME_BIT_LOWER(s, X_FLIP);
            } else if (i == 3) {
                FRAME_BIT_RAISE(s, Y_FLIP);
                FRAME_BIT_LOWER(s, X_FLIP);
            }

            s->x = WORLD_FROM_REGION_PX(I(proj->qPos.x), proj->region[0]) - gCameraState.x;
            s->y = WORLD_FROM_REGION_PX(I(proj->qPos.y), proj->region[1]) - gCameraState.y;
            s->x += I(proj->qDiagNeedleOffsets[i].x);
            s->y += I(proj->qDiagNeedleOffsets[i].y);
            acmdRes = SpriteAnim_Step((SpriteInstance *)s);
            SpriteDraw_Emit((SpriteInstance *)s);
        }
    }

    return acmdRes;
}

void Hariisen_TaskShoot(void)
{
    HariisenState *enemy = TASK_PAYLOAD(gRunningTask);
    SpriteInstanceHb2 *s;

    if (Hariisen_UpdateBodySprite(enemy) == ANIM_STEP_FINISHED) {
        s = &enemy->s;
        s->animId = kHariisenSprites[0].animId;
        s->variant = kHariisenSprites[0].variant;
        gRunningTask->entryFn = Hariisen_TaskRegrowNeedles;
        return;
    }

    if (Hariisen_CheckDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
    }
}

AnimStepResult Hariisen_UpdateBodySprite(HariisenState *enemy)
{
    SpriteInstanceHb2 *s;
    AnimStepResult acmdRes;

    s = &enemy->s;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    acmdRes = SpriteAnim_Step((SpriteInstance *)s);
    SpriteDraw_Emit((SpriteInstance *)s);
    return acmdRes;
}

bool32 Hariisen_CheckDefeatOrDespawn(HariisenState *enemy)
{
    SpriteInstance *s;
    BadnikHitContext hitCtx;

    hitCtx.defeated = Hariisen_CheckPlayerContact(enemy, &hitCtx);
    hitCtx.spr = (SpriteInstance *)&enemy->s;
    hitCtx.posX = enemy->qSpawnPos.x;
    hitCtx.posY = enemy->qSpawnPos.y;
    hitCtx.regionX = enemy->region[0];
    hitCtx.regionY = enemy->region[1];
    hitCtx.mapEntity = enemy->mapEntity;
    hitCtx.mapEntityX = enemy->entityXKey;

    return Badnik_CheckDefeatOrDespawn(&hitCtx);
}

bool32 Hariisen_CheckPlayerContact(HariisenState *enemy, BadnikHitContext *hitCtx)
{
    hitCtx->mapEntity = NULL;
    hitCtx->mapEntityX = 0;
    hitCtx->defeated = 0;
    hitCtx->spr = (SpriteInstance *)&enemy->s;
    hitCtx->posX = enemy->qPos.x;
    hitCtx->posY = enemy->qPos.y;
    hitCtx->regionX = enemy->region[0];
    hitCtx->regionY = enemy->region[1];
    return Badnik_HandlePlayerContact(hitCtx);
}

void Hariisen_OnDestroy(struct TaskNode *t)
{
    HariisenState *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->s.tiles);
}

void HariisenNeedle_TaskFly(void)
{
    HariisenNeedles *enemy = TASK_PAYLOAD(gRunningTask);

    HariisenNeedle_MoveOutward(enemy);
    HariisenNeedle_UpdateSprites(enemy);
    HariisenNeedle_CheckPlayerContact(enemy);

    if (HariisenNeedle_CullOffscreen(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
    }
}

void HariisenNeedle_OnDestroy(struct TaskNode *t)
{
    HariisenNeedles *proj = TASK_PAYLOAD(t);
    VramHeap_Release(proj->s.tiles);
}
