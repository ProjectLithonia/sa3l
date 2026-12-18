#include <string.h> // memcpy
#include "global.h"
#include "core.h"
#include "flags.h"
#include "sprite.h"
#include "trig.h"
#include "palette_filter.h"
#include "lib/m4a/m4a.h"
#include "data/sprite_data.h"
#include "animation_commands.h"
#include "constants/anim_commands.h"
#include "constants/move_states.h"

extern const AnimOpHandler kSpriteAnimCmdHandlers[];

#define ANIM_SCRIPT_CMD_AT(script, cursor) ((void *)(script) + (cursor * sizeof(s32)))

static AnimStepResult SpriteAnim_QueueTiles(void *cursor, SpriteInstance *s);
static AnimStepResult SpriteAnim_UploadPalette(void *cursor, SpriteInstance *s);
static AnimStepResult SpriteAnim_Rewind(void *cursor, SpriteInstance *s);
static AnimStepResult SpriteAnim_Finish(void *cursor, SpriteInstance *s);
static AnimStepResult SpriteAnim_TriggerSound(void *cursor, SpriteInstance *s);
static AnimStepResult SpriteAnim_StoreHitbox(void *cursor, SpriteInstance *s);
static AnimStepResult SpriteAnim_ShiftPosition(void *cursor, SpriteInstance *s);
static AnimStepResult SpriteAnim_SkipTwoWords(void *cursor, SpriteInstance *s);
static AnimStepResult SpriteAnim_SwitchAnim(void *cursor, SpriteInstance *s);
static AnimStepResult SpriteAnim_SkipThreeWords(void *cursor, SpriteInstance *s);
static AnimStepResult SpriteAnim_AssignPriority(void *cursor, SpriteInstance *s);
static AnimStepResult SpriteAnim_AssignOamOrder(void *cursor, SpriteInstance *s);

static const u8 kOctantToEighthTurn[8] = {
    /* 0x00 */ I(Q(0.5 * 2)),
    /* 0x01 */ I(Q(0.0 * 2)),
    /* 0x02 */ I(Q(1.0 * 2)),
    /* 0x03 */ I(Q(1.5 * 2)),
    /* 0x04 */ I(Q(3.0 * 2)),
    /* 0x05 */ I(Q(3.5 * 2)),
    /* 0x06 */ I(Q(2.5 * 2)),
    /* 0x07 */ I(Q(2.0 * 2)),
};

// TODO: Make static
const AnimOpHandler kSpriteAnimCmdHandlers[] = {
    // SA3: 0x082B52BC
    SpriteAnim_QueueTiles,        SpriteAnim_UploadPalette, SpriteAnim_Rewind,        SpriteAnim_Finish, SpriteAnim_TriggerSound,   SpriteAnim_StoreHitbox,
    SpriteAnim_ShiftPosition, SpriteAnim_SkipTwoWords,          SpriteAnim_SwitchAnim, SpriteAnim_SkipThreeWords,  SpriteAnim_AssignPriority, SpriteAnim_AssignOamOrder,
};

const u8 kSpriteOamShapeDims[12][2] = {
    // Square
    { 8, 8 },
    { 16, 16 },
    { 32, 32 },
    { 64, 64 },

    // Horizontal
    { 16, 8 },
    { 32, 8 },
    { 32, 16 },
    { 64, 32 },

    // Vertical
    { 8, 16 },
    { 8, 32 },
    { 16, 32 },
    { 32, 64 },
};

// This function gets called as long as an enemy is on-screen.
// Potentially something to do with collision/distance?
//
// Vector-to-rotation(0-1023) ?
s32 Sprite_CalcVectorAngle(s16 x, s16 y)
{
    s16 fraction;
    s32 result;
    u8 octant = 0;
    u8 eighthTurns[8];
    memcpy(eighthTurns, kOctantToEighthTurn, sizeof(eighthTurns));

    if ((x | y) == 0) {
        result = -1;
    } else {
        if (x <= 0) {
            x = -x;
            octant = 4;
        }
        if (y <= 0) {
            y = -y;
            octant += 2;
        }
        if (x >= y) {
            // fraction = y*0.5 / x
            y *= Q(0.5);

            if (x == 0) {
                fraction = y;
            } else {
                fraction = y / x;
            }
        } else {
            octant += 1;

            x *= Q(0.5);

            if (y == 0) {
                fraction = x;
            } else {
                fraction = x / y;
            }
        }

        if (eighthTurns[octant] & 0x01) {
            fraction = Q(0.5) - fraction;
        }

        {
            s32 val = eighthTurns[octant] * Q(0.5);
            fraction += val;
            result = ((u32)(fraction << 22) >> 22);
        }
    }

    return result;
}

void NumFmt_WriteHexChars(u8 digits[5], u16 number)
{
    u8 i;

    for (i = 0; i < 4; number <<= 4, i++) {
        u16 value = ((number & 0xF000) >> 12);
        if (value > 9) {
            digits[i] = value + 87;
        } else {
            digits[i] = value + '0';
        }
    }

    digits[i] = 0;
}

// This function takes a 16bit decimal number
// and returns a 32bit number which, viewed as hex,
// will contain the input number's digits in the lower 5 nibbles.
// NumFmt_DecimalToBcd(12345) -> 0x00012345
u32 NumFmt_DecimalToBcd(u16 num)
{
    u8 i;
    u16 result;
    u8 lowDigit;
    u16 remainder = num;

    result = 0;
    for (i = 0; i < 4; i++) {
        s32 divisor = Div(remainder, 10);
        lowDigit = remainder - (divisor * 10);
        remainder = divisor;

        result |= lowDigit << (i * 4);
    }

    return result;
}

AnimStepResult SpriteAnim_Step(SpriteInstance *s)
{
    SPRITE_RESTART_IF_ANIM_CHANGED(s);

    if (s->frameFlags & FRAME_BIT_MASK_ANIM_OVER)
        return ANIM_STEP_FINISHED;

    if (s->qFrameTimer > 0)
        s->qFrameTimer -= s->playbackRate * 16;
    else {
        /* Call all commands for the new frame */
        AnimStepResult ret;
        const AnimOpRecord *cmd;
        const AnimOpRecord *script;
        const AnimOpRecord **variants;

        // Handle all the "regular" Animation commands with an ID < 0
        variants = gSpriteTableBase->animations[SPRITE_READ_ANIM_ID(s)];
        script = variants[s->variant];
        cmd = ANIM_SCRIPT_CMD_AT(script, s->scriptPos);
        while (cmd->id < 0) {
            // TODO: make this const void*
            ret = kSpriteAnimCmdHandlers[~cmd->id]((void *)cmd, s);
            if (ret != ANIM_STEP_CONTINUE) {
#if (!defined(NON_MATCHING) && ((GAME_TITLE_ACTIVE == GAME_TITLE_SA1) || (GAME_TITLE_ACTIVE == GAME_TITLE_SA2)))
                register const AnimOpRecord *newScript asm("r2");
#else
                const AnimOpRecord *newScript;
#endif
                if (ret != ANIM_STEP_SWITCHED) {
                    return ret;
                }

                // animation has changed
                variants = gSpriteTableBase->animations[SPRITE_READ_ANIM_ID(s)];
                newScript = variants[s->variant];

                // reset cursor
                s->scriptPos = 0;

                // load the new script
                script = newScript;
            }
            cmd = ANIM_SCRIPT_CMD_AT(script, s->scriptPos);
        }

        // Display the image 'index' for 'delay' frames
        s->qFrameTimer += Q_8_8(((AnimOpHoldFrame *)cmd)->holdFrames);
        s->qFrameTimer -= s->playbackRate * 0x10;
        {
#if ((GAME_TITLE_ACTIVE == GAME_TITLE_SA1) || (GAME_TITLE_ACTIVE == GAME_TITLE_SA2))
            s32 frame = ((AnimOpHoldFrame *)cmd)->index;

            if (frame != -1) {
                const SpriteAssetSet *sprTables = gSpriteTableBase;

                s->dimensions = &sprTables->dimensions[SPRITE_READ_ANIM_ID(s)][frame];
            } else {
                s->dimensions = (void *)-1;
            }
#else
            s->frameIdx = cmd->holdFrame.index;
            s->frameFlags |= FRAME_BIT_MASK_FRAME_TILES_PENDING;
#endif
        }

        s->scriptPos += 2;
    }
    return ANIM_STEP_CONTINUE;
}

