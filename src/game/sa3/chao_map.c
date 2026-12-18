#include "global.h"
#include "core.h"
#include "stage_entry.h"
#include "malloc_vram.h"
#include "lib/m4a/m4a.h"
#include "game/chao.h"
#include "game/save.h"
#include "game/sa3/stage/stage.h"
#include "constants/animations.h"
#include "constants/tilemaps.h"

typedef struct {
    u8 hasChao;
    u8 markerIndex;
    u8 yOffset;
    s16 x;
    s16 y;
} ChaoMapMarker;

typedef struct {
    /* 0x000 */ s16 currentRow;
    /* 0x002 */ s16 targetRow;
    /* 0x004 */ s16 scrollY;
    /* 0x006 */ s16 targetScrollY;
    /* 0x008 */ BgLayerState bgTitleText;
    /* 0x048 */ BgLayerState bgMapLand;
    /* 0x088 */ BgLayerState bgMapSea;
    /* 0x0C8 */ SpriteInstance sprZonePins[6];
    /* 0x1B8 */ PointS16 pinOffsets[40];
    /* 0x258 */ ChaoMapMarker positions[7 * 10];
    /* 0x488 */ SpriteInstance sprChaoMarkers[7];
} ChaoMapScreen; /* 0x5A0 */

void ChaoMap_InitBackgrounds(ChaoMapScreen *chaomap);
void ChaoMap_SetupSprites(ChaoMapScreen *chaomap);
void ChaoMap_ReleaseSprites(void);
void ChaoMap_HandleScrollInput(void);
void ChaoMap_TaskScroll(void);
void ChaoMap_DrawSprites(void);
void ChaoMap_TaskBrowse(void);

extern u16 gTilemapIdsChaoMap[6];
extern u8 gUnknown_080CEECC[10];
extern u8 kChaoPlaygroundPlacement[COURSE_ZONE_COUNT][10][2];
extern const u16 kChaoPoseAnims[6][2];

void ChaoMap_InitBackgrounds(ChaoMapScreen *chaomap)
{
    u16 notificationTilemapIndices[6]
        = { [LANG_JA] = TILEMAP_NOTIFICATION_CHAO_MAP_JP, [LANG_EN] = TILEMAP_NOTIFICATION_CHAO_MAP_EN, [LANG_DE] = TILEMAP_NOTIFICATION_CHAO_MAP_DE,
            [LANG_FR] = TILEMAP_NOTIFICATION_CHAO_MAP_FR,   [LANG_ES] = TILEMAP_NOTIFICATION_CHAO_MAP_ES, [LANG_IT] = TILEMAP_NOTIFICATION_CHAO_MAP_IT };
    BgLayerState *bg;

    gDisplayControl = DISPCNT_OBJ_ON | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_0;
    gBgControlRegs[0] = BGCNT_CHARBASE(0) | BGCNT_SCREENBASE(7) | BGCNT_16COLOR | BGCNT_TXT256x256 | BGCNT_PRIORITY(0);
    gBgControlRegs[1] = BGCNT_CHARBASE(1) | BGCNT_SCREENBASE(14) | BGCNT_16COLOR | BGCNT_TXT256x512 | BGCNT_PRIORITY(2);
    gBgControlRegs[2] = BGCNT_CHARBASE(2) | BGCNT_SCREENBASE(23) | BGCNT_16COLOR | BGCNT_TXT256x512 | BGCNT_PRIORITY(3);
    gBgScrollShadow[0][0] = 0;
    gBgScrollShadow[0][1] = 0;
    gBgScrollShadow[1][0] = 0;
    gBgScrollShadow[1][1] = 0;
    gBgScrollShadow[2][0] = 0;
    gBgScrollShadow[2][1] = 0;

    bg = &chaomap->bgTitleText;
    bg->tileGfx.dstAddr = BG_CHAR_ADDR(0);
    bg->tileGfx.animId = 0;
    bg->vramMap = BG_SCREEN_ADDR(7);
    bg->reserved18 = 0;
    bg->reserved1A = 0;
    bg->mapAssetId = notificationTilemapIndices[gStageData.language];
    bg->srcTileX = 0;
    bg->srcTileY = 0;
    bg->destTileX = 0;
    bg->destTileY = 0;
    bg->viewTilesX = 32;
    bg->viewTilesY = 32;
    bg->paletteOffset = 0;
    bg->animFrameIdx = 0;
    bg->animTicksLeft = 0;
    bg->flags = 0;
    bg->scrollX = 0;
    bg->scrollY = 0;
    BgLayer_RenderTilemap(bg);

    bg = &chaomap->bgMapLand;
    bg->tileGfx.dstAddr = BG_CHAR_ADDR(1);
    bg->tileGfx.animId = 0;
    bg->vramMap = BG_SCREEN_ADDR(14);
    bg->reserved18 = 0;
    bg->reserved1A = 0;
    bg->mapAssetId = TILEMAP_CHAO_MAP_LIST;
    bg->srcTileX = 0;
    bg->srcTileY = 0;
    bg->destTileX = 0;
    bg->destTileY = 0;
    bg->viewTilesX = 32;
    bg->viewTilesY = 64;
    bg->paletteOffset = 0;
    bg->animFrameIdx = 0;
    bg->animTicksLeft = 0;
    bg->flags = 1;
    bg->scrollX = 0;
    bg->scrollY = 0;
    BgLayer_RenderTilemap(bg);

    bg = &chaomap->bgMapSea;
    bg->tileGfx.dstAddr = BG_CHAR_ADDR(2);
    bg->tileGfx.animId = 0;
    bg->vramMap = BG_SCREEN_ADDR(23);
    bg->reserved18 = 0;
    bg->reserved1A = 0;
    bg->mapAssetId = TILEMAP_CHAO_MAP_BG;
    bg->srcTileX = 0;
    bg->srcTileY = 0;
    bg->destTileX = 0;
    bg->destTileY = 0;
    bg->viewTilesX = 32;
    bg->viewTilesY = 32;
    bg->paletteOffset = 0;
    bg->animFrameIdx = 0;
    bg->animTicksLeft = 0;
    bg->flags = 2;
    bg->scrollX = 0;
    bg->scrollY = 0;
    BgLayer_RenderTilemap(bg);
}

