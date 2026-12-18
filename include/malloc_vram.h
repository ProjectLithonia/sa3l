#ifndef INC_MALLOC_VRAM_H
#define INC_MALLOC_VRAM_H

#include "global.h"

void *VramHeap_Acquire(u32);
void VramHeap_ClearAll(void);
void VramHeap_Release(void *);

#endif // INC_MALLOC_VRAM_H
