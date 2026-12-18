#include "global.h"
#include "core.h"
#include "task.h"

#include "malloc_ewram.h"
#include "malloc_vram.h"

// TODO: Merge with below include-block
#include "game/shared/stage/camera.h"
#include "game/game.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/entities_manager.h"
#include "game/save.h" // for DIFFICULTY_LEVEL_RELAXED
#include "game/sa3/stage/stage.h"

#include "constants/move_states.h"
#include "constants/zones.h"

#include "lib/m4a/m4a.h"

#if 0
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/entities_manager.h"
#include "game/shared/stage/enemy_defeat_score.h"
#include "game/sa2/stage/itembox.h"

#include "game/sa2/stage/interactables/platform_thin.h"
#include "game/sa2/stage/interactables/ceiling_slope.h"
#include "game/sa2/stage/interactables/grind_rail.h"
#include "game/sa2/stage/interactables/platform_square.h"
#include "game/sa2/stage/interactables/platform.h"
#include "game/sa2/stage/interactables/ramp.h"
#include "game/sa2/stage/interactables/slidy_ice.h"
#include "game/sa2/stage/interactables/spring.h"
#include "game/sa2/stage/interactables/pipe.h"

#include "game/sa2/stage/interactables/leaf_forest/windmill.h"
#include "game/sa2/stage/interactables/leaf_forest/checkpoint.h"
#include "game/sa2/stage/interactables/leaf_forest/gapped_loop.h"
#include "game/sa2/stage/interactables/leaf_forest/stage_goal.h"
#include "game/sa2/stage/interactables/leaf_forest/corkscrew.h"
#include "game/sa2/stage/interactables/leaf_forest/corkscrew_3d.h"
#include "game/sa2/stage/interactables/leaf_forest/incline_ramp.h"
#include "game/sa2/stage/interactables/leaf_forest/toggle_player_layer.h"
#include "game/sa2/stage/interactables/leaf_forest/bouncy_bar.h"
#include "game/sa2/stage/interactables/leaf_forest/spring_bouncy.h"
#include "game/sa2/stage/interactables/leaf_forest/rotating_handle.h"
#include "game/sa2/stage/interactables/leaf_forest/platform_crumbling.h"
#include "game/sa2/stage/interactables/leaf_forest/spikes.h"
#include "game/sa2/stage/interactables/leaf_forest/booster.h"
#include "game/sa2/stage/interactables/leaf_forest/decoration.h"

#include "game/sa2/stage/interactables/hot_crater/crane.h"
#include "game/sa2/stage/interactables/hot_crater/dash_ring.h"
#include "game/sa2/stage/interactables/hot_crater/windup_stick.h"
#include "game/sa2/stage/interactables/hot_crater/floating_spring.h"
#include "game/sa2/stage/interactables/hot_crater/turnaround_bar.h"
#include "game/sa2/stage/interactables/hot_crater/hook_rail.h"

#include "game/sa2/stage/interactables/music_plant/note_sphere.h"
#include "game/sa2/stage/interactables/music_plant/pipe_horn.h"
#include "game/sa2/stage/interactables/music_plant/french_horn.h"
#include "game/sa2/stage/interactables/music_plant/keyboard.h"
#include "game/sa2/stage/interactables/music_plant/note_block.h"
#include "game/sa2/stage/interactables/music_plant/chord.h"
#include "game/sa2/stage/interactables/music_plant/german_flute.h"

#include "game/sa2/stage/interactables/ice_paradise/big_snowball.h"
#include "game/sa2/stage/interactables/ice_paradise/funnel_sphere.h"
#include "game/sa2/stage/interactables/ice_paradise/half_pipe.h"
#include "game/sa2/stage/interactables/ice_paradise/slowing_snow.h"

#include "game/sa2/stage/interactables/sky_canyon/propeller.h"
#include "game/sa2/stage/interactables/sky_canyon/fan.h"
#include "game/sa2/stage/interactables/sky_canyon/small_windmill.h"
#include "game/sa2/stage/interactables/sky_canyon/whirlwind.h"
#include "game/sa2/stage/interactables/sky_canyon/propeller_spring.h"

#include "game/sa2/stage/interactables/techno_base/light_globe.h"
#include "game/sa2/stage/interactables/techno_base/light_bridge.h"
#include "game/sa2/stage/interactables/techno_base/arrow_platform.h"
#include "game/sa2/stage/interactables/techno_base/spike_platform.h"
#include "game/sa2/stage/interactables/techno_base/bounce_block.h"

#include "game/sa2/stage/interactables/egg_utopia/pole.h"
#include "game/sa2/stage/interactables/egg_utopia/flying_handle.h"
#include "game/sa2/stage/interactables/egg_utopia/gravity_toggle.h"
#include "game/sa2/stage/interactables/egg_utopia/cannon.h"
#include "game/sa2/stage/interactables/egg_utopia/iron_ball.h"
#include "game/sa2/stage/interactables/egg_utopia/speeding_platform.h"
#include "game/sa2/stage/interactables/egg_utopia/launcher.h"

#include "game/sa2/stage/interactables/note_particle.h"
#include "game/sa2/stage/interactables/105.h"
#include "game/sa2/stage/interactables/special_ring.h"
#include "game/sa2/stage/interactables/collect_rings_lap_trigger.h"
#include "game/sa2/stage/interactables/sky_canyon_init.h"

#include "game/sa2/stage/mystery_itembox.h"

#include "game/sa2/stage/enemies/kiki.h"
#include "game/sa2/stage/enemies/kura_kura.h"
#include "game/sa2/stage/enemies/flickey.h"
#include "game/sa2/stage/enemies/kubinaga.h"
#include "game/sa2/stage/enemies/hammerhead.h"
#include "game/sa2/stage/enemies/bullet_buzzer.h"
#include "game/sa2/stage/enemies/circus.h"
#include "game/sa2/stage/enemies/yado.h"
#include "game/sa2/stage/enemies/pen.h"
#include "game/sa2/stage/enemies/gohla.h"
#include "game/sa2/stage/enemies/bell.h"
#include "game/sa2/stage/enemies/straw.h"
#include "game/sa2/stage/enemies/kyura.h"
#include "game/sa2/stage/enemies/balloon.h"
#include "game/sa2/stage/enemies/mouse.h"
#include "game/sa2/stage/enemies/koura.h"
#include "game/sa2/stage/enemies/madillo.h"
#include "game/sa2/stage/enemies/piko_piko.h"
#include "game/sa2/stage/enemies/geji_geji.h"
#include "game/sa2/stage/enemies/star.h"
#include "game/sa2/stage/enemies/mon.h"
#include "game/sa2/stage/enemies/buzzer.h"
#include "game/sa2/stage/enemies/spinner.h"

#include "game/sa2/assets/compressed/entities.h"

#include "constants/sa2/zones.h"
#include "constants/sa2/songs.h"
#endif

#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
#include "game/interactables/blue_red_button.h"
#endif

#define DEFEAT_SCORE_TIER_COUNT          5
#define REGION_OFFSET_LOOKUP(p, hrc, rx, ry) (*((u32 *)((((u8 *)(p)) + (((hrc) * (ry)) * (sizeof(u32)))) + ((rx) * (sizeof(u32))))))

typedef struct TaskNode *(*StageTaskFactory)(void);
typedef void (*MapEntitySpawner)(EntityPlacement *, u16, u16, u8);

typedef struct SpawnBounds {
    CameraPosInt boundLeft, boundTop;
    CameraPosInt boundRight, boundBottom;
} SpawnBounds;

#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)
typedef struct SpawnScanState {
    /* 0x00 */ u16 regionColumn;
    /* 0x02 */ u16 regionRow;
    /* 0x04 */ u32 columnCount; // number of regions of current map on X-axis
    /* 0x08 */ u32 rowCount; // number of regions of current map on Y-axis
    /* 0x0C */ EntityPlacement *entryA;
    /* 0x10 */ EntityPlacement *entryB;
    /* 0x14 */ EntityPlacementIndexed *entryC;
    /* 0x18 */ s32 entityOrdinal;
    /* 0x1C */ s32 worldX;
    /* 0x20 */ s32 worldY;
    /* 0x24 */ SpawnBounds spawnRangeA;
    /* 0x34 */ SpawnBounds spawnRangeB;

    // NOTE: These point to an offset table in the respective entity data.
    //       The offsets point to each camera region's entities block.
    //       The table size is defined by the decompressed entity data.
    //
    // TODO: Add reference to and improve this explanation!
    /* 0x44 */ u32 *enemyOffsets;
    /* 0x48 */ u32 *gimmickOffsets; // aka "gimmicks"
    /* 0x4C */ u32 *itemOffsets;
} SpawnScanState; /* 0x50 */

// Items
extern void ItemBox_Create(EntityPlacementIndexed *, u16, u16, u8);

