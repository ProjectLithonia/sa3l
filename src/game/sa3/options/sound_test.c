#include "global.h"
#include "core.h"
#include "flags.h"
#include "lib/m4a/m4a.h"
#include "palette_filter.h"
#include "game/save.h"
#include "constants/songs.h"

typedef struct {
    /* 0x000 */ s32 songNameTaskStarted;
    /* 0x004 */ u8 language;
    /* 0x005 */ u8 reserved5;
    /* 0x006 */ u8 isPlaying;
    /* 0x007 */ u8 songNumberDigits[3];
    /* 0x00C */ u8 *activeFlagPtr;
    /* 0x010 */ s16 pad10;
    /* 0x012 */ u16 playingSongIndex;
    /* 0x014 */ s16 *valuePtr;
    /* 0x018 */ s16 selectedSongIndex;
    /* 0x01A */ s16 prevPsgVolumes[4];
    /* 0x022 */ s16 psgVolumeDelta;
    /* 0x024 */ u16 silenceTimer;
    /* 0x026 */ u16 bgZoom;
    /* 0x028 */ s32 prevChannelFreqs[12];
    /* 0x058 */ u32 freqDelta;
    /* 0x05C */ u32 prevPcmLevel;
    /* 0x060 */ s32 controlsPosX;
    /* 0x064 */ s32 controlsPosY;
    /* 0x068 */ s32 headlinePosX;
    /* 0x06C */ s32 headlinePosY;
    /* 0x070 */ s32 scrollTrackX;
    /* 0x074 */ s32 reserved74;
    /* 0x078 */ s32 bgZoomCenterX;
    /* 0x07C */ s32 bgZoomCenterY;
    /* 0x080 */ s32 framePosX;
    /* 0x084 */ s32 framePosY;
    /* 0x088 */ s32 qSpeakerOffsetX;
    /* 0x08C */ s32 qSpeakerOffsetY;
    /* 0x090 */ s32 songNumberPosX;
    /* 0x094 */ s32 songNumberPosY;
    /* 0x098 */ s32 reserved98;
    /* 0x09C */ s32 reserved9C;
    /* 0x0A0 */ u8 *vramNext;
    /* 0x0A4 */ SpriteInstance controlsSprite;
    /* 0x0CC */ SpriteInstance playStateSprite;
    /* 0x0F4 */ SpriteInstance headlineSprite;
    /* 0x11C */ SpriteInstance digitSprites[3];
    /* 0x194 */ SpriteInstance pad194;
    /* 0x1BC */ SpriteInstance speakerSprite;
    /* 0x1E4 */ SpriteInstance frameSprite;
    /* 0x20C */ u8 pad20C[0x40];
    /* 0x24C */ struct TaskNode *songNameTask;
} SoundTestScreen; /* 0x250 */

typedef struct {
    u8 *activeFlagPtr;
    u8 phase;
    s16 *songIndexPtr;
    u16 reservedC;
    s32 qTextX;
    s32 qTextY;
    u8 *vramNext;
    SpriteInstance sprites[24];
} SoundTestSongTitle; /* 0x3DC */

void SoundTest_TaskBoot(void);
void SoundTest_TaskExit(void);
void SoundTest_OnDestroy(struct TaskNode *t);
void SoundTest_Open(s16 highlitButton, u8 *vramBase, s16 *selectionPtr, u8 *activeFlag);
void SoundTest_InitSprites(SoundTestScreen *st); // InitSprites(st);
void SoundTest_UpdateAudioLevels(SoundTestScreen *st);
void SoundTest_RenderPlayControls(SoundTestScreen *st);
void SoundTest_RenderSongNumber(SoundTestScreen *st);
void SoundTest_RenderSpeakers(SoundTestScreen *st);
void SoundTest_UpdateUiPositions(SoundTestScreen *st);
void SoundTest_UpdateSpeakerBounce(SoundTestScreen *st);
void SoundTest_RenderHeadline(SoundTestScreen *st);
void SoundTest_UpdateBgZoom(SoundTestScreen *st);
void SoundTestSongName_Noop(SoundTestSongTitle *name);
void SoundTestSongName_OnDestroy(TaskNode *t);
void SoundTestSongName_TaskDisplay(void);
extern ColorBits kSoundTestSongNamePalette[16];
extern const TileLoadEntryAnimFirst kSoundTestSongNameCharTile;

