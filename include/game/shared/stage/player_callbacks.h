#ifndef INC_GAME_SHARED_STAGE_PLAYER_CALLBACKS_H
#define INC_GAME_SHARED_STAGE_PLAYER_CALLBACKS_H

#include "game/shared/stage/player.h"

bool32 PlayerSfx_Start(PlayerActor *p, u16 song);
void PlayerSfx_Stop(PlayerActor *, u16 song);

// Some collision function
s32 Player_ProbeTerrainRaw(u16, PlayerActor *, u8 *, u32 *);
s32 Player_ProbeCrushCeiling(PlayerActor *);
s32 Player_ProbeCrushFloor(PlayerActor *);
s32 Player_ProbeCrushLeftWall(PlayerActor *);
s32 Player_ProbeCrushRightWall(PlayerActor *);
void Player_SetStandingHitbox(PlayerActor *);

void Player_AirCollideTerrain(PlayerActor *p);
void Player_InhaleAirBubble(PlayerActor *p); // Player_RestoreAir? (it's only called by Air Bubbles)
void PlayerTag_AbortCharge(PlayerActor *p);
void PlayerBoost_Activate(PlayerActor *p);
void PlayerBoost_Cancel(PlayerActor *p);

extern void Player_ReadDemoInput(PlayerActor *p); // unused
extern void PlayerFlight_StopLoopSfx(PlayerActor *p);
extern void Player_EnterSpawnWait(PlayerActor *p);
extern void PlayerState_SpawnWait(PlayerActor *p);
extern void Player_EnterIdle(PlayerActor *p);
extern void PlayerState_Idle(PlayerActor *p);
extern void Player_EnterWalk(PlayerActor *p);
extern void PlayerState_Walk(PlayerActor *p);
extern void Player_HandleGroundRunInput(PlayerActor *p);
extern void Player_EnterGoalReached(PlayerActor *p); // Goal Ring related
extern void PlayerState_GoalAutoWalk(PlayerActor *p);
extern void Player_EnterGoalReachedRemote(PlayerActor *p);
extern void Player_EnterGoalVictoryPose(PlayerActor *p); // Goal Ring related
extern void Player_EnterGoalRunOffRight(PlayerActor *p); // Goal Ring touch
extern void PlayerState_GoalRunOffRight(PlayerActor *p);
extern void Player_EnterSpinJump(PlayerActor *p); // Rocket
extern void Player_EnterUncurledJump(PlayerActor *p); // Rocket
extern void PlayerTag_StartPartnerGather(PlayerActor *p);
extern void Player_StartAirCurl(PlayerActor *p);
extern void PlayerState_UncurledJumpRise(PlayerActor *p);
extern void PlayerKnuckles_StartClimbJumpOff(PlayerActor *p);
extern void PlayerGimmick_JumpOffGrindRail(PlayerActor *p);
extern void PlayerGimmick_JumpOffGrindRailWithAmy(PlayerActor *p);
extern void Player_EnterForcedSpinJump(PlayerActor *p);
extern void PlayerGimmick_LaunchFromIceSlide(PlayerActor *p);
extern void PlayerDeath_ApplyDeathState(PlayerActor *p);
extern void Player_EnterItemBoxRebound(PlayerActor *p);
extern void Player_EnterSpinAirborne(PlayerActor *p);
extern void PlayerState_LaunchUpAirborne(PlayerActor *p);
extern void PlayerGimmick_JumpInWaterfall(PlayerActor *p);
extern void PlayerGimmick_EnterBouncyBarLaunch(PlayerActor *p);
extern void PlayerGimmick_StateBouncyBarRise(PlayerActor *p);
extern void Player_EnterLaunchUpUncurled(PlayerActor *p);
extern void Player_EnterLaunchUp(PlayerActor *p); // ButtonSpring ver. of PlayerGimmick_EnterSpringLaunchBoosted
extern void Player_EnterLaunchDiagonal(PlayerActor *p); // ButtonSpring ver. of PlayerGimmick_SpringLaunchFastHammerBoost
extern void PlayerGimmick_EnterDashRingSideways(PlayerActor *p); // DashRing 3, 4, 7, 8
extern void PlayerGimmick_EnterDashRingUp(PlayerActor *p); // DashRing 0
extern void PlayerGimmick_EnterDashRingDown(PlayerActor *p); // DashRing 1, 9
extern void PlayerGimmick_EnterCapsuleSwitchBounce(PlayerActor *p);
extern void Player_StartUpTrickSonicAmy(PlayerActor *p);
extern void PlayerState_UpTrickSonicAmy(PlayerActor *p);
extern void Player_StartForwardTrickCreamTails(PlayerActor *p);
extern void PlayerState_ForwardTrickCreamTails(PlayerActor *p);
extern void Player_StartHomingAttack(PlayerActor *p);
extern void PlayerState_HomingAttack(PlayerActor *p);
extern void Player_EnterTagChargedGround(PlayerActor *p); // Ramp, Seesaw, IA081 / IA082
extern void PlayerState_TagChargedGround(PlayerActor *p); // Booster
extern void PlayerTag_StatePartnerGatherArc(PlayerActor *p);
extern void PlayerTag_StatePartnerGatherOffscreen(PlayerActor *p);
extern void PlayerTag_StatePartnerReady(PlayerActor *p);
extern void Player_EnterTagChargedJump(PlayerActor *p);
extern void PlayerState_TagChargedJumpRise(PlayerActor *p);
extern void Player_EnterCrouch(PlayerActor *p);
extern void PlayerState_Crouch(PlayerActor *p);
extern void Player_EnterLookUp(PlayerActor *p);
extern void PlayerState_LookUp(PlayerActor *p);
extern void PlayerState_EdgeBalanceForward(PlayerActor *p);
extern void PlayerState_EdgeBalanceBackward(PlayerActor *p);
extern void Player_EnterSpindash(PlayerActor *p);
extern void PlayerState_Spindash(PlayerActor *p);
extern void Player_EnterRoll(PlayerActor *p);
extern void PlayerState_Roll(PlayerActor *p);
extern void PlayerMp_StateTeleportAwaitSync(PlayerActor *p);
extern void PlayerMp_TeleportToDestination(PlayerActor *p);
extern void Player_StartHurtKnockback(PlayerActor *p);
extern void PlayerState_DeadAwaitRespawn(PlayerActor *p);
extern void Player_StartDeathWithLeader(PlayerActor *p);
extern void PlayerState_DeadWithLeader(PlayerActor *p);
void Player_StartHammerAttack(PlayerActor *p);
extern void PlayerGimmick_StateGrinding(PlayerActor *p);
extern void PlayerGimmick_StartGrinding(PlayerActor *p); // Grinding-related
extern void PlayerGimmick_SpringLaunchFast(PlayerActor *p);
extern void Player_FreezeInHitPose(PlayerActor *p);
extern void PlayerGimmick_SpringLaunchDownward(PlayerActor *p); // ButtonSpring ver. of PlayerGimmick_SpringLaunchDownwardHammerBoost
extern void PlayerGimmick_SpringLaunchFastHammerBoost(PlayerActor *p);
extern void PlayerGimmick_SpringLaunchDownwardHammerBoost(PlayerActor *p);
extern void PlayerGimmick_ApplySpringVelocity(PlayerActor *p);
extern void PlayerGimmick_StartSpringRise(PlayerActor *p);
extern void PlayerGimmick_LaunchFromRamp(PlayerActor *p, s16 qAddSpeedX, s16 qAddSpeedY);
extern void PlayerGimmick_JumpOffLiftHandle(PlayerActor *p);
extern void PlayerGimmick_GrabLiftHandle(PlayerActor *p);
extern void PlayerGimmick_EnterCorkscrew(PlayerActor *p);
extern void PlayerGimmick_StateCorkscrew(PlayerActor *p);
extern void PlayerGimmick_GrabBungeeCord(PlayerActor *p);
extern void PlayerGimmick_StateBungeeCord(PlayerActor *p);
extern void PlayerGimmick_GrabWaggleCoil(PlayerActor *p);
extern void PlayerGimmick_StateWaggleCoil(PlayerActor *p);
extern void PlayerGimmick_GrabPole(PlayerActor *p);
extern void PlayerGimmick_StatePoleSlide(PlayerActor *p);
extern void PlayerGimmick_StartBarSpinSlideRight(PlayerActor *p);
extern void PlayerGimmick_StateBarSpinSlideRight(PlayerActor *p);
extern void PlayerGimmick_StartBarSpinSlideLeft(PlayerActor *p);
extern void PlayerGimmick_StateBarSpinSlideLeft(PlayerActor *p);
extern void PlayerGimmick_StartBarSpin(PlayerActor *p);
extern void PlayerGimmick_StateBarSpin(PlayerActor *p);
extern void PlayerGimmick_EnterWaterCannon(PlayerActor *p);
extern void PlayerGimmick_StateWaterCannonLoad(PlayerActor *p);
extern void PlayerGimmick_StateSpecialSpringFlight(PlayerActor *p);
extern void PlayerGimmick_EnterSpecialSpringLaunch(PlayerActor *p);
extern void PlayerGimmick_EnterWarpRing(PlayerActor *p);
extern void PlayerGimmick_EnterFactoryRingWarp(PlayerActor *p);
extern void PlayerGimmick_EnterBonusUfoWarp(PlayerActor *p);
extern void PlayerGimmick_StateSuctionTravel(PlayerActor *p);
extern void PlayerGimmick_SuctionTravelPushOutOfWall(PlayerActor *);
extern void PlayerGimmick_StateSuctionExitApproach(PlayerActor *p);
extern void PlayerGimmick_MountWheelClockwise(PlayerActor *p);
extern void PlayerGimmick_StateWheelClockwise(PlayerActor *p);
extern void PlayerGimmick_MountWheelCounterClockwise(PlayerActor *p);
extern void PlayerGimmick_StateWheelCounterClockwise(PlayerActor *p);
extern void PlayerGimmick_StateMazeEntryVertical(PlayerActor *p);
extern void PlayerIceLauncher_EnterLaunch(PlayerActor *p);
extern void PlayerGimmick_StateMazeCornerTurn(PlayerActor *p);
extern void PlayerGimmick_StateMazeExitApproach(PlayerActor *p);
extern void PlayerGimmick_StateMazeExitPop(PlayerActor *p);
extern void PlayerGimmick_StateIceLauncherLoad(PlayerActor *p);
extern void PlayerGimmick_HangFromFerrisWheel(PlayerActor *p);
extern void PlayerGimmick_StateRideUfoPlatform(PlayerActor *p);
extern void PlayerGimmick_ReboundFromBreakableWall(PlayerActor *);
extern void PlayerIceLauncher_ResolveLanding(PlayerActor *p);
extern void PlayerGimmick_LaunchFromTrampoline(PlayerActor *p);
extern void PlayerGimmick_EnterForcedSlide(PlayerActor *p);
extern void PlayerGimmick_StateForcedSlide(PlayerActor *p);
extern void PlayerGimmick_GrabRocketHandle(PlayerActor *p);
extern void PlayerGimmick_GrabBouncyBar(PlayerActor *p);
extern void PlayerTag_ExecuteTagAction(PlayerActor *p);
extern void PlayerTag_StartSonicBoostDash(PlayerActor *);
extern void PlayerTag_StartCreamCheeseShare(PlayerActor *);
extern void PlayerTag_StartTailsFlyCarry(PlayerActor *);
extern void PlayerTag_StartKnucklesGlideCarry(PlayerActor *);
extern void PlayerTag_StateCreamTagJump(PlayerActor *);
extern void PlayerTag_StartSharedCheeseAttack(PlayerActor *p);
extern void PlayerTag_StartSharedCheeseAirAttack(PlayerActor *p);
extern void PlayerTag_StateTailsPiggybackLaunch(PlayerActor *);
extern void PlayerTag_StateKnucklesThrow(PlayerActor *);
extern void PlayerTag_EnterCarriedByKnuckles(PlayerActor *);
extern void PlayerTag_StateAmyHammerLaunchRise(PlayerActor *);
void PlayerTag_StartCreamTagSpinJump(PlayerActor *);
void PlayerTag_StateCreamTagSpinJump(PlayerActor *);
void PlayerTag_StartCreamTagJump(PlayerActor *);
void PlayerTag_StateCarriedByKnuckles(PlayerActor *);
void PlayerTag_EnterCreamLinkedGround(PlayerActor *);
extern void PlayerTag_ReleaseWithTailsOnGround(PlayerActor *);
extern void PlayerTag_ReleaseWithKnucklesOnGround(PlayerActor *);
extern void PlayerTag_StateAmyHammerLaunchAirHold(PlayerActor *);
extern void PlayerFx_UpdateBrakeDust(PlayerActor *p);
extern void PlayerState_GoalCoast(PlayerActor *p);
extern void Player_ClearTransientState(PlayerActor *p);
extern void PlayerState_GoalVictoryPose(PlayerActor *p);
extern void PlayerGimmick_LeaveGrindRail(PlayerActor *p); // GrindRail-related
extern void PlayerGimmick_LaunchOffGrindRailEnd(PlayerActor *p); // GrindRail-related
extern void Player_EnterTurnAround(PlayerActor *p);
extern void PlayerState_AssignHandler(PlayerActor *p, PlayerStateFn callback);
extern void PlayerState_TurnAround(PlayerActor *p);
extern void Player_EnterFall(PlayerActor *p);
extern void PlayerState_ScriptedRunRight(PlayerActor *p);
extern void Player_EnterSpinFall(PlayerActor *p);
extern void PlayerGimmick_EnterPandaCart(PlayerActor *p);
extern void PlayerGimmick_EnterMinecart(PlayerActor *p);
extern void PlayerGimmick_StatePandaCart(PlayerActor *p);
extern void PlayerGimmick_EnterMazeAimVertical(PlayerActor *p);
extern void PlayerGimmick_EnterMazeAimHorizontal(PlayerActor *p);
void PlayerState_Airborne(PlayerActor *p);
extern void PlayerState_AirborneNoTagCharge(PlayerActor *p);
extern void PlayerState_AirborneLaunched(PlayerActor *p);
void Player_EnterEdgeBalanceForward(PlayerActor *p);
extern void Player_EnterTagChargedTurnAround(PlayerActor *p);
extern void Player_EnterTagChargedAirborne(PlayerActor *p);
extern void PlayerState_TagChargedAirborne(PlayerActor *p);
extern void PlayerGimmick_PrepareSuctionShot(PlayerActor *p);
extern void PlayerTag_StateAmyPartnerHammerAir(PlayerActor *p);
extern void PlayerState_UncontrolledFall(PlayerActor *p);
extern void PlayerGimmick_EnterOmochaoPickUp(PlayerActor *p);
extern void PlayerGimmick_StateOmochaoHold(PlayerActor *p);
extern void sub_800ED80(PlayerActor *p);
extern void PlayerState_ScriptedWalkDone(PlayerActor *p);
extern void PlayerTag_StateAmyHammerLaunchAirRise(PlayerActor *p);
extern void PlayerFx_UpdateGrindSparks(PlayerActor *p);
extern void PlayerGimmick_StateMinecart(PlayerActor *p);
extern void PlayerGimmick_StateMazeAimHorizontal(PlayerActor *p);
extern void PlayerGimmick_EnterMazeCorner(PlayerActor *p); // Player_InMazeAccelerated(?)
extern void PlayerGimmick_StateMazeTravel(PlayerActor *p);
extern void PlayerGimmick_EnterMazeExit(PlayerActor *p);
extern void PlayerGimmick_EnterUfoPlatform(PlayerActor *p);
extern void PlayerGimmick_StateIceLauncherFlight(PlayerActor *p);
extern void PlayerState_Halted(PlayerActor *p);
extern void Player_EnterEdgeBalanceBackward(PlayerActor *p);
extern void PlayerState_TagChargedTurnAround(PlayerActor *p);
extern void PlayerState_HurtKnockback(PlayerActor *p);
extern void PlayerTag_EnterCreamLinkedRun(PlayerActor *p);
extern void PlayerState_PikoHammerAttack(PlayerActor *p);
extern void PlayerGimmick_EnterSuctionDashUp(PlayerActor *p);
extern void PlayerGimmick_EnterSuctionDashDown(PlayerActor *p);
extern void PlayerGimmick_EnterSuctionDashLeft(PlayerActor *p);
extern void PlayerGimmick_EnterSuctionDashRight(PlayerActor *p);
extern void PlayerGimmick_StateSuctionDashAlign(PlayerActor *p);
extern void PlayerGimmick_EnterSuctionShotUp(PlayerActor *p);
extern void PlayerGimmick_EnterSuctionShotDown(PlayerActor *p);
extern void PlayerGimmick_EnterSuctionShotLeft(PlayerActor *p);
extern void PlayerGimmick_EnterSuctionShotRight(PlayerActor *p);
extern void PlayerGimmick_StateSuctionShotFly(PlayerActor *p);
extern void PlayerGimmick_StateFerrisWheelHang(PlayerActor *p);
extern void PlayerGimmick_EnterIceSlideRight(PlayerActor *p);
extern void PlayerGimmick_EnterIceSlideLeft(PlayerActor *p);
extern void PlayerGimmick_StateIceSlide(PlayerActor *p);
extern void PlayerState_CurledBounce(PlayerActor *p);
extern void Player_EnterCurledBounce(PlayerActor *p);
extern void PlayerTag_EnterBoostPartnerSpinDash(PlayerActor *p);
extern void PlayerTag_StateBoostPartnerSpinDash(PlayerActor *p);
void PlayerTag_EnterCarriedByTails(PlayerActor *);
extern void PlayerTag_StatePiggyBackLeap(PlayerActor *p);
extern void PlayerTag_StateTailsPiggyBackBase(PlayerActor *p);
extern void PlayerTag_StateAmyPartnerHammerGround(PlayerActor *p);
extern void PlayerGimmick_EnterSpringPlatformLaunch(PlayerActor *p);
extern void PlayerGimmick_EnterSpringLaunch(PlayerActor *p);
extern void PlayerGimmick_StateBouncyBarHold(PlayerActor *p);
extern void PlayerGimmick_StateActRingWarp(PlayerActor *p);
extern void PlayerGimmick_StateFactoryRingWarp(PlayerActor *p);
extern void PlayerGimmick_EnterSpringLaunchBoosted(PlayerActor *p);
extern void PlayerGimmick_StateBonusUfoWarp(PlayerActor *p);
extern void PlayerState_AwaitStageExit(PlayerActor *p);
extern void PlayerState_HeldByObject(PlayerActor *p); // nullsub
extern void PlayerGimmick_StateWaterfallAirborne(PlayerActor *p);
extern void PlayerState_BreatheAirBubble(PlayerActor *p);
extern void Player_EnterUncontrolledFall(PlayerActor *p);
extern void PlayerGimmick_EnterOmochaoPickUp(PlayerActor *p);
extern void PlayerGimmick_EnterOmochaoSitDown(PlayerActor *p);
extern void PlayerMp_StateTeleportCountdown(PlayerActor *p);
extern void PlayerState_SpinJumpRise(PlayerActor *p);
extern void PlayerState_SpinJumpAirborne(PlayerActor *p);
extern void PlayerState_UncurledJumpAirborne(PlayerActor *p);
extern void PlayerState_TagChargedJumpAirborne(PlayerActor *p);
extern void Player_UpdateAirMotion(PlayerActor *p);
extern void PlayerTag_ReleaseWithAmy(PlayerActor *);
extern void Player_EnterAirTrickUpSonicAmy(PlayerActor *);
extern void Player_EnterAirTrickUpCreamTails(PlayerActor *);
extern void Player_EnterAirTrickDownSonic(PlayerActor *);
extern void Player_EnterAirTrickDownCreamTails(PlayerActor *);
extern void Player_EnterAirTrickDownAmy(PlayerActor *);
extern void Player_EnterAirTrickForwardSonicAmy(PlayerActor *);
extern void Player_EnterAirTrickForwardCreamTails(PlayerActor *);
extern void Player_LandOnFloorOrCeiling(PlayerActor *);
extern void Player_TryLandOnFloor(PlayerActor *);
extern void Player_TryLandOnCeiling(PlayerActor *p);
extern void PlayerGimmick_MazeStepTowardNode(PlayerActor *p);
extern void PlayerSuperSonic_StateDashRebound(PlayerActor *p);
extern void PlayerGimmick_StartForcedSlide(PlayerActor *p);
extern void PlayerSuperSonic_StateDash(PlayerActor *p);
extern void PlayerSuperSonic_StateParalysed(PlayerActor *p);
extern void PlayerEggman_StartParalysis(PlayerActor *p);
extern void PlayerEggman_StateParalysed(PlayerActor *p);
extern void PlayerExtraBoss_ClampToScreen(PlayerActor *p);
extern void PlayerExtraBoss_ApplyChargeFlightInput(PlayerActor *p);
extern void PlayerEggman_UpdateSprite(PlayerActor *p);
extern void PlayerExtraBoss_StartDeath(PlayerActor *p);
extern void PlayerSuperSonic_StateDying(PlayerActor *p);
extern void PlayerEggman_StateDying(PlayerActor *p);
extern void PlayerSuperSonic_StateWaitForStart(PlayerActor *p);
extern void PlayerSuperSonic_StateFlying(PlayerActor *p);
extern void PlayerEggman_StateWaitForStart(PlayerActor *p);
extern void PlayerEggman_EnterFlying(PlayerActor *p);
extern void PlayerEggman_StateFlying(PlayerActor *p);
extern void PlayerSuperSonic_StartTagCharge(PlayerActor *p);
extern void PlayerSuperSonic_StartTagRelease(PlayerActor *p);
extern void PlayerEggman_StartTagAssist(PlayerActor *p);
extern void PlayerEggman_StateTagAssist(PlayerActor *p);
extern void PlayerEggman_StartRam(PlayerActor *p);
extern void PlayerEggman_StateRam(PlayerActor *p);
extern void PlayerEggman_StateBounceBack(PlayerActor *p);
extern void PlayerSuperSonic_StartHurt(PlayerActor *p);
extern void PlayerSuperSonic_StartParalysis(PlayerActor *p);
extern void PlayerSuperSonic_StartBounceBack(PlayerActor *p);
extern void PlayerSuperSonic_StateBounceBack(PlayerActor *p);
extern void PlayerEggman_StartHurt(PlayerActor *p);
extern void PlayerEggman_StateHurt(PlayerActor *p);
extern void PlayerEggman_StartTagCharge(PlayerActor *p);
extern void PlayerExtraBoss_FollowCameraWrap(PlayerActor *p);
extern void PlayerExtraBoss_FollowCameraWrapFast(PlayerActor *p);
extern void PlayerExtraBoss_MoveWithScroll(PlayerActor *p);
extern void PlayerExtraBoss_MoveWithFastScroll(PlayerActor *p);
extern void PlayerSuperSonic_StateFlyingRemote(PlayerActor *p);
extern void PlayerEggman_StateFlyingRemote(PlayerActor *p);
extern void PlayerEggman_StateRamRemote(PlayerActor *p);
extern s16 Player_FollowGround(PlayerActor *p);
extern s16 Player_ForceFollowGround(PlayerActor *p);
extern s32 Player_ProbeTerrain(s16 direction, PlayerActor *p, u8 *outAngle, u32 *outFarDist);
extern bool16 Player_TryRunOnWater(PlayerActor *p);
extern s16 Player_SnapToSurface(s16 surfaceMode, PlayerActor *p);
extern s16 Player_ForceSnapToSurface(s16 surfaceMode, PlayerActor *p);
extern void Player_AirCollideMovingDown(PlayerActor *p);
extern void Player_AirCollideMovingUp(PlayerActor *p);
extern void Player_AirCollideMovingLeft(PlayerActor *p);
extern void Player_AirCollideMovingRight(PlayerActor *p);
extern void Player_FlightCollideTerrain(PlayerActor *p);
extern void Player_FlightCollideDescending(PlayerActor *);
extern void Player_FlightCollideAscending(PlayerActor *);
extern void Player_FlightCollideLeftward(PlayerActor *);
extern void Player_FlightCollideRightward(PlayerActor *);
extern s32 Player_ProbeFloorOrCeiling(s32, PlayerActor *, u8 *, u32 *);
extern s32 Player_ProbeTerrainTowardAngle(u8, PlayerActor *);
extern s16 Player_FollowGroundChecked(PlayerActor *);
extern void Player_KeepGroundedOrFall(PlayerActor *p);
extern void Player_EnterGroundState(PlayerActor *p);
extern void Player_ResizeToStandingHitbox(PlayerActor *p);
extern void Player_ResizeToCurledHitbox(PlayerActor *p);
extern void Player_SetStandingHitbox(PlayerActor *p);
extern void Player_SetCurledHitbox(PlayerActor *p);
extern void PlayerAnim_UpdateJumpPhase(PlayerActor *p);
extern void PlayerAnim_StopLoopSfxOnAnimExit(PlayerActor *p);
extern void Player_UpdateDrowning(PlayerActor *p);
extern void PlayerAnim_ScaleRunAnimSpeed(PlayerActor *p, SpriteInstanceHb2 *s);
extern void Player_UpdateRingSpeedFactor(PlayerActor *);
extern void Player_UpdateSpeedLimits(PlayerActor *);
extern void Player_UpdateBoostMode(PlayerActor *);
extern void PlayerAnim_UpdateRunSpeedTier(PlayerActor *);
extern void Player_TakeDamage(PlayerActor *p);
extern void Player_TickStatusTimers(PlayerActor *p);
extern void Player_GroundSpeedToVelocity(PlayerActor *p);
extern void Player_ApplyAirSteering(PlayerActor *p);
extern void Player_AirCollideTerrain(PlayerActor *p);
extern bool32 PlayerAnim_TriggerIdleWait(PlayerActor *p);
extern s16 PlayerTag_HandleChargeInput(PlayerActor *p);
extern void Player_CollideGroundWalls(PlayerActor *p);
extern void Player_GrindBounceOffWall(PlayerActor *p);
extern s16 Player_EnforceStageBounds(PlayerActor *p);
extern void Player_ApplySlopeGravity(PlayerActor *p);
extern void Player_ApplyGrindSlopeAndInput(PlayerActor *p);
extern void Player_CheckLedgeBalance(PlayerActor *p);
extern void Player_UpdateWaterContact(PlayerActor *);
extern void PlayerMp_CollideWithPlayers(PlayerActor *);
extern void Player_MoveByVelocity(PlayerActor *p);
extern void Player_SlipOnSteepSlope(PlayerActor *p);
extern void Player_ApplyGravity(PlayerActor *p);
extern void Player_AirCollideFloorAndCeiling(PlayerActor *);
extern void Player_LevelAirRotation(PlayerActor *p);
extern bool32 Player_HasFallenIntoPit(PlayerActor *p);
extern void Player_LandOnObjectIfStanding(PlayerActor *p);
void PlayerFx_SpawnSpindashDust(PlayerActor *p);
extern void PlayerFx_SpawnWarpRingBurst(PlayerActor *p);
extern void PlayerShield_SetupSprite(PlayerActor *p);
extern void PlayerFx_UpdateShieldOverlay(PlayerActor *p);
void PlayerAmy_SpawnTagAirHearts(PlayerActor *);
extern void PlayerFx_SpawnBrakeDust(PlayerActor *p);
extern void PlayerFx_SpawnGrindSparks(PlayerActor *p);
extern void PlayerFx_SpawnGrindSparksAlt(PlayerActor *p);
extern void PlayerFx_SpawnWaterSplash(PlayerActor *, s16 newY);
extern void PlayerFx_StartWaterRunSpray(PlayerActor *p);
extern void PlayerFx_SpawnDrownCountdown(PlayerActor *, s16);
extern void PlayerFx_SpawnSlideSpray(PlayerActor *p);
extern void PlayerAmy_SpawnHammerHearts(PlayerActor *p);
extern void PlayerFxTagCharge_SpawnTask(PlayerActor *);
extern void PlayerTag_StartPartnerPaletteFx(PlayerActor *);
extern void PlayerTag_FinishChargeFx(PlayerActor *);
extern void PlayerTag_DestroyChargeFx(PlayerActor *);
extern void sub_8019718(PlayerActor *p);
extern void PlayerFxAfterImages_RecordPose(PlayerActor *);
extern void Player_StartTrickSideSonicAmy(PlayerActor *);
extern void PlayerSonic_StartSomersault(PlayerActor *p);
extern void PlayerSonic_StartFireSomersault(PlayerActor *p);
extern void PlayerSonic_StartAirAttack(PlayerActor *p);
extern void PlayerSonic_EnterUpwardDash(PlayerActor *p);
extern void PlayerSonic_EnterBoundAttack(PlayerActor *);
extern void Player_StartTrickUpCreamTails(PlayerActor *);
extern void Player_StartTrickDownCreamTails(PlayerActor *);
extern void PlayerCream_StartWaterFloat(PlayerActor *p);
extern void PlayerCream_StartUmbrellaGlide(PlayerActor *p);
extern void PlayerCream_StartCheeseAttack(PlayerActor *p);
extern void PlayerState_CheeseCommandGround(PlayerActor *);
extern void PlayerCream_StartCheeseAttackWithSonic(PlayerActor *p);
extern void PlayerCream_StartCheeseAttackWithKnuckles(PlayerActor *p);
extern void PlayerCream_StartAirCheeseAttackVariant0(PlayerActor *p);
extern void PlayerCream_StartAirCheeseAttackVariant1(PlayerActor *p);
extern void PlayerCream_StartAirCheeseAttackVariant2(PlayerActor *p);
extern void PlayerCream_StartFlying(PlayerActor *p);
extern void PlayerTails_StartGlide(PlayerActor *p);
extern void PlayerTails_StartDashSwim(PlayerActor *p);
extern void PlayerTails_StartTailAttack(PlayerActor *p);
extern void PlayerTails_StartTailSpin(PlayerActor *p);
extern void PlayerTails_StartAirTailAttack(PlayerActor *p);
extern void PlayerTails_StartFlying(PlayerActor *p);
extern void PlayerTag_StartTailsCarryFlight(PlayerActor *);
extern void PlayerTails_StartVerticalFlight(PlayerActor *p);
extern void PlayerTails_StartAttackFlight(PlayerActor *p);
extern void PlayerTails_StartSwimming(PlayerActor *p);
extern void PlayerKnuckles_StartWaterFloat(PlayerActor *p);
extern void PlayerKnuckles_StartAirPunch(PlayerActor *p);
extern void PlayerKnuckles_StartKnuckleheadDash(PlayerActor *p);
extern void PlayerTag_StateKnucklesSpinCharge(PlayerActor *p);
extern void PlayerKnuckles_StartPunchCombo(PlayerActor *p);
extern void PlayerKnuckles_StartUppercut(PlayerActor *p);
extern void PlayerKnuckles_StartDrillClaw(PlayerActor *p);
extern void PlayerKnuckles_StartGlide(PlayerActor *p);
extern void PlayerKnuckles_StartSwimGlide(PlayerActor *p);
extern void PlayerTag_StartKnucklesSpinCharge(PlayerActor *p);
extern void PlayerTag_StateKnucklesLaunched(PlayerActor *p);
extern void PlayerAmy_StartCrouchLeap(PlayerActor *p);
extern void PlayerAmy_StartAirDash(PlayerActor *p);
extern void PlayerAmy_StartSpindash(PlayerActor *p);
extern void PlayerAmy_StartGroundSlam(PlayerActor *p);
extern void PlayerAmy_StartAirHammer(PlayerActor *p);
extern void PlayerAmy_StartAirHammerHop(PlayerActor *p);
extern void PlayerAmy_StartHammerDrop(PlayerActor *);
extern void PlayerAmy_StateAirHammer(PlayerActor *p);
extern void PlayerAmy_StartAirPause(PlayerActor *p);
extern void PlayerAmy_StateAirHammerHop(PlayerActor *p);
extern void PlayerAmy_StartHammerJump(PlayerActor *p);
extern void PlayerAmy_StartFloat(PlayerActor *p);
extern void PlayerAmy_StateGroundSlam(PlayerActor *p);
extern void PlayerAmy_StateHammerDrop(PlayerActor *p);
extern void PlayerAmy_StateAirDashFall(PlayerActor *p);
extern void Cheese_RequestAction(s16, PlayerActor *);
extern void Cheese_TransferToPlayer(PlayerActor *p);
extern void Cheese_TaskEnterFollow(void);
extern void Cheese_TaskFollow(void);
extern void Cheese_TaskOrbit(void);
extern void Cheese_TaskEnterHandOver(void);
extern void Cheese_TaskHolderHurt(void);
extern void Cheese_TaskApproachAboveHolder(void);
extern void Cheese_TaskAboveHolder(void);
extern void Cheese_TaskEnterBestClearPose(void);
extern void Cheese_TaskHomingAttack(void);
extern void Cheese_TaskEnterNoTargetFollow(void);
extern void Cheese_TaskNoTargetFollow(void);
extern void Cheese_TaskNoTargetOrbit(void);
extern void Cheese_TaskEnterStraightDash(void);
extern void Cheese_TaskStraightDashAim(void);
extern void Cheese_TaskStraightDash(void);
extern void Cheese_TaskEnterSlopeDash(void);
extern void Cheese_TaskSlopeDashAim(void);
extern void Cheese_TaskSlopeDash(void);
extern void Cheese_TaskEnterLentFollow(void);
extern void Cheese_TaskLentFollow(void);
extern void Cheese_TaskEnterLentAttack(void);
extern void Cheese_TaskLentHomingAttack(void);
extern void Cheese_TaskLentNoTarget(void);
extern void Cheese_MoveTowardTarget(s16);
extern void Cheese_UpdateSprite(void);
extern void Cheese_OnDestroy(struct TaskNode *t);
extern void Cheese_TaskSpawnFollow(void);
extern void Cheese_TaskHandOver(void);
extern void Cheese_TaskClearPose(void);
extern void Cheese_TaskBestClearPose(void);
extern void Cheese_SpawnForCream(PlayerActor *p);
extern void Cheese_StartIdle(PlayerActor *p);
extern void Cheese_StartAttack(PlayerActor *p);
extern void Cheese_StartHolderHurt(PlayerActor *p);
extern void Cheese_StartAboveHolder(PlayerActor *p);
extern void Cheese_StartClearPose(PlayerActor *p);
extern void Cheese_StartBestClearPose(PlayerActor *p);
extern void MpSync_QueueRingScatterEvent(u16, u16);
extern void RingBurst_ScatterFromPlayer(PlayerActor *, s16);

