#include "global.h"
#include "core.h"
#include "flags.h"
#include "malloc_vram.h"
#include "game/sa3/character_select.h"
#include "game/main_menu.h"
#include "stage_entry.h"
#include "palette_filter.h" // PaletteFilter_UploadObjThroughMap
#include "lib/m4a/m4a.h"
#include "game/save.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/songs.h"
#include "constants/tilemaps.h"

static void CharSelect_InitBackgrounds(CharSelectMenu *cs);
void CharSelect_TaskInit(void);
void CharSelect_OnDestroy(struct TaskNode *t);
void CharSelect_InitState(CharSelectMenu *cs);
static void CharSelect_InitSprites(CharSelectMenu *cs);
void CharSelect_WarpToFactory(CharSelectMenu *cs);
bool32 CharSelect_FinishStorySingle(CharSelectMenu *cs);
bool32 CharSelect_FinishStoryCoop(CharSelectMenu *cs);
bool32 CharSelect_FinishTimeAttack(CharSelectMenu *cs);
bool32 CharSelect_FinishCancel(CharSelectMenu *cs);
void CharSelect_ShowCursorCharacter(CharSelectMenu *cs);
void CharSelect_ReadPlayerDpad(CharSelectMenu *cs);
void CharSelect_ReadPartnerDpad(CharSelectMenu *cs);
void CharSelect_DrawArrows(CharSelectMenu *cs);
void CharSelect_DrawHeader(CharSelectMenu *cs);
void CharSelect_DrawPlayerNameTag(CharSelectMenu *cs);
void CharSelect_DrawTeamNameTags(CharSelectMenu *cs);
bool32 CharSelect_StepNameAngle(CharSelectMenu *cs);
bool32 CharSelect_SlideActiveIn(CharSelectMenu *cs);
bool32 CharSelect_RaisePlayerNameTag(CharSelectMenu *cs);
bool32 CharSelect_SlideActiveOut(CharSelectMenu *cs);
bool32 CharSelect_LowerPlayerNameTag(CharSelectMenu *cs);
bool32 CharSelect_StepArrowPulse(CharSelectMenu *cs);
void CharSelect_SlideNameBgIn(CharSelectMenu *cs);
void CharSelect_SlideNameBgOut(CharSelectMenu *cs);
void CharSelect_ShowChosenName(CharSelectMenu *cs);
bool32 CharSelect_FinishSlideRight(CharSelectMenu *cs);
bool32 CharSelect_FinishSlideLeft(CharSelectMenu *cs);
void CharSelect_ApplyScrollTwoBgs(CharSelectMenu *cs);
void CharSelect_UpdateNameAffine(CharSelectMenu *cs);
static void CharSelect_TaskFadeIn(void);
void CharSelect_TaskExit(void);
void CharSelect_TaskChoosePlayer(void);
void CharSelect_TaskSlidePlayerOut(void);
void CharSelect_TaskSlidePlayerIn(void);
void CharSelect_TaskConfirmPlayer(void);
void CharSelect_TaskPreparePartner(void);
void CharSelect_TaskEnterPartnerPick(void);
void CharSelect_TaskFadeInTeam(void);
bool32 CharSelect_SlideChosenPanel(CharSelectMenu *cs, u8 reverse);
void CharSelect_DrawPartnerNameTag(CharSelectMenu *cs);
void CharSelect_ApplyScrollThreeBgs(CharSelectMenu *cs);
void CharSelect_EmptyHandlerB(CharSelectMenu *cs);
bool32 CharSelect_CheckStateIdle(CharSelectMenu *cs, s16 expectedState);
bool32 CharSelect_SlideActivePortrait(CharSelectMenu *cs, u8 reverse);
bool32 CharSelect_SlidePlayerNameTagX(CharSelectMenu *cs, u8 reverse);
bool32 CharSelect_SlideChosenToTeam(CharSelectMenu *cs, u8 reverse);
bool32 CharSelect_SlideActiveToTeam(CharSelectMenu *cs, u8 reverse);
bool32 CharSelect_SlidePlayerTagToTeam(CharSelectMenu *cs, u8 reverse);
bool32 CharSelect_SlidePartnerTagToTeam(CharSelectMenu *cs, u8 reverse);

// returns VRAM tile pointer
void *CharPortrait_Create(void *charListIndexPtr, void *selectStatePtr, void *qPosXPtr, void *qPosYPtr, void *vramStart);
s16 CoopLink_PollZoneSyncSlot0(void);
s16 CoopLink_SendZoneChoice(u8);
s16 CoopLink_SendZoneConfirm(u8);
s16 CoopLink_SendZoneConfirmEcho();
void LinkError_Show(void);
void NewGameOpening_Create(void);
bool32 CharSelect_RaisePartnerNameTag(CharSelectMenu *cs);
bool32 CharSelect_LowerPartnerNameTag(CharSelectMenu *cs);
bool32 CharSelect_SyncPartnerNameTagX(CharSelectMenu *cs);
void CharSelect_TaskChoosePartner(void);
void CharSelect_TaskLinkSetup(void);
static void CharSelect_TaskFadeOut(void);
void CharSelect_TaskCancelPartnerPick(void);
void CharSelect_TaskConfirmPartner(void);
void CharSelect_TaskSlidePartnerOut(void);
void CharSelect_TaskSlidePartnerIn(void);
void CharSelect_TaskCollapseAndFade(void);
void CharSelect_TaskWaitPeerTeam(void);
void CharSelect_TaskAnnounceTeam(void);
void CharSelect_TaskBackRebuild(void);
void CharSelect_RebuildNameBackgrounds(CharSelectMenu *cs);
void CharSelect_ResetNameTagSprites(CharSelectMenu *cs);
void CharSelect_TaskBackSlideIn(void);
void CharSelect_ShowTeamDescription(CharSelectMenu *cs);
void CharSelect_ShowOkBackground(CharSelectMenu *cs);
void CharSelect_TaskResumePlayerPick(void);
bool32 CharSelect_CheckLinkAlive(CharSelectMenu *cs);

extern bool32 CoopLink_PollZoneSyncSlot1(void);
extern u16 CoopLink_PollZoneDoneSlot1(void);
extern void CoopLink_StartZoneSync(void);
extern s16 CoopLink_PollFinishSlot1(void);
extern bool32 CoopLink_SendZoneChoiceSlot1(u8);
extern u16 CoopLink_SendZoneAckSlot1(u8);
extern s16 CoopLink_PollFinishSlot0(void);
extern void MpLobby_Open(void);
extern s16 MpLobby_CheckLink();
extern void TimeRecord_Create(u8 param0);

const u16 kCharSelectTilemapIds[CHARSEL_TILEMAP_COUNT] = { // (comment for clang-format)
    [CHARSEL_TILEMAP_BACKDROP] = TILEMAP_TXT_CHARSELECT_BACKDROP,
    [CHARSEL_TILEMAP_SPARE_1] = 0,
    [CHARSEL_TILEMAP_SPARE_2] = 0,
    [CHARSEL_TILEMAP_SPARE_3] = 0,
    [CHARSEL_TILEMAP_SPARE_4] = 0,
    [CHARSEL_TILEMAP_SPIN_NAMES + CHARACTER_SONIC] = TILEMAP_AFF_CHARSELECT_NAME_SONIC,
    [CHARSEL_TILEMAP_SPIN_NAMES + CHARACTER_CREAM] = TILEMAP_AFF_CHARSELECT_NAME_CREAM,
    [CHARSEL_TILEMAP_SPIN_NAMES + CHARACTER_TAILS] = TILEMAP_AFF_CHARSELECT_NAME_TAILS,
    [CHARSEL_TILEMAP_SPIN_NAMES + CHARACTER_KNUCKLES] = TILEMAP_AFF_CHARSELECT_NAME_KNUCKLES,
    [CHARSEL_TILEMAP_SPIN_NAMES + CHARACTER_AMY] = TILEMAP_AFF_CHARSELECT_NAME_AMY,
    [CHARSEL_TILEMAP_STATIC_NAMES + CHARACTER_SONIC] = TILEMAP_TXT_CHARSELECT_NAME_SONIC,
    [CHARSEL_TILEMAP_STATIC_NAMES + CHARACTER_CREAM] = TILEMAP_TXT_CHARSELECT_NAME_CREAM,
    [CHARSEL_TILEMAP_STATIC_NAMES + CHARACTER_TAILS] = TILEMAP_TXT_CHARSELECT_NAME_TAILS,
    [CHARSEL_TILEMAP_STATIC_NAMES + CHARACTER_KNUCKLES] = TILEMAP_TXT_CHARSELECT_NAME_KNUCKLES,
    [CHARSEL_TILEMAP_STATIC_NAMES + CHARACTER_AMY] = TILEMAP_TXT_CHARSELECT_NAME_AMY,
    [CHARSEL_TILEMAP_SPIN_OK] = TILEMAP_AFF_CHARSELECT_OK,
    [CHARSEL_TILEMAP_SPIN_LOCKED] = TILEMAP_AFF_CHARSELECT_QMARKS,
    [CHARSEL_TILEMAP_LINK_EXTRA] = 0
};
const TileLoadEntryAnimFirst kCharSelectHeaderTiles[1]
    = { { .animId = ANIMATION_CHARSELECT_HEADER_BACKDROP, .variant = 0, .tileCount = ANIM_TILE_BUDGET_VARIANT(ANIMATION_CHARSELECT_HEADER_BACKDROP, 0) } };
