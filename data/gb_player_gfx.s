.section .rodata
    .balign 4

    .global Tileset_DebugAscii
Tileset_DebugAscii: @ 0x082B5344
    .global sPalette_082B5344
sPalette_082B5344: @ 0x082B5344
    .incbin "baserom_sa3.gba", 0x002B5344, 0x200
    .global gUnknown_082B5544
gUnknown_082B5544: @ 0x082B5544
    .incbin "baserom_sa3.gba", 0x002B5544, 0x4000
    .global gUnknown_082B9544
gUnknown_082B9544: @ 0x082B9544
    .incbin "baserom_sa3.gba", 0x002B9544, 0x500
