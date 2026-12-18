#include "global.h"
#include "core.h"
#include "gba/defines.h"
#include "flags.h"
#include "lib/m4a/m4a.h"
#include "lib/agb_flash/agb_flash.h"
#include "lib/agb_flash/flash_internal.h"
#include "malloc_ewram.h"
#include "malloc_vram.h"
#include "game/save.h"
#include "game/sa3/stage/stage.h"
#include "constants/characters.h"
#include "constants/zones.h"

void SaveGame_ClampFields(SaveProfile *save);
void SaveGame_BlankSector(SaveSectorImage *sector, u32 playerId);
void SaveGame_DecodeSector(SaveProfile *save, SaveSectorImage *sector);
u16 SaveGame_EraseFlashSector(s16 sectorId);
s16 SaveGame_FindNewestSector(void);
void SceneSwitch_ResetToCallback(NoArgCallback sceneInitFn, u16 color);
void SceneSwitch_TaskRunCallback(void);
s32 SaveGame_WriteToFlash(void);
s16 SaveGame_LoadNewestSector(void);
bool16 SaveGame_HasUnsavedChanges(void);
u32 SaveGame_SumSectorWords(SaveSectorImage *sector);
s16 SaveGame_ReadValidSector(s16 sectorId, SaveSectorImage *sector);

extern void MpLobby_SetLinkGraceFrames(u8 param0);

// TODO: Name likely inaccurate
typedef struct SceneSwitchPending {
    NoArgCallback sceneInit;
    u16 backdropColor;
    u8 reserved;
} SceneSwitchPending;

void SceneSwitch_TaskResetHeaps(void)
{
    struct TaskNode **pTask = &gRunningTask;

    VramHeap_ClearAll();
    EwramHeap_Setup();

    gDisplayControl = DISPCNT_OBJ_1D_MAP;

    gBgControlRegs[0] = BGCNT_CHARBASE(0) | BGCNT_SCREENBASE(7);
    gBgControlRegs[1] = BGCNT_CHARBASE(1) | BGCNT_SCREENBASE(15);
    gBgControlRegs[2] = BGCNT_CHARBASE(2) | BGCNT_SCREENBASE(23);
    gBgControlRegs[3] = BGCNT_CHARBASE(3) | BGCNT_SCREENBASE(31);

    gBlendRegs.ctrlBits = 0;
    gBlendRegs.alphaWeights = 0;
    gBlendRegs.fadeAmount = 0;

    (*pTask)->entryFn = SceneSwitch_TaskRunCallback;
}

void SaveGame_FillNewGameDefaults(SaveProfile *save, u32 playerId)
{
    s16 i, j;
    save->playerId = playerId;
    for (i = 0; i < (s32)ARRAY_COUNT(save->profileName); i++) {
        save->profileName[i] = -1;
    }

    save->characterUnlockMask = PLAYABLE_SET_STARTER;
    save->zoneUnlockCount = ZONE_INDEX_0 + 1;
    save->resumeZone = 0;

    for (i = 0; i < (s32)ARRAY_COUNT(save->chaoFoundMask); i++) {
        save->chaoFoundMask[i] = 0;
    }

    for (i = 0; i < (s32)ARRAY_COUNT(save->keyCounts); i++) {
        save->keyCounts[i] = 0;
    }

    for (i = 0; i < (s32)ARRAY_COUNT(save->stageClearBits); i++) {
        u8 *ptr = (u8 *)save->stageClearBits;
        ptr[i] = 0;
    }

    save->emeraldMask = EMERALD_FOUND_MASK_EMPTY;
    save->featureUnlockBits = 0;
    save->progressFlags = 0;
    save->startingLives = 2; /* Live count on new game/startup? */
    save->reserved5B = 0;
    save->reserved5C = 0;
    save->reserved5D = 0;
    save->vsWinTotal = 0;
    save->vsLossTotal = 0;
    save->vsDrawTotal = 0;

    {
        VsOpponentRecord *records = &ACTIVE_SAVE_PTR->opponentRecords[0];
        for (i = 0; i < (s32)ARRAY_COUNT(ACTIVE_SAVE_PTR->opponentRecords); i++, records++) {
            records->inUse = FALSE;
            records->wins = 0;
            records->lossCount = 0;
            records->drawCount = 0;

            records->playerId = 0;

            for (j = 0; j < (s32)ARRAY_COUNT(records[0].opponentName); j++) {
                records->opponentName[j] = 0;
            }
        };
    }

    {
        CourseTimeEntry *record = (CourseTimeEntry *)&save->bestTimes.entries[0][0][0];
        for (i = 0; i < (u16)(sizeof(save->bestTimes) / sizeof(CourseTimeEntry)); i++, record++) {
            record->mainCharacter = CHARACTER_VOID;
            record->partnerCharacter = CHARACTER_VOID;
            record->time = COURSE_TIME_LIMIT;
        }
    }

    for (i = 0; i < (s32)ARRAY_COUNT(save->medalBits); i++) {
        for (j = 0; j < (s32)ARRAY_COUNT(save->medalBits[0]); j++) {
            save->medalBits[i][j] = 0;
        }
    }

    save->padBindings.keyJump = A_BUTTON;
    save->padBindings.attack = B_BUTTON;
    save->padBindings.keyTrick = R_BUTTON;

    save->difficulty = DIFFICULTY_LEVEL_STANDARD;
    save->disableTimeLimit = FALSE;
    save->language = 1;

    SaveGame_ClampFields(save);
}

