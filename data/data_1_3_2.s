.include "asm/macros/c_decl.inc"
.include "asm/macros/portable.inc"
.include "asm/macros/function.inc"
.include "constants/gba_constants.inc"
.include "constants/misc_constants.inc"

.section .rodata

    .align 2, 0
    .global gUnknown_080D73C0
gUnknown_080D73C0:
    .incbin "baserom_sa3.gba", 0x000D73C0, 0x8

    .global gUnknown_080D73C8
gUnknown_080D73C8:
    .incbin "baserom_sa3.gba", 0x000D73C8, 0x8

    .global gUnknown_080D73D0
gUnknown_080D73D0:
    .incbin "baserom_sa3.gba", 0x000D73D0, 0x60

    .global gUnknown_080D7430
gUnknown_080D7430:
    .incbin "baserom_sa3.gba", 0x000D7430, 0x8

    .global gUnknown_080D7438
gUnknown_080D7438:
    .incbin "baserom_sa3.gba", 0x000D7438, 0x8

    .global gUnknown_080D7440
gUnknown_080D7440:
    .incbin "baserom_sa3.gba", 0x000D7440, 0x8

    .global gUnknown_080D7448
gUnknown_080D7448:
    .incbin "baserom_sa3.gba", 0x000D7448, 0x8

    .global gUnknown_080D7450
gUnknown_080D7450:
    .incbin "baserom_sa3.gba", 0x000D7450, 0x8

    .global gUnknown_080D7458
gUnknown_080D7458:
    .incbin "baserom_sa3.gba", 0x000D7458, 0x8

    .global gUnknown_080D7460
gUnknown_080D7460:
    .incbin "baserom_sa3.gba", 0x000D7460, 0x8

    .global gUnknown_080D7468
gUnknown_080D7468:
    .incbin "baserom_sa3.gba", 0x000D7468, 0x8

    .global gUnknown_080D7470
gUnknown_080D7470:
    .incbin "baserom_sa3.gba", 0x000D7470, 0x38

    .global gUnknown_080D74A8
gUnknown_080D74A8:
    .incbin "baserom_sa3.gba", 0x000D74A8, 0x10

    .global gUnknown_080D74B8
gUnknown_080D74B8:
    .incbin "baserom_sa3.gba", 0x000D74B8, 0x16

    .global gUnknown_080D74CE
gUnknown_080D74CE:
    .incbin "baserom_sa3.gba", 0x000D74CE, 0x62

    .global sSoundTestSongIds
sSoundTestSongIds:
    .incbin "baserom_sa3.gba", 0x000D7530, 0xF8

    .global gUnknown_080D7628
gUnknown_080D7628:
    .incbin "baserom_sa3.gba", 0x000D7628, 0x30

    .global gUnknown_080D7658
gUnknown_080D7658:
    .incbin "baserom_sa3.gba", 0x000D7658, 0x60

    .global gUnknown_080D76B8
gUnknown_080D76B8:
    .incbin "baserom_sa3.gba", 0x000D76B8, 0x8

    .global gUnknown_080D76C0
gUnknown_080D76C0:
    .incbin "baserom_sa3.gba", 0x000D76C0, 0x30

    .global gUnknown_080D76F0
gUnknown_080D76F0:
    .incbin "baserom_sa3.gba", 0x000D76F0, 0x50

    .global gUnknown_080D7740
gUnknown_080D7740:
    .incbin "baserom_sa3.gba", 0x000D7740, 0x8

    .global sSongNames
sSongNames:
    .incbin "baserom_sa3.gba", 0x000D7748, 123 * 0x28
    .int 123 @ String count

    .global gUnknown_080D8A84
gUnknown_080D8A84:
    .short 0x462 @ ANIM_ASCII
    .byte  0x00, 0x00
    mPtr 0

    .global gUnknown_080D8A8C
gUnknown_080D8A8C:
    .incbin "baserom_sa3.gba", 0x000D8A8C, 0x20

    .global gUnknown_080D8AAC
gUnknown_080D8AAC:
    .incbin "baserom_sa3.gba", 0x000D8AAC, 0x20

    .global gUnknown_080D8ACC
gUnknown_080D8ACC:
    .incbin "baserom_sa3.gba", 0x000D8ACC, 0x10

    .global sAnimsTimeAttackDigits
sAnimsTimeAttackDigits:
    .incbin "baserom_sa3.gba", 0x000D8ADC, 0x8

    .global gUnknown_080D8AE4
gUnknown_080D8AE4:
    .incbin "baserom_sa3.gba", 0x000D8AE4, 0x8

    .global gUnknown_080D8AEC
gUnknown_080D8AEC:
    .incbin "baserom_sa3.gba", 0x000D8AEC, 0x8

    .global gUnknown_080D8AF4
gUnknown_080D8AF4:
    .incbin "baserom_sa3.gba", 0x000D8AF4, 0x50

    .global gUnknown_080D8B44
gUnknown_080D8B44:
    .incbin "baserom_sa3.gba", 0x000D8B44, 0x8

    .global gUnknown_080D8B4C
gUnknown_080D8B4C:
    mPtr sub_809508C
    mPtr sub_809514C
    mPtr sub_80951B0
    mPtr sub_809514C
    mPtr sub_80951B0

    .global gUnknown_080D8B60
gUnknown_080D8B60:
    .incbin "baserom_sa3.gba", 0x000D8B60, 0x3C

    .global gUnknown_080D8B9C
gUnknown_080D8B9C:
    .incbin "baserom_sa3.gba", 0x000D8B9C, 0x14

    .global gUnknown_080D8BB0
gUnknown_080D8BB0:
    .incbin "baserom_sa3.gba", 0x000D8BB0, 0x28

    .global gUnknown_080D8BD8
gUnknown_080D8BD8:
    .incbin "baserom_sa3.gba", 0x000D8BD8, 0xA

    .global gUnknown_080D8BE2
gUnknown_080D8BE2:
    .incbin "baserom_sa3.gba", 0x000D8BE2, 0x5

    .global gUnknown_080D8BE7
gUnknown_080D8BE7:
    .incbin "baserom_sa3.gba", 0x000D8BE7, 0xD

    .global gUnknown_080D8BF4
gUnknown_080D8BF4:
    .incbin "baserom_sa3.gba", 0x000D8BF4, 0x30

    .global gUnknown_080D8C24
gUnknown_080D8C24:
    .incbin "baserom_sa3.gba", 0x000D8C24, 0x30

    .global gUnknown_080D8C54
gUnknown_080D8C54:
    .incbin "baserom_sa3.gba", 0x000D8C54, 0x8

    .global gUnknown_080D8C5C
gUnknown_080D8C5C:
    .incbin "baserom_sa3.gba", 0x000D8C5C, 0x8

    .global gUnknown_080D8C64
gUnknown_080D8C64:
    .incbin "baserom_sa3.gba", 0x000D8C64, 0x8

    .global gUnknown_080D8C6C
gUnknown_080D8C6C:
    .incbin "baserom_sa3.gba", 0x000D8C6C, 0x8

    .global gUnknown_080D8C74
gUnknown_080D8C74:
    .incbin "baserom_sa3.gba", 0x000D8C74, 0x60

    .global gUnknown_080D8CD4
gUnknown_080D8CD4:
    .incbin "baserom_sa3.gba", 0x000D8CD4, 0x8