// Enemies
extern void Spinner_Create(EntityPlacement *, u16, u16, u8);
extern void Akatento_Create(EntityPlacement *, u16, u16, u8);
extern void Aotento_Create(EntityPlacement *, u16, u16, u8);
extern void Condor_Create(EntityPlacement *, u16, u16, u8);
extern void GekoGeko_Create(EntityPlacement *, u16, u16, u8);
extern void Buzzer_Create(EntityPlacement *, u16, u16, u8);
extern void Minimole_Create(EntityPlacement *, u16, u16, u8);
extern void Ape_CreateSwingRight(EntityPlacement *, u16, u16, u8);
extern void Ape_CreateSwingLeft(EntityPlacement *, u16, u16, u8);
extern void Takkon_Create(EntityPlacement *, u16, u16, u8);
extern void Jousun_CreateFacingRight(EntityPlacement *, u16, u16, u8);
extern void Jousun_CreateFacingLeft(EntityPlacement *, u16, u16, u8);
extern void Uutsubo_CreateFacingLeft(EntityPlacement *, u16, u16, u8);
extern void Uutsubo_CreateFacingRight(EntityPlacement *, u16, u16, u8);
extern void Uutsubo_CreateFacingUp(EntityPlacement *, u16, u16, u8);
extern void Uutsubo_CreateFacingDown(EntityPlacement *, u16, u16, u8);
extern void Guard_Create(EntityPlacement *, u16, u16, u8);
extern void Juggling_Create(EntityPlacement *, u16, u16, u8);
extern void GaoGao_Create(EntityPlacement *, u16, u16, u8);
extern void BuBu_Create(EntityPlacement *, u16, u16, u8);
extern void Ginpe_Create(EntityPlacement *, u16, u16, u8);
extern void Yadokk_Create(EntityPlacement *, u16, u16, u8);
extern void Yukigasen_CreateRight(EntityPlacement *, u16, u16, u8);
extern void Yukigasen_CreateLeft(EntityPlacement *, u16, u16, u8);
extern void Yukigasen_CreateRightHighCooldown(EntityPlacement *, u16, u16, u8);
extern void Yukigasen_CreateLeftHighCooldown(EntityPlacement *, u16, u16, u8);
extern void Hariisen_Create(EntityPlacement *, u16, u16, u8);
extern void Clam_Create(EntityPlacement *, u16, u16, u8);
extern void Kyacchaa_Create(EntityPlacement *, u16, u16, u8);
extern void Kamaki_Create(EntityPlacement *, u16, u16, u8);
extern void GuruGuru_Create(EntityPlacement *, u16, u16, u8);
extern void Marun_Create(EntityPlacement *, u16, u16, u8);
extern void Muukaden_CreateHorizontal(EntityPlacement *, u16, u16, u8);
extern void Muukaden_CreateVertical(EntityPlacement *, u16, u16, u8);