void SaveGame_GrantFullCompletion(SaveProfile *save)
{
    s16 i, j;

    save->playerId = 0;

    for (i = 0; i < (s32)ARRAY_COUNT(save->profileName); i++) {
        save->profileName[i] = 0xFFFF;
    }

    save->characterUnlockMask = PLAYABLE_SET_FULL;
    save->zoneUnlockCount = 9;
    save->resumeZone = ZONE_INDEX_0;

    for (i = 0; i < (s32)ARRAY_COUNT(save->chaoFoundMask); i++) {
        save->chaoFoundMask[i] = 0x3FF;
    }

    for (i = 0; i < (s32)ARRAY_COUNT(save->keyCounts); i++) {
        save->keyCounts[i] = 9;
    }

    for (i = 0; i < (s32)ARRAY_COUNT(save->stageClearBits); i++) {
        save->stageClearBits[i] = 0x7F; // = (ZoneClearBits) { 1, 1, 1, 1, 1, 1, 1 };
    }

    save->emeraldMask = EMERALD_FOUND_MASK_FULL;
    save->featureUnlockBits = 0x7F;
    save->progressFlags = 0x31;
    save->startingLives = 9;

    save->reserved5B = 0;
    save->reserved5C = 0;
    save->reserved5D = 0;

    save->vsWinTotal = 0;
    save->vsLossTotal = 0;
    save->vsDrawTotal = 0;

    {
        VsOpponentRecord *vsRecs = &ACTIVE_SAVE_PTR->opponentRecords[0];
        for (i = 0; i < (s32)ARRAY_COUNT(ACTIVE_SAVE_PTR->opponentRecords); i++, vsRecs++) {
            vsRecs->inUse = 0;
            vsRecs->wins = 0;
            vsRecs->lossCount = 0;
            vsRecs->drawCount = 0;
            vsRecs->playerId = 0;

            for (j = 0; j < (s32)ARRAY_COUNT(vsRecs->opponentName); j++) {
                vsRecs->opponentName[j] = 0;
            }
        }
    }

    {
        CourseTimeEntry *timeRecs = &save->bestTimes.entries[0][0][0];
        for (i = 0; i < (s16)(sizeof(save->bestTimes) / sizeof(save->bestTimes.entries[0][0][0])); i++, timeRecs++) {
            timeRecs->mainCharacter = CHARACTER_VOID;
            timeRecs->partnerCharacter = CHARACTER_VOID;
            timeRecs->time = COURSE_TIME_LIMIT;
        }
    }

    {
        for (i = 0; i < (s32)ARRAY_COUNT(save->medalBits); i++) {
            for (j = 0; j < (s32)ARRAY_COUNT(save->medalBits[0]); j++) {
                save->medalBits[i][j] = 0x07; // =  (MedalBits) { 1, 1, 1 };
            }
        }
    }

    save->padBindings.keyJump = A_BUTTON;
    save->padBindings.attack = B_BUTTON;
    save->padBindings.keyTrick = R_BUTTON;

    save->difficulty = DIFFICULTY_LEVEL_STANDARD;
    save->disableTimeLimit = FALSE;
    save->language = 1;
}

