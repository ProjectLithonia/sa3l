#include <math.h> // powf
#include <limits.h> // UINT_MAX, USHRT_MAX
#include "global.h"
#include "flags.h"
#include "malloc_vram.h"
#include "core.h"
#include "trig.h"
#include "color.h"
#include "code_z_1.h"

extern void sub_80BE46C(Sprite *s);
extern void sub_80BECF8(Sprite *s, SpriteTransform *transform, BgAffineReg *affine);
extern AnimCmdResult sub_80BF540(Sprite *s, u16 param1);

// TODO: Merge this module with code_z_1.c!

void sub_80C59E8(UnknownIwramData **param0, u8 param1, Vec2_32 *screenPos, s16 *scale, s16 rotation)
{
    s16 localScale[2];
    SpriteTransform transform;
    s16 localRot;
    Vec2_32 localPos;
    s16 i;

    for (i = param1 - 1; i >= 0; i--) {
        UnknownIwramData *data = param0[i];
        Sprite *s;
        u8 j;

        DmaCopy32(3, &data->unk10, localScale, 4);

        if (rotation != 0) {
            localPos.x = ((COS(rotation) * data->unkC) >> 6) - ((SIN(rotation) * data->unkE) >> 6);
            localPos.y = ((SIN(rotation) * data->unkC) >> 6) + ((COS(rotation) * data->unkE) >> 6);
        } else {
            localPos.x = Q(data->unkC);
            localPos.y = Q(data->unkE);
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
            s32 t = rotation + data->unkA;
            u16 t2 = t & 0x3FF;
            *(u16 *)&localRot = t2;
            {
                s32 v = localRot;
                data->unk2C = v;
            }
            if (data->unk2 != 0) {
                sub_80C59E8(data->unk30, data->unk2, &localPos, localScale, t2);
            }
        }

        s = data->spr14;
        if ((s != NULL) && !(data->unk4 & 4) && (!(*(const u32 *)data->unk18 & 4) || !(s->frameFlags & SPRITE_FLAG_MASK_ANIM_OVER))) {
            const u32 *unk18 = (const u32 *)data->unk18;
            u32 flags = s->frameFlags & ~SPRITE_FLAG_MASK_PRIORITY;
            s->frameFlags = flags;
            s->frameFlags = flags | ((((data->unk4 & 0xC00000) >> 22) + ((*unk18 & 0xC00000) >> 22)) << 12);
            s->oamFlags = ((((data->unk4 & 0x3FE000) >> 13) + ((*unk18 & 0x3FE000) >> 13)) << 6);

            if ((*(const u32 *)data->unk18 & 8)
                && ((localRot != 0) || (scale[0] != Q(1)) || (scale[1] != Q(1))
                    || ((SPRITE_FLAG_GET(data->spr14, BG_ID) > 1) && (gDispCnt & 3)))) {
                Sprite *s2 = data->spr14;
                u32 ff = s2->frameFlags & ~SPRITE_FLAG_MASK_ROT_SCALE;
                s2->frameFlags = ff;
                s2->frameFlags = ff | (SPRITE_FLAG_MASK_ROT_SCALE_ENABLE | gNextFreeAffineIndex);

                if ((localRot != 0) || (localScale[0] != Q(1)) || (localScale[1] != localScale[0])) {
                    gNextFreeAffineIndex++;
                }

                transform.rotation = localRot;
                if ((localScale[0] > (s16)Q(1)) || (localScale[1] > (s16)Q(1))) {
                    data->spr14->frameFlags |= SPRITE_FLAG_MASK_ROT_SCALE_DOUBLE_SIZE;
                } else {
                    data->spr14->frameFlags &= ~SPRITE_FLAG_MASK_ROT_SCALE_DOUBLE_SIZE;
                }

                transform.qScaleX = localScale[0];
                transform.qScaleY = localScale[1];
                transform.x = I(localPos.x);
                transform.y = I(localPos.y);

                if (((AnimSpriteEntry *)data->unk20)->tiles & 0xF0000000) {
                    Sprite *spr = data->spr14;
                    sub_80BECF8(spr, &transform, &gBgAffineRegs[(spr->frameFlags >> 15) - 2]);
                } else {
                    TransformSprite(data->spr14, &transform);
                }
            } else {
                Sprite *s2;
                data->spr14->x = I(localPos.x);
                data->spr14->y = I(localPos.y);
                s2 = data->spr14;
                s2->frameFlags &= ~SPRITE_FLAG_MASK_ROT_SCALE_ENABLE;
                if (data->unk4 & 1) {
                    s2->frameFlags |= SPRITE_FLAG_MASK_X_FLIP;
                }
                if (data->unk4 & 2) {
                    data->spr14->frameFlags |= SPRITE_FLAG_MASK_Y_FLIP;
                }
            }

            if (data->spr14->frameFlags & SPRITE_FLAG_MASK_BG_ID) {
                sub_80BE46C(data->spr14);
            } else {
                DisplaySprite(data->spr14);
            }
        }
    }
}

