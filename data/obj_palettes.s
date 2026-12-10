.section .rodata
    .balign 4

    .global gSpritePalettes
gSpritePalettes: @ 0x08354048
    .incbin "baserom_sa3.gba", 0x00354048, 0x44E0