void SaveGame_ClampFields(SaveProfile *save)
{
    s16 i, j, k;

    // Set to 'TRUE' if an invalid customKey was set.
    bool32 customButtonsAreInvalid = FALSE;

    for (i = 0; i < (s16)(s32)ARRAY_COUNT(save->profileName); i++) {
        if ((save->profileName[i] >= 270) && save->profileName[i] != 0xFFFF) {
            save->profileName[i] = 0x00F1;
        }
    }

    save->characterUnlockMask &= PLAYABLE_SET_FULL;

    if (save->zoneUnlockCount > 9)
        save->zoneUnlockCount = 9; // NONAGGRESSION+1

    if (save->resumeZone > ZONE_INDEX_6)
        save->resumeZone = ZONE_INDEX_0;

    for (i = 0; i < (s32)ARRAY_COUNT(save->chaoFoundMask); i++) {
        save->chaoFoundMask[i] &= 0x3FF;
    }

    for (i = 0; i < (s32)ARRAY_COUNT(save->stageClearBits); i++) {
        save->stageClearBits[i] &= 0x7F; // = (ZoneClearBits) { 1, 1, 1, 1, 1, 1, 1 };
    }

    save->emeraldMask &= EMERALD_FOUND_MASK_FULL;
    save->featureUnlockBits &= 0x07;
    save->progressFlags &= 0x0031;

    save->reserved5B = 0;
    save->reserved5C = 0;
    save->reserved5D = 0;
    save->reserved63 = 0;

    for (i = 0; i < (s32)ARRAY_COUNT(save->opponentRecords); i++) {
        for (j = 0; j < (s32)ARRAY_COUNT(save->opponentRecords[0].opponentName); j++) {
            if (!(save->opponentRecords[i].opponentName[j] < 270) && (save->opponentRecords[i].opponentName[j] != 0xFFFF))
                save->opponentRecords[i].opponentName[j] = 0xF1;
        }

        if (save->opponentRecords[i].inUse > 1)
            save->opponentRecords[i].inUse = 1;
    }

#define ZONE_LOOP_VAR i
#define ACT_LOOP_VAR  j
#define RANK_LOOP_VAR k
    {
        for (ZONE_LOOP_VAR = 0; ZONE_LOOP_VAR < (s32)ARRAY_COUNT(save->bestTimes.entries); ZONE_LOOP_VAR++) {
            for (ACT_LOOP_VAR = 0; ACT_LOOP_VAR < (s32)ARRAY_COUNT(save->bestTimes.entries[0]); ACT_LOOP_VAR++) {
                for (RANK_LOOP_VAR = 0; RANK_LOOP_VAR < (s32)ARRAY_COUNT(save->bestTimes.entries[0][0]); RANK_LOOP_VAR++) {
                    if (!(save->bestTimes.entries[ZONE_LOOP_VAR][ACT_LOOP_VAR][RANK_LOOP_VAR].mainCharacter < PLAYER_NAME_CAPACITY - 1)) {
                        save->bestTimes.entries[ZONE_LOOP_VAR][ACT_LOOP_VAR][RANK_LOOP_VAR].mainCharacter = CHARACTER_VOID;
                    }

                    if (!(save->bestTimes.entries[ZONE_LOOP_VAR][ACT_LOOP_VAR][RANK_LOOP_VAR].partnerCharacter < PLAYER_NAME_CAPACITY - 1)) {
                        save->bestTimes.entries[ZONE_LOOP_VAR][ACT_LOOP_VAR][RANK_LOOP_VAR].partnerCharacter = CHARACTER_VOID;
                    }

                    if (!(save->bestTimes.entries[ZONE_LOOP_VAR][ACT_LOOP_VAR][RANK_LOOP_VAR].time <= COURSE_TIME_LIMIT)) {
                        save->bestTimes.entries[ZONE_LOOP_VAR][ACT_LOOP_VAR][RANK_LOOP_VAR].time = COURSE_TIME_LIMIT;
                    }
                }
            }
        }
    }
#undef RANK_LOOP_VAR
#undef ACT_LOOP_VAR
#undef ZONE_LOOP_VAR

    if (((u16)(save->padBindings.keyJump - 1) > A_BUTTON) && save->padBindings.keyJump != R_BUTTON) {
        customButtonsAreInvalid = TRUE;
    }

    if (((u16)(save->padBindings.attack - 1) > A_BUTTON) && save->padBindings.attack != R_BUTTON) {
        customButtonsAreInvalid = TRUE;
    }

    if (((u16)(save->padBindings.keyTrick - 1) > A_BUTTON) && save->padBindings.keyTrick != R_BUTTON) {
        customButtonsAreInvalid = TRUE;
    }

    if ((u16)(save->padBindings.keyJump | save->padBindings.attack | save->padBindings.keyTrick) != (A_BUTTON | B_BUTTON | R_BUTTON)) {
        customButtonsAreInvalid = TRUE;
    }

    if (customButtonsAreInvalid) {
        // Set standard key-layout.
        save->padBindings.keyJump = A_BUTTON;
        save->padBindings.attack = B_BUTTON;
        save->padBindings.keyTrick = R_BUTTON;
    }

    if (save->difficulty > 2)
        save->difficulty = 0;

    if (save->disableTimeLimit > 1)
        save->disableTimeLimit = 0;

    if (save->language > 5)
        save->language = 1;
}

void SaveGame_BlankSector(SaveSectorImage *sector, u32 playerId)
{
    s16 i;

    CPU_FILL(0, sector, sizeof(SaveSectorImage), 32);

    sector->head.signature = SAVE_SIGNATURE_VALUE;
    sector->playerId = playerId;

    for (i = 0; i < (s32)ARRAY_COUNT(sector->profileName); i++) {
        sector->profileName[i] = 0xFFFF;
    }

    sector->reserved18 = 0;
    sector->characterUnlockMask = PLAYABLE_SET_STARTER;
    sector->zoneUnlockCount = ZONE_INDEX_0 + 1;
    sector->resumeZone = ZONE_INDEX_0;
    sector->reserved1C = 0;

    {
        CourseTimeEntry *record = &sector->bestTimes.entries[0][0][0];
        for (i = 0; i < (s32)ARRAY_LEN_3D(sector->bestTimes.entries); i++, record++) {
            record->mainCharacter = CHARACTER_VOID;
            record->partnerCharacter = CHARACTER_VOID;
            record->time = COURSE_TIME_LIMIT;
        }
    }

    sector->padBindings.keyJump = (u8)A_BUTTON;
    sector->padBindings.attack = (u8)B_BUTTON;
    sector->padBindings.keyTrick = (u8)(R_BUTTON >> 6);

    sector->difficulty = 0;
    sector->disableTimeLimit = 0;
    sector->language = 1;

    sector->checksum = SaveGame_SumSectorWords(sector);
}

