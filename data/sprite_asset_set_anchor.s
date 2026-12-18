.include "asm/macros/c_decl.inc"
.include "asm/macros/portable.inc"
.include "asm/macros/function.inc"
.include "constants/gba_constants.inc"

.section .rodata

@ This data in only referenced by the SpriteAssetSet struct in SA3 and KATAM.
    .global kSpriteAssetSetAnchor
kSpriteAssetSetAnchor:
    .space 0
