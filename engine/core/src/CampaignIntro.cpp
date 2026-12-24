// CampaignIntro data tables. Produced 24.12.2026 by offline
// extraction scripts reading the user's own Global.big /
// AnimationNIS.big / UI.big / SFX.pck (see header + docs).
// Only names/keys/indices/positions; no proprietary text/assets.

#include "sdie/CampaignIntro.hpp"

#include <cmath>
#include <cstring>

namespace sdie::intro {
namespace {

template <typename T, std::size_t N>
constexpr std::size_t countOf(const T (&)[N]) {
    return N;
}

const SubsystemStatus kStatuses[] = {
    {"campaign order M_STARTER->M_WTHK->M_GU->M_VE->M_NMC",
     StatusFound | StatusExtracted | StatusConverted | StatusHostTested,
     "Global.big entry 406 dependency graph (666 items) + definition XML",
     "sequencer + save intro mask exist (Teil C); PlayableGameView still spawns in Night Market slice, WTHK/GU gameplay missing"},
    {"gameslice children + restore markers + force time/weather",
     StatusFound | StatusExtracted | StatusConverted | StatusHostTested,
     "Global.big entry 406 definition XML for the five missions",
     "checkpoint flags only verified for M_STARTER/M_GU children"},
    {"objectives WTHK (3) + GU (29) with blip/corona indicators",
     StatusFound | StatusExtracted | StatusConverted | StatusHostTested,
     "Global.big entry 406 objectives XML, XML order",
     "caption $-keys not resolvable to u32 loc keys (hash OPEN); "
     "activation order/timing is Skookum bytecode (OPEN)"},
    {"objectives VE (23) + NMC (10) with blip/corona indicators",
     StatusFound | StatusExtracted | StatusConverted | StatusHostTested,
     "skookum::missionBindings() lists + entry 406 objectives XML "
     "indicators (VE 19/23, NMC 7/10) in CampaignRuntime",
     "same caption-hash and bytecode gaps as above; indicator "
     "object positions only for string-identified anchors"},
    {"NIS scenes WTHK/GU/VE/NMC (20) entry/duration/marker",
     StatusFound | StatusExtracted | StatusConverted | StatusHostTested,
     "AnimationNIS.big clip scan + entry 404 markers; Skookum NIS literals",
     "scene->gameslice assignment inferred (Placeholder); exact trigger "
     "timing, spawn poses, camera/lightrig/face playback not functional"},
    {"NIS dialogue audio streams + cue timing",
     StatusFound | StatusExtracted | StatusConverted |
         StatusIntegrated | StatusHostTested,
     "SFX.pck stream index + RIFF cue/LIST labels (6ch/32kHz)",
     "GameAudio plays dialogue streams downmixed with cue timing (Teil C); cue label -> german_NIS subtitle key mapping OPEN; UNDERCOVER_DOOR stream not found"},
    {"dialogue tables german_WTHK_*/GU_*/VE_*/NMC_* + german_NIS",
     StatusFound | StatusExtracted | StatusConverted | StatusHostTested,
     "UI.big chunk 0x90CE6B7A scan (entry + string count)",
     "app loads 5 tables flat; named-table bridge exists (Teil C) but GameDataImport does not extract dialogue tables yet; line order is key-sorted, not dialogue order"},
    {"audio events Play_* per mission",
     StatusFound | StatusExtracted | StatusConverted |
         StatusIntegrated | StatusHostTested,
     "Skookum literals (937/149/372/220) + HIRC Event existence in SFX.pck",
     "fire timing/conditions are bytecode semantics (OPEN); mus_score_a..e + menu/loading/ambient events verified in SFX.pck and wired in GameAudio (Teil C), state machine not modelled"},
    {"original HUD/minimap textures",
     StatusFound | StatusExtracted | StatusConverted | StatusIntegrated |
         StatusHostTested | StatusFunctional,
     "UI.big entry 526 etc.; ContentView decodes ring/meter/region/icons "
     "and MMAP_CHIP tiles at runtime from user files",
     "SwiftUI layout sizes are guesses (Placeholder); no GFx renderer; "
     "health/face values are gameplay RAM, not save; no GPS route/"
     "police blips; north fixed; MG_PLAYER_ARROW texture with SF "
     "Symbol fallback (minigame provenance, not proven minimap)"},
    {"minimap world->pixel transform",
     StatusConverted | StatusIntegrated | StatusHostTested |
         StatusFunctional |
         StatusPlaceholder,
     "offline template-match fit, residual < 0.01 px (ContentView)",
     "fitted formula, not the original GFx formula (OPEN)"},
    {"playable intro gameplay (follow Naz, GU fights, tutorials)",
     StatusOpen | StatusPlaceholder,
     "CampaignRuntime objective chain (40/65 with XML indicator) + "
     "7 string-identified gameplay anchors + GameplayObjects parser "
     "(Game.big 4180: 571 sets/15197 objects); invented 4-target "
     "chain removed from PlayableGameView",
     "FEHLT: runtime not wired into PlayableGameView (app still "
     "spawns Night Market, story button jumps to VE NIS), no "
     "objective activation/fail/checkpoint gameplay, NIS camera "
     "playback OPEN"},
    {"subtitle timing for NIS dialogue",
     StatusFound | StatusExtracted | StatusConverted |
         StatusIntegrated | StatusHostTested | StatusOpen,
     "WEM cue chunk parsed in core (sample positions + speaker "
     "labels, verified on NIS streams in SFX.pck); GameAudio "
     "reports cue times while dialogue plays",
     "cue label -> german_NIS subtitle key mapping OPEN; "
     "PlayableGameView still switches 3 VE lines at invented "
     "35s/70s until it consumes cue times"},
    {"original GFx movies + fonts (88 movies, GfxFontLib)",
     StatusFound | StatusExtracted | StatusConverted |
         StatusHostTested | StatusOpen,
     "CFX container decoded in core (zlib SWF tags: exports, "
     "DefineFont3 glyphs/advances, edit-text fields, placements); "
     "fonts are DINCondensedTT/Proxima Nova Lt Cyr/Magistral "
     "Medium from the user's UI.big entries 135/1986",
     "no GFx/ActionScript renderer; GameDataImport does not "
     "extract GFx chunks yet, so SwiftUI still uses system font "
     "and hand-placed layout (not original)"},
    {"audio settings + 3D attenuation + categories",
     StatusConverted | StatusIntegrated | StatusHostTested |
         StatusPlaceholder,
     "original option labels MUSIK-/DIALOG-/SPEZIALEFFEKT-/"
     "RADIO-LAUTSTAERKE from german_Front-End; settings model, "
     "distance gain and pan host-tested in core, sliders in "
     "ContentView options, applied per category in GameAudio",
     "attenuation curve is engine design; Wwise attenuation "
     "objects (type 14, 1315 in SFX.pck) and RTPC/state curves "
     "not decoded; radio station switch event not found"},
    {"save / checkpoint (story progress)",
     StatusConverted | StatusIntegrated | StatusHostTested |
         StatusOpen,
     "versioned 64-byte save (v2 intro mask) host-tested; "
     "ContentView persists it and gates WEITERSPIELEN/SPIEL "
     "LADEN on a real save instead of always offering continue",
     "PlayableGameView does not read/write the save yet "
     "(position/money/objective in RAM only); checkpoint is "
     "mission start, restore markers not wired"},
};

const MissionStep kMissions[] = {
    {"M_STARTER", "$SGTITLE_WELCOME_TO_HONG_KONG", "", -1, 0,
     "Locations-WTHK_Start", "WTHK_1_Intro", -1.0F, ""},
    {"M_WTHK", "$SGTITLE_WELCOME_TO_HONG_KONG", "M_STARTER", 937, 7,
     "Locations-WTHK_Start", "", 23.5F, "heavyrain"},
    {"M_GU", "$SGTITLE_GOING_UNDER", "M_WTHK", 149, 7,
     "Locations-GU_spawn", "VE1", 11.43F, "sunny"},
    {"M_VE", "$SGTITLE_VENDOR_EXTORTION", "M_GU", 372, 13,
     "Locations-VE_spawn", "", -1.0F, ""},
    {"M_NMC", "$SGTITLE_NIGHT_MARKET_CHASE", "M_VE", 220, 8,
     "Locations-NMC_spawn", "OutToOpenWorld_1", -1.0F, ""},
};

// checkpoint=true only where the definition XML was read with
// checkpoint="true" (M_STARTER, M_GU); false elsewhere means
// "not verified", not "no checkpoint".
const Slice kSlices[] = {
    {"M_STARTER", "STARTER_1", "Starter_1",
     "WTHKMission-Restore_1_Intro", -1.0F, "", true},
    {"M_WTHK", "WTHK_1_Intro", "WTHK_1_Intro",
     "WTHKMission-Restore_1_Intro", -1.0F, "", false},
    {"M_WTHK", "WTHK_2_Movement_Tutorial", "WTHK_2_Movement_Tutorial",
     "WTHKMission-Restore_2_Movement_Tutorial", -1.0F, "", false},
    {"M_WTHK", "WTHK_3_First_Action", "WTHK_3_First_Action",
     "WTHKMission-Restore_3_First_Action", -1.0F, "", false},
    {"M_WTHK", "WTHK_4_After_Crash", "WTHK_4_After_Crash",
     "WTHKMission-Restore_4_After_Crash", -1.0F, "", false},
    {"M_WTHK", "WTHK_5_Final_Attempt", "WTHK_5_Final_Attempt",
     "WTHKMission-Restore_5_Final_Chase", -1.0F, "", false},
    {"M_GU", "GU0", "GU_0", "GUMission-mkr_restore1", -1.0F, "", true},
    {"M_GU", "GU1", "GU_1", "GUMission-mkr_restore1", -1.0F, "", true},
    {"M_GU", "GU2", "GU_2", "GUMission-mkr_restore2", 12.0F, "", true},
    {"M_GU", "GU3", "GU_3", "", -1.0F, "", false},
    {"M_GU", "GU4", "GU_4", "GUMission-Marker_NIS_Conroy_Wei",
     18.45F, "", true},
    {"M_VE", "VE1", "VE_1_Meet", "VEMission-Intro_PlayerStart",
     20.0F, "sunny", false},
    {"M_VE", "VE2", "VE_2_Extort", "VEMission-GoToKwan_PlayerStart",
     20.0F, "sunny", false},
    {"M_VE", "VE2a", "VE_2_Extort1",
     "VEMission-KwanVendor_PlayerRestoreMarker", 20.0F, "sunny", false},
    {"M_VE", "VE2c", "VE_2_Extort3",
     "VEMission-WatchVendor_PlayerRestoreMarker", 20.0F, "sunny", false},
    {"M_VE", "VE2d", "VE_2_Extort4",
     "VEMission-RatfinkVendor_PlayerRestoreMarker", 20.0F, "sunny",
     false},
    {"M_VE", "VE2f", "VE_2_Extort5",
     "VEMission-BulliedVendor_PlayerRestoreMarker", 20.0F, "sunny",
     false},
    {"M_VE", "VE2g", "VE_2_Extort6",
     "VEMission-ClothingVendor_PlayerRestoreMarker", 20.0F, "sunny",
     false},
    {"M_VE", "VE3", "VE_3_Favor", "VEMission-FavorVendor_PlayerStart",
     20.0F, "sunny", false},
    {"M_VE", "VE3_Fight", "VE_3_FavorFight",
     "VEMission-FavorFight_PlayerRestoreMarker", 20.0F, "sunny", false},
    {"M_VE", "VE_4_GoToKitchen", "VE_4_GoToKitchen",
     "VEMission-FavorFight_PlayerRestoreMarker", 20.0F, "sunny", false},
    {"M_NMC", "NMC_1_Intro", "NMC_1_Intro",
     "NMCMission-FindMing_PlayerStart", 20.0F, "sunny", false},
    {"M_NMC", "NMC_1a_FindMing", "NMC_1a_FindMing",
     "NMCMission-FindMing_PlayerStart", 20.0F, "sunny", false},
    {"M_NMC", "NMC_2_Chase", "NMC_2_Chase",
     "NMCMission-Chase_PlayerStart", 20.0F, "sunny", false},
    {"M_NMC", "NMC_2a_Chase", "NMC_2a_Chase",
     "NMCMission-PostLeap_PlayerStart", 20.0F, "sunny", false},
    {"M_NMC", "NMC_2b_Chase", "NMC_2b_Chase",
     "NMCMission-Courtyard_PlayerStart", 20.0F, "sunny", false},
    {"M_NMC", "NMC_3_Fight", "NMC_3_Fight",
     "NMCMission-Rooftop_PlayerStart", 20.0F, "sunny", false},
};

// Objectives XML order. WTHK first caption is plaintext in the
// XML ("Welcome to Hong Kong") and is not stored (caption "").
const Objective kObjectives[] = {
    {"M_WTHK", "WTHK", "", "ProgressionTriggers_Missions-WTHKMission",
     "mission_start", "walk_mission", true},
    {"M_WTHK", "M_WTHK_Follow_Naz", "$MISSION_WELCOMETOHK_OBJECTIVE_001",
     "WTHKMission-Naz:spawn", "mission_objective", "", true},
    {"M_WTHK", "M_WTHK_Keep_Running",
     "$MISSION_WELCOMETOHK_OBJECTIVE_002", "", "", "", true},
    {"M_GU", "M_GU_001", "$SGTITLE_GOING_UNDER",
     "ProgressionTriggers_Missions-GUMission", "mission_start",
     "walk_mission", false},
    {"M_GU", "M_GU_002", "$MISSION_GOINGUNDER_OBJECTIVE_002",
     "GUMission-Spawner_Jackie_01:spawn", "mission_objective", "", true},
    {"M_GU", "M_GU_003", "$MISSION_GOINGUNDER_OBJECTIVE_003",
     "GUMission-Spawner_DEB_02B:spawn", "enemy", "", true},
    {"M_GU", "M_GU_004", "$MISSION_GOINGUNDER_OBJECTIVE_004", "", "", "",
     true},
    {"M_GU", "M_GU_006", "$MISSION_GOINGUNDER_OBJECTIVE_006",
     "GUMission-Spawner_Jackie_01:spawn", "mission_objective",
     "arrow_objective", true},
    {"M_GU", "M_GU_007", "$MISSION_GOINGUNDER_OBJECTIVE_007", "", "", "",
     true},
    {"M_GU", "M_GU_008", "$MISSION_GOINGUNDER_OBJECTIVE_008", "", "", "",
     true},
    {"M_GU", "M_GU_009", "$MISSION_GOINGUNDER_OBJECTIVE_009",
     "GUMission-Spawner_DEB_01B:spawn", "enemy", "", false},
    {"M_GU", "M_GU_010", "$MISSION_GOINGUNDER_OBJECTIVE_010",
     "GUMission-Spawner_DEB_02B:spawn", "enemy", "", false},
    {"M_GU", "M_GU_011", "$MISSION_GOINGUNDER_OBJECTIVE_011", "", "", "",
     false},
    {"M_GU", "M_GU_012", "$MISSION_GOINGUNDER_OBJECTIVE_012",
     "GUMission-Spawner_Old_Lady:spawn", "mission_objective",
     "arrow_friendly", true},
    {"M_GU", "M_GU_013", "$MISSION_GOINGUNDER_OBJECTIVE_013",
     "GUMission-Marker_LookAtJackie", "mission_objective",
     "arrow_friendly", true},
    {"M_GU", "M_GU_015", "$MISSION_GOINGUNDER_OBJECTIVE_015",
     "GUMission-Spawner_ConroyThug_01:spawn", "enemy", "", false},
    {"M_GU", "M_GU_016", "$MISSION_GOINGUNDER_OBJECTIVE_016",
     "GUMission-Spawner_Conroy:spawn", "enemy", "", false},
    {"M_GU", "M_GU_021", "$MISSION_GOINGUNDER_OBJECTIVE_021", "", "", "",
     false},
    {"M_GU", "M_GU_020", "$MISSION_GOINGUNDER_OBJECTIVE_020", "", "", "",
     false},
    {"M_GU", "M_GU_019", "$MISSION_GOINGUNDER_OBJECTIVE_019", "", "", "",
     false},
    {"M_GU", "M_GU_OBJ_STAND_UP", "$MISSION_GOINGUNDER_OBJECTIVE_014",
     "", "", "", false},
    {"M_GU", "M_GU_OBJ_VISIT_APOTHECARY",
     "$MISSION_GOINGUNDER_OBJECTIVE_017",
     "GUMission-Spawner_Tea_Vendor:spawn", "social", "", true},
    {"M_GU", "M_GU_OBJ_PURCHASE_TEA",
     "$MISSION_GOINGUNDER_OBJECTIVE_018",
     "GUMission-Spawner_Tea_Vendor:spawn", "social", "", true},
    {"M_GU", "M_GU_PERFORM_GRAPPLE",
     "$MISSION_GOINGUNDER_OBJECTIVE_GRAPPLE", "", "", "", true},
    {"M_GU", "M_GU_PERFORM_LIGHT", "$MISSION_GOINGUNDER_OBJECTIVE_LIGHT",
     "", "", "", true},
    {"M_GU", "M_GU_PERFORM_HEAVY", "$MISSION_GOINGUNDER_OBJECTIVE_HEAVY",
     "", "", "", true},
    {"M_GU", "M_GU_PERFORM_LIGHT_COMBO",
     "$MISSION_GOINGUNDER_OBJECTIVE_LIGHT_COMBO", "", "", "", true},
    {"M_GU", "M_GU_PERFORM_FULL_COMBO",
     "$MISSION_GOINGUNDER_OBJECTIVE_FULL_COMBO", "", "", "", true},
    {"M_GU", "M_GU_PERFORM_SWEEP", "$MISSION_GOINGUNDER_OBJECTIVE_SWEEP",
     "", "", "", true},
    {"M_GU", "M_GU_PERFORM_KNEE", "$MISSION_GOINGUNDER_OBJECTIVE_KNEE",
     "", "", "", true},
    {"M_GU", "M_GU_PERFORM_ROUNDHOUSE",
     "$MISSION_GOINGUNDER_OBJECTIVE_ROUNDHOUSE", "", "", "", true},
    {"M_GU", "M_GU_PERFORM_BUTTERFLY",
     "$MISSION_GOINGUNDER_OBJECTIVE_BUTTERFLY", "", "", "", true},
};

// Scene order within a mission follows Skookum NIS literals +
// definition slice titles; it is NOT bytecode-proven play order.
// ARRESTED_INTRO is deliberately absent: its literal is in the
// M_NMC binary (entry 220), i.e. after Night Market Chase, not
// in the WTHK intro. HKIntroDocks_Fall is a GameMoment marker
// (entry 404) without a clip entry found; see docs.
const NisScene kNisScenes[] = {
    {"M_WTHK", "GAME_INTRO_OPENING", "WTHK_1_Intro", 163, 77, 7,
     111.0F, 3331, 22, {-1804.14F, -1637.19F, 8.46F}, 173,
     197672513U, 39, 111.211F},
    {"M_WTHK", "GAME_INTRO_NAZ_ARRESTED", "", 274, 400, -1,
     6.033F, 182, 8, {-1589.46F, -1523.06F, 1.81F}, 23,
     797709822U, 4, 6.106F},
    {"M_WTHK", "GAME_INTRO_ARREST", "", 320, 402, 325,
     24.733F, 743, 6, {-1552.62F, -1566.25F, 4.39F}, 5,
     793212374U, 10, 24.758F},
    {"M_WTHK", "GAME_INTRO2", "", 151, 429, 364,
     133.767F, 4014, 12, {1044.51F, -64.45F, 19.53F}, 26,
     167505596U, 35, 133.767F},
    {"M_WTHK", "GAME_INTRO3", "", 59, 308, -1,
     143.0F, 4291, 10, {1049.67F, -67.11F, 20.96F}, 56,
     1028641348U, 33, 143.043F},
    {"M_GU", "UNDERCOVER_INTRO", "GU0", 128, 110, -1,
     23.167F, 696, 5, {1059.82F, -46.64F, 17.92F}, 8,
     481645306U, 5, 25.692F},
    {"M_GU", "UNDERCOVER_DOOR", "GU1", 263, 354, -1,
     1.9F, 58, 4, {1073.66F, -95.55F, 17.50F}, 1, 0U, 0, 0.0F},
    {"M_GU", "UNDERCOVER_TROUBLE", "GU1", 126, 100, 340,
     27.0F, 811, 9, {1071.32F, -132.60F, 20.09F}, 13,
     979103555U, 11, 26.96F},
    {"M_GU", "UNDERCOVER_DOOR_KICK", "GU1", 359, 420, 245,
     7.533F, 227, 8, {1069.38F, -131.41F, 19.20F}, 4,
     77508540U, 4, 7.307F},
    {"M_GU", "UNDERCOVER_POST_TROUBLE", "GU1", 405, 307, 341,
     19.5F, 586, 5, {1076.44F, -134.93F, 19.62F}, 6,
     145556318U, 6, 19.62F},
    {"M_GU", "RESTAURANT_ESTABLISH", "GU3", 376, 253, -1,
     6.0F, 181, 8, {933.44F, -218.04F, 19.50F}, 1,
     348115137U, 1, 6.073F},
    {"M_GU", "UNDERCOVER_MID", "GU3", 103, 74, 309,
     121.467F, 3645, 8, {904.73F, -218.92F, 23.27F}, 30,
     633712789U, 22, 122.756F},
    {"M_GU", "UNDERCOVER_FIGHT", "GU4", 378, 9, -1,
     14.933F, 449, 6, {893.83F, -215.55F, 18.06F}, 4,
     783772265U, 3, 14.982F},
    {"M_VE", "VENDOR_EXTORTION_INTRO", "VE1", 13, 228, 358,
     110.0F, 3301, 12, {880.45F, -219.42F, 26.43F}, 23,
     440435669U, 21, 110.077F},
    {"M_VE", "VENDOR_EXTORTION_BULLY", "VE2f", 238, -1, 411,
     6.4F, 193, 6, {1136.22F, -244.12F, 17.33F}, 5,
     203222675U, 2, 6.44F},
    {"M_VE", "VENDOR_EXTORTION_OUTRO", "", 312, 213, -1,
     48.4F, 1453, 6, {1008.55F, -292.90F, 18.69F}, 12,
     81067402U, 8, 48.415F},
    {"M_NMC", "CHASE_INTRO", "NMC_1_Intro", 188, 191, -1,
     50.667F, 1521, 9, {908.33F, -223.18F, 21.42F}, 14,
     479964357U, 10, 50.684F},
    {"M_NMC", "CHASE_INTRO2", "NMC_1a_FindMing", 131, 27, 293,
     10.467F, 315, 12, {1006.95F, -299.47F, 17.09F}, 80,
     364433565U, 5, 10.51F},
    {"M_NMC", "CHASE_MID", "", 121, 95, 153,
     0.0F, 0, 7, {1007.96F, -250.13F, 29.80F}, 1,
     717130224U, 2, 4.538F},
    {"M_NMC", "CHASE_OUTRO", "NMC_3_Fight", 372, 246, -1,
     26.933F, 809, 10, {1012.92F, -248.53F, 29.67F}, 13,
     632055855U, 8, 27.06F},
};

const DialogueTable kDialogueTables[] = {
    {"M_WTHK", "german_WTHK_2_Movement_Tutorial", 830, 6},
    {"M_WTHK", "german_WTHK_3_First_Action", 606, 5},
    {"M_WTHK", "german_WTHK_4_After_Crash", 1870, 9},
    {"M_WTHK", "german_WTHK_5_Final_Attempt", 20, 10},
    {"M_GU", "german_GU_1", 1951, 24},
    {"M_GU", "german_GU_2", 432, 8},
    {"M_GU", "german_GU_3", 1035, 2},
    {"M_GU", "german_GU_4", 1115, 32},
    {"M_VE", "german_VE_2_Extort", 188, 14},
    {"M_VE", "german_VE_2_Extort1", 1784, 5},
    {"M_VE", "german_VE_2_Extort3", 591, 15},
    {"M_VE", "german_VE_2_Extort4", 1464, 19},
    {"M_VE", "german_VE_2_Extort5", 2059, 11},
    {"M_VE", "german_VE_2_Extort6", 283, 7},
    {"M_VE", "german_VE_3_Favor", 1909, 10},
    {"M_VE", "german_VE_3_FavorFight", 1112, 2},
    {"M_NMC", "german_NMC_1a_FindMing", 321, 25},
    {"M_NMC", "german_NMC_2_Chase", 2075, 15},
    {"M_NMC", "german_NMC_2a_Chase", 1258, 12},
    {"M_NMC", "german_NMC_2b_Chase", 1240, 5},
    {"M_NMC", "german_NMC_3_Fight", 578, 5},
    {"ALL", "german_NIS", 2063, 1858},
    {"ALL", "german_GameplayAct1", 1325, 691},
    {"ALL", "german_Gameplay", 1402, 2960},
};

// Every name below: literal in the mission Skookum binary AND
// HIRC Event object present in SFX.pck (hash-checked offline).
const AudioEvent kAudioEvents[] = {
    {"M_WTHK", "Play_siren_approaching"},
    {"M_WTHK", "play_yelling_far_2_wet"},
    {"M_WTHK", "Play_cops_helicopter_02"},
    {"M_WTHK", "Play_naz_roof_footsteps"},
    {"M_WTHK", "play_yelling_far_2"},
    {"M_WTHK", "play_panic_reaction"},
    {"M_WTHK", "Play_boat_patrol_01"},
    {"M_WTHK", "Play_police_spotlight_on"},
    {"M_WTHK", "Play_cops_helicopter_01"},
    {"M_WTHK", "Play_mus_score_c"},
    {"M_GU", "Play_mus_score_c"},
    {"M_GU", "Play_amb_dog_eyes_car_music_roll_up"},
    {"M_GU", "Play_dogeye_horn"},
    {"M_GU", "play_yelling_far_4"},
    {"M_GU", "play_yelling_far_8"},
    {"M_GU", "play_yelling_far_10"},
    {"M_GU", "Play_yelling_med_4"},
    {"M_GU", "play_mission_far_8"},
    {"M_GU", "play_mission_far_4"},
    {"M_GU", "Play_2d"},
    {"M_GU", "Play_ambient"},
    {"M_GU", "play_yelling_far_2_wet"},
    {"M_VE", "play_yelling_far_2_wet"},
    {"M_VE", "play_yelling_med_2"},
    {"M_VE", "play_yelling_far_4"},
    {"M_VE", "Play_mus_score_b"},
    {"M_VE", "Play_ui_objective_success"},
    {"M_VE", "play_yelling_med_0"},
    {"M_VE", "play_yelling_far_0"},
    {"M_VE", "play_yelling_med_4"},
    {"M_NMC", "play_yelling_far_4"},
    {"M_NMC", "play_yelling_med_4"},
    {"M_NMC", "play_yelling_med_2"},
    {"M_NMC", "play_yelling_far_2_wet"},
    {"M_NMC", "Play_ambient"},
    {"M_NMC", "Play_yelling_med_10"},
    {"M_NMC", "Play_mission_med_0"},
    {"M_NMC", "Play_mission_med_4"},
    {"M_NMC", "Play_yelling"},
    {"M_NMC", "Play_mission_med_2"},
    {"M_NMC", "play_yelling_med_6"},
    {"M_NMC", "Play_combat"},
    {"M_NMC", "Play_mus_score_e"},
};

const ScriptKey kScriptKeys[] = {
    {"M_WTHK", "$MISSION_WELCOMETOHK_FAIL_001"},
    {"M_WTHK", "$MISSION_WELCOMETOHK_FAIL_002"},
    {"M_WTHK", "$MISSION_WELCOMETOHK_FAIL_003"},
    {"M_WTHK", "$MISSION_WELCOMETOHK_FAIL_004"},
    {"M_WTHK", "$GLOBAL_TUTORIAL_SPRINTING"},
    {"M_GU", "$MISSION_GOINGUNDER_WARNING_002"},
    {"M_GU", "$MISSION_GOINGUNDER_WARNING_003"},
    {"M_GU", "$MISSION_GOINGUNDER_FAIL_001"},
    {"M_GU", "$MISSION_GOINGUNDER_FAIL_002"},
    {"M_GU", "$MISSION_GOINGUNDER_FAIL_005"},
    {"M_GU", "$MISSION_GOINGUNDER_TIMER"},
    {"M_GU", "$MISSION_GOINGUNDER_TUTORIAL_002"},
    {"M_GU", "$MISSION_GOINGUNDER_TUTORIAL_003"},
    {"M_GU", "$MISSION_GOINGUNDER_TUTORIAL_004"},
    {"M_GU", "$GLOBAL_TUTORIAL_COUNTERING"},
    {"M_GU", "$GLOBAL_TUTORIAL_MISSION_OBJECTIVES"},
    {"M_VE", "$MISSION_VENDOREXTORTION_FAVOR_WRONG_WAY_WARN"},
    {"M_VE", "$MISSION_VENDOREXTORTION_FAVOR_WRONG_WAY_FAIL"},
    {"M_VE", "$MISSION_VENDOREXTORTION_LEAVE_JACKIE_WARN"},
    {"M_VE", "$MISSION_VENDOREXTORTION_LEAVE_JACKIE_FAIL"},
    {"M_VE", "$MISSION_VENDOREXTORTION_WATCH_VENDOR_LEAVE_WARN"},
    {"M_VE", "$MISSION_VENDOREXTORTION_WATCH_VENDOR_LEAVE_FAIL"},
    {"M_VE", "$MISSION_VENDOREXTORTION_RETURN_WRONG_WAY_WARN"},
    {"M_VE", "$MISSION_VENDOREXTORTION_RETURN_WRONG_WAY_FAIL"},
    {"M_VE", "$MISSION_VENDOREXTORTION_FAIL_004"},
    {"M_VE", "$MISSION_VENDOREXTORTION_FAIL_005"},
    {"M_NMC", "$MISSION_NIGHTMARKETCHASE_FAIL_001"},
    {"M_NMC", "$MISSION_NIGHTMARKETCHASE_FAIL_002"},
    {"M_NMC", "$MISSION_NIGHTMARKETCHASE_FAIL_003"},
    {"M_NMC", "$MISSION_NIGHTMARKETCHASE_FAIL_004"},
    {"M_NMC", "$MISSION_NIGHTMARKETCHASE_FAIL_005"},
    {"M_NMC", "$MISSION_NIGHTMARKETCHASE_FAIL_006"},
    {"M_NMC", "$MISSION_NIGHTMARKETCHASE_FAIL_007"},
    {"M_NMC", "$MISSION_NIGHTMARKETCHASE_FAIL_008"},
};

// UI.big perm entry 526 = HUD core sheet (temp 1710) unless noted.
const HudTexture kHudTextures[] = {
    {"HUD_MINIMAP_OUTER_RING", 526, 256, 256, "minimap ring"},
    {"ICON_NORTH", 526, 20, 20, "minimap north marker"},
    {"HUD_METERFILL", 526, 64, 256, "health/face meter fill"},
    {"HUD_METERSTROKE", 526, 128, 256, "health/face meter stroke"},
    {"HUD_METERTATTOO", 526, 128, 256, "health/face meter tattoo"},
    {"HUD_METERGLOW", 526, 128, 256, "health/face meter glow"},
    {"HUD_BUFF_SEGMENTS", 526, 64, 64, "buff segments"},
    {"HUD_REGION_NP", 526, 256, 128, "region plate North Point"},
    {"HUD_REGION_CT", 526, 256, 128, "region plate Central"},
    {"HUD_REGION_KT", 526, 256, 128, "region plate Kennedy Town"},
    {"HUD_REGION_AB", 526, 256, 128, "region plate Aberdeen"},
    {"ICON_HUD_OBJECTIVEARROW", 526, 64, 64, "objective arrow"},
    {"ICON_HUD_TRIADOBJECTIVEOUTLINE", 526, 64, 64,
     "triad objective outline"},
    {"ICON_HUD_COPOBJECTIVEOUTLINE", 526, 64, 64,
     "cop objective outline"},
    {"ICON_GLOBAL_MINIMAP_MISSIONMARKER", 526, 32, 32,
     "minimap mission blip"},
    {"ICON_GLOBAL_MINIMAP_CASEMARKER", 463, 32, 32,
     "minimap case blip"},
    {"ICON_GLOBAL_MINIMAP_ENEMY", 463, 32, 32, "minimap enemy blip"},
    {"ICON_GLOBAL_MINIMAP_SOCIALMARKER", 463, 32, 32,
     "minimap social blip"},
    {"ICON_GLOBAL_MINIMAP_SECONDARYMARKER", 463, 32, 32,
     "minimap secondary blip"},
    {"ICON_GLOBAL_MINIMAP_SAFEHOUSE", 463, 32, 32,
     "minimap safehouse blip"},
    {"ICON_GLOBAL_MONEY", 526, 32, 32, "money icon"},
    {"ICON_MINIMAP_TEXTURESHEET", 526, 256, 256, "minimap sheet"},
    {"BACKING_9SLICE_BAR", 526, 128, 32, "HUD bar backing"},
};

bool nonEmpty(const char* s) { return s != nullptr && s[0] != '\0'; }

} // namespace

const SubsystemStatus* subsystemStatuses(std::size_t& count) {
    count = countOf(kStatuses);
    return kStatuses;
}
const Slice* introSlices(std::size_t& count) {
    count = countOf(kSlices);
    return kSlices;
}
const MissionStep* introMissions(std::size_t& count) {
    count = countOf(kMissions);
    return kMissions;
}
const Objective* introObjectives(std::size_t& count) {
    count = countOf(kObjectives);
    return kObjectives;
}
const NisScene* introNisScenes(std::size_t& count) {
    count = countOf(kNisScenes);
    return kNisScenes;
}
const DialogueTable* introDialogueTables(std::size_t& count) {
    count = countOf(kDialogueTables);
    return kDialogueTables;
}
const AudioEvent* introAudioEvents(std::size_t& count) {
    count = countOf(kAudioEvents);
    return kAudioEvents;
}
const ScriptKey* introScriptKeys(std::size_t& count) {
    count = countOf(kScriptKeys);
    return kScriptKeys;
}
const HudTexture* hudTextures(std::size_t& count) {
    count = countOf(kHudTextures);
    return kHudTextures;
}

MinimapTransform minimapTransform() {
    // Fitted values as used by ContentView.swift (see header:
    // CONVERTED/Placeholder, not the original GFx formula).
    return {0.66252F, 1536.11F, 0.66267F, 1503.41F, 256, 3328, 2560};
}
const char* minimapChipPattern() {
    return "MMAP_CHIP_%d_%d_WORLDMAP";
}

const Slice* currentSlice(const IntroProgress& progress) {
    if (progress.finished ||
        progress.sliceIndex >= countOf(kSlices)) {
        return nullptr;
    }
    return &kSlices[progress.sliceIndex];
}

bool advanceSlice(IntroProgress& progress) {
    if (progress.finished) return false;
    if (progress.sliceIndex + 1 >= countOf(kSlices)) {
        progress.sliceIndex = countOf(kSlices);
        progress.finished = true;
        return true;
    }
    ++progress.sliceIndex;
    return true;
}

std::uint32_t introMaskFor(const IntroProgress& progress) {
    // Bits mirror story::kIntro*Done (kept as literals here to
    // avoid a header cycle; host test pins the values).
    std::uint32_t mask = 0;
    const std::size_t done =
        progress.finished ? countOf(kSlices) : progress.sliceIndex;
    for (std::size_t i = 0; i < done && i < countOf(kSlices); ++i) {
        const char* mission = kSlices[i].mission;
        // A mission counts done once its last slice is behind us.
        const bool lastOfMission =
            i + 1 >= countOf(kSlices) ||
            std::strcmp(kSlices[i + 1].mission, mission) != 0;
        if (!lastOfMission) continue;
        if (std::strcmp(mission, "M_STARTER") == 0) mask |= 1U << 0;
        if (std::strcmp(mission, "M_WTHK") == 0) mask |= 1U << 1;
        if (std::strcmp(mission, "M_GU") == 0) mask |= 1U << 2;
    }
    return mask;
}

std::size_t sceneCountForSlice(const char* sliceName) {
    if (sliceName == nullptr) return 0;
    std::size_t count = 0;
    for (const NisScene& scene : kNisScenes) {
        if (std::strcmp(scene.sliceGuess, sliceName) == 0) ++count;
    }
    return count;
}

const NisScene* sceneForSlice(const char* sliceName, std::size_t n) {
    if (sliceName == nullptr) return nullptr;
    for (const NisScene& scene : kNisScenes) {
        if (std::strcmp(scene.sliceGuess, sliceName) == 0) {
            if (n == 0) return &scene;
            --n;
        }
    }
    return nullptr;
}

std::uint32_t dialogueStreamForScene(const char* sceneName) {
    if (sceneName == nullptr) return 0;
    for (const NisScene& scene : kNisScenes) {
        if (std::strcmp(scene.scene, sceneName) == 0) {
            return scene.dialogueStreamId;
        }
    }
    return 0;
}

void worldToMapPixel(float gameX, float gameY, float& outPx,
                     float& outPy) {
    const MinimapTransform t = minimapTransform();
    outPx = t.pxPerMetreX * gameX + t.offsetX;
    outPy = t.offsetY - t.pxPerMetreY * gameY;
}

void chipOriginForPixel(float px, float py, int& outChipX,
                        int& outChipY) {
    const MinimapTransform t = minimapTransform();
    const auto origin = [&](float pixel, int canvas) {
        int chip = static_cast<int>(std::floor(pixel / 256.0F)) * 256;
        if (chip < 0) chip = 0;
        if (chip > canvas - t.chipPixels) chip = canvas - t.chipPixels;
        return chip;
    };
    outChipX = origin(px, t.canvasWidth);
    outChipY = origin(py, t.canvasHeight);
}

bool clampBlipOffset(float dx, float dy, float ringRadius,
                     float& outDx, float& outDy) {
    const float length = std::sqrt(dx * dx + dy * dy);
    if (!(length > 0.0F) || !(ringRadius > 0.0F)) {
        outDx = 0.0F;
        outDy = 0.0F;
        return false;
    }
    if (length <= ringRadius) {
        outDx = dx;
        outDy = dy;
        return false;
    }
    outDx = dx / length * ringRadius;
    outDy = dy / length * ringRadius;
    return true;
}

bool validateCampaignIntro() {
    std::size_t count = 0;
    const MissionStep* missions = introMissions(count);
    if (count != 5) return false;
    const char* chain[] = {"M_STARTER", "M_WTHK", "M_GU", "M_VE",
                           "M_NMC"};
    for (std::size_t i = 0; i < count; ++i) {
        if (std::strcmp(missions[i].mission, chain[i]) != 0) return false;
        if (i == 0) {
            if (nonEmpty(missions[i].prerequisite)) return false;
        } else if (std::strcmp(missions[i].prerequisite, chain[i - 1]) !=
                   0) {
            return false;
        }
        if (!nonEmpty(missions[i].titleKey) ||
            missions[i].titleKey[0] != '$') {
            return false;
        }
    }
    const Slice* slices = introSlices(count);
    if (count != 27) return false;
    for (std::size_t i = 0; i < count; ++i) {
        if (!nonEmpty(slices[i].slice) ||
            !nonEmpty(slices[i].scriptClass)) {
            return false;
        }
        for (std::size_t j = i + 1; j < count; ++j) {
            if (std::strcmp(slices[i].slice, slices[j].slice) == 0) {
                return false;
            }
        }
    }
    const Objective* objectives = introObjectives(count);
    if (count != 32) return false; // WTHK 3 + GU 29
    for (std::size_t i = 0; i < count; ++i) {
        if (!nonEmpty(objectives[i].name)) return false;
        if (nonEmpty(objectives[i].caption) &&
            objectives[i].caption[0] != '$') {
            return false; // plaintext captions are not stored
        }
        for (std::size_t j = i + 1; j < count; ++j) {
            if (std::strcmp(objectives[i].name, objectives[j].name) == 0) {
                return false;
            }
        }
    }
    const NisScene* scenes = introNisScenes(count);
    if (count != 20) return false;
    for (std::size_t i = 0; i < count; ++i) {
        const NisScene& s = scenes[i];
        if (!nonEmpty(s.scene) || s.entryIndex < 0 ||
            s.animClipCount <= 0 || s.markerCutCount <= 0) {
            return false;
        }
        // CHASE_MID has no Wei clip: duration/frames stay 0
        // instead of an invented value.
        if (s.durationSeconds > 0.0F &&
            std::abs(static_cast<float>(s.frames) / 30.0F - s.durationSeconds) > 0.1F) {
            return false;
        }
        if ((s.dialogueStreamId == 0) != (s.dialogueCueCount == 0)) {
            return false;
        }
        if (s.dialogueStreamId != 0 && s.dialogueSeconds <= 0.0F) {
            return false;
        }
        for (std::size_t j = i + 1; j < count; ++j) {
            if (std::strcmp(s.scene, scenes[j].scene) == 0) return false;
            if (s.dialogueStreamId != 0 &&
                s.dialogueStreamId == scenes[j].dialogueStreamId) {
                return false;
            }
        }
    }
    const DialogueTable* tables = introDialogueTables(count);
    if (count != 24) return false;
    for (std::size_t i = 0; i < count; ++i) {
        if (tables[i].uiEntryIndex < 0 || tables[i].stringCount <= 0 ||
            std::strncmp(tables[i].locTable, "german_", 7) != 0) {
            return false;
        }
    }
    const AudioEvent* events = introAudioEvents(count);
    if (count != 43) return false;
    for (std::size_t i = 0; i < count; ++i) {
        if (!nonEmpty(events[i].eventName)) return false;
    }
    const HudTexture* hud = hudTextures(count);
    if (count != 23) return false;
    for (std::size_t i = 0; i < count; ++i) {
        if (hud[i].uiEntryIndex < 0 || hud[i].width <= 0 ||
            hud[i].height <= 0) {
            return false;
        }
    }
    const SubsystemStatus* statuses = subsystemStatuses(count);
    if (count != 15) return false;
    for (std::size_t i = 0; i < count; ++i) {
        // NO-FAKE invariant: FUNCTIONAL requires INTEGRATED +
        // host evidence; VERIFIED is device-only and no current
        // subsystem may claim it (last device build 2.2.0/29
        // predates all of this; 2.5.0/32 was never on device).
        if ((statuses[i].status & StatusFunctional) != 0 &&
            ((statuses[i].status & StatusIntegrated) == 0 ||
             (statuses[i].status & StatusHostTested) == 0)) {
            return false;
        }
        if ((statuses[i].status & StatusVerified) != 0) {
            return false;
        }
        if (!nonEmpty(statuses[i].evidence)) return false;
    }
    const MinimapTransform t = minimapTransform();
    return t.chipPixels == 256 && t.canvasWidth == 3328 &&
           t.canvasHeight == 2560 && t.pxPerMetreX > 0.0F;
}

} // namespace sdie::intro