const TileLoadEntryAnimFirst kCharSelectBlurbTiles[47] = {
    [(LANG_JA * 8) + 0] = { ANIMATION_CHARSELECT_SELECT_A_CHARACTER_JP, 0, 40 }, //
    [(LANG_JA * 8) + 1] = { ANIMATION_CHARSELECT_SELECT_A_CHARACTER_JP, 1, 40 }, //
    [(LANG_JA * 8) + 2] = { ANIMATION_CHARSELECT_TEAM_DESC_JP, 0, 14 }, //
    [(LANG_JA * 8) + 3] = { ANIMATION_CHARSELECT_TEAM_DESC_JP, 1, 16 }, //
    [(LANG_JA * 8) + 4] = { ANIMATION_CHARSELECT_TEAM_DESC_JP, 2, 16 }, //
    [(LANG_JA * 8) + 5] = { ANIMATION_CHARSELECT_TEAM_DESC_JP, 3, 16 }, //
    [(LANG_JA * 8) + 6] = { ANIMATION_CHARSELECT_TEAM_DESC_JP, 4, 20 }, //
    [(LANG_JA * 8) + 7] = { 0, 0, 0 }, //
    [(LANG_EN * 8) + 0] = { ANIMATION_CHARSELECT_SELECT_A_CHARACTER_EN, 0, 48 }, //
    [(LANG_EN * 8) + 1] = { ANIMATION_CHARSELECT_SELECT_A_CHARACTER_EN, 1, 48 }, //
    [(LANG_EN * 8) + 2] = { ANIMATION_CHARSELECT_TEAM_DESC_EN, 0, 6 }, //
    [(LANG_EN * 8) + 3] = { ANIMATION_CHARSELECT_TEAM_DESC_EN, 1, 20 }, //
    [(LANG_EN * 8) + 4] = { ANIMATION_CHARSELECT_TEAM_DESC_EN, 2, 24 }, //
    [(LANG_EN * 8) + 5] = { ANIMATION_CHARSELECT_TEAM_DESC_EN, 3, 20 }, //
    [(LANG_EN * 8) + 6] = { ANIMATION_CHARSELECT_TEAM_DESC_EN, 4, 24 }, //
    [(LANG_EN * 8) + 7] = { 0, 0, 0 }, //
    [(LANG_DE * 8) + 0] = { ANIMATION_CHARSELECT_SELECT_A_CHARACTER_DE, 0, 50 }, //
    [(LANG_DE * 8) + 1] = { ANIMATION_CHARSELECT_SELECT_A_CHARACTER_DE, 1, 50 }, //
    [(LANG_DE * 8) + 2] = { ANIMATION_CHARSELECT_TEAM_DESC_EN, 0, 6 }, //
    [(LANG_DE * 8) + 3] = { ANIMATION_CHARSELECT_TEAM_DESC_DE, 0, 24 }, //
    [(LANG_DE * 8) + 4] = { ANIMATION_CHARSELECT_TEAM_DESC_DE, 1, 36 }, //
    [(LANG_DE * 8) + 5] = { ANIMATION_CHARSELECT_TEAM_DESC_DE, 2, 20 }, //
    [(LANG_DE * 8) + 6] = { ANIMATION_CHARSELECT_TEAM_DESC_DE, 3, 22 }, //
    [(LANG_DE * 8) + 7] = { 0, 0, 0 }, //
    [(LANG_FR * 8) + 0] = { ANIMATION_CHARSELECT_SELECT_A_CHARACTER_FR, 0, 40 }, //
    [(LANG_FR * 8) + 1] = { ANIMATION_CHARSELECT_SELECT_A_CHARACTER_FR, 1, 34 }, //
    [(LANG_FR * 8) + 2] = { ANIMATION_CHARSELECT_TEAM_DESC_EN, 0, 6 }, //
    [(LANG_FR * 8) + 3] = { ANIMATION_CHARSELECT_TEAM_DESC_FR, 0, 24 }, //
    [(LANG_FR * 8) + 4] = { ANIMATION_CHARSELECT_TEAM_DESC_FR, 1, 18 }, //
    [(LANG_FR * 8) + 5] = { ANIMATION_CHARSELECT_TEAM_DESC_FR, 2, 22 }, //
    [(LANG_FR * 8) + 6] = { ANIMATION_CHARSELECT_TEAM_DESC_FR, 3, 26 }, //
    [(LANG_FR * 8) + 7] = { 0, 0, 0 }, //
    [(LANG_ES * 8) + 0] = { ANIMATION_CHARSELECT_SELECT_A_CHARACTER_ES, 0, 36 }, //
    [(LANG_ES * 8) + 1] = { ANIMATION_CHARSELECT_SELECT_A_CHARACTER_ES, 1, 38 }, //
    [(LANG_ES * 8) + 2] = { ANIMATION_CHARSELECT_TEAM_DESC_EN, 0, 6 }, //
    [(LANG_ES * 8) + 3] = { ANIMATION_CHARSELECT_TEAM_DESC_ES, 0, 28 }, //
    [(LANG_ES * 8) + 4] = { ANIMATION_CHARSELECT_TEAM_DESC_ES, 1, 18 }, //
    [(LANG_ES * 8) + 5] = { ANIMATION_CHARSELECT_TEAM_DESC_ES, 2, 24 }, //
    [(LANG_ES * 8) + 6] = { ANIMATION_CHARSELECT_TEAM_DESC_ES, 3, 32 }, //
    [(LANG_ES * 8) + 7] = { 0, 0, 0 }, //
    [(LANG_IT * 8) + 0] = { ANIMATION_CHARSELECT_SELECT_A_CHARACTER_IT, 0, 34 }, //
    [(LANG_IT * 8) + 1] = { ANIMATION_CHARSELECT_SELECT_A_CHARACTER_IT, 1, 34 }, //
    [(LANG_IT * 8) + 2] = { ANIMATION_CHARSELECT_TEAM_DESC_EN, 0, 6 }, //
    [(LANG_IT * 8) + 3] = { ANIMATION_CHARSELECT_TEAM_DESC_IT, 0, 20 }, //
    [(LANG_IT * 8) + 4] = { ANIMATION_CHARSELECT_TEAM_DESC_IT, 1, 16 }, //
    [(LANG_IT * 8) + 5] = { ANIMATION_CHARSELECT_TEAM_DESC_IT, 2, 16 }, //
    [(LANG_IT * 8) + 6] = { ANIMATION_CHARSELECT_TEAM_DESC_IT, 3, 24 }, //
};
const TileLoadEntryAnimFirst kCharSelectNameLabelTiles[] = {
    //
    { ANIMATION_CHARSELECT_NAMETAG_NAMES_JP, 0, 10 }, //
    { ANIMATION_CHARSELECT_NAMETAG_NAMES_JP, 4, 10 }, //
    { ANIMATION_CHARSELECT_NAMETAG_NAMES_JP, 1, 10 }, //
    { ANIMATION_CHARSELECT_NAMETAG_NAMES_JP, 2, 12 }, //
    { ANIMATION_CHARSELECT_NAMETAG_NAMES_JP, 3, 10 }, //
    { ANIMATION_CHARSELECT_NAMETAG_NAMES_JP, 5, 4 }, //
    { ANIMATION_CHARSELECT_NAMETAG_NAMES_JP, 6, 10 }, //
    { 0, 0, 0 }, //
    { ANIMATION_CHARSELECT_NAMETAG_NAMES, 0, 10 }, //
    { ANIMATION_CHARSELECT_NAMETAG_NAMES, 4, 10 }, //
    { ANIMATION_CHARSELECT_NAMETAG_NAMES, 1, 10 }, //
    { ANIMATION_CHARSELECT_NAMETAG_NAMES, 2, 14 }, //
    { ANIMATION_CHARSELECT_NAMETAG_NAMES, 3, 8 }, //
    { ANIMATION_CHARSELECT_NAMETAG_NAMES, 5, 4 }, //
    { ANIMATION_CHARSELECT_NAMETAG_NAMES, 6, 10 }, //
};
const TileLoadEntryAnimFirst kCharSelectNameTagBackdropTileInfo[1] = { { ANIMATION_CHARSELECT_SINGLE_NAMETAG_BACKDROP, 0, 12 } };
const TileLoadEntryAnimFirst kCharSelectCombinedBackdropTileInfo[1] = { { ANIMATION_CHARSELECT_COMBINED_NAMETAG_BACKDROP, 0, 24 } };
const TileLoadEntryAnimFirst kCharSelectArrowTileInfo[1] = { { ANIMATION_CHARSELECT_ARROW, 0, 16 } };
const TileLoadEntryAnimFirst kCharSelectCrossTileInfo[1] = { { ANIMATION_CHARSELECT_CROSS, 0, 16 } };
const PlayableId kCharSelectSlotCharacters[CHARSEL_ORDER_COUNT] = {
    [CHARSEL_ORDER_SONIC] = (PlayableId)CHARACTER_SONIC,
    [CHARSEL_ORDER_TAILS] = (PlayableId)CHARACTER_TAILS,
    [CHARSEL_ORDER_KNUCKLES] = (PlayableId)CHARACTER_KNUCKLES,
    [CHARSEL_ORDER_CREAM] = (PlayableId)CHARACTER_CREAM,
    [CHARSEL_ORDER_AMY] = (PlayableId)CHARACTER_AMY,
};
const u8 kCharSelectPairNameXJp[PLAYABLE_COUNT * 8][3] = {
    //
    // CHARACTER_SONIC
    { 0x00, 0x00, 0x00 }, //
    { 0x57, 0x76, 0x95 }, //
    { 0x55, 0x74, 0x97 }, //
    { 0x58, 0x77, 0x96 }, //
    { 0x5C, 0x7B, 0x96 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
    // CHARACTER_CREAM
    { 0x58, 0x78, 0x97 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x55, 0x75, 0x98 }, //
    { 0x58, 0x78, 0x97 }, //
    { 0x5C, 0x7C, 0x97 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
    // CHARACTER_TAILS
    { 0x59, 0x7B, 0x9A }, //
    { 0x58, 0x7A, 0x97 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x59, 0x7B, 0x9A }, //
    { 0x5D, 0x7F, 0x9A }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
    // CHARACTER_KNUCKLES
    { 0x58, 0x77, 0x96 }, //
    { 0x57, 0x76, 0x96 }, //
    { 0x55, 0x74, 0x97 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x5C, 0x7B, 0x96 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
    // CHARACTER_AMY
    { 0x58, 0x73, 0x92 }, //
    { 0x57, 0x72, 0x92 }, //
    { 0x55, 0x70, 0x93 }, //
    { 0x59, 0x74, 0x93 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
};
const u8 kCharSelectPairNameXLatin[PLAYABLE_COUNT * 8][3] = {
    // CHARACTER_SONIC
    { 0x00, 0x00, 0x00 }, //
    { 0x5C, 0x78, 0x95 }, //
    { 0x54, 0x6F, 0x94 }, //
    { 0x59, 0x75, 0x94 }, //
    { 0x5F, 0x7C, 0x94 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
    // CHARACTER_CREAM
    { 0x5C, 0x77, 0x94 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x54, 0x6F, 0x94 }, //
    { 0x5A, 0x75, 0x94 }, //
    { 0x5F, 0x7A, 0x93 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
    // CHARACTER_TAILS
    { 0x5B, 0x7F, 0x9C }, //
    { 0x5C, 0x80, 0x9D }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x5A, 0x7E, 0x9C }, //
    { 0x5F, 0x83, 0x9C }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
    // CHARACTER_KNUCKLES
    { 0x5B, 0x79, 0x96 }, //
    { 0x5C, 0x7A, 0x97 }, //
    { 0x54, 0x72, 0x96 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x5F, 0x7D, 0x96 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
    // CHARACTER_AMY
    { 0x5B, 0x74, 0x91 }, //
    { 0x5B, 0x74, 0x91 }, //
    { 0x53, 0x6C, 0x91 }, //
    { 0x59, 0x72, 0x91 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
    { 0x00, 0x00, 0x00 }, //
};
const u16 kCharSelectAnnounceFirst[PLAYABLE_COUNT] = {
    SFX_VOICE_ANNOUNCER_SONIC_LOW, SFX_VOICE_ANNOUNCER_TAILS_LOW, SFX_VOICE_ANNOUNCER_KNUCKLES_LOW,
    SFX_VOICE_ANNOUNCER_CREAM_LOW, SFX_VOICE_ANNOUNCER_AMY_LOW,
};
const u16 kCharSelectAnnounceSecond[PLAYABLE_COUNT] = {
    SFX_VOICE_ANNOUNCER_SONIC_HIGH, SFX_VOICE_ANNOUNCER_TAILS_HIGH, SFX_VOICE_ANNOUNCER_KNUCKLES_HIGH,
    SFX_VOICE_ANNOUNCER_CREAM_HIGH, SFX_VOICE_ANNOUNCER_AMY_HIGH,
};
const u16 kCharSelectConfirmVoices[PLAYABLE_COUNT] = {
    SFX_VOICE_SONIC_OKAY, SFX_VOICE_TAILS_OKAY, SFX_VOICE_KNUCKLES_LETS_GO, SFX_VOICE_CREAM_HERE_WE_GO, SFX_VOICE_AMY_WOOHOO,
};

extern const u8 kCharacterSelectUnlockBits[PLAYABLE_COUNT];

extern const u8 kLinkDebugAsciiGlyphs[0x140];
extern const ColorBits kCharSelectCharacterPalettes[10][16];
extern const ColorBits kCharSelectLockedPalette[16];

void CharSelect_Create(CharSelectEntryKind createIndex)
{
    struct TaskNode *t;
    CharSelectMenu *cs;

    gDisplayControl = DISPCNT_OBJ_ON | DISPCNT_BG0_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_1;
    t = Tasks_Spawn(CharSelect_TaskInit, sizeof(CharSelectMenu), 0x100U, 0, CharSelect_OnDestroy);

    DmaFill32(3, 0, BG_CHAR_ADDR_FROM_BGCNT(2), 0x40);

    gBgFillTiles[2] = 0;
    gBgFillRects[2][0] = 0;
    gBgFillRects[2][1] = 0;
    gBgFillRects[2][2] = -1;
    gBgFillRects[2][3] = 0x40;
    gBgFillTiles[1] = 0;
    gBgFillRects[1][0] = 0;
    gBgFillRects[1][1] = 0;
    gBgFillRects[1][2] = -1;
    gBgFillRects[1][3] = 0x40;
    gBgFillTiles[0] = 0;
    gBgFillRects[0][0] = 0;
    gBgFillRects[0][1] = 0;
    gBgFillRects[0][2] = -1;
    gBgFillRects[0][3] = 0x40;

    cs = TASK_PAYLOAD(t);
    if (createIndex == CHARSEL_ENTRY_FACTORY) {
        cs->fromFactory = 1;
        if (ACTIVE_PLAY_MODE == PLAY_MODE_SOLO) {
            cs->entryKind = CHARSEL_ENTRY_STORY_SOLO;
        } else if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
            cs->entryKind = CHARSEL_ENTRY_STORY_COOP;
        } else if (ACTIVE_PLAY_MODE == PLAY_MODE_TIME_TRIAL || ACTIVE_PLAY_MODE == PLAY_MODE_BOSS_TIME_TRIAL) {
            cs->entryKind = CHARSEL_ENTRY_TA_RESULTS;
        }
    } else {
        cs->entryKind = createIndex;
        cs->fromFactory = 0;
    }

    CharSelect_InitState(cs);
    CharSelect_InitBackgrounds(cs);
    CharSelect_InitSprites(cs);

    m4aMPlayAllStop();
    m4aSongNumStart(BGM_CHARACTER_SELECT);
    gDisplayControl |= DISPCNT_WIN0_ON;
    gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
    gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
    gWindowRegs[WINREG_WININ] |= 0x3F;
    gWindowRegs[WINREG_WINOUT] |= 0x1F;
    gBlendRegs.ctrlBits = 0x3FFF;
    gBlendRegs.fadeAmount = 0x10;
}

void CharSelect_InitState(CharSelectMenu *cs)
{
    s32 playerIndex;
    s32 partnerIndex;
#ifndef NON_MATCHING
    register s32 mask asm("r1");
#else
    s32 mask;
#endif

    cs->language = ACTIVE_SAVE_PTR->language;
    cs->cursorIndex = 0;
    cs->targetIndex = 0;
    cs->menuSlot[CHARSEL_SLOT_LEAD] = 0;
    cs->menuSlot[CHARSEL_SLOT_PARTNER] = 2;
    cs->charAnimState = 0;
    cs->fadeSetupPending = 0;
    cs->announceTimer = 0;
    cs->linkLostFrames = 0;
    cs->reserved00 = 0;
    cs->linkFlags = 0;
    cs->fadeSetupPending = 1;
    cs->qFadeBrightness = 0;
    cs->nameAngle = 0;
    cs->qNameSpinScale = Q(16);
    cs->qPromptX = Q(DISPLAY_CENTER_X);
    cs->qPromptY = Q(17);
    cs->qHeaderX = Q(DISPLAY_CENTER_X);
    cs->qHeaderY = Q(17);
    cs->qBackdropScrollX = Q(0);
    cs->qBackdropScrollY = Q(0);
    cs->qNameBgX = Q(DISPLAY_CENTER_X);
    cs->qNameBgY = Q(DISPLAY_CENTER_Y + 5);
    cs->qNameTextBgX = Q(201);
    cs->qNameTextBgY = Q(22);
    cs->qActiveCharX = Q(DISPLAY_CENTER_X);
    cs->qActiveCharY = Q(DISPLAY_CENTER_Y);
    cs->qChosenCharX = Q(DISPLAY_CENTER_X);
    cs->qChosenCharY = Q(DISPLAY_CENTER_Y);
    cs->qTagPos[CHARSEL_SLOT_LEAD].x = Q(DISPLAY_CENTER_X);
    cs->qTagPos[CHARSEL_SLOT_LEAD].y = Q(DISPLAY_HEIGHT - 15);
    cs->qTagPos[CHARSEL_SLOT_PARTNER].x = Q(DISPLAY_WIDTH + 60);
    cs->qTagPos[CHARSEL_SLOT_PARTNER].y = Q(DISPLAY_HEIGHT - 15);
    cs->qArrowSpread = 0;
    cs->qArrowY = 0;
    cs->portraitTiles[CHARSEL_SLOT_CHOSEN] = NULL;
    cs->portraitTiles[CHARSEL_SLOT_ACTIVE] = NULL;
    playerIndex = gStageData.playerIndex;
    partnerIndex = (gStageData.playerIndex + 1);
    mask = 1;
    partnerIndex &= mask;
    cs->savedCharacters[PLAYER_SLOT_A] = gPlayers[playerIndex].identityBits.character;
    cs->savedCharacters[PLAYER_SLOT_B] = gPlayers[partnerIndex].identityBits.character;
}

static void CharSelect_InitSprites(CharSelectMenu *cs)
{
    u8 *vram = OBJ_VRAM0;

    {
        SpriteInstance *s = &cs->sprHeaderBackdrop;
        s->tiles = vram;
        vram += 45 * TILE_SIZE_4BPP;
        s->animId = kCharSelectHeaderTiles[0].animId;
        s->variant = kCharSelectHeaderTiles[0].variant;
        s->lastVariantId = -1;
        s->x = I(cs->qHeaderX);
        s->y = I(cs->qHeaderY);
        s->oamOrderBits = 0x40;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = &cs->sprDescription;
        s->tiles = vram;
        vram += 50 * TILE_SIZE_4BPP;
        s->animId = kCharSelectBlurbTiles[cs->language * 8].animId;
        s->variant = kCharSelectBlurbTiles[cs->language * 8].variant;
        s->lastVariantId = -1;
        s->x = I(cs->qPromptX);
        s->y = I(cs->qPromptY);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = &cs->sprNameJoiner;
        s->tiles = vram;
        vram += 4 * TILE_SIZE_4BPP;
        s->animId = ANIMATION_CHARSELECT_NAMETAG_NAMES_JP;
        s->variant = 5;
        s->lastVariantId = -1;
        s->x = DISPLAY_CENTER_X;
        s->y = I(cs->qTagPos[CHARSEL_SLOT_LEAD].y);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = &cs->sprArrow;
        s->tiles = vram;
        vram += 16 * TILE_SIZE_4BPP;
        s->animId = kCharSelectArrowTileInfo[0].animId;
        s->variant = kCharSelectArrowTileInfo[0].variant;
        s->lastVariantId = -1;
        s->x = I(cs->qArrowSpread);
        s->y = I(cs->qArrowY);
        s->oamOrderBits = -0x40;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = &cs->sprPlayerName;
        u16 language = (cs->language == 0) ? 0 : 1;
        s32 index = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];
        s->tiles = vram;
        vram += 14 * TILE_SIZE_4BPP;
        s->animId = kCharSelectNameLabelTiles[index + language * sizeof(TileLoadEntryAnimFirst)].animId;
        s->variant = kCharSelectNameLabelTiles[index + language * sizeof(TileLoadEntryAnimFirst)].variant;
        s->lastVariantId = -1;
        s->x = I(cs->qTagPos[CHARSEL_SLOT_LEAD].x);
        s->y = I(cs->qTagPos[CHARSEL_SLOT_LEAD].y);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = &cs->sprPartnerName;
        u16 language = (cs->language == 0) ? 0 : 1;
        s32 index = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];
        s->tiles = vram;
        vram += 14 * TILE_SIZE_4BPP;
        s->animId = kCharSelectNameLabelTiles[index + language * sizeof(TileLoadEntryAnimFirst)].animId;
        s->variant = kCharSelectNameLabelTiles[index + language * sizeof(TileLoadEntryAnimFirst)].variant;
        s->lastVariantId = -1;
        s->x = I(cs->qTagPos[CHARSEL_SLOT_PARTNER].x);
        s->y = I(cs->qTagPos[CHARSEL_SLOT_PARTNER].y);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = &cs->sprNameTagBack;
        s->tiles = vram;
        vram += 24 * TILE_SIZE_4BPP;
        s->animId = kCharSelectNameTagBackdropTileInfo[0].animId;
        s->variant = kCharSelectNameTagBackdropTileInfo[0].variant;
        s->lastVariantId = -1;
        s->x = I(cs->qTagPos[CHARSEL_SLOT_LEAD].x);
        s->y = I(cs->qTagPos[CHARSEL_SLOT_LEAD].y);
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(1);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    cs->portraitTiles[CHARSEL_SLOT_ACTIVE] = vram;
}

static void CharSelect_InitBackgrounds(CharSelectMenu *cs)
{
    BgLayerState *bgA;
    BgLayerState *bgB;
    BgLayerState *bgC;

    // NOTE: gDisplayControl set to DISPCNT_MODE_1

    gBgControlRegs[0] = BGCNT_SCREENBASE(14) | BGCNT_CHARBASE(1) | BGCNT_16COLOR | BGCNT_TXT512x256 | BGCNT_PRIORITY(3);
    gBgScrollShadow[0][0] = 0;
    gBgScrollShadow[0][1] = 0;
    bgA = &cs->bgBackdrop;
    bgA->tileGfx.dstAddr = BG_CHAR_ADDR(1);
    bgA->tileGfx.animId = 0;
    bgA->vramMap = BG_SCREEN_ADDR(14);
    bgA->reserved18 = 0;
    bgA->reserved1A = 0;
    bgA->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_BACKDROP];
    bgA->srcTileX = 0;
    bgA->srcTileY = 0;
    bgA->destTileX = 0;
    bgA->destTileY = 0;
    bgA->viewTilesX = 360 / TILE_WIDTH;
    bgA->viewTilesY = 160 / TILE_WIDTH;
    cs->bgBackdrop.paletteOffset = 0;
    bgA->flags = BGLAYER_FLAGS_SLOT(0);
    BgLayer_RenderTilemap(bgA);

    gBgControlRegs[1] = BGCNT_SCREENBASE(3) | BGCNT_CHARBASE(3) | BGCNT_16COLOR | BGCNT_TXT256x256 | BGCNT_PRIORITY(2);
    gBgScrollShadow[1][0] = 0;
    gBgScrollShadow[1][1] = 0;
    bgB = &cs->bgNameText;
    bgB->tileGfx.dstAddr = BG_CHAR_ADDR(3);
    bgB->tileGfx.animId = 0;
    bgB->vramMap = BG_SCREEN_ADDR(3);
    bgB->reserved18 = 0;
    bgB->reserved1A = 0;
    bgB->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_STATIC_NAMES + CHARACTER_CREAM];
    bgB->srcTileX = 0;
    bgB->srcTileY = 0;
    bgB->destTileX = 0;
    bgB->destTileY = 0;
    bgB->viewTilesX = 128 / TILE_WIDTH;
    bgB->viewTilesY = 128 / TILE_WIDTH;
    cs->bgNameText.paletteOffset = 0;
    bgB->flags = BGLAYER_FLAGS_SLOT(1);
    BgLayer_RenderTilemap(bgB);

    gBgControlRegs[2] = BGCNT_SCREENBASE(27) | BGCNT_CHARBASE(2) | BGCNT_256COLOR | BGCNT_AFF128x128 | BGCNT_PRIORITY(1);
    gBgScrollShadow[2][0] = 0;
    gBgScrollShadow[2][1] = 0;
    bgC = &cs->bgNameAffine;
    bgC->tileGfx.dstAddr = BG_CHAR_ADDR(2);
    bgC->tileGfx.animId = 0;
    bgC->vramMap = BG_SCREEN_ADDR(27);
    bgC->reserved18 = 0;
    bgC->reserved1A = 0;
    bgC->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_SPIN_NAMES + cs->menuSlot[CHARSEL_SLOT_LEAD]];
    bgC->srcTileX = 0;
    bgC->srcTileY = 0;
    bgC->destTileX = 0;
    bgC->destTileY = 0;
    bgC->viewTilesX = 128 / TILE_WIDTH;
    bgC->viewTilesY = 128 / TILE_WIDTH;
    bgC->paletteOffset = 0;
    bgC->flags = BGLAYER_FLAG_AFFINE_HINT | BGLAYER_FLAGS_SLOT(2);
    BgLayer_RenderTilemap(bgC);
}

void CharSelect_TaskLinkSetup(void)
{
    s16 pid;
    s16 sioResult;
    struct TaskNode *t;
    s16 playerIndex;

    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);

    playerIndex = gStageData.playerIndex;
    if (playerIndex == 0) {
        sioResult = CoopLink_SendZoneChoice(0);
    } else {
        sioResult = CoopLink_PollZoneSyncSlot0();
    }

    cs->linkFlags |= (sioResult & 0x10);
    if (sioResult < 0) {
        LinkError_Show();
        return;
    }

    if (cs->entryKind == CHARSEL_ENTRY_STORY_COOP) {
        gPlayers[PLAYER_SLOT_A].identityBits.character = CHARACTER_SONIC;
        gPlayers[PLAYER_SLOT_A].identityBits.partnerIndex = PLAYER_SLOT_B;
        gPlayers[PLAYER_SLOT_B].identityBits.character = CHARACTER_TAILS;
        gPlayers[PLAYER_SLOT_B].identityBits.partnerIndex = PLAYER_SLOT_A;

        for (pid = 0; pid < 2; pid++) {
            if (playerIndex == pid) {
                gPlayers[pid].identityBits.inputSource = 1;
            } else {
                gPlayers[pid].identityBits.inputSource = 3;
                gPlayers[pid].identityBits.playerIndex = pid;
            }
        }
    } else if (cs->entryKind == CHARSEL_ENTRY_VARIANT_2) {
        gPlayers[PLAYER_SLOT_A].identityBits.character = CHARACTER_SONIC;
        gPlayers[PLAYER_SLOT_A].identityBits.partnerIndex = PLAYER_SLOT_C;
        gPlayers[PLAYER_SLOT_B].identityBits.character = CHARACTER_SONIC;
        gPlayers[PLAYER_SLOT_B].identityBits.partnerIndex = PLAYER_SLOT_D;
        gPlayers[PLAYER_SLOT_C].identityBits.character = CHARACTER_TAILS;
        gPlayers[PLAYER_SLOT_C].identityBits.partnerIndex = PLAYER_SLOT_A;
        gPlayers[PLAYER_SLOT_D].identityBits.character = CHARACTER_TAILS;
        gPlayers[PLAYER_SLOT_D].identityBits.partnerIndex = PLAYER_SLOT_B;

        for (pid = 0; pid < MULTI_ROSTER_SIZE; pid++) {
            if (playerIndex == pid) {
                gPlayers[pid].identityBits.inputSource = 1;
            } else {
                gPlayers[pid].identityBits.inputSource = 3;
                gPlayers[pid].identityBits.playerIndex = pid;
            }
        }
    }
    gRunningTask->entryFn = CharSelect_TaskFadeIn;
}

static void CharSelect_TaskFadeIn(void)
{
    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);
    u8 playerIndex = gStageData.playerIndex;
    s16 sioResult;

    if ((cs->entryKind != CHARSEL_ENTRY_STORY_SOLO) && (cs->entryKind != CHARSEL_ENTRY_TA_RESULTS)) {
        if (playerIndex == 0) {
            sioResult = CoopLink_SendZoneChoice(0);
        } else {
            sioResult = CoopLink_PollZoneSyncSlot0();
        }

        cs->linkFlags |= 0x10 & sioResult;
        if (sioResult < 0) {
            LinkError_Show();
            return;
        }
    }

    if (cs->fadeSetupPending) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FFF;
        gBlendRegs.fadeAmount = 0x10;
        cs->qFadeBrightness = Q(16);
        cs->fadeSetupPending = 0;
    }
    CharSelect_StepNameAngle(cs);

    if (cs->entryKind == CHARSEL_ENTRY_STORY_SOLO || cs->entryKind == CHARSEL_ENTRY_TA_RESULTS
        || (cs->entryKind == CHARSEL_ENTRY_STORY_COOP && playerIndex == PLAYER_SLOT_A) || (cs->entryKind == CHARSEL_ENTRY_VARIANT_2 && playerIndex <= PLAYER_SLOT_B)) {
        CharSelect_StepArrowPulse(cs);
        CharSelect_DrawArrows(cs);
    }

    CharSelect_DrawHeader(cs);
    CharSelect_DrawPlayerNameTag(cs);
    CharSelect_ApplyScrollTwoBgs(cs);
    CharSelect_UpdateNameAffine(cs);

    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = I(cs->qFadeBrightness);
        cs->qFadeBrightness -= Q(1.0);
    } else {
        cs->fadeSetupPending = 1;
        gBlendRegs.fadeAmount = 0;
        gRunningTask->entryFn = CharSelect_TaskChoosePlayer;
    }
}