s32 SaveGame_ProgramFlashSector(s16 sectorId, SaveSectorImage *sector)
{
    u16 bfrIE;
    u16 bfrIME;
    u16 bfrDispstat;

    u32 result;

    m4aMPlayAllStop();
    m4aSoundVSyncOff();

    gCoreFlags |= FLAGS_BLOCK_SOFT_RESET;
    bfrIE = REG_IE;
    bfrIME = REG_IME;
    bfrDispstat = REG_DISPSTAT;

    REG_IE = 0;
    REG_IME = 0;
    REG_DISPSTAT = 0;

    gCoreFlags &= ~SYS_FLAG_HBLANK_BUFFER_COPY;
    DmaStop(0);
    DmaStop(1);
    DmaStop(2);
    DmaStop(3);

    result = ProgramFlashSectorAndVerifyNBytes(sectorId, sector, sizeof(*sector));

    REG_IE = bfrIE;
    REG_IME = bfrIME;
    REG_DISPSTAT = bfrDispstat;

    m4aSoundVSyncOn();

    gCoreFlags &= ~FLAGS_BLOCK_SOFT_RESET;

    return result;
}

u16 SaveGame_EraseFlashSector(s16 sectorId)
{
    u16 bfrIE;
    u16 bfrIME;
    u16 bfrDispstat;

    u16 result;

    m4aMPlayAllStop();
    m4aSoundVSyncOff();

    gCoreFlags |= FLAGS_BLOCK_SOFT_RESET;
    bfrIE = REG_IE;
    bfrIME = REG_IME;
    bfrDispstat = REG_DISPSTAT;

    REG_IE = 0;
    REG_IME = 0;
    REG_DISPSTAT = 0;

    gCoreFlags &= ~SYS_FLAG_HBLANK_BUFFER_COPY;
    DmaStop(0);
    DmaStop(1);
    DmaStop(2);
    DmaStop(3);

    result = EraseFlashSector(sectorId);

    REG_IE = bfrIE;
    REG_IME = bfrIME;
    REG_DISPSTAT = bfrDispstat;

    m4aSoundVSyncOn();

    gCoreFlags &= ~FLAGS_BLOCK_SOFT_RESET;

    return result;
}