// Interactables / Gimmicks
void LayerToggle_CreateSwap(EntityPlacement *, u16, u16, u8);
void LayerToggle_CreateFront(EntityPlacement *, u16, u16, u8);
void LayerToggle_CreateBack(EntityPlacement *, u16, u16, u8);
void ZoneWarp_Create(EntityPlacement *, u16, u16, u8); // 003 - ActRing and ZoneWarp are 2 IAs
void Warp_Create(EntityPlacement *, u16, u16, u8); // 004
void Spring_CreateUp(EntityPlacement *, u16, u16, u8);
void Spring_CreateDown(EntityPlacement *, u16, u16, u8);
void Spring_CreateLeft(EntityPlacement *, u16, u16, u8);
void Spring_CreateRight(EntityPlacement *, u16, u16, u8);
void Spring_CreateUpLeft(EntityPlacement *, u16, u16, u8);
void Spring_CreateDownLeft(EntityPlacement *, u16, u16, u8);
void Spring_CreateUpRight(EntityPlacement *, u16, u16, u8);
void Spring_CreateDownRight(EntityPlacement *, u16, u16, u8);
void Spring_CreateSmallUpRight(EntityPlacement *, u16, u16, u8);
void Spring_CreateSmallUpLeft(EntityPlacement *, u16, u16, u8);
void NoWallZone_Create(EntityPlacement *, u16, u16, u8);
void MovingPlatform_CreateKind0Dir0(EntityPlacement *, u16, u16, u8);
void MovingPlatform_CreateKind0Dir1(EntityPlacement *, u16, u16, u8);
void MovingPlatform_CreateKind0Dir2(EntityPlacement *, u16, u16, u8);
void MovingPlatform_CreateKind0Dir3(EntityPlacement *, u16, u16, u8);
void MovingPlatform_CreateKind1Dir0(EntityPlacement *, u16, u16, u8);
void MovingPlatform_CreateKind1Dir1(EntityPlacement *, u16, u16, u8);
void MovingPlatform_CreateKind1Dir2(EntityPlacement *, u16, u16, u8);
void MovingPlatform_CreateKind1Dir3(EntityPlacement *, u16, u16, u8);
void MovingPlatform_CreateKind2Dir0(EntityPlacement *, u16, u16, u8);
void MovingPlatform_CreateKind2Dir1(EntityPlacement *, u16, u16, u8);
void MovingPlatform_CreateKind2Dir2(EntityPlacement *, u16, u16, u8);
void MovingPlatform_CreateKind2Dir3(EntityPlacement *, u16, u16, u8);
void Spikes_CreateUp(EntityPlacement *, u16, u16, u8); // 029
void Spikes_CreateDown(EntityPlacement *, u16, u16, u8); // 030
void Spikes_CreateLeft(EntityPlacement *, u16, u16, u8); // 031
void Spikes_CreateRight(EntityPlacement *, u16, u16, u8); // 032
void Spikes_CreateHidingUp(EntityPlacement *, u16, u16, u8); // 033
void Spikes_CreateHidingDown(EntityPlacement *, u16, u16, u8); // 034
void Booster_CreateDefault(EntityPlacement *, u16, u16, u8); // 035
void Booster_CreateTiltLeftSmall(EntityPlacement *, u16, u16, u8); // 036
void Booster_CreateTiltRightSmall(EntityPlacement *, u16, u16, u8); // 037
void Booster_CreateTiltLeftBig(EntityPlacement *, u16, u16, u8); // 038
void Booster_CreateTiltRightBig(EntityPlacement *, u16, u16, u8); // 039
void Booster_CreateWall(EntityPlacement *, u16, u16, u8); // 040
void Trampoline_CreateA(EntityPlacement *, u16, u16, u8);
void Trampoline_CreateB(EntityPlacement *, u16, u16, u8);
void Ramp_Create(EntityPlacement *, u16, u16, u8);
void RotatingHandle_Create(EntityPlacement *, u16, u16, u8);
void Lift_Create(EntityPlacement *, u16, u16, u8);
void ButtonSpring_CreateUp(EntityPlacement *, u16, u16, u8);
void ButtonSpring_CreateDown(EntityPlacement *, u16, u16, u8);
void ButtonSpring_CreateLeft(EntityPlacement *, u16, u16, u8);
void ButtonSpring_CreateRight(EntityPlacement *, u16, u16, u8);
void ButtonSpring_CreateUpLeft(EntityPlacement *, u16, u16, u8);
void ButtonSpring_CreateDownLeft(EntityPlacement *, u16, u16, u8);
void ButtonSpring_CreateUpRight(EntityPlacement *, u16, u16, u8);
void ButtonSpring_CreateDownRight(EntityPlacement *, u16, u16, u8);
void Checkpoint_Create(EntityPlacement *, u16, u16, u8);
void GoalRing_Create(EntityPlacement *, u16, u16, u8);
void BouncyBar_Create(EntityPlacement *, u16, u16, u8);
void BreakableWall_Create(EntityPlacement *, u16, u16, u8);
void DashRing_CreateKindA(EntityPlacement *, u16, u16, u8);
void DashRing_CreateKindB(EntityPlacement *, u16, u16, u8);
void BlankMarker_Create(EntityPlacement *, u16, u16, u8);
void RaisingWheel_Create(EntityPlacement *, u16, u16, u8);
void RaisingWheelPlatform_Create(EntityPlacement *, u16, u16, u8);
void Seesaw_Create(EntityPlacement *, u16, u16, u8);
void DecoRock_Create(EntityPlacement *, u16, u16, u8);
void FlatSpring_Create(EntityPlacement *, u16, u16, u8);
void Omochao_Create(EntityPlacement *, u16, u16, u8);
void ButtonPlatform_CreateKind0(EntityPlacement *, u16, u16, u8);
void ButtonPlatform_CreateKind3(EntityPlacement *, u16, u16, u8);
void PlatformCrumbling_CreateKind0(EntityPlacement *, u16, u16, u8);
void PlatformCrumbling_CreateKind3(EntityPlacement *, u16, u16, u8);
void GrindRail_CreateFull(EntityPlacement *, u16, u16, u8); // 072 Grind Rail
void GrindRailCutoff_Create(EntityPlacement *, u16, u16, u8);
void GrindRailLaunch_Create(EntityPlacement *, u16, u16, u8);
void BonusCapsule_Create(EntityPlacement *, u16, u16, u8);
void GrindRailCutoff_Create(EntityPlacement *, u16, u16, u8); // 076 Grind Rail
void GrindRail_CreateUpperLeft(EntityPlacement *, u16, u16, u8); // 077 Grind Rail
void GrindRail_CreateLowerLeft(EntityPlacement *, u16, u16, u8);
void GrindRail_CreateUpperRight(EntityPlacement *, u16, u16, u8); // 079 Grind Rail
void GrindRail_CreateLowerRight(EntityPlacement *, u16, u16, u8); // 080 Grind Rail
void CorkscrewZone_CreateExitRight(EntityPlacement *, u16, u16, u8);
void CorkscrewZone_CreateExitLeft(EntityPlacement *, u16, u16, u8);
void BonusGameUI_Create(EntityPlacement *, u16, u16, u8);
void SlowChaosLift_Create(EntityPlacement *, u16, u16, u8);
void ForcedSlideZone_Create(EntityPlacement *, u16, u16, u8);
void ForcedSlideZone_Create(EntityPlacement *, u16, u16, u8); // 086
void TriggerBossOrGoal_Create(EntityPlacement *, u16, u16, u8);
void AttachedPlatform_Create(EntityPlacement *, u16, u16, u8);
void WaterCannon_Create(EntityPlacement *, u16, u16, u8);
void DragZone_Create(EntityPlacement *, u16, u16, u8);
void AccordionSpring_Create(EntityPlacement *, u16, u16, u8);
void BungeeCord_Create(EntityPlacement *, u16, u16, u8);
void WaggleCoil_Create(EntityPlacement *, u16, u16, u8);
void Pole_Create(EntityPlacement *, u16, u16, u8);
void WaterfallResist_Create(EntityPlacement *, u16, u16, u8);
void ActRing_Create(EntityPlacement *, u16, u16, u8); // 096 - ActRing and ZoneWarp are 2 IAs
void SpecialSpring_Create(EntityPlacement *, u16, u16, u8);
void FactoryRing_Create(EntityPlacement *, u16, u16, u8);
void BonusUfo_Create(EntityPlacement *, u16, u16, u8);
void DeathCrusher_Create(EntityPlacement *, u16, u16, u8);
void PlatformOnPath_Create(EntityPlacement *, u16, u16, u8);
void PlatformPropelled_Create(EntityPlacement *, u16, u16, u8);
void PlatformTread_Create(EntityPlacement *, u16, u16, u8);
void Suction_Create(EntityPlacement *, u16, u16, u8);
void AirBubbles_Create(EntityPlacement *, u16, u16, u8);
void IceSpike_Create(EntityPlacement *, u16, u16, u8);
void PlatformSquare_Create(EntityPlacement *, u16, u16, u8);
void SunsetBridge_Create(EntityPlacement *, u16, u16, u8);
void PlatformSpiked_Create(EntityPlacement *, u16, u16, u8);
void SpringInABox_Create(EntityPlacement *, u16, u16, u8);
void Rocket_Create(EntityPlacement *, u16, u16, u8);
void FerrisWheel_Create(EntityPlacement *, u16, u16, u8);
void WindupBlock_Create(EntityPlacement *, u16, u16, u8);
void Minecart_Create(EntityPlacement *, u16, u16, u8);
void PandaCart_Create(EntityPlacement *, u16, u16, u8);
void WheelZone_Create(EntityPlacement *, u16, u16, u8);
void GravityZone_CreateToggleOnExit(EntityPlacement *, u16, u16, u8);
void GravityZone_CreateFlipped(EntityPlacement *, u16, u16, u8);
void GravityZone_CreateNormal(EntityPlacement *, u16, u16, u8);
void Gondola_Create(EntityPlacement *, u16, u16, u8); // In Chaos Angel
void Boulder_Create(EntityPlacement *, u16, u16, u8);
void UfoPlatform_Create(EntityPlacement *, u16, u16, u8);
void ClosingWall_Create(EntityPlacement *, u16, u16, u8);
void IceLauncher_Create(EntityPlacement *, u16, u16, u8);
void BlankSpriteMarker_CreateVariantA(EntityPlacement *, u16, u16, u8);
void BlankSpriteMarker_CreateVariantB(EntityPlacement *, u16, u16, u8);
void IceSlideEntry_Create(EntityPlacement *, u16, u16, u8);
void IceSlideExit_Create(EntityPlacement *, u16, u16, u8);
void ToyBalloon_CreateType0(EntityPlacement *, u16, u16, u8);
void ToyBalloon_CreateType1(EntityPlacement *, u16, u16, u8);
void Pendulum_Create(EntityPlacement *, u16, u16, u8);
void SpringPlatform_CreateA(EntityPlacement *, u16, u16, u8);
void SpringPlatform_CreateB(EntityPlacement *, u16, u16, u8);
void BarSlide_Create(EntityPlacement *, u16, u16, u8);
void BarSpin_Create(EntityPlacement *, u16, u16, u8);
void MazeEnter_Create(EntityPlacement *, u16, u16, u8);
void MazeCorner_Create(EntityPlacement *, u16, u16, u8);
void MazeExit_Create(EntityPlacement *, u16, u16, u8);
void PlatformChaosAngel_Create(EntityPlacement *, u16, u16, u8);
void Chao_CreateInStage(EntityPlacement *, u16, u16, u8);
void SpecialKey_Create(EntityPlacement *, u16, u16, u8);
void FinalZoneRing_Create(EntityPlacement *, u16, u16, u8);
void Chao_CreateInPlayground(EntityPlacement *, u16, u16, u8);
void EmeraldInPlayground_Create(EntityPlacement *, u16, u16, u8);
void MpItemBox_Create(EntityPlacement *, u16, u16, u8);
void MpChao_Create(EntityPlacement *, u16, u16, u8);
const MapEntitySpawner kEntitiesManagerEnemySpawners[] = {
    /* 000 */ Spinner_Create,
    /* 001 */ Akatento_Create,
    /* 002 */ Aotento_Create,
    /* 003 */ Condor_Create,
    /* 004 */ GekoGeko_Create,
    /* 005 */ Buzzer_Create,
    /* 006 */ Minimole_Create,
    /* 007 */ Ape_CreateSwingRight,
    /* 008 */ Ape_CreateSwingLeft,
    /* 009 */ Takkon_Create,
    /* 010 */ Jousun_CreateFacingRight,
    /* 011 */ Jousun_CreateFacingLeft,
    /* 012 */ Uutsubo_CreateFacingLeft,
    /* 013 */ Uutsubo_CreateFacingRight,
    /* 014 */ Uutsubo_CreateFacingUp,
    /* 015 */ Uutsubo_CreateFacingDown,
    /* 016 */ Guard_Create,
    /* 017 */ Juggling_Create,
    /* 018 */ GaoGao_Create,
    /* 019 */ BuBu_Create,
    /* 020 */ Ginpe_Create,
    /* 021 */ Yadokk_Create,
    /* 022 */ Yukigasen_CreateRight,
    /* 023 */ Yukigasen_CreateLeft,
    /* 024 */ Yukigasen_CreateRightHighCooldown,
    /* 025 */ Yukigasen_CreateLeftHighCooldown,
    /* 026 */ Hariisen_Create,
    /* 027 */ Clam_Create,
    /* 028 */ Kyacchaa_Create,
    /* 029 */ Kamaki_Create,
    /* 030 */ GuruGuru_Create,
    /* 031 */ Marun_Create,
    /* 032 */ Muukaden_CreateHorizontal,
    /* 033 */ Muukaden_CreateVertical,
};

const u8 kEntitiesManagerEasyOmittedEnemyByZone[] = { 3, 5, 9, 17, 26, 30, 31, 255, 255 };

