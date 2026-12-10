.section .rodata
    .balign 4

    .incbin "baserom_sa3.gba", 0x000E3610, 0x816C
    .global gMPlayTable
gMPlayTable: @ 0x080EB77C
    .incbin "baserom_sa3.gba", 0x000EB77C, 0x30
    .global gSongTable
gSongTable: @ 0x080EB7AC
    .incbin "baserom_sa3.gba", 0x000EB7AC, 0x1C3C28
    .global song117
song117: @ 0x082AF3D4
    .incbin "baserom_sa3.gba", 0x002AF3D4, 0x5468
