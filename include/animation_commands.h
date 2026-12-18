#ifndef INC_ANIMATION_COMMANDS_H
#define INC_ANIMATION_COMMANDS_H

#include "global.h"
#include "sprite.h"

#define ANIM_OP_WORD_COUNT(_structType) ((sizeof(_structType)) / sizeof(s32))

typedef AnimStepResult (*AnimOpHandler)(void *cursor, SpriteInstance *sprite);

typedef struct {
    /* 0x00 */ s32 opcode; // -1

    // Note(Jace): This needs to be signed, since a
    //             negative value infers that it's using 8bit-colors
    /* 0x04 */ s32 tileIndex;

    /* 0x08 */ u32 tileCount;
} AnimOpLoadTiles;

typedef struct {
    /* 0x00 */ s32 opcode; // -2

    /* 0x04 */ s32 paletteIndex;
    /* 0x06 */ u16 numColors;
    /* 0x08 */ u16 destColorOffset; // SA3: just a byte?
} AnimOpLoadPalette;

typedef struct {
    /* 0x00 */ s32 opcode; // -3

    /* 0x04 */ s32 offset;
} AnimOpRewind;

typedef struct {
    /* 0x00 */ s32 opcode; // -4
} AnimOpTerminate;

typedef struct {
    /* 0x00 */ s32 opcode; // -5

    /* 0x04 */ u16 songNumber;
} AnimOpPlaySound;

// TODO: param types unknown
typedef struct {
    /* 0x00 */ s32 opcode; // -6

    /* 0x04 */ HitboxSlot hitbox;
} AnimOpAddHitbox;

typedef struct {
    /* 0x00 */ s32 opcode; // -7

    /* 0x04 */ u16 x;
    /* 0x06 */ u16 y;
} AnimOpShiftSprite;

typedef struct {
    /* 0x00 */ s32 opcode; // -8

    /* 0x04 */ s32 ignoredOperandA;
    /* 0x08 */ s32 ignoredOperandB;
} AnimOpNoopTwoOperands;

typedef struct {
    /* 0x00 */ s32 opcode; // -9

    /* 0x04 */ AnimIndex animId;
    /* 0x06 */ u16 variant;
} AnimOpSwitchAnim;

typedef struct {
    /* 0x00 */ s32 opcode; // -10

    /* 0x04 */ s32 ignoredOperandA;
    /* 0x08 */ s32 ignoredOperandB;
    /* 0x0C */ s32 ignoredOperandC;
} AnimOpNoopThreeOperands;

typedef struct {
    /* 0x00 */ s32 opcode; // -11

    /* 0x04 */ s32 priority;
} AnimOpSetLayerPriority;

typedef struct {
    /* 0x00 */ s32 opcode; // -12

    /* 0x04 */ s32 drawRank;
} AnimOpSetDrawOrder;

typedef struct {
    // number of frames this will be displayed
    s32 holdFrames;

    // frameId of this animation that should be displayed
    s32 index;
} AnimOpHoldFrame;

typedef union {
    s32 id;

    AnimOpLoadTiles tiles;
    AnimOpLoadPalette loadPalette;
    AnimOpRewind rewind;
    AnimOpTerminate terminate;
    AnimOpPlaySound playSound;
    AnimOpAddHitbox addHitbox;
    AnimOpShiftSprite shiftSprite;
    AnimOpNoopTwoOperands noopTwo;
    AnimOpSwitchAnim switchAnim;
    AnimOpNoopThreeOperands noopThree;
    AnimOpSetLayerPriority setPriority;
    AnimOpSetDrawOrder setDrawOrder;

    AnimOpHoldFrame holdFrame;
} AnimOpRecord;

u32 NumFmt_DecimalToBcd(u16 num);

#endif // INC_ANIMATION_COMMANDS_H