const MapEntitySpawner kEntitiesManagerGimmickSpawners[] = {
    /* 000 */ LayerToggle_CreateSwap,
    /* 001 */ LayerToggle_CreateFront,
    /* 002 */ LayerToggle_CreateBack,
    /* 003 */ ZoneWarp_Create,
    /* 004 */ Warp_Create,
    /* 005 */ Spring_CreateUp,
    /* 006 */ Spring_CreateDown,
    /* 007 */ Spring_CreateLeft,
    /* 008 */ Spring_CreateRight,
    /* 009 */ Spring_CreateUpLeft,
    /* 010 */ Spring_CreateDownLeft,
    /* 011 */ Spring_CreateUpRight,
    /* 012 */ Spring_CreateDownRight,
    /* 013 */ Spring_CreateSmallUpRight,
    /* 014 */ Spring_CreateSmallUpLeft,
    /* 015 */ NoWallZone_Create,
    /* 016 */ MovingPlatform_CreateKind0Dir0,
    /* 017 */ MovingPlatform_CreateKind0Dir1,
    /* 018 */ MovingPlatform_CreateKind0Dir2,
    /* 019 */ MovingPlatform_CreateKind0Dir3,
    /* 020 */ MovingPlatform_CreateKind1Dir0,
    /* 021 */ MovingPlatform_CreateKind1Dir1,
    /* 022 */ MovingPlatform_CreateKind1Dir2,
    /* 023 */ MovingPlatform_CreateKind1Dir3,
    /* 024 */ MovingPlatform_CreateKind2Dir0,
    /* 025 */ MovingPlatform_CreateKind2Dir1,
    /* 026 */ MovingPlatform_CreateKind2Dir2,
    /* 027 */ MovingPlatform_CreateKind2Dir3,
    /* 028 */ BlueRedButton_CreateBlue,
    /* 029 */ Spikes_CreateUp,
    /* 030 */ Spikes_CreateDown,
    /* 031 */ Spikes_CreateLeft,
    /* 032 */ Spikes_CreateRight,
    /* 033 */ Spikes_CreateHidingUp,
    /* 034 */ Spikes_CreateHidingDown,
    /* 035 */ Booster_CreateDefault,
    /* 036 */ Booster_CreateTiltLeftSmall,
    /* 037 */ Booster_CreateTiltRightSmall,
    /* 038 */ Booster_CreateTiltLeftBig,
    /* 039 */ Booster_CreateTiltRightBig,
    /* 040 */ Booster_CreateWall,
    /* 041 */ Trampoline_CreateA,
    /* 042 */ Trampoline_CreateB,
    /* 043 */ Ramp_Create,
    /* 044 */ RotatingHandle_Create,
    /* 045 */ Lift_Create,
    /* 046 */ ButtonSpring_CreateUp,
    /* 047 */ ButtonSpring_CreateDown,
    /* 048 */ ButtonSpring_CreateLeft,
    /* 049 */ ButtonSpring_CreateRight,
    /* 050 */ ButtonSpring_CreateUpLeft,
    /* 051 */ ButtonSpring_CreateDownLeft,
    /* 052 */ ButtonSpring_CreateUpRight,
    /* 053 */ ButtonSpring_CreateDownRight,
    /* 054 */ Checkpoint_Create,
    /* 055 */ GoalRing_Create,
    /* 056 */ BouncyBar_Create,
    /* 057 */ BreakableWall_Create,
    /* 058 */ DashRing_CreateKindA,
    /* 059 */ DashRing_CreateKindB,
    /* 060 */ BlankMarker_Create,
    /* 061 */ RaisingWheel_Create,
    /* 062 */ RaisingWheelPlatform_Create,
    /* 063 */ Seesaw_Create,
    /* 064 */ DecoRock_Create,
    /* 065 */ FlatSpring_Create,
    /* 066 */ Omochao_Create,
    /* 067 */ ButtonPlatform_CreateKind0,
    /* 068 */ ButtonPlatform_CreateKind3,
    /* 069 */ PlatformCrumbling_CreateKind0,
    /* 070 */ PlatformCrumbling_CreateKind3,
    /* 071 */ BlueRedButton_CreateRed,
    /* 072 */ GrindRail_CreateFull,
    /* 073 */ GrindRailCutoff_Create,
    /* 074 */ GrindRailLaunch_Create,
    /* 075 */ BonusCapsule_Create,
    /* 076 */ GrindRailCutoff_Create,
    /* 077 */ GrindRail_CreateUpperLeft,
    /* 078 */ GrindRail_CreateLowerLeft,
    /* 079 */ GrindRail_CreateUpperRight,
    /* 080 */ GrindRail_CreateLowerRight,
    /* 081 */ CorkscrewZone_CreateExitRight,
    /* 082 */ CorkscrewZone_CreateExitLeft,
    /* 083 */ BonusGameUI_Create,
    /* 084 */ SlowChaosLift_Create,
    /* 085 */ ForcedSlideZone_Create,
    /* 086 */ ForcedSlideZone_Create,
    /* 087 */ TriggerBossOrGoal_Create,
    /* 088 */ AttachedPlatform_Create,
    /* 089 */ WaterCannon_Create,
    /* 090 */ DragZone_Create,
    /* 091 */ AccordionSpring_Create,
    /* 092 */ BungeeCord_Create,
    /* 093 */ WaggleCoil_Create,
    /* 094 */ Pole_Create,
    /* 095 */ WaterfallResist_Create,
    /* 096 */ ActRing_Create,
    /* 097 */ SpecialSpring_Create,
    /* 098 */ FactoryRing_Create,
    /* 099 */ BonusUfo_Create,
    /* 100 */ DeathCrusher_Create,
    /* 101 */ PlatformOnPath_Create,
    /* 102 */ PlatformPropelled_Create,
    /* 103 */ PlatformTread_Create,
    /* 104 */ Suction_Create,
    /* 105 */ AirBubbles_Create,
    /* 106 */ IceSpike_Create,
    /* 107 */ PlatformSquare_Create,
    /* 108 */ SunsetBridge_Create,
    /* 109 */ PlatformSpiked_Create,
    /* 110 */ SpringInABox_Create,
    /* 111 */ Rocket_Create,
    /* 112 */ FerrisWheel_Create,
    /* 113 */ WindupBlock_Create,
    /* 114 */ Minecart_Create,
    /* 115 */ PandaCart_Create,
    /* 116 */ WheelZone_Create,
    /* 117 */ GravityZone_CreateToggleOnExit,
    /* 118 */ GravityZone_CreateFlipped,
    /* 119 */ GravityZone_CreateNormal,
    /* 120 */ Gondola_Create,
    /* 121 */ Boulder_Create,
    /* 122 */ UfoPlatform_Create,
    /* 123 */ ClosingWall_Create,
    /* 124 */ IceLauncher_Create,
    /* 125 */ BlankSpriteMarker_CreateVariantA,
    /* 126 */ BlankSpriteMarker_CreateVariantB,
    /* 127 */ IceSlideEntry_Create,
    /* 128 */ IceSlideExit_Create,
    /* 129 */ ToyBalloon_CreateType0,
    /* 130 */ ToyBalloon_CreateType1,
    /* 131 */ Pendulum_Create,
    /* 132 */ SpringPlatform_CreateA,
    /* 133 */ SpringPlatform_CreateB,
    /* 134 */ BarSlide_Create,
    /* 135 */ BarSpin_Create,
    /* 136 */ MazeEnter_Create,
    /* 137 */ MazeCorner_Create,
    /* 138 */ MazeExit_Create,
    /* 139 */ PlatformChaosAngel_Create,
    /* 140 */ Chao_CreateInStage,
    /* 141 */ SpecialKey_Create,
    /* 142 */ FinalZoneRing_Create,
    /* 143 */ Chao_CreateInPlayground,
    /* 144 */ EmeraldInPlayground_Create,
};

const MapEntitySpawner kEntitiesManagerGimmickSpawnersVs[] = {
    /* 000 */ LayerToggle_CreateSwap,
    /* 001 */ LayerToggle_CreateFront,
    /* 002 */ LayerToggle_CreateBack,
    /* 003 */ NoWallZone_Create,
    /* 004 */ Spring_CreateUp,
    /* 005 */ Spring_CreateLeft,
    /* 006 */ Spring_CreateRight,
    /* 007 */ Spring_CreateSmallUpRight,
    /* 008 */ MovingPlatform_CreateKind0Dir0,
    /* 009 */ MovingPlatform_CreateKind0Dir3,
    /* 010 */ MovingPlatform_CreateKind1Dir0,
    /* 011 */ MovingPlatform_CreateKind1Dir3,
    /* 012 */ Ramp_Create,
    /* 013 */ Spikes_CreateUp,
    /* 014 */ Booster_CreateDefault,
    /* 015 */ GrindRail_CreateFull,
    /* 016 */ GrindRailCutoff_Create,
    /* 017 */ GrindRailLaunch_Create,
    /* 018 */ GrindRailCutoff_Create,
    /* 019 */ GrindRail_CreateUpperLeft,
    /* 020 */ GrindRail_CreateLowerLeft,
    /* 021 */ GrindRail_CreateUpperRight,
    /* 022 */ GrindRail_CreateLowerRight,
    /* 023 */ MpItemBox_Create,
    /* 024 */ MpChao_Create,
};

void EntitiesManager_TaskStreamEntities(void);
void EntitiesManager_LoadInteractableBlock(u16 useRange2, SpawnScanState *es);
void EntitiesManager_LoadEnemyBlock(u16 useRange2, SpawnScanState *es);
void EntitiesManager_LoadItemBlock(u16 useRange2, SpawnScanState *es);
void EntitiesManager_LoadInteractableBlockSinglePak(u16 useRange2, SpawnScanState *es);
void EntitiesManager_SpawnRegionEntities(void);