void PlayerSonic_StateSomersaultSlide(PlayerActor *p);
void PlayerSonic_StartFireSomersault(PlayerActor *p);
void PlayerSonic_StartAirAttack(PlayerActor *p);
void PlayerSonic_StateSomersaultRecover(PlayerActor *p);
void PlayerSonic_StateAirAttack(PlayerActor *p);
void PlayerSonic_StateBoundAttackWindup(PlayerActor *p);
void PlayerSonic_StateBoundAttackDive(PlayerActor *p);
void PlayerSonic_StateBoundAttackRebound(PlayerActor *p);
void PlayerCream_StateUmbrellaGlide(PlayerActor *p);
void PlayerState_TrickUpCreamTails(PlayerActor *p);
void PlayerCream_UpdateFlyingAnim(PlayerActor *p);
void PlayerCream_StartWaterFloatLookUp(PlayerActor *p);
void PlayerCream_StateWaterFloat(PlayerActor *p);
void PlayerCream_StateUmbrellaGlideEnd(PlayerActor *p);
void PlayerCream_EnterGroundCheeseAttack(PlayerActor *p, u16);
void PlayerCream_EnterAirCheeseAttack(PlayerActor *p, u16);
void PlayerCream_StateGroundPoundWindup(PlayerActor *p);
void PlayerCream_StateGroundPoundFall(PlayerActor *p);
void PlayerTails_StateTailSpinEnd(PlayerActor *p);
void PlayerTails_StateTailSpinRecovery(PlayerActor *p);
void PlayerTails_UpdateFlyingAnim(PlayerActor *p);
void PlayerTails_UpdateVerticalFlightAnim(PlayerActor *p);
void PlayerTails_StateGlide(PlayerActor *p);
void PlayerTails_UpdateGlideAnim(PlayerActor *p);
void PlayerTails_UpdateSwimmingAnim(PlayerActor *p);
void PlayerTails_StateDashSwim(PlayerActor *p);
void PlayerTails_StateFlightTailAttack(PlayerActor *p);
void PlayerTails_UpdateDashSwimControl(PlayerActor *p);
void PlayerTails_UpdateDashSwimAnim(PlayerActor *p);
void PlayerTails_StateGlideFall(PlayerActor *p);
void PlayerTails_ApplyDampedAirControl(PlayerActor *p);
void PlayerTails_UpdateAttackFlightAnim(PlayerActor *p);
void PlayerTails_UpdateDashSwimCollision(PlayerActor *p);
void PlayerTails_SwitchToFlightOutOfWater(PlayerActor *p);
void PlayerTails_SwitchToSwimInWater(PlayerActor *p);
void PlayerKnuckles_StateWaterFloat(PlayerActor *p);
s32 PlayerKnuckles_ProbeClimbWall(PlayerActor *);
void PlayerKnuckles_HandleGlideInput(PlayerActor *p);
void PlayerKnuckles_StateAirPunchRise(PlayerActor *p);
void PlayerKnuckles_UpdateGlideAnim(PlayerActor *p);
void PlayerKnuckles_UpdateAirPunchGlideAnim(PlayerActor *p);
void PlayerKnuckles_UpdateGlideMotion(PlayerActor *p);
bool16 PlayerKnuckles_UpdateGlideCollision(PlayerActor *p);
void PlayerKnuckles_SnapGlideToWall(PlayerActor *p);
void PlayerKnuckles_StartWallClimb(PlayerActor *p);
void PlayerKnuckles_StateDropFall(PlayerActor *p);
void PlayerKnuckles_StateAirPunchHold(PlayerActor *p);
void PlayerKnuckles_StateGlideSlide(PlayerActor *p);
void PlayerKnuckles_StartClimbOverLedge(PlayerActor *);
void PlayerKnuckles_StartWallSpindash(PlayerActor *p);
void PlayerKnuckles_StartWaterLookUp(PlayerActor *p);
void PlayerKnuckles_EnterDrop(PlayerActor *p);

