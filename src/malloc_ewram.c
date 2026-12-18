#if PORTABLE
#include <stdlib.h>
#endif
#include "global.h"
#include "core.h"
#include "malloc_ewram.h"

#define EWRAM_ARENA_BYTES 0x20080
EWRAM_DATA u8 gEwramHeapArena[EWRAM_ARENA_BYTES] = { 0 };

/* At the very beginning, there's only one node. */
void EwramHeap_Setup(void)
{
    struct EwramBlockHeader *root = (struct EwramBlockHeader *)&gEwramHeapArena[0];
    root->nextBlock = NULL;
    root->state = sizeof(gEwramHeapArena);
}

// TEMP: EwramHeap_Acquire/Free can crash right now
//       (Maybe because of DMAs?)
void *EwramHeap_Acquire(u32 req)
{
#if PORTABLE
    if (req == 0) {
        return NULL;
    }

    return calloc(req, 1);
#else
    struct EwramBlockHeader *node;
    s32 requestedSpace = req;

    requestedSpace = (req + (sizeof(uintptr_t) - 1)) / sizeof(uintptr_t); // round up and get word count
    if (requestedSpace != 0) {
        requestedSpace = requestedSpace * sizeof(uintptr_t) + sizeof(struct EwramBlockHeader);
        node = (struct EwramBlockHeader *)gEwramHeapArena;
        /* linear search */
        while (1) {
            if (requestedSpace <= (u32)node->state) {
                /*
                 * Space corresponding to the node matches requested size.
                 * This means, we can directly use this node for the request
                 * w/o any adjustment.
                 */
                if (requestedSpace == node->state) {
                    node->state = -requestedSpace; // busy
                    return node->payload;
                }

                /*
                 * Node has too much space.
                 * This means, we need to construct a new node so that space won't
                 * get wasted.
                 */
                if (requestedSpace + (s32)sizeof(struct EwramBlockHeader) <= node->state) {
                    struct EwramBlockHeader *addr = (void *)node + requestedSpace;

                    addr->nextBlock = node->nextBlock;
                    ++node;
                    --node;
                    addr->state = node->state - requestedSpace; // Surplus space belongs to the new node.
                    node->nextBlock = addr;
                    node->state = -requestedSpace; // busy
                    return node->payload;
                }
            }
            ++requestedSpace;
            --requestedSpace;
            if (!node->nextBlock)
                return ewram_end;
            node = node->nextBlock;
        }
    }
    return ewram_end;
#endif
}

void EwramHeap_Release(void *p)
{
#if PORTABLE
    if (p != NULL) {
        free(p);
    }
#else
    struct EwramBlockHeader *node, *slow, *fast, *tmp;

    if (p && ewram_end != p) {
        node = p - offsetof(struct EwramBlockHeader, payload);

        /* find parent of node */
        for (fast = slow = (struct EwramBlockHeader *)gEwramHeapArena; node != fast; fast = fast->nextBlock)
            slow = fast;

        if (node->state < 0) // It should always be true if the function is called properly.
            node->state = -node->state; // free

        /*
         * Parent node and child node are adjacent.
         * In this case we simply merge child into parent.
         */
        if ((void *)slow + slow->state == node && slow->state > 0) {
            slow->nextBlock = fast->nextBlock;
            slow->state += node->state;
            node = slow;
        }

        /*
         * Similar to above check, but different direction.
         * Merge if the next node is adjacent.
         */
        tmp = (void *)node + node->state;
        if (tmp == node->nextBlock && tmp->state > 0) {
            node->state += tmp->state;
            node->nextBlock = tmp->nextBlock;
        }
    }
#endif
}