static void CharSelect_TaskFadeOut(void)
{
    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);

    if (cs->fadeSetupPending != 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FFF;
        cs->fadeSetupPending = 0;
        cs->qFadeBrightness = 0;
    }

    CharSelect_DrawHeader(cs);
    CharSelect_UpdateNameAffine(cs);

    if (cs->charAnimState > 19) {
        CharSelect_DrawTeamNameTags(cs);
    } else {
        CharSelect_DrawPlayerNameTag(cs);
    }

    if (cs->charAnimState == 1) {
        CharSelect_DrawArrows(cs);
    }

    if (cs->charAnimState == 5) {
        CharSelect_LowerPlayerNameTag(cs);
        CharSelect_SlideActiveOut(cs);
    } else if (cs->charAnimState == 8) {
        CharSelect_RaisePlayerNameTag(cs);
        CharSelect_SlideActiveIn(cs);
    }

    if (gBlendRegs.fadeAmount < 16) {
        gBlendRegs.fadeAmount = I(cs->qFadeBrightness);
        cs->qFadeBrightness += Q(1);
    } else {
        gBlendRegs.fadeAmount = 0x10;
        cs->qActiveCharX = Q(310);
        cs->qChosenCharX = Q(310);
        cs->charAnimState = 29;
        gRunningTask->entryFn = CharSelect_TaskExit;
    }
}

void CharSelect_TaskExit(void)
{
    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);
    s32 transitionResult;

    switch (cs->exitMode) {
        case 2:
            if (cs->fromFactory != 0) {
                CharSelect_WarpToFactory(cs);
                return;
            }
            if (ACTIVE_PLAY_MODE == PLAY_MODE_SOLO) {
                transitionResult = CharSelect_FinishStorySingle(cs);
            } else if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
                transitionResult = CharSelect_FinishStoryCoop(cs);
            } else if (ACTIVE_PLAY_MODE == PLAY_MODE_TIME_TRIAL || ACTIVE_PLAY_MODE == PLAY_MODE_BOSS_TIME_TRIAL) {
                transitionResult = CharSelect_FinishTimeAttack(cs);
            } else {
                case 3:
                    transitionResult = CharSelect_FinishCancel(cs);
            }

            if (transitionResult == 1) {
                return;
            }

            break;
        case 4:
            LinkError_Show();
            break;

        default:
            LinkSio_Shutdown();
            LinkSio_Setup(0);
            gLinkSioActive = 0;
            MainMenu_Create(1, 0);
            break;
    }

    Tasks_Kill(gRunningTask);
}

void CharSelect_WarpToFactory(CharSelectMenu *cs)
{
    Game_ResetDisplayState();

    if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
        u8 charPlayer;
        u8 charPartner;
        s16 playerIndex = gStageData.playerIndex;
        s16 partnerIndex = (playerIndex + 1);
        partnerIndex &= 1;

        if (playerIndex == PLAYER_SLOT_A) {
            charPlayer = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];
            charPartner = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_PARTNER]];
        } else {
            charPlayer = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_PARTNER]];
            charPartner = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];
        }

        gPlayers[playerIndex].stateFn = NULL;
        gPlayers[playerIndex].identityBits.partnerIndex = partnerIndex;
        gPlayers[playerIndex].identityBits.character = charPlayer;
        gPlayers[playerIndex].identityBits.inputSource = 1;
        gPlayers[partnerIndex].stateFn = NULL;
        gPlayers[partnerIndex].identityBits.inputSource = 3;
        gPlayers[partnerIndex].identityBits.playerIndex = partnerIndex;
        gPlayers[partnerIndex].identityBits.partnerIndex = playerIndex;
        gPlayers[partnerIndex].identityBits.character = charPartner;
        gPlayers[PLAYER_SLOT_C].stateFn = NULL;
        gPlayers[PLAYER_SLOT_C].identityBits.inputSource = 0;
        gPlayers[PLAYER_SLOT_D].stateFn = NULL;
        gPlayers[PLAYER_SLOT_D].identityBits.inputSource = 0;
    } else {
        gStageData.playerIndex = 0;
        gPlayers[PLAYER_SLOT_A].stateFn = NULL;
        gPlayers[PLAYER_SLOT_A].identityBits.partnerIndex = PLAYER_SLOT_B;
        gPlayers[PLAYER_SLOT_A].identityBits.character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];
        gPlayers[PLAYER_SLOT_A].identityBits.inputSource = 1;
        gPlayers[PLAYER_SLOT_B].stateFn = NULL;
        gPlayers[PLAYER_SLOT_B].identityBits.partnerIndex = PLAYER_SLOT_A;
        gPlayers[PLAYER_SLOT_B].identityBits.character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_PARTNER]];
        gPlayers[PLAYER_SLOT_B].identityBits.inputSource = 2;
        gPlayers[PLAYER_SLOT_C].stateFn = NULL;
        gPlayers[PLAYER_SLOT_C].identityBits.inputSource = 0;
        gPlayers[PLAYER_SLOT_D].stateFn = NULL;
        gPlayers[PLAYER_SLOT_D].identityBits.inputSource = 0;
    }

    StageEntry_WarpToLevel(COURSE_SLOT_OF(ZONE_INDEX_0, ACT_SLOT_FACTORY), 0);
}

bool32 CharSelect_FinishStorySingle(CharSelectMenu *cs)
{
    gStageData.playerIndex = PLAYER_SLOT_A;
    StageEntry_InitSessionState();
    gStageData.difficulty = ACTIVE_SAVE_PTR->difficulty;

    gPlayers[PLAYER_SLOT_A].stateFn = NULL;
    gPlayers[PLAYER_SLOT_A].identityBits.partnerIndex = PLAYER_SLOT_B;
    gPlayers[PLAYER_SLOT_A].identityBits.character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];
    gPlayers[PLAYER_SLOT_A].identityBits.inputSource = 1;
    gPlayers[PLAYER_SLOT_B].stateFn = NULL;
    gPlayers[PLAYER_SLOT_B].identityBits.partnerIndex = PLAYER_SLOT_A;
    gPlayers[PLAYER_SLOT_B].identityBits.character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_PARTNER]];
    gPlayers[PLAYER_SLOT_B].identityBits.inputSource = 2;
    gPlayers[PLAYER_SLOT_C].stateFn = NULL;
    gPlayers[PLAYER_SLOT_C].identityBits.inputSource = 0;
    gPlayers[PLAYER_SLOT_D].stateFn = NULL;
    gPlayers[PLAYER_SLOT_D].identityBits.inputSource = 0;

    // TODO: This referencing kLinkDebugAsciiGlyphs does not make much sense.
    //       Seems like there were multiple different pieces of removed debug data at that place?
    DmaCopy16(3, &kLinkDebugAsciiGlyphs, OBJ_VRAM0 + 0x7EC0, sizeof(kLinkDebugAsciiGlyphs));

    Game_ResetDisplayState();

    if (ACTIVE_SAVE_PTR->progressFlags & 1) {
        StageEntry_WarpToLevel(LEVEL_ID_OF(ACTIVE_SAVE_PTR->resumeZone, ACT_SLOT_HUB_AREA), 0);
        return TRUE;
    } else {
        NewGameOpening_Create();
        return FALSE;
    }
}

bool32 CharSelect_FinishStoryCoop(CharSelectMenu *cs)
{
    PlayerActor *players;
    PlayerActor *player;
    PlayerActor *partner;
    s16 playerIndex;
    s16 partnerIndex;
    u8 charPlayer;
    u8 charPartner;

    playerIndex = gStageData.playerIndex;
    partnerIndex = (playerIndex + 1) & 1;
    if (playerIndex == 0) {
        charPlayer = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];
        charPartner = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_PARTNER]];
    } else {
        charPlayer = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_PARTNER]];
        charPartner = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];
    }
    StageEntry_InitSessionState();
    gStageData.difficulty = ACTIVE_SAVE_PTR->difficulty;

    players = &gPlayers[0];
    player = &players[playerIndex];
    player->stateFn = NULL;
    player->identityBits.partnerIndex = partnerIndex;
    player->identityBits.character = charPlayer;
    player->identityBits.inputSource = 1;

    partner = &gPlayers[partnerIndex];
    partner->stateFn = NULL;
    partner->identityBits.inputSource = 3;
    partner->identityBits.playerIndex = partnerIndex;
    partner->identityBits.partnerIndex = playerIndex;
    partner->identityBits.character = charPartner;

    gPlayers[PLAYER_SLOT_C].stateFn = NULL;
    gPlayers[PLAYER_SLOT_C].identityBits.inputSource = 0;
    gPlayers[PLAYER_SLOT_D].stateFn = NULL;
    gPlayers[PLAYER_SLOT_D].identityBits.inputSource = 0;
    Game_ResetDisplayState();
    StageEntry_WarpToLevel(LEVEL_ID_OF(ZONE_INDEX_0, ACT_SLOT_HUB_AREA), 0);

    return TRUE;
}

bool32 CharSelect_FinishTimeAttack(CharSelectMenu *cs)
{
    gStageData.playerIndex = PLAYER_SLOT_A;

    gPlayers[PLAYER_SLOT_A].stateFn = NULL;
    gPlayers[PLAYER_SLOT_A].identityBits.partnerIndex = 1;
    gPlayers[PLAYER_SLOT_A].identityBits.character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];
    gPlayers[PLAYER_SLOT_A].identityBits.inputSource = 1;
    gPlayers[PLAYER_SLOT_B].stateFn = NULL;
    gPlayers[PLAYER_SLOT_B].identityBits.partnerIndex = 0;
    gPlayers[PLAYER_SLOT_B].identityBits.character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_PARTNER]];
    gPlayers[PLAYER_SLOT_B].identityBits.inputSource = 2;
    gPlayers[PLAYER_SLOT_C].stateFn = NULL;
    gPlayers[PLAYER_SLOT_C].identityBits.inputSource = 0;
    gPlayers[PLAYER_SLOT_D].stateFn = NULL;
    gPlayers[PLAYER_SLOT_D].identityBits.inputSource = 0;

    if (ACTIVE_PLAY_MODE == PLAY_MODE_TIME_TRIAL) {
        StageEntry_InitSessionState();

        // TODO:
        // This looks like a macro, otherwise it wouldn't be identical to the above block...
        gPlayers[PLAYER_SLOT_A].stateFn = NULL;
        gPlayers[PLAYER_SLOT_A].identityBits.partnerIndex = 1;
        gPlayers[PLAYER_SLOT_A].identityBits.character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];
        gPlayers[PLAYER_SLOT_A].identityBits.inputSource = 1;
        gPlayers[PLAYER_SLOT_B].stateFn = NULL;
        gPlayers[PLAYER_SLOT_B].identityBits.partnerIndex = 0;
        gPlayers[PLAYER_SLOT_B].identityBits.character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_PARTNER]];
        gPlayers[PLAYER_SLOT_B].identityBits.inputSource = 2;
        gPlayers[PLAYER_SLOT_C].stateFn = NULL;
        gPlayers[PLAYER_SLOT_C].identityBits.inputSource = 0;
        gPlayers[PLAYER_SLOT_D].stateFn = NULL;
        gPlayers[PLAYER_SLOT_D].identityBits.inputSource = 0;

        Game_ResetDisplayState();
        TimeRecord_Create(1);
    } else if (ACTIVE_PLAY_MODE == PLAY_MODE_BOSS_TIME_TRIAL) {
        Game_ResetDisplayState();
        TimeRecord_Create(2);
    }

    return FALSE;
}

