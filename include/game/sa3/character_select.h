#ifndef INC_GAME_SA3_CHARACTER_SELECT_H
#define INC_GAME_SA3_CHARACTER_SELECT_H

#include "constants/characters.h" // PlayableId (incl. PLAYABLE_COUNT)
#include "game/screen_fade.h"
//#include "background.h"
#include "sprite.h"

// BUG: Note that resultVar in the CS_SIO_CHECK_*() macros gets checked,
//      even though it is not set if (cs->createIndex == 1)!
//      All the functions using this code don't initialize the variable in the original game.
#define CHARSEL_LINK_GUARD_CHOICE(resultVar, playerIndex)                                                                                             \
    if ((cs->entryKind != 0) && (cs->entryKind != 3)) {                                                                                \
        if (cs->entryKind == 1) {                                                                                                        \
            if (playerIndex == 0) {                                                                                                        \
                resultVar = CoopLink_SendZoneChoice(cs->targetIndex);                                                                                         \
            } else {                                                                                                                       \
                resultVar = CoopLink_PollZoneSyncSlot0();                                                                                                 \
            }                                                                                                                              \
            cs->linkFlags |= 0x10 & resultVar;                                                                                                  \
        }                                                                                                                                  \
        if (resultVar < 0) {                                                                                                               \
            LinkError_Show();                                                                                                                 \
            return;                                                                                                                        \
        }                                                                                                                                  \
    }

#define CHARSEL_LINK_GUARD_CONFIRM(resultVar, playerIndex)                                                                                             \
    if ((cs->entryKind != 0) && (cs->entryKind != 3)) {                                                                                \
        if (cs->entryKind == 1) {                                                                                                        \
            if (playerIndex == 0) {                                                                                                        \
                resultVar = CoopLink_SendZoneConfirm(cs->cursorIndex);                                                                                         \
            } else {                                                                                                                       \
                resultVar = CoopLink_SendZoneConfirmEcho();                                                                                                 \
            }                                                                                                                              \
            cs->linkFlags |= 0x10 & resultVar;                                                                                                  \
        }                                                                                                                                  \
                                                                                                                                           \
        if (resultVar < 0) {                                                                                                               \
            LinkError_Show();                                                                                                                 \
            return;                                                                                                                        \
        }                                                                                                                                  \
    }

#define CHARSEL_LINK_GUARD_PARTNER_CHOICE(resultVar, playerIndex)                                                                                             \
    if (cs->entryKind != 0 && cs->entryKind != 3) {                                                                                    \
        if (cs->entryKind == 1) {                                                                                                        \
            if (playerIndex == 0) {                                                                                                        \
                resultVar = CoopLink_PollZoneSyncSlot1();                                                                                                 \
            } else {                                                                                                                       \
                resultVar = CoopLink_SendZoneChoiceSlot1(cs->targetIndex);                                                                                         \
            }                                                                                                                              \
            cs->linkFlags |= 0x10 & resultVar;                                                                                                  \
        }                                                                                                                                  \
                                                                                                                                           \
        if (resultVar < 0) {                                                                                                               \
            LinkError_Show();                                                                                                                 \
            return;                                                                                                                        \
        }                                                                                                                                  \
    }

#define CHARSEL_LINK_GUARD_PARTNER_ACK(resultVar, playerIndex)                                                                                             \
    if (cs->entryKind != 0 && cs->entryKind != 3) {                                                                                    \
        if (cs->entryKind == 1) {                                                                                                        \
            if (playerIndex == 0) {                                                                                                        \
                resultVar = CoopLink_PollZoneDoneSlot1();                                                                                                 \
            } else {                                                                                                                       \
                resultVar = CoopLink_SendZoneAckSlot1(cs->targetIndex);                                                                                         \
            }                                                                                                                              \
            cs->linkFlags |= 0x10 & resultVar;                                                                                                  \
        }                                                                                                                                  \
                                                                                                                                           \
        if (resultVar < 0) {                                                                                                               \
            LinkError_Show();                                                                                                                 \
            return;                                                                                                                        \
        }                                                                                                                                  \
    }

// NOTE: The way they use the allocated tiles is a bit inconsistent...
// TODO: Multiplayer indices...
#define CHARSEL_SLOT_ACTIVE  0 // Character the player currently chooses (PlayerActor or CPU)
#define CHARSEL_SLOT_CHOSEN  1 // Character the player chose as main character
#define CHARSEL_SLOT_LEAD  PLAYER_SLOT_A // Main Character (after choosing both)
#define CHARSEL_SLOT_PARTNER PLAYER_SLOT_B // Partner Character (after choosing both)
#define CHARSEL_SLOT_COUNT   2

typedef enum {
    CHARSEL_ORDER_SONIC,
    CHARSEL_ORDER_TAILS,
    CHARSEL_ORDER_KNUCKLES,
    CHARSEL_ORDER_CREAM,
    CHARSEL_ORDER_AMY,

    CHARSEL_ORDER_COUNT = PLAYABLE_COUNT,
} CharSelectListOrder;
typedef enum {
    CHARSEL_ENTRY_STORY_SOLO,
    CHARSEL_ENTRY_STORY_COOP,
    CHARSEL_ENTRY_VARIANT_2,
    CHARSEL_ENTRY_TA_RESULTS, // Both after either ZONE_LOOP_VAR and Boss Time Attack
    CHARSEL_ENTRY_FACTORY,

    CHARSEL_ENTRY_COUNT
} CharSelectEntryKind;

