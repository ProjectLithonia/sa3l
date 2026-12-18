#include "global.h"
#include "core.h"

//#include "game/globals.h"
#include "game/sa3/stage/stage.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/music_manager.h"
#include "constants/move_states.h"

#include "lib/m4a/m4a.h"

#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA1)
#include "constants/sa1/songs.h"
#elif (GAME_TITLE_ACTIVE == GAME_TITLE_SA2)
#include "constants/sa2/songs.h"
#elif (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
#include "constants/songs.h"
#endif

#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA1)
#define SET_FADE_IN_ON_RESUME(v)
#elif (GAME_TITLE_ACTIVE >= GAME_TITLE_SA2)
#define SET_FADE_IN_ON_RESUME(v) gMusManagerRequests.fadeInOnResume = (v);
#endif

void MusManager_TaskServeRequests(void);
// static
void MusManager_ResetBgmFadeIn(void);
void MusManager_FadeBgmTemporarily(u16 fadeoutSpeed);

#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
void MusManager_ApplyItemTempo(void);
#endif

MusManagerRequests ALIGNED(8) gMusManagerRequests = { 0 };

#if 0
ALIGNED(4)
const u16 gLevelSongs[] = {
#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA1)
    MUS_NEO_GREEN_HILL__ACT_1,
    MUS_NEO_GREEN_HILL__ACT_2,
    MUS_SECRET_BASE__ACT_1,
    MUS_SECRET_BASE__ACT_2,
    MUS_CASINO_PARADISE__ACT_1,
    MUS_CASINO_PARADISE__ACT_2,
    MUS_ICE_MOUNTAIN__ACT_1,
    MUS_ICE_MOUNTAIN__ACT_2,
    MUS_ANGEL_ISLAND__ACT_1,
    MUS_ANGEL_ISLAND__ACT_2,
    MUS_EGG_ROCKET,
    MUS_COSMIC_ANGEL,
    MUS_X_ZONE,
    MUS_EXTRA_BOSS,

    // MP Chao Gardens
    MUS_NEO_GREEN_HILL__ACT_1,
    MUS_SECRET_BASE__ACT_1,
    MUS_CASINO_PARADISE__ACT_1,
    MUS_COSMIC_ANGEL,
#elif (GAME_TITLE_ACTIVE == GAME_TITLE_SA2)
    MUS_LEAF_FOREST__ACT_1,
    MUS_LEAF_FOREST__ACT_2,
    MUS_BOSS,
    MUS_BOSS_PINCH,
    MUS_HOT_CRATER__ACT_1,
    MUS_HOT_CRATER__ACT_2,
    MUS_BOSS,
    MUS_BOSS_PINCH,
    MUS_MUSIC_PLANT__ACT_1,
    MUS_MUSIC_PLANT__ACT_2,
    MUS_BOSS,
    MUS_BOSS_PINCH,
    MUS_ICE_PARADISE__ACT_1,
    MUS_ICE_PARADISE__ACT_2,
    MUS_BOSS,
    MUS_BOSS_PINCH,
    MUS_SKY_CANYON__ACT_1,
    MUS_SKY_CANYON__ACT_2,
    MUS_BOSS,
    MUS_BOSS_PINCH,
    MUS_TECHNO_BASE__ACT_1,
    MUS_TECHNO_BASE__ACT_2,
    MUS_BOSS,
    MUS_BOSS_PINCH,
    MUS_EGG_UTOPIA__ACT_1,
    MUS_EGG_UTOPIA__ACT_2,
    MUS_7_BOSS,
    MUS_7_BOSS_PINCH,
    MUS_XX__FINAL_ZONE,
    MUS_TRUE_AREA_53,
    MUS_FINAL_BOSS,
    MUS_FINAL_BOSS_PINCH,
    MUS_BOSS_KNUCKLES,
    MUS_BOSS,
    MUS_BOSS,
    MUS_BOSS,
    MUS_BOSS,
    MUS_BOSS,
    MUS_BOSS,
    MUS_DUMMY,
#endif
};

const static u16 sBossSongIndices[] = {
#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA1)
    MUS_BOSS_FIGHT,       MUS_BOSS_INTRO,         MUS_BOSS_MECHA_KNUCKLES, MUS_BOSS_EGG_SNAKE,
    MUS_BOSS_EGG_WRECKER, MUS_BOSS_EGG_DRILLSTER, MUS_FINAL_BOSS
#endif
};

#endif // if 0

// (95% regalloc) https://decomp.me/scratch/UtYve
#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
#define MUSIC_LEAD_PLAYER (gPlayers[gStageData.playerIndex])
#else
#define MUSIC_LEAD_PLAYER (*PLAYER_FROM_SLOT_A(PLAYER_SLOT_A))
#endif

void MusManager_TaskServeRequests(void)
{
    struct MP2KSongHeader *songHeader = gMPlayTable[0].info->songHeader;

    if (gMusManagerRequests.suspended == 0) {
#if (GAME_TITLE_ACTIVE != GAME_TITLE_SA3)
        PlayerActor *p = gPlayers;
#endif
        u32 moveState = MUSIC_LEAD_PLAYER.moveState;
        if (!(moveState & MOVE_FLAG_DEAD)) {
#if (GAME_TITLE_ACTIVE >= GAME_TITLE_SA2)
#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA2)
            if ((gMusManagerRequests.songStartRequest & 0xF0) == 0x30) {
                MPlayStop(&gMPlayInfo_BGM);

                gMusManagerRequests.suspended = 0xFF;
                gMusManagerRequests.songStartRequest &= 0x0F;
            } else
#endif
                if (gMusManagerRequests.fadeRequestSpeed != 0) {
                MusManager_FadeBgmTemporarily(gMusManagerRequests.fadeRequestSpeed);

                gMusManagerRequests.suspended = 0xFF;
                gMusManagerRequests.fadeRequestSpeed = 0;
                SET_FADE_IN_ON_RESUME(1);
            } else
#endif //
                if ((songHeader == gSongTable[BGM_DROWNING].header) && (gMPlayInfo_BGM.status & MUSICPLAYER_STATUS_TRACK)
                    && !(gMPlayInfo_BGM.status & MUSICPLAYER_STATUS_PAUSE)) {
                    do {
                        if (moveState & MOVE_FLAG_UNDERWATER) {
                            if (MUSIC_LEAD_PLAYER.airLeft != 14) {
                                break;
                            }
                            if (MUSIC_LEAD_PLAYER.airTickTimer != 60) {
                                break;
                            }
                        }
                        m4aSongNumStop(BGM_DROWNING);
                    } while (0);
                    gMusManagerRequests.invincibilityMusicRequest = 0;
                    gMusManagerRequests.oneUpJingleRequest = 0;
                    SET_FADE_IN_ON_RESUME(1);
                } else if (gMusManagerRequests.drowningMusicRequest != 0) {
                    gMusManagerRequests.drowningMusicRequest = 0;
                    SET_FADE_IN_ON_RESUME(1);

                    m4aSongNumStart(BGM_DROWNING);
                } else if ((songHeader == gSongTable[BGM_INVINCIBILITY].header) && (gMPlayInfo_BGM.status & MUSICPLAYER_STATUS_TRACK)
                           && !(gMPlayInfo_BGM.status & MUSICPLAYER_STATUS_PAUSE)
#if (GAME_TITLE_ACTIVE <= GAME_TITLE_SA2)
                           && !(PLAYER_FROM_SLOT_A(PLAYER_SLOT_A)->itemEffect & PLAYER_BUFF_STAR)
#elif (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
                       && !(MUSIC_LEAD_PLAYER.starPowerFrames > 0)
#endif
                ) {
                    SET_FADE_IN_ON_RESUME(1);
                    m4aSongNumStop(BGM_INVINCIBILITY);
                } else if ((songHeader != gSongTable[BGM_1_UP].header) && (songHeader != gSongTable[BGM_INVINCIBILITY].header)
#if (GAME_TITLE_ACTIVE <= GAME_TITLE_SA2)
                           && !(PLAYER_FROM_SLOT_A(PLAYER_SLOT_A)->itemEffect & PLAYER_BUFF_STAR)
#elif (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
                       && !(MUSIC_LEAD_PLAYER.starPowerFrames <= 0)
#endif
                           && (gMusManagerRequests.invincibilityMusicRequest == 0)) {
                    gMusManagerRequests.invincibilityMusicRequest = 0;
                    SET_FADE_IN_ON_RESUME(1);
                    m4aSongNumStart(BGM_INVINCIBILITY);
#if (GAME_TITLE_ACTIVE != GAME_TITLE_SA3)
                    MusManager_ResetBgmFadeIn();
#endif
                } else if (gMusManagerRequests.invincibilityMusicRequest != 0) {
                    gMusManagerRequests.invincibilityMusicRequest = 0;
                    SET_FADE_IN_ON_RESUME(1);
                    m4aSongNumStart(BGM_INVINCIBILITY);
                } else if (gMusManagerRequests.oneUpJingleRequest != 0) {
                    gMusManagerRequests.oneUpJingleRequest = 0;
                    SET_FADE_IN_ON_RESUME(1);
                    m4aSongNumStart(BGM_1_UP);
                } else if (gMusManagerRequests.songStartRequest) {
                    m4aSongNumStart(gMusManagerRequests.song);
                    if (gMusManagerRequests.songStartRequest == 2) {
                        gMusManagerRequests.fadeInOnResume = 0;
                        MusManager_ResetBgmFadeIn();
                    }
                    gMusManagerRequests.songStartRequest = 0;
                    MusManager_ApplyItemTempo();

#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA1)
                } else if ((gMusManagerRequests.songStartRequest & 0xF0) == 0x30) {
                    gMusManagerRequests.songStartRequest &= 0xF;
                    m4aSongNumStop(sBossSongIndices[gMusManagerRequests.songStartRequest]);

                    m4aSongNumStart(gLevelSongs[gCurrentLevel]);
                    MusManager_ResetBgmFadeIn();

                    if ((u8)(gMusManagerRequests.songStartRequest - 4) > 1) {
                        gMusManagerRequests.suspended = 0xFF;
                    }
                    gMusManagerRequests.songStartRequest = 0;
#endif
                } else if (((gMPlayInfo_BGM.status & MUSICPLAYER_STATUS_TRACK) == 0)
                           || (gMPlayInfo_BGM.status & MUSICPLAYER_STATUS_PAUSE)) {
                    // if ((gMusManagerRequests.songStartRequest & (0x10 | 0x20 | 0x40 | 0x80)) == 0x20)
                    {
                        m4aSongNumStartOrContinue(gMusManagerRequests.song);
                        if (gMusManagerRequests.fadeInOnResume) {
                            gMusManagerRequests.fadeInOnResume = 0;
                            MusManager_ResetBgmFadeIn();
                        }
                    }
                    // else
                    {
                        //  MusManager_ResetBgmFadeIn();
                    }
                } else {
                    MusManager_ApplyItemTempo();
                }
        }
    }
}
#undef MUSIC_LEAD_PLAYER