bool32 CharSelect_FinishCancel(CharSelectMenu *cs)
{
    s32 playerIndex = gStageData.playerIndex;
    s32 partnerIndex = (playerIndex + 1) % 2u;

    m4aSongNumStart(SFX_ABORT);
    gPlayers[playerIndex].identityBits.character = cs->savedCharacters[PLAYER_SLOT_A];
    gPlayers[partnerIndex].identityBits.character = cs->savedCharacters[PLAYER_SLOT_B];

    if (cs->fromFactory != 0) {
        Game_ResetDisplayState();
        StageEntry_WarpToLevel(LEVEL_ID_OF(ZONE_INDEX_0, ACT_SLOT_FACTORY), 0);
        return TRUE;
    } else {
        LinkSio_Shutdown();
        LinkSio_Setup(0);
        gLinkSioActive = 0;

        if (cs->fromFactory != 0) {
            Game_ResetDisplayState();
            StageEntry_WarpToLevel(LEVEL_ID_OF(ZONE_INDEX_0, ACT_SLOT_FACTORY), 0);
            return TRUE;
        }
    }

    if (cs->entryKind == CHARSEL_ENTRY_STORY_SOLO) {
        if (ACTIVE_PLAY_MODE == PLAY_MODE_TIME_TRIAL) {
            MainMenu_Create(0, 5);
        } else if (ACTIVE_PLAY_MODE == PLAY_MODE_BOSS_TIME_TRIAL) {
            MainMenu_Create(1, 5);
        } else {
            MainMenu_Create(0, 0);
        }
    } else if (cs->entryKind == CHARSEL_ENTRY_STORY_COOP) {
        MainMenu_Create(1, 4);
    } else if (cs->entryKind == CHARSEL_ENTRY_TA_RESULTS) {
        MainMenu_Create(0, 5);
    }

    return FALSE;
}

void CharSelect_TaskChoosePlayer(void)
{
    s16 unusedS16A;
    s16 peerCursor;
    s16 peerIndex;
    s16 unusedS16B;
    s32 slideKind;
#ifndef APPLY_ORIGINAL_BUGFIXES
    s16 sioResult;
#else
    // TODO: Maybe a different init value?
    s16 sioResult = 0;
#endif
    u8 unusedByteA;
    u8 unusedByteB;
    u8 unusedByteC;
    s32 curIndex;
    u8 unusedByteD;
    s16 playerIndex;
    u8 unusedByteE;
    void (*unusedCallback)(u16);
    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);

    playerIndex = gStageData.playerIndex;
    CharSelect_StepNameAngle(cs);
    CharSelect_DrawHeader(cs);
    CharSelect_DrawPlayerNameTag(cs);
    CharSelect_ApplyScrollTwoBgs(cs);
    CharSelect_UpdateNameAffine(cs);

    if (cs->entryKind == CHARSEL_ENTRY_STORY_SOLO || cs->entryKind == CHARSEL_ENTRY_TA_RESULTS
        || (cs->entryKind == CHARSEL_ENTRY_STORY_COOP && playerIndex == PLAYER_SLOT_A)
        || (((cs->entryKind == CHARSEL_ENTRY_VARIANT_2) && (playerIndex == PLAYER_SLOT_A || playerIndex == PLAYER_SLOT_B)))) {
        CharSelect_StepArrowPulse(cs);
        CharSelect_DrawArrows(cs);
    }
    gDisplayControl &= ~DISPCNT_BG1_ON;

    CHARSEL_LINK_GUARD_CHOICE(sioResult, playerIndex);

    if (((cs->entryKind == CHARSEL_ENTRY_STORY_SOLO) || (cs->entryKind == CHARSEL_ENTRY_TA_RESULTS))
        || ((cs->entryKind == CHARSEL_ENTRY_STORY_COOP) && (playerIndex == PLAYER_SLOT_A))
        || ((cs->entryKind == CHARSEL_ENTRY_VARIANT_2) && (playerIndex == PLAYER_SLOT_A || playerIndex == PLAYER_SLOT_B))) {
        if (((cs->entryKind == CHARSEL_ENTRY_STORY_SOLO) || (cs->entryKind == CHARSEL_ENTRY_TA_RESULTS)) && (B_BUTTON & gKeysDown)) {
            m4aSongNumStart(SFX_ABORT);
            cs->exitMode = 3;
            cs->charAnimState = 2;
            gRunningTask->entryFn = CharSelect_TaskFadeOut;
            return;
        } else {
            if (DPAD_SIDEWAYS & gKeysAutoRepeat) {
                m4aSongNumStart(SFX_CHARSELECT_SLIDE);
                CharSelect_ReadPlayerDpad(cs);
                gRunningTask->entryFn = CharSelect_TaskSlidePlayerOut;
            } else if (A_BUTTON & gKeysDown) {
                PlayableId character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];
                if (ACTIVE_SAVE_PTR->characterUnlockMask & kCharacterSelectUnlockBits[character]) {
                    m4aSongNumStart(kCharSelectConfirmVoices[cs->menuSlot[CHARSEL_SLOT_LEAD]]);
                    CharSelect_ShowChosenName(cs);
                    gRunningTask->entryFn = CharSelect_TaskConfirmPlayer;
                }
            }
        }
    } else if (cs->entryKind == CHARSEL_ENTRY_STORY_COOP) {
        peerCursor = (s16)sioResult;
        if ((peerCursor & 0x10) || (0x10 & cs->linkFlags)) {
            CharSelect_ShowChosenName(cs);
            gRunningTask->entryFn = CharSelect_TaskConfirmPlayer;
            return;
        }
        curIndex = cs->cursorIndex;
        if ((curIndex != peerCursor - 1) && ((s32)peerCursor > 0) && ((s32)peerCursor <= 5)) {
            peerIndex = peerCursor - 1;
            if (curIndex < (s32)peerIndex) {
                if ((curIndex < 2) && ((s32)(curIndex + 2) < (s32)peerIndex)) {
                    slideKind = 2;
                } else {
                    slideKind = 1;
                }
            } else {
                if ((curIndex > 2) && ((s32)(curIndex - 2) > (s32)peerIndex)) {
                    slideKind = 1;
                } else {
                    slideKind = 2;
                }
            }
            if (slideKind == 1) {
                cs->slideDir = 0;
            } else {
                cs->slideDir = 1;
            }
            cs->targetIndex = sioResult - 1;
            gRunningTask->entryFn = CharSelect_TaskSlidePlayerOut;
        }
    }
}

void CharSelect_TaskSlidePlayerOut()
{
#ifndef APPLY_ORIGINAL_BUGFIXES
    s16 sioResult;
#else
    // TODO: Maybe a different init value?
    s16 sioResult = 0;
#endif
    u8 slideDone;
    s32 playerIndex;

    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);

    slideDone = 0;
    playerIndex = gStageData.playerIndex;

    CHARSEL_LINK_GUARD_CHOICE(sioResult, playerIndex);

    CharSelect_StepNameAngle(cs);
    CharSelect_DrawHeader(cs);
    CharSelect_DrawPlayerNameTag(cs);
    CharSelect_ApplyScrollTwoBgs(cs);
    CharSelect_UpdateNameAffine(cs);
    CharSelect_LowerPlayerNameTag(cs);
    CharSelect_SlideNameBgOut(cs);

    if (cs->slideDir == 0) {
        slideDone = CharSelect_FinishSlideRight(cs);
    }
    if (cs->slideDir == 1) {
        slideDone = CharSelect_FinishSlideLeft(cs);
    }
    if (slideDone != 0) {
        CharSelect_ShowCursorCharacter(cs);
        gRunningTask->entryFn = CharSelect_TaskSlidePlayerIn;
    }
}

void CharSelect_ShowCursorCharacter(CharSelectMenu *cs)
{
    BgLayerState *bg = &cs->bgNameAffine;
    u8 character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];
    bg->tileGfx.dstAddr = BG_CHAR_ADDR(2);
    bg->tileGfx.animId = 0;
    bg->vramMap = BG_SCREEN_ADDR(27);
    bg->reserved18 = 0;
    bg->reserved1A = 0;
    if (!(ACTIVE_SAVE_PTR->characterUnlockMask & kCharacterSelectUnlockBits[character])) {
        bg->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_SPIN_LOCKED];
    } else {
        bg->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_SPIN_NAMES + character];
    }
    bg->srcTileX = 0;
    bg->srcTileY = 0;
    bg->destTileX = 0;
    bg->destTileY = 0;
    bg->viewTilesX = 128 / TILE_WIDTH;
    bg->viewTilesY = 128 / TILE_WIDTH;
    bg->paletteOffset = 0;
    bg->flags = BGLAYER_FLAG_AFFINE_HINT | BGLAYER_FLAGS_SLOT(2);
    BgLayer_RenderTilemap(bg);

    cs->qActiveCharY = Q(DISPLAY_CENTER_Y);
    cs->charAnimState = 4;
    if (!(ACTIVE_SAVE_PTR->characterUnlockMask & kCharacterSelectUnlockBits[character])) {
        if (FLAGS_PALETTE_FILTER_OBJ & gCoreFlags) {
            PaletteFilter_UploadObjThroughMap(&kCharSelectLockedPalette[0], 0x60U, 16);
        } else {
            DmaCopy16(3, &kCharSelectLockedPalette[0], &gObjPaletteShadow[3 * (16 * sizeof(u16))], 0x20U);
            gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
        }
    } else if (FLAGS_PALETTE_FILTER_OBJ & gCoreFlags) {
        PaletteFilter_UploadObjThroughMap(&kCharSelectCharacterPalettes[character][0], 3 * (16 * sizeof(u16)), ARRAY_COUNT(kCharSelectCharacterPalettes[character]));
    } else {
        DmaCopy16(3, &kCharSelectCharacterPalettes[character][0], &gObjPaletteShadow[3 * (16 * sizeof(u16))], (16 * sizeof(u16)));
        gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
    }
    gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
}

void CharSelect_TaskSlidePlayerIn(void)
{
#ifndef APPLY_ORIGINAL_BUGFIXES
    s16 sioResult;
#else
    // TODO: Maybe a different init value?
    s16 sioResult = 0;
#endif

    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);
    u8 unusedCount = 0;
    s32 playerIndex = gStageData.playerIndex;

    CHARSEL_LINK_GUARD_CHOICE(sioResult, playerIndex);

    CharSelect_StepNameAngle(cs);
    CharSelect_DrawHeader(cs);
    CharSelect_DrawPlayerNameTag(cs);
    CharSelect_ApplyScrollTwoBgs(cs);
    CharSelect_UpdateNameAffine(cs);
    CharSelect_SlideNameBgIn(cs);

    if ((CharSelect_SlideActiveIn(cs) == TRUE) && (CharSelect_RaisePlayerNameTag(cs) == TRUE)) {
        cs->qArrowSpread = 0;
        gRunningTask->entryFn = CharSelect_TaskChoosePlayer;
    }
}

void CharSelect_EmptyHandlerA(void) { }

void CharSelect_ReadPlayerDpad(CharSelectMenu *cs)
{
    cs->targetIndex = cs->cursorIndex;

    if (DPAD_RIGHT & gKeysAutoRepeat) {
        if (cs->targetIndex > 3U) {
            cs->targetIndex = 0;
        } else {
            cs->targetIndex++;
        }

        cs->slideDir = 0;
        cs->charAnimState = 6;
    }

    if (DPAD_LEFT & gKeysAutoRepeat) {
        if (cs->targetIndex == 0) {
            cs->targetIndex = 4;
        } else {
            cs->targetIndex--;
        }

        cs->slideDir = 1;
        cs->charAnimState = 7;
    }
}

void CharSelect_TaskConfirmPlayer()
{
#ifndef APPLY_ORIGINAL_BUGFIXES
    s16 sioResult;
#else
    // TODO: Maybe a different init value?
    s16 sioResult = 0;
#endif
    PlayerActor *unusedPlayer;
    SpriteInstance *s;
    u8 unusedByte;
    u8 descIndex;
    s32 playerIndex;
    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);

    playerIndex = gStageData.playerIndex;

    CHARSEL_LINK_GUARD_CONFIRM(sioResult, playerIndex);

    CharSelect_DrawHeader(cs);
    CharSelect_DrawPlayerNameTag(cs);
    CharSelect_DrawPartnerNameTag(cs);
    CharSelect_ApplyScrollTwoBgs(cs);
    CharSelect_UpdateNameAffine(cs);

    if (cs->charAnimState < 13) {
        gDisplayControl |= DISPCNT_BG1_ON;

        if (cs->charAnimState <= 12) {
            cs->charAnimState = 12;
            cs->qChosenCharX = cs->qActiveCharX;
            cs->qChosenCharY = cs->qActiveCharY;
            cs->menuSlot[CHARSEL_SLOT_LEAD] = cs->cursorIndex;
            CharPortrait_Create(&cs->menuSlot[CHARSEL_SLOT_LEAD], &cs->charAnimState, &cs->qChosenCharX, &cs->qChosenCharY,
                                   cs->portraitTiles[CHARSEL_SLOT_CHOSEN]);
            cs->qNameBgX = Q(300);
        }
    }
    s = &cs->sprDescription;
    descIndex = cs->charAnimState - 11;
    s->animId = kCharSelectBlurbTiles[descIndex + cs->language * 8].animId;
    s->variant = kCharSelectBlurbTiles[descIndex + cs->language * 8].variant;
    SpriteAnim_Step(s);

    if (ACTIVE_PLAY_MODE == PLAY_MODE_SOLO || ACTIVE_PLAY_MODE == PLAY_MODE_TIME_TRIAL
        || ACTIVE_PLAY_MODE == PLAY_MODE_BOSS_TIME_TRIAL) {
        gPlayers->identityBits.character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];
        gRunningTask->entryFn = CharSelect_TaskPreparePartner;
    } else if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
        gPlayers[gStageData.playerIndex].identityBits.character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];
        gRunningTask->entryFn = CharSelect_TaskPreparePartner;
    }
}

void CharSelect_TaskPreparePartner()
{
    BgLayerState *bg;
#ifndef APPLY_ORIGINAL_BUGFIXES
    s16 sioResult;
#else
    // TODO: Maybe a different init value?
    s16 sioResult = 0;
#endif
    u8 character;
    u8 i;
    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);

    s32 playerIndex = gStageData.playerIndex;
    CHARSEL_LINK_GUARD_CONFIRM(sioResult, playerIndex);

    CharSelect_DrawHeader(cs);
    CharSelect_DrawPlayerNameTag(cs);
    CharSelect_DrawPartnerNameTag(cs);
    CharSelect_ApplyScrollTwoBgs(cs);
    CharSelect_UpdateNameAffine(cs);

    cs->cursorIndex = 0;
    for (i = 0; i < 4; i++) {
        if (cs->cursorIndex != cs->menuSlot[CHARSEL_SLOT_LEAD]) {
            if (cs->cursorIndex < CHARSEL_ORDER_COUNT) {
                break;
            }
        } else {
            cs->cursorIndex++;
        }
    }

    cs->targetIndex = cs->cursorIndex;
    cs->menuSlot[CHARSEL_SLOT_PARTNER] = cs->cursorIndex;
    character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_PARTNER]];
    cs->qActiveCharX = Q(310);
    cs->qActiveCharY = Q(80);
    if (!(ACTIVE_SAVE_PTR->characterUnlockMask & kCharacterSelectUnlockBits[character])) {
        if (FLAGS_PALETTE_FILTER_OBJ & gCoreFlags) {
            PaletteFilter_UploadObjThroughMap(&kCharSelectLockedPalette[0], 0x70U, 0x10U);
        } else {
            DmaCopy16(3, &kCharSelectLockedPalette[0], &gObjPaletteShadow[0x70], 32);
            gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
        }
    } else if (FLAGS_PALETTE_FILTER_OBJ & gCoreFlags) {
        PaletteFilter_UploadObjThroughMap(&kCharSelectCharacterPalettes[character][0], 0x70U, 0x10U);
    } else {
        DmaCopy16(3, &kCharSelectCharacterPalettes[character], &gObjPaletteShadow[0x70], 32);
        gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
    }
    gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
    cs->sprPartnerName.lastVariantId = -1;
    bg = &cs->bgNameAffine;
    bg->tileGfx.dstAddr = BG_CHAR_ADDR(2);
    bg->tileGfx.animId = 0;
    bg->vramMap = BG_SCREEN_ADDR(27);
    bg->reserved18 = 0;
    bg->reserved1A = 0;
    if (!(ACTIVE_SAVE_PTR->characterUnlockMask & kCharacterSelectUnlockBits[character])) {
        bg->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_SPIN_LOCKED];
    } else {
        bg->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_SPIN_NAMES + character];
    }
    bg->srcTileX = 0;
    bg->srcTileY = 0;
    bg->destTileX = 0;
    bg->destTileY = 0;
    bg->viewTilesX = 128 / TILE_WIDTH;
    bg->viewTilesY = 128 / TILE_WIDTH;
    bg->paletteOffset = 0;
    bg->flags = BGLAYER_FLAG_AFFINE_HINT | BGLAYER_FLAGS_SLOT(2);
    BgLayer_RenderTilemap(bg);
    gRunningTask->entryFn = CharSelect_TaskEnterPartnerPick;
}