void ChaoMap_SetupSprites(ChaoMapScreen *chaomap)
{
    u8 chaoIds[10] = { 0, 2, 4, 6, 8, 1, 3, 5, 7, 9 };
    s32 baseX;
    s32 baseY;
    s32 yOffset;
    s16 column;
    s16 i;
    s16 zone;
    SpriteInstance *s;
    SpriteInstance *s2;
    ChaoMapMarker *pos;

    // TODO: If possible, match without this two-step declaration of s!
    s2 = &chaomap->sprZonePins[0];
    for (i = 0; i < 6; i++, s2 = ++s) {
        s = s2;
        s->tiles = VramHeap_Acquire(0x10);
        s->frameFlags = 0x2000;
        s->animId = kChaoPoseAnims[i][0];
        s->x = 0;
        s->y = 0;
        s->oamOrderBits = (s16)(i << 6);
        s->qFrameTimer = 0;
        s->lastAnimId = -1;
        s->variant = kChaoPoseAnims[i][1];
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
#ifndef APPLY_ORIGINAL_BUGFIXES
        // BUG: No space is reserved for a 2nd hitbox because chaomap->spritesC8 is type SpriteInstance, not SpriteInstanceHb2!
        s->hitboxSlots[1].index = -1;
#endif
    }

    pos = chaomap->positions;
    for (i = 0; i < 10; i++, pos++) {
        if (i < 5) {
            baseX = 0x38;
            baseY = 0x10;
            column = i;
        } else {
            baseX = 0x4A;
            baseY = 0x20;
            column = i - 5;
        }

        for (zone = 0; zone < COURSE_ZONE_COUNT; zone++) {
            if (SaveGame_IsChaoCollected(zone, chaoIds[i])) {
                s32 val;
                s32 val2;
                pos[zone * 10].hasChao = 1;

                pos[zone * 10].markerIndex = val = kChaoPlaygroundPlacement[zone][i][0];
                if (val > 2U) {
                    yOffset = 8;
                } else {
                    yOffset = 0;
                }
                pos[zone * 10].yOffset = yOffset;
                pos[zone * 10].x = baseX + column * 32;
                val2 = zone * 48;
                val2 += 32;
                pos[zone * 10].y = baseY + (val2);
            } else {
                pos[zone * 10].hasChao = 0;
            }
        }
    }

    for (i = 0; i < 7; i++) {
        s = &chaomap->sprChaoMarkers[i];
        s->tiles = VramHeap_Acquire(20);
        s->frameFlags = 0x1000;
        s->animId = ANIMATION_CHAOS_EMERALD_BIG;
        s->x = 120;
        s->y = 0;
        s->oamOrderBits = 0;
        s->qFrameTimer = 0;
        s->lastAnimId = 0xFFFF;
        s->variant = (u8)i;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = i + 1;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }
}

void ChaoMap_HandleScrollInput(void)
{
    ChaoMapScreen *chaomap = TASK_PAYLOAD(gRunningTask);

    if ((DPAD_UP & gHeldKeys) && (chaomap->currentRow > 0)) {
        chaomap->currentRow = --chaomap->targetRow;
    }

    if ((DPAD_DOWN & gHeldKeys) && (chaomap->currentRow < 5)) {
        chaomap->targetRow++;
    }

    chaomap->targetScrollY = (chaomap->targetRow * 0x30);
    if (chaomap->targetScrollY > 0xD4) {
        chaomap->targetScrollY = 0xD4;
    }

    gRunningTask->entryFn = ChaoMap_TaskScroll;
}