#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
AnimStepResult Sprite_SeekAnimation(SpriteInstance *s, u16 elapsedFrames)
{
    s32 framesLeft = elapsedFrames;
    s32 delay = 0;
    s32 loopDuration = 0;

    s->lastVariantId = s->variant;
    s->lastAnimId = s->animId;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    FRAME_BIT_LOWER(s, ANIM_OVER);

    {
        const AnimOpRecord **variants = gSpriteTableBase->animations[s->animId];
        const AnimOpRecord *script;
        const AnimOpRecord *cursor;
        script = variants[s->variant];

        {
            s32 ret;

            while (framesLeft >= 0) {
                const AnimOpRecord *cmd = ANIM_SCRIPT_CMD_AT(script, s->scriptPos);

                while (cmd->id < 0) {
                    const AnimOpHandler *animCmds = &kSpriteAnimCmdHandlers[0];

                    if (cmd->id == ANIMATION_CMD_JUMP_BACK) {
                        loopDuration = delay;
                    }

                    ret = animCmds[~cmd->id]((void *)cmd, s);
                    if (ret != ANIM_STEP_CONTINUE) {
                        const AnimOpRecord *newScript;

                        if (ret != ANIM_STEP_SWITCHED) {
                            return ret;
                        }

                        // animation has changed
                        variants = gSpriteTableBase->animations[s->animId];
                        newScript = variants[s->variant];

                        // reset cursor
                        s->scriptPos = 0;

                        // load the new script
                        script = newScript;
                    }
                    cmd = ANIM_SCRIPT_CMD_AT(script, s->scriptPos);
                }

                s->qFrameTimer = Q_8_8(((AnimOpHoldFrame *)cmd)->holdFrames);
                framesLeft -= (((AnimOpHoldFrame *)cmd)->holdFrames);
                s->qFrameTimer = -Q(framesLeft);

                if ((loopDuration != 0) && (framesLeft > 0)) {
                    framesLeft = Mod(framesLeft, loopDuration);
                } else {
                    delay += cmd->holdFrame.holdFrames;
                }

                s->frameIdx = cmd->holdFrame.index;
                s->frameFlags |= FRAME_BIT_MASK_FRAME_TILES_PENDING;
                s->scriptPos += 2;
            }
        }
    }

    return ANIM_STEP_CONTINUE;
}
#endif // (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)

// (-1)
static AnimStepResult SpriteAnim_QueueTiles(void *cursor, SpriteInstance *s)
{
    AnimOpLoadTiles *cmd = (AnimOpLoadTiles *)cursor;
    void *src;
    u16 copySize;
    s->scriptPos += ANIM_OP_WORD_COUNT(AnimOpLoadTiles);

    if ((s->frameFlags & FRAME_BIT_MASK_SKIP_TILE_LOAD) == 0) {
        s32 tileIndex = cmd->tileIndex;

        if (tileIndex < 0) {
#ifdef APPLY_ORIGINAL_BUGFIXES
            // Compilers *should* optimize the multiplication with a '<< 6', clearing the
            // high-bit. But if they don't, it could underflow.
            tileIndex &= ~0x80000000;
#endif
            src = (void *)&gSpriteTableBase->tileData8[tileIndex * TILE_SIZE_8BPP];
            copySize = cmd->tileCount * TILE_SIZE_8BPP;
        } else {
            src = (void *)&gSpriteTableBase->tileData4[tileIndex * TILE_SIZE_4BPP];
            copySize = cmd->tileCount * TILE_SIZE_4BPP;
        }

        VRAM_COPY_ENQUEUE(src, s->tiles, copySize);
    }

    return 1;
}

// Reordered in SA3
#if (ENGINE_REV_ACTIVE >= ENGINE_REV_3)
// (-2)
static AnimStepResult SpriteAnim_UploadPalette(void *cursor, SpriteInstance *s)
{
    AnimOpLoadPalette *cmd = (AnimOpLoadPalette *)cursor;
    s->scriptPos += ANIM_OP_WORD_COUNT(*cmd);

    if (!(s->frameFlags & FRAME_BIT_MASK_SKIP_PALETTE_LOAD)) {
        s32 paletteIndex = cmd->paletteIndex;

        if (gCoreFlags & FLAGS_PALETTE_FILTER_OBJ) {
            PaletteFilter_UploadObjThroughMap(&gSpriteTableBase->palettes[paletteIndex * PAL_BANK_COLORS],
                                 s->paletteSlot * PAL_BANK_COLORS + cmd->destColorOffset, cmd->numColors);
        } else {
            DmaCopy16(3, &gSpriteTableBase->palettes[paletteIndex * PAL_BANK_COLORS],
                      &gObjPaletteShadow[s->paletteSlot * PAL_BANK_COLORS + cmd->destColorOffset], cmd->numColors * 2);

            gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
        }
    }

    return ANIM_STEP_CONTINUE;
}
#endif

// (-6)
// TODO: Remove volatile pointer
static AnimStepResult SpriteAnim_StoreHitbox(void *cursor, SpriteInstance *s)
{
    AnimOpAddHitbox *cmd = (AnimOpAddHitbox *)cursor;
    s32 hitboxId = cmd->hitbox.index % 16u;
    s->scriptPos += ANIM_OP_WORD_COUNT(AnimOpAddHitbox);

    DmaCopy32(3, &cmd->hitbox, &s->hitboxSlots[hitboxId].index, sizeof(HitboxSlot));
#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
    if (((u8)cmd->hitbox.bounds.xMin == (u8)cmd->hitbox.bounds.xMax) && (*(volatile u8 *)&cmd->hitbox.bounds.yMin == (u8)cmd->hitbox.bounds.yMax))
#else
    if ((cmd->hitbox.b.left == 0) && (cmd->hitbox.b.top == 0) && (cmd->hitbox.b.right == 0) && (cmd->hitbox.b.bottom == 0))
#endif
    {
        s->hitboxSlots[hitboxId].index = -1;
    } else {
        if (s->frameFlags & FRAME_BIT_MASK_Y_FLIP) {
            SWAP_NEGATE_BYTES(s->hitboxSlots[hitboxId].bounds.yMin, s->hitboxSlots[hitboxId].bounds.yMax);
        }

        if (s->frameFlags & FRAME_BIT_MASK_X_FLIP) {
            SWAP_NEGATE_BYTES(s->hitboxSlots[hitboxId].bounds.xMin, s->hitboxSlots[hitboxId].bounds.xMax);
        }
    }

    return 1;
}

#define RECIPROCAL_SCALE(qScale) (s16) FIXED_DIV_8(Q(1), (qScale))

void SpriteOam_StoreAffine(u16 angle, s16 qScaleX, s16 qScaleY, u16 affineIndex)
{
    u16 *affine = &gOamShadow[affineIndex * OAM_DATA_COUNT_AFFINE].all.affineParam;

    affine[0 * OAM_DATA_COUNT_AFFINE] = FIXED_MUL_8(FIXED_2_14_RESCALE_24_8(+COS(angle)), RECIPROCAL_SCALE(qScaleX));
    affine[1 * OAM_DATA_COUNT_AFFINE] = FIXED_MUL_8(FIXED_2_14_RESCALE_24_8(+SIN(angle)), RECIPROCAL_SCALE(qScaleX));
    affine[2 * OAM_DATA_COUNT_AFFINE] = FIXED_MUL_8(FIXED_2_14_RESCALE_24_8(-SIN(angle)), RECIPROCAL_SCALE(qScaleY));
    affine[3 * OAM_DATA_COUNT_AFFINE] = FIXED_MUL_8(FIXED_2_14_RESCALE_24_8(+COS(angle)), RECIPROCAL_SCALE(qScaleY));
}