void SaveGame_EncodeSector(SaveSectorImage *sector, SaveProfile *save)
{
    s16 i;
    s16 j;
    s16 k;

    sector->head.signature = 0x47544E4C;
    sector->head.sectorIndex += 1;
    sector->playerId = save->playerId;

    for (i = 0; i < 6; i++) {
        sector->profileName[i] = save->profileName[i];
    }

    sector->reserved18 = 0;
    sector->characterUnlockMask = save->characterUnlockMask;
    sector->zoneUnlockCount = save->zoneUnlockCount;
    sector->resumeZone = save->resumeZone;
    sector->reserved1C = 0;

    for (i = 0; i < 7; i++) {
        sector->chaoFoundMask[i] = save->chaoFoundMask[i];
    }

    for (i = 0; i < 7; i++) {
        sector->keyCounts[i] = save->keyCounts[i];
    }

    for (i = 0; i < 9; i++) {
        sector->stageClearBits[i] = save->stageClearBits[i];
    }

    for (i = 0; i < 9; i++) {
        for (j = 0; j < 4; j++) {
            sector->medalBits[i][j] = save->medalBits[i][j];
        }
    }

    sector->emeraldMask = save->emeraldMask;
    sector->progressFlags = save->progressFlags;
    sector->featureUnlockBits = save->featureUnlockBits;
    sector->vsWinTotal = save->vsWinTotal;
    sector->vsDrawTotal = save->vsDrawTotal;
    sector->vsLossTotal = save->vsLossTotal;
    sector->reserved67 = 0;

    for (i = 0; i < 10; i++) {
        sector->opponentRecords[i].inUse = save->opponentRecords[i].inUse;
        sector->opponentRecords[i].wins = save->opponentRecords[i].wins;
        sector->opponentRecords[i].drawCount = save->opponentRecords[i].drawCount;
        sector->opponentRecords[i].lossCount = save->opponentRecords[i].lossCount;

        sector->opponentRecords[i].playerId = save->opponentRecords[i].playerId;

        for (j = 0; j < 6; j++) {
            sector->opponentRecords[i].opponentName[j] = save->opponentRecords[i].opponentName[j];
        }
    }

#define ZONE_LOOP_VAR i
#define ACT_LOOP_VAR  j
#define RANK_LOOP_VAR k
    for (ZONE_LOOP_VAR = 0; ZONE_LOOP_VAR < (s32)ARRAY_COUNT(save->bestTimes.entries); ZONE_LOOP_VAR++) {
        for (ACT_LOOP_VAR = 0; ACT_LOOP_VAR < (s32)ARRAY_COUNT(save->bestTimes.entries[0]); ACT_LOOP_VAR++) {
            for (RANK_LOOP_VAR = 0; RANK_LOOP_VAR < (s32)ARRAY_COUNT(save->bestTimes.entries[0][0]); RANK_LOOP_VAR++) {
                sector->bestTimes.entries[ZONE_LOOP_VAR][ACT_LOOP_VAR][RANK_LOOP_VAR].mainCharacter = save->bestTimes.entries[ZONE_LOOP_VAR][ACT_LOOP_VAR][RANK_LOOP_VAR].mainCharacter;
                sector->bestTimes.entries[ZONE_LOOP_VAR][ACT_LOOP_VAR][RANK_LOOP_VAR].partnerCharacter = save->bestTimes.entries[ZONE_LOOP_VAR][ACT_LOOP_VAR][RANK_LOOP_VAR].partnerCharacter;
                sector->bestTimes.entries[ZONE_LOOP_VAR][ACT_LOOP_VAR][RANK_LOOP_VAR].time = save->bestTimes.entries[ZONE_LOOP_VAR][ACT_LOOP_VAR][RANK_LOOP_VAR].time;
            }
        }
    }
#undef RANK_LOOP_VAR
#undef ACT_LOOP_VAR
#undef ZONE_LOOP_VAR

    switch (save->padBindings.keyJump) {
        case A_BUTTON:
            sector->padBindings.keyJump = 1;
            break;
        case B_BUTTON:
            sector->padBindings.attack = 1;
            break;
        case R_BUTTON:
            sector->padBindings.keyTrick = 1;
            break;
    }

    switch (save->padBindings.attack) {
        case A_BUTTON:
            sector->padBindings.keyJump = 2;
            break;
        case B_BUTTON:
            sector->padBindings.attack = 2;
            break;
        case R_BUTTON:
            sector->padBindings.keyTrick = 2;
            break;
    }

    switch (save->padBindings.keyTrick) {
        case A_BUTTON:
            sector->padBindings.keyJump = 4;
            break;
        case B_BUTTON:
            sector->padBindings.attack = 4;
            break;
        case R_BUTTON:
            sector->padBindings.keyTrick = 4;
            break;
    }

    sector->difficulty = save->difficulty;
    sector->disableTimeLimit = save->disableTimeLimit;
    sector->language = save->language;
    sector->reserved367 = 0;
    sector->checksum = SaveGame_SumSectorWords(sector);
}