extern const RunLengthBlob *const kEntitiesInteractablePlacementsByLevel[LEVEL_ID_COUNT];
extern const RunLengthBlob *const kEntitiesItemBoxPlacementsByLevel[LEVEL_ID_COUNT];
extern const RunLengthBlob *const kEntitiesEnemyPlacementsByLevel[LEVEL_ID_COUNT];
extern const RunLengthBlob kEntitiesManagerSinglePakLayout[];
extern const u8 gEntitiesManagerDecompBuf[];
#endif // (GAME_TITLE_ACTIVE == GAME_TITLE_SA3)

#if 0
#ifndef COLLECT_RINGS_ROM
static void TaskDestructor_EntitiesManager(struct TaskNode *);

const RunLengthBlob *const kEntitiesInteractablePlacementsByLevel[LEVEL_ID_COUNT] = {
    (void *)&zone1_act1_interactables,
    (void *)&zone1_act2_interactables,
    (void *)&zone1_boss_interactables,
    (void *)&zone1_act2_interactables,

    (void *)&zone2_act1_interactables,
    (void *)&zone2_act2_interactables,
    (void *)&zone2_boss_interactables,
    (void *)&zone2_act2_interactables,

    (void *)&zone3_act1_interactables,
    (void *)&zone3_act2_interactables,
    (void *)&zone3_boss_interactables,
    (void *)&zone3_act2_interactables,

    (void *)&zone4_act1_interactables,
    (void *)&zone4_act2_interactables,
    (void *)&zone4_boss_interactables,
    (void *)&zone4_act2_interactables,

    (void *)&zone5_act1_interactables,
    (void *)&zone5_act2_interactables,
    (void *)&zone5_boss_interactables,
    (void *)&zone5_act2_interactables,

    (void *)&zone6_act1_interactables,
    (void *)&zone6_act2_interactables,
    (void *)&zone6_boss_interactables,
    (void *)&zone6_act2_interactables,

    (void *)&zone7_act1_interactables,
    (void *)&zone7_act2_interactables,
    (void *)&zone7_boss_interactables,
    (void *)&zone7_act2_interactables,

    (void *)&zone8_act1_interactables,
    (void *)&zone8_act2_interactables,
    (void *)&zone8_boss_interactables,
    NULL,
    NULL,
    NULL,
};

const RunLengthBlob *const kEntitiesItemBoxPlacementsByLevel[] = {
    (void *)&zone1_act1_itemboxes,
    (void *)&zone1_act2_itemboxes,
    (void *)&zone1_boss_itemboxes,
    (void *)&zone1_act2_itemboxes,

    (void *)&zone2_act1_itemboxes,
    (void *)&zone2_act2_itemboxes,
    (void *)&zone2_boss_itemboxes,
    (void *)&zone2_act2_itemboxes,

    (void *)&zone3_act1_itemboxes,
    (void *)&zone3_act2_itemboxes,
    (void *)&zone3_boss_itemboxes,
    (void *)&zone3_act2_itemboxes,

    (void *)&zone4_act1_itemboxes,
    (void *)&zone4_act2_itemboxes,
    (void *)&zone4_boss_itemboxes,
    (void *)&zone4_act2_itemboxes,

    (void *)&zone5_act1_itemboxes,
    (void *)&zone5_act2_itemboxes,
    (void *)&zone5_boss_itemboxes,
    (void *)&zone5_act2_itemboxes,

    (void *)&zone6_act1_itemboxes,
    (void *)&zone6_act2_itemboxes,
    (void *)&zone6_boss_itemboxes,
    (void *)&zone6_act2_itemboxes,

    (void *)&zone7_act1_itemboxes,
    (void *)&zone7_act2_itemboxes,
    (void *)&zone7_boss_itemboxes,
    (void *)&zone7_act2_itemboxes,

    (void *)&zone8_act1_itemboxes,
    (void *)&zone8_act2_itemboxes,
    (void *)&zone8_boss_itemboxes,
    NULL,
    NULL,
    NULL,
};
const RunLengthBlob *const kEntitiesEnemyPlacementsByLevel[] = {
    (void *)&zone1_act1_enemies,
    (void *)&zone1_act2_enemies,
    (void *)&zone1_boss_enemies,
    (void *)&zone1_act2_enemies,

    (void *)&zone2_act1_enemies,
    (void *)&zone2_act2_enemies,
    (void *)&zone2_boss_enemies,
    (void *)&zone2_act2_enemies,

    (void *)&zone3_act1_enemies,
    (void *)&zone3_act2_enemies,
    (void *)&zone3_boss_enemies,
    (void *)&zone3_act2_enemies,

    (void *)&zone4_act1_enemies,
    (void *)&zone4_act2_enemies,
    (void *)&zone4_boss_enemies,
    (void *)&zone4_act2_enemies,

    (void *)&zone5_act1_enemies,
    (void *)&zone5_act2_enemies,
    (void *)&zone5_boss_enemies,
    (void *)&zone5_act2_enemies,

    (void *)&zone6_act1_enemies,
    (void *)&zone6_act2_enemies,
    (void *)&zone6_boss_enemies,
    (void *)&zone6_act2_enemies,

    (void *)&zone7_act1_enemies,
    (void *)&zone7_act2_enemies,
    (void *)&zone7_boss_enemies,
    (void *)&zone7_act2_enemies,

    (void *)&zone8_act1_enemies,
    (void *)&zone8_act2_enemies,
    (void *)&zone8_boss_enemies,
    NULL,
    NULL,
    NULL,
};

const MapEntitySpawner kEntitiesManagerGimmickSpawners[] = {
    CreateEntity_Toggle_PlayerLayer,
    CreateEntity_Toggle_PlayerLayer,
    MovingPlatform_Create,
    CreateEntity_Spring_Normal_Up,
    CreateEntity_Spring_Normal_Down,
    CreateEntity_Spring_Normal_Right,
    CreateEntity_Spring_Normal_Left,
    CreateEntity_Spring_Big_UpLeft,
    CreateEntity_Spring_Big_UpRight,
    CreateEntity_Spring_Big_DownRight,
    CreateEntity_Spring_Big_DownLeft,
    Spring_CreateSmallUpRight,
    Spring_CreateSmallUpLeft,
    CreateEntity_PlatformThin,
    CreateEntity_Decoration,
    Ramp_Create,
    Booster_Create,
    CreateEntity_InclineRamp,
    CreateEntity_BouncySpring,
    PlatformCrumbling_Create,
    RotatingHandle_Create,
    CreateEntity_GappedLoop_Start,
    CreateEntity_GappedLoop_End,
    Spikes_CreateUp,
    Spikes_CreateDown,
    CreateEntity_Spikes_LeftRight,
    CreateEntity_Spikes_LeftRight,
    Spikes_CreateHidingUp,
    Spikes_CreateHidingDown,
    CreateEntity_Corkscrew_Start,
    CreateEntity_Corkscrew_End,
    BouncyBar_Create,
    CreateEntity_GrindRail_Start,
    CreateEntity_GrindRail_StartAir,
    CreateEntity_GrindRail_EndGround,
    CreateEntity_GrindRail_End_ForcedJump,
    CreateEntity_GrindRail_EndAlternate,
    CreateEntity_GrindRail_EndAir,
    CreateEntity_GrindRail_EndGround_Left,
    CreateEntity_GrindRail_EndAir_Left,
    CreateEntity_Corkscrew3D_Start,
    CreateEntity_Corkscrew3D_End,
    CreateEntity_StageGoal,
    Checkpoint_Create,
    CreateEntity_CeilingSlope,
    CreateEntity_Toggle_Checkpoint,
    CreateEntity_Toggle_StageGoal,
    CreateEntity_WindUpStick,
    CreateEntity_HookRail_Unused,
    CreateEntity_HookRail_Start,
    CreateEntity_HookRail_End,
    CreateEntity_Windmill,
    CreateEntity_TurnAroundBar,
    CreateEntity_Crane,
    CreateEntity_DashRing,
    CreateEntity_FloatingSpring_Up,
    CreateEntity_NoteSphere,
    CreateEntity_NoteBlock,
    CreateEntity_Chord,
    CreateEntity_Keyboard_Vertical,
    CreateEntity_Keyboard_Horizontal_PushLeft,
    CreateEntity_Keyboard_Horizontal_PushRight,
    CreateEntity_GermanFlute,
    CreateEntity_FrenchHorn_Entry,
    CreateEntity_PipeInstrument_Entry,
    CreateEntity_SlowingSnow,
    CreateEntity_FunnelSphere,
    CreateEntity_HalfPipe_End,
    CreateEntity_HalfPipe_Start,
    CreateEntity_BigSnowball,
    CreateEntity_BounceBlock,
    CreateEntity_CeilingSlope,
    CreateEntity_Pipe_Start,
    CreateEntity_Pipe_End,
    CreateEntity_LightBridge,
    CreateEntity_ArrowPlatform_Left,
    CreateEntity_ArrowPlatform_Right,
    CreateEntity_ArrowPlatform_Up,
    CreateEntity_SpikePlatform,
    CreateEntity_FallingPlatform,
    CreateEntity_LightGlobe,
    CreateEntity_Platform_Square,
    CreateEntity_Propeller,
    CreateEntity_SlidyIce,
    CreateEntity_SmallWindmill,
    CreateEntity_PropellerSpring,
    CreateEntity_Whirlwind_A,
    CreateEntity_Fan_Left,
    CreateEntity_Fan_Right,
    CreateEntity_Fan_Left_Periodic,
    CreateEntity_Fan_Right_Periodic,
    CreateEntity_Launcher_Left_GDown,
    CreateEntity_Launcher_Right_GDown,
    CreateEntity_Cannon,
    Pole_Create,
    CreateEntity_IronBall,
    CreateEntity_FlyingHandle,
    CreateEntity_SpeedingPlatform,
    CreateEntity_Toggle_Gravity__Down,
    CreateEntity_Toggle_Gravity__Up,
    CreateEntity_Toggle_Gravity__Toggle,
    CreateEntity_Launcher_Left_GUp,
    CreateEntity_Launcher_Right_GUp,
    CreateEntity_SpecialRing,
    CreateEntity_Whirlwind_B,
    CreateEntity_Interactable105,
};