void PlayerKnuckles_UpdateWallClimb(PlayerActor *p);
void PlayerKnuckles_StateClimbOverLedge(PlayerActor *p);
void PlayerKnuckles_StateWallSpinDash(PlayerActor *p);
void PlayerKnuckles_StateWaterFloatLookUp(PlayerActor *p);
void PlayerKnuckles_UpdateSwimGlideAnim(PlayerActor *p);
void PlayerKnuckles_HandleAirPunchGlideInput(PlayerActor *p);
void PlayerKnuckles_UpdateGlideSlide(PlayerActor *p);
void PlayerKnuckles_StateAirPunchGlide(PlayerActor *p);
void PlayerAmy_StateSlideAttack(PlayerActor *p);
void PlayerAmy_StateCrouchLeap(PlayerActor *p);
void PlayerAmy_StateAirDash(PlayerActor *p);

void PlayerKnuckles_StateGlide(PlayerActor *p);
void PlayerKnuckles_UpdateGlideMotion(PlayerActor *p); /* extern */
void Player_RestoreStandingFromAir(PlayerActor *); /* extern */
void Player_SetHitboxSize(PlayerActor *p, s8 spriteOffsetX, s8 spriteOffsetY); /* extern */
void PlayerKnuckles_StateUppercutWindup(PlayerActor *p); /* extern */
void PlayerKnuckles_InitGlideMotion(PlayerActor *); /* extern */
void PlayerKnuckles_StateGlide(PlayerActor *p); /* extern */
void PlayerKnuckles_HandleSwimGlideInput(PlayerActor *); /* extern */
void PlayerKnuckles_GlideSlideFollowFloor(PlayerActor *); /* extern */
void PlayerKnuckles_StateWallClimb(PlayerActor *p); /* extern */
void PlayerKnuckles_StateKnuckleheadLandingRoll(PlayerActor *p); /* static */
void PlayerKnuckles_StatePunchComboFirst(PlayerActor *p); /* static */
void PlayerKnuckles_StatePunchComboSecond(PlayerActor *p); /* static */
void PlayerKnuckles_StateDrillClawWindup(PlayerActor *p); /* static */
void PlayerKnuckles_StateDrillClawFall(PlayerActor *p); /* static */
void PlayerKnuckles_StateDrillClawLanding(PlayerActor *p); /* static */
void PlayerKnuckles_StateSwimGlide(PlayerActor *p); /* static */
void PlayerAmy_StateHammerDropBounce(PlayerActor *p); /* extern */
void PlayerAmy_StateAirPauseLeap(PlayerActor *p); /* extern */
void PlayerAmy_StateSlideAttackEnd(PlayerActor *p); /* extern */
void PlayerAmy_StateSpindash(PlayerActor *p); /* static */
void PlayerAmy_StateSlideAttack(PlayerActor *p); /* static */

void PlayerAmy_StateAirHammer(PlayerActor *p);

extern void PlayerSonic_StartJumpDash(PlayerActor *p);

extern void PlayerMp_BounceOffPlayer(PlayerActor *p, u32 hitFlags);
s32 Player_CalcPlayerContact(PlayerActor *playerA, s16 hbIndexA, PlayerActor *playerB, s16 hbIndexB);
extern void SinglePakChao_AttachToPlayer(PlayerActor *p);

extern u16 kGameMedalTimeThresholds[][2];
extern u16 kCameraMapLimits[][2];

#endif // INC_GAME_SHARED_STAGE_PLAYER_CALLBACKS_H