#include "data/sprite_data.h"

extern const u8 kSpriteObjTiles4bpp[];
extern const u8 kSpriteObjTiles8bpp[];
extern const u32 kSpriteAssetSetAnchor[];

const SpriteAssetSet kSpriteTableBundle = {
     kAnimCmdLists,
     kSpriteOffsetIndex,
     (const u16**const)kSpriteOamIndex,
     (const u16*)kSpritePaletteBanks,
     kSpriteObjTiles4bpp,
     kSpriteObjTiles8bpp,
#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
     kSpriteAssetSetAnchor
#endif
};