const MapEntitySpawner kEntitiesManagerEnemySpawners[] = {
    CreateEntity_Mon,      CreateEntity_Kiki,     Buzzer_Create,       CreateEntity_Gohla,      CreateEntity_KuraKura,
    CreateEntity_Kubinaga, CreateEntity_PikoPiko, CreateEntity_Bell,         CreateEntity_Yado,       CreateEntity_Circus,
    CreateEntity_Koura,    CreateEntity_Madillo,  CreateEntity_Straw,        CreateEntity_Hammerhead, Spinner_Create,
    CreateEntity_Mouse,    CreateEntity_Pen,      CreateEntity_GejiGeji,     CreateEntity_Balloon,    CreateEntity_Flickey,
    CreateEntity_Kyura,    CreateEntity_Star,     CreateEntity_BulletBuzzer,
};

const u16 enemyDefeatScores[DEFEAT_SCORE_TIER_COUNT] = {
    100, 200, 400, 800, 1000,
};
#endif

const MapEntitySpawner gSpriteInits_CollectRingsInteractables[] = {
    CreateEntity_Toggle_PlayerLayer,
    CreateEntity_Toggle_PlayerLayer,
    CreateEntity_Spring_Normal_Up,
    CreateEntity_Spring_Normal_Down,
    CreateEntity_Spring_Normal_Right,
    CreateEntity_Spring_Normal_Left,
    CreateEntity_Spring_Big_UpLeft,
    CreateEntity_Spring_Big_UpRight,
    CreateEntity_Spring_Big_DownLeft,
    CreateEntity_Spring_Big_DownRight,
    Spring_CreateSmallUpLeft,
    Spring_CreateSmallUpRight,
    Ramp_Create,
    Spikes_CreateUp,
    Spikes_CreateUp,
    Spikes_CreateUp,
    Spikes_CreateUp,
    Spikes_CreateUp,
    Spikes_CreateUp,
    CreateEntity_GrindRail_Start,
    CreateEntity_GrindRail_StartAir,
    CreateEntity_GrindRail_EndGround,
    CreateEntity_GrindRail_End_ForcedJump,
    CreateEntity_GrindRail_EndAlternate,
    CreateEntity_GrindRail_EndAir,
    CreateEntity_GrindRail_EndGround_Left,
    CreateEntity_GrindRail_EndAir_Left,
    CreateEntity_MysteryItemBox,
    CreateEntity_CollectRingsLapTrigger,
};
#endif

#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA2) && !defined(COLLECT_RINGS_ROM)
const StageTaskFactory gSpriteTileInits_PreStageEntry[] = {
    NULL,        NULL,        NULL, NULL, // Leaf Forest
    NULL,        NULL,        NULL, NULL, // Hot Crater
    NULL,        NULL,        NULL, NULL, // Music Plant
    NULL,        NULL,        NULL, NULL, // Ice Paradise
    sub_80807CC, sub_80807CC, NULL, NULL, // Sky Canyon
    NULL,        NULL,        NULL, NULL, // Techno Base
    NULL,        NULL,        NULL, NULL, // Egg Utopia
    NULL,        NULL,        NULL, NULL, // Final ZONE_LOOP_VAR
    NULL,        NULL,
};
#endif

#ifndef COLLECT_RINGS_ROM
void EntitiesManager_Spawn(void)
{
    void *decompBuf;
    struct TaskNode *t;
    EntitiesStreamState *em;
#if (GAME_TITLE_ACTIVE <= GAME_TITLE_SA2)
    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        t = Tasks_Spawn(EntitiesManager_TaskStreamEntities, sizeof(EntitiesStreamState), 0x2000, 0, TaskDestructor_EntitiesManager);
    } else
#endif
    {
        t = Tasks_Spawn(EntitiesManager_TaskStreamEntities, sizeof(EntitiesStreamState), 0x2000, 0, NULL);
    }

    em = TASK_PAYLOAD(t);

    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        s16 level = ACTIVE_LEVEL_ID;
        decompBuf = EwramHeap_Acquire(kEntitiesInteractablePlacementsByLevel[level]->byteCount);
        RLUnCompWram(kEntitiesInteractablePlacementsByLevel[level], decompBuf);
        em->interactableMap = decompBuf;

        decompBuf = EwramHeap_Acquire(kEntitiesItemBoxPlacementsByLevel[level]->byteCount);
        RLUnCompWram(kEntitiesItemBoxPlacementsByLevel[level], decompBuf);
        em->itemMap = decompBuf;

        decompBuf = EwramHeap_Acquire(kEntitiesEnemyPlacementsByLevel[level]->byteCount);
        RLUnCompWram(kEntitiesEnemyPlacementsByLevel[level], decompBuf);
        em->enemyMap = decompBuf;

        em->setupTask = NULL;

#if (GAME_TITLE_ACTIVE == GAME_TITLE_SA2)
        if (gSpriteTileInits_PreStageEntry[level]) {
            em->preInit = gSpriteTileInits_PreStageEntry[level]();
        }
#endif
    } else {
        void *src;
#if (GAME_TITLE_ACTIVE <= GAME_TITLE_SA2)
        // TODO: Make this gEntitiesManagerDecompBuf in SA1/SA2!
        decompBuf = (void *)EWRAM_START + 0x3F000;
        src = *(void **)((void *)EWRAM_START + 0x3300C);
#else
        decompBuf = (void *)gEntitiesManagerDecompBuf;
        src = (void *)kEntitiesManagerSinglePakLayout;
#endif
        RLUnCompWram(src, decompBuf);
        em->interactableMap = decompBuf;
    }

    em->lastCamX = gCameraState.x;
    em->lastCamY = gCameraState.y;
    em->needsFullSpawn = 1;
    ENTITIES_MANAGER_REF = t;
}
#endif