void sub_80C5D58(UnknownIwramData **param0, u8 param1, Vec2_32 *screenPos)
{
    Vec2_32 pos;
    s16 i;

    for (i = param1 - 1; i >= 0; i--) {
        UnknownIwramData *data = param0[i];
        Sprite *s;
        pos.x = screenPos->x + Q(data->unkC);
        pos.y = screenPos->y + Q(data->unkE);

        s = data->spr14;
        if ((s != NULL) && !(data->unk4 & 4) && (!(*(u32 *)data->unk18 & 4) || !(s->frameFlags & SPRITE_FLAG_MASK_ANIM_OVER))) {
            Sprite *s2;

            s->x = I(pos.x);
            data->spr14->y = I(pos.y);

            s2 = data->spr14;
            s2->frameFlags &= ~SPRITE_FLAG_MASK_ROT_SCALE_ENABLE;
            s2->frameFlags &= ~SPRITE_FLAG_MASK_PRIORITY;
            s2->frameFlags |= ((((data->unk4 & 0xC00000) >> 22) + ((*(const u32 *)data->unk18 & 0xC00000) >> 22)) << 12);
            s2->oamFlags = ((((data->unk4 & 0x3FE000) >> 13) + ((*(const u32 *)data->unk18 & 0x3FE000) >> 13)) << 6);

            if (data->unk4 & 1) {
                data->spr14->frameFlags |= SPRITE_FLAG_MASK_X_FLIP;
            }
            if (data->unk4 & 2) {
                data->spr14->frameFlags |= SPRITE_FLAG_MASK_Y_FLIP;
            }
            s2 = data->spr14;

            if (s2->frameFlags & SPRITE_FLAG_MASK_BG_ID) {
                sub_80BE46C(s2);
            } else {
                DisplaySprite(s2);
            }
        }

        if (data->unk2 != 0) {
            sub_80C5D58(data->unk30, data->unk2, &pos);
        }
    }
}

bool32 sub_80C5E9C(UnknownIwramData **arg0, u8 hitboxCount, u8 arg2, Rect8 *arg3, s16 screenX, s16 screenY)
{
    s32 result = 0;
    s16 i;

    for (i = 0; i < hitboxCount; i++) {
        UnknownIwramData *data = arg0[i];
        if (data->spr14->hitboxes[arg2].index != HITBOX_STATE_INACTIVE) {
            if (HB_COLLISION(screenX, screenY, (*arg3), data->spr14->x, data->spr14->y, data->spr14->hitboxes[arg2].b)) {
                result = 1;
            }
        }

        if ((data->unk2 != 0) && (sub_80C5E9C(&data->unk30[0], data->unk2, arg2, arg3, screenX, screenY) != 0)) {
            result = 1;
        }
    }

    return result;
}

static inline s32 getSpriteX(Sprite *s) { return s->x; }

static inline s32 getSpriteY(Sprite *s) { return s->y; }

// TODO: Fake-match!
bool32 sub_80C5FCC(UnknownIwramData **param0, u8 arg1, u8 arg2, s16 arg3, s16 arg4)
{
    bool32 result = FALSE;
    s16 i;

    for (i = 0; i < arg1; i++) {
        UnknownIwramData *data = param0[i];
        Sprite *s = data->spr14;
        if (s->hitboxes[arg2].index != -1) {
            Hitbox *hb = &s->hitboxes[arg2];
            if ((s->hitboxes[arg2].b.left <= getSpriteX(s)) && (s->hitboxes[arg2].b.right >= s->x)
                && (s->hitboxes[arg2].b.top <= getSpriteY(s)) && (s->hitboxes[arg2].b.bottom >= s->y)) {
                result = TRUE;
            }
        }
        if ((data->unk2 != 0) && (sub_80C5FCC(&data->unk30[0], data->unk2, arg2, arg3, arg4) != 0)) {
            result = TRUE;
        }
    }
    return result;
}

void FreeUnknownIwramDataArray(UnknownIwramData **arr, u8 arrCount)
{
    s16 i;

    for (i = 0; i < arrCount; i++) {
        UnknownIwramData *data = arr[i];

        if (data->unk2 != 0) {
            FreeUnknownIwramDataArray(&data->unk30[0], data->unk2);
        }

        if (data->spr14 != NULL) {
            if (data->unk20[1] == 0) {
                VramFree(data->spr14->tiles);
            }
            IwramFree(data->spr14);
        }

        IwramFree(data);
    }
}

void sub_80C610C(UnknownIwramData **param0, u8 param1)
{
    s16 i;

    for (i = 0; i < param1; i++) {
        UnknownIwramData *data = param0[i];
        Sprite *s = data->spr14;

        if (s != NULL) {
            if (SPRITE_FLAG_GET(s, BG_ID) != 0) {
                UpdateSpriteAnimation_BG(s);
            } else {
                UpdateSpriteAnimation(s);
            }
        }

        if (data->unk2 != 0) {
            sub_80C610C(&data->unk30[0], data->unk2);
        }
    }
}