// Using strictly the parameters of a SpriteAffineParams, compute the screen position for a SpriteInstance by applying this affine transformation:
// rotate the sprite around its reference point at transform->(x,y) by transform->rotation (clockwise when angle is positive), then apply
// scaling.
// Also write OAM affine parameters for this transformation.
// NOTE: this function can only work for a SpriteInstance the size of an hardware sprite with a single subframe, with its OamDataShort's x and y
// both at zero.
void SpriteXform_Apply(SpriteInstance *s, SpriteAffineParams *transform)
{
    u16 *affine;
    const SpriteFrameInfo *dimensions;
    s16 offsetX, offsetY;
    u32 width, height;
    s32 qOffsetX, qOffsetY;

    // These local variables below are volatile, which is necessary for matching, but useless semantically.

    // A matrix to compute the rotated-then-scaled offset from the sprite's center to the reference point on screen.
    // It is the inverse of the affine OAM matrix in pa,pb,pc,pd (or P⁻¹ from the coronac link below)
    vs16 rotScaleOffsetMat00;
    vs16 rotScaleOffsetMat01;
    vs16 rotScaleOffsetMat10;
    vs16 rotScaleOffsetMat11;
    vs16 qDirX;
    vs16 qDirY;
    vs16 qScaleX;
    vs16 qScaleY;
    vs32 posX;
    vs32 posY;
    vs16 rotScaleRefPointMat00;
    vs16 rotScaleRefPointMat01;
    vs16 rotScaleRefPointMat10;
    vs16 rotScaleRefPointMat11;
    vu16 affineIndex;

    if (s->frameIdx == -1) {
        return;
    }

    if ((s->frameIdx >> 28) == 0) {
        dimensions = &gSpriteTableBase->dimensions[s->animId][s->frameIdx];
    } else {
        dimensions = (const SpriteFrameInfo *)(((u8 *)gSpriteTableBase->dimensions[s->animId]) + s->frameIdx * 16);
    }

    affineIndex = s->frameFlags & FRAME_BIT_MASK_ROT_SCALE;
    affine = &gOamShadow[affineIndex * OAM_DATA_COUNT_AFFINE].all.affineParam;

    qDirX = COS_AS_Q8(TRIG_WRAP_ANGLE(transform->rotation));
    qDirY = SIN_AS_Q8(TRIG_WRAP_ANGLE(transform->rotation));

    qScaleX = transform->qScaleX;
    qScaleY = transform->qScaleY;

    affine[0 * OAM_DATA_COUNT_AFFINE] = FIXED_MUL_8(+qDirX, RECIPROCAL_SCALE(qScaleX)); // pa
    affine[1 * OAM_DATA_COUNT_AFFINE] = FIXED_MUL_8(+qDirY, RECIPROCAL_SCALE(qScaleX)); // pb
    affine[2 * OAM_DATA_COUNT_AFFINE] = FIXED_MUL_8(-qDirY, RECIPROCAL_SCALE(qScaleY)); // pc
    affine[3 * OAM_DATA_COUNT_AFFINE] = FIXED_MUL_8(+qDirX, RECIPROCAL_SCALE(qScaleY)); // pd

    if (transform->qScaleX < 0) {
        qScaleX = -transform->qScaleX;
    }
    if (transform->qScaleY < 0) {
        qScaleY = -transform->qScaleY;
    }

    rotScaleOffsetMat00 = FIXED_MUL_8(+qDirX, qScaleX);
    rotScaleOffsetMat01 = FIXED_MUL_8(-qDirY, qScaleX);
    rotScaleOffsetMat10 = FIXED_MUL_8(+qDirY, qScaleY);
    rotScaleOffsetMat11 = FIXED_MUL_8(+qDirX, qScaleY);

    rotScaleRefPointMat00 = Q(1);
    rotScaleRefPointMat01 = Q(0);
    rotScaleRefPointMat10 = Q(0);
    rotScaleRefPointMat11 = Q(1);

    posX = transform->x; // Implicitly: rotScaleRefPointMat00 * transform->x + rotScaleRefPointMat01 * transform->y + 0
    posY = transform->y;

    if (transform->qScaleX > 0) {
        offsetX = dimensions->offsetX;
        width = dimensions->width;
    } else {
        s32 w = dimensions->width;
        offsetX = w - dimensions->offsetX;
        width = w;
    }

    if (transform->qScaleY > 0) {
        offsetY = dimensions->offsetY;
        height = dimensions->height;
    } else {
        s32 h = dimensions->height;
        offsetY = h - dimensions->offsetY;
        height = h;
    }

    // Compute the offset from the sprite's top-left point to the reference point (or anchor), on screen.
    // Full rundown at [https://www.coranac.com/tonc/text/affobj.htm#sec-combo]: we apply most of formula (11.3) here
    // (the reference point q₀ is already written to posX/posY above, and -m*s, when m is equal to 1, is handled in SpriteDraw_Emit (when
    // the double size flag is enabled).
    qOffsetX = rotScaleOffsetMat00 * (offsetX - (width / 2)) + rotScaleOffsetMat01 * (offsetY - (height / 2)) + Q(width / 2);
    posX -= I(qOffsetX);

    qOffsetY = rotScaleOffsetMat10 * (offsetX - (width / 2)) + rotScaleOffsetMat11 * (offsetY - (height / 2)) + Q(height / 2);
    posY -= I(qOffsetY);

    s->x = posX;
    s->y = posY;
}

// A variant of SpriteXform_Apply that also makes use of global parameters (these cause the sprite to also be rotated around a point on
// screen, then scaled).
void SpriteXform_ApplyWithGlobals(SpriteInstance *s, SpriteAffineParams *transform)
{
    const SpriteFrameInfo *dimensions;
    u16 *affine;
    s32 qOffsetX, qOffsetY;
    u32 width, height;
    s16 offsetX, offsetY;

    vs16 rotScaleOffsetMat00;
    vs16 rotScaleOffsetMat01;
    vs16 rotScaleOffsetMat10;
    vs16 rotScaleOffsetMat11;
    vs16 qDirX;
    vs16 qDirY;
    vs16 qScaleX;
    vs16 qScaleY;
    vs32 posX;
    vs32 posY;
    vs16 rotScaleRefPointMat00;
    vs16 rotScaleRefPointMat01;
    vs16 rotScaleRefPointMat10;
    vs16 rotScaleRefPointMat11;
    vu16 affineIndex;

    if (s->frameIdx == -1) {
        return;
    }

    if ((s->frameIdx >> 28) == 0) {
        dimensions = &gSpriteTableBase->dimensions[s->animId][s->frameIdx];
    } else {
        dimensions = (const SpriteFrameInfo *)(((u8 *)gSpriteTableBase->dimensions[s->animId]) + s->frameIdx * 16);
    }

    affineIndex = s->frameFlags & FRAME_BIT_MASK_ROT_SCALE;
    affine = &gOamShadow[affineIndex * OAM_DATA_COUNT_AFFINE].all.affineParam;

    qDirX = COS_AS_Q8((transform->rotation + gSpriteAffineRotation) & TRIG_INDEX_MASK);
    qDirY = SIN_AS_Q8((transform->rotation + gSpriteAffineRotation) & TRIG_INDEX_MASK);

    qScaleX = FIXED_MUL_8(transform->qScaleX, gSpriteAffineScaleX);
    qScaleY = FIXED_MUL_8(transform->qScaleY, gSpriteAffineScaleY);

    affine[0 * OAM_DATA_COUNT_AFFINE] = FIXED_MUL_8(+qDirX, RECIPROCAL_SCALE(qScaleX));
    affine[1 * OAM_DATA_COUNT_AFFINE] = FIXED_MUL_8(+qDirY, RECIPROCAL_SCALE(qScaleX));
    affine[2 * OAM_DATA_COUNT_AFFINE] = FIXED_MUL_8(-qDirY, RECIPROCAL_SCALE(qScaleY));
    affine[3 * OAM_DATA_COUNT_AFFINE] = FIXED_MUL_8(+qDirX, RECIPROCAL_SCALE(qScaleY));

    if (transform->qScaleX < 0) {
        qScaleX = FIXED_MUL_8(-transform->qScaleX, gSpriteAffineScaleX);
    }

    if (transform->qScaleY < 0) {
        qScaleY = FIXED_MUL_8(-transform->qScaleY, gSpriteAffineScaleY);
    }

    rotScaleOffsetMat00 = FIXED_MUL_8(+qDirX, qScaleX);
    rotScaleOffsetMat01 = FIXED_MUL_8(-qDirY, qScaleX);
    rotScaleOffsetMat10 = FIXED_MUL_8(+qDirY, qScaleY);
    rotScaleOffsetMat11 = FIXED_MUL_8(+qDirX, qScaleY);

    rotScaleRefPointMat00 = FIXED_MUL_8(FIXED_2_14_RESCALE_24_8(+COS(gSpriteAffineRotation)), gSpriteAffineScaleX);
    rotScaleRefPointMat01 = FIXED_MUL_8(FIXED_2_14_RESCALE_24_8(-SIN(gSpriteAffineRotation)), gSpriteAffineScaleX);
    rotScaleRefPointMat10 = FIXED_MUL_8(FIXED_2_14_RESCALE_24_8(+SIN(gSpriteAffineRotation)), gSpriteAffineScaleY);
    rotScaleRefPointMat11 = FIXED_MUL_8(FIXED_2_14_RESCALE_24_8(+COS(gSpriteAffineRotation)), gSpriteAffineScaleY);

    posX = I(rotScaleRefPointMat00 * transform->x + rotScaleRefPointMat01 * transform->y + Q(gSpriteAffineOriginX));
    posY = I(rotScaleRefPointMat10 * transform->x + rotScaleRefPointMat11 * transform->y + Q(gSpriteAffineOriginY));

    if (transform->qScaleX > 0) {
        offsetX = dimensions->offsetX;
        width = dimensions->width;
    } else {
        s32 w = dimensions->width;
        offsetX = w - dimensions->offsetX;
        width = w;
    }

    if (transform->qScaleY > 0) {
        offsetY = dimensions->offsetY;
        height = dimensions->height;
    } else {
        s32 h = dimensions->height;
        offsetY = h - dimensions->offsetY;
        height = h;
    }

    qOffsetX = rotScaleOffsetMat00 * (offsetX - (width / 2)) + rotScaleOffsetMat01 * (offsetY - (height / 2)) + Q(width / 2);
    posX -= I(qOffsetX);

    qOffsetY = rotScaleOffsetMat10 * (offsetX - (width / 2)) + rotScaleOffsetMat11 * (offsetY - (height / 2)) + Q(height / 2);
    posY -= I(qOffsetY);

    s->x = posX;
    s->y = posY;
}