void SoundTest_TaskMain(void);
struct TaskNode *SoundTestSongName_Create(s16 *songIndexPtr, u8 *activeFlag, u8 *vramBase);

extern u16 kSoundTestTrackIds[124];
extern const TileLoadEntryAnimFirst kSoundTestControlsHintTiles[6];
extern const TileLoadEntryAnimFirst kSoundTestPlayStateTiles[12];
extern const TileLoadEntryAnimFirst kSoundTestHeadlineTiles[6];
extern const TileLoadEntryAnimFirst kSoundTestDigitTiles[10];
extern const TileLoadEntryAnimFirst kSoundTestFrameTile;
extern const TileLoadEntryAnimFirst kSoundTestSpeakerTile;

extern const ColorBits kOptionsMenuBackdropPalette[256];

void SoundTest_Open(s16 highlitButton, u8 *vramBase, s16 *selectionPtr, u8 *activeFlag)
{
    s32 *unusedPtrA;
    s32 *unusedPtrB;
    s32 *unusedPtrC;
    u8 i;
    SoundTestScreen *st = TASK_PAYLOAD(Tasks_Spawn(SoundTest_TaskBoot, sizeof(SoundTestScreen), 0x100U, 0U, SoundTest_OnDestroy));
    st->activeFlagPtr = activeFlag;
    st->selectedSongIndex = 0;
    st->reserved5 = 0;
    st->vramNext = vramBase;
    st->language = ACTIVE_SAVE_PTR->language;
    st->isPlaying = 0;
    st->valuePtr = selectionPtr;
    st->playingSongIndex = 0;
    st->silenceTimer = 0;
    st->psgVolumeDelta = 0;
    st->freqDelta = 0;
    st->prevPcmLevel = 0;

    for (i = 0; i < ARRAY_COUNT(st->prevChannelFreqs); i++) {
        st->prevChannelFreqs[i] = 0;

        if (i < ARRAY_COUNT(st->prevPsgVolumes)) {
            st->prevPsgVolumes[i] = 0;
        }
    }

    st->controlsPosX = -gBgScrollShadow[1][0] + 24;
    st->controlsPosY = -gBgScrollShadow[1][1] + 135;
    st->headlinePosX = -gBgScrollShadow[1][0] + 25;
    st->headlinePosY = -gBgScrollShadow[1][1] + 25;
    st->scrollTrackX = -gBgScrollShadow[1][0];
    st->reserved74 = -gBgScrollShadow[1][1];
    st->bgZoomCenterX = -gBgScrollShadow[1][0] + 80;
    st->bgZoomCenterY = -gBgScrollShadow[1][1] + 92;
    st->framePosX = -gBgScrollShadow[1][0];
    st->framePosY = -gBgScrollShadow[1][1];
    st->songNumberPosX = -gBgScrollShadow[1][0] + 80;
    st->songNumberPosY = -gBgScrollShadow[1][1] + 92;
    st->reserved98 = -gBgScrollShadow[1][0];
    st->reserved9C = -gBgScrollShadow[1][1];
    st->qSpeakerOffsetX = 0;
    st->qSpeakerOffsetY = 0;
    st->bgZoom = 0x100;
    st->songNumberDigits[2] = 0;
    st->songNumberDigits[1] = 0;
    st->songNumberDigits[0] = 1;
    st->songNameTaskStarted = 0;
    SoundTest_InitSprites(st); // InitSprites(st);

    m4aSongNumStop(BGM_OPTIONS_COPY);
}

