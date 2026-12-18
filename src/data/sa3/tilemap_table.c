#include "global.h"
#include "core.h"

#include "constants/tilemaps.h"

extern struct StageMapHeader zone_1_act_dummy_fg0;
extern struct StageMapHeader zone_1_act_dummy_fg1;
extern struct StageMapHeader zone_1_act_dummy_bg0;
extern struct StageMapHeader zone_1_act_dummy_bg1;
extern struct StageMapHeader kStageMap1ActSpecialFg0;
extern struct StageMapHeader kStageMap1ActSpecialFg1;
extern const TilemapAsset kStageMap1ActSpecialBg0;
extern struct StageMapHeader zone_1_act_special_bg1;
extern struct StageMapHeader kStageMap1ActHubFg0;
extern struct StageMapHeader kStageMap1ActHubFg1;
extern struct StageMapHeader kStageMap1ActHubBg0;
extern struct StageMapHeader zone_1_act_hub_bg1;
extern struct StageMapHeader kStageMap1Act1Fg0;
extern struct StageMapHeader kStageMap1Act1Fg1;
extern struct StageMapHeader kStageMap1Act1Bg0;
extern struct StageMapHeader kStageMap1Act1Bg1;
extern struct StageMapHeader kStageMap1Act2Fg0;
extern struct StageMapHeader kStageMap1Act2Fg1;
extern struct StageMapHeader zone_1_act_2_bg0;
extern struct StageMapHeader zone_1_act_2_bg1;
extern struct StageMapHeader kStageMap1Act3Fg0;
extern struct StageMapHeader kStageMap1Act3Fg1;
extern struct StageMapHeader zone_1_act_3_bg0;
extern struct StageMapHeader zone_1_act_3_bg1;
extern struct StageMapHeader zone_1_act_4_fg0;
extern struct StageMapHeader zone_1_act_4_fg1;
extern struct StageMapHeader zone_1_act_4_bg0;
extern struct StageMapHeader zone_1_act_4_bg1;
extern struct StageMapHeader kStageMap1ActBossFg0;
extern struct StageMapHeader kStageMap1ActBossFg1;
extern struct StageMapHeader zone_1_act_boss_bg0;
extern struct StageMapHeader zone_1_act_boss_bg1;
extern struct StageMapHeader kStageMap1ActBonusCapsuleFg0;
extern struct StageMapHeader kStageMap1ActBonusCapsuleFg1;
extern struct StageMapHeader kStageMap1ActBonusCapsuleBg0;
extern struct StageMapHeader zone_1_act_bonus_capsule_bg1;
extern struct StageMapHeader kStageMap1ActBonusEnemyFg0;
extern struct StageMapHeader kStageMap1ActBonusEnemyFg1;
extern struct StageMapHeader zone_1_act_bonus_enemy_bg0;
extern struct StageMapHeader zone_1_act_bonus_enemy_bg1;
extern struct StageMapHeader zone_2_act_dummy_fg0;
extern struct StageMapHeader zone_2_act_dummy_fg1;
extern struct StageMapHeader zone_2_act_dummy_bg0;
extern struct StageMapHeader zone_2_act_dummy_bg1;
extern struct StageMapHeader kStageMap2ActSpecialFg0;
extern struct StageMapHeader kStageMap2ActSpecialFg1;
extern struct StageMapHeader kStageMap2ActSpecialBg0;
extern struct StageMapHeader zone_2_act_special_bg1;
extern struct StageMapHeader kStageMap2ActHubFg0;
extern struct StageMapHeader kStageMap2ActHubFg1;
extern struct StageMapHeader kStageMap2ActHubBg0;
extern struct StageMapHeader zone_2_act_hub_bg1;
extern struct StageMapHeader kStageMap2Act1Fg0;
extern struct StageMapHeader kStageMap2Act1Fg1;
extern struct StageMapHeader kStageMap2Act1Bg0;
extern struct StageMapHeader kStageMap2Act1Bg1;
extern struct StageMapHeader kStageMap2Act2Fg0;
extern struct StageMapHeader kStageMap2Act2Fg1;
extern struct StageMapHeader zone_2_act_2_bg0;
extern struct StageMapHeader zone_2_act_2_bg1;
extern struct StageMapHeader kStageMap2Act3Fg0;
extern struct StageMapHeader kStageMap2Act3Fg1;
extern struct StageMapHeader zone_2_act_3_bg0;
extern struct StageMapHeader zone_2_act_3_bg1;
extern struct StageMapHeader zone_2_act_4_fg0;
extern struct StageMapHeader zone_2_act_4_fg1;
extern struct StageMapHeader zone_2_act_4_bg0;
extern struct StageMapHeader zone_2_act_4_bg1;
extern struct StageMapHeader kStageMap2ActBossFg0;
extern struct StageMapHeader kStageMap2ActBossFg1;
extern struct StageMapHeader zone_2_act_boss_bg0;
extern struct StageMapHeader zone_2_act_boss_bg1;
extern struct StageMapHeader zone_2_act_bonus_capsule_fg0;
extern struct StageMapHeader zone_2_act_bonus_capsule_fg1;
extern struct StageMapHeader zone_2_act_bonus_capsule_bg0;
extern struct StageMapHeader zone_2_act_bonus_capsule_bg1;
extern struct StageMapHeader kStageMap2ActBonusEnemyFg0;
extern struct StageMapHeader kStageMap2ActBonusEnemyFg1;
extern struct StageMapHeader zone_2_act_bonus_enemy_bg0;
extern struct StageMapHeader zone_2_act_bonus_enemy_bg1;
extern struct StageMapHeader zone_3_act_dummy_fg0;
extern struct StageMapHeader zone_3_act_dummy_fg1;
extern struct StageMapHeader zone_3_act_dummy_bg0;
extern struct StageMapHeader zone_3_act_dummy_bg1;
extern struct StageMapHeader zone_3_act_special_fg0;
extern struct StageMapHeader zone_3_act_special_fg1;
extern struct StageMapHeader zone_3_act_special_bg0;
extern struct StageMapHeader zone_3_act_special_bg1;
extern struct StageMapHeader kStageMap3ActHubFg0;
extern struct StageMapHeader kStageMap3ActHubFg1;
extern struct StageMapHeader kStageMap3ActHubBg0;
extern struct StageMapHeader zone_3_act_hub_bg1;
extern struct StageMapHeader kStageMap3Act1Fg0;
extern struct StageMapHeader kStageMap3Act1Fg1;
extern struct StageMapHeader kStageMap3Act1Bg0;
extern struct StageMapHeader kStageMap3Act1Bg1;
extern struct StageMapHeader kStageMap3Act2Fg0;
extern struct StageMapHeader kStageMap3Act2Fg1;
extern struct StageMapHeader zone_3_act_2_bg0;
extern struct StageMapHeader zone_3_act_2_bg1;
extern struct StageMapHeader kStageMap3Act3Fg0;
extern struct StageMapHeader kStageMap3Act3Fg1;
extern struct StageMapHeader zone_3_act_3_bg0;
extern struct StageMapHeader zone_3_act_3_bg1;
extern struct StageMapHeader zone_3_act_4_fg0;
extern struct StageMapHeader zone_3_act_4_fg1;
extern struct StageMapHeader zone_3_act_4_bg0;
extern struct StageMapHeader zone_3_act_4_bg1;
extern struct StageMapHeader kStageMap3ActBossFg0;
extern struct StageMapHeader kStageMap3ActBossFg1;
extern struct StageMapHeader zone_3_act_boss_bg0;
extern struct StageMapHeader zone_3_act_boss_bg1;
extern struct StageMapHeader zone_3_act_bonus_capsule_fg0;
extern struct StageMapHeader zone_3_act_bonus_capsule_fg1;
extern struct StageMapHeader zone_3_act_bonus_capsule_bg0;
extern struct StageMapHeader zone_3_act_bonus_capsule_bg1;
extern struct StageMapHeader kStageMap3ActBonusEnemyFg0;
extern struct StageMapHeader kStageMap3ActBonusEnemyFg1;
extern struct StageMapHeader zone_3_act_bonus_enemy_bg0;
extern struct StageMapHeader zone_3_act_bonus_enemy_bg1;
extern struct StageMapHeader zone_4_act_dummy_fg0;
extern struct StageMapHeader zone_4_act_dummy_fg1;
extern struct StageMapHeader zone_4_act_dummy_bg0;
extern struct StageMapHeader zone_4_act_dummy_bg1;
extern struct StageMapHeader zone_4_act_special_fg0;
extern struct StageMapHeader zone_4_act_special_fg1;
extern struct StageMapHeader zone_4_act_special_bg0;
extern struct StageMapHeader zone_4_act_special_bg1;
extern struct StageMapHeader kStageMap4ActHubFg0;
extern struct StageMapHeader kStageMap4ActHubFg1;
extern struct StageMapHeader kStageMap4ActHubBg0;
extern struct StageMapHeader zone_4_act_hub_bg1;
extern struct StageMapHeader kStageMap4Act1Fg0;
extern struct StageMapHeader kStageMap4Act1Fg1;
extern struct StageMapHeader kStageMap4Act1Bg0;
extern struct StageMapHeader kStageMap4Act1Bg1;
extern struct StageMapHeader kStageMap4Act2Fg0;
extern struct StageMapHeader kStageMap4Act2Fg1;
extern struct StageMapHeader zone_4_act_2_bg0;
extern struct StageMapHeader zone_4_act_2_bg1;
extern struct StageMapHeader kStageMap4Act3Fg0;
extern struct StageMapHeader kStageMap4Act3Fg1;
extern struct StageMapHeader zone_4_act_3_bg0;
extern struct StageMapHeader zone_4_act_3_bg1;
extern struct StageMapHeader zone_4_act_4_fg0;
extern struct StageMapHeader zone_4_act_4_fg1;
extern struct StageMapHeader zone_4_act_4_bg0;
extern struct StageMapHeader zone_4_act_4_bg1;
extern struct StageMapHeader kStageMap4ActBossFg0;
extern struct StageMapHeader kStageMap4ActBossFg1;
extern struct StageMapHeader zone_4_act_boss_bg0;
extern struct StageMapHeader zone_4_act_boss_bg1;
extern struct StageMapHeader zone_4_act_bonus_capsule_fg0;
extern struct StageMapHeader zone_4_act_bonus_capsule_fg1;
extern struct StageMapHeader zone_4_act_bonus_capsule_bg0;
extern struct StageMapHeader zone_4_act_bonus_capsule_bg1;
extern struct StageMapHeader kStageMap4ActBonusEnemyFg0;
extern struct StageMapHeader kStageMap4ActBonusEnemyFg1;
extern struct StageMapHeader zone_4_act_bonus_enemy_bg0;
extern struct StageMapHeader zone_4_act_bonus_enemy_bg1;
extern struct StageMapHeader zone_5_act_dummy_fg0;
extern struct StageMapHeader zone_5_act_dummy_fg1;
extern struct StageMapHeader zone_5_act_dummy_bg0;
extern struct StageMapHeader zone_5_act_dummy_bg1;
extern struct StageMapHeader zone_5_act_special_fg0;
extern struct StageMapHeader zone_5_act_special_fg1;
extern struct StageMapHeader zone_5_act_special_bg0;
extern struct StageMapHeader zone_5_act_special_bg1;
extern struct StageMapHeader kStageMap5ActHubFg0;
extern struct StageMapHeader kStageMap5ActHubFg1;
extern struct StageMapHeader kStageMap5ActHubBg0;
extern struct StageMapHeader zone_5_act_hub_bg1;
extern struct StageMapHeader kStageMap5Act1Fg0;
extern struct StageMapHeader kStageMap5Act1Fg1;
extern struct StageMapHeader kStageMap5Act1Bg0;
extern struct StageMapHeader kStageMap5Act1Bg1;
extern struct StageMapHeader kStageMap5Act2Fg0;
extern struct StageMapHeader kStageMap5Act2Fg1;
extern struct StageMapHeader zone_5_act_2_bg0;
extern struct StageMapHeader zone_5_act_2_bg1;
extern struct StageMapHeader kStageMap5Act3Fg0;
extern struct StageMapHeader kStageMap5Act3Fg1;
extern struct StageMapHeader zone_5_act_3_bg0;
extern struct StageMapHeader zone_5_act_3_bg1;
extern struct StageMapHeader zone_5_act_4_fg0;
extern struct StageMapHeader zone_5_act_4_fg1;
extern struct StageMapHeader zone_5_act_4_bg0;
extern struct StageMapHeader zone_5_act_4_bg1;
extern struct StageMapHeader kStageMap5ActBossFg0;
extern struct StageMapHeader kStageMap5ActBossFg1;
extern struct StageMapHeader kStageMap5ActBossBg0;
extern struct StageMapHeader zone_5_act_boss_bg1;
extern struct StageMapHeader zone_5_act_bonus_capsule_fg0;
extern struct StageMapHeader zone_5_act_bonus_capsule_fg1;
extern struct StageMapHeader zone_5_act_bonus_capsule_bg0;
extern struct StageMapHeader zone_5_act_bonus_capsule_bg1;
extern struct StageMapHeader kStageMap5ActBonusEnemyFg0;
extern struct StageMapHeader kStageMap5ActBonusEnemyFg1;
extern struct StageMapHeader zone_5_act_bonus_enemy_bg0;
extern struct StageMapHeader zone_5_act_bonus_enemy_bg1;
extern struct StageMapHeader zone_6_act_dummy_fg0;
extern struct StageMapHeader zone_6_act_dummy_fg1;
extern struct StageMapHeader zone_6_act_dummy_bg0;
extern struct StageMapHeader zone_6_act_dummy_bg1;
extern struct StageMapHeader zone_6_act_special_fg0;
extern struct StageMapHeader zone_6_act_special_fg1;
extern struct StageMapHeader zone_6_act_special_bg0;
extern struct StageMapHeader zone_6_act_special_bg1;
extern struct StageMapHeader kStageMap6ActHubFg0;
extern struct StageMapHeader kStageMap6ActHubFg1;
extern struct StageMapHeader kStageMap6ActHubBg0;
extern struct StageMapHeader zone_6_act_hub_bg1;
extern struct StageMapHeader kStageMap6Act1Fg0;
extern struct StageMapHeader kStageMap6Act1Fg1;
extern struct StageMapHeader kStageMap6Act1Bg0;
extern struct StageMapHeader kStageMap6Act1Bg1;
extern struct StageMapHeader kStageMap6Act2Fg0;
extern struct StageMapHeader kStageMap6Act2Fg1;
extern struct StageMapHeader zone_6_act_2_bg0;
extern struct StageMapHeader zone_6_act_2_bg1;
extern struct StageMapHeader kStageMap6Act3Fg0;
extern struct StageMapHeader kStageMap6Act3Fg1;
extern struct StageMapHeader zone_6_act_3_bg0;
extern struct StageMapHeader zone_6_act_3_bg1;
extern struct StageMapHeader zone_6_act_4_fg0;
extern struct StageMapHeader zone_6_act_4_fg1;
extern struct StageMapHeader zone_6_act_4_bg0;
extern struct StageMapHeader zone_6_act_4_bg1;
extern struct StageMapHeader kStageMap6ActBossFg0;
extern struct StageMapHeader kStageMap6ActBossFg1;
extern struct StageMapHeader zone_6_act_boss_bg0;
extern struct StageMapHeader zone_6_act_boss_bg1;
extern struct StageMapHeader zone_6_act_bonus_capsule_fg0;
extern struct StageMapHeader zone_6_act_bonus_capsule_fg1;
extern struct StageMapHeader zone_6_act_bonus_capsule_bg0;
extern struct StageMapHeader zone_6_act_bonus_capsule_bg1;
extern struct StageMapHeader kStageMap6ActBonusEnemyFg0;
extern struct StageMapHeader kStageMap6ActBonusEnemyFg1;
extern struct StageMapHeader zone_6_act_bonus_enemy_bg0;
extern struct StageMapHeader zone_6_act_bonus_enemy_bg1;
extern struct StageMapHeader zone_7_act_dummy_fg0;
extern struct StageMapHeader zone_7_act_dummy_fg1;
extern struct StageMapHeader zone_7_act_dummy_bg0;
extern struct StageMapHeader zone_7_act_dummy_bg1;
extern struct StageMapHeader zone_7_act_special_fg0;
extern struct StageMapHeader zone_7_act_special_fg1;
extern struct StageMapHeader zone_7_act_special_bg0;
extern struct StageMapHeader zone_7_act_special_bg1;
extern struct StageMapHeader kStageMap7ActHubFg0;
extern struct StageMapHeader kStageMap7ActHubFg1;
extern struct StageMapHeader kStageMap7ActHubBg0;
extern struct StageMapHeader zone_7_act_hub_bg1;
extern struct StageMapHeader kStageMap7Act1Fg0;
extern struct StageMapHeader kStageMap7Act1Fg1;
extern struct StageMapHeader kStageMap7Act1Bg0;
extern struct StageMapHeader zone_7_act_1_bg1;
extern struct StageMapHeader kStageMap7Act2Fg0;
extern struct StageMapHeader kStageMap7Act2Fg1;
extern struct StageMapHeader zone_7_act_2_bg0;
extern struct StageMapHeader zone_7_act_2_bg1;
extern struct StageMapHeader kStageMap7Act3Fg0;
extern struct StageMapHeader kStageMap7Act3Fg1;
extern struct StageMapHeader zone_7_act_3_bg0;
extern struct StageMapHeader zone_7_act_3_bg1;
extern struct StageMapHeader zone_7_act_4_fg0;
extern struct StageMapHeader zone_7_act_4_fg1;
extern struct StageMapHeader zone_7_act_4_bg0;
extern struct StageMapHeader zone_7_act_4_bg1;
extern struct StageMapHeader kStageMap7ActBossFg0;
extern struct StageMapHeader kStageMap7ActBossFg1;
extern struct StageMapHeader kStageMap7ActBossBg0;
extern struct StageMapHeader kStageMap7ActBossBg1;
extern struct StageMapHeader zone_7_act_bonus_capsule_fg0;
extern struct StageMapHeader zone_7_act_bonus_capsule_fg1;
extern struct StageMapHeader zone_7_act_bonus_capsule_bg0;
extern struct StageMapHeader zone_7_act_bonus_capsule_bg1;
extern struct StageMapHeader kStageMap7ActBonusEnemyFg0;
extern struct StageMapHeader kStageMap7ActBonusEnemyFg1;
extern struct StageMapHeader zone_7_act_bonus_enemy_bg0;
extern struct StageMapHeader zone_7_act_bonus_enemy_bg1;
extern struct StageMapHeader zone_final_act_dummy_fg0;
extern struct StageMapHeader zone_final_act_dummy_fg1;
extern struct StageMapHeader zone_final_act_dummy_bg0;
extern struct StageMapHeader zone_final_act_dummy_bg1;
extern struct StageMapHeader kStageMapFinalActAltarEmeraldFg0;
extern struct StageMapHeader kStageMapFinalActAltarEmeraldFg1;
extern struct StageMapHeader kStageMapFinalActAltarEmeraldBg0;
extern struct StageMapHeader zone_final_act_altar_emerald_bg1;
extern struct StageMapHeader kStageMapFinalActNonaggressionFg0;
extern struct StageMapHeader kStageMapFinalActNonaggressionFg1;
extern struct StageMapHeader kStageMapFinalActNonaggressionBg0;
extern struct StageMapHeader kStageMapFinalActNonaggressionBg1;
extern struct StageMapHeader kTilemapTitleScreenBg0;
extern struct StageMapHeader kTilemapUnreferenced293;
extern struct StageMapHeader kTilemapUnreferenced294;
extern struct StageMapHeader kTilemapUnreferenced295;
extern struct StageMapHeader kTilemapUnreferenced296;
extern struct StageMapHeader kTilemapUnreferenced297;
extern struct StageMapHeader kTilemapUnreferenced298;
extern struct StageMapHeader kTilemapOpeningBg1A;
extern struct StageMapHeader kTilemapOpeningBg2A;
extern struct StageMapHeader kTilemapOpeningBg2B;
extern struct StageMapHeader kTilemapOpeningBg1B;
extern struct StageMapHeader kTilemapOpeningBg0A;
extern struct StageMapHeader kTilemapOpeningBg2C;
extern struct StageMapHeader kMasterEmeraldAltar;
extern struct StageMapHeader altar_emerald_bg_copy;
extern struct StageMapHeader kTilemapCreditsBgA;
extern struct StageMapHeader kTilemapUnreferenced308;
extern struct StageMapHeader kTilemapUnreferenced309;
extern struct StageMapHeader kTilemapUnreferenced310;
extern struct StageMapHeader kTilemapUnreferenced311;
extern struct StageMapHeader kTilemapUnreferenced312;
extern struct StageMapHeader kTilemapUnreferenced313;
extern struct StageMapHeader kTilemapUnreferenced314;
extern struct StageMapHeader kTilemapUnreferenced315;
extern struct StageMapHeader kTilemapUnreferenced316;
extern struct StageMapHeader kTilemapUnreferenced317;
extern struct StageMapHeader kTilemapUnreferenced318;
extern struct StageMapHeader kTilemapUnreferenced319;
extern struct StageMapHeader kTilemapCreditsBgB;
extern struct StageMapHeader kTilemapUnreferenced321;
extern struct StageMapHeader kTilemapUnreferenced322;
extern struct StageMapHeader kTilemapUnreferenced323;
extern struct StageMapHeader kTilemapUnreferenced324;
extern struct StageMapHeader kTilemapUnreferenced325;
extern struct StageMapHeader kTilemapUnreferenced326;
extern struct StageMapHeader kTilemapUnreferenced327;
extern struct StageMapHeader kTilemapUnreferenced328;
extern struct StageMapHeader kTilemapUnreferenced329;
extern struct StageMapHeader kTilemapUnreferenced330;
extern struct StageMapHeader kTilemapUnreferenced331;
extern struct StageMapHeader kTilemapUnreferenced332;
extern struct StageMapHeader kTilemapUnreferenced333;
extern struct StageMapHeader kTilemapUnreferenced334;
extern struct StageMapHeader kTilemapUnreferenced335;
extern struct StageMapHeader kTilemapUnreferenced336;
extern struct StageMapHeader kTilemapUnreferenced337;
extern struct StageMapHeader kTilemapUnreferenced338;
extern struct StageMapHeader kTilemapUnreferenced339;
extern struct StageMapHeader kTilemapUnreferenced340;
extern struct StageMapHeader kTilemapUnreferenced341;
extern struct StageMapHeader kTilemapCreditsBg1C;
extern struct StageMapHeader kTilemapMainMenuBg0;
extern struct StageMapHeader kTilemapMainMenuBg1;
extern struct StageMapHeader kTilemapUnreferenced345;
extern struct StageMapHeader kTilemapUnreferenced346;
extern struct StageMapHeader kTilemapUnreferenced347;
extern struct StageMapHeader kTilemapUnreferenced348;
extern struct StageMapHeader kTilemapOptionsBg0;
extern struct StageMapHeader kTilemapOptionsBg1;
extern struct StageMapHeader kTilemapRecordScreenBg0;
extern struct StageMapHeader kTilemapNameEntryBg1;
extern struct StageMapHeader kTilemapTimeRecordBg0;
extern struct StageMapHeader kTilemapTimeRecordBg1;
extern struct StageMapHeader kTilemapTimeRecordBg2;
extern struct StageMapHeader kTilemapVsRecordBg2;
extern struct StageMapHeader kTilemapOptionsBg1Alt;
extern struct StageMapHeader kTilemapOptionsBg2;
extern struct StageMapHeader kTilemapTxtCharselectBackdrop;
extern struct StageMapHeader kTilemapAffCharselectNameSonic;
extern struct StageMapHeader kTilemapAffCharselectNameCream;
extern struct StageMapHeader kTilemapAffCharselectNameTails;
extern struct StageMapHeader kTilemapAffCharselectNameKnuckles;
extern struct StageMapHeader kTilemapAffCharselectNameAmy;
extern struct StageMapHeader kTilemapTxtCharselectNameSonic;
extern struct StageMapHeader kTilemapTxtCharselectNameCream;
extern struct StageMapHeader kTilemapTxtCharselectNameTails;
extern struct StageMapHeader kTilemapTxtCharselectNameKnuckles;
extern struct StageMapHeader kTilemapTxtCharselectNameAmy;
extern struct StageMapHeader kTilemapAffCharselectOk;
extern struct StageMapHeader kTilemapAffCharselectQmarks;
extern struct StageMapHeader kTilemapCharselectNameQuestionMarks;
extern struct StageMapHeader kTilemapMultiVsBackdrop;
extern struct StageMapHeader kTilemapTimeRecordDetailBg;
extern struct StageMapHeader kTilemapUnreferenced375;
extern struct StageMapHeader kTilemapUnreferenced376;
extern struct StageMapHeader kTilemapUnreferenced377;
extern struct StageMapHeader kTilemapUnreferenced378;
extern struct StageMapHeader kTilemapUnreferenced379;
extern struct StageMapHeader kTilemapUnreferenced380;
extern struct StageMapHeader kTilemapUnreferenced381;
extern struct StageMapHeader kTilemapUnreferenced382;
extern struct StageMapHeader kTilemapUnreferenced383;
extern struct StageMapHeader kTilemapUnreferenced384;
extern struct StageMapHeader kTilemapUnreferenced385;
extern struct StageMapHeader kTilemapUnreferenced386;
extern struct StageMapHeader kTilemapUnreferenced387;
extern struct StageMapHeader kTilemapUnreferenced388;
extern struct StageMapHeader kTilemapUnreferenced389;
extern struct StageMapHeader kTilemapUnreferenced390;
extern struct StageMapHeader kTilemapUnreferenced391;
extern struct StageMapHeader kTilemapUnreferenced392;
extern struct StageMapHeader kTilemapMultiConnectionPending;
extern struct StageMapHeader kTilemapMultiConnectionError;
extern struct StageMapHeader kTilemapMultiConnectionSuccess;
extern struct StageMapHeader kTilemapMultiSinglePakTransferMaster;
extern struct StageMapHeader kNotificationPleaseWaitJp;
extern struct StageMapHeader kNotificationPleaseWaitEn;
extern struct StageMapHeader kNotificationPleaseWaitDe;
extern struct StageMapHeader kNotificationPleaseWaitFr;
extern struct StageMapHeader kNotificationPleaseWaitEs;
extern struct StageMapHeader kNotificationPleaseWaitIt;
extern struct StageMapHeader kNotificationUnlockedKnucklesJp;
extern struct StageMapHeader kNotificationUnlockedKnucklesEn;
extern struct StageMapHeader kNotificationUnlockedKnucklesDe;
extern struct StageMapHeader kNotificationUnlockedKnucklesFr;
extern struct StageMapHeader kNotificationUnlockedKnucklesEs;
extern struct StageMapHeader kNotificationUnlockedKnucklesIt;
extern struct StageMapHeader kNotificationUnlockedCreamJp;
extern struct StageMapHeader kNotificationUnlockedCreamEn;
extern struct StageMapHeader kNotificationUnlockedCreamDe;
extern struct StageMapHeader kNotificationUnlockedCreamFr;
extern struct StageMapHeader kNotificationUnlockedCreamEs;
extern struct StageMapHeader kNotificationUnlockedCreamIt;
extern struct StageMapHeader kNotificationUnlockedAmyJp;
extern struct StageMapHeader kNotificationUnlockedAmyEn;
extern struct StageMapHeader kNotificationUnlockedAmyDe;
extern struct StageMapHeader kNotificationUnlockedAmyFr;
extern struct StageMapHeader kNotificationUnlockedAmyEs;
extern struct StageMapHeader kNotificationUnlockedAmyIt;
extern struct StageMapHeader kTilemapUnreferenced421;
extern struct StageMapHeader kTilemapStageIntroBg;
extern struct StageMapHeader kTilemapOpeningBg1C;
extern struct StageMapHeader kTilemapOpeningBg2D;
extern struct StageMapHeader kTilemapOpeningBg0B;
extern struct StageMapHeader kTilemapOpeningBg0C;
extern struct StageMapHeader kTilemapSpecialStageBg1;
extern struct StageMapHeader kTilemapUnreferenced428;
extern struct StageMapHeader kTilemapUnreferenced429;
extern struct StageMapHeader kTilemapUnreferenced430;
extern struct StageMapHeader kTilemapUnreferenced431;
extern struct StageMapHeader kTilemapUnreferenced432;
extern struct StageMapHeader kTilemapUnreferenced433;
extern struct StageMapHeader kTilemapSpecialStageZone1Bg;
extern struct StageMapHeader kTilemapSpecialStageZone2Bg;
extern struct StageMapHeader kTilemapSpecialStageZone3Bg;
extern struct StageMapHeader kTilemapSpecialStageZone4Bg;
extern struct StageMapHeader kTilemapSpecialStageZone5Bg;
extern struct StageMapHeader kTilemapSpecialStageZone6Bg;
extern struct StageMapHeader kTilemapSpecialStageZone7Bg;
extern struct StageMapHeader kTilemapChaoPlaygroundLang0;
extern struct StageMapHeader kTilemapChaoPlaygroundLang1;
extern struct StageMapHeader kTilemapChaoPlaygroundLang2;
extern struct StageMapHeader kTilemapChaoPlaygroundLang3;
extern struct StageMapHeader kTilemapChaoPlaygroundLang4;
extern struct StageMapHeader kTilemapChaoPlaygroundLang5;
extern struct StageMapHeader kNotificationChaoMapJp;
extern struct StageMapHeader kNotificationChaoMapEn;
extern struct StageMapHeader kNotificationChaoMapDe;
extern struct StageMapHeader kNotificationChaoMapFr;
extern struct StageMapHeader kNotificationChaoMapEs;
extern struct StageMapHeader kNotificationChaoMapIt;
extern struct StageMapHeader kTilemapChaoMapList;
extern struct StageMapHeader kTilemapChaoMapBg;
extern struct StageMapHeader kInstructionsBonusCapsuleJp;
extern struct StageMapHeader kInstructionsBonusCapsuleEn;
extern struct StageMapHeader kInstructionsBonusCapsuleDe;
extern struct StageMapHeader kInstructionsBonusCapsuleFr;
extern struct StageMapHeader kInstructionsBonusCapsuleEs;
extern struct StageMapHeader kInstructionsBonusCapsuleIt;
extern struct StageMapHeader kInstructionsBonusEnemiesJp;
extern struct StageMapHeader kInstructionsBonusEnemiesEn;
extern struct StageMapHeader kInstructionsBonusEnemiesDe;
extern struct StageMapHeader kInstructionsBonusEnemiesFr;
extern struct StageMapHeader kInstructionsBonusEnemiesEs;
extern struct StageMapHeader kInstructionsBonusEnemiesIt;
extern struct StageMapHeader kHyperEggrobo;
extern struct StageMapHeader unknown_laser_beam;