#define Q_MUL_S16(q1, q2) (s16) FIXED_MUL_8((q1), (q2))

// A variant of SpriteXform_ApplyWithGlobals that applies extra scaling when transforming the reference point
void Sprite_TransformWithAnchorScale(SpriteInstance *s, SpriteAffineParams *transform)
{
    const SpriteFrameInfo *dimensions;
    u16 *affine;
    s32 qOffsetX, qOffsetY;
    u32 width, height;
    s16 offsetX, offsetY;

    vs16 rotScaleOffsetMat00;
    vs16 rotScaleOffsetMat01;
    vs16 rotScaleOffsetMat10;
    vs16 rotScaleOffsetMat11;
    vs16 qDirX;
    vs16 qDirY;
    vs16 qScaleX;
    vs16 qScaleY;
    vs32 posX;
    vs32 posY;
    vs16 rotScaleRefPointMat00;
    vs16 rotScaleRefPointMat01;
    vs16 rotScaleRefPointMat10;
    vs16 rotScaleRefPointMat11;
    vu16 affineIndex;

    if (s->frameIdx == -1) {
        return;
    }

    if ((s->frameIdx >> 28) == 0) {
        dimensions = &gSpriteTableBase->dimensions[s->animId][s->frameIdx];
    } else {
        dimensions = (const SpriteFrameInfo *)(((u8 *)gSpriteTableBase->dimensions[s->animId]) + s->frameIdx * 16);
    }

    affineIndex = s->frameFlags & FRAME_BIT_MASK_ROT_SCALE;
    affine = &gOamShadow[affineIndex * OAM_DATA_COUNT_AFFINE].all.affineParam;

    qDirX = COS_AS_Q8((transform->rotation + gSpriteAffineRotation) & TRIG_INDEX_MASK);
    qDirY = SIN_AS_Q8((transform->rotation + gSpriteAffineRotation) & TRIG_INDEX_MASK);

    qScaleX = FIXED_MUL_8(transform->qScaleX, gSpriteAffineScaleX);
    qScaleY = FIXED_MUL_8(transform->qScaleY, gSpriteAffineScaleY);

    affine[0 * OAM_DATA_COUNT_AFFINE] = FIXED_MUL_8(+qDirX, RECIPROCAL_SCALE(qScaleX));
    affine[1 * OAM_DATA_COUNT_AFFINE] = FIXED_MUL_8(+qDirY, RECIPROCAL_SCALE(qScaleX));
    affine[2 * OAM_DATA_COUNT_AFFINE] = FIXED_MUL_8(-qDirY, RECIPROCAL_SCALE(qScaleY));
    affine[3 * OAM_DATA_COUNT_AFFINE] = FIXED_MUL_8(+qDirX, RECIPROCAL_SCALE(qScaleY));

    if (transform->qScaleX < 0) {
        qScaleX = FIXED_MUL_8(-transform->qScaleX, gSpriteAffineScaleX);
    }

    if (transform->qScaleY < 0) {
        qScaleY = FIXED_MUL_8(-transform->qScaleY, gSpriteAffineScaleY);
    }

    rotScaleOffsetMat00 = FIXED_MUL_8(+qDirX, qScaleX);
    rotScaleOffsetMat01 = FIXED_MUL_8(-qDirY, qScaleX);
    rotScaleOffsetMat10 = FIXED_MUL_8(+qDirY, qScaleY);
    rotScaleOffsetMat11 = FIXED_MUL_8(+qDirX, qScaleY);

    rotScaleRefPointMat00 = FIXED_MUL_8(Q_MUL_S16(FIXED_2_14_RESCALE_24_8(+COS(gSpriteAffineRotation)), gSpriteAffineScaleX),
                                  Q_MUL_S16(qScaleX, gSpriteTransformPositionScale));
    rotScaleRefPointMat01 = FIXED_MUL_8(Q_MUL_S16(FIXED_2_14_RESCALE_24_8(-SIN(gSpriteAffineRotation)), gSpriteAffineScaleX),
                                  Q_MUL_S16(qScaleX, gSpriteTransformPositionScale));
    rotScaleRefPointMat10 = FIXED_MUL_8(Q_MUL_S16(FIXED_2_14_RESCALE_24_8(+SIN(gSpriteAffineRotation)), gSpriteAffineScaleY),
                                  Q_MUL_S16(qScaleY, gSpriteTransformPositionScale));
    rotScaleRefPointMat11 = FIXED_MUL_8(Q_MUL_S16(FIXED_2_14_RESCALE_24_8(+COS(gSpriteAffineRotation)), gSpriteAffineScaleY),
                                  Q_MUL_S16(qScaleY, gSpriteTransformPositionScale));

    posX = I(rotScaleRefPointMat00 * transform->x + rotScaleRefPointMat01 * transform->y + Q(gSpriteAffineOriginX));
    posY = I(rotScaleRefPointMat10 * transform->x + rotScaleRefPointMat11 * transform->y + Q(gSpriteAffineOriginY));

    if (transform->qScaleX > 0) {
        offsetX = dimensions->offsetX;
        width = dimensions->width;
    } else {
        s32 w = dimensions->width;
        offsetX = w - dimensions->offsetX;
        width = w;
    }

    if (transform->qScaleY > 0) {
        offsetY = dimensions->offsetY;
        height = dimensions->height;
    } else {
        s32 h = dimensions->height;
        offsetY = h - dimensions->offsetY;
        height = h;
    }

    qOffsetX = rotScaleOffsetMat00 * (offsetX - (width / 2)) + rotScaleOffsetMat01 * (offsetY - (height / 2)) + Q(width / 2);
    posX -= I(qOffsetX);

    qOffsetY = rotScaleOffsetMat10 * (offsetX - (width / 2)) + rotScaleOffsetMat11 * (offsetY - (height / 2)) + Q(height / 2);
    posY -= I(qOffsetY);

    s->x = posX;
    s->y = posY;
}

void SpriteDraw_Emit(SpriteInstance *s)
{
    OamData *oam;
    s32 x;
    s32 y;
    s32 sprWidth, sprHeight;
    char shapeBits;
    u8 i;
    u32 sprX, sprY;
    u16 *oamData;
    u16 attr0Bits;
    s32 attr1Bits;
    u32 attr2Bits;
    s32 yFlip;
    s32 xFlip;
    u32 tileEntryCount;
    const SpriteFrameInfoRef *dimensions;
    u8 shapeAndSize;
    const s32 *tileIndexCursor;
    u16 tileSize;
    int dmaCntLow;
    u16 totalSize;
    u8 tileEntry;
    void *nextSrc;
    u8 *tilesBase;
    u8 *runSrc;
    u8 *vramDest;
    u32 oldAttr0;

    attr0Bits = 0;
    attr1Bits = 0;
    attr2Bits = 0;
    yFlip = 0;
    xFlip = 0;
    if (s->frameIdx == -1) {
        return;
    }

    // NOTE: Also in rings_manager.c!!!
    if ((s->frameIdx >> 28) == 0) {
        // Default behavior from SA1 / SA2
        dimensions = (const SpriteFrameInfoRef *)&((const SpriteFrameInfo *)gSpriteTableBase->dimensions[s->animId])[s->frameIdx];
    } else {
#ifndef NON_MATCHING
        // TODO: WTF!?!?
        dimensions = &((const SpriteFrameInfoRef *)gSpriteTableBase->dimensions[s->animId])[s->frameIdx];
#else
        // NOTE(Jace): Using the regular / SA1|SA2 code is the only way to make this not crash. Idk what is going on...
        dimensions = (const SpriteFrameInfoRef *)&((const SpriteFrameInfo *)gSpriteTableBase->dimensions[s->animId])[s->frameIdx];
#endif
    }

    s->subFrameCount = (u8)dimensions->base.numSubframes;
    x = s->x;
    y = s->y;
    if (s->frameFlags & FRAME_BIT_MASK_GLOBAL_OFFSET) {
        x -= gSpriteViewShift.x;
        y -= gSpriteViewShift.y;
    }
    sprWidth = dimensions->base.width;
    sprHeight = dimensions->base.height;
    if (s->frameFlags & FRAME_BIT_MASK_MOSAIC) {
        attr0Bits |= 0x1000;
    }
    if (s->frameFlags & FRAME_BIT_MASK_ROT_SCALE_ENABLE) {
        attr0Bits |= 0x100;
        attr1Bits |= (s->frameFlags & FRAME_BIT_MASK_ROT_SCALE) << 9;
        if (s->frameFlags & FRAME_BIT_MASK_ROT_SCALE_DOUBLE_SIZE) {
            u16 w16 = sprWidth;
            u16 h16;
            x -= w16 / 2;
            h16 = sprHeight;
            y -= h16 / 2;
            sprWidth *= 2;
            sprHeight *= 2;
            attr0Bits |= 0x200;
        }
    } else {
        if (s->frameFlags & FRAME_BIT_MASK_Y_FLIP) {
            s32 offsetY = dimensions->base.offsetY;
            y -= sprHeight - offsetY;
        } else {
            s32 offsetY = dimensions->base.offsetY;
            y -= offsetY;
        }
        if (s->frameFlags & FRAME_BIT_MASK_X_FLIP) {
            s32 offsetX = dimensions->base.offsetX;
            x -= sprWidth - offsetX;
        } else {
            s32 offsetX = dimensions->base.offsetX;
            x -= offsetX;
        }

        if (((s->frameFlags >> FRAME_BIT_POS_Y_FLIP) & 1) != (dimensions->base.oamIndex >> 15)) {
            yFlip = 1;
        }
        {
            u32 checkA = (s->frameFlags >> FRAME_BIT_POS_X_FLIP);
            u32 check = (dimensions->base.oamIndex >> 14);
            check = checkA ^ check;
            if (check & 1) {
                xFlip = 1;
            }
        }
    }

    if ((sprWidth == 0) || (((x + sprWidth) >= 0) && (x <= DISPLAY_WIDTH) && ((sprHeight + y) >= 0) && (y <= DISPLAY_HEIGHT))) {
        u32 palId = (attr2Bits + (s->paletteSlot << 12)) << 0x10;
        attr0Bits |= (FRAME_BIT_MASK_OBJ_MODE & s->frameFlags) << 3;
        attr2Bits = (((FRAME_BIT_MASK_PRIORITY & s->frameFlags) << 0xE) | palId) >> 0x10;
        oamData = (u16 *)gSpriteTableBase->oamData[s->animId];
        s->oamFirstSlot = gOamNodeNext;
        for (i = 0; i < dimensions->base.numSubframes; i++) {
            oam = SpriteOam_Claim(SPRITE_READ_OAM_ORDER(s));
            if (iwram_end == oam) {
                return;
            }

#ifndef NON_MATCHING
            {
                vu32 *dmaRegs = (vu32 *)&REG_DMA3SAD;
                dmaRegs[0] = (vu32)(oamData + (((dimensions->base.oamIndex & 0x3FFF) + i) * 3));
                dmaRegs[1] = (vu32)oam;
                dmaCntLow = 0x0000;
                dmaRegs[2] = (vu32)((u32)((((((0x8000 | dmaCntLow)))) << 16) | ((sizeof(OamDataShort)) / (16 / 8))));
                dmaRegs[2];
            }

            sprX = oam->all.attr1 & 0x1FF;
            sprY = oam->all.attr0 & 0xFF;
            oam->all.attr1 &= 0xFE00;
            oam->all.attr0 &= 0xFE00;
            if ((yFlip | xFlip) != 0) {
                shapeBits = (oam->all.attr0 & 0xC000) >> 12;
                shapeAndSize = shapeBits;
                shapeAndSize |= ((oam->all.attr1 & 0xC000) >> 14);

                if (yFlip != 0) {
                    oam->all.attr1 = oam->all.attr1 ^ 0x2000;
                    sprY = (sprHeight - kSpriteOamShapeDims[shapeAndSize][1]) - sprY;
                }
                if (xFlip != 0) {
                    oam->all.attr1 ^= 0x1000;
                    sprX = (sprWidth - kSpriteOamShapeDims[shapeAndSize][0]) - sprX;
                }
            }
            oam->all.attr0 += ((y + sprY) & 0xFF);
            oam->all.attr1 += ((x + sprX) & 0x1FF);
            oam->all.attr0 |= attr0Bits;
            oam->all.attr1 |= attr1Bits;
            oam->all.attr2 |= attr2Bits;
            if (oam->all.attr0 & 0x2000) {
                oam->all.attr2 += (oam->all.attr2 & 0x3FF);
            }

            oam->all.attr2 += GET_TILE_NUM(s->tiles);
#else
            DmaCopy16(3, (oamData + (((dimensions->base.oamIndex & 0x3FFF) + i) * 3)), oam, sizeof(OamDataShort));

            sprX = oam->split.x;
            sprY = oam->split.y;

            if ((yFlip | xFlip) != 0) {
                shapeAndSize = (oam->split.shape << 2);
                shapeAndSize |= oam->split.size;

                if (yFlip != 0) {
                    oam->split.matrixNum ^= 0x10; // v-flip
                    sprY = (sprHeight - kSpriteOamShapeDims[shapeAndSize][1]) - sprY;
                }
                if (xFlip != 0) {
                    oam->split.matrixNum ^= 0x08; // h-flip
                    sprX = (sprWidth - kSpriteOamShapeDims[shapeAndSize][0]) - sprX;
                }
            }
            oam->split.x = (x + sprX);
            oam->split.y = (y + sprY);
            oam->all.attr0 |= attr0Bits;
            oam->all.attr1 |= attr1Bits;
            oam->all.attr2 |= attr2Bits;
            if (oam->split.bpp) {
                // 8bpp
                oam->all.attr2 += (oam->all.attr2 & 0x3FF);
            }

            oam->all.attr2 += GET_TILE_NUM(s->tiles);
#endif
        }

        if ((s->frameIdx >> 28) == 1) {
            if (FRAME_BIT_MASK_FRAME_TILES_PENDING & s->frameFlags) {
                u32 tileListStart;
                s->frameFlags = s->frameFlags & ~FRAME_BIT_MASK_FRAME_TILES_PENDING;
                tileListStart = dimensions->tileListRef & 0xFFFFFF;
                tileEntryCount = dimensions->tileListRef >> 24;
                tileIndexCursor = (const s32 *)&gSpriteTableBase->frameTileIndices[tileListStart];
                if (*tileIndexCursor >= 0) {
                    tileSize = TILE_SIZE_4BPP;
                    tilesBase = (u8 *)gSpriteTableBase->tileData4;
                } else {
                    tileSize = TILE_SIZE_8BPP;
                    tilesBase = (u8 *)gSpriteTableBase->tileData8;
                }
                totalSize = tileSize;
                runSrc = &tilesBase[*tileIndexCursor++ * tileSize];
                vramDest = s->tiles;
                for (tileEntry = 1; tileEntry < tileEntryCount; tileEntry++) {
                    nextSrc = &tilesBase[*tileIndexCursor++ * tileSize];
                    if (&runSrc[totalSize] == nextSrc) {
                        totalSize += tileSize;
                    } else {
                        VRAM_COPY_ENQUEUE(runSrc, vramDest, totalSize);
                        vramDest += totalSize;
                        totalSize = tileSize;
                        runSrc = nextSrc;
                    }
                }
                VRAM_COPY_ENQUEUE(runSrc, vramDest, totalSize);
            }
        }
    }
}

