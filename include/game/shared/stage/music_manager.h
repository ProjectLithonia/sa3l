#ifndef INC_GAME_SHARED_STAGE_MUSIC_MANAGER_H
#define INC_GAME_SHARED_STAGE_MUSIC_MANAGER_H

#include "global.h"

#if (GAME_TITLE_ACTIVE <= GAME_TITLE_SA2)
void MusManager_StartStageTask(void);
#elif (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
void MusManager_StartStageTask(u16 song);
void MusManager_RequestSong(u16 songId);
void MusManager_StopAndSuspend();
void MusManager_ResumeWithSong(u16 songId);
#endif
extern const u16 gLevelSongs[];

// SA12: game/globals.h
typedef struct MusManagerRequests {
    u8 suspended;
    u8 songStartRequest;
    u8 invincibilityMusicRequest;
    u8 oneUpJingleRequest;
    u8 drowningMusicRequest;
    u8 fadeInOnResume;
    u16 fadeRequestSpeed;
#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
    u16 song;
#endif
} MusManagerRequests; /* size: 0xC */

extern MusManagerRequests gMusManagerRequests;

#endif // INC_GAME_SHARED_STAGE_MUSIC_MANAGER_H