#if (GAME_TITLE_ACTIVE <= GAME_TITLE_SA2)
void MusManager_StartStageTask(void)
#elif (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
void MusManager_StartStageTask(u16 song)
#endif
{
    Tasks_Spawn(MusManager_TaskServeRequests, 0, 0x4000, 0, NULL);

#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
    gMusManagerRequests.song = song;
    gMusManagerRequests.songStartRequest = 1;
    gMusManagerRequests.suspended = 0;
#else
    gMusManagerRequests.suspended = 0;
    gMusManagerRequests.songStartRequest = 0;
#endif // GAME_TITLE_SA3
    gMusManagerRequests.invincibilityMusicRequest = 0;
    gMusManagerRequests.oneUpJingleRequest = 0;
    gMusManagerRequests.drowningMusicRequest = 0;
    SET_FADE_IN_ON_RESUME(0)
#if (GAME_TITLE_ACTIVE >= GAME_TITLE_SA2)
    gMusManagerRequests.fadeRequestSpeed = 0;
#endif // GAME_TITLE_SA2
}

#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
void MusManager_RequestSong(u16 song)
{
    gMusManagerRequests.suspended = 0;
    gMusManagerRequests.song = song;
    gMusManagerRequests.songStartRequest = 1;
}

void MusManager_RequestSongFadeIn(u16 song)
{
    gMusManagerRequests.suspended = 0;
    gMusManagerRequests.song = song;
    gMusManagerRequests.songStartRequest = 2;
}

void MusManager_StopAndSuspend()
{
    struct MP2KPlayerState *bgmInfo = &gMPlayInfo_BGM;
    MPlayStop(bgmInfo);
    gMusManagerRequests.suspended = (u8)-1;
}

void MusManager_ResumeWithSong(u16 song)
{
    m4aSongNumStartOrContinue(song);
    gMusManagerRequests.suspended = 0;
}
#endif

// static
void MusManager_ResetBgmFadeIn(void)
{
    struct MP2KPlayerState *bgmInfo = &gMPlayInfo_BGM;
    PlayerActor *p;

    m4aMPlayImmInit(bgmInfo);
    m4aMPlayVolumeControl(bgmInfo, 0xFF, 4);
    m4aMPlayFadeIn(bgmInfo, 4);

#if (GAME_TITLE_ACTIVE <= GAME_TITLE_SA2)
    if (PLAYER_FROM_SLOT_A(PLAYER_SLOT_A)->itemEffect & PLAYER_BUFF_SPEED_SHOES) {
        m4aMPlayTempoControl(bgmInfo, Q(2));
    }
#elif (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
    MusManager_ApplyItemTempo();
#endif
}

#if (GAME_TITLE_ACTIVE >= GAME_TITLE_SA2)
void MusManager_FadeBgmTemporarily(u16 fadeoutSpeed)
{
#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA1)
    struct MusicPlayerInfo *bgmInfo = &gMPlayInfo_BGM;
#else
    struct MP2KPlayerState *bgmInfo = &gMPlayInfo_BGM;
#endif

    m4aMPlayFadeOutTemporarily(bgmInfo, fadeoutSpeed / 16);

#if (GAME_TITLE_ACTIVE <= GAME_TITLE_SA2)
    if (PLAYER_FROM_SLOT_A(PLAYER_SLOT_A)->itemEffect & PLAYER_BUFF_SPEED_SHOES) {
        m4aMPlayTempoControl(bgmInfo, Q(2));
    }
#elif (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
    MusManager_ApplyItemTempo();
#endif
}
#endif

#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
void MusManager_ApplyItemTempo(void)
{
    PlayerActor *p;
#ifndef NON_MATCHING
    PlayerActor *ps = gPlayers;
    asm("" ::"r"(ps));
#endif
    p = &gPlayers[gStageData.playerIndex];

    if (p->speedShoesFrames > 0) {
        // TODO: Probably a macro...
        struct MP2KPlayerState *bgmInfo = &gMPlayInfo_BGM;
        m4aMPlayTempoControl(bgmInfo, Q(2.0));
    } else if (p->slowItemFrames > 0) {
        struct MP2KPlayerState *bgmInfo = &gMPlayInfo_BGM;
        m4aMPlayTempoControl(bgmInfo, Q(0.5));
    } else {
        struct MP2KPlayerState *bgmInfo = &gMPlayInfo_BGM;
        m4aMPlayTempoControl(bgmInfo, Q(1.0));
    }
}
#endif