void SaveGame_DecodeSector(SaveProfile *save, SaveSectorImage *sector)
{
    s16 i;
    s16 j;
    s16 k;

    save->playerId = sector->playerId;

    for (i = 0; i < (s32)ARRAY_COUNT(save->profileName); i++) {
        save->profileName[i] = sector->profileName[i];
    }
    save->startingLives = 0;
    save->characterUnlockMask = sector->characterUnlockMask;
    save->zoneUnlockCount = sector->zoneUnlockCount;
    save->resumeZone = sector->resumeZone;
    save->reserved5B = 0;
    save->reserved5C = 0;
    save->reserved5D = 0;

    for (i = 0; i < (s32)ARRAY_COUNT(save->chaoFoundMask); i++) {
        save->chaoFoundMask[i] = sector->chaoFoundMask[i];
    }

    for (i = 0; i < (s32)ARRAY_COUNT(save->keyCounts); i++) {
        save->keyCounts[i] = sector->keyCounts[i];
    }

    for (i = 0; i < (s32)ARRAY_COUNT(save->stageClearBits); i++) {
        save->stageClearBits[i] = sector->stageClearBits[i];
    }

    for (i = 0; i < (s32)ARRAY_COUNT(save->medalBits); i++) {
        for (j = 0; j < (s32)ARRAY_COUNT(save->medalBits[0]); j++) {
            save->medalBits[i][j] = sector->medalBits[i][j];
        }
    }
    save->emeraldMask = sector->emeraldMask;
    save->progressFlags = sector->progressFlags;
    save->featureUnlockBits = sector->featureUnlockBits;
    save->vsWinTotal = sector->vsWinTotal;
    save->vsDrawTotal = sector->vsDrawTotal;
    save->vsLossTotal = sector->vsLossTotal;
    save->reserved63 = 0;

    for (i = 0; i < (s32)ARRAY_COUNT(save->opponentRecords); i++) {
        save->opponentRecords[i].inUse = sector->opponentRecords[i].inUse;
        save->opponentRecords[i].wins = sector->opponentRecords[i].wins;
        save->opponentRecords[i].drawCount = sector->opponentRecords[i].drawCount;
        save->opponentRecords[i].lossCount = sector->opponentRecords[i].lossCount;
        save->opponentRecords[i].playerId = sector->opponentRecords[i].playerId;

        for (j = 0; j < (s32)ARRAY_COUNT(save->opponentRecords->opponentName); j++) {
            save->opponentRecords[i].opponentName[j] = sector->opponentRecords[i].opponentName[j];
        }
    }

#define ZONE_LOOP_VAR i
#define ACT_LOOP_VAR  j
#define RANK_LOOP_VAR k
    for (ZONE_LOOP_VAR = 0; ZONE_LOOP_VAR < 7; ZONE_LOOP_VAR++) {
        for (ACT_LOOP_VAR = 0; ACT_LOOP_VAR < 4; ACT_LOOP_VAR++) {
            for (RANK_LOOP_VAR = 0; RANK_LOOP_VAR < 5; RANK_LOOP_VAR++) {
                save->bestTimes.entries[ZONE_LOOP_VAR][ACT_LOOP_VAR][RANK_LOOP_VAR].mainCharacter = sector->bestTimes.entries[ZONE_LOOP_VAR][ACT_LOOP_VAR][RANK_LOOP_VAR].mainCharacter;
                save->bestTimes.entries[ZONE_LOOP_VAR][ACT_LOOP_VAR][RANK_LOOP_VAR].partnerCharacter = sector->bestTimes.entries[ZONE_LOOP_VAR][ACT_LOOP_VAR][RANK_LOOP_VAR].partnerCharacter;
                save->bestTimes.entries[ZONE_LOOP_VAR][ACT_LOOP_VAR][RANK_LOOP_VAR].time = sector->bestTimes.entries[ZONE_LOOP_VAR][ACT_LOOP_VAR][RANK_LOOP_VAR].time;
            }
        }
    }
#undef RANK_LOOP_VAR
#undef ACT_LOOP_VAR
#undef ZONE_LOOP_VAR

    switch (sector->padBindings.keyJump) {
        case 1:
            save->padBindings.keyJump = A_BUTTON;
            break;
        case 2:
            save->padBindings.attack = A_BUTTON;
            break;
        case 4:
            save->padBindings.keyTrick = A_BUTTON;
            break;
    }

    switch (sector->padBindings.attack) {
        case 1:
            save->padBindings.keyJump = B_BUTTON;
            break;
        case 2:
            save->padBindings.attack = B_BUTTON;
            break;
        case 4:
            save->padBindings.keyTrick = B_BUTTON;
            break;
    }

    switch (sector->padBindings.keyTrick) {
        case 1:
            save->padBindings.keyJump = R_BUTTON;
            break;
        case 2:
            save->padBindings.attack = R_BUTTON;
            break;
        case 4:
            save->padBindings.keyTrick = R_BUTTON;
            break;
    }

    save->difficulty = sector->difficulty;
    save->disableTimeLimit = sector->disableTimeLimit;
    save->language = sector->language;
    save->reserved367 = 0;
}

s16 SaveGame_FindWriteSector(void)
{
    SaveSectorHead headers[SECTORS_PER_BANK];
    s16 sectorId;
    s16 outSectorId;
    u32 lowestSeq;
    u32 highestSeq;

    highestSeq = 0;
    lowestSeq = -1U;
    outSectorId = -1;

    if (gCoreFlags & SYS_FLAG_SAVE_UNAVAILABLE) {
        return -1;
    }

    for (sectorId = 0; sectorId < SECTORS_PER_BANK; sectorId++) {
        ReadFlash(sectorId, 0U, &headers[sectorId], sizeof(headers[0]));

        if (headers[sectorId].signature != SAVE_SIGNATURE_VALUE) {
            return sectorId;
        }

        if (headers[sectorId].sectorIndex > highestSeq) {
            highestSeq = headers[sectorId].sectorIndex;
        }

        if (headers[sectorId].sectorIndex < lowestSeq) {
            lowestSeq = headers[sectorId].sectorIndex;
            outSectorId = sectorId;
        }
    }

    if (highestSeq != -1) {
        return outSectorId;
    } else {
        lowestSeq = highestSeq;

        for (sectorId = 0; sectorId < SECTORS_PER_BANK; sectorId++) {
            if ((headers[sectorId].sectorIndex > -0x100) && (headers[sectorId].sectorIndex <= lowestSeq)) {
                lowestSeq = headers[sectorId].sectorIndex;
                outSectorId = sectorId;
            }
        }
    }

    return outSectorId;
}

s16 SaveGame_FindNewestSector(void)
{
    SaveSectorHead headers[SECTORS_PER_BANK];
    s16 sectorId;
    s16 outSectorId;
    u32 highestSeq;
    u32 lowestSeq;

    highestSeq = 0;
    lowestSeq = -1U;
    outSectorId = -1;

    if (gCoreFlags & SYS_FLAG_SAVE_UNAVAILABLE) {
        return -2;
    }

    for (sectorId = 0; sectorId < (s32)ARRAY_COUNT(headers); sectorId++) {
        ReadFlash(sectorId, 0U, &headers[sectorId], sizeof(headers[16]));

        if (headers[sectorId].signature != SAVE_SIGNATURE_VALUE) {
            continue;
        }

        if (headers[sectorId].sectorIndex > highestSeq) {
            highestSeq = headers[sectorId].sectorIndex;
            outSectorId = sectorId;
        }

        if (headers[sectorId].sectorIndex < lowestSeq) {
            lowestSeq = headers[sectorId].sectorIndex;
        }
    }

    if (highestSeq == -1) {
        highestSeq = 0;

        for (sectorId = 0; sectorId < SECTORS_PER_BANK; sectorId++) {
            if ((headers[sectorId].sectorIndex < -0x100) && (headers[sectorId].sectorIndex >= highestSeq)) {
                highestSeq = headers[sectorId].sectorIndex;
                outSectorId = sectorId;
            }
        }
    }

    return outSectorId;
}