// TODO: Try merging CharSelectMenu and CharSelectLinkMenu!
typedef struct CharSelectMenu {
    /* 0x00 */ u8 reserved00;
    /* 0x01 */ u8 slideDir;
    /* 0x02 */ u8 exitMode;
    /* 0x03 */ u8 cursorIndex;
    /* 0x04 */ u8 targetIndex;
    /* 0x05 */ u8 menuSlot[CHARSEL_SLOT_COUNT]; // The index, in order of *visual* appearance, in the menu. NOT the character index! Used to
                                              // index kCharSelectSlotCharacters[].
    /* 0x07 */ u8 entryKind;
    /* 0x08 */ u8 fromFactory;
    /* 0x09 */ u8 linkFlags;
    /* 0x09 */ u8 language;
    /* 0x0B */ u8 charAnimState;
    /* 0x0C */ u8 savedCharacters[2];
    /* 0x0E */ u16 fadeSetupPending;
    /* 0x10 */ u16 qFadeBrightness;
    /* 0x12 */ u16 nameAngle;
    /* 0x14 */ u16 announceTimer;
    /* 0x16 */ u16 linkLostFrames;
    /* 0x18 */ s16 qNameSpinScale;
    /* 0x1C */ void *portraitTiles[CHARSEL_SLOT_COUNT];
    /* 0x24 */ s32 qPromptX;
    /* 0x28 */ s32 qPromptY;
    /* 0x2C */ s32 qHeaderX;
    /* 0x30 */ s32 qHeaderY;
    /* 0x34 */ s32 qChosenCharX;
    /* 0x38 */ s32 qChosenCharY;
    /* 0x3C */ s32 qActiveCharX;
    /* 0x40 */ s32 qActiveCharY;
    /* 0x44 */ s32 qBackdropScrollX;
    /* 0x48 */ s32 qBackdropScrollY;
    /* 0x4C */ s32 qNameBgX;
    /* 0x50 */ s32 qNameBgY;
    /* 0x54 */ s32 qNameTextBgX;
    /* 0x58 */ s32 qNameTextBgY;
    /* 0x5C */ s32 qArrowSpread;
    /* 0x60 */ s32 qArrowY;
    /* 0x64 */ PointS32 qTagPos[CHARSEL_SLOT_COUNT];
    /* 0x74 */ SpriteInstance sprArrow;
    /* 0x9C */ SpriteInstance sprDescription;
    /* 0xC4 */ SpriteInstance sprHeaderBackdrop;
    /* 0xEC */ SpriteInstance sprPlayerName;
    /* 0x114 */ SpriteInstance sprNameTagBack;
    /* 0x13C */ SpriteInstance sprPartnerName;
    /* 0x164 */ SpriteInstance pad164;
    /* 0x18C */ SpriteInstance sprNameJoiner;
    /* 0x1B4 */ BgLayerState bgBackdrop;
    /* 0x1F4 */ BgLayerState bgNameText;
    /* 0x234 */ BgLayerState bgNameAffine;
} CharSelectMenu; /* 0x274 */

typedef struct CharSelectLinkMenu {
    /* 0x000 */ u8 language;
    /* 0x001 */ u8 menuSlot[CHARSEL_SLOT_COUNT]; // The index, in order of *visual* appearance, in the menu. NOT the character index! Used to
                                               // index kCharSelectSlotCharacters[].
    /* 0x003 */ u8 charAnimState;
    /* 0x004 */ u16 announceTimer;
    /* 0x006 */ u16 fadeSetupPending;
    /* 0x008 */ u16 qFadeBrightness;
    /* 0x00A */ u16 nameAngle;
    /* 0x00C */ s16 qNameSpinScale;
    /* 0x00E */ u8 pad0E[0x2 + 4];
    /* 0x014 */ u8 *readyFlagPtr; // &(CharSelectLinkData*)->unk16
    /* 0x018 */ u8 *linkPhasePtr; // TODO: Might be volatile pointer?
    /* 0x01C */ void *reserved1C[4];
    /* 0x02C */ void *reserved2C;
    /* 0x04C */ s8 *linkCursorPtr;
    /* 0x04C */ s32 qDescriptionX;
    /* 0x04C */ s32 qDescriptionY;
    /* 0x04C */ s32 qHeaderX;
    /* 0x04C */ s32 qHeaderY;
    /* 0x04C */ s32 qArrowSpread;
    /* 0x04C */ s32 qArrowY;
    /* 0x04C */ s32 qActiveCharX;
    /* 0x050 */ s32 qActiveCharY;
    /* 0x054 */ s32 qChosenCharX;
    /* 0x058 */ s32 qChosenCharY;
    /* 0x05C */ PointS32 qTagPos[CHARSEL_SLOT_COUNT];
    /* 0x06C */ s32 qNameBgX;
    /* 0x070 */ s32 qNameBgY;
    /* 0x070 */ s32 qNameTextBgX;
    /* 0x078 */ s32 qNameTextBgY;
    /* 0x07C */ s32 qBackdropScrollX; // TODO: Are these *actually* Q()?
    /* 0x080 */ s32 qBackdropScrollY; // TODO: Are these *actually* Q()?
    /* 0x084 */ u8 *portraitTiles[CHARSEL_SLOT_COUNT];
    /* 0x08C */ SpriteInstance sprArrow;
    /* 0x0B4 */ SpriteInstance sprDescription;
    /* 0x0DC */ SpriteInstance sprHeaderBackdrop;
    /* 0x104 */ SpriteInstance sprPlayerName;
    /* 0x12C */ SpriteInstance sprNameTagBack;
    /* 0x154 */ SpriteInstance sprPartnerName;
    /* 0x17C */ SpriteInstance pad17C; // unused?
    /* 0x1A4 */ SpriteInstance sprNameJoiner;
    /* 0x1CC */ SpriteInstance sprTakenMarker;
    /* 0x1F4 */ BgLayerState bgBackdrop;
    /* 0x234 */ BgLayerState bgNameText;
    /* 0x274 */ BgLayerState bgNameAffine;
} CharSelectLinkMenu; /* 0x2B4 */