void SoundTest_TaskMain(void)
{
    u8 i;
    SoundTestScreen *st = TASK_PAYLOAD(gRunningTask);
    struct SoundMixerState *soundInfo = &gSoundInfo;

    SoundTest_UpdateUiPositions(st);
    SoundTest_RenderPlayControls(st);
    SoundTest_RenderHeadline(st);
    SoundTest_UpdateBgZoom(st);
    SoundTest_RenderSongNumber(st);

    if (st->isPlaying != 0) {
        SoundTest_UpdateAudioLevels(st);
    } else {
        st->bgZoom = 0x100;
    }

    SoundTest_UpdateSpeakerBounce(st);
    SoundTest_RenderSpeakers(st);

    if ((gBgScrollShadow[1][0] <= -200) && (st->scrollTrackX <= -gBgScrollShadow[1][0])) {
        *st->activeFlagPtr = 0;
        st->reserved5 = 0;
        gRunningTask->entryFn = SoundTest_TaskExit;
        return;
    }

    st->scrollTrackX = -gBgScrollShadow[1][0];

    if (B_BUTTON & gKeysDown) {
        if (st->isPlaying == 1) {
            st->isPlaying = 0;
            st->qSpeakerOffsetX = 0;
            st->qSpeakerOffsetY = 0;
            m4aSongNumStop(kSoundTestTrackIds[st->playingSongIndex]);
        } else {
            m4aSongNumStart(0x6BU);
            m4aSongNumStart(6U);
            *st->valuePtr = 0x7B;
            m4aSongNumStop(kSoundTestTrackIds[st->playingSongIndex]);

            gRunningTask->entryFn = SoundTest_TaskExit;
            return;
        }
    } else if (A_BUTTON & gKeysDown) {
        if (gBgScrollShadow[1][0] == 0) {
            m4aMPlayAllStop();
            m4aSongNumStop(kSoundTestTrackIds[st->playingSongIndex]);
            st->silenceTimer = 0;
            st->bgZoom = 0x100;
            st->prevPcmLevel = 0;
            st->freqDelta = 0;
            st->psgVolumeDelta = 0;

            for (i = 0; i < ARRAY_COUNT(st->prevChannelFreqs); i++) {
                st->prevChannelFreqs[i] = 0;
                soundInfo->chans[i].data.sound.freq = 0;
            }

            for (i = 0; i < ARRAY_COUNT(st->prevPsgVolumes); i++) {
                st->prevPsgVolumes[i] = 0;
            }

            soundInfo->pcmBuffer[0] = 0;
            st->isPlaying = 1;
            m4aSongNumStart(kSoundTestTrackIds[st->selectedSongIndex]);
            st->playingSongIndex = st->selectedSongIndex;
            return;
        }
    }

    if ((gBgScrollShadow[1][0] == 0) && (DPAD_SIDEWAYS & gKeysAutoRepeat)) {
        u8 songNumberTens = 0;
        if (DPAD_RIGHT & gKeysAutoRepeat) {
            if (st->selectedSongIndex == 0x7A) {
                st->selectedSongIndex = 0;
            } else {
                st->selectedSongIndex += 1;
            }
        } else if (DPAD_LEFT & gKeysAutoRepeat) {
            if (st->selectedSongIndex == 0) {
                st->selectedSongIndex = 0x7A;
            } else {
                st->selectedSongIndex -= 1;
            }
        }
        songNumberTens = ((st->selectedSongIndex + 1) / 10);
        st->songNumberDigits[2] = (songNumberTens / 10);
        st->songNumberDigits[1] = songNumberTens - (st->songNumberDigits[2] * 10);
        st->songNumberDigits[0] = (st->selectedSongIndex + 1) - (songNumberTens * 10);
    }

    if (st->isPlaying == 1) {
        if ((st->freqDelta == 0) && (st->psgVolumeDelta == 0)) {
            if (soundInfo->pcmBuffer[0] == 0) {
                if (++st->silenceTimer >= 120u) {
                    st->silenceTimer = 0;
                    st->isPlaying = 0;
                    st->qSpeakerOffsetX = 0;
                    st->qSpeakerOffsetY = 0;
                    m4aSongNumStop(kSoundTestTrackIds[st->playingSongIndex]);
                }
            }
        } else {
            st->silenceTimer = 0;
        }
    }
}