VsOpponentRecord *SaveGame_FindOrAddVsRecord(u32 playerId, u16 *playerName)
{
    VsOpponentRecord *nextRecord;
    VsOpponentRecord *currRecord;
    s8 i, j;

    for (i = 0; i < 10; i++) {
        currRecord = &ACTIVE_SAVE_PTR->opponentRecords[i];

        if (!currRecord->inUse) {
            break;
        }

        if (currRecord->playerId != playerId)
            continue;

        for (j = 0; j < 6 && currRecord->opponentName[j] == playerName[j]; j++) {
            ;
        }

        if (j == 6) {
            return currRecord;
        }
    }

    if (i == 10) {
        i = 9;
    }

    for (--i; i >= 0; --i) {
        nextRecord = &ACTIVE_SAVE_PTR->opponentRecords[i + 1];
        currRecord = &ACTIVE_SAVE_PTR->opponentRecords[i];
        nextRecord->playerId = currRecord->playerId;
        for (j = 0; j < (s32)ARRAY_COUNT(nextRecord->opponentName); j++) {
            nextRecord->opponentName[j] = currRecord->opponentName[j];
        }
        nextRecord->inUse = currRecord->inUse;
        nextRecord->wins = currRecord->wins;
        nextRecord->lossCount = currRecord->lossCount;
        nextRecord->drawCount = currRecord->drawCount;
    }

    currRecord = &ACTIVE_SAVE_PTR->opponentRecords[0];
    currRecord->playerId = playerId;
    for (i = 0; i < 6; i++) {
        currRecord[0].opponentName[i] = playerName[i];
    }

    currRecord->inUse = 1;
    currRecord->wins = 0;
    currRecord->lossCount = 0;
    currRecord->drawCount = 0;

    return currRecord;
}

void SceneSwitch_ResetToCallback(NoArgCallback sceneInitFn, u16 color)
{
    struct TaskNode *t;
    SceneSwitchPending *mgr;

    gDisplayControl &= ~(DISPCNT_OBJ_ON | DISPCNT_WIN0_ON | DISPCNT_WIN1_ON | DISPCNT_OBJWIN_ON | //
                  DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON);

    REG_DISPCNT = gDisplayControl;
    BG_PLTT[0] = color;

    TASKS_DESTROY_EVERY();
    BG_UPDATE_QUEUE_STALL();
    gBgSpriteListCount = 0;
    VRAM_COPY_QUEUE_STALL();

    t = Tasks_Spawn(SceneSwitch_TaskResetHeaps, sizeof(SceneSwitchPending), 0x1000, 0, NULL);
    mgr = TASK_PAYLOAD(t);
    mgr->sceneInit = sceneInitFn;
    mgr->backdropColor = color;
    mgr->reserved = 0;
}

void SaveGame_ResetToDefaults(u32 playerId)
{
    SaveGame_FillNewGameDefaults(ACTIVE_SAVE_PTR, playerId);
    SaveGame_FillNewGameDefaults(&gSaveGameShadow, playerId);
    SaveGame_BlankSector(&gSaveSectorData, playerId);
}

void SaveGame_WipeFlashAndRewrite()
{
    if (!(gCoreFlags & SYS_FLAG_SAVE_UNAVAILABLE)) {
        s16 i;

        for (i = 0; i < SECTORS_PER_BANK; i++) {
            SaveGame_EraseFlashSector(i);
        }

        SaveGame_WriteToFlash();
        SaveGame_LoadNewestSector();
    }
}

void SaveGame_GrantFullCompletionLoaded(void) { SaveGame_GrantFullCompletion(ACTIVE_SAVE_PTR); }

s32 SaveGame_WriteIfChanged()
{
    if (ACTIVE_PLAY_MODE != GAME_MODE_MP_STORY_COOP || gStageData.playerIndex == PLAYER_SLOT_A) {
        if (SaveGame_HasUnsavedChanges()) {
            return SaveGame_WriteToFlash();
        }
    }

    return 0;
}

s16 SaveGame_LoadFromFlash(void) { return SaveGame_LoadNewestSector(); }

bool16 SaveGame_ExistsOnFlash(void)
{
    SaveSectorHead headers[SECTORS_PER_BANK];
    s16 i;

    if (gCoreFlags & SYS_FLAG_SAVE_UNAVAILABLE) {
        return FALSE;
    }

    for (i = 0; i < (s32)ARRAY_COUNT(headers); i++) {
        ReadFlash(i, 0, &headers[i], 8);

        if (headers[i].signature == SAVE_SIGNATURE_VALUE) {
            return TRUE;
        }
    }

    return FALSE;
}