extern "C" {
int sdie_intro_mission_count() {
    std::size_t count = 0;
    (void)sdie::intro::introMissions(count);
    return static_cast<int>(count);
}
int sdie_intro_slice_count() {
    std::size_t count = 0;
    (void)sdie::intro::introSlices(count);
    return static_cast<int>(count);
}
int sdie_intro_objective_count() {
    std::size_t count = 0;
    (void)sdie::intro::introObjectives(count);
    return static_cast<int>(count);
}
int sdie_intro_nis_count() {
    std::size_t count = 0;
    (void)sdie::intro::introNisScenes(count);
    return static_cast<int>(count);
}
int sdie_intro_validate() {
    return sdie::intro::validateCampaignIntro() ? 1 : 0;
}
int sdie_intro_status_count() {
    std::size_t count = 0;
    (void)sdie::intro::subsystemStatuses(count);
    return static_cast<int>(count);
}
const char* sdie_intro_status_name(int index) {
    std::size_t count = 0;
    const sdie::intro::SubsystemStatus* all =
        sdie::intro::subsystemStatuses(count);
    if (index < 0 || static_cast<std::size_t>(index) >= count) {
        return nullptr;
    }
    return all[index].subsystem;
}
std::uint32_t sdie_intro_status_flags(int index) {
    std::size_t count = 0;
    const sdie::intro::SubsystemStatus* all =
        sdie::intro::subsystemStatuses(count);
    if (index < 0 || static_cast<std::size_t>(index) >= count) {
        return 0;
    }
    return all[index].status;
}
const char* sdie_intro_status_evidence(int index) {
    std::size_t count = 0;
    const sdie::intro::SubsystemStatus* all =
        sdie::intro::subsystemStatuses(count);
    if (index < 0 || static_cast<std::size_t>(index) >= count) {
        return nullptr;
    }
    return all[index].evidence;
}
const char* sdie_intro_status_gap(int index) {
    std::size_t count = 0;
    const sdie::intro::SubsystemStatus* all =
        sdie::intro::subsystemStatuses(count);
    if (index < 0 || static_cast<std::size_t>(index) >= count) {
        return nullptr;
    }
    return all[index].gap;
}
const char* sdie_intro_slice_mission(int sliceIndex) {
    std::size_t count = 0;
    const sdie::intro::Slice* all = sdie::intro::introSlices(count);
    if (sliceIndex < 0 ||
        static_cast<std::size_t>(sliceIndex) >= count) {
        return nullptr;
    }
    return all[sliceIndex].mission;
}
const char* sdie_intro_slice_name(int sliceIndex) {
    std::size_t count = 0;
    const sdie::intro::Slice* all = sdie::intro::introSlices(count);
    if (sliceIndex < 0 ||
        static_cast<std::size_t>(sliceIndex) >= count) {
        return nullptr;
    }
    return all[sliceIndex].slice;
}
std::uint32_t sdie_intro_mask_for_slice(int sliceIndex) {
    sdie::intro::IntroProgress progress;
    if (sliceIndex < 0) return 0;
    progress.sliceIndex = static_cast<std::size_t>(sliceIndex);
    std::size_t count = 0;
    (void)sdie::intro::introSlices(count);
    progress.finished = progress.sliceIndex >= count;
    return sdie::intro::introMaskFor(progress);
}
void sdie_minimap_pixel(float gameX, float gameY, float* out) {
    if (out == nullptr) return;
    sdie::intro::worldToMapPixel(gameX, gameY, out[0], out[1]);
}
}