void EntitiesManager_TaskStreamEntities(void)
{

    if (!(0x1 & gStageData.stageStatusBits)) {
        EntitiesStreamState *em = TASK_PAYLOAD(gRunningTask);
        SpawnScanState es;

        if (em->needsFullSpawn == 0) {
            if (ABS(gCameraState.x - em->lastCamX) > 248) {
                EntitiesManager_SpawnRegionEntities();
                return;
            }

            if (ABS(gCameraState.y - em->lastCamY) > 208) {
                EntitiesManager_SpawnRegionEntities();
                return;
            }

            es.gimmickOffsets = (u32 *)em->interactableMap;
            es.enemyOffsets = (u32 *)em->enemyMap;
            es.itemOffsets = (u32 *)em->itemMap;
            if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
                es.enemyOffsets = (u32 *)em->enemyMap + 3;
                es.itemOffsets = (u32 *)em->itemMap + 3;
            }

            es.gimmickOffsets++;
            es.columnCount = (u16)*es.gimmickOffsets++;
            es.rowCount = (u16)*es.gimmickOffsets++;

            if (gCameraState.x > em->lastCamX) {
                es.spawnRangeA.boundLeft = em->lastCamX + (DISPLAY_WIDTH + 128);
                es.spawnRangeA.boundRight = gCameraState.x + (DISPLAY_WIDTH + 128);
            } else {
                es.spawnRangeA.boundLeft = gCameraState.x - 128;
                es.spawnRangeA.boundRight = em->lastCamX - 128;
            }
        }

        if (em->needsFullSpawn != 0) {
            EntitiesManager_SpawnRegionEntities();
        } else {
            es.spawnRangeA.boundTop = gCameraState.y - 128;
            es.spawnRangeA.boundBottom = gCameraState.y + (DISPLAY_HEIGHT + 128);
            if (gCameraState.y > em->lastCamY) {
                es.spawnRangeB.boundTop = em->lastCamY + (DISPLAY_HEIGHT + 128);
                es.spawnRangeB.boundBottom = gCameraState.y + (DISPLAY_HEIGHT + 128);
            } else {
                es.spawnRangeB.boundTop = gCameraState.y - 128;
                es.spawnRangeB.boundBottom = em->lastCamY - 128;
            }
            es.spawnRangeB.boundLeft = gCameraState.x - 128;
            es.spawnRangeB.boundRight = gCameraState.x + (DISPLAY_WIDTH + 128);
            if (es.spawnRangeA.boundLeft < 0) {
                es.spawnRangeA.boundLeft = 0;
            }
            if (es.spawnRangeA.boundTop < 0) {
                es.spawnRangeA.boundTop = 0;
            }
            if (es.spawnRangeA.boundRight < 0) {
                es.spawnRangeA.boundRight = 0;
            }
            if (es.spawnRangeA.boundBottom < 0) {
                es.spawnRangeA.boundBottom = 0;
            }
            if ((unsigned)es.spawnRangeA.boundLeft >= (es.columnCount << 8)) {
                es.spawnRangeA.boundLeft = (es.columnCount << 8) - 1;
            }
            if ((unsigned)es.spawnRangeA.boundTop >= (es.rowCount << 8)) {
                es.spawnRangeA.boundTop = (es.rowCount << 8) - 1;
            }
            if ((unsigned)es.spawnRangeA.boundRight >= (es.columnCount << 8)) {
                es.spawnRangeA.boundRight = (es.columnCount << 8) - 1;
            }
            if ((unsigned)es.spawnRangeA.boundBottom >= (es.rowCount << 8)) {
                es.spawnRangeA.boundBottom = (es.rowCount << 8) - 1;
            }

            if (es.spawnRangeB.boundLeft < 0) {
                es.spawnRangeB.boundLeft = 0;
            }
            if (es.spawnRangeB.boundTop < 0) {
                es.spawnRangeB.boundTop = 0;
            }
            if (es.spawnRangeB.boundRight < 0) {
                es.spawnRangeB.boundRight = 0;
            }
            if (es.spawnRangeB.boundBottom < 0) {
                es.spawnRangeB.boundBottom = 0;
            }
            if ((unsigned)es.spawnRangeB.boundLeft >= (es.columnCount << 8)) {
                es.spawnRangeB.boundLeft = (es.columnCount << 8) - 1;
            }
            if ((unsigned)es.spawnRangeB.boundTop >= (es.rowCount << 8)) {
                es.spawnRangeB.boundTop = (es.rowCount << 8) - 1;
            }
            if ((unsigned)es.spawnRangeB.boundRight >= (es.columnCount << 8)) {
                es.spawnRangeB.boundRight = (es.columnCount << 8) - 1;
            }
            if ((unsigned)es.spawnRangeB.boundBottom >= (es.rowCount << 8)) {
                es.spawnRangeB.boundBottom = (es.rowCount << 8) - 1;
            }
            if ((gCameraState.x != em->lastCamX) && (es.spawnRangeA.boundLeft != es.spawnRangeA.boundRight) && (es.spawnRangeA.boundTop != es.spawnRangeA.boundBottom)) {
                es.regionRow = (u16)I(es.spawnRangeA.boundTop);
                while ((Q(es.regionRow) < es.spawnRangeA.boundBottom) && (es.regionRow < es.rowCount)) {
                    es.regionColumn = (u16)I(es.spawnRangeA.boundLeft);
                    while ((Q(es.regionColumn) < es.spawnRangeA.boundRight) && (es.regionColumn < es.columnCount)) {
                        if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
                            EntitiesManager_LoadInteractableBlock(0, &es);
                            EntitiesManager_LoadEnemyBlock(0, &es);
                            EntitiesManager_LoadItemBlock(0, &es);
                        } else {
                            EntitiesManager_LoadInteractableBlockSinglePak(0, &es);
                        }
                        es.regionColumn++;
                    }
                    es.regionRow++;
                }
            }
            if ((gCameraState.y != em->lastCamY) && (es.spawnRangeB.boundTop != es.spawnRangeB.boundBottom) && (es.spawnRangeB.boundLeft != es.spawnRangeB.boundRight)) {
                es.regionRow = (u16)I(es.spawnRangeB.boundTop);
                while ((Q(es.regionRow) < es.spawnRangeB.boundBottom) && (es.regionRow < es.rowCount)) {
                    es.regionColumn = (u16)I(es.spawnRangeB.boundLeft);
                    while ((Q(es.regionColumn) < es.spawnRangeB.boundRight) && (es.regionColumn < es.columnCount)) {
                        if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
                            EntitiesManager_LoadInteractableBlock(1, &es);
                            EntitiesManager_LoadEnemyBlock(1, &es);
                            EntitiesManager_LoadItemBlock(1, &es);
                        } else {
                            EntitiesManager_LoadInteractableBlockSinglePak(1, &es);
                        }
                        es.regionColumn++;
                    }
                    es.regionRow++;
                }
            }
            em->lastCamX = gCameraState.x;
            em->lastCamY = gCameraState.y;
        }
    }
}

void EntitiesManager_SpawnRegionEntities()
{
    SpawnScanState es;

    if (!(1 & gStageData.stageStatusBits)) {
        EntitiesStreamState *em = TASK_PAYLOAD(gRunningTask);
        es.gimmickOffsets = (u32 *)em->interactableMap;
        es.enemyOffsets = (u32 *)em->enemyMap;
        if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
            es.enemyOffsets = (u32 *)em->enemyMap + 3;
            es.itemOffsets = (u32 *)em->itemMap + 3;
        }

        es.gimmickOffsets++;
        es.columnCount = (u16)*es.gimmickOffsets++;
        es.rowCount = (u16)*es.gimmickOffsets++;

        es.spawnRangeB.boundLeft = gCameraState.x - 128;
        es.spawnRangeB.boundRight = gCameraState.x + (DISPLAY_WIDTH + 128);
        es.spawnRangeB.boundTop = gCameraState.y - 128;
        es.spawnRangeB.boundBottom = gCameraState.y + (DISPLAY_HEIGHT + 128);
        if (es.spawnRangeB.boundLeft < 0) {
            es.spawnRangeB.boundLeft = 0;
        }
        if (es.spawnRangeB.boundTop < 0) {
            es.spawnRangeB.boundTop = 0;
        }
        if (es.spawnRangeB.boundRight < 0) {
            es.spawnRangeB.boundRight = 0;
        }
        if (es.spawnRangeB.boundBottom < 0) {
            es.spawnRangeB.boundBottom = 0;
        }

        if (es.spawnRangeB.boundLeft >= (es.columnCount << 8)) {
            es.spawnRangeB.boundLeft = (es.columnCount << 8) - 1;
        }
        if (es.spawnRangeB.boundTop >= (es.rowCount << 8)) {
            es.spawnRangeB.boundTop = (es.rowCount << 8) - 1;
        }
        if (es.spawnRangeB.boundRight >= (es.columnCount << 8)) {
            es.spawnRangeB.boundRight = (es.columnCount << 8) - 1;
        }
        if (es.spawnRangeB.boundBottom >= (es.rowCount << 8)) {
            es.spawnRangeB.boundBottom = (es.rowCount << 8) - 1;
        }

        es.regionRow = I(es.spawnRangeB.boundTop);
        while ((Q(es.regionRow) < es.spawnRangeB.boundBottom) && (es.regionRow < es.rowCount)) {
            es.regionColumn = I(es.spawnRangeB.boundLeft);
            while ((Q(es.regionColumn) < es.spawnRangeB.boundRight) && (es.regionColumn < es.columnCount)) {
                if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
                    EntitiesManager_LoadInteractableBlock(1, (void *)&es);
                    EntitiesManager_LoadEnemyBlock(1, &es);
                    EntitiesManager_LoadItemBlock(1, &es);
                } else {
                    EntitiesManager_LoadInteractableBlockSinglePak(1, &es);
                }
                es.regionColumn++;
            }
            es.regionRow++;
        }
        em->lastCamX = gCameraState.x;
        em->lastCamY = gCameraState.y;
        em->needsFullSpawn = 0;
        gRunningTask->entryFn = EntitiesManager_TaskStreamEntities;
    }
}

void EntitiesManager_LoadInteractableBlock(u16 useRange2, SpawnScanState *es)
{
    s32 worldX, worldY;
    EntityPlacement *me;
    SpawnBounds *range;
    u32 i;

    range = &es->spawnRangeB;
    if (useRange2 == 0) {
        range = &es->spawnRangeA;
    }

    es->entityOrdinal = REGION_OFFSET_LOOKUP(es->gimmickOffsets, es->columnCount, es->regionColumn, es->regionRow);
    if (es->entityOrdinal != 0) {
        es->entryA = (EntityPlacement *)(((u8 *)es->gimmickOffsets) + (es->entityOrdinal - 8));

        for (es->entityOrdinal = 0; (s8)es->entryA->x != -1; es->entityOrdinal++) {
            if ((s8)es->entryA->x < -2) {
                es->entryA++;
                continue;
            }
            es->worldX = WORLD_FROM_REGION_TILE(es->entryA->x, es->regionColumn);
            es->worldY = WORLD_FROM_REGION_TILE(es->entryA->y, es->regionRow);
            if ((es->worldX >= range->boundLeft) && (es->worldX <= range->boundRight) && (es->worldY >= range->boundTop)
                && (es->worldY <= range->boundBottom)) {
                MapEntitySpawner initFunc = kEntitiesManagerGimmickSpawners[es->entryA->index];
                if (initFunc != NULL) {
                    do {
                        initFunc(es->entryA, es->regionColumn, es->regionRow, es->entityOrdinal);
                    } while (0);
                }
            }

            es->entryA++;
        }
    }
}