void Sprite_DisplayCulledSubframes(SpriteInstance *s)
{
    OamDataShort oamLocal;
    OamData *oamPtr;
    s32 x;
    s32 y;
    s32 sprWidth, sprHeight;
    u8 i;
    u16 *oamData;
    u16 attr0Bits;
    s32 attr1Bits;
    u32 attr2Bits;
    s32 yFlip;
    s32 xFlip;
    u32 tileEntryCount;
    const SpriteFrameInfoRef *dimensions;
    u8 shapeAndSize;
    char shapeBits;
    const s32 *tileIndexCursor;
    u16 tileSize;
    u16 totalSize;
    u8 tileEntry;
    void *nextSrc;
    u8 *tilesBase;
    u8 *runSrc;
    u8 *vramDest;

    attr0Bits = 0;
    attr1Bits = 0;
    attr2Bits = 0;
    yFlip = 0;
    xFlip = 0;
    if (s->frameIdx == -1) {
        return;
    }

    if ((s->frameIdx >> 28) == 0) {
        dimensions = (const SpriteFrameInfoRef *)&((const SpriteFrameInfo *)gSpriteTableBase->dimensions[s->animId])[s->frameIdx];
    } else {
        dimensions = &((const SpriteFrameInfoRef *)gSpriteTableBase->dimensions[s->animId])[s->frameIdx];
    }

    s->subFrameCount = (u8)dimensions->base.numSubframes;
    x = s->x;
    y = s->y;
    if (s->frameFlags & FRAME_BIT_MASK_GLOBAL_OFFSET) {
        x -= gSpriteViewShift.x;
        y -= gSpriteViewShift.y;
    }
    sprWidth = dimensions->base.width;
    sprHeight = dimensions->base.height;
    if (s->frameFlags & FRAME_BIT_MASK_ROT_SCALE_ENABLE) {
        attr0Bits |= 0x100;
        attr1Bits |= (s->frameFlags & FRAME_BIT_MASK_ROT_SCALE) << 9;
        if (s->frameFlags & FRAME_BIT_MASK_ROT_SCALE_DOUBLE_SIZE) {
            x -= (u32)sprWidth / 2;
            y -= (u32)sprHeight / 2;
            sprWidth *= 2;
            sprHeight *= 2;
            attr0Bits |= 0x200;
        }
    } else {
        if (s->frameFlags & FRAME_BIT_MASK_Y_FLIP) {
            s32 offsetY = dimensions->base.offsetY;
            y -= sprHeight - offsetY;
        } else {
            s32 offsetY = dimensions->base.offsetY;
            y -= offsetY;
        }
        if (s->frameFlags & FRAME_BIT_MASK_X_FLIP) {
            s32 offsetX = dimensions->base.offsetX;
            x -= sprWidth - offsetX;
        } else {
            s32 offsetX = dimensions->base.offsetX;
            x -= offsetX;
        }

        if (((s->frameFlags >> FRAME_BIT_POS_Y_FLIP) & 1) != (dimensions->base.oamIndex >> 15)) {
            yFlip = 1;
        }
        {
            u32 checkA = (s->frameFlags >> FRAME_BIT_POS_X_FLIP);
            u32 check = (dimensions->base.oamIndex >> 14);
            check = checkA ^ check;
            if (check & 1) {
                xFlip = 1;
            }
        }
    }

    if ((sprWidth == 0) || (((x + sprWidth) >= 0) && (x <= DISPLAY_WIDTH) && ((y + sprHeight) >= 0) && (y <= DISPLAY_HEIGHT))) {
        u32 palId = (attr2Bits + (s->paletteSlot << 12)) << 0x10;
        attr0Bits |= (FRAME_BIT_MASK_OBJ_MODE & s->frameFlags) << 3;
        attr2Bits = (((FRAME_BIT_MASK_PRIORITY & s->frameFlags) << 0xE) | palId) >> 0x10;
        oamData = (u16 *)gSpriteTableBase->oamData[s->animId];
        s->oamFirstSlot = gOamNodeNext;
        for (i = 0; i < dimensions->base.numSubframes; i++) {
            s32 sprX, sprY;
            u8 subWidth, subHeight;

            DmaCopy16(3, oamData + (((dimensions->base.oamIndex & 0x3FFF) + i) * 3), &oamLocal, sizeof(OamDataShort));
            oamPtr = (OamData *)&oamLocal;

            sprX = oamPtr->all.attr1 & 0x1FF;
            if (sprX > 0xFF) {
                sprX -= 0x200;
            }
            sprY = oamPtr->all.attr0 & 0xFF;
            if (sprY > 0x7F) {
                sprY -= 0x100;
            }
            oamPtr->all.attr1 &= 0xFE00;
            oamPtr->all.attr0 &= 0xFE00;

            shapeBits = (oamPtr->all.attr0 & 0xC000) >> 12;
            shapeAndSize = shapeBits;
            shapeAndSize |= ((oamPtr->all.attr1 & 0xC000) >> 14);
            subHeight = kSpriteOamShapeDims[shapeAndSize][1];
            subWidth = kSpriteOamShapeDims[shapeAndSize][0];

            if ((yFlip | xFlip) != 0) {
                if (yFlip != 0) {
                    oamPtr->all.attr1 = oamPtr->all.attr1 ^ 0x2000;
                    sprY = (sprHeight - subHeight) - sprY;
                }
                if (xFlip != 0) {
                    oamPtr->all.attr1 ^= 0x1000;
                    sprX = (sprWidth - subWidth) - sprX;
                }
            }
            if (((y + sprY + subHeight) >= 0) && ((y + sprY) <= DISPLAY_HEIGHT) && ((x + sprX + subWidth) >= 0) && ((x + sprX) <= DISPLAY_WIDTH)) {
                oamPtr->all.attr0 += ((y + sprY) & 0xFF);
                oamPtr->all.attr1 += ((x + sprX) & 0x1FF);
                oamPtr->all.attr0 |= attr0Bits;
                oamPtr->all.attr1 |= attr1Bits;
                oamPtr->all.attr2 |= attr2Bits;
                if (oamPtr->all.attr0 & 0x2000) {
                    oamPtr->all.attr2 += (oamPtr->all.attr2 & 0x3FF);
                }

                oamPtr->all.attr2 += GET_TILE_NUM(s->tiles);

                {
                    OamData *oam = SpriteOam_Claim(SPRITE_READ_OAM_ORDER(s));
                    if (iwram_end == oam) {
                        return;
                    }
                    DmaCopy16(3, &oamLocal, oam, sizeof(OamDataShort));
                }
            }
        }

        if ((s->frameIdx >> 28) == 1) {
            if (FRAME_BIT_MASK_FRAME_TILES_PENDING & s->frameFlags) {
                u32 tileListStart;
                s->frameFlags = s->frameFlags & ~FRAME_BIT_MASK_FRAME_TILES_PENDING;
                tileListStart = dimensions->tileListRef & 0xFFFFFF;
                tileEntryCount = dimensions->tileListRef >> 24;
                tileIndexCursor = (const s32 *)&gSpriteTableBase->frameTileIndices[tileListStart];
                if (*tileIndexCursor >= 0) {
                    tileSize = TILE_SIZE_4BPP;
                    tilesBase = (u8 *)gSpriteTableBase->tileData4;
                } else {
                    tileSize = TILE_SIZE_8BPP;
                    tilesBase = (u8 *)gSpriteTableBase->tileData8;
                }
                totalSize = tileSize;
                runSrc = &tilesBase[*tileIndexCursor++ * tileSize];
                vramDest = s->tiles;
                for (tileEntry = 1; tileEntry < tileEntryCount; tileEntry++) {
                    nextSrc = &tilesBase[*tileIndexCursor++ * tileSize];
                    if (&runSrc[totalSize] == nextSrc) {
                        totalSize += tileSize;
                    } else {
                        VRAM_COPY_ENQUEUE(runSrc, vramDest, totalSize);
                        vramDest += totalSize;
                        totalSize = tileSize;
                        runSrc = nextSrc;
                    }
                }
                VRAM_COPY_ENQUEUE(runSrc, vramDest, totalSize);
            }
        }
    }
}

void SpriteDraw_EmitAtOffsets(SpriteInstance *sprite, PointS16 *positions, u8 numPositions)
{
    vs32 x, y;
    s32 sprWidth, sprHeight;
    u8 subframe, i;
    u32 x1, y1, centerOffsetX, centerOffsetY;
    s32 frameFlags;

    if (sprite->frameIdx != -1) {
        const SpriteFrameInfo *sprDims;
        if ((sprite->frameIdx >> 28) == 0) {
            sprDims = &gSpriteTableBase->dimensions[sprite->animId][sprite->frameIdx];
        } else {
            sprDims = (const SpriteFrameInfo *)(((u8 *)gSpriteTableBase->dimensions[sprite->animId]) + sprite->frameIdx * 16);
        }

        sprite->subFrameCount = sprDims->numSubframes;
        x = sprite->x;
        y = sprite->y;

        if (sprite->frameFlags & FRAME_BIT_MASK_GLOBAL_OFFSET) {
            x -= gSpriteViewShift.x;
            y -= gSpriteViewShift.y;
        }

        sprWidth = sprDims->width;
        sprHeight = sprDims->height;
        if (sprite->frameFlags & FRAME_BIT_MASK_ROT_SCALE_ENABLE) {
            if (sprite->frameFlags & FRAME_BIT_MASK_ROT_SCALE_DOUBLE_SIZE) {
                x -= sprDims->width / 2;
                y -= sprDims->height / 2;
                sprWidth *= 2;
                sprHeight *= 2;
            }
        } else {
            frameFlags = sprite->frameFlags;
            if (frameFlags & FRAME_BIT_MASK_Y_FLIP) {
                y -= sprHeight - sprDims->offsetY;
            } else {
                y -= sprDims->offsetY;
            }

            if (sprite->frameFlags & FRAME_BIT_MASK_X_FLIP) {
                x -= sprWidth - sprDims->offsetX;
            } else {
                x -= sprDims->offsetX;
            }
        }

        centerOffsetX = x - sprite->x;
        centerOffsetY = y - sprite->y;
        if (x + sprWidth >= 0 && x <= DISPLAY_WIDTH && y + sprHeight >= 0 && y <= DISPLAY_HEIGHT) {
            for (subframe = 0; subframe < sprDims->numSubframes; ++subframe) {
                const u16 *oamData = gSpriteTableBase->oamData[sprite->animId];
                OamData *oam = SpriteOam_Claim(SPRITE_READ_OAM_ORDER(sprite));

                if (iwram_end == oam) {
                    return;
                }

                // copy excluding affine params
                DmaCopy16(3, &oamData[3 * ((sprDims->oamIndex & 0x3FFF) + subframe)], oam, sizeof(OamDataShort));

                x1 = oam->all.attr1 & 0x1FF;
                y1 = oam->all.attr0 & 0xFF;
                oam->all.attr1 &= 0xFE00;
                oam->all.attr0 &= 0xFE00;
                oam->all.attr2 += sprite->paletteSlot << 12;
                frameFlags = sprite->frameFlags;
                if (frameFlags & FRAME_BIT_MASK_ROT_SCALE_ENABLE) {
                    oam->all.attr0 |= 0x100;
                    if (sprite->frameFlags & FRAME_BIT_MASK_ROT_SCALE_DOUBLE_SIZE) {
                        oam->all.attr0 |= 0x200;
                    }
                    oam->all.attr1 |= (sprite->frameFlags & FRAME_BIT_MASK_ROT_SCALE) << 9;
                } else {
                    u32 shapeAndSize = ((oam->all.attr0 & 0xC000) >> 12);
                    u32 a, b;

                    shapeAndSize |= ((oam->all.attr1 & 0xC000) >> 14);

                    // y-flip
                    if (((sprite->frameFlags >> 11) & 1) != (sprDims->oamIndex >> 15)) {
                        oam->all.attr1 ^= 0x2000;
                        y1 = sprHeight - kSpriteOamShapeDims[shapeAndSize][1] - y1;
                    }

                    a = (sprite->frameFlags >> 10);
                    b = (sprDims->oamIndex >> 14);
                    // x-flip
                    if ((b ^ a) & 1) {
                        oam->all.attr1 ^= 0x1000;
                        x1 = sprWidth - kSpriteOamShapeDims[shapeAndSize][0] - x1;
                    }
                }

                oam->all.attr0 |= (sprite->frameFlags & FRAME_BIT_MASK_OBJ_MODE) * 8;
                oam->all.attr2 |= (sprite->frameFlags & FRAME_BIT_MASK_PRIORITY) >> 2;
                oam->all.attr0 += ((y + y1) & 0xFF);
                oam->all.attr1 += ((x + x1) & 0x1FF);

                if (oam->all.attr0 & (ST_OAM_8BPP << 13)) {
                    oam->all.attr2 += oam->all.attr2 & 0x3FF;
                }
                oam->all.attr2 += GET_TILE_NUM(sprite->tiles);

                for (i = 0; i < numPositions; ++i) {
                    OamData *oamCopy = SpriteOam_Claim(SPRITE_READ_OAM_ORDER(sprite));

                    if (iwram_end == oam)
                        return;
                    DmaCopy16(3, oam, oamCopy, sizeof(OamDataShort));
                    oamCopy->all.attr1 &= 0xFE00;
                    oamCopy->all.attr0 &= 0xFF00;
                    oamCopy->all.attr0 += (positions[i].y + centerOffsetY + y1) & 0xFF;
                    oamCopy->all.attr1 += (positions[i].x + centerOffsetX + x1) & 0x1FF;
                }
            }
        }
    }
}