void CharSelect_TaskEnterPartnerPick(void)
{
#ifndef APPLY_ORIGINAL_BUGFIXES
    s16 sioResult;
#else
    // TODO: Maybe a different init value?
    s16 sioResult = 0;
#endif

    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);
    u8 doneCount = 0;
    u8 playerIndex = gStageData.playerIndex;

    CHARSEL_LINK_GUARD_PARTNER_CHOICE(sioResult, playerIndex);

    cs->charAnimState = 12;

    if (CharSelect_SlideChosenPanel(cs, 0) == 1) {
        doneCount++;
    }
    if (CharSelect_SlideActivePortrait(cs, 0) == 1) {
        doneCount++;
    }
    if (CharSelect_SlidePlayerNameTagX(cs, 0) == 1) {
        doneCount++;
    }

    CharSelect_SyncPartnerNameTagX(cs);
    CharSelect_StepNameAngle(cs);
    CharSelect_DrawHeader(cs);
    CharSelect_DrawPlayerNameTag(cs);
    CharSelect_DrawPartnerNameTag(cs);
    CharSelect_ApplyScrollTwoBgs(cs);
    CharSelect_UpdateNameAffine(cs);

    if (doneCount == 3) {
        cs->charAnimState = 14;
        gRunningTask->entryFn = CharSelect_TaskChoosePartner;
    }
}

void CharSelect_TaskChoosePartner(void)
{
    s16 peerCursor;
    s16 peerIndex;
    s16 unusedS16;
    s32 slideKind;
#ifndef APPLY_ORIGINAL_BUGFIXES
    s16 sioResult;
#else
    // TODO: Maybe a different init value?
    s16 sioResult = 0;
#endif
    s16 curIndex;
    s16 playerIndex;
    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);

    playerIndex = gStageData.playerIndex;
    CharSelect_StepNameAngle(cs);
    CharSelect_DrawHeader(cs);
    CharSelect_DrawPlayerNameTag(cs);
    CharSelect_DrawPartnerNameTag(cs);
    CharSelect_ApplyScrollTwoBgs(cs);
    CharSelect_UpdateNameAffine(cs);

    if (cs->entryKind == CHARSEL_ENTRY_STORY_SOLO || cs->entryKind == CHARSEL_ENTRY_TA_RESULTS
        || (cs->entryKind == CHARSEL_ENTRY_STORY_COOP && playerIndex == PLAYER_SLOT_B)
        || (((cs->entryKind == CHARSEL_ENTRY_VARIANT_2) && (playerIndex == PLAYER_SLOT_C || playerIndex == PLAYER_SLOT_D)))) {
        CharSelect_StepArrowPulse(cs);
        CharSelect_DrawArrows(cs);
    }

    CHARSEL_LINK_GUARD_PARTNER_CHOICE(sioResult, playerIndex);

    if (((cs->entryKind == CHARSEL_ENTRY_STORY_SOLO) || (cs->entryKind == CHARSEL_ENTRY_TA_RESULTS))
        || ((cs->entryKind == CHARSEL_ENTRY_STORY_COOP) && (playerIndex == PLAYER_SLOT_B))
        || ((cs->entryKind == CHARSEL_ENTRY_VARIANT_2) && (playerIndex == PLAYER_SLOT_C || playerIndex == PLAYER_SLOT_D))) {
        if (((cs->entryKind == CHARSEL_ENTRY_STORY_SOLO) || (cs->entryKind == CHARSEL_ENTRY_TA_RESULTS)) && (B_BUTTON & gKeysDown)) {
            m4aSongNumStart(SFX_ABORT);
            cs->charAnimState = 19;
            gRunningTask->entryFn = CharSelect_TaskCancelPartnerPick;
            return;
        } else {
            if (DPAD_SIDEWAYS & gKeysAutoRepeat) {
                m4aSongNumStart(SFX_CHARSELECT_SLIDE);
                CharSelect_ReadPartnerDpad(cs);
                gRunningTask->entryFn = CharSelect_TaskSlidePartnerOut;
            } else if (A_BUTTON & gKeysDown) {
                s32 unlockIndex = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_PARTNER]];
                if (ACTIVE_SAVE_PTR->characterUnlockMask & kCharacterSelectUnlockBits[unlockIndex]) {
                    m4aSongNumStart(kCharSelectConfirmVoices[cs->menuSlot[CHARSEL_SLOT_PARTNER]]);
                    cs->charAnimState = 20;

                    if (kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]]
                        == kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_PARTNER]]) {
                        LinkError_Show();
                        return;
                    }

                    gRunningTask->entryFn = CharSelect_TaskConfirmPartner;
                }
            }
        }
    } else if (cs->entryKind == CHARSEL_ENTRY_STORY_COOP) {
        peerCursor = (s16)sioResult;
        if ((peerCursor & 0x10)) {
            cs->charAnimState = 20;
            gRunningTask->entryFn = CharSelect_TaskConfirmPartner;
            return;
        }
        curIndex = cs->cursorIndex;
        if ((cs->cursorIndex != peerCursor - 1) && ((s32)peerCursor > 0) && ((s32)peerCursor <= 5)) {
            peerIndex = peerCursor - 1;
            if (curIndex < (s32)peerIndex) {
                if ((curIndex < 2) && ((s32)(curIndex + 2) < (s32)peerIndex)) {
                    slideKind = 2;
                } else {
                    slideKind = 1;
                }
            } else {
                if ((curIndex > 2) && ((s32)(curIndex - 2) > (s32)peerIndex)) {
                    slideKind = 1;
                } else {
                    slideKind = 2;
                }
            }
            if (slideKind == 1) {
                cs->slideDir = 0;
            } else {
                cs->slideDir = 1;
            }
            cs->targetIndex = sioResult - 1;
            gRunningTask->entryFn = CharSelect_TaskSlidePartnerOut;
        }
    }
}

// NOTE: Similar to CharSelect_TaskPreparePartner
void CharSelect_TaskSlidePartnerOut(void)
{
    BgLayerState *bg;
    u16 *unusedPtr;
    s16 sioResult;
    u16 unusedU16A;
    u16 unusedU16B;
    u8 unusedByteA;
    u8 unusedByteB;
    u8 unusedByteC;
    u8 character;
    u8 unusedByteD;
    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);
    u8 doneCount = 0;

    s16 playerIndex = gStageData.playerIndex;
    CHARSEL_LINK_GUARD_PARTNER_CHOICE(sioResult, playerIndex);

    if (CharSelect_SlideActivePortrait(cs, 1) == 1) {
        doneCount++;
    }

    if (CharSelect_LowerPartnerNameTag(cs) == 1) {
        doneCount++;
    }
    CharSelect_StepNameAngle(cs);
    CharSelect_DrawHeader(cs);
    CharSelect_DrawPlayerNameTag(cs);
    CharSelect_DrawPartnerNameTag(cs);
    CharSelect_ApplyScrollTwoBgs(cs);
    CharSelect_UpdateNameAffine(cs);

    if (doneCount == 2) {
        cs->cursorIndex = cs->targetIndex;
        cs->qActiveCharX = Q(330);
        cs->menuSlot[CHARSEL_SLOT_PARTNER] = cs->cursorIndex;
        cs->qActiveCharY = Q(80);
        cs->charAnimState = 4;
        cs->qNameBgX = Q(320);
        character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_PARTNER]];

        if (!(ACTIVE_SAVE_PTR->characterUnlockMask & kCharacterSelectUnlockBits[character])) {
            if (FLAGS_PALETTE_FILTER_OBJ & gCoreFlags) {
                PaletteFilter_UploadObjThroughMap(&kCharSelectLockedPalette[0], 0x70U, 0x10U);
            } else {
                DmaCopy16(3, &kCharSelectLockedPalette[0], &gObjPaletteShadow[0x70], 32);
                gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
            }
        } else {
            if (FLAGS_PALETTE_FILTER_OBJ & gCoreFlags) {
                PaletteFilter_UploadObjThroughMap(&kCharSelectCharacterPalettes[character][0], 0x70U, 0x10U);
            } else {
                DmaCopy16(3, &kCharSelectCharacterPalettes[character], &gObjPaletteShadow[0x70], 32);
                gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
            }
        }
        gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
        cs->charAnimState = 14;

        bg = &cs->bgNameAffine;
        bg->tileGfx.dstAddr = BG_CHAR_ADDR(2);
        bg->tileGfx.animId = 0;
        bg->vramMap = BG_SCREEN_ADDR(27);
        bg->reserved18 = 0;
        bg->reserved1A = 0;
        if (!(ACTIVE_SAVE_PTR->characterUnlockMask & kCharacterSelectUnlockBits[character])) {
            bg->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_SPIN_LOCKED];
        } else {
            bg->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_SPIN_NAMES + character];
        }
        bg->srcTileX = 0;
        bg->srcTileY = 0;
        bg->destTileX = 0;
        bg->destTileY = 0;
        bg->viewTilesX = 128 / TILE_WIDTH;
        bg->viewTilesY = 128 / TILE_WIDTH;
        bg->paletteOffset = 0;
        bg->flags = BGLAYER_FLAG_AFFINE_HINT | BGLAYER_FLAGS_SLOT(2);
        BgLayer_RenderTilemap(bg);

        gRunningTask->entryFn = CharSelect_TaskSlidePartnerIn;
    }
}

void CharSelect_TaskSlidePartnerIn(void)
{
#ifndef APPLY_ORIGINAL_BUGFIXES
    s16 sioResult;
#else
    // TODO: Maybe a different init value?
    s16 sioResult = 0;
#endif
    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);
    u8 doneCount = 0;
    s16 playerIndex = gStageData.playerIndex;

    CHARSEL_LINK_GUARD_PARTNER_CHOICE(sioResult, playerIndex);

    if (CharSelect_SlideActivePortrait(cs, 0) == 1) {
        doneCount++;
    }

    if (CharSelect_RaisePartnerNameTag(cs) == 1) {
        doneCount++;
    }
    CharSelect_StepNameAngle(cs);
    CharSelect_DrawHeader(cs);
    CharSelect_DrawPlayerNameTag(cs);
    CharSelect_DrawPartnerNameTag(cs);
    CharSelect_ApplyScrollTwoBgs(cs);
    CharSelect_UpdateNameAffine(cs);
    if (doneCount == 2) {
        cs->qArrowSpread = 0;
        cs->charAnimState = 14;
        gRunningTask->entryFn = CharSelect_TaskChoosePartner;
    }
}

void CharSelect_ReadPartnerDpad(CharSelectMenu *cs)
{
    cs->targetIndex = cs->cursorIndex;

    if (DPAD_RIGHT & gKeysAutoRepeat) {
        do {
            if (cs->targetIndex >= 4) {
                cs->targetIndex = 0;
            } else {
                cs->targetIndex++;
            }
        } while (cs->targetIndex == cs->menuSlot[CHARSEL_SLOT_LEAD]);

        cs->slideDir = 0;
        cs->charAnimState = 15;
    }

    if (DPAD_LEFT & gKeysAutoRepeat) {
        do {
            if (cs->targetIndex == 0) {
                cs->targetIndex = 4;
            } else {
                cs->targetIndex--;
            }
        } while (cs->targetIndex == cs->menuSlot[CHARSEL_SLOT_LEAD]);

        cs->slideDir = 1;
        cs->charAnimState = 16;
    }
}

void CharSelect_TaskConfirmPartner()
{
    BgLayerState *bg;
    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);
    s16 playerIndex = gStageData.playerIndex;
    s32 character;
#ifndef APPLY_ORIGINAL_BUGFIXES
    s16 sioResult;
#else
    // TODO: Maybe a different init value?
    s16 sioResult = 0;
#endif

    CHARSEL_LINK_GUARD_PARTNER_ACK(sioResult, playerIndex);

    CharSelect_DrawHeader(cs);
    CharSelect_DrawPlayerNameTag(cs);
    CharSelect_DrawPartnerNameTag(cs);
    gBgFillTiles[2] = 0;
    gBgFillRects[2][0] = 0;
    gBgFillRects[2][1] = 0;
    gBgFillRects[2][2] = 0xFF;
    gBgFillRects[2][3] = 0x40;
    cs->qNameBgX = Q(142);
    cs->qNameBgY = Q(22);
    gBgScrollShadow[2][0] = +142;
    gBgScrollShadow[2][1] = -22;

    gDisplayControl = DISPCNT_OBJ_ON | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_0;
    gBgControlRegs[2] = BGCNT_SCREENBASE(27) | BGCNT_CHARBASE(2) | BGCNT_TXT256x256 | BGCNT_16COLOR | BGCNT_PRIORITY(1);
    bg = &cs->bgNameAffine;
    character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_PARTNER]];
    bg->tileGfx.dstAddr = BG_CHAR_ADDR(2);
    bg->tileGfx.animId = 0;
    bg->vramMap = BG_SCREEN_ADDR(27);
    bg->reserved18 = 0;
    bg->reserved1A = 0;
    bg->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_STATIC_NAMES + character];
    bg->srcTileX = 0;
    bg->srcTileY = 0;
    bg->destTileX = 0;
    bg->destTileY = 0;
    bg->viewTilesX = 128 / TILE_WIDTH;
    bg->viewTilesY = 128 / TILE_WIDTH;
    cs->bgNameAffine.paletteOffset = 0;
    bg->flags = BGLAYER_FLAGS_SLOT(2);
    BgLayer_RenderTilemap(bg);
    CharSelect_ApplyScrollTwoBgs(cs);
    CharSelect_UpdateNameAffine(cs);

    if (ACTIVE_PLAY_MODE == PLAY_MODE_SOLO || ACTIVE_PLAY_MODE == PLAY_MODE_TIME_TRIAL
        || ACTIVE_PLAY_MODE == PLAY_MODE_BOSS_TIME_TRIAL) {
        gPlayers[PLAYER_SLOT_B].identityBits.character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_PARTNER]];
        gRunningTask->entryFn = CharSelect_TaskCollapseAndFade;
    } else if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
        s16 playerIndex = (gStageData.playerIndex + 1) % 2u;
        gPlayers[playerIndex].identityBits.character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_PARTNER]];
        gRunningTask->entryFn = CharSelect_TaskCollapseAndFade;
    }
}

void CharSelect_TaskCollapsePanels()
{
    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);
    u8 doneCount = 0;

    if (CharSelect_SlideChosenToTeam(cs, 0) == 1) {
        doneCount += 1;
    }
    if (CharSelect_SlideActiveToTeam(cs, 0) == 1) {
        doneCount += 1;
    }
    if (CharSelect_SlidePlayerTagToTeam(cs, 0) == 1) {
        doneCount += 1;
    }
    if (CharSelect_SlidePartnerTagToTeam(cs, 0) == 1) {
        doneCount += 1;
    }

    CharSelect_DrawHeader(cs);
    CharSelect_DrawPlayerNameTag(cs);
    CharSelect_DrawPartnerNameTag(cs);
    CharSelect_ApplyScrollThreeBgs(cs);

    if (doneCount == 4) {
        gRunningTask->entryFn = CharSelect_TaskCollapseAndFade;
    }
}