void SoundTest_TaskExit(void)
{
    SoundTestScreen *st = TASK_PAYLOAD(gRunningTask);

    SoundTest_UpdateUiPositions(st);
    SoundTest_RenderPlayControls(st);
    SoundTest_RenderHeadline(st);
    SoundTest_UpdateBgZoom(st);
    SoundTest_RenderSongNumber(st);

    if (st->isPlaying != 0) {
        SoundTest_UpdateAudioLevels(st);
    }

    SoundTest_UpdateSpeakerBounce(st);
    SoundTest_RenderSpeakers(st);

    if ((gBgScrollShadow[1][0] <= -200) && (st->scrollTrackX <= -gBgScrollShadow[1][0])) {
        if (FLAGS_PALETTE_FILTER_OBJ & gCoreFlags) {
            PaletteFilter_UploadObjThroughMap(kOptionsMenuBackdropPalette, 0U, 256);
        } else {
            DmaCopy16(3, kOptionsMenuBackdropPalette, gObjPaletteShadow, 256 * sizeof(ColorBits));
            gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
        }

        *st->activeFlagPtr = 0;
        Tasks_Kill(gRunningTask);
    }
}

void SoundTest_UpdateAudioLevels(SoundTestScreen *st)
{
    u16 psgDeltaRaw;
    s16 pcmDelta;
    s16 unk5C;
    s32 freq;
    u32 freqDiff;
    s16 volDiff;
    s16 psgBoost;
    u32 freqBoost;
    u8 i;
    s32 zoomValue;
    struct SoundMixerState *soundInfo = &gSoundInfo;
    s16 pcmBoost = 0;

    s16 psgVolumes[4] = { 0 };
    psgVolumes[0] = (REG_SOUND1CNT_H >> 12);
    psgVolumes[1] = psgVolumes[0] >> 12; // fake, should be setting equal to 0
    psgVolumes[2] = (REG_SOUND3CNT_H >> 12);
    psgVolumes[3] = (REG_SOUND4CNT_L >> 12);

    st->psgVolumeDelta = 0;
    st->freqDelta = 0;

    for (i = 0; i < ARRAY_COUNT(psgVolumes); i++) {
        volDiff = ABS(st->prevPsgVolumes[i] - psgVolumes[i]);

        if (st->psgVolumeDelta < volDiff) {
            st->psgVolumeDelta = volDiff;
        }

        st->prevPsgVolumes[i] = psgVolumes[i];
    }

    for (i = 0; i < ARRAY_COUNT(soundInfo->chans); i++) {
        freq = soundInfo->chans[i].data.cgb.freq;
        freqDiff = ABS(st->prevChannelFreqs[i] - freq);
        if (st->freqDelta < freqDiff) {
            st->freqDelta = freqDiff;
        }
        st->prevChannelFreqs[i] = soundInfo->chans[i].data.cgb.freq;
    }

    freqBoost = st->freqDelta >> 7;
    if (freqBoost > 0x20) {
        freqBoost = 0x20;
    }
    psgDeltaRaw = (u16)st->psgVolumeDelta;
    psgBoost = psgDeltaRaw * 8;
    if ((s32)(s16)(psgDeltaRaw * 8) > 0x20) {
        psgBoost = 0x20;
    }

    if (soundInfo->pcmBuffer[0] != 0) {
        unk5C = st->prevPcmLevel;
        pcmDelta = ABS(soundInfo->pcmBuffer[0] - unk5C);
        if (pcmDelta > 0) {
            pcmBoost = pcmDelta * 4;
        } else {
            pcmBoost = pcmDelta * 2;
        }
        if (pcmBoost > 0x30) {
            pcmBoost = 0x30;
        }
        st->prevPcmLevel = soundInfo->pcmBuffer[0];
    }

    st->bgZoom = freqBoost + 0x100 + psgBoost + pcmBoost;
    if (st->bgZoom > 0x180) {
        st->bgZoom = 0x180;
    }
}