void ChaoMap_TaskScroll(void)
{
    ChaoMapScreen *chaomap = TASK_PAYLOAD(gRunningTask);

    if (chaomap->targetScrollY < chaomap->scrollY) {
        chaomap->scrollY -= 4;
        if (chaomap->targetScrollY > chaomap->scrollY) {
            chaomap->scrollY = chaomap->targetScrollY;
        }
    } else if (chaomap->targetScrollY > chaomap->scrollY) {
        chaomap->scrollY += 4;
        if (chaomap->targetScrollY < chaomap->scrollY) {
            chaomap->scrollY = chaomap->targetScrollY;
        }
    }

    gBgScrollShadow[1][1] = chaomap->scrollY;
    ChaoMap_DrawSprites();

    if (chaomap->targetScrollY == chaomap->scrollY) {
        chaomap->currentRow = chaomap->targetRow;
        gRunningTask->entryFn = ChaoMap_TaskBrowse;
    }
}

void ChaoMap_DrawSprites(void)
{
    SpriteInstance *sprites;
    SpriteInstance *s;
    s16 firstIndex;
    s16 endIndex;
    s16 posIndex;
    s16 spriteIdx;
    s16 rowClamped;
    s16 matchCount;
    PointS16 *extraCursor;
    PointS16 *extraStart;
    ChaoMapMarker *pos;
    ChaoMapScreen *chaomap = TASK_PAYLOAD(gRunningTask);
#ifndef NON_MATCHING
    // TODO: Fake-match
    s32 tmp;

    rowClamped = (chaomap->currentRow > 4) ? 4 : chaomap->currentRow;
    {
        register s32 shiftedRow asm("r0") = (u16)rowClamped << 16;
        asm("" : "+r"(shiftedRow));
        tmp = shiftedRow >> 16;
    }

    firstIndex = tmp * 10;
    {
        register s32 shiftedRow asm("r0") = (s32)endIndex;
        asm("" : : "r"(shiftedRow));
    }
    endIndex = (tmp + 4) * 10;
#else
    rowClamped = (chaomap->currentRow > 4) ? 4 : chaomap->currentRow;

    firstIndex = rowClamped * 10;
    endIndex = (rowClamped + 4) * 10;
#endif

    if (endIndex > 70) {
        endIndex = 70;
    }
    sprites = chaomap->sprZonePins;
    extraStart = chaomap->pinOffsets;

    for (spriteIdx = 0; spriteIdx < 6; spriteIdx++, sprites++) {
        s = sprites;
        matchCount = 0;
        extraCursor = extraStart;
        posIndex = firstIndex;

        while (posIndex < endIndex) {
            pos = &chaomap->positions[posIndex];
            if ((pos->hasChao != 0) && (pos->markerIndex == spriteIdx)) {
                if (matchCount == 0) {
                    s->x = pos->x;
                    s->y = (pos->y + pos->yOffset) - chaomap->scrollY;
                } else {
                    extraCursor->x = pos->x;
                    extraCursor->y = (pos->y + pos->yOffset) - chaomap->scrollY;
                    extraCursor++;
                }
                matchCount++;
            }
            posIndex++;
        }
        SpriteAnim_Step(s);

        if (matchCount != 0) {
            SpriteDraw_Emit(s);
        }
        if (matchCount > 1) {
            SpriteDraw_EmitAtOffsets(s, (PointS16 *)extraStart, (u16)(u8)(matchCount - 1));
            extraStart = extraCursor;
        }
    }

    for (spriteIdx = 0; spriteIdx < 7; spriteIdx++) {
        if (BIT_EXTRACT(ACTIVE_SAVE_PTR->emeraldMask, spriteIdx)) {
            s = &chaomap->sprChaoMarkers[spriteIdx];
            s->y = (spriteIdx * 0x30) - ((u16)chaomap->scrollY - 0x38);
            SpriteDraw_Emit(s);
        }
    }
}

void ChaoMap_ReleaseSprites(void)
{
    ChaoMapScreen *chaomap = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = chaomap->sprZonePins;
    s16 i;

    for (i = 0; i < 6; i++, s++) {
        if (s->tiles) {
            VramHeap_Release(s->tiles);
        }
    }

    for (i = 0; i < 7; i++) {
        VramHeap_Release(chaomap->sprChaoMarkers[i].tiles);
    }

    StageEntry_WarpToLevel(LEVEL_ID_OF(ZONE_INDEX_1, ACT_SLOT_CHAO_GARDEN), 1);
}

void ChaoMap_Create(void)
{
    ChaoMapScreen *chaoMap = TASK_PAYLOAD(Tasks_Spawn(ChaoMap_TaskBrowse, sizeof(ChaoMapScreen), 0x100U, 0U, NULL));
    ChaoMap_InitBackgrounds(chaoMap);
    ChaoMap_SetupSprites(chaoMap);
    MPlayStop(&gMPlayInfo_SE1);
    MPlayStop(&gMPlayInfo_SE2);
    MPlayStop(&gMPlayInfo_SE3);
    chaoMap->currentRow = 0;
    chaoMap->targetRow = 0;
    chaoMap->scrollY = 0;
    chaoMap->targetScrollY = 0;
}

void ChaoMap_TaskBrowse(void)
{
    if (DPAD_VERTICAL & gHeldKeys) {
        ChaoMap_HandleScrollInput();
    }

    if (SELECT_BUTTON & gKeysDown) {
        ChaoMap_ReleaseSprites();
        return;
    }
    ChaoMap_DrawSprites();
}