const TilemapAsset *const kTilemapRegistry[] = {
    [0] = NULL,
    [1] = NULL,
    [2] = NULL,
    [3] = NULL,
    [4] = (TilemapAsset * const)&kStageMap1ActSpecialFg0,
    [5] = (TilemapAsset * const)&kStageMap1ActSpecialFg1,
    [6] = &kStageMap1ActSpecialBg0,
    [7] = NULL,
    [8] = (TilemapAsset * const)&kStageMap1ActHubFg0,
    [9] = (TilemapAsset * const)&kStageMap1ActHubFg1,
    [10] = (TilemapAsset * const)&kStageMap1ActHubBg0,
    [11] = NULL,
    [12] = (TilemapAsset * const)&kStageMap1Act1Fg0,
    [13] = (TilemapAsset * const)&kStageMap1Act1Fg1,
    [14] = (TilemapAsset * const)&kStageMap1Act1Bg0,
    [15] = (TilemapAsset * const)&kStageMap1Act1Bg1,
    [16] = (TilemapAsset * const)&kStageMap1Act2Fg0,
    [17] = (TilemapAsset * const)&kStageMap1Act2Fg1,
    [18] = (TilemapAsset * const)&kStageMap1Act1Bg0,
    [19] = (TilemapAsset * const)&kStageMap1Act1Bg1,
    [20] = (TilemapAsset * const)&kStageMap1Act3Fg0,
    [21] = (TilemapAsset * const)&kStageMap1Act3Fg1,
    [22] = (TilemapAsset * const)&kStageMap1Act1Bg0,
    [23] = (TilemapAsset * const)&kStageMap1Act1Bg1,
    [24] = NULL,
    [25] = NULL,
    [26] = NULL,
    [27] = NULL,
    [28] = (TilemapAsset * const)&kStageMap1ActBossFg0,
    [29] = (TilemapAsset * const)&kStageMap1ActBossFg1,
    [30] = (TilemapAsset * const)&kStageMap1Act1Bg0,
    [31] = NULL,
    [32] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleFg0,
    [33] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleFg1,
    [34] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleBg0,
    [35] = NULL,
    [36] = (TilemapAsset * const)&kStageMap1ActBonusEnemyFg0,
    [37] = (TilemapAsset * const)&kStageMap1ActBonusEnemyFg1,
    [38] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleBg0,
    [39] = NULL,
    [40] = NULL,
    [41] = NULL,
    [42] = NULL,
    [43] = NULL,
    [44] = (TilemapAsset * const)&kStageMap2ActSpecialFg0,
    [45] = (TilemapAsset * const)&kStageMap2ActSpecialFg1,
    [46] = (TilemapAsset * const)&kStageMap2ActSpecialBg0,
    [47] = NULL,
    [48] = (TilemapAsset * const)&kStageMap2ActHubFg0,
    [49] = (TilemapAsset * const)&kStageMap2ActHubFg1,
    [50] = (TilemapAsset * const)&kStageMap2ActHubBg0,
    [51] = NULL,
    [52] = (TilemapAsset * const)&kStageMap2Act1Fg0,
    [53] = (TilemapAsset * const)&kStageMap2Act1Fg1,
    [54] = (TilemapAsset * const)&kStageMap2Act1Bg0,
    [55] = (TilemapAsset * const)&kStageMap2Act1Bg1,
    [56] = (TilemapAsset * const)&kStageMap2Act2Fg0,
    [57] = (TilemapAsset * const)&kStageMap2Act2Fg1,
    [58] = (TilemapAsset * const)&kStageMap2Act1Bg0,
    [59] = (TilemapAsset * const)&kStageMap2Act1Bg1,
    [60] = (TilemapAsset * const)&kStageMap2Act3Fg0,
    [61] = (TilemapAsset * const)&kStageMap2Act3Fg1,
    [62] = (TilemapAsset * const)&kStageMap2Act1Bg0,
    [63] = (TilemapAsset * const)&kStageMap2Act1Bg1,
    [64] = NULL,
    [65] = NULL,
    [66] = NULL,
    [67] = NULL,
    [68] = (TilemapAsset * const)&kStageMap2ActBossFg0,
    [69] = (TilemapAsset * const)&kStageMap2ActBossFg1,
    [70] = (TilemapAsset * const)&kStageMap2Act1Bg0,
    [71] = NULL,
    [72] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleFg0,
    [73] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleFg1,
    [74] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleBg0,
    [75] = NULL,
    [76] = (TilemapAsset * const)&kStageMap2ActBonusEnemyFg0,
    [77] = (TilemapAsset * const)&kStageMap2ActBonusEnemyFg1,
    [78] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleBg0,
    [79] = NULL,
    [80] = NULL,
    [81] = NULL,
    [82] = NULL,
    [83] = NULL,
    [84] = NULL,
    [85] = NULL,
    [86] = NULL,
    [87] = NULL,
    [88] = (TilemapAsset * const)&kStageMap3ActHubFg0,
    [89] = (TilemapAsset * const)&kStageMap3ActHubFg1,
    [90] = (TilemapAsset * const)&kStageMap3ActHubBg0,
    [91] = NULL,
    [92] = (TilemapAsset * const)&kStageMap3Act1Fg0,
    [93] = (TilemapAsset * const)&kStageMap3Act1Fg1,
    [94] = (TilemapAsset * const)&kStageMap3Act1Bg0,
    [95] = (TilemapAsset * const)&kStageMap3Act1Bg1,
    [96] = (TilemapAsset * const)&kStageMap3Act2Fg0,
    [97] = (TilemapAsset * const)&kStageMap3Act2Fg1,
    [98] = (TilemapAsset * const)&kStageMap3Act1Bg0,
    [99] = (TilemapAsset * const)&kStageMap3Act1Bg1,
    [100] = (TilemapAsset * const)&kStageMap3Act3Fg0,
    [101] = (TilemapAsset * const)&kStageMap3Act3Fg1,
    [102] = (TilemapAsset * const)&kStageMap3Act1Bg0,
    [103] = (TilemapAsset * const)&kStageMap3Act1Bg1,
    [104] = NULL,
    [105] = NULL,
    [106] = NULL,
    [107] = NULL,
    [108] = (TilemapAsset * const)&kStageMap3ActBossFg0,
    [109] = (TilemapAsset * const)&kStageMap3ActBossFg1,
    [110] = (TilemapAsset * const)&kStageMap3Act1Bg0,
    [111] = NULL,
    [112] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleFg0,
    [113] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleFg1,
    [114] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleBg0,
    [115] = NULL,
    [116] = (TilemapAsset * const)&kStageMap3ActBonusEnemyFg0,
    [117] = (TilemapAsset * const)&kStageMap3ActBonusEnemyFg1,
    [118] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleBg0,
    [119] = NULL,
    [120] = NULL,
    [121] = NULL,
    [122] = NULL,
    [123] = NULL,
    [124] = NULL,
    [125] = NULL,
    [126] = NULL,
    [127] = NULL,
    [128] = (TilemapAsset * const)&kStageMap4ActHubFg0,
    [129] = (TilemapAsset * const)&kStageMap4ActHubFg1,
    [130] = (TilemapAsset * const)&kStageMap4ActHubBg0,
    [131] = NULL,
    [132] = (TilemapAsset * const)&kStageMap4Act1Fg0,
    [133] = (TilemapAsset * const)&kStageMap4Act1Fg1,
    [134] = (TilemapAsset * const)&kStageMap4Act1Bg0,
    [135] = (TilemapAsset * const)&kStageMap4Act1Bg1,
    [136] = (TilemapAsset * const)&kStageMap4Act2Fg0,
    [137] = (TilemapAsset * const)&kStageMap4Act2Fg1,
    [138] = (TilemapAsset * const)&kStageMap4Act1Bg0,
    [139] = (TilemapAsset * const)&kStageMap4Act1Bg1,
    [140] = (TilemapAsset * const)&kStageMap4Act3Fg0,
    [141] = (TilemapAsset * const)&kStageMap4Act3Fg1,
    [142] = (TilemapAsset * const)&kStageMap4Act1Bg0,
    [143] = (TilemapAsset * const)&kStageMap4Act1Bg1,
    [144] = NULL,
    [145] = NULL,
    [146] = NULL,
    [147] = NULL,
    [148] = (TilemapAsset * const)&kStageMap4ActBossFg0,
    [149] = (TilemapAsset * const)&kStageMap4ActBossFg1,
    [150] = (TilemapAsset * const)&kStageMap4Act1Bg0,
    [151] = NULL,
    [152] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleFg0,
    [153] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleFg1,
    [154] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleBg0,
    [155] = NULL,
    [156] = (TilemapAsset * const)&kStageMap4ActBonusEnemyFg0,
    [157] = (TilemapAsset * const)&kStageMap4ActBonusEnemyFg1,
    [158] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleBg0,
    [159] = NULL,
    [160] = NULL,
    [161] = NULL,
    [162] = NULL,
    [163] = NULL,
    [164] = NULL,
    [165] = NULL,
    [166] = NULL,
    [167] = NULL,
    [168] = (TilemapAsset * const)&kStageMap5ActHubFg0,
    [169] = (TilemapAsset * const)&kStageMap5ActHubFg1,
    [170] = (TilemapAsset * const)&kStageMap5ActHubBg0,
    [171] = NULL,
    [172] = (TilemapAsset * const)&kStageMap5Act1Fg0,
    [173] = (TilemapAsset * const)&kStageMap5Act1Fg1,
    [174] = (TilemapAsset * const)&kStageMap5Act1Bg0,
    [175] = (TilemapAsset * const)&kStageMap5Act1Bg1,
    [176] = (TilemapAsset * const)&kStageMap5Act2Fg0,
    [177] = (TilemapAsset * const)&kStageMap5Act2Fg1,
    [178] = (TilemapAsset * const)&kStageMap5Act1Bg0,
    [179] = (TilemapAsset * const)&kStageMap5Act1Bg1,
    [180] = (TilemapAsset * const)&kStageMap5Act3Fg0,
    [181] = (TilemapAsset * const)&kStageMap5Act3Fg1,
    [182] = (TilemapAsset * const)&kStageMap5Act1Bg0,
    [183] = (TilemapAsset * const)&kStageMap5Act1Bg1,
    [184] = NULL,
    [185] = NULL,
    [186] = NULL,
    [187] = NULL,
    [188] = (TilemapAsset * const)&kStageMap5ActBossFg0,
    [189] = (TilemapAsset * const)&kStageMap5ActBossFg1,
    [190] = (TilemapAsset * const)&kStageMap5ActBossBg0,
    [191] = NULL,
    [192] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleFg0,
    [193] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleFg1,
    [194] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleBg0,
    [195] = NULL,
    [196] = (TilemapAsset * const)&kStageMap5ActBonusEnemyFg0,
    [197] = (TilemapAsset * const)&kStageMap5ActBonusEnemyFg1,
    [198] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleBg0,
    [199] = NULL,
    [200] = NULL,
    [201] = NULL,
    [202] = NULL,
    [203] = NULL,
    [204] = NULL,
    [205] = NULL,
    [206] = NULL,
    [207] = NULL,
    [208] = (TilemapAsset * const)&kStageMap6ActHubFg0,
    [209] = (TilemapAsset * const)&kStageMap6ActHubFg1,
    [210] = (TilemapAsset * const)&kStageMap6ActHubBg0,
    [211] = NULL,
    [212] = (TilemapAsset * const)&kStageMap6Act1Fg0,
    [213] = (TilemapAsset * const)&kStageMap6Act1Fg1,
    [214] = (TilemapAsset * const)&kStageMap6Act1Bg0,
    [215] = (TilemapAsset * const)&kStageMap6Act1Bg1,
    [216] = (TilemapAsset * const)&kStageMap6Act2Fg0,
    [217] = (TilemapAsset * const)&kStageMap6Act2Fg1,
    [218] = (TilemapAsset * const)&kStageMap6Act1Bg0,
    [219] = (TilemapAsset * const)&kStageMap6Act1Bg1,
    [220] = (TilemapAsset * const)&kStageMap6Act3Fg0,
    [221] = (TilemapAsset * const)&kStageMap6Act3Fg1,
    [222] = (TilemapAsset * const)&kStageMap6Act1Bg0,
    [223] = (TilemapAsset * const)&kStageMap6Act1Bg1,
    [224] = NULL,
    [225] = NULL,
    [226] = NULL,
    [227] = NULL,
    [228] = (TilemapAsset * const)&kStageMap6ActBossFg0,
    [229] = (TilemapAsset * const)&kStageMap6ActBossFg1,
    [230] = (TilemapAsset * const)&kStageMap6Act1Bg0,
    [231] = NULL,
    [232] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleFg0,
    [233] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleFg1,
    [234] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleBg0,
    [235] = NULL,
    [236] = (TilemapAsset * const)&kStageMap6ActBonusEnemyFg0,
    [237] = (TilemapAsset * const)&kStageMap6ActBonusEnemyFg1,
    [238] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleBg0,
    [239] = NULL,
    [240] = NULL,
    [241] = NULL,
    [242] = NULL,
    [243] = NULL,
    [244] = NULL,
    [245] = NULL,
    [246] = NULL,
    [247] = NULL,
    [248] = (TilemapAsset * const)&kStageMap7ActHubFg0,
    [249] = (TilemapAsset * const)&kStageMap7ActHubFg1,
    [250] = (TilemapAsset * const)&kStageMap7ActHubBg0,
    [251] = NULL,
    [252] = (TilemapAsset * const)&kStageMap7Act1Fg0,
    [253] = (TilemapAsset * const)&kStageMap7Act1Fg1,
    [254] = (TilemapAsset * const)&kStageMap7Act1Bg0,
    [255] = (TilemapAsset * const)&kStageMap7ActBossBg0,
    [256] = (TilemapAsset * const)&kStageMap7Act2Fg0,
    [257] = (TilemapAsset * const)&kStageMap7Act2Fg1,
    [258] = (TilemapAsset * const)&kStageMap7Act1Bg0,
    [259] = (TilemapAsset * const)&kStageMap7ActBossBg0,
    [260] = (TilemapAsset * const)&kStageMap7Act3Fg0,
    [261] = (TilemapAsset * const)&kStageMap7Act3Fg1,
    [262] = (TilemapAsset * const)&kStageMap7Act1Bg0,
    [263] = (TilemapAsset * const)&kStageMap7ActBossBg0,
    [264] = NULL,
    [265] = NULL,
    [266] = NULL,
    [267] = NULL,
    [268] = (TilemapAsset * const)&kStageMap7ActBossFg0,
    [269] = (TilemapAsset * const)&kStageMap7ActBossFg1,
    [270] = (TilemapAsset * const)&kStageMap7Act1Bg0,
    [271] = (TilemapAsset * const)&kStageMap7ActBossBg1,
    [272] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleFg0,
    [273] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleFg1,
    [274] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleBg0,
    [275] = NULL,
    [276] = (TilemapAsset * const)&kStageMap7ActBonusEnemyFg0,
    [277] = (TilemapAsset * const)&kStageMap7ActBonusEnemyFg1,
    [278] = (TilemapAsset * const)&kStageMap1ActBonusCapsuleBg0,
    [279] = NULL,
    [280] = NULL,
    [281] = NULL,
    [282] = NULL,
    [283] = NULL,
    [284] = (TilemapAsset * const)&kStageMapFinalActAltarEmeraldFg0,
    [285] = (TilemapAsset * const)&kStageMapFinalActAltarEmeraldFg1,
    [286] = (TilemapAsset * const)&kStageMapFinalActAltarEmeraldBg0,
    [287] = NULL,
    [288] = (TilemapAsset * const)&kStageMapFinalActNonaggressionFg0,
    [289] = (TilemapAsset * const)&kStageMapFinalActNonaggressionFg1,
    [290] = (TilemapAsset * const)&kStageMapFinalActNonaggressionBg0,
    [291] = (TilemapAsset * const)&kStageMapFinalActNonaggressionBg1,
    [TILEMAP_TITLE_SCREEN_BG0] = (TilemapAsset * const)&kTilemapTitleScreenBg0,
    [TILEMAP_UNREFERENCED_293] = (TilemapAsset * const)&kTilemapUnreferenced293,
    [TILEMAP_UNREFERENCED_294] = (TilemapAsset * const)&kTilemapUnreferenced294,
    [TILEMAP_UNREFERENCED_295] = (TilemapAsset * const)&kTilemapUnreferenced295,
    [TILEMAP_UNREFERENCED_296] = (TilemapAsset * const)&kTilemapUnreferenced296,
    [TILEMAP_UNREFERENCED_297] = (TilemapAsset * const)&kTilemapUnreferenced297,
    [TILEMAP_UNREFERENCED_298] = (TilemapAsset * const)&kTilemapUnreferenced298,
    [TILEMAP_OPENING_BG1_A] = (TilemapAsset * const)&kTilemapOpeningBg1A,
    [TILEMAP_OPENING_BG2_A] = (TilemapAsset * const)&kTilemapOpeningBg2A,
    [TILEMAP_OPENING_BG2_B] = (TilemapAsset * const)&kTilemapOpeningBg2B,
    [TILEMAP_OPENING_BG1_B] = (TilemapAsset * const)&kTilemapOpeningBg1B,
    [TILEMAP_OPENING_BG0_A] = (TilemapAsset * const)&kTilemapOpeningBg0A,
    [TILEMAP_OPENING_BG2_C] = (TilemapAsset * const)&kTilemapOpeningBg2C,
    [TILEMAP_MASTER_EMERALD_ALTAR] = (TilemapAsset * const)&kMasterEmeraldAltar,
    [TILEMAP_ALTAR_EMERALD_BG_COPY] = (TilemapAsset * const)&kStageMapFinalActAltarEmeraldBg0,
    [TILEMAP_CREDITS_BG_A] = (TilemapAsset * const)&kTilemapCreditsBgA,
    [TILEMAP_UNREFERENCED_308] = (TilemapAsset * const)&kTilemapUnreferenced308,
    [TILEMAP_UNREFERENCED_309] = (TilemapAsset * const)&kTilemapUnreferenced309,
    [TILEMAP_UNREFERENCED_310] = (TilemapAsset * const)&kTilemapUnreferenced310,
    [TILEMAP_UNREFERENCED_311] = (TilemapAsset * const)&kTilemapUnreferenced311,
    [TILEMAP_UNREFERENCED_312] = (TilemapAsset * const)&kTilemapUnreferenced312,
    [TILEMAP_UNREFERENCED_313] = (TilemapAsset * const)&kTilemapUnreferenced313,
    [TILEMAP_UNREFERENCED_314] = (TilemapAsset * const)&kTilemapUnreferenced314,
    [TILEMAP_UNREFERENCED_315] = (TilemapAsset * const)&kTilemapUnreferenced315,
    [TILEMAP_UNREFERENCED_316] = (TilemapAsset * const)&kTilemapUnreferenced316,
    [TILEMAP_UNREFERENCED_317] = (TilemapAsset * const)&kTilemapUnreferenced317,
    [TILEMAP_UNREFERENCED_318] = (TilemapAsset * const)&kTilemapUnreferenced318,
    [TILEMAP_UNREFERENCED_319] = (TilemapAsset * const)&kTilemapUnreferenced319,
    [TILEMAP_CREDITS_BG_B] = (TilemapAsset * const)&kTilemapCreditsBgB,
    [TILEMAP_UNREFERENCED_321] = (TilemapAsset * const)&kTilemapUnreferenced321,
    [TILEMAP_UNREFERENCED_322] = (TilemapAsset * const)&kTilemapUnreferenced322,
    [TILEMAP_UNREFERENCED_323] = (TilemapAsset * const)&kTilemapUnreferenced323,
    [TILEMAP_UNREFERENCED_324] = (TilemapAsset * const)&kTilemapUnreferenced324,
    [TILEMAP_UNREFERENCED_325] = (TilemapAsset * const)&kTilemapUnreferenced325,
    [TILEMAP_UNREFERENCED_326] = (TilemapAsset * const)&kTilemapUnreferenced326,
    [TILEMAP_UNREFERENCED_327] = (TilemapAsset * const)&kTilemapUnreferenced327,
    [TILEMAP_UNREFERENCED_328] = (TilemapAsset * const)&kTilemapUnreferenced328,
    [TILEMAP_UNREFERENCED_329] = (TilemapAsset * const)&kTilemapUnreferenced329,
    [TILEMAP_UNREFERENCED_330] = (TilemapAsset * const)&kTilemapUnreferenced330,
    [TILEMAP_UNREFERENCED_331] = (TilemapAsset * const)&kTilemapUnreferenced331,
    [TILEMAP_UNREFERENCED_332] = (TilemapAsset * const)&kTilemapUnreferenced332,
    [TILEMAP_UNREFERENCED_333] = (TilemapAsset * const)&kTilemapUnreferenced333,
    [TILEMAP_UNREFERENCED_334] = (TilemapAsset * const)&kTilemapUnreferenced334,
    [TILEMAP_UNREFERENCED_335] = (TilemapAsset * const)&kTilemapUnreferenced335,
    [TILEMAP_UNREFERENCED_336] = (TilemapAsset * const)&kTilemapUnreferenced336,
    [TILEMAP_UNREFERENCED_337] = (TilemapAsset * const)&kTilemapUnreferenced337,
    [TILEMAP_UNREFERENCED_338] = (TilemapAsset * const)&kTilemapUnreferenced338,
    [TILEMAP_UNREFERENCED_339] = (TilemapAsset * const)&kTilemapUnreferenced339,
    [TILEMAP_UNREFERENCED_340] = (TilemapAsset * const)&kTilemapUnreferenced340,
    [TILEMAP_UNREFERENCED_341] = (TilemapAsset * const)&kTilemapUnreferenced341,
    [TILEMAP_CREDITS_BG1_C] = (TilemapAsset * const)&kTilemapCreditsBg1C,
    [TILEMAP_MAIN_MENU_BG0] = (TilemapAsset * const)&kTilemapMainMenuBg0,
    [TILEMAP_MAIN_MENU_BG1] = (TilemapAsset * const)&kTilemapMainMenuBg1,
    [TILEMAP_UNREFERENCED_345] = (TilemapAsset * const)&kTilemapUnreferenced345,
    [TILEMAP_UNREFERENCED_346] = (TilemapAsset * const)&kTilemapUnreferenced346,
    [TILEMAP_UNREFERENCED_347] = (TilemapAsset * const)&kTilemapUnreferenced347,
    [TILEMAP_UNREFERENCED_348] = (TilemapAsset * const)&kTilemapUnreferenced348,
    [TILEMAP_OPTIONS_BG0] = (TilemapAsset * const)&kTilemapOptionsBg0,
    [TILEMAP_OPTIONS_BG1] = (TilemapAsset * const)&kTilemapOptionsBg1,
    [TILEMAP_RECORD_SCREEN_BG0] = (TilemapAsset * const)&kTilemapRecordScreenBg0,
    [TILEMAP_NAME_ENTRY_BG1] = (TilemapAsset * const)&kTilemapNameEntryBg1,
    [TILEMAP_TIME_RECORD_BG0] = (TilemapAsset * const)&kTilemapTimeRecordBg0,
    [TILEMAP_TIME_RECORD_BG1] = (TilemapAsset * const)&kTilemapTimeRecordBg1,
    [TILEMAP_TIME_RECORD_BG2] = (TilemapAsset * const)&kTilemapTimeRecordBg2,
    [TILEMAP_VS_RECORD_BG2] = (TilemapAsset * const)&kTilemapVsRecordBg2,
    [TILEMAP_OPTIONS_BG1_ALT] = (TilemapAsset * const)&kTilemapOptionsBg1Alt,
    [TILEMAP_OPTIONS_BG2] = (TilemapAsset * const)&kTilemapOptionsBg2,
    [TILEMAP_TXT_CHARSELECT_BACKDROP] = (TilemapAsset * const)&kTilemapTxtCharselectBackdrop,
    [TILEMAP_AFF_CHARSELECT_NAME_SONIC] = (TilemapAsset * const)&kTilemapAffCharselectNameSonic,
    [TILEMAP_AFF_CHARSELECT_NAME_CREAM] = (TilemapAsset * const)&kTilemapAffCharselectNameCream,
    [TILEMAP_AFF_CHARSELECT_NAME_TAILS] = (TilemapAsset * const)&kTilemapAffCharselectNameTails,
    [TILEMAP_AFF_CHARSELECT_NAME_KNUCKLES] = (TilemapAsset * const)&kTilemapAffCharselectNameKnuckles,
    [TILEMAP_AFF_CHARSELECT_NAME_AMY] = (TilemapAsset * const)&kTilemapAffCharselectNameAmy,
    [TILEMAP_TXT_CHARSELECT_NAME_SONIC   ] = (TilemapAsset * const)&kTilemapTxtCharselectNameSonic,
    [TILEMAP_TXT_CHARSELECT_NAME_CREAM   ] = (TilemapAsset * const)&kTilemapTxtCharselectNameCream,
    [TILEMAP_TXT_CHARSELECT_NAME_TAILS   ] = (TilemapAsset * const)&kTilemapTxtCharselectNameTails,
    [TILEMAP_TXT_CHARSELECT_NAME_KNUCKLES] = (TilemapAsset * const)&kTilemapTxtCharselectNameKnuckles,
    [TILEMAP_TXT_CHARSELECT_NAME_AMY     ] = (TilemapAsset * const)&kTilemapTxtCharselectNameAmy,
    [TILEMAP_AFF_CHARSELECT_OK] = (TilemapAsset * const)&kTilemapAffCharselectOk,
    [TILEMAP_AFF_CHARSELECT_QMARKS] = (TilemapAsset * const)&kTilemapAffCharselectQmarks,
    [TILEMAP_CHARSELECT_NAME_QUESTION_MARKS] = (TilemapAsset * const)&kTilemapCharselectNameQuestionMarks,
    [TILEMAP_MULTI_VS_BACKDROP       ] = (TilemapAsset * const)&kTilemapMultiVsBackdrop,
    [TILEMAP_TIME_RECORD_DETAIL_BG] = (TilemapAsset * const)&kTilemapTimeRecordDetailBg,
    [TILEMAP_UNREFERENCED_375] = (TilemapAsset * const)&kTilemapUnreferenced375,
    [TILEMAP_UNREFERENCED_376] = (TilemapAsset * const)&kTilemapUnreferenced376,
    [TILEMAP_UNREFERENCED_377] = (TilemapAsset * const)&kTilemapUnreferenced377,
    [TILEMAP_UNREFERENCED_378] = (TilemapAsset * const)&kTilemapUnreferenced378,
    [TILEMAP_UNREFERENCED_379] = (TilemapAsset * const)&kTilemapUnreferenced379,
    [TILEMAP_UNREFERENCED_380] = (TilemapAsset * const)&kTilemapUnreferenced380,
    [TILEMAP_UNREFERENCED_381] = (TilemapAsset * const)&kTilemapUnreferenced381,
    [TILEMAP_UNREFERENCED_382] = (TilemapAsset * const)&kTilemapUnreferenced382,
    [TILEMAP_UNREFERENCED_383] = (TilemapAsset * const)&kTilemapUnreferenced383,
    [TILEMAP_UNREFERENCED_384] = (TilemapAsset * const)&kTilemapUnreferenced384,
    [TILEMAP_UNREFERENCED_385] = (TilemapAsset * const)&kTilemapUnreferenced385,
    [TILEMAP_UNREFERENCED_386] = (TilemapAsset * const)&kTilemapUnreferenced386,
    [TILEMAP_UNREFERENCED_387] = (TilemapAsset * const)&kTilemapUnreferenced387,
    [TILEMAP_UNREFERENCED_388] = (TilemapAsset * const)&kTilemapUnreferenced388,
    [TILEMAP_UNREFERENCED_389] = (TilemapAsset * const)&kTilemapUnreferenced389,
    [TILEMAP_UNREFERENCED_390] = (TilemapAsset * const)&kTilemapUnreferenced390,
    [TILEMAP_UNREFERENCED_391] = (TilemapAsset * const)&kTilemapUnreferenced391,
    [TILEMAP_UNREFERENCED_392] = (TilemapAsset * const)&kTilemapUnreferenced392,
    [TILEMAP_MULTI_CONNECTION_PENDING          ] = (TilemapAsset * const)&kTilemapMultiConnectionPending,
    [TILEMAP_MULTI_CONNECTION_ERROR            ] = (TilemapAsset * const)&kTilemapMultiConnectionError,
    [TILEMAP_MULTI_CONNECTION_SUCCESS          ] = (TilemapAsset * const)&kTilemapMultiConnectionSuccess,
    [TILEMAP_MULTI_SINGLE_PAK_TRANSFER_MASTER  ] = (TilemapAsset * const)&kTilemapMultiSinglePakTransferMaster,
    [TILEMAP_NOTIFICATION_PLEASE_WAIT_JP] = (TilemapAsset * const)&kNotificationPleaseWaitJp,
    [TILEMAP_NOTIFICATION_PLEASE_WAIT_EN] = (TilemapAsset * const)&kNotificationPleaseWaitEn,
    [TILEMAP_NOTIFICATION_PLEASE_WAIT_DE] = (TilemapAsset * const)&kNotificationPleaseWaitDe,
    [TILEMAP_NOTIFICATION_PLEASE_WAIT_FR] = (TilemapAsset * const)&kNotificationPleaseWaitFr,
    [TILEMAP_NOTIFICATION_PLEASE_WAIT_ES] = (TilemapAsset * const)&kNotificationPleaseWaitEs,
    [TILEMAP_NOTIFICATION_PLEASE_WAIT_IT] = (TilemapAsset * const)&kNotificationPleaseWaitIt,
    [TILEMAP_NOTIFICATION_UNLOCKED_KNUCKLES_JP] = (TilemapAsset * const)&kNotificationUnlockedKnucklesJp,
    [TILEMAP_NOTIFICATION_UNLOCKED_KNUCKLES_EN] = (TilemapAsset * const)&kNotificationUnlockedKnucklesEn,
    [TILEMAP_NOTIFICATION_UNLOCKED_KNUCKLES_DE] = (TilemapAsset * const)&kNotificationUnlockedKnucklesDe,
    [TILEMAP_NOTIFICATION_UNLOCKED_KNUCKLES_FR] = (TilemapAsset * const)&kNotificationUnlockedKnucklesFr,
    [TILEMAP_NOTIFICATION_UNLOCKED_KNUCKLES_ES] = (TilemapAsset * const)&kNotificationUnlockedKnucklesEs,
    [TILEMAP_NOTIFICATION_UNLOCKED_KNUCKLES_IT] = (TilemapAsset * const)&kNotificationUnlockedKnucklesIt,
    [TILEMAP_NOTIFICATION_UNLOCKED_CREAM_JP] = (TilemapAsset * const)&kNotificationUnlockedCreamJp,
    [TILEMAP_NOTIFICATION_UNLOCKED_CREAM_EN] = (TilemapAsset * const)&kNotificationUnlockedCreamEn,
    [TILEMAP_NOTIFICATION_UNLOCKED_CREAM_DE] = (TilemapAsset * const)&kNotificationUnlockedCreamDe,
    [TILEMAP_NOTIFICATION_UNLOCKED_CREAM_FR] = (TilemapAsset * const)&kNotificationUnlockedCreamFr,
    [TILEMAP_NOTIFICATION_UNLOCKED_CREAM_ES] = (TilemapAsset * const)&kNotificationUnlockedCreamEs,
    [TILEMAP_NOTIFICATION_UNLOCKED_CREAM_IT] = (TilemapAsset * const)&kNotificationUnlockedCreamIt,
    [TILEMAP_NOTIFICATION_UNLOCKED_AMY_JP] = (TilemapAsset * const)&kNotificationUnlockedAmyJp,
    [TILEMAP_NOTIFICATION_UNLOCKED_AMY_EN] = (TilemapAsset * const)&kNotificationUnlockedAmyEn,
    [TILEMAP_NOTIFICATION_UNLOCKED_AMY_DE] = (TilemapAsset * const)&kNotificationUnlockedAmyDe,
    [TILEMAP_NOTIFICATION_UNLOCKED_AMY_FR] = (TilemapAsset * const)&kNotificationUnlockedAmyFr,
    [TILEMAP_NOTIFICATION_UNLOCKED_AMY_ES] = (TilemapAsset * const)&kNotificationUnlockedAmyEs,
    [TILEMAP_NOTIFICATION_UNLOCKED_AMY_IT] = (TilemapAsset * const)&kNotificationUnlockedAmyIt,
    [TILEMAP_UNREFERENCED_421] = (TilemapAsset * const)&kTilemapUnreferenced421,
    [TILEMAP_STAGE_INTRO_BG] = (TilemapAsset * const)&kTilemapStageIntroBg,
    [TILEMAP_OPENING_BG1_C] = (TilemapAsset * const)&kTilemapOpeningBg1C,
    [TILEMAP_OPENING_BG2_D] = (TilemapAsset * const)&kTilemapOpeningBg2D,
    [TILEMAP_OPENING_BG0_B] = (TilemapAsset * const)&kTilemapOpeningBg0B,
    [TILEMAP_OPENING_BG0_C] = (TilemapAsset * const)&kTilemapOpeningBg0C,
    [TILEMAP_SPECIAL_STAGE_BG1] = (TilemapAsset * const)&kTilemapSpecialStageBg1,
    [TILEMAP_UNREFERENCED_428] = (TilemapAsset * const)&kTilemapUnreferenced428,
    [TILEMAP_UNREFERENCED_429] = (TilemapAsset * const)&kTilemapUnreferenced429,
    [TILEMAP_UNREFERENCED_430] = (TilemapAsset * const)&kTilemapUnreferenced430,
    [TILEMAP_UNREFERENCED_431] = (TilemapAsset * const)&kTilemapUnreferenced431,
    [TILEMAP_UNREFERENCED_432] = (TilemapAsset * const)&kTilemapUnreferenced432,
    [TILEMAP_UNREFERENCED_433] = (TilemapAsset * const)&kTilemapUnreferenced433,
    [TILEMAP_SPECIAL_STAGE_ZONE_1_BG] = (TilemapAsset * const)&kTilemapSpecialStageZone1Bg,
    [TILEMAP_SPECIAL_STAGE_ZONE_2_BG] = (TilemapAsset * const)&kTilemapSpecialStageZone2Bg,
    [TILEMAP_SPECIAL_STAGE_ZONE_3_BG] = (TilemapAsset * const)&kTilemapSpecialStageZone3Bg,
    [TILEMAP_SPECIAL_STAGE_ZONE_4_BG] = (TilemapAsset * const)&kTilemapSpecialStageZone4Bg,
    [TILEMAP_SPECIAL_STAGE_ZONE_5_BG] = (TilemapAsset * const)&kTilemapSpecialStageZone5Bg,
    [TILEMAP_SPECIAL_STAGE_ZONE_6_BG] = (TilemapAsset * const)&kTilemapSpecialStageZone6Bg,
    [TILEMAP_SPECIAL_STAGE_ZONE_7_BG] = (TilemapAsset * const)&kTilemapSpecialStageZone7Bg,
    [TILEMAP_CHAO_PLAYGROUND_LANG_0] = (TilemapAsset * const)&kTilemapChaoPlaygroundLang0,
    [TILEMAP_CHAO_PLAYGROUND_LANG_1] = (TilemapAsset * const)&kTilemapChaoPlaygroundLang1,
    [TILEMAP_CHAO_PLAYGROUND_LANG_2] = (TilemapAsset * const)&kTilemapChaoPlaygroundLang2,
    [TILEMAP_CHAO_PLAYGROUND_LANG_3] = (TilemapAsset * const)&kTilemapChaoPlaygroundLang3,
    [TILEMAP_CHAO_PLAYGROUND_LANG_4] = (TilemapAsset * const)&kTilemapChaoPlaygroundLang4,
    [TILEMAP_CHAO_PLAYGROUND_LANG_5] = (TilemapAsset * const)&kTilemapChaoPlaygroundLang5,
    [TILEMAP_NOTIFICATION_CHAO_MAP_JP] = (TilemapAsset * const)&kNotificationChaoMapJp,
    [TILEMAP_NOTIFICATION_CHAO_MAP_EN] = (TilemapAsset * const)&kNotificationChaoMapEn,
    [TILEMAP_NOTIFICATION_CHAO_MAP_DE] = (TilemapAsset * const)&kNotificationChaoMapDe,
    [TILEMAP_NOTIFICATION_CHAO_MAP_FR] = (TilemapAsset * const)&kNotificationChaoMapFr,
    [TILEMAP_NOTIFICATION_CHAO_MAP_ES] = (TilemapAsset * const)&kNotificationChaoMapEs,
    [TILEMAP_NOTIFICATION_CHAO_MAP_IT] = (TilemapAsset * const)&kNotificationChaoMapIt,
    [TILEMAP_CHAO_MAP_LIST] = (TilemapAsset * const)&kTilemapChaoMapList,
    [TILEMAP_CHAO_MAP_BG] = (TilemapAsset * const)&kTilemapChaoMapBg,
    [TILEMAP_INSTRUCTIONS_BONUS_CAPSULE_JP] = (TilemapAsset * const)&kInstructionsBonusCapsuleJp,
    [TILEMAP_INSTRUCTIONS_BONUS_CAPSULE_EN] = (TilemapAsset * const)&kInstructionsBonusCapsuleEn,
    [TILEMAP_INSTRUCTIONS_BONUS_CAPSULE_DE] = (TilemapAsset * const)&kInstructionsBonusCapsuleDe,
    [TILEMAP_INSTRUCTIONS_BONUS_CAPSULE_FR] = (TilemapAsset * const)&kInstructionsBonusCapsuleFr,
    [TILEMAP_INSTRUCTIONS_BONUS_CAPSULE_ES] = (TilemapAsset * const)&kInstructionsBonusCapsuleEs,
    [TILEMAP_INSTRUCTIONS_BONUS_CAPSULE_IT] = (TilemapAsset * const)&kInstructionsBonusCapsuleIt,
    [TILEMAP_INSTRUCTIONS_BONUS_ENEMIES_JP] = (TilemapAsset * const)&kInstructionsBonusEnemiesJp,
    [TILEMAP_INSTRUCTIONS_BONUS_ENEMIES_EN] = (TilemapAsset * const)&kInstructionsBonusEnemiesEn,
    [TILEMAP_INSTRUCTIONS_BONUS_ENEMIES_DE] = (TilemapAsset * const)&kInstructionsBonusEnemiesDe,
    [TILEMAP_INSTRUCTIONS_BONUS_ENEMIES_FR] = (TilemapAsset * const)&kInstructionsBonusEnemiesFr,
    [TILEMAP_INSTRUCTIONS_BONUS_ENEMIES_ES] = (TilemapAsset * const)&kInstructionsBonusEnemiesEs,
    [TILEMAP_INSTRUCTIONS_BONUS_ENEMIES_IT] = (TilemapAsset * const)&kInstructionsBonusEnemiesIt,
    [TILEMAP_HYPER_EGGROBO] = (TilemapAsset * const)&kHyperEggrobo,
    [TILEMAP_EXTRA_BOSS_LASER] = (TilemapAsset * const)&kStageMapFinalActNonaggressionBg1,
};