void SoundTest_RenderPlayControls(SoundTestScreen *st)
{
    {
        SpriteInstance *s = &st->controlsSprite;
        s->animId = kSoundTestControlsHintTiles[st->language].animId;
        s->variant = kSoundTestControlsHintTiles[st->language].variant;
        s->x = st->controlsPosX;
        s->y = st->controlsPosY;
        SpriteDraw_Emit(s);
    }
    {
        SpriteInstance *s = &st->playStateSprite;
        s->animId = kSoundTestPlayStateTiles[(st->language * 2) + st->isPlaying].animId;
        s->variant = kSoundTestPlayStateTiles[(st->language * 2) + st->isPlaying].variant;
        s->lastVariantId = -1;
        s->x = st->controlsPosX + 80;
        s->y = st->controlsPosY;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void SoundTest_RenderSongNumber(SoundTestScreen *st)
{
    SpriteInstance *s;
    u8 i;

    for (i = 0; i < ARRAY_COUNT(st->songNumberDigits); i++) {
        s = &st->digitSprites[i];
        s->animId = kSoundTestDigitTiles[st->songNumberDigits[i]].animId;
        s->variant = kSoundTestDigitTiles[st->songNumberDigits[i]].variant;

        if (i == 0) {
            s->x = st->songNumberPosX;
            s->y = st->songNumberPosY;

            if (st->songNumberDigits[1] != 0) {
                s->x += 6;
            }

            if (st->songNumberDigits[2] != 0) {
                if (st->songNumberDigits[1] != 0) {
                    s->x -= 6;
                }

                s->x += 12;
            }

            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
        } else if (i == 1) {
            s->x = st->songNumberPosX - 6;
            s->y = st->songNumberPosY;

            if (st->songNumberDigits[2]) {
                s->x += 6;
            }

            if (st->songNumberDigits[1] || st->songNumberDigits[2]) {
                SpriteAnim_Step(s);
                SpriteDraw_Emit(s);
            }
        } else if (i == 2) {
            s->x = st->songNumberPosX - 12;
            s->y = (s16)st->songNumberPosY;

            if (st->songNumberDigits[2]) {
                SpriteAnim_Step(s);
                SpriteDraw_Emit(s);
            }
        }
    }
}

void SoundTest_RenderSpeakers(SoundTestScreen *st)
{
    SpriteInstance *s = &st->speakerSprite;
    u8 i;

    for (i = 0; i < 2; i++) {
        s->x = -gBgScrollShadow[1][0] + 56;
        s->y = -gBgScrollShadow[1][1] + 90;

        s->y += I(st->qSpeakerOffsetY);

        if (i != 0) {
            s->frameFlags &= ~0x400;
            s->x += 48;
            s->x += I(st->qSpeakerOffsetX);
        } else {
            s->frameFlags |= 0x400;
            s->x -= I(st->qSpeakerOffsetX);
        }

        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void SoundTest_InitSprites(SoundTestScreen *st)
{
    TileLoadEntryAnimFirst *unusedTileInfo;
    SpriteInstance *s;
    u8 i;

    st->headlineSprite.tiles = st->vramNext;
    st->vramNext += kSoundTestHeadlineTiles[st->language].tileCount * TILE_SIZE_4BPP;
    {
        SpriteInstance *s = &st->headlineSprite;
        s->animId = kSoundTestHeadlineTiles[st->language].animId;
        s->variant = kSoundTestHeadlineTiles[st->language].variant;
        s->lastVariantId = 0xFF;
        s->x = (s16)st->headlinePosX;
        s->y = (s16)st->headlinePosY;
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }
    {
        SpriteInstance *s = &st->controlsSprite;
        s->tiles = st->vramNext;
        st->vramNext += 0x280;
        s->animId = kSoundTestControlsHintTiles[st->language].animId;
        s->variant = kSoundTestControlsHintTiles[st->language].variant;
        s->lastVariantId = -1;
        s->x = (s16)st->controlsPosX;
        s->y = (s16)st->controlsPosY;
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }
    {
        SpriteInstance *s = &st->playStateSprite;
        s->tiles = st->vramNext;
        st->vramNext += 0x180;
        s->animId = kSoundTestPlayStateTiles[(st->language * 2) + st->isPlaying].animId;
        s->variant = kSoundTestPlayStateTiles[(st->language * 2) + st->isPlaying].variant;
        s->lastVariantId = -1;
        s->x = st->controlsPosX + 0x40;
        s->y = (s16)st->controlsPosY;
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < 3; i++) {
        SpriteInstance *s = &st->digitSprites[i];
        s->tiles = st->vramNext;
        st->vramNext += kSoundTestDigitTiles[0].tileCount * TILE_SIZE_4BPP;
        s->animId = kSoundTestDigitTiles[0].animId;
        s->variant = kSoundTestDigitTiles[0].variant;
        s->lastVariantId = -1;
        s->x = st->songNumberPosX;
        s->y = st->songNumberPosY;
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = &st->frameSprite;
        s->tiles = st->vramNext;
        st->vramNext += kSoundTestFrameTile.tileCount * TILE_SIZE_4BPP;
        s->animId = kSoundTestFrameTile.animId;
        s->variant = kSoundTestFrameTile.variant;
        s->lastVariantId |= ~0;
        s->x = st->framePosX;
        s->y = st->framePosY;
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }
    {
        SpriteInstance *s = &st->speakerSprite;
        s->tiles = st->vramNext;
        st->vramNext += kSoundTestSpeakerTile.tileCount << 5;
        s->animId = kSoundTestSpeakerTile.animId;
        s->variant = kSoundTestSpeakerTile.variant;
        s->lastVariantId |= ~0;
        s->x = I(st->qSpeakerOffsetX);
        s->y = I(st->qSpeakerOffsetY);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }
}

void SoundTestSongName_TaskInit(void)
{
    SoundTestSongTitle *name = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *glyphSprite;
    s32 nextBatchStart;
    u8 unusedByte;
    u8 i;

    i = name->phase;
    if ((s32)i < (s32)(i + 8)) {
        do {
            glyphSprite = &name->sprites[i];
            glyphSprite->tiles = name->vramNext;
            name->vramNext += 0x80;
            glyphSprite->animId = kSoundTestSongNameCharTile.animId;
            glyphSprite->variant = kSoundTestSongNameCharTile.variant;
            glyphSprite->lastVariantId = 0xFF;
            glyphSprite->x = 0;
            glyphSprite->y = 0;
            glyphSprite->oamOrderBits = 0;
            glyphSprite->scriptPos = 0;
            glyphSprite->qFrameTimer = 0;
            glyphSprite->playbackRate = 0x10;
            glyphSprite->paletteSlot = 9;
            glyphSprite->frameFlags = 0x40000;
            SpriteAnim_Step(glyphSprite);
            i += 1;
        } while ((s32)i < (s32)(name->phase + 8));
    }
    nextBatchStart = name->phase + 8;
    if (nextBatchStart > 0x17) {
        if (0x20000 & gCoreFlags) {
            PaletteFilter_UploadObjThroughMap(kSoundTestSongNamePalette, 0xF0U, 0x10U);
        } else {
            DmaCopy16(3, kSoundTestSongNamePalette, &gObjPaletteShadow[0xF0], 0x20);
            gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
        }
        name->phase = 0U;
        gRunningTask->entryFn = SoundTestSongName_TaskDisplay;
        return;
    }
    name->phase = (u8)nextBatchStart;
}

typedef struct {
    /* 0x00 */ u8 charCount;
    /* 0x01 */ u8 charCodes[32];
    /* 0x21 */ u8 pad21[7];
} SongTitleEntry;
extern const SongTitleEntry kSoundTestTrackTitles[123];

void SoundTestSongName_RenderTitle(SoundTestSongTitle *songName)
{
    SpriteInstance *s;
    void *unusedPtr;
    u8 nameSize;
    u8 i;

    for (i = 0; i < kSoundTestTrackTitles[*songName->songIndexPtr].charCount; i++) {
        {
            s = &songName->sprites[i];
            if (kSoundTestTrackTitles[*songName->songIndexPtr].charCodes[i] != 0x30) {
                s->animId = kSoundTestSongNameCharTile.animId;
                s->variant = (kSoundTestSongNameCharTile.variant + kSoundTestTrackTitles[*songName->songIndexPtr].charCodes[i]) - 0x20;
                s->lastVariantId = -1;
                s->x = -gBgScrollShadow[1][0] + I(songName->qTextX) + (i * 8);
                s->y = I(songName->qTextY);
                SpriteAnim_Step(s);
                SpriteDraw_Emit(s);
            }
        }
    }
}

void SoundTest_TaskBoot(void)
{
    SoundTestScreen *st;

    st = TASK_PAYLOAD(gRunningTask);
    if (gBgScrollShadow[1][0] > -30) {
        st->songNameTask = SoundTestSongName_Create(&st->selectedSongIndex, st->activeFlagPtr, st->vramNext);
        st->songNameTaskStarted = 1;
        gRunningTask->entryFn = SoundTest_TaskMain;
    }
}

void SoundTest_UpdateUiPositions(SoundTestScreen *st)
{
    st->controlsPosX = 24 - gBgScrollShadow[1][0];
    st->controlsPosY = 135 - gBgScrollShadow[1][1];
    st->headlinePosX = 25 - gBgScrollShadow[1][0];
    st->headlinePosY = 25 - gBgScrollShadow[1][1];
    st->bgZoomCenterX = -gBgScrollShadow[1][0] + 80;
    st->bgZoomCenterY = -gBgScrollShadow[1][1] + 92;
    st->songNumberPosX = -gBgScrollShadow[1][0] + 80;
    st->songNumberPosY = -gBgScrollShadow[1][1] + 92;
}

void SoundTest_UpdateSpeakerBounce(SoundTestScreen *st)
{
    s32 offsetX;
    s32 nextOffsetX;

    offsetX = st->qSpeakerOffsetX;
    if (offsetX <= 0x9FF) {
        nextOffsetX = offsetX + 0x60;
        st->qSpeakerOffsetX = nextOffsetX;
        if (nextOffsetX > 0x9FF) {
            st->qSpeakerOffsetX = 0;
        }
    }
    st->qSpeakerOffsetY = 0;
}

void SoundTest_RenderHeadline(SoundTestScreen *st)
{
    SpriteInstance *s = &st->headlineSprite;
    s->animId = kSoundTestHeadlineTiles[st->language].animId;
    s->variant = kSoundTestHeadlineTiles[st->language].variant;
    s->x = st->headlinePosX;
    s->y = st->headlinePosY;
    SpriteDraw_Emit(s);
}

void SoundTest_UpdateBgZoom(SoundTestScreen *st)
{
    s16 zoom;

    zoom = (s16)st->bgZoom;
    BgLayer_ComputeAffineReg(0U, zoom, zoom, 0x40, 0x40, (s16)(s32)(s16)st->bgZoomCenterX, (s16)(s32)(s16)st->bgZoomCenterY, gBgAffineParams);
}

void SoundTest_OnDestroy(TaskNode *t) { }

struct TaskNode *SoundTestSongName_Create(s16 *songIndexPtr, u8 *activeFlag, u8 *vramBase)
{
    struct TaskNode *t = Tasks_Spawn(SoundTestSongName_TaskInit, sizeof(SoundTestSongTitle), 0x100U, 0U, SoundTestSongName_OnDestroy);
    SoundTestSongTitle *name = TASK_PAYLOAD(t);

    name->activeFlagPtr = activeFlag;
    name->songIndexPtr = songIndexPtr;
    name->phase = 0;
    name->reservedC = 0;
    name->qTextX = 0x2300;
    name->qTextY = 0x3C00;
    name->vramNext = vramBase;

    return t;
}

void SoundTestSongName_OnDestroy(TaskNode *task) { }

void SoundTestSongName_TaskDisplay(void)
{
    SoundTestSongTitle *name = TASK_PAYLOAD(gRunningTask);
    if ((s32)gBgScrollShadow[1][0] >= -0x14) {
        name->phase = 1U;
        SoundTestSongName_RenderTitle(name);
        SoundTestSongName_Noop(name);
        return;
    }
    if (name->phase != 0) {
        Tasks_Kill(gRunningTask);
    }
}

void SoundTestSongName_Noop(SoundTestSongTitle *name) { }