void SaveGame_UnlockCharacters(u8 characterMask)
{
    ACTIVE_SAVE_PTR->characterUnlockMask |= characterMask;

    MpLobby_SetLinkGraceFrames(60);

    if ((ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) && (gStageData.playerIndex != PLAYER_SLOT_A)) {
        return;
    }

    if (SaveGame_HasUnsavedChanges()) {
        SaveGame_WriteToFlash();
    }
}

/*	Sets a "Chao-Bit", which represents it being collected.
The zone is identified automatically.
(The one you hang around in when executing this function is being chosen) */
void SaveGame_MarkChaoCollected(u16 chaoIndex) { BIT_RAISE(ACTIVE_SAVE_PTR->chaoFoundMask[gStageData.zone], chaoIndex); }

/*	Gets a "Chao-Bit", which represents it (not) being collected. */
u16 SaveGame_IsChaoCollected(u16 ZoneIndex, u16 chaoIndex) { return BIT_TEST_MASK(ACTIVE_SAVE_PTR->chaoFoundMask[ZoneIndex], chaoIndex); }

/* Gets the number of Chao collected in ZONE_LOOP_VAR 'zoneIndex' */
s16 SaveGame_CountZoneChao(u16 zoneIndex)
{
    s16 chaoCount = 0;
    s16 i;

    for (i = 0; i < CHAO_ZONE_QUOTA; i++) {
        if (BIT_EXTRACT(ACTIVE_SAVE_PTR->chaoFoundMask[zoneIndex], i)) {
            chaoCount += 1;
        }
    }

    return chaoCount;
}

void SceneSwitch_TaskRunCallback(void)
{
    SceneSwitchPending *mgr = TASK_PAYLOAD(gRunningTask);

    NoArgCallback func = mgr->sceneInit;

    Tasks_Kill(gRunningTask);

    func();
}

s32 SaveGame_WriteToFlash(void)
{
    SaveProfile *srcSave = ACTIVE_SAVE_PTR;
    SaveProfile *dstSave = &gSaveGameShadow;
    SaveSectorImage *sector = &gSaveSectorData;

    SaveGame_ClampFields(srcSave);
    CpuCopy32(srcSave, dstSave, sizeof(SaveProfile));
    SaveGame_EncodeSector(sector, dstSave);

    {
        s16 sectorId = SaveGame_FindWriteSector();
        if (sectorId < 0) {
            return -1;
        } else {
            return SaveGame_ProgramFlashSector(sectorId, sector);
        }
    }
}

s16 SaveGame_LoadNewestSector(void)
{
    SaveProfile *dstSave = ACTIVE_SAVE_PTR;
    SaveProfile *srcSave = &gSaveGameShadow;
    SaveSectorImage *sector = &gSaveSectorData;
    s16 sectorId;

    sectorId = SaveGame_FindNewestSector();
    if (sectorId < 0) {
        return -1;
    }

    if (SaveGame_ReadValidSector(sectorId, sector)) {
        SaveGame_BlankSector(sector, 0);
    }

    SaveGame_DecodeSector(srcSave, sector);
    SaveGame_ClampFields(srcSave);
    CpuCopy32(srcSave, dstSave, sizeof(SaveProfile));

    return 0;
}

s16 SaveGame_ReadValidSector(s16 sectorId, SaveSectorImage *sector)
{
    u16 probeSectorId = sectorId;
    s16 i;

    for (i = 0; i < SECTORS_PER_BANK; i++) {
        ReadFlash(probeSectorId, 0, sector, sizeof(SaveSectorImage));

        if ((sector->head.signature == SAVE_SIGNATURE_VALUE) && (sector->checksum == SaveGame_SumSectorWords(sector))) {
            return 0;
        }

        SaveGame_EraseFlashSector(probeSectorId);

        if (probeSectorId == 0) {
            probeSectorId = 15;
        } else {
            probeSectorId--;
        }
    }

    return -1;
}

u16 SaveGame_HasUnsavedChanges()
{
    u16 *loadedWord = (u16 *)ACTIVE_SAVE_PTR;
    u16 *shadowWord = (u16 *)&gSaveGameShadow;

    s16 i = 0;
    s32 size = sizeof(SaveProfile) / sizeof(u16);

    for (; i < size; i++, loadedWord++, shadowWord++) {
        if (*loadedWord != *shadowWord) {
            return 1;
        }
    }

    return 0;
}

u32 SaveGame_SumSectorWords(SaveSectorImage *sector)
{
    u8 *ptr = (u8 *)sector;

    u32 checkSum = 0;
    u32 i = 0;

    u32 size = (sizeof(SaveSectorImage) - sizeof(sector->checksum));

    for (; i < size; i += sizeof(u32)) {
        checkSum += *((u32 *)(ptr + i));
    }

    return checkSum;
}