typedef struct {
    /* 0x00 */ ScreenFadeState screenFader;
    /* 0x12 */ s16 waitFrames;
    /* 0x0E */ s8 peerCharacters[4];
    /* 0x12 */ u8 displayIndex;
    /* 0x13 */ s8 cursorIndex;
    /* 0x14 */ s8 peerStatus;
    /* 0x15 */ u8 reserved15;
    /* 0x16 */ u8 readyFlag;
    /* 0x17 */ u8 linkPhase;
    /* 0x18 */ u8 language;
    /* 0x19 */ u8 entryMode;
    /* 0x1C */ BgLayerState bgBackdrop;
    /* 0x5C */ BgLayerState bgStatus;
    /* 0x9C */ SpriteInstance sprStatus;
    /* 0xC4 */ SpriteInstance sprPressStart;
} CharSelectLinkData; /* 0xEC */

// NOTE(Jace):
// For this enum, make sure to only append new entries
typedef enum {
    /* 0x00 */ CHARSEL_TILEMAP_BACKDROP = 0,
    /* 0x01 */ CHARSEL_TILEMAP_SPARE_1,
    /* 0x02 */ CHARSEL_TILEMAP_SPARE_2,
    /* 0x03 */ CHARSEL_TILEMAP_SPARE_3,
    /* 0x04 */ CHARSEL_TILEMAP_SPARE_4,
    // Tilemaps used for spinning character names
    /* 0x05 */ CHARSEL_TILEMAP_SPIN_NAMES,

    //
    // DO NOT PUT ANY ENTRIES HERE! (reserved space for character-names, if someone wants to add them)
    //

    // Tilemaps used for static, already-selected character names
    /* 0x0A */ CHARSEL_TILEMAP_STATIC_NAMES = (CHARSEL_TILEMAP_SPIN_NAMES + PLAYABLE_COUNT),

    //
    // DO NOT PUT ANY ENTRIES HERE! (reserved space for character-names, if someone wants to add them)
    //

    /* 0x0F */ CHARSEL_TILEMAP_SPIN_OK = (CHARSEL_TILEMAP_STATIC_NAMES + PLAYABLE_COUNT), // 'OK' string
    /* 0x10 */ CHARSEL_TILEMAP_SPIN_LOCKED, // '???' string, for not-unlocked characters

    CHARSEL_TILEMAP_LINK_EXTRA, // TODO: Not unused. Used in MP Char Select!
    // Add new non-character entries HERE, or use UNUSED_x entries!

    CHARSEL_TILEMAP_COUNT
} CharSelectTilemapSlot;

// TODO: enum for CharSelect_Create() 'createIndex' param

void CharSelect_Create(CharSelectEntryKind createIndex);
void CharSelectMp_Create(CharSelectLinkData *linkData);

/* Used in Single- and Multiplayer menu */
extern const u16 kCharSelectTilemapIds[CHARSEL_TILEMAP_COUNT];
extern const TileLoadEntryAnimFirst kCharSelectHeaderTiles[1];
extern const TileLoadEntryAnimFirst kCharSelectBlurbTiles[47];
extern const TileLoadEntryAnimFirst kCharSelectNameLabelTiles[];
extern const TileLoadEntryAnimFirst kCharSelectNameTagBackdropTileInfo[1];
extern const TileLoadEntryAnimFirst kCharSelectCombinedBackdropTileInfo[1];
extern const TileLoadEntryAnimFirst kCharSelectArrowTileInfo[1];
extern const TileLoadEntryAnimFirst kCharSelectCrossTileInfo[1];
extern const PlayableId kCharSelectSlotCharacters[PLAYABLE_COUNT];
#endif // INC_GAME_SA3_CHARACTER_SELECT_H