void EntitiesManager_LoadEnemyBlock(u16 useRange2, SpawnScanState *es)
{
    s32 worldX, worldY;
    EntityPlacement *me;
    SpawnBounds *range;
    u32 i;

    if (ACTIVE_PLAY_MODE == GAME_MODE_CREDITS_DEMO) {
        return;
    }

    range = &es->spawnRangeB;
    if (useRange2 == 0) {
        range = &es->spawnRangeA;
    }

    es->entityOrdinal = REGION_OFFSET_LOOKUP(es->enemyOffsets, es->columnCount, es->regionColumn, es->regionRow);
    if (es->entityOrdinal != 0) {
        es->entryB = (EntityPlacement *)(((u8 *)es->enemyOffsets) + (es->entityOrdinal - 8));

        for (es->entityOrdinal = 0; (s8)es->entryB->x != -1;) {
            if ((s8)es->entryB->x < -2) {
                es->entryB++;
                es->entityOrdinal++;
                continue;
            }
            es->worldX = WORLD_FROM_REGION_TILE(es->entryB->x, es->regionColumn);
            es->worldY = WORLD_FROM_REGION_TILE(es->entryB->y, es->regionRow);
            if ((es->worldX >= range->boundLeft) && (es->worldX <= range->boundRight) && (es->worldY >= range->boundTop)
                && (es->worldY <= range->boundBottom)) {

                // TODO: Use difficulty macros!
                if ((ACTIVE_PLAY_MODE == PLAY_MODE_SOLO || ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP)
                    && (gStageData.act == ACT_SLOT_STAGE_1 || gStageData.act == ACT_SLOT_STAGE_2 || gStageData.act == ACT_SLOT_STAGE_3)
                    && (gStageData.difficulty == DIFFICULTY_LEVEL_RELAXED) && (kEntitiesManagerEasyOmittedEnemyByZone[gStageData.zone] == es->entryB->index)) {
                    MARK_PLACEMENT_SPAWNED(es->entryB);
                    continue;
                } else {
                    kEntitiesManagerEnemySpawners[es->entryB->index](es->entryB, es->regionColumn, es->regionRow, es->entityOrdinal);
                }
            }

            es->entryB++;
            es->entityOrdinal++;
        }
    }
}

void EntitiesManager_LoadItemBlock(u16 useRange2, SpawnScanState *es)
{
    s32 worldX, worldY;
    EntityPlacement *me;
    SpawnBounds *range;
    u32 i;

    range = &es->spawnRangeB;
    if (useRange2 == 0) {
        range = &es->spawnRangeA;
    }

    es->entityOrdinal = REGION_OFFSET_LOOKUP(es->itemOffsets, es->columnCount, es->regionColumn, es->regionRow);
    if (es->entityOrdinal != 0) {
        es->entryC = (EntityPlacementIndexed *)(((u8 *)es->itemOffsets) + (es->entityOrdinal - 8));

        for (es->entityOrdinal = 0; (s8)es->entryC->x != -1; es->entityOrdinal++) {
            if ((s8)es->entryC->x < -2) {
                es->entryC++;
                continue;
            }
            es->worldX = WORLD_FROM_REGION_TILE(es->entryC->x, es->regionColumn);
            es->worldY = WORLD_FROM_REGION_TILE(es->entryC->y, es->regionRow);
            if ((es->worldX >= range->boundLeft) && (es->worldX <= range->boundRight) && (es->worldY >= range->boundTop)
                && (es->worldY <= range->boundBottom)) {
                ItemBox_Create(es->entryC, es->regionColumn, es->regionRow, es->entityOrdinal);
            }

            es->entryC++;
        }
    }
}

void EntitiesManager_LoadInteractableBlockSinglePak(u16 useRange2, SpawnScanState *es)
{
    s32 worldX, worldY;
    EntityPlacement *me;
    SpawnBounds *range;
    u32 i;

    range = &es->spawnRangeB;
    if (useRange2 == 0) {
        range = &es->spawnRangeA;
    }

    es->entityOrdinal = REGION_OFFSET_LOOKUP(es->gimmickOffsets, es->columnCount, es->regionColumn, es->regionRow);
    if (es->entityOrdinal != 0) {
        es->entryA = (EntityPlacement *)(((u8 *)es->gimmickOffsets) + (es->entityOrdinal - 8));

        for (es->entityOrdinal = 0; (s8)es->entryA->x != -1; es->entityOrdinal++) {
            if ((s8)es->entryA->x < -2) {
                es->entryA++;
                continue;
            }
            es->worldX = WORLD_FROM_REGION_TILE(es->entryA->x, es->regionColumn);
            es->worldY = WORLD_FROM_REGION_TILE(es->entryA->y, es->regionRow);
            if ((es->worldX >= range->boundLeft) && (es->worldX <= range->boundRight) && (es->worldY >= range->boundTop)
                && (es->worldY <= range->boundBottom)) {
                kEntitiesManagerGimmickSpawnersVs[es->entryA->index](es->entryA, es->regionColumn, es->regionRow, es->entityOrdinal);
            }

            es->entryA++;
        }
    }
}

bool32 EntitiesManager_IsPlayerOutOfLocalPlay(PlayerActor *p)
{
    s32 unusedScratch;

    if (!(p->moveState & (MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_EXITING_ACT | MOVE_FLAG_DEAD))
        && (gStageData.stageState != STAGE_STATE_RESULTS && gStageData.stageState != STAGE_STATE_GAME_OVER && gStageData.stageState != STAGE_STATE_WARPING)
        && ((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4))
        && (p->stateFn != PlayerState_GoalVictoryPose)) {
        return FALSE;
    }
    return TRUE;
}

bool32 EntitiesManager_IsPlayerIntangible(PlayerActor *p)
{
    if (!(p->moveState & (MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_DEAD)) && (p->stateFn != PlayerState_GoalVictoryPose)) {
        return FALSE;
    }
    return TRUE;
}

void EntitiesManager_Teardown(void)
{
    if (gStageData.entitiesTask) {
        if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
            EntitiesStreamState *em = TASK_PAYLOAD(gStageData.entitiesTask);
            EwramHeap_Release(em->interactableMap);
            EwramHeap_Release(em->itemMap);
            EwramHeap_Release(em->enemyMap);
#if defined(APPLY_ORIGINAL_BUGFIXES)
            em->interactableMap = NULL;
            em->itemMap = NULL;
            em->enemyMap = NULL;
            Tasks_Kill(gStageData.entitiesTask);
            gStageData.entitiesTask = NULL;

            //            TASKS_DESTROY_EVERY();
            BG_UPDATE_QUEUE_STALL();
            gBgSpriteListCount = 0;
            VRAM_COPY_QUEUE_STALL();
#endif
        } else {
            gStageData.entitiesTask = NULL;
        }
    }
}

bool32 EntitiesManager_IsWorldOrScreenPtActive(s32 worldX, s32 worldY, s32 screenX, s32 screenY)
{
    worldX = worldX - gCameraState.x;
    worldY = worldY - gCameraState.y;

    // NOTE: worldX/worldY are screen-coordinates now!

    if (OFFSCREEN_RADII_XY_LOWBIAS(worldX, worldY, 128, 128) && OFFSCREEN_RADII_XY_LOWBIAS(screenX, screenY, 128, 128)) {
        return FALSE;
    }
    return TRUE;
}

bool32 EntitiesManager_IsWorldPosInRange(s32 worldX, s32 worldY)
{
    worldX = worldX - gCameraState.x;
    worldY = worldY - gCameraState.y;

    // NOTE: worldX/worldY are screen-coordinates now!

    if (OFFSCREEN_RADII_XY_LOWBIAS(worldX, worldY, 128, 128)) {
        return FALSE;
    }
    return TRUE;
}

bool32 EntitiesManager_IsScreenPosInWideMargin(s32 screenX, s32 screenY)
{
    if (OFFSCREEN_RADII_XY_LOWBIAS(screenX, screenY, 128, 128)) {
        return FALSE;
    }

    return TRUE;
}

u32 EntitiesManager_IsScreenPosInNarrowMargin(s32 screenX, s32 screenY)
{
    if (OFFSCREEN_RADII_XY_LOWBIAS(screenX, screenY, 32, 32)) {
        return FALSE;
    }

    return TRUE;
}
