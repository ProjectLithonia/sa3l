#include "global.h"
#include "core.h"
#include "malloc_vram.h"

void *VramHeap_Acquire(u32 numTiles)
{
    u16 i, j;
    u32 count = numTiles;
    count = (count + (TILE_HEAP_UNITS_PER_SEGMENT - 1)) / TILE_HEAP_UNITS_PER_SEGMENT; // round up

    for (i = 0; i < gVramHeapCapacityTiles / TILE_HEAP_UNITS_PER_SEGMENT; i++) {
        if (gVramHeapSegments[i] == 0) {
            for (j = 0; j < count; j++) {
                if (i + j >= (gVramHeapCapacityTiles / TILE_HEAP_UNITS_PER_SEGMENT)) {
                    return ewram_end;
                }
                if (gVramHeapSegments[i + j] != 0) {
                    break;
                }
            }

            if (j == count) {
                gVramHeapSegments[i] = count;
                return (void *)(gVramHeapBase + i * TILE_HEAP_SEGMENT_BYTES);
            }
        } else {
            i = (gVramHeapSegments[i] - 1) + i; // next slot to check, -1 because of ++i
        }
    }
    return ewram_end;
}

void VramHeap_ClearAll(void) { DmaFill16(3, 0, gVramHeapSegments, sizeof(gVramHeapSegments)); }

void VramHeap_Release(void *addr)
{
    u16 segmentId;

    if (ewram_end != addr) {
        segmentId = (u32)(addr - gVramHeapBase) / TILE_HEAP_SEGMENT_BYTES;
        gVramHeapSegments[segmentId] = 0;
    }
}

#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA3 || GAME_TITLE_ACTIVE == GAME_TITLE_KATAM)
u16 VramHeap_CountUsedTiles(void)
{
    u16 i;
    u16 count = 0;

    for (i = 0; i < gVramHeapCapacityTiles / TILE_HEAP_UNITS_PER_SEGMENT; ++i) {
        if (gVramHeapSegments[i]) {
            count += gVramHeapSegments[i];
            i = gVramHeapSegments[i] - 1 + i; // next slot to check, -1 because of ++i
        }
    }
    return count * TILE_HEAP_UNITS_PER_SEGMENT;
}
#endif
