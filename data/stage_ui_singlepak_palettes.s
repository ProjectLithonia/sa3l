.section .rodata
    .balign 4

    .global sCharacterPalettes
sCharacterPalettes: @ 0x080CEE40
    .incbin "baserom_sa3.gba", 0x000CEE40, 0x80
