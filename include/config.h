#ifndef INC_CONFIG_H
#define INC_CONFIG_H

/* TODO: Move config.h into a different location? */

#define GAME_TITLE_SA1   1
#define GAME_TITLE_SA2   2
#define GAME_TITLE_SA3   3
#define GAME_TITLE_KATAM 4

#define ENGINE_REV_1 1
#define ENGINE_REV_2 2
#define ENGINE_REV_3 3
#define ENGINE_REV_4 4

// TODO: Define this in Makefile through a compiler macro?
#define GAME_TITLE_ACTIVE GAME_TITLE_SA3

// TODO: Do SA1 and SA2 use the same engine ver?
// TODO: Do SA3 and KATAM use the same engine ver?
#define ENGINE_REV_ACTIVE ENGINE_REV_3

// TODO: Put somewhere else?
#if PLATFORM_GBA
#define USE_HOST_DMA_PATH 0
#else
#define USE_HOST_DMA_PATH 1
#endif

#endif // INC_CONFIG_H