// The parameter to this determines the order this sprite is expected to be drawn at.
//
// If you have created n SpriteInstance instances, and you want them to be drawn in a certain
// order, you'd set their OAM order value (inside SpriteInstance.oamFlags) accordingly.
// A higher value gets drawn first
// (Higher order value == Higher Priority -> Drawn first).
//  This only applies if these sprites all have the same priority value (0-3) in OAM.
//  For OAM priority values the same rule (Higher value == Higher Priority) applies.
//
// This behavior is used by the Pause Menu, whereby all existing OAM values get put to
// the end of the OAM buffer, while the pause menu itself gets put to the beginning.
OamData *SpriteOam_Claim(u8 order)
{
    OamData *result;

    if (order > 31) {
        order = 31;
    }

    if (gOamNodeNext > OAM_ENTRY_COUNT - 1) {
        result = (OamData *)iwram_end;
    } else {
        if (gOamOrderHeads[order] == 0xFF) {
            gOamNodePool[gOamNodeNext].split.fractional = 0xFF;
            gOamOrderHeads[order] = gOamNodeNext;
            gOamOrderTails[order] = gOamNodeNext;
        } else {
            gOamNodePool[gOamNodeNext].split.fractional = 0xFF;
            gOamNodePool[gOamOrderTails[order]].split.fractional = gOamNodeNext;
            gOamOrderTails[order] = gOamNodeNext;
        }

        gOamNodeNext++;
        result = &gOamNodePool[gOamNodeNext - 1];
    }

    return result;
}

void SpriteOam_FlushOrdered(void)
{
    OamData *dstOam = &gOamShadow[0];
    u8 i = 0;
    s32 orderOrOamIndex;

    for (orderOrOamIndex = 0; orderOrOamIndex < 32; orderOrOamIndex++) {
        s8 index = gOamOrderHeads[orderOrOamIndex];

        while (index != -1) {
            u8 newI;
            u8 *byteArray = gOamOrderScratch;
            DmaCopy16(3, &gOamNodePool[index], dstOam, sizeof(OamDataShort));
            dstOam++;

            byteArray += index;
            newI = i++;
            *byteArray = newI;
            index = gOamNodePool[index].split.fractional;
        };
    }

    if (gCoreFlags & FLAGS_PAUSE_LATCHED) {
        orderOrOamIndex = gOamNodeNext;
        dstOam = &gOamShadow[orderOrOamIndex];

        while (orderOrOamIndex < gOamPausedCount) {
            DmaFill16(3, 0x200, dstOam, sizeof(OamDataShort));
            dstOam++;
            orderOrOamIndex++;
        }
    } else if (gCoreFlags & SYS_FLAG_GAME_PAUSED) {
        /* Push all active OAM entries to te end of OAM temporarily while
         * the game is paused */
        s32 k, l;
        orderOrOamIndex = gOamNodeNext - 1;
        dstOam = &gOamShadow[orderOrOamIndex];

        for (k = l = 0; orderOrOamIndex >= 0;) {
            s32 size = sizeof(OamDataShort);
            DmaCopy16(3, dstOam - k, &gOamShadow[OAM_ENTRY_COUNT - 1 - l], size);
            k++, orderOrOamIndex--, l++;
        }

        // _08005A5E

        gOamPausedCount = OAM_ENTRY_COUNT - gOamNodeNext;

        for (orderOrOamIndex = 0; orderOrOamIndex < gOamPausedCount; orderOrOamIndex++) {
            DmaFill16(3, 0x200, &gOamShadow[orderOrOamIndex], sizeof(OamDataShort));
#ifndef NON_MATCHING
            // unlike when using --, using ++ changes the condition to something entirely
            // different unless we tell the compiler that we want to use r3's values
            // (without actually doing so)
            asm("" ::"r"(orderOrOamIndex));
#endif
        }

    } else {
        gOamPausedCount = 0;
    }

    gOamNodeNext = 0;
    if (gCoreFlags & FLAGS_NO_DMA_NO_SOUND) {
        CpuFill32(-1, gOamOrderHeads, sizeof(gOamOrderHeads));
        CpuFill32(-1, gOamOrderTails, sizeof(gOamOrderTails));
    } else {
        DmaFill32(3, -1, gOamOrderHeads, sizeof(gOamOrderHeads));
        DmaFill32(3, -1, gOamOrderTails, sizeof(gOamOrderTails));
    }
}

// Reordered in SA3
#if (ENGINE_REV_ACTIVE <= ENGINE_REV_2)
// (-2)
static AnimStepResult SpriteAnim_UploadPalette(void *cursor, SpriteInstance *s)
{
    AnimOpLoadPalette *cmd = (AnimOpLoadPalette *)cursor;
    s->animCursor += ANIM_OP_WORD_COUNT(*cmd);

    if (!(s->frameFlags & FRAME_BIT_MASK_SKIP_PALETTE_LOAD)) {
        s32 paletteIndex = cmd->palId;

        DmaCopy32(3, &gSpriteTableBase->palettes[paletteIndex * 16], &gObjPaletteShadow[s->palId * 16 + cmd->insertOffset], cmd->numColors * 2);

        gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
    }

    return ANIM_STEP_CONTINUE;
}
#endif

// (-3)
static AnimStepResult SpriteAnim_Rewind(void *cursor, SpriteInstance *s)
{
    AnimOpRewind *cmd = cursor;
    s->scriptPos -= cmd->offset;

    return ANIM_STEP_CONTINUE;
}

// (-4)
static AnimStepResult SpriteAnim_Finish(void *cursor, SpriteInstance *s)
{
    FRAME_BIT_RAISE(s, ANIM_OVER);

    return ANIM_STEP_FINISHED;
}

// (-5)
static AnimStepResult SpriteAnim_TriggerSound(void *cursor, SpriteInstance *s)
{
    AnimOpPlaySound *cmd = cursor;
    s->scriptPos += ANIM_OP_WORD_COUNT(*cmd);

    m4aSongNumStart(cmd->songNumber);

    return ANIM_STEP_CONTINUE;
}

// (-7)
static AnimStepResult SpriteAnim_ShiftPosition(void *cursor, SpriteInstance *s)
{
    AnimOpShiftSprite *cmd = cursor;
    s->scriptPos += ANIM_OP_WORD_COUNT(*cmd);

    s->x += cmd->x;
    s->y += cmd->y;

    return ANIM_STEP_CONTINUE;
}

// (-8)
static AnimStepResult SpriteAnim_SkipTwoWords(void *cursor, SpriteInstance *s)
{
    AnimOpNoopTwoOperands *cmd = cursor;
    s->scriptPos += ANIM_OP_WORD_COUNT(*cmd);

    return ANIM_STEP_CONTINUE;
}

// (-9)
static AnimStepResult SpriteAnim_SwitchAnim(void *cursor, SpriteInstance *s)
{
    AnimOpSwitchAnim *cmd = cursor;
    s->scriptPos += ANIM_OP_WORD_COUNT(*cmd);

    s->animId = cmd->animId;
    s->lastVariantId = -1;
    s->variant = cmd->variant;

    return ANIM_STEP_SWITCHED;
}

// (-10)
static AnimStepResult SpriteAnim_SkipThreeWords(void *cursor, SpriteInstance *s)
{
    AnimOpNoopThreeOperands *cmd = cursor;
    s->scriptPos += ANIM_OP_WORD_COUNT(*cmd);

#ifdef APPLY_ORIGINAL_BUGFIXES
    return ANIM_STEP_CONTINUE; // I think this should be the correct behavior?
#else
    return (s32)cursor;
#endif
}

// (-11)
// Sets the priority the sprite has in OAM (0 - 3)
static AnimStepResult SpriteAnim_AssignPriority(void *cursor, SpriteInstance *s)
{
    AnimOpSetLayerPriority *cmd = cursor;
    s->scriptPos += ANIM_OP_WORD_COUNT(*cmd);

    FRAME_BIT_LOWER(s, PRIORITY);
    FRAME_BIT_ASSIGN(s, PRIORITY, cmd->priority);

    return ANIM_STEP_CONTINUE;
}

// (-12)
// Sets the index 's' is expected to be put at in OAM
// compared to sprites with a lower/higher value (0 - 31)
static AnimStepResult SpriteAnim_AssignOamOrder(void *cursor, SpriteInstance *s)
{
    AnimOpSetDrawOrder *cmd = cursor;

    s->scriptPos += ANIM_OP_WORD_COUNT(*cmd);
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(cmd->drawRank);

    return ANIM_STEP_CONTINUE;
}
