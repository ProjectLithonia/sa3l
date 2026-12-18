.include "asm/macros/c_decl.inc"
.include "asm/macros/portable.inc"
.include "asm/macros/function.inc"
.include "constants/gba_constants.inc"
.include "constants/misc_constants.inc"

.section .rodata

    .align 2 , 0
    .global kSinglePakTransferImages
kSinglePakTransferImages:
    mPtr kSinglePakImagePart0
    mPtr kSinglePakImagePart1
    mPtr kSinglePakImagePart1
    mPtr kSinglePakImagePart2
    mPtr kSinglePakImagePart2
    mPtr kSinglePakImagePart3
    mPtr kSinglePakImagePart3
    mPtr kSinglePakImagePart4
    mPtr kSinglePakImagePart4
    mPtr kSinglePakImagePart5
    mPtr kSinglePakImagePart5
    mPtr kSinglePakImageTerminator

    .global kSinglePakTransferPayloads
kSinglePakTransferPayloads:
    mPtr kSinglePakPayloadSlot0
    mPtr kSinglePakPayloadSlot1
    mPtr kSinglePakPayloadSlot2
    mPtr kSinglePakPayloadSlot3
    mPtr NULL
    mPtr kSinglePakPayloadSlot5
    mPtr kSinglePakPayloadSlot6
    mPtr kSinglePakPayloadSlot7
    mPtr kSinglePakPayloadSlot8

    .global kSinglePakTransferTextAnims
kSinglePakTransferTextAnims:
	.short 0x03EF, 0x0000, 0x2E		@ ANIM_TITLE_PRESS_START_JP
	.short 0x03F1, 0x0000, 0x1E		@ ANIM_TITLE_PRESS_START_EN
	.short 0x03F2, 0x0000, 0x22		@ ANIM_TITLE_PRESS_START_DE
	.short 0x03F3, 0x0000, 0x2E		@ ANIM_TITLE_PRESS_START_FR
	.short 0x03F4, 0x0000, 0x1E		@ ANIM_TITLE_PRESS_START_ES
	.short 0x03F5, 0x0000, 0x1E		@ ANIM_TITLE_PRESS_START_IT

    .global kSinglePakVsLobbyRowAnims
kSinglePakVsLobbyRowAnims:
    .short 0x0000, 0x0146, 0x01E9, 0x028C