void CharSelect_TaskCollapseAndFade(void)
{
#ifndef APPLY_ORIGINAL_BUGFIXES
    s16 sioResult;
#else
    // TODO: Maybe a different init value?
    s16 sioResult = 0;
#endif

    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);
    u8 doneCount = 0;
    s16 playerIndex = gStageData.playerIndex;

    if (cs->fadeSetupPending) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[WINREG_WININ] |= 0x3F;
        gWindowRegs[WINREG_WINOUT] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FBF;
        cs->qFadeBrightness = Q(0);
        cs->fadeSetupPending = 0;
    }

    CHARSEL_LINK_GUARD_PARTNER_ACK(sioResult, playerIndex);

    if (CharSelect_SlideChosenToTeam(cs, 0) == 1) {
        doneCount++;
    }
    if (CharSelect_SlideActiveToTeam(cs, 0) == 1) {
        doneCount++;
    }
    if (CharSelect_SlidePlayerTagToTeam(cs, 0) == 1) {
        doneCount++;
    }
    if (CharSelect_SlidePartnerTagToTeam(cs, 0) == 1) {
        doneCount++;
    }
    CharSelect_DrawHeader(cs);
    CharSelect_DrawPlayerNameTag(cs);
    CharSelect_DrawPartnerNameTag(cs);
    CharSelect_ApplyScrollThreeBgs(cs);

    if (gBlendRegs.fadeAmount < 0x10) {
        gBlendRegs.fadeAmount = I(cs->qFadeBrightness);
        cs->qFadeBrightness += Q(1);
    } else if (doneCount == 4) {
        gBlendRegs.fadeAmount = 0x10;
        cs->charAnimState = 22;
        CharSelect_ShowOkBackground(cs);
        CharSelect_ShowTeamDescription(cs);
        cs->qNameTextBgY = 0xE00;
        gRunningTask->entryFn = CharSelect_TaskFadeInTeam;
    }
}

void CharSelect_TaskFadeInTeam()
{
#ifndef APPLY_ORIGINAL_BUGFIXES
    s16 sioResult;
#else
    // TODO: Maybe a different init value?
    s16 sioResult = 0;
#endif
    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);
    s16 playerIndex = gStageData.playerIndex;

    if (cs->fadeSetupPending != 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[WINREG_WININ] |= 0x3F;
        gWindowRegs[WINREG_WINOUT] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FBF;
        gBlendRegs.fadeAmount = 0x10;
        cs->qFadeBrightness = Q(16);
        cs->fadeSetupPending = 0;
    }

    CHARSEL_LINK_GUARD_PARTNER_ACK(sioResult, playerIndex);

    CharSelect_StepNameAngle(cs);
    CharSelect_DrawHeader(cs);
    CharSelect_DrawTeamNameTags(cs);
    CharSelect_UpdateNameAffine(cs);
    CharSelect_ApplyScrollTwoBgs(cs);

    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = I(cs->qFadeBrightness);
        cs->qFadeBrightness -= Q(1);
    } else {
        cs->fadeSetupPending = 1;
        gBlendRegs.fadeAmount = 0;
        if (cs->entryKind == CHARSEL_ENTRY_STORY_COOP) {
            gRunningTask->entryFn = CharSelect_TaskWaitPeerTeam;
        } else {
            gRunningTask->entryFn = CharSelect_TaskAnnounceTeam;
        }
    }
}

void CharSelect_TaskWaitPeerTeam(void)
{
#ifndef APPLY_ORIGINAL_BUGFIXES
    s16 sioResult;
#else
    // TODO: Maybe a different init value?
    s16 sioResult = 0;
#endif

    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);
    u8 unusedCount = 0;
    s32 playerIndex = gStageData.playerIndex;

    CHARSEL_LINK_GUARD_PARTNER_ACK(sioResult, playerIndex);

    CharSelect_StepNameAngle(cs);
    CharSelect_DrawHeader(cs);
    CharSelect_DrawTeamNameTags(cs);
    CharSelect_UpdateNameAffine(cs);
    CharSelect_ApplyScrollTwoBgs(cs);

    if (sioResult & 0x10) {
        gRunningTask->entryFn = CharSelect_TaskAnnounceTeam;
    }
}

void CharSelect_TaskAnnounceTeam(void)
{
    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);
    s16 playerIndex = gStageData.playerIndex;

    CharSelect_StepNameAngle(cs);
    CharSelect_DrawHeader(cs);
    CharSelect_DrawTeamNameTags(cs);
    CharSelect_UpdateNameAffine(cs);
    CharSelect_ApplyScrollTwoBgs(cs);

    if (cs->announceTimer == 0) {
        m4aSongNumStart(kCharSelectAnnounceFirst[cs->menuSlot[CHARSEL_SLOT_LEAD]]);
    } else if (cs->announceTimer == 60) {
        m4aSongNumStart(SFX_VOICE_ANNOUNCER_AND);
    } else if (cs->announceTimer == 90) {
        m4aSongNumStart(kCharSelectAnnounceSecond[cs->menuSlot[CHARSEL_SLOT_PARTNER]]);
    }

    cs->announceTimer++;
    if (cs->entryKind == CHARSEL_ENTRY_STORY_COOP) {
        if (playerIndex == PLAYER_SLOT_A) {
            if ((A_BUTTON & gKeysDown) || (START_BUTTON & gKeysDown)) {
                if (MpLobby_CheckLink() >= 0) {
                    CoopLink_PollFinishSlot1();
                    cs->exitMode = 2;
                    cs->charAnimState = 23;
                    gRunningTask->entryFn = CharSelect_TaskFadeOut;
                } else {
                    LinkError_Show();
                }
            } else if (cs->announceTimer >= 121) {
                if (CoopLink_PollFinishSlot1() != 0) {
                    cs->exitMode = 2;
                    cs->charAnimState = 23;
                    gRunningTask->entryFn = CharSelect_TaskFadeOut;
                } else {
                    cs->announceTimer = 121;
                }
            }
        } else {
            s16 peerStatus = CoopLink_PollFinishSlot0();
            if (peerStatus < 0) {
                LinkError_Show();
            } else if (peerStatus == 0) {
                if (cs->announceTimer >= 121) {
                    cs->announceTimer = 121;
                }
            } else {
                cs->exitMode = 2;
                cs->charAnimState = 23;
                gRunningTask->entryFn = CharSelect_TaskFadeOut;
            }
        }
    } else if ((A_BUTTON & gKeysDown) || (START_BUTTON & gKeysDown) || (cs->announceTimer > 120)) {
        cs->exitMode = 2;
        cs->charAnimState = 23;
        gRunningTask->entryFn = CharSelect_TaskFadeOut;
    }
}

void CharSelect_TaskBackFadeOut(void)
{
    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);

    if (cs->fadeSetupPending) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[WINREG_WININ] |= 0x3F;
        gWindowRegs[WINREG_WINOUT] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FBF;
        cs->fadeSetupPending = 0;
        cs->qFadeBrightness = Q(0);
    }

    CharSelect_StepNameAngle(cs);
    CharSelect_DrawHeader(cs);
    CharSelect_DrawTeamNameTags(cs);
    CharSelect_UpdateNameAffine(cs);
    CharSelect_ApplyScrollTwoBgs(cs);

    if (gBlendRegs.fadeAmount > 0xFU) {
        gBlendRegs.fadeAmount = 0x10;
        cs->announceTimer = 0;
        cs->qActiveCharX = Q(310);
        cs->qChosenCharX = Q(310);
        cs->charAnimState = 29;
        CharSelect_RebuildNameBackgrounds(cs);
        gRunningTask->entryFn = CharSelect_TaskBackRebuild;
    } else {
        gBlendRegs.fadeAmount = I(cs->qFadeBrightness);
        cs->qFadeBrightness += Q(1);

        if ((cs->entryKind == CHARSEL_ENTRY_STORY_COOP) && !CharSelect_CheckLinkAlive(cs)) {
            LinkError_Show();
        }
    }
}

void CharSelect_TaskBackRebuild(void)
{
    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);

    CharPortrait_Create(&cs->menuSlot[CHARSEL_SLOT_LEAD], &cs->charAnimState, &cs->qChosenCharX, &cs->qChosenCharY, cs->portraitTiles[CHARSEL_SLOT_CHOSEN]);
    CharPortrait_Create(&cs->cursorIndex, &cs->charAnimState, &cs->qActiveCharX, &cs->qActiveCharY, cs->portraitTiles[CHARSEL_SLOT_ACTIVE]);
    cs->charAnimState = 0xE;
    CharSelect_ResetNameTagSprites(cs);
    cs->qChosenCharX = Q(90);
    cs->qActiveCharX = Q(150);
    cs->qTagPos[CHARSEL_SLOT_LEAD].x = Q(95);
    cs->qTagPos[CHARSEL_SLOT_PARTNER].x = Q(145);
    cs->qNameTextBgX = Q(201);
    cs->qNameTextBgY = Q(22);
    cs->qNameBgX = Q(120);

    {
        PlayableId character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];
        if (FLAGS_PALETTE_FILTER_OBJ & gCoreFlags) {
            PaletteFilter_UploadObjThroughMap(kCharSelectCharacterPalettes[character], 6 * PAL_BANK_COLORS, 0x10U);
        } else {
            DmaCopy16(3, &kCharSelectCharacterPalettes[character][0], &gObjPaletteShadow[6 * PAL_BANK_COLORS], (16 * sizeof(u16)));
            gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
        }

        character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_PARTNER]];
        if (FLAGS_PALETTE_FILTER_OBJ & gCoreFlags) {
            PaletteFilter_UploadObjThroughMap(kCharSelectCharacterPalettes[character], 7 * PAL_BANK_COLORS, 0x10U);
        } else {
            DmaCopy16(3, &kCharSelectCharacterPalettes[character][0], &gObjPaletteShadow[7 * PAL_BANK_COLORS], (16 * sizeof(u16)));
            gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
        }
    }
    gRunningTask->entryFn = CharSelect_TaskBackSlideIn;
}

void CharSelect_RebuildNameBackgrounds(CharSelectMenu *cs)
{
    BgLayerState *bg;
    BgLayerState *bg1F4;
    u16 unusedU16;
    u8 charPlayer;
    s32 charPartner;

    gDisplayControl = DISPCNT_OBJ_ON | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_1;

    gBgFillTiles[1] = 0;
    gBgFillRects[1][0] = 0;
    gBgFillRects[1][1] = 0;
    gBgFillRects[1][2] = 0xFF;
    gBgFillRects[1][3] = 0x40;
    gBgControlRegs[1] = BGCNT_SCREENBASE(3) | BGCNT_CHARBASE(3) | BGCNT_PRIORITY(2);
    gBgScrollShadow[1][0] = 0;
    gBgScrollShadow[1][1] = 0;
    bg1F4 = &cs->bgNameText;
    charPlayer = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];
    bg1F4->tileGfx.dstAddr = BG_CHAR_ADDR(3);
    bg1F4->tileGfx.animId = 0;
    bg1F4->vramMap = BG_SCREEN_ADDR(3);
    bg1F4->reserved18 = 0;
    bg1F4->reserved1A = 0;
    if (!(ACTIVE_SAVE_PTR->characterUnlockMask & kCharacterSelectUnlockBits[charPlayer])) {
        bg1F4->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_SPIN_LOCKED];
    } else {
        bg1F4->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_STATIC_NAMES + charPlayer];
    }
    bg1F4->srcTileX = 0;
    bg1F4->srcTileY = 0;
    bg1F4->destTileX = 0;
    bg1F4->destTileY = 0;
    bg1F4->viewTilesX = 128 / TILE_WIDTH;
    bg1F4->viewTilesY = 128 / TILE_WIDTH;
    bg1F4->paletteOffset = 0;
    bg1F4->flags = BGLAYER_FLAGS_SLOT(1);
    BgLayer_RenderTilemap(bg1F4);

    gBgControlRegs[2] = BGCNT_SCREENBASE(27) | BGCNT_CHARBASE(2) | BGCNT_256COLOR | BGCNT_AFF128x128 | BGCNT_PRIORITY(1);
    gBgScrollShadow[2][0] = 0;
    gBgScrollShadow[2][1] = 0;

    bg = &cs->bgNameAffine;
    charPartner = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_PARTNER]];
    bg->tileGfx.dstAddr = BG_CHAR_ADDR(2);
    bg->tileGfx.animId = 0;
    bg->vramMap = BG_SCREEN_ADDR(27);
    bg->reserved18 = 0;
    bg->reserved1A = 0;
    bg->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_SPIN_NAMES + charPartner];
    bg->srcTileX = 0;
    bg->srcTileY = 0;
    bg->destTileX = 0;
    bg->destTileY = 0;
    bg->viewTilesX = 128 / TILE_WIDTH;
    bg->viewTilesY = 128 / TILE_WIDTH;
    bg->paletteOffset = 0;
    bg->flags = BGLAYER_FLAG_AFFINE_HINT | BGLAYER_FLAGS_SLOT(2);
    BgLayer_RenderTilemap(bg);
}

void CharSelect_ResetNameTagSprites(CharSelectMenu *cs)
{
    SpriteInstance *s;
    SpriteInstance *s2;
    u8 descIndex;

    s = &cs->sprNameTagBack;
    s->animId = kCharSelectNameTagBackdropTileInfo[0].animId;
    s->variant = kCharSelectNameTagBackdropTileInfo[0].variant;
    s->lastVariantId = -1;
    s->x = I(cs->qTagPos[CHARSEL_SLOT_LEAD].x);
    s->y = I(cs->qTagPos[CHARSEL_SLOT_LEAD].y);
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(1);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = FRAME_BIT_MASK_SKIP_PALETTE_LOAD;
    SpriteAnim_Step(s);

    s2 = &cs->sprDescription;
    descIndex = cs->charAnimState - 13;
    s2->animId = kCharSelectBlurbTiles[descIndex + (cs->language * 8)].animId;
    s2->variant = kCharSelectBlurbTiles[descIndex + (cs->language * 8)].variant;
    SpriteAnim_Step(s2);
}

void CharSelect_TaskBackSlideIn(void)
{
    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);
    u8 doneCount = 0;

    u16 unusedU16;

    if (cs->fadeSetupPending != 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[WINREG_WININ] |= 0x3F;
        gWindowRegs[WINREG_WINOUT] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FBF;
        gBlendRegs.fadeAmount = 0x10;
        cs->qFadeBrightness = 0x1000;
        cs->fadeSetupPending = 0;
    }

    if ((cs->entryKind == CHARSEL_ENTRY_STORY_COOP) && !CharSelect_CheckLinkAlive(cs)) {
        LinkError_Show();
        return;
    }

    CharSelect_StepNameAngle(cs);
    CharSelect_DrawHeader(cs);
    CharSelect_DrawPlayerNameTag(cs);
    CharSelect_DrawPartnerNameTag(cs);
    CharSelect_ApplyScrollTwoBgs(cs);
    CharSelect_UpdateNameAffine(cs);

    if (CharSelect_SlideChosenToTeam(cs, 1) == 1) {
        doneCount++;
    }
    if (CharSelect_SlideActiveToTeam(cs, 1) == 1) {
        doneCount++;
    }
    if (CharSelect_SlidePlayerTagToTeam(cs, 1) == 1) {
        doneCount++;
    }
    if (CharSelect_SlidePartnerTagToTeam(cs, 1) == 1) {
        doneCount++;
    }

    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = I(cs->qFadeBrightness);
        cs->qFadeBrightness -= Q(1);
    } else if (doneCount == 4) {
        cs->charAnimState = 14;
        if (cs->entryKind == CHARSEL_ENTRY_STORY_COOP) {
            CharSelect_EmptyHandlerB(cs);
        }
        if (CharSelect_CheckStateIdle(cs, 0xEU)) {
            cs->fadeSetupPending = 1;
            gBlendRegs.fadeAmount = 0;
            gRunningTask->entryFn = CharSelect_TaskChoosePartner;
        }
    }
}

void CharSelect_ShowTeamDescription(CharSelectMenu *cs)
{
    SpriteInstance *unusedSprite;
    SpriteInstance *spr9C = &cs->sprDescription;
    s32 descIndex;
    u8 charPlayer = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];
    u8 charPartner = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_PARTNER]];

    if ((charPlayer == 0) || (charPartner == 0)) {
        if ((charPlayer == 2) || (charPartner == 2)) {
            descIndex = 4;
        } else if ((charPlayer == 3) || (charPartner == 3)) {
            descIndex = 6;
        } else if ((charPlayer == 4) || (charPartner == 4)) {
            descIndex = 3;
        } else {
            descIndex = 2;
        }
    } else if (((charPlayer == 4) && (charPartner == 1)) || ((charPlayer == 1) && (charPartner == 4))) {
        descIndex = 5;
    } else {
        descIndex = 2;
    }
    spr9C->animId = kCharSelectBlurbTiles[descIndex + (cs->language * 8)].animId;
    spr9C->variant = kCharSelectBlurbTiles[descIndex + (cs->language * 8)].variant;
    SpriteAnim_Step(spr9C);

    {
        SpriteInstance *s = &cs->sprNameTagBack;
        s->animId = kCharSelectCombinedBackdropTileInfo[0].animId;
        s->variant = kCharSelectCombinedBackdropTileInfo[0].variant;
        s->lastVariantId = -1;
        s->x = I(cs->qTagPos[CHARSEL_SLOT_LEAD].x);
        s->y = I(cs->qTagPos[CHARSEL_SLOT_LEAD].y);
        s->oamOrderBits = 0x40;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
}

UNUSED
void CharSelect_LoadNameTilemap(CharSelectMenu *cs, u8 tilemapIndex)
{
    BgLayerState *bg;

    gDisplayControl |= DISPCNT_BG1_ON;

    gBgControlRegs[1] = BGCNT_SCREENBASE(3) | BGCNT_CHARBASE(3) | BGCNT_256COLOR | BGCNT_PRIORITY(0);
    gBgScrollShadow[1][0] = 0;
    gBgScrollShadow[1][1] = 0;
    bg = &cs->bgNameText;
    bg->tileGfx.dstAddr = BG_CHAR_ADDR(3);
    bg->tileGfx.animId = 0;
    bg->vramMap = BG_SCREEN_ADDR(3);
    bg->reserved18 = 0;
    bg->reserved1A = 0;
    bg->mapAssetId = kCharSelectTilemapIds[tilemapIndex - 2];
    bg->srcTileX = 0;
    bg->srcTileY = 0;
    bg->destTileX = 0;
    bg->destTileY = 0;
    bg->viewTilesX = 128 / TILE_WIDTH;
    bg->viewTilesY = 128 / TILE_WIDTH;
    bg->paletteOffset = 0;
    bg->flags = 5;
    BgLayer_RenderTilemap(bg);

    if (tilemapIndex == 4 || tilemapIndex == 6 || tilemapIndex == 3) {
        if (kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]] == 0) {
            cs->qNameSpinScale = +Q(16);
        } else {
            cs->qNameSpinScale = -Q(16);
        }
    } else if (tilemapIndex == 5) {
        if (kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]] == 1) {
            cs->qNameSpinScale = +Q(16);
        } else {
            cs->qNameSpinScale = -Q(16);
        }
    }

    cs->nameAngle = 0;
}

void CharSelect_ShowOkBackground(CharSelectMenu *cs)
{
    BgLayerState *bg;

    gDisplayControl = DISPCNT_OBJ_ON | DISPCNT_BG0_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_1;

    gBgControlRegs[2] = BGCNT_SCREENBASE(27) | BGCNT_CHARBASE(2) | BGCNT_256COLOR | BGCNT_PRIORITY(1);
    gBgScrollShadow[2][0] = 0;
    gBgScrollShadow[2][1] = 0;
    cs->qNameBgX = Q(120);
    cs->qNameBgY = Q(85);
    bg = &cs->bgNameAffine;
    bg->tileGfx.dstAddr = BG_CHAR_ADDR(2);
    bg->tileGfx.animId = 0;
    bg->vramMap = BG_SCREEN_ADDR(27);
    bg->reserved18 = 0;
    bg->reserved1A = 0;
    bg->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_SPIN_OK];
    bg->srcTileX = 0;
    bg->srcTileY = 0;
    bg->destTileX = 0;
    bg->destTileY = 0;
    bg->viewTilesX = 128 / TILE_WIDTH;
    bg->viewTilesY = 128 / TILE_WIDTH;
    bg->paletteOffset = 0;
    bg->flags = BGLAYER_FLAG_AFFINE_HINT | BGLAYER_FLAGS_SLOT(2);
    BgLayer_RenderTilemap(bg);
}

void CharSelect_TaskResumePlayerPick(void)
{
    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);

    CharSelect_DrawHeader(cs);
    CharSelect_DrawPlayerNameTag(cs);
    CharSelect_DrawPartnerNameTag(cs);
    CharSelect_ApplyScrollTwoBgs(cs);
    CharSelect_UpdateNameAffine(cs);

    if (cs->charAnimState > 11) {
        cs->charAnimState = 1;
        cs->qActiveCharX = Q(DISPLAY_CENTER_X);
        cs->qActiveCharY = Q(DISPLAY_CENTER_Y);
        cs->cursorIndex = cs->menuSlot[CHARSEL_SLOT_LEAD];
    }

    {
        SpriteInstance *s = &cs->sprDescription;
        s->animId = kCharSelectBlurbTiles[cs->language * 8].animId;
        s->variant = kCharSelectBlurbTiles[cs->language * 8].variant;
        SpriteAnim_Step(s);
    }

    cs->charAnimState = 4;
    cs->nameAngle = 0;
    cs->qNameBgX = Q(120);
    cs->qNameBgY = Q(85);
    gRunningTask->entryFn = CharSelect_TaskChoosePlayer;
}

void CharSelect_TaskCancelPartnerPick(void)
{
    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);
    BgLayerState *bgName;
    u8 linkReady;
    u32 createIndexCopy;
    u8 character;

    CharSelect_DrawHeader(cs);
    CharSelect_DrawPlayerNameTag(cs);
    CharSelect_DrawPartnerNameTag(cs);
    CharSelect_ApplyScrollTwoBgs(cs);
    CharSelect_UpdateNameAffine(cs);
    CharSelect_SlideActivePortrait(cs, 1);
    CharSelect_StepNameAngle(cs);
    CharSelect_SlidePlayerNameTagX(cs, 1);
    CharSelect_SyncPartnerNameTagX(cs);

    if (CharSelect_SlideChosenPanel(cs, 1) == 1) {
        cs->qChosenCharX = Q(320);
        cs->cursorIndex = cs->menuSlot[CHARSEL_SLOT_LEAD];
        cs->charAnimState = 31;
        cs->qActiveCharX = Q(DISPLAY_CENTER_X);
        cs->qActiveCharY = Q(DISPLAY_CENTER_Y);
        bgName = &cs->bgNameAffine;
        character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];
        bgName->tileGfx.dstAddr = BG_CHAR_ADDR(2);
        bgName->tileGfx.animId = 0;
        bgName->vramMap = BG_SCREEN_ADDR(27);
        bgName->reserved18 = 0;
        bgName->reserved1A = 0;
        if (!(ACTIVE_SAVE_PTR->characterUnlockMask & kCharacterSelectUnlockBits[character])) {
            bgName->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_SPIN_LOCKED];
        } else {
            bgName->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_SPIN_NAMES + character];
        }
        bgName->srcTileX = 0;
        bgName->srcTileY = 0;
        bgName->destTileX = 0;
        bgName->destTileY = 0;
        bgName->viewTilesX = 128 / TILE_WIDTH;
        bgName->viewTilesY = 128 / TILE_WIDTH;
        bgName->paletteOffset = 0;
        bgName->flags = 6;
        BgLayer_RenderTilemap(bgName);

        cs->qTagPos[CHARSEL_SLOT_PARTNER].y = Q(145);
        gRunningTask->entryFn = CharSelect_TaskResumePlayerPick;
    } else if ((cs->entryKind == CHARSEL_ENTRY_STORY_COOP) && (CharSelect_CheckLinkAlive(cs) == 0)) {
        LinkError_Show();
    } else {
        u32 pressedA = gKeysDown & A_BUTTON;
#ifndef NON_MATCHING
        register u32 scratchIndex asm("r0");
#else
        u32 scratchIndex;
#endif
        createIndexCopy = cs->entryKind;
        if (pressedA) {
            scratchIndex = createIndexCopy;
            if ((scratchIndex != 0) && (scratchIndex != 3)) {
                linkReady = (u32)(0 - (gLinkSioStatus & 0x80)) >> 0x1F;
            } else {
                linkReady = 1;
            }
            if (linkReady != 0) {
                cs->charAnimState = 0xC;
#ifndef NON_MATCHING
                asm("lsl %0, %1, #24\n"
                    "lsr %0, %0, #24\n"
                    : "=r"(scratchIndex)
                    : "r"(createIndexCopy));
#else
                scratchIndex = (u8)createIndexCopy;
#endif
                if (scratchIndex == 1) {
                    CharSelect_EmptyHandlerB(cs);
                }
                gRunningTask->entryFn = CharSelect_TaskEnterPartnerPick;
                return;
            }
        }
#ifndef NON_MATCHING
        asm("lsl %0, %1, #24\n"
            "lsr %0, %0, #24\n"
            : "=r"(scratchIndex)
            : "r"(createIndexCopy));
        asm("" ::"r"(scratchIndex));
#else
        scratchIndex = (u8)createIndexCopy;
#endif
    }
}

bool32 CharSelect_SlideChosenPanel(CharSelectMenu *cs, u8 reverse)
{
    s32 qDelta;

    u8 count = 0;

    if (reverse != 0) {
        qDelta = -Q(7.875);

        if (cs->qChosenCharX < Q(120)) {
            cs->qChosenCharX += Q(6);
            cs->qNameTextBgX -= Q(6);
        } else {
            cs->qChosenCharX = Q(120);
            cs->qNameTextBgX = Q(201);
            count += 1;
        }

        if (cs->qBackdropScrollX > 0) {
            cs->qBackdropScrollX += qDelta;
            if (cs->qBackdropScrollX < 0) {
                cs->qBackdropScrollX = 0;
            }
        } else {
            cs->qBackdropScrollX = Q(0);
            count += 1;
        }
    } else {
        qDelta = +Q(7.875);

        if (I(cs->qChosenCharX) > 60) {
            cs->qChosenCharX -= Q(6);
            cs->qNameTextBgX += Q(6);
        } else {
            cs->qChosenCharX = Q(60);
            cs->qNameTextBgX = Q(261);
            count += 1;
        }

        if (cs->qBackdropScrollX < Q(120)) {
            cs->qBackdropScrollX += qDelta;
            if (cs->qBackdropScrollX > Q(120)) {
                cs->qBackdropScrollX = Q(120);
            }
        } else {
            cs->qBackdropScrollX = Q(120);
            count += 1;
        }
    }
    if (count == 2) {
        return TRUE;
    } else {
        return FALSE;
    }
}

bool32 CharSelect_CheckLinkAlive(CharSelectMenu *cs)
{
    s32 unusedValue;
    s32 linkState = 0x20;

    if ((cs->entryKind == CHARSEL_ENTRY_STORY_COOP) && ((u32)gStageData.playerIndex > 1)) {
        linkState = 0x22;
    }

    if (0x80 & gLinkSioStatus) {
        if (!(gLinkSioStatus & 2)) {
            linkState = 0x21;
        }
    } else {
        if (!(gLinkSioStatus & 1)) {
            linkState = 0x21;
        }
    }

    if (linkState == 0x21) {
        cs->linkLostFrames++;
    }

    if (cs->linkLostFrames >= 120) {
        switch (linkState) {
            case 32:
                return 1;
            case 33:
                return 0;
            case 34:
                return 0;
        }
        cs->linkLostFrames = 0;
        return 1;
    }

    return 1;
}

void CharSelect_DrawArrows(CharSelectMenu *cs)
{
    s16 unusedS16;
    s32 centerX;
    s32 xa, xb;
    u32 unusedU32;
    u8 i;

    SpriteInstance *s = &cs->sprArrow;
    u32 max = 2;
    if (cs->charAnimState > 13) {
        centerX = 180;
    } else {
        centerX = 120;
    }

    i = 0;
    xa = -40 + centerX;
    xb = +40 + centerX;

    for (; i < max; i++) {
        if (i != 0) {
            s->x = xa - I(cs->qArrowSpread);
        } else {
            s->x = xb + I(cs->qArrowSpread);
        }
        s->y = I(cs->qArrowY);

        if (i != 0) {
            FRAME_BIT_RAISE(s, X_FLIP);
        } else {
            FRAME_BIT_LOWER(s, X_FLIP);
        }
        SpriteDraw_Emit(s);
    }
}

void CharSelect_DrawHeader(CharSelectMenu *cs)
{
    SpriteInstance *s;
    u32 unusedU32;

    u8 i;
    for (i = 0; i < 2; i++) {
        s = &cs->sprHeaderBackdrop;
        s->x = I(cs->qHeaderX);
        s->y = I(cs->qHeaderY);

        if (i != 0) {
            FRAME_BIT_LOWER(s, X_FLIP);
        } else {
            FRAME_BIT_RAISE(s, X_FLIP);
        }
        SpriteDraw_Emit(s);
    }

    s = &cs->sprDescription;
    s->x = I(cs->qPromptX);
    s->y = I(cs->qPromptY);
    SpriteDraw_Emit(s);
}

void CharSelect_DrawPlayerNameTag(CharSelectMenu *cs)
{
    SpriteInstance *s;
    u32 langIndex;
    u8 langValue;
    u8 character;
    u8 i;

    for (i = 0; i < 2; i++) {
        s = &cs->sprNameTagBack;
        s->x = I(cs->qTagPos[CHARSEL_SLOT_LEAD].x);
        s->y = I(cs->qTagPos[CHARSEL_SLOT_LEAD].y);
        s->paletteSlot = 0;
        if (i != 0) {
            FRAME_BIT_RAISE(s, X_FLIP);
        } else {
            FRAME_BIT_LOWER(s, X_FLIP);
        }
        SpriteDraw_Emit(s);
    }

    langValue = cs->language;
    langIndex = (u32)((0 - langValue) | langValue) >> 0x1F;
    character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];
    s = &cs->sprPlayerName;
    if (!(ACTIVE_SAVE_PTR->characterUnlockMask & kCharacterSelectUnlockBits[character])) {
        s->animId = kCharSelectNameLabelTiles[6 + (langIndex * 8)].animId;
        s->variant = kCharSelectNameLabelTiles[6 + (langIndex * 8)].variant;
    } else {
        s->animId = kCharSelectNameLabelTiles[character + (langIndex * 8)].animId;
        s->variant = kCharSelectNameLabelTiles[character + (langIndex * 8)].variant;
    }
    s->x = (s16)((s32)cs->qTagPos[CHARSEL_SLOT_LEAD].x >> 8);
    s->y = (s16)((s32)cs->qTagPos[CHARSEL_SLOT_LEAD].y >> 8);
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void CharSelect_DrawPartnerNameTag(CharSelectMenu *cs)
{
    SpriteInstance *s;
    u32 langIndex;
    u32 unusedU32;
    u8 lang;
    PlayableId character;
    u8 i;

    for (i = 0; i < 2; i++) {
        s = &cs->sprNameTagBack;
        s->x = I(cs->qTagPos[CHARSEL_SLOT_PARTNER].x);
        s->y = I(cs->qTagPos[CHARSEL_SLOT_PARTNER].y);
        s->paletteSlot = 1;
        if (i != 0) {
            FRAME_BIT_RAISE(s, X_FLIP);
        } else {
            FRAME_BIT_LOWER(s, X_FLIP);
        }
        SpriteDraw_Emit(s);
    }

    lang = cs->language;
    langIndex = (u32)((0 - lang) | lang) >> 0x1F;
    character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_PARTNER]];

    s = &cs->sprPartnerName;
    if (!(ACTIVE_SAVE_PTR->characterUnlockMask & kCharacterSelectUnlockBits[character])) {
        s->animId = kCharSelectNameLabelTiles[6 + (langIndex * 8)].animId;
        s->variant = kCharSelectNameLabelTiles[6 + (langIndex * 8)].variant;
    } else {
        s->animId = kCharSelectNameLabelTiles[character + (langIndex * 8)].animId;
        s->variant = kCharSelectNameLabelTiles[character + (langIndex * 8)].variant;
    }
    s->x = I(cs->qTagPos[CHARSEL_SLOT_PARTNER].x);
    s->y = I(cs->qTagPos[CHARSEL_SLOT_PARTNER].y);
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void CharSelect_DrawTeamNameTags(CharSelectMenu *cs)
{
    u8 *unusedPtr;
    SpriteInstance *s;
    s32 unusedValue;
    u32 unusedU32;
    u8 playerList;
    u8 partnerList;
    u8 i;
    const u8(*layoutRow)[3];

    playerList = cs->menuSlot[CHARSEL_SLOT_LEAD];
    partnerList = cs->menuSlot[CHARSEL_SLOT_PARTNER];

    if (cs->language != LANG_JA) {
        layoutRow = &kCharSelectPairNameXLatin[((playerList * 8) + partnerList)];
    } else {
        layoutRow = &kCharSelectPairNameXJp[((playerList * 8) + partnerList)];
    }

    for (i = 0; i < 2; i++) {
        s = &cs->sprNameTagBack;
        s->x = DISPLAY_CENTER_X;
        s->y = I(cs->qTagPos[CHARSEL_SLOT_LEAD].y);
        if (i != 0) {
            FRAME_BIT_RAISE(s, X_FLIP);
        } else {
            FRAME_BIT_LOWER(s, X_FLIP);
        }
        SpriteDraw_Emit(s);
    }

    s = &cs->sprPlayerName;
    s->x = (*layoutRow)[0];
    s->y = I(cs->qTagPos[CHARSEL_SLOT_LEAD].y);
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &cs->sprNameJoiner;
    s->x = (*layoutRow)[1];
    s->y = I(cs->qTagPos[CHARSEL_SLOT_LEAD].y);
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &cs->sprPartnerName;
    s->x = (*layoutRow)[2];
    s->y = I(cs->qTagPos[CHARSEL_SLOT_PARTNER].y);
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void CharSelect_ApplyScrollThreeBgs(CharSelectMenu *cs)
{
    gBgScrollShadow[0][0] = +I(cs->qBackdropScrollX);
    gBgScrollShadow[0][1] = +I(cs->qBackdropScrollY);
    gBgScrollShadow[1][0] = +I(cs->qNameTextBgX);
    gBgScrollShadow[1][1] = -I(cs->qNameTextBgY);
    gBgScrollShadow[2][0] = +I(cs->qNameBgX);
    gBgScrollShadow[2][1] = -I(cs->qNameBgY);
}

void CharSelect_TaskInit(void)
{
    CharSelectMenu *cs = TASK_PAYLOAD(gRunningTask);
    u8 unusedByte;
    void (*unusedCallback)();

    cs->portraitTiles[CHARSEL_SLOT_CHOSEN] = CharPortrait_Create(&cs->cursorIndex, &cs->charAnimState, &cs->qActiveCharX, &cs->qActiveCharY, cs->portraitTiles[0]);

    if (cs->entryKind == CHARSEL_ENTRY_STORY_COOP) {
        CoopLink_StartZoneSync();
        gRunningTask->entryFn = CharSelect_TaskLinkSetup;
    } else if (cs->entryKind == CHARSEL_ENTRY_VARIANT_2) {
        MpLobby_Open();
        gRunningTask->entryFn = CharSelect_TaskLinkSetup;
    } else {
        gRunningTask->entryFn = CharSelect_TaskFadeIn;
    }
}

bool32 CharSelect_StepNameAngle(CharSelectMenu *cs)
{
    cs->nameAngle += 0xC0;
    return TRUE;
}

bool32 CharSelect_SlideActiveIn(CharSelectMenu *cs)
{
    s32 centerX = DISPLAY_CENTER_X;

    if (cs->slideDir == 0) {
        cs->qActiveCharX -= Q(14);
        if (cs->qActiveCharX <= Q(centerX)) {
            cs->qActiveCharX = Q(centerX);
            return 1;
        }
    } else {
        cs->qActiveCharX += Q(14);
        if (cs->qActiveCharX >= Q(centerX)) {
            cs->qActiveCharX = Q(centerX);
            return 1;
        }
    }

    return 0;
}

u32 CharSelect_RaisePlayerNameTag(CharSelectMenu *cs)
{
    if (cs->qTagPos[CHARSEL_SLOT_LEAD].y <= Q(145)) {
        cs->qTagPos[CHARSEL_SLOT_LEAD].y = Q(145);
        return 1;
    }

    cs->qTagPos[CHARSEL_SLOT_LEAD].y -= Q(6);
    if (cs->qTagPos[CHARSEL_SLOT_LEAD].y < Q(145)) {
        cs->qTagPos[CHARSEL_SLOT_LEAD].y = Q(145);
    }

    return 0;
}

u32 CharSelect_RaisePartnerNameTag(CharSelectMenu *cs)
{
    s32 curY;
    s32 newY;

    curY = cs->qTagPos[CHARSEL_SLOT_PARTNER].y;
    if (curY <= Q(145)) {
        cs->qTagPos[CHARSEL_SLOT_PARTNER].y = Q(145);
        return 1;
    }
    newY = curY + 0xFFFFFA00;
    cs->qTagPos[CHARSEL_SLOT_PARTNER].y = newY;
    if (newY <= 0x90FF) {
        cs->qTagPos[CHARSEL_SLOT_PARTNER].y = Q(145);
    }
    return 0;
}

bool32 CharSelect_SlideActiveOut(CharSelectMenu *cs)
{
    if (cs->slideDir == 0) {
        cs->qActiveCharX -= Q(14);
        if (cs->qActiveCharX <= -Q(90)) {
            cs->qActiveCharX = +Q(300);
            return TRUE;
        }
    } else {
        cs->qActiveCharX += Q(14);
        if (cs->qActiveCharX >= Q(330)) {
            cs->qActiveCharX = -Q(60);
            return TRUE;
        }
    }

    return FALSE;
}

bool32 CharSelect_LowerPlayerNameTag(CharSelectMenu *cs)
{
    if (cs->qTagPos[CHARSEL_SLOT_LEAD].y < Q(180)) {
        cs->qTagPos[CHARSEL_SLOT_LEAD].y += Q(6);
        return FALSE;
    } else {
        cs->qTagPos[CHARSEL_SLOT_LEAD].y = Q(180);
        return TRUE;
    }
}

bool32 CharSelect_LowerPartnerNameTag(CharSelectMenu *cs)
{
    if (cs->qTagPos[CHARSEL_SLOT_PARTNER].y < Q(180)) {
        cs->qTagPos[CHARSEL_SLOT_PARTNER].y += Q(6);
        return FALSE;
    } else {
        cs->qTagPos[CHARSEL_SLOT_PARTNER].y = Q(180);
        return TRUE;
    }
}

bool32 CharSelect_StepArrowPulse(CharSelectMenu *cs)
{
    if (cs->qArrowSpread < Q(5)) {
        cs->qArrowSpread += Q(0.25);
    } else {
        cs->qArrowSpread = 0;
    }
    cs->qArrowY = Q(90);

    return TRUE;
}

void CharSelect_SlideNameBgIn(CharSelectMenu *cs)
{
    s32 center = DISPLAY_CENTER_X;

    if (cs->slideDir == 0) {
        cs->qNameBgX -= Q(14);
        if (cs->qNameBgX <= Q(center)) {
            cs->qNameBgX = Q(center);
        }
    } else {
        cs->qNameBgX += Q(14);
        if (cs->qNameBgX >= Q(center)) {
            cs->qNameBgX = Q(center);
        }
    }
}

void CharSelect_SlideNameBgOut(CharSelectMenu *cs)
{
    if (cs->slideDir == 0) {
        cs->qNameBgX -= Q(14);
        if (cs->qNameBgX <= -Q(90)) {
            cs->qNameBgX = Q(300);
        }
    } else {
        cs->qNameBgX += Q(14);
        if (cs->qNameBgX >= Q(330)) {
            cs->qNameBgX = -Q(60);
        }
    }
}

bool32 CharSelect_SlideActivePortrait(CharSelectMenu *cs, u8 reverse)
{
    s32 qBaseStep = Q(5);
    s32 qBgStep = Q(3.75);
    s32 qPortraitStep = qBaseStep + qBgStep;
    s32 qBgExtra = Q(3.25);
    qBgStep = qBaseStep + qBgExtra;

    if (reverse != 0) {
        if (cs->qActiveCharX >= Q(300)) {
            cs->qActiveCharX = Q(300);
            return TRUE;
        }

        cs->qActiveCharX += qPortraitStep;
        if (cs->qActiveCharX > Q(300)) {
            cs->qActiveCharX = Q(300);
        }
        cs->qNameBgX += Q(8.25);
        if (cs->qNameBgX > Q(300)) {
            cs->qNameBgX = Q(300);
        }
    } else {
        if (cs->qActiveCharX <= Q(180)) {
            cs->qActiveCharX = Q(180);
            return TRUE;
        }

        cs->qActiveCharX -= Q(8.75);
        if (cs->qActiveCharX < Q(180)) {
            cs->qActiveCharX = Q(180);
        }

        cs->qNameBgX -= Q(8.25);
        if (cs->qNameBgX < Q(110)) {
            cs->qNameBgX = Q(110);
        }
    }

    return FALSE;
}

u32 CharSelect_SlidePlayerNameTagX(CharSelectMenu *cs, u8 reverse)
{
    s32 reachedTarget = 0;

    if (reverse != 0) {
        if (cs->qTagPos[CHARSEL_SLOT_LEAD].x < Q(120)) {
            cs->qTagPos[CHARSEL_SLOT_LEAD].x += Q(6.0625);
        } else {
            cs->qTagPos[CHARSEL_SLOT_LEAD].x = Q(120);
            reachedTarget = 1;
        }
    } else if (cs->qTagPos[CHARSEL_SLOT_LEAD].x > Q(60)) {
        cs->qTagPos[CHARSEL_SLOT_LEAD].x -= Q(6.0625);
    } else {
        cs->qTagPos[CHARSEL_SLOT_LEAD].x = Q(60);
        reachedTarget = 1;
    }
    if (reachedTarget == 0) {
        return 0;
    }
    return 1;
}

bool32 CharSelect_SyncPartnerNameTagX(CharSelectMenu *cs)
{
    cs->qTagPos[CHARSEL_SLOT_PARTNER].x = cs->qActiveCharX;
    return TRUE;
}

u32 CharSelect_SlideChosenToTeam(CharSelectMenu *cs, u8 reverse)
{
    if (reverse == 0) {
        if (cs->qChosenCharX < Q(90)) {
            s32 stepCount = 3;
#ifndef NON_MATCHING
            asm("" ::"r"(stepCount));
#endif
            stepCount = Q(stepCount);
            cs->qChosenCharX += Q(3);
        } else {
            cs->qChosenCharX = Q(90);
            return 1;
        }
    } else {
        if (cs->qChosenCharX <= Q(60)) {
            cs->qChosenCharX = Q(60);
            return 1;
        } else {
            cs->qChosenCharX -= Q(3);
        }
    }

    return 0;
}

bool32 CharSelect_SlideActiveToTeam(CharSelectMenu *cs, u8 reverse)
{
    s32 unusedValueA;
    s32 unusedValueB;
    s32 unusedValueC;

    if (reverse == 0) {
        unusedValueA = cs->qActiveCharX;
        if (cs->qActiveCharX > Q(150)) {
            cs->qActiveCharX -= Q(3);
        } else {
            cs->qActiveCharX = Q(150);
            return 1;
        }
    } else {
        s32 stepCount;
        if (cs->qActiveCharX >= Q(180)) {
            cs->qActiveCharX = Q(180);
            return 1;
        }
        stepCount = 3;
#ifndef NON_MATCHING
        asm("" ::"r"(stepCount));
#endif
        stepCount = Q(stepCount);
        cs->qActiveCharX += stepCount;
    }

    return 0;
}

u32 CharSelect_SlidePlayerTagToTeam(CharSelectMenu *cs, u8 reverse)
{
    u8 reachedCount = 0;
    s32 step = 3;

    if (reverse == 0) {
        if (cs->qTagPos[CHARSEL_SLOT_LEAD].x < Q(95)) {
            cs->qTagPos[CHARSEL_SLOT_LEAD].x += Q(step);
        } else {
            cs->qTagPos[CHARSEL_SLOT_LEAD].x = Q(95);
            reachedCount = 1;
        }

        if (cs->qNameTextBgX > Q(201)) {
            cs->qNameTextBgX -= Q(step);
        } else {
            cs->qNameTextBgX = Q(201);
            reachedCount += 1;
        }
    } else {
        if (cs->qTagPos[CHARSEL_SLOT_LEAD].x > Q(60)) {
            cs->qTagPos[CHARSEL_SLOT_LEAD].x -= Q(3);
        } else {
            cs->qTagPos[CHARSEL_SLOT_LEAD].x = Q(60);
            reachedCount = 1;
        }

        if (cs->qNameTextBgX < Q(261)) {
            cs->qNameTextBgX += Q(step);
        } else {
            cs->qNameTextBgX = Q(261);
            reachedCount += 1;
        }
    }

    if (reachedCount == 2) {
        return 1;
    } else {
        return 0;
    }
}

u32 CharSelect_SlidePartnerTagToTeam(CharSelectMenu *cs, u8 reverse)
{
    u8 reachedCount = 0;
    s32 step = 3;

    if (reverse == 0) {
        if (cs->qTagPos[CHARSEL_SLOT_PARTNER].x > Q(145)) {
            cs->qTagPos[CHARSEL_SLOT_PARTNER].x -= Q(3);
        } else {
            cs->qTagPos[CHARSEL_SLOT_PARTNER].x = Q(145);
            reachedCount += 1;
        }
        if (cs->qNameBgX >= Q(201)) {
#ifndef NON_MATCHING
            register s32 v asm("r0");
            asm("mov %0, #0xC9\n"
                "lsl %0, #8"
                : "=r"(v));
#else
            s32 v = Q(201);
#endif

            cs->qNameBgX = v;
            reachedCount += 1;
        } else {
            cs->qNameBgX += Q(step);
        }
    } else {
        if (cs->qTagPos[CHARSEL_SLOT_PARTNER].x < Q(180)) {
            cs->qTagPos[CHARSEL_SLOT_PARTNER].x = cs->qTagPos[CHARSEL_SLOT_PARTNER].x + Q(step);
        } else {
            cs->qTagPos[CHARSEL_SLOT_PARTNER].x = Q(180);
            reachedCount += 1;
        }

        if (cs->qNameBgX < Q(180)) {
            cs->qNameBgX += Q(step);
        } else {
            cs->qNameBgX = Q(180);
            reachedCount += 1;
        }
    }

    if (reachedCount == 2) {
        return 1;
    } else {
        return 0;
    }
}

void CharSelect_ShowChosenName(CharSelectMenu *cs)
{
    BgLayerState *bg = &cs->bgNameText;
    s16 character = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];

    gDisplayControl |= DISPCNT_BG1_ON;

    bg->tileGfx.dstAddr = BG_CHAR_ADDR(3);
    bg->vramMap = BG_SCREEN_ADDR(3);
    bg->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_STATIC_NAMES + character];
    bg->flags = 1;
    BgLayer_RenderTilemap(bg);
    cs->charAnimState = 3;
    if (cs->entryKind == CHARSEL_ENTRY_STORY_COOP) {
        CharSelect_EmptyHandlerB(cs);
    }
}

u32 CharSelect_FinishSlideRight(CharSelectMenu *cs)
{
    u32 result = 0;
    if (cs->qActiveCharX == Q(330)) {
        result = 1;
    } else {
        if (CharSelect_SlideActiveOut(cs) == 1) {
            cs->cursorIndex = cs->targetIndex;
            result = 1;
            cs->qActiveCharX = Q(330);
            cs->menuSlot[CHARSEL_SLOT_LEAD] = cs->cursorIndex;
        }
    }

    return result;
}

bool32 CharSelect_FinishSlideLeft(CharSelectMenu *cs)
{
    bool32 result = FALSE;

    if (cs->qActiveCharX == -Q(90)) {
        result = TRUE;
    } else {
        if (CharSelect_SlideActiveOut(cs) == 1) {
            cs->cursorIndex = cs->targetIndex;
            result = TRUE;
            cs->qActiveCharX = -Q(90);
            cs->menuSlot[CHARSEL_SLOT_LEAD] = cs->targetIndex;
        }
    }
    return result;
}

void CharSelect_ApplyScrollTwoBgs(CharSelectMenu *cs)
{
    gBgScrollShadow[0][0] = +I(cs->qBackdropScrollX);
    gBgScrollShadow[0][1] = +I(cs->qBackdropScrollY);
    gBgScrollShadow[1][0] = +I(cs->qNameTextBgX);
    gBgScrollShadow[1][1] = -I(cs->qNameTextBgY);
}

void CharSelect_UpdateNameAffine(CharSelectMenu *cs)
{
    BgLayer_ComputeAffineReg
    ((u16)cs->nameAngle >> 6, (s32)((u16)cs->qNameSpinScale << 0x10) >> 0x14, 0x100, 0x40, 0x40, (s32)(cs->qNameBgX << 8) >> 0x10,
     (s32)(cs->qNameBgY << 8) >> 0x10, gBgAffineParams);
}

void CharSelect_EmptyHandlerB(CharSelectMenu *cs) { }

bool32 CharSelect_CheckStateIdle(CharSelectMenu *cs, s16 expectedState)
{
    s32 zero = 0;

    if ((cs->entryKind == CHARSEL_ENTRY_STORY_SOLO) || (cs->entryKind == CHARSEL_ENTRY_TA_RESULTS)) {
        return 1;
    }
    if ((zero == expectedState) && (zero == cs->charAnimState)) {
        return 1;
    }
    return 0;
}

u32 CharSelect_GetLinkRoleFlag(CharSelectMenu *cs)
{
    if ((cs->entryKind != CHARSEL_ENTRY_STORY_SOLO) && (cs->entryKind != CHARSEL_ENTRY_TA_RESULTS)) {
        return (u32)(-(gLinkSioStatus & 0x80)) >> 0x1F;
    }
    return 1;
}

void CharSelect_OnDestroy(TaskNode *t)
{
    CharSelectMenu *cs = TASK_PAYLOAD(t);
    VramHeap_Release(cs->sprHeaderBackdrop.tiles);
}
