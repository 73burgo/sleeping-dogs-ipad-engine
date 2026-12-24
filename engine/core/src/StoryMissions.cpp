#include "sdie/StoryMissions.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

// Data verified 24.12.2026 offline on the user's real files:
// AnimationNIS.big/.bix (NIS scenes/markers), UI.big/.bix (German
// loc keys/strings) and Global.big entry 406 (metagame XML:
// mission definitions, objectives, dependency graph -- see
// docs/STORY-MISSIONS.md). Only metadata (names, indices,
// durations, loc keys, dependency ids) -- no assets, no
// proprietary strings. Invented/engine-placeholder values
// (script-step radii/target counts/marker reuse, rewards) are
// marked as such below and in the header.

namespace sdie::story {
namespace {

// ---------------------------------------------------------------- VE
const NisScene kVendorScenes[] = {
    {"NIS_VENDOR_EXTORTION_INTRO", "intro", 13, 228, 358, 110.0F, 3301, 12,
     "NIS_VENDOR_EXTORTION_INTRO_WEI", "NIS_VENDOR_EXTORTION_INTRO_CAMERA",
     true, {880.5F, -219.4F, 26.4F}, 23},
    {"NIS_VENDOR_EXTORTION_BULLY", "bully", 238, -1, 411, 6.4F, 193, 7,
     nullptr, "NIS_VENDOR_EXTORTION_BULLY_CAMERA",
     true, {1136.2F, -244.1F, 17.3F}, 5},
    {"NIS_VENDOR_EXTORTION_OUTRO", "outro", 312, 213, -1, 48.4F, 1453, 5,
     "NIS_VENDOR_EXTORTION_OUTRO_WEI", "NIS_VENDOR_EXTORTION_OUTRO_CAMERA",
     true, {1008.5F, -292.9F, 18.7F}, 12},
};
const Objective kVendorObjectives[] = {
    {0x240DA06AU, "german_GameplayAct1"}, // follow Jackie
    {0x933A550EU, "german_GameplayAct1"}, // go with Jackie to 1st vendor
    {0x1A8D792AU, "german_GameplayAct1"}, // go to the first vendor
    {0x412394D2U, "german_GameplayAct1"}, // collect butcher's protection money
    {0x5227E20EU, "german_GameplayAct1"}, // collect electronics vendor debt
    {0x5DE4078DU, "german_GameplayAct1"}, // collect watch vendor debt
    {0x9B74585FU, "german_GameplayAct1"}, // collect grocer debt
    {0x97FB48B9U, "german_GameplayAct1"}, // collect music vendor debt
    {0x5BA5D960U, "german_GameplayAct1"}, // help the bullied vendor
    {0xE622B998U, "german_GameplayAct1"}, // hand the money to Winston
};
const DialogueTable kVendorDialogue[] = {
    {"german_VE_2_Extort", 188, 14},    {"german_VE_2_Extort1", 1784, 5},
    {"german_VE_2_Extort3", 591, 15},   {"german_VE_2_Extort4", 1464, 19},
    {"german_VE_2_Extort5", 2059, 11},  {"german_VE_2_Extort6", 283, 7},
    {"german_VE_3_Favor", 1909, 10},    {"german_VE_3_FavorFight", 1112, 2},
};

// ------------------------------------------------------------ Amanda
const NisScene kAmandaScenes[] = {
    {"NIS_AMANDA_STORY_INTRO", "intro", 332, 360, -1, 51.667F, 1551, 5,
     "NIS_AMANDA_STORY_INTRO_WEI", "NIS_AMANDA_STORY_INTRO_CAMERA",
     true, {898.3F, -132.0F, 27.4F}, 15},
    {"NIS_AMANDA_STORY_MID", "mid", 84, 211, -1, 73.333F, 2201, 11,
     "NIS_AMANDA_STORY_MID_WEI", "NIS_AMANDA_STORY_MID_CAMERA",
     true, {902.4F, -465.3F, 12.3F}, 33},
    // Older 61/63-track rig, no light rig, no scene marker.
    {"NIS_AMANDA_STORY_WALKING", "walking", 380, -1, -1, 10.667F, 321, 3,
     "NIS_AMANDA_STORY_WALKING_WEI", "NIS_AMANDA_STORY_WALKING_CAM",
     false, {0.0F, 0.0F, 0.0F}, 0},
    {"NIS_AMANDA_STORY_OUTRO", "outro", 204, 61, -1, 84.733F, 2543, 8,
     "NIS_AMANDA_STORY_OUTRO_WEI", "NIS_AMANDA_STORY_OUTRO_CAMERA",
     true, {899.0F, -462.5F, 11.1F}, 18},
};
const Objective kAmandaObjectives[] = {
    {0x959F2262U, "german_GameplayAct1"}, // pick up Amanda on the bike
    {0x9EA1C28EU, "german_GameplayAct1"}, // drive to the temple
    {0x8D853919U, "german_GameplayAct1"}, // go to the temple
    {0x4E688FC4U, "german_GameplayAct1"}, // drive to the martial-arts school
    {0x54EEC276U, "german_GameplayAct1"}, // go to the martial-arts school
    {0xFCCE3505U, "german_GameplayAct1"}, // buy a shirt (face tutorial)
};
const DialogueTable kAmandaDialogue[] = {
    {"german_AM2_Drive", 1163, 35},
    {"german_AM3_Lesson", 1898, 28},
};

// ----------------------------------------------------------- Popstar
const NisScene kPopstarScenes[] = {
    {"NIS_TENG_CASE_01_POPSTAR", "case-briefing", 423, 367, -1,
     36.267F, 1089, 5,
     "NIS_TENG_CASE_01_POPSTAR_WEI", "NIS_TENG_CASE_01_POPSTAR_CAMERA",
     true, {1449.8F, -525.2F, 13.9F}, 10},
    // Older 61-track rig; camera chunk carries no animation header.
    {"NIS_POPSTAR_CASE_WEI", "mid", 63, -1, -1, 14.5F, 436, 3,
     "NIS_POPSTAR_CASE_WEI_WEI", "NIS_POPSTAR_CASE_WEI_CAM",
     false, {0.0F, 0.0F, 0.0F}, 0},
    // Drug-deal scene without a Wei clip (thugs + camera only).
    {"NIS_POPSTAR_CASE_DRUGDEAL", "drug-deal", 35, -1, -1,
     24.833F, 746, 4,
     nullptr, "NIS_POPSTAR_CASE_DRUGDEAL_CAM",
     false, {0.0F, 0.0F, 0.0F}, 0},
};
const Objective kPopstarObjectives[] = {
    {0x18935EFCU, "german_Gameplay"}, // lead 1: meet Ming
    {0x093FF7CFU, "german_Gameplay"}, // talk to Popstar
    {0x4CC2B7B7U, "german_Gameplay"}, // pick up the goods from Popstar
    {0x15D07825U, "german_Gameplay"}, // lead 2: take out the suppliers
    {0x8A3167A5U, "german_Gameplay"}, // beat the junkies for the money
    {0x11116592U, "german_Gameplay"}, // lead 3: get evidence
    {0x244455CBU, "german_Gameplay"}, // follow Popstar to the deal
    {0xC2E90BE7U, "german_Gameplay"}, // photograph Popstar at the deal
};
const DialogueTable kPopstarDialogue[] = {
    {"german_PS_11_Pickup", 77, 15},  {"german_PS_12_Favor", 541, 16},
    {"german_PS_13_Deal", 332, 13},   {"german_PS_25_Teng", 1121, 5},
    {"german_PS_31_Photo", 1574, 5},  {"german_PS_32_Chase", 1098, 35},
    {"german_PS_33_HQ", 868, 8},
};

// ------------------------------------------------- Night Market Chase
const NisScene kChaseScenes[] = {
    {"NIS_CHASE_INTRO", "intro", 188, 191, -1, 50.667F, 1521, 10,
     "NIS_CHASE_INTRO_WEI", "NIS_CHASE_INTRO_CAMERA",
     true, {908.3F, -223.2F, 21.4F}, 14},
    // Face clip NIS_CHASE_INTRO2_MING_FACE (entry 293) is shorter
    // (8.958 s / 269 frames) than the scene itself.
    {"NIS_CHASE_INTRO2", "intro2", 131, 27, 293, 10.467F, 315, 12,
     "NIS_CHASE_INTRO2_WEI", "NIS_CHASE_INTRO2_CAMERA",
     true, {1006.9F, -299.5F, 17.1F}, 80},
    {"NIS_CHASE_MID", "mid", 121, 95, 153, 4.5F, 136, 7,
     nullptr, "NIS_CHASE_MID_Camera",
     true, {1008.0F, -250.1F, 29.8F}, 1},
    {"NIS_CHASE_OUTRO", "outro", 372, 246, -1, 26.933F, 809, 10,
     "NIS_CHASE_OUTRO_WEI", "NIS_CHASE_OUTRO_CAMERA",
     true, {1012.9F, -248.5F, 29.7F}, 13},
    // NIS_CHASE_END exists only as a light rig (entry 149), no clips.
};
const Objective kChaseObjectives[] = {
    {0xD199FD3EU, "german_GameplayAct1"}, // ask Kwan where Ming is
    {0xE9D64083U, "german_GameplayAct1"}, // find Ming
    {0xE495665AU, "german_GameplayAct1"}, // chase Ming
    {0xD558E089U, "german_GameplayAct1"}, // beat Ming's thugs
    {0x2588D15AU, "german_GameplayAct1"}, // grab Ming
    {0x2C0AEA34U, "german_GameplayAct1"}, // beat Ming
    {0x28CBF783U, "german_GameplayAct1"}, // bring Ming to the sign
};
const DialogueTable kChaseDialogue[] = {
    {"german_NMC_1a_FindMing", 321, 25}, {"german_NMC_2_Chase", 2075, 15},
    {"german_NMC_2a_Chase", 1258, 12},   {"german_NMC_2b_Chase", 1240, 5},
    {"german_NMC_3_Fight", 578, 5},
};

// ---------------------------------------------------- Mrs. Chu Revenge
const NisScene kMrsChuScenes[] = {
    {"NIS_MRS_CHUS_REVENGE_INTRO", "intro", 71, 283, -1,
     56.067F, 1683, 12,
     "NIS_MRS_CHUS_REVENGE_INTRO_WEI", "NIS_MRS_CHUS_REVENGE_INTRO_CAMERA",
     true, {906.4F, -224.2F, 21.6F}, 13},
    // Marker bbox of ARGUE spans the whole map (center unreliable);
    // stored as found, do not use it as a spawn position.
    {"NIS_MRS_CHUS_REVENGE_ARGUE", "argue", 54, 18, -1,
     12.167F, 366, 5,
     "NIS_MRS_CHUS_REVENGE_ARGUE_WEI", "NIS_MRS_CHUS_REVENGE_ARGUE_CAMERA",
     true, {373.9F, -500.2F, 5.0F}, 3},
    {"NIS_MRS_CHUS_REVENGE_OUTRO", "outro", 241, 156, -1,
     41.333F, 1241, 6,
     "NIS_MRS_CHUS_REVENGE_OUTRO_WEI", "NIS_MRS_CHUS_REVENGE_OUTRO_CAMERA",
     true, {907.2F, -227.0F, 13.4F}, 56},
};
// Only few mission-specific objective keys exist in the tables; the
// rest of this mission reuses generic combat objectives whose exact
// key assignment is in the (undecoded) mission script.
const Objective kMrsChuObjectives[] = {
    {0x04569BCAU, "german_GameplayAct1"}, // take out Dogeyes' thugs
    {0xEC4FB1BBU, "german_GameplayAct1"}, // finish Dogeyes' boys
    {0x49B9EF37U, "german_Gameplay"},     // beat Dogeyes' thugs
};
const DialogueTable kMrsChuDialogue[] = {
    {"german_MCR_1a_Call", 178, 7},       {"german_MCR_1b_Trace", 581, 25},
    {"german_MCR_2a_GoToFirstFight", 1587, 11},
    {"german_MCR_2b_FirstFight", 392, 13},
    {"german_MCR_2b_Social", 1553, 37},   {"german_MCR_2d_Disarm", 323, 3},
    {"german_MCR_3_Shootout", 1686, 8},   {"german_MCR_5_Return", 998, 15},
};


// ------------------------------------------------------- Club Bam Bam
// Verified 24.12.2026 (AnimationNIS 433/433 + UI 2103/2103 decoded).
const NisScene kBamBamScenes[] = {
    {"NIS_BAMBAM_INTRO", "intro", 162, 34, -1, 30.167F, 906, 7,
     "NIS_BAMBAM_INTRO_WEI", "NIS_BAMBAM_INTRO_CAMERA",
     true, {905.7F, -223.1F, 21.1F}, 47},
    {"NIS_BAMBAM_MID", "mid", 164, 176, 272, 34.233F, 1028, 12,
     "NIS_BAMBAM_MID_WEI", "NIS_BAMBAM_MID_CAMERA",
     true, {903.5F, 80.2F, 29.5F}, 16},
    {"NIS_BAMBAM_OUTRO", "outro", 396, 386, -1, 29.8F, 895, 4,
     "NIS_BAMBAM_OUTRO_WEI", "NIS_BAMBAM_OUTRO_CAMERA",
     true, {909.5F, 80.3F, 25.0F}, 13},
};
const Objective kBamBamObjectives[] = {
    {0x77A27BCBU, "german_GameplayAct1"}, // drive to the club
    {0xFF4BC767U, "german_GameplayAct1"}, // talk past the bouncer
    {0xE10C9762U, "german_GameplayAct1"}, // talk to the bartender
    {0xE88EAC0CU, "german_GameplayAct1"}, // go to the VIP area
    {0x20112062U, "german_GameplayAct1"}, // beat Benny's bouncers
    {0x29931B0CU, "german_GameplayAct1"}, // search for Benny (toilets)
    {0x3E567067U, "german_GameplayAct1"}, // drag Benny out of the stall
    {0xD4000C06U, "german_GameplayAct1"}, // beat Benny's backup downstairs
    {0x24D03DD5U, "german_GameplayAct1"}, // clear the club of enemies
    {0xA0225284U, "german_GameplayAct1"}, // leave the club
};
const DialogueTable kBamBamDialogue[] = {
    {"german_BBC_2_Bouncer", 259, 8},   {"german_BBC_3_Bartender", 589, 36},
    {"german_BBC_3a_Karaoke", 2007, 10}, {"german_BBC_5_Chase", 981, 10},
};

// --------------------------------------------------- Meet the New Boss
const NisScene kNewBossScenes[] = {
    {"NIS_NEW_BOSS_INTRO", "intro", 268, 327, -1, 96.033F, 2882, 10,
     "NIS_NEW_BOSS_INTRO_WEI", "NIS_NEW_BOSS_INTRO_CAMERA",
     true, {915.2F, 77.1F, 29.4F}, 31},
    {"NIS_NEW_BOSS_MID", "mid", 421, 366, -1, 19.7F, 592, 12,
     "NIS_NEW_BOSS_MID_WEI", "NIS_NEW_BOSS_MID_CAMERA",
     true, {843.4F, 27.9F, 23.5F}, 62},
    // Wei clip exists but carries no animation header (static).
    {"NIS_NEW_BOSS_JACKIE_CAR", "jackie-car", 347, 304, -1,
     3.333F, 101, 5,
     "NIS_NEW_BOSS_JACKIE_CAR_WEI", "NIS_NEW_BOSS_JACKIE_CAR_CAMERA",
     true, {1264.6F, 42.8F, 50.5F}, 13},
    {"NIS_NEW_BOSS_CHASE", "chase", 140, 285, -1, 23.933F, 719, 10,
     "NIS_NEW_BOSS_CHASE_WEI", "NIS_NEW_BOSS_CHASE_CAMERA",
     true, {551.4F, 451.0F, 20.4F}, 83},
    {"NIS_NEW_BOSS_TACKLE", "tackle", 0, -1, -1, 4.8F, 145, 3,
     "NIS_NEW_BOSS_TACKLE_WEI", "NIS_NEW_BOSS_TACKLE_CAMERA",
     true, {923.9F, 670.3F, 18.9F}, 35},
    {"NIS_NEW_BOSS_OUTRO", "outro", 39, 88, -1, 13.3F, 400, 4,
     "NIS_NEW_BOSS_OUTRO_WEI", "NIS_NEW_BOSS_OUTRO_CAMERA",
     true, {926.3F, 658.1F, 20.1F}, 7},
    // Clips of this scene ship without the NIS_ prefix (only the
    // light clip has it); scene name keeps the NIS_ form.
    {"NIS_NEW_BOSS_BROKEN_NOSE", "broken-nose", 282, 427, -1,
     111.633F, 3350, 6,
     "NEW_BOSS_BROKEN_NOSE_WEI", "NEW_BOSS_BROKEN_NOSE_CAMERA",
     true, {925.0F, 842.0F, 7.0F}, 17},
};
const Objective kNewBossObjectives[] = {
    {0xD792B9F7U, "german_GameplayAct1"}, // meet Winston at the club
    {0x1487D239U, "german_GameplayAct1"}, // beat the thugs
    {0x2F817B19U, "german_Global"},       // beat Ponytail
    {0xB74B99C0U, "german_GameplayAct2"}, // escape the cops (verified DE string)
};
const DialogueTable kNewBossDialogue[] = {
    {"german_TNB_2_Brawl", 336, 12},    {"german_TNB_3_Chase", 1132, 5},
    {"german_TNB_4_Capture", 1329, 5},  {"german_TNB_5_Freerun", 231, 8},
    {"german_TNB_5_PonytailFight", 467, 8},
    {"german_TNB_6_Copescape", 1998, 5},
};

// ------------------------------------------------------------ Uncle Po
const NisScene kUnclePoScenes[] = {
    {"NIS_UNCLE_PO_INTRO", "intro", 300, 134, -1, 46.6F, 1399, 8,
     "NIS_UNCLE_PO_INTRO_WEI", "NIS_UNCLE_PO_INTRO_CAMERA",
     true, {916.8F, 78.6F, 29.8F}, 28},
    // Main clip has no character suffix (123 tracks = Wei rig).
    {"NIS_UNCLE_PO_MID_PT1", "mid-pt1", 33, 299, -1, 30.8F, 925, 7,
     "NIS_UNCLE_PO_MID_PT1", "NIS_UNCLE_PO_MID_PT1_Cam",
     true, {782.7F, 1028.1F, 5.7F}, 10},
    {"NIS_UNCLE_PO_MID_PT2", "mid-pt2", 338, 212, -1, 99.7F, 2992, 9,
     "NIS_UNCLE_PO_MID_PT2_WEI", "NIS_UNCLE_PO_MID_PT2_CAMERA",
     true, {822.1F, 1023.5F, 35.0F}, 35},
    {"NIS_UNCLE_PO_MID_PT3", "mid-pt3", 216, 101, -1, 35.567F, 1068, 5,
     "NIS_UNCLE_PO_MID_PT3_WEI", "NIS_UNCLE_PO_MID_PT3_CAMERA",
     true, {775.4F, 1026.7F, 6.2F}, 9},
    // Camera-only scene (no Wei clip in the entry).
    {"NIS_UNCLE_PO_PATSY", "patsy", 277, -1, -1, 9.333F, 281, 1,
     nullptr, "NIS_UNCLE_PO_PATSY_CAMERA",
     true, {934.8F, 1160.7F, 11.8F}, 1},
    {"NIS_UNCLE_PO_ROLAND_HO", "roland-ho", 57, -1, -1,
     60.2F, 1807, 4,
     "NIS_UNCLE_PO_ROLAND_HO_WEI", "NIS_UNCLE_PO_ROLAND_HO_CAMERA",
     true, {667.1F, 586.0F, 28.5F}, 18},
};
const Objective kUnclePoObjectives[] = {
    {0x80C61FC0U, "german_GameplayAct1"}, // meet Pockmark
    {0x4C7F80FEU, "german_Gameplay"},     // meet Roland
    {0x35068839U, "german_Gameplay"},     // pick up Roland
    {0x43D8B20CU, "german_Gameplay"},     // drive Hua Hua to Roland's aide
};
const DialogueTable kUnclePoDialogue[] = {
    {"german_UP1_Meet", 193, 28},     {"german_UP1b_Roland", 1875, 11},
    {"german_UP2_Find", 1251, 10},    {"german_UP4_Deliver", 1676, 29},
};

// ---------------------------------------------------------- Hotshot lead
const NisScene kHotshotScenes[] = {
    {"NIS_TENG_CASE_02_HOTSHOT", "case-briefing", 389, 315, -1,
     26.667F, 801, 5,
     "NIS_TENG_CASE_02_HOTSHOT_WEI", "NIS_TENG_CASE_02_HOTSHOT_CAMERA",
     true, {1443.7F, -525.1F, 13.3F}, 7},
};
const Objective kHotshotObjectives[] = {
    {0x35306821U, "german_Gameplay"}, // lead 1: make a mark street racing
    {0x38734EF8U, "german_Gameplay"}, // lead 2: drive to the construction site
    {0x3CB2534FU, "german_Gameplay"}, // lead 3: improve driving reputation
    {0x22F5034AU, "german_Gameplay"}, // lead 4: meet Ace
    {0x2912D7E2U, "german_Gameplay"}, // follow Hotshot to the pickup
    {0x8AD1082BU, "german_R_20_Teng"},  // bug Hotshot's car
    {0xD2BA9EFBU, "german_Gameplay"},  // chase Hotshot to the roadblock
    {0x4849EC28U, "german_Gameplay"}, // disable Hotshot's car
};
const DialogueTable kHotshotDialogue[] = {
    {"german_R_20_Teng", 1859, 8},   {"german_R_22_HQ", 2095, 4},
    {"german_R_23_Plant", 1214, 7},  {"german_R_24_Follow", 378, 18},
    {"german_R_25_Call", 1755, 11},  {"german_R_30_Teng", 220, 1},
    {"german_R_31_Text", 393, 20},   {"german_R_33_Question", 563, 11},
    {"german_R_34_Photo", 1125, 9},  {"german_R_41_Find", 1987, 1},
    {"german_R_42_Race", 288, 30},   {"german_R_43_Disable", 167, 10},
};


// ------------------------------------------------------- Bride to Be
// Verified 24.12.2026 (2.5.0) the same way: AnimationNIS 433/433
// entries decoded, UI german tables 419 / 18,615 strings. Marker
// centres/cuts from entry 404 (chunk 0xC762C801, names without the
// NIS_ prefix). Objectives are german_GameplayAct2 keys.
const NisScene kBrideScenes[] = {
    {"NIS_BRIDE_TO_BE_INTRO", "intro", 278, 316, -1, 46.967F, 1410, 13,
     "NIS_BRIDE_TO_BE_INTRO_WEI", "NIS_BRIDE_TO_BE_INTRO_CAMERA",
     true, {909.6F, -222.7F, 20.7F}, 10},
    {"NIS_BRIDE_TO_BE_MEET_PEGGY", "meet-peggy", 250, 92, -1,
     22.5F, 676, 5,
     "NIS_BRIDE_TO_BE_MEET_PEGGY_WEI",
     "NIS_BRIDE_TO_BE_MEET_PEGGY_CAMERA",
     true, {932.3F, -223.5F, 17.5F}, 6},
    // Florist scenes at the temple (marker ~527,1570); no light rig.
    {"NIS_BRIDE_TO_BE_MID", "mid", 158, -1, -1, 10.733F, 323, 4,
     "NIS_BRIDE_TO_BE_MID_WEI", "NIS_BRIDE_TO_BE_MID_CAMERA",
     true, {526.9F, 1570.0F, 10.8F}, 2},
    {"NIS_BRIDE_TO_BE_MID_02", "mid-02", 93, -1, -1, 59.233F, 1778, 6,
     "NIS_BRIDE_TO_BE_MID_02_WEI", "NIS_BRIDE_TO_BE_MID_02_CAMERA",
     true, {528.3F, 1570.4F, 9.2F}, 15},
    {"NIS_BRIDE_TO_BE_OUTRO", "outro", 48, 127, -1, 32.333F, 971, 5,
     "NIS_BRIDE_TO_BE_OUTRO_WEI", "NIS_BRIDE_TO_BE_OUTRO_CAMERA",
     true, {1210.2F, -86.5F, 10.2F}, 9},
};
const Objective kBrideObjectives[] = {
    {0xB48C5B40U, "german_GameplayAct2"}, // drive Peggy to bridal shop
    {0x7C13D72EU, "german_GameplayAct2"}, // drive Peggy to the temple
    {0x6254872BU, "german_GameplayAct2"}, // persuade monks (orchid)
    {0x78D2CA99U, "german_GameplayAct2"}, // drop Peggy at mahjong
    {0x8541DD93U, "german_GameplayAct2"}, // drive Peggy to cake shop
    {0x0F537545U, "german_GameplayAct2"}, // intercept the cake van
    {0x8180C024U, "german_GameplayAct2"}, // hijack the cake van
    {0x7150F1F7U, "german_GameplayAct2"}, // drive van to the bus depot
    {0xBD0E602EU, "german_GameplayAct2"}, // return to Peggy's car
};
const DialogueTable kBrideDialogue[] = {
    {"german_BTB_4_Go_Shop", 530, 34},  {"german_BTB_6_Go_Take", 1382, 15},
    {"german_BTB_7_Take", 955, 36},     {"german_BTB_7a_Go_Pick", 330, 21},
    {"german_BTB_7b_Pick", 527, 14},    {"german_BTB_7c_Return", 1282, 14},
    {"german_BTB_7d_Cops", 1171, 3},    {"german_BTB_8_Go_Deliver", 1715, 18},
};

// --------------------------------------------------------- The Wedding
const NisScene kWeddingScenes[] = {
    {"NIS_WEDDING_INTRO", "intro", 252, 219, -1, 66.5F, 1996, 21,
     "NIS_WEDDING_INTRO_WEI", "NIS_WEDDING_INTRO_CAMERA",
     true, {-52.8F, 1018.2F, 17.5F}, 17},
    {"NIS_WEDDING_INTRO_PT2", "intro-pt2", 141, 199, -1,
     12.467F, 375, 5,
     "NIS_WEDDING_INTRO_PT2_WEI", "NIS_WEDDING_INTRO_PT2_CAMERA",
     true, {-103.6F, 1006.2F, 17.0F}, 6},
    // Older 61/63-track rig, no light rig, no scene marker.
    {"NIS_WEDDING_ATTACK", "attack", 408, -1, -1, 27.667F, 831, 8,
     "NIS_WEDDING_ATTACK_WEI", "NIS_WEDDING_ATTACK_CAM",
     false, {0.0F, 0.0F, 0.0F}, 0},
    {"NIS_WEDDING_FOYER", "foyer", 321, 28, 397, 13.667F, 411, 10,
     "NIS_WEDDING_FOYER_WEI", "NIS_WEDDING_FOYER_CAMERA",
     true, {-46.7F, 1044.3F, 21.4F}, 2},
    {"NIS_WEDDING_MID_3", "mid-3", 205, 174, -1, 13.9F, 418, 10,
     "NIS_WEDDING_MID_3_WEI", "NIS_WEDDING_MID_3_CAMERA",
     true, {-70.5F, 1088.1F, 18.2F}, 5},
    {"NIS_WEDDING_MID_WINSTON_DIES", "winston-dies", 17, 118, -1,
     28.633F, 860, 5,
     "NIS_WEDDING_MID_WINSTON_DIES_WEI",
     "NIS_WEDDING_MID_WINSTON_DIES_CAMERA",
     true, {-84.0F, 1018.9F, 17.9F}, 8},
    // No Wei clip (Po + Johnny + thugs only).
    {"NIS_WEDDING_PO_FLEES", "po-flees", 8, 49, -1, 7.667F, 231, 13,
     nullptr, "NIS_WEDDING_PO_FLEES_CAMERA",
     true, {-49.2F, 1068.7F, 20.0F}, 2},
    // Marker bbox is degenerate (min -377,0,0; centre unreliable),
    // stored as found, do not use it as a spawn position.
    {"NIS_WEDDING_OUTRO", "outro", 78, 200, 197, 27.2F, 817, 8,
     "NIS_WEDDING_OUTRO_WEI", "NIS_WEDDING_OUTRO_CAMERA",
     true, {-188.7F, 531.0F, 9.2F}, 8},
};
const Objective kWeddingObjectives[] = {
    {0x5D3DA3F1U, "german_GameplayAct2"}, // pick up the tuxedo
    {0x507E8528U, "german_GameplayAct2"}, // drive to the banquet hall
    {0x4E39D52DU, "german_GameplayAct2"}, // find a way into the hall
    {0x66959A9CU, "german_GameplayAct2"}, // fight through to Peggy
    {0x665FDA8BU, "german_GameplayAct2"}, // repel the attackers
    {0x3E4ED31EU, "german_GameplayAct2"}, // beat the 18k thugs
    {0x47B78F08U, "german_GameplayAct2"}, // rescue the hostage
};
const DialogueTable kWeddingDialogue[] = {
    {"german_WED_0_Tux", 110, 1},     {"german_WED_1_Intro", 947, 3},
    {"german_WED_2_Fetch", 620, 7},   {"german_WED_3_RescueA", 1014, 3},
    {"german_WED_4_RescueB", 418, 2}, {"german_WED_5_EscortA", 1104, 22},
    {"german_WED_6_EscortB", 823, 29},
};

// -------------------------------------------------------- Not Ping lead
// Teng case 03 (police case). No scene marker and no light rig for
// the briefing; face clips ship inside the same entry (422).
const NisScene kNotPingScenes[] = {
    {"NIS_TENG_CASE_03_NOTPING", "case-briefing", 422, -1, 422,
     45.167F, 1356, 5,
     "NIS_TENG_CASE_03_NOTPING_WEI", "NIS_TENG_CASE_03_NOTPING_CAM",
     false, {0.0F, 0.0F, 0.0F}, 0},
};
// Real M_PB ("Pendrew's Bugs") objectives, in objectives-XML order
// (M_PB_Catch_Thief / _Call_Raymond / _Goto_Construction /
// _Climb_Here / _Plant_Bug / _Leave_Restaurant). The previous
// Act-2 "meet/call Not Ping" keys belong to the Not Ping date,
// not to this mission, and were removed 24.12.2026.
const Objective kNotPingObjectives[] = {
    {0x91D4310DU, "german_GameplayAct1"}, // catch thief, recover bug
    {0x6C7CC35DU, "german_GameplayAct1"}, // call Raymond
    {0xCDDCA640U, "german_GameplayAct1"}, // go to construction site
    {0x6C417C56U, "german_GameplayAct1"}, // climb the construction
    {0x7F6BEAC4U, "german_GameplayAct1"}, // plant bug in vent
    {0x7DF10EEBU, "german_GameplayAct1"}, // leave the restaurant
};
const DialogueTable kNotPingDialogue[] = {
    {"german_TW_NP_01_Gameplay", 1083, 13},
    {"german_TW_NP_02_Gameplay", 622, 11},
    {"german_TW_NP_03_Gameplay", 96, 7},
};

template <typename T, std::size_t N>
constexpr std::size_t countOf(const T (&)[N]) {
    return N;
}

const Mission kMissions[] = {
    {"vendor-extortion", "VE", MissionKind::Triad,
     0xE146B045U, "german_GameplayAct1",
     0x15136CCEU, "german_Global",
     kVendorScenes, countOf(kVendorScenes),
     kVendorObjectives, countOf(kVendorObjectives),
     kVendorDialogue, countOf(kVendorDialogue),
     "M_VE", 0U, "M_GU (after M_WTHK/M_STARTER)", 0},
    {"amanda", "AM", MissionKind::Triad,
     0xEFEC7A57U, "german_GameplayAct1",
     0x86EEC23FU, "german_Global",
     kAmandaScenes, countOf(kAmandaScenes),
     kAmandaObjectives, countOf(kAmandaObjectives),
     kAmandaDialogue, countOf(kAmandaDialogue),
     "M_AM", (1U << 2), "C_PS2 (Popstar lead 2)", 3},
    {"popstar-lead", "PS", MissionKind::PoliceCase,
     0x18C013AFU, "german_Gameplay",
     0U, nullptr,
     kPopstarScenes, countOf(kPopstarScenes),
     kPopstarObjectives, countOf(kPopstarObjectives),
     kPopstarDialogue, countOf(kPopstarDialogue),
     "C_PS", (1U << 3), "C_PS_Start after E_OutToOpenWorld/M_NMC; C_PS3 also needs M_AM+M_MB", 2},
    {"night-market-chase", "NMC", MissionKind::Triad,
     0x0B8B2F6CU, "german_GameplayAct1",
     0x4C54CED3U, "german_Global",
     kChaseScenes, countOf(kChaseScenes),
     kChaseObjectives, countOf(kChaseObjectives),
     kChaseDialogue, countOf(kChaseDialogue),
     "M_NMC", (1U << 0), "M_VE", 1},
    {"mrs-chus-revenge", "MCR", MissionKind::Triad,
     0x2020CC53U, "german_Global",
     0x48B547A9U, "german_Global",
     kMrsChuScenes, countOf(kMrsChuScenes),
     kMrsChuObjectives, countOf(kMrsChuObjectives),
     kMrsChuDialogue, countOf(kMrsChuDialogue),
     "M_MCR", (1U << 10) | (1U << 8), "C_R4 (after M_CK3/M_WED)", 10},
    {"club-bam-bam", "BBC", MissionKind::Triad,
     0xF95D74A7U, "german_GameplayAct1",
     0xF31D4DD6U, "german_Global",
     kBamBamScenes, countOf(kBamBamScenes),
     kBamBamObjectives, countOf(kBamBamObjectives),
     kBamBamDialogue, countOf(kBamBamDialogue),
     "M_BBC", (1U << 1) | (1U << 2), "M_AM + C_PS2 + M_MB", 4},
    {"meet-the-new-boss", "TNB", MissionKind::Triad,
     0xFEC69D12U, "german_Global",
     0x7EA8406CU, "german_Global",
     kNewBossScenes, countOf(kNewBossScenes),
     kNewBossObjectives, countOf(kNewBossObjectives),
     kNewBossDialogue, countOf(kNewBossDialogue),
     "M_TNB", (1U << 10) | (1U << 8), "C_R4 (after M_CK3/M_WED)", 11},
    {"uncle-po", "UP", MissionKind::Triad,
     0xA31919DDU, "german_Global",
     0x235030DCU, "german_Global",
     kUnclePoScenes, countOf(kUnclePoScenes),
     kUnclePoObjectives, countOf(kUnclePoObjectives),
     kUnclePoDialogue, countOf(kUnclePoDialogue),
     "M_UP", (1U << 11) | (1U << 8), "SweatshopSleep (M_SS + C_R2); M_SS after M_TG/M_PB", 7},
    {"hotshot-lead", "R", MissionKind::PoliceCase,
     0x54589055U, "german_Gameplay", // HOTSHOT (verified)
     0U, nullptr,
     kHotshotScenes, countOf(kHotshotScenes),
     kHotshotObjectives, countOf(kHotshotObjectives),
     kHotshotDialogue, countOf(kHotshotDialogue),
     "C_R", (1U << 2) | (1U << 5), "C_R_Start after TextPrePB/SnitchScene (C_PS3+M_CK1); C_R4 completion after M_CK3/M_WED", 6},
    {"bride-to-be", "BTB", MissionKind::Triad,
     0x8FF241F8U, "german_GameplayAct2",
     0x6F632273U, "german_Global",
     kBrideScenes, countOf(kBrideScenes),
     kBrideObjectives, countOf(kBrideObjectives),
     kBrideDialogue, countOf(kBrideDialogue),
     "M_BTB", (1U << 7), "M_CK2 (after M_UP)", 8},
    {"the-wedding", "WED", MissionKind::Triad,
     0xAC065E7AU, "german_GameplayAct2",
     0x205BB2C9U, "german_Global",
     kWeddingScenes, countOf(kWeddingScenes),
     kWeddingObjectives, countOf(kWeddingObjectives),
     kWeddingDialogue, countOf(kWeddingDialogue),
     "M_WED", (1U << 9) | (1U << 7), "M_BTB + R_NP_03 (after M_CK2/M_UP)", 9},
    {"not-ping-lead", "PB", MissionKind::PoliceCase,
     0x058861ABU, "german_Gameplay",
     0U, nullptr,
     kNotPingScenes, countOf(kNotPingScenes),
     kNotPingObjectives, countOf(kNotPingObjectives),
     kNotPingDialogue, countOf(kNotPingDialogue),
     "M_PB", (1U << 2) | (1U << 5), "TextPrePB/SnitchScene (C_PS3+M_CK1; M_CK1 after M_BBC)", 5},
};

} // namespace

const Mission* missions(std::size_t& count) {
    count = countOf(kMissions);
    return kMissions;
}

const Mission* findMission(const char* id) {
    if (id == nullptr) {
        return nullptr;
    }
    for (const Mission& mission : kMissions) {
        if (std::strcmp(mission.id, id) == 0) {
            return &mission;
        }
    }
    return nullptr;
}

const Mission* nextMission(const char* id) {
    // Next by chainRank (linear extension of the real dependency
    // graph), not by storage order in kMissions.
    const Mission* current = findMission(id);
    if (current == nullptr) {
        return nullptr;
    }
    for (const Mission& mission : kMissions) {
        if (mission.chainRank == current->chainRank + 1) {
            return &mission;
        }
    }
    return nullptr;
}

float totalNisSeconds(const Mission& mission) {
    float total = 0.0F;
    for (std::size_t i = 0; i < mission.sceneCount; ++i) {
        total += mission.scenes[i].durationSeconds;
    }
    return total;
}

bool validateChain() {
    for (std::size_t i = 0; i < countOf(kMissions); ++i) {
        const Mission& mission = kMissions[i];
        if (mission.id == nullptr || mission.sceneCount == 0 ||
            mission.objectiveCount == 0 || mission.titleKey == 0 ||
            mission.gamesliceId == nullptr ||
            mission.externalPrerequisites == nullptr ||
            mission.chainRank < 0 ||
            static_cast<std::size_t>(mission.chainRank) >=
                countOf(kMissions) ||
            (mission.prerequisiteMask >> countOf(kMissions)) != 0 ||
            (mission.prerequisiteMask & (1U << i)) != 0) {
            return false;
        }
        for (std::size_t j = 0; j < countOf(kMissions); ++j) {
            if (j != i &&
                kMissions[j].chainRank == mission.chainRank) {
                return false; // ranks must be a permutation
            }
            if ((mission.prerequisiteMask & (1U << j)) != 0 &&
                kMissions[j].chainRank >= mission.chainRank) {
                return false; // prerequisite must come first
            }
        }
        for (std::size_t j = i + 1; j < countOf(kMissions); ++j) {
            if (std::strcmp(mission.id, kMissions[j].id) == 0) {
                return false;
            }
        }
        for (std::size_t s = 0; s < mission.sceneCount; ++s) {
            const NisScene& scene = mission.scenes[s];
            if (scene.sceneName == nullptr ||
                std::strncmp(scene.sceneName, "NIS_", 4) != 0 ||
                scene.entryIndex < 0 || scene.durationSeconds <= 0.0F ||
                scene.animClipCount <= 0 ||
                std::abs(scene.frames -
                         std::lround(scene.durationSeconds * 30.0F)) > 2) {
                return false;
            }
        }
        for (std::size_t o = 0; o < mission.objectiveCount; ++o) {
            if (mission.objectives[o].locKey == 0 ||
                mission.objectives[o].locTable == nullptr) {
                return false;
            }
        }
        // Script steps (Teil C): validateChain used to ignore
        // them entirely, so a bad objective/scene index or a
        // zero radius would only fail at runtime on the device.
        std::size_t stepCount = 0;
        const ScriptStep* steps = scriptSteps(mission.id, stepCount);
        if (steps == nullptr || stepCount == 0) {
            return false;
        }
        int lastObjective = -1;
        for (std::size_t st = 0; st < stepCount; ++st) {
            const ScriptStep& step = steps[st];
            if (step.objectiveIndex < 0 ||
                static_cast<std::size_t>(step.objectiveIndex) >=
                    mission.objectiveCount ||
                step.objectiveIndex < lastObjective ||
                step.sceneIndex < -1 ||
                step.sceneIndex >=
                    static_cast<int>(mission.sceneCount) ||
                !(step.markerRadius > 0.0F) ||
                step.markerRadius > 500.0F ||
                step.targetCount < 1 || step.targetCount > 100 ||
                !std::isfinite(step.marker[0]) ||
                !std::isfinite(step.marker[1]) ||
                !std::isfinite(step.marker[2])) {
                return false;
            }
            lastObjective = step.objectiveIndex;
        }
    }
    return true;
}


// ------------------------------------------------------------------
// Mission scripting runtime (2.4.0, see header).
// ENGINE PLACEHOLDERS (not original data): step order is a
// playable subset of the real objectives-XML list, markers reuse
// verified NIS scene-marker centres (not objective trigger
// positions), and radii/target counts/rewards are invented
// engine design values. Real trigger volumes, enemy counts and
// reward amounts live in the Skookum gameslice bytecode and the
// rewards-progression property sets, which are not decoded yet
// (see docs/STORY-MISSIONS.md). Do not present these numbers as
// original Sleeping Dogs values.
namespace {

// {objective, kind, marker, radius, targets, sceneBefore}
const ScriptStep kVendorSteps[] = {
    {0, ObjectiveKind::Reach, {880.5F, -219.4F, 26.4F}, 6.0F, 1, 0},
    {1, ObjectiveKind::Reach, {880.5F, -219.4F, 26.4F}, 8.0F, 1, -1},
    {2, ObjectiveKind::Reach, {1008.5F, -292.9F, 18.7F}, 6.0F, 1, -1},
    {3, ObjectiveKind::Collect, {1008.5F, -292.9F, 18.7F}, 5.0F, 1, -1},
    {4, ObjectiveKind::Collect, {1008.5F, -292.9F, 18.7F}, 5.0F, 1, -1},
    {5, ObjectiveKind::Collect, {1008.5F, -292.9F, 18.7F}, 5.0F, 1, -1},
    {6, ObjectiveKind::Collect, {1008.5F, -292.9F, 18.7F}, 5.0F, 1, -1},
    {7, ObjectiveKind::Collect, {1008.5F, -292.9F, 18.7F}, 5.0F, 1, -1},
    {8, ObjectiveKind::Defeat, {1136.2F, -244.1F, 17.3F}, 12.0F, 3, 1},
    {9, ObjectiveKind::Talk, {1008.5F, -292.9F, 18.7F}, 5.0F, 1, 2},
};
const ScriptStep kAmandaSteps[] = {
    {0, ObjectiveKind::Talk, {898.3F, -132.0F, 27.4F}, 5.0F, 1, 0},
    {1, ObjectiveKind::Reach, {902.4F, -465.3F, 12.3F}, 10.0F, 1, -1},
    {2, ObjectiveKind::Reach, {902.4F, -465.3F, 12.3F}, 6.0F, 1, 1},
    {3, ObjectiveKind::Reach, {899.0F, -462.5F, 11.1F}, 10.0F, 1, -1},
    {4, ObjectiveKind::Reach, {899.0F, -462.5F, 11.1F}, 6.0F, 1, 3},
    {5, ObjectiveKind::Collect, {899.0F, -462.5F, 11.1F}, 5.0F, 1, -1},
};
const ScriptStep kPopstarSteps[] = {
    {0, ObjectiveKind::Talk, {1449.8F, -525.2F, 13.9F}, 5.0F, 1, 0},
    {1, ObjectiveKind::Talk, {1449.8F, -525.2F, 13.9F}, 5.0F, 1, -1},
    {2, ObjectiveKind::Collect, {1449.8F, -525.2F, 13.9F}, 5.0F, 1, -1},
    {3, ObjectiveKind::Defeat, {1449.8F, -525.2F, 13.9F}, 14.0F, 3, -1},
    {4, ObjectiveKind::Defeat, {1449.8F, -525.2F, 13.9F}, 14.0F, 3, -1},
    {5, ObjectiveKind::Reach, {1449.8F, -525.2F, 13.9F}, 8.0F, 1, -1},
    {6, ObjectiveKind::Chase, {1449.8F, -525.2F, 13.9F}, 30.0F, 1, 2},
    {7, ObjectiveKind::Photo, {1449.8F, -525.2F, 13.9F}, 25.0F, 1, -1},
};
const ScriptStep kChaseSteps[] = {
    {0, ObjectiveKind::Talk, {908.3F, -223.2F, 21.4F}, 5.0F, 1, 0},
    {1, ObjectiveKind::Reach, {1006.9F, -299.5F, 17.1F}, 8.0F, 1, 1},
    {2, ObjectiveKind::Chase, {1008.0F, -250.1F, 29.8F}, 20.0F, 1, -1},
    {3, ObjectiveKind::Defeat, {1008.0F, -250.1F, 29.8F}, 14.0F, 4, 2},
    {4, ObjectiveKind::Chase, {1012.9F, -248.5F, 29.7F}, 10.0F, 1, -1},
    {5, ObjectiveKind::Defeat, {1012.9F, -248.5F, 29.7F}, 10.0F, 1, -1},
    {6, ObjectiveKind::Reach, {1012.9F, -248.5F, 29.7F}, 6.0F, 1, 3},
};
const ScriptStep kMrsChuSteps[] = {
    {0, ObjectiveKind::Defeat, {906.4F, -224.2F, 21.6F}, 16.0F, 4, 0},
    {1, ObjectiveKind::Defeat, {906.4F, -224.2F, 21.6F}, 16.0F, 3, -1},
    {2, ObjectiveKind::Defeat, {907.2F, -227.0F, 13.4F}, 14.0F, 3, 2},
};
const ScriptStep kBamBamSteps[] = {
    {0, ObjectiveKind::Reach, {903.5F, 80.2F, 29.5F}, 12.0F, 1, 0},
    {1, ObjectiveKind::Talk, {903.5F, 80.2F, 29.5F}, 5.0F, 1, -1},
    {2, ObjectiveKind::Talk, {903.5F, 80.2F, 29.5F}, 5.0F, 1, -1},
    {3, ObjectiveKind::Reach, {903.5F, 80.2F, 29.5F}, 6.0F, 1, 1},
    {4, ObjectiveKind::Defeat, {903.5F, 80.2F, 29.5F}, 14.0F, 3, -1},
    {5, ObjectiveKind::Reach, {903.5F, 80.2F, 29.5F}, 6.0F, 1, -1},
    {6, ObjectiveKind::Talk, {903.5F, 80.2F, 29.5F}, 5.0F, 1, -1},
    {7, ObjectiveKind::Defeat, {909.5F, 80.3F, 25.0F}, 16.0F, 5, -1},
    {8, ObjectiveKind::Defeat, {909.5F, 80.3F, 25.0F}, 16.0F, 4, -1},
    {9, ObjectiveKind::Escape, {909.5F, 80.3F, 25.0F}, 10.0F, 1, 2},
};
const ScriptStep kNewBossSteps[] = {
    {0, ObjectiveKind::Talk, {915.2F, 77.1F, 29.4F}, 6.0F, 1, 0},
    {1, ObjectiveKind::Defeat, {843.4F, 27.9F, 23.5F}, 18.0F, 5, 1},
    {2, ObjectiveKind::Defeat, {923.9F, 670.3F, 18.9F}, 14.0F, 1, 4},
    {3, ObjectiveKind::Escape, {926.3F, 658.1F, 20.1F}, 40.0F, 1, 5},
};
const ScriptStep kUnclePoSteps[] = {
    {0, ObjectiveKind::Talk, {916.8F, 78.6F, 29.8F}, 6.0F, 1, 0},
    {1, ObjectiveKind::Talk, {782.7F, 1028.1F, 5.7F}, 6.0F, 1, 1},
    {2, ObjectiveKind::Reach, {667.1F, 586.0F, 28.5F}, 10.0F, 1, 5},
    {3, ObjectiveKind::Reach, {667.1F, 586.0F, 28.5F}, 10.0F, 1, -1},
};
const ScriptStep kHotshotSteps[] = {
    {0, ObjectiveKind::Race, {1443.7F, -525.1F, 13.3F}, 30.0F, 1, 0},
    {1, ObjectiveKind::Reach, {1443.7F, -525.1F, 13.3F}, 12.0F, 1, -1},
    {2, ObjectiveKind::Race, {1443.7F, -525.1F, 13.3F}, 30.0F, 1, -1},
    {3, ObjectiveKind::Talk, {1443.7F, -525.1F, 13.3F}, 6.0F, 1, -1},
    {4, ObjectiveKind::Chase, {1443.7F, -525.1F, 13.3F}, 40.0F, 1, -1},
    {5, ObjectiveKind::Collect, {1443.7F, -525.1F, 13.3F}, 6.0F, 1, -1},
    {6, ObjectiveKind::Chase, {1443.7F, -525.1F, 13.3F}, 40.0F, 1, -1},
    {7, ObjectiveKind::Defeat, {1443.7F, -525.1F, 13.3F}, 20.0F, 1, -1},
};

const ScriptStep kBrideSteps[] = {
    {0, ObjectiveKind::Reach, {932.3F, -223.5F, 17.5F}, 12.0F, 1, 0},
    {1, ObjectiveKind::Reach, {526.9F, 1570.0F, 10.8F}, 14.0F, 1, 2},
    {2, ObjectiveKind::Talk, {528.3F, 1570.4F, 9.2F}, 6.0F, 1, 3},
    {3, ObjectiveKind::Reach, {909.6F, -222.7F, 20.7F}, 12.0F, 1, -1},
    {4, ObjectiveKind::Reach, {1210.2F, -86.5F, 10.2F}, 12.0F, 1, -1},
    {5, ObjectiveKind::Chase, {1210.2F, -86.5F, 10.2F}, 40.0F, 1, -1},
    {6, ObjectiveKind::Collect, {1210.2F, -86.5F, 10.2F}, 8.0F, 1, -1},
    {7, ObjectiveKind::Reach, {932.3F, -223.5F, 17.5F}, 14.0F, 1, -1},
    {8, ObjectiveKind::Reach, {932.3F, -223.5F, 17.5F}, 8.0F, 1, 4},
};
const ScriptStep kWeddingSteps[] = {
    {0, ObjectiveKind::Collect, {-52.8F, 1018.2F, 17.5F}, 8.0F, 1, 0},
    {1, ObjectiveKind::Reach, {-103.6F, 1006.2F, 17.0F}, 14.0F, 1, 1},
    {2, ObjectiveKind::Reach, {-46.7F, 1044.3F, 21.4F}, 8.0F, 1, 3},
    {3, ObjectiveKind::Defeat, {-70.5F, 1088.1F, 18.2F}, 16.0F, 5, 2},
    {4, ObjectiveKind::Defeat, {-84.0F, 1018.9F, 17.9F}, 16.0F, 5, 5},
    {5, ObjectiveKind::Defeat, {-49.2F, 1068.7F, 20.0F}, 16.0F, 4, 6},
    {6, ObjectiveKind::Talk, {-49.2F, 1068.7F, 20.0F}, 8.0F, 1, 7},
};
const ScriptStep kNotPingSteps[] = {
    // No NIS marker for this case; markers reuse the Teng HQ
    // briefing position of the Popstar/Hotshot cases.
    {0, ObjectiveKind::Talk, {1443.7F, -525.1F, 13.3F}, 6.0F, 1, 0},
    {1, ObjectiveKind::Talk, {1443.7F, -525.1F, 13.3F}, 6.0F, 1, -1},
    {2, ObjectiveKind::Reach, {1443.7F, -525.1F, 13.3F}, 12.0F, 1, -1},
    {3, ObjectiveKind::Reach, {1443.7F, -525.1F, 13.3F}, 10.0F, 1, -1},
    {4, ObjectiveKind::Collect, {1443.7F, -525.1F, 13.3F}, 6.0F, 1, -1},
    {5, ObjectiveKind::Collect, {1443.7F, -525.1F, 13.3F}, 6.0F, 1, -1},
};

struct ScriptEntry {
    const char* missionId;
    const ScriptStep* steps;
    std::size_t stepCount;
    Reward reward;
};

const ScriptEntry kScripts[] = {
    {"vendor-extortion", kVendorSteps, countOf(kVendorSteps),
     {2000, 100, 0, 0}},
    {"amanda", kAmandaSteps, countOf(kAmandaSteps), {500, 25, 0, 50}},
    {"popstar-lead", kPopstarSteps, countOf(kPopstarSteps),
     {1000, 0, 150, 0}},
    {"night-market-chase", kChaseSteps, countOf(kChaseSteps),
     {3000, 150, 0, 0}},
    {"mrs-chus-revenge", kMrsChuSteps, countOf(kMrsChuSteps),
     {4000, 200, 0, 0}},
    {"club-bam-bam", kBamBamSteps, countOf(kBamBamSteps),
     {6000, 250, 0, 50}},
    {"meet-the-new-boss", kNewBossSteps, countOf(kNewBossSteps),
     {8000, 300, 0, 0}},
    {"uncle-po", kUnclePoSteps, countOf(kUnclePoSteps),
     {10000, 350, 0, 50}},
    {"hotshot-lead", kHotshotSteps, countOf(kHotshotSteps),
     {3000, 0, 200, 0}},
    {"bride-to-be", kBrideSteps, countOf(kBrideSteps),
     {12000, 400, 0, 100}},
    {"the-wedding", kWeddingSteps, countOf(kWeddingSteps),
     {15000, 500, 0, 100}},
    {"not-ping-lead", kNotPingSteps, countOf(kNotPingSteps),
     {4000, 0, 250, 0}},
};

const ScriptEntry* findScript(const char* missionId) {
    if (missionId == nullptr) {
        return nullptr;
    }
    for (const ScriptEntry& entry : kScripts) {
        if (std::strcmp(entry.missionId, missionId) == 0) {
            return &entry;
        }
    }
    return nullptr;
}

void putU32(std::uint8_t* out, std::size_t offset, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) {
        out[offset + static_cast<std::size_t>(i)] =
            static_cast<std::uint8_t>(value >> (i * 8));
    }
}
std::uint32_t getU32(const std::uint8_t* data, std::size_t offset) {
    std::uint32_t value = 0;
    for (int i = 0; i < 4; ++i) {
        value |= static_cast<std::uint32_t>(
                     data[offset + static_cast<std::size_t>(i)])
                 << (i * 8);
    }
    return value;
}
void putF32(std::uint8_t* out, std::size_t offset, float value) {
    std::uint32_t bits = 0;
    std::memcpy(&bits, &value, 4);
    putU32(out, offset, bits);
}
float getF32(const std::uint8_t* data, std::size_t offset) {
    const std::uint32_t bits = getU32(data, offset);
    float value = 0.0F;
    std::memcpy(&value, &bits, 4);
    return value;
}
std::uint32_t checksum(const std::uint8_t* data, std::size_t size) {
    std::uint32_t hash = 2166136261U; // FNV-1a
    for (std::size_t i = 0; i < size; ++i) {
        hash ^= data[i];
        hash *= 16777619U;
    }
    return hash;
}

} // namespace

const ScriptStep* scriptSteps(const char* missionId, std::size_t& count) {
    const ScriptEntry* entry = findScript(missionId);
    if (entry == nullptr) {
        count = 0;
        return nullptr;
    }
    count = entry->stepCount;
    return entry->steps;
}

Reward rewardFor(const char* missionId) {
    const ScriptEntry* entry = findScript(missionId);
    return entry != nullptr ? entry->reward : Reward{};
}

bool serializeSave(const SaveState& save, std::uint8_t* out,
                   std::size_t capacity) {
    if (out == nullptr || capacity < kSaveStateBytes) {
        return false;
    }
    std::memset(out, 0, kSaveStateBytes);
    std::memcpy(out, "SDIE", 4);
    putU32(out, 4, save.version);
    putU32(out, 8, save.completedMask);
    putU32(out, 12, static_cast<std::uint32_t>(save.activeMission));
    putU32(out, 16, static_cast<std::uint32_t>(save.activeStep));
    putU32(out, 20, static_cast<std::uint32_t>(save.activeCounter));
    putU32(out, 24, static_cast<std::uint32_t>(save.cashHkd));
    putU32(out, 28, static_cast<std::uint32_t>(save.triadXp));
    putU32(out, 32, static_cast<std::uint32_t>(save.copXp));
    putU32(out, 36, static_cast<std::uint32_t>(save.faceXp));
    putF32(out, 40, save.playerPos[0]);
    putF32(out, 44, save.playerPos[1]);
    putF32(out, 48, save.playerPos[2]);
    putF32(out, 52, save.playSeconds);
    putU32(out, 56, checksum(out, 56));
    // v2: intro-chain mask in the formerly reserved tail. The
    // checksum covers bytes 0..55 exactly as in v1, so a v1
    // reader still parses the shared fields.
    putU32(out, 60, save.introCompletedMask & kIntroAllDone);
    // Never write a blob deserializeSave would reject.
    SaveState roundtrip;
    return deserializeSave(out, kSaveStateBytes, roundtrip);
}

bool deserializeSave(const std::uint8_t* data, std::size_t size,
                     SaveState& out) {
    if (data == nullptr || size < kSaveStateBytes ||
        std::memcmp(data, "SDIE", 4) != 0 ||
        getU32(data, 56) != checksum(data, 56)) {
        return false;
    }
    SaveState save;
    save.version = getU32(data, 4);
    if (save.version != 1 && save.version != 2) {
        return false;
    }
    save.introCompletedMask =
        save.version == 2 ? (getU32(data, 60) & kIntroAllDone) : 0;
    // Intro bits must be a prefix of STARTER -> WTHK -> GU; a
    // mask with GU done but WTHK open is corrupt, not a state
    // the real dependency graph can produce.
    if (save.introCompletedMask != 0 &&
        save.introCompletedMask != kIntroStarterDone &&
        save.introCompletedMask !=
            (kIntroStarterDone | kIntroWthkDone) &&
        save.introCompletedMask != kIntroAllDone) {
        return false;
    }
    std::size_t missionCount = 0;
    missions(missionCount);
    save.completedMask = getU32(data, 8);
    if (missionCount < 32 &&
        (save.completedMask >> missionCount) != 0) {
        return false;
    }
    save.activeMission = static_cast<std::int32_t>(getU32(data, 12));
    save.activeStep = static_cast<std::int32_t>(getU32(data, 16));
    save.activeCounter = static_cast<std::int32_t>(getU32(data, 20));
    save.cashHkd = static_cast<std::int32_t>(getU32(data, 24));
    save.triadXp = static_cast<std::int32_t>(getU32(data, 28));
    save.copXp = static_cast<std::int32_t>(getU32(data, 32));
    save.faceXp = static_cast<std::int32_t>(getU32(data, 36));
    save.playerPos[0] = getF32(data, 40);
    save.playerPos[1] = getF32(data, 44);
    save.playerPos[2] = getF32(data, 48);
    save.playSeconds = getF32(data, 52);
    if (save.activeMission < -1 ||
        save.activeMission >= static_cast<std::int32_t>(missionCount) ||
        save.activeStep < 0 || save.activeCounter < 0 ||
        save.cashHkd < 0 || save.triadXp < 0 || save.copXp < 0 ||
        save.faceXp < 0 || !std::isfinite(save.playerPos[0]) ||
        !std::isfinite(save.playerPos[1]) ||
        !std::isfinite(save.playerPos[2]) ||
        std::abs(save.playerPos[0]) > 20000.0F ||
        std::abs(save.playerPos[1]) > 20000.0F ||
        std::abs(save.playerPos[2]) > 2000.0F ||
        !std::isfinite(save.playSeconds) || save.playSeconds < 0.0F ||
        save.playSeconds > 3600.0F * 24.0F * 365.0F) {
        return false;
    }
    // Active mission must be a real, unfinished step of a real
    // mission (Teil C: activeStep <= 64 used to accept steps
    // past the end, which then soft-locked advanceObjective).
    if (save.activeMission >= 0) {
        if ((save.completedMask &
             (1U << static_cast<unsigned>(save.activeMission))) != 0) {
            return false;
        }
        std::size_t count = 0;
        const Mission* all = missions(count);
        std::size_t stepCount = 0;
        const ScriptStep* steps =
            scriptSteps(all[save.activeMission].id, stepCount);
        if (steps == nullptr ||
            static_cast<std::size_t>(save.activeStep) >= stepCount ||
            save.activeCounter >= steps[save.activeStep].targetCount) {
            return false;
        }
    } else if (save.activeStep != 0 || save.activeCounter != 0) {
        return false;
    }
    // A completed mission's in-set prerequisites must also be
    // completed; otherwise the mask cannot come from real play.
    {
        std::size_t count = 0;
        const Mission* all = missions(count);
        for (std::size_t i = 0; i < count; ++i) {
            if ((save.completedMask & (1U << i)) != 0 &&
                (save.completedMask & all[i].prerequisiteMask) !=
                    all[i].prerequisiteMask) {
                return false;
            }
        }
    }
    out = save;
    return true;
}

bool isAvailable(const SaveState& save, int missionIndex) {
    std::size_t count = 0;
    const Mission* all = missions(count);
    if (missionIndex < 0 ||
        static_cast<std::size_t>(missionIndex) >= count) {
        return false;
    }
    if ((save.completedMask &
         (1U << static_cast<unsigned>(missionIndex))) != 0) {
        return false; // already completed
    }
    // Real dependency graph (Global.big metagame XML): a mission
    // unlocks when its in-set prerequisites are completed.
    if ((save.completedMask & all[missionIndex].prerequisiteMask) !=
        all[missionIndex].prerequisiteMask) {
        return false;
    }
    // Vendor Extortion additionally requires the real opening
    // chain M_STARTER -> M_WTHK -> M_GU (Teil C; before this a
    // new game unlocked M_VE immediately and the app skipped
    // the intro). Other external prerequisites (M_MB, M_CK1..3)
    // stay documented-only until those missions are playable.
    if (std::strcmp(all[missionIndex].gamesliceId, "M_VE") == 0 &&
        (save.introCompletedMask & kIntroAllDone) != kIntroAllDone) {
        return false;
    }
    return true;
}

MissionState missionState(const SaveState& save, int missionIndex) {
    std::size_t count = 0;
    missions(count);
    if (missionIndex < 0 ||
        static_cast<std::size_t>(missionIndex) >= count) {
        return MissionState::Locked;
    }
    if ((save.completedMask &
         (1U << static_cast<unsigned>(missionIndex))) != 0) {
        return MissionState::Completed;
    }
    if (save.activeMission == missionIndex) {
        return MissionState::Active;
    }
    return isAvailable(save, missionIndex) ? MissionState::Available
                                           : MissionState::Locked;
}

bool startMission(const SaveState& save, int missionIndex,
                  MissionProgress& progress) {
    if (!isAvailable(save, missionIndex)) {
        return false;
    }
    progress = MissionProgress{};
    progress.missionIndex = missionIndex;
    progress.state = MissionState::Active;
    return true;
}

bool startMission(SaveState& save, int missionIndex,
                  MissionProgress& progress) {
    if (save.activeMission >= 0 &&
        save.activeMission != missionIndex) {
        return false; // one active story mission at a time
    }
    if (!startMission(static_cast<const SaveState&>(save),
                      missionIndex, progress)) {
        return false;
    }
    save.activeMission = missionIndex;
    save.activeStep = 0;
    save.activeCounter = 0;
    return true;
}

bool failMission(SaveState& save, MissionProgress& progress) {
    if (progress.state != MissionState::Active ||
        progress.missionIndex < 0) {
        return false;
    }
    progress.state = MissionState::Failed;
    progress.counter = 0;
    if (save.activeMission == progress.missionIndex) {
        save.activeMission = -1;
        save.activeStep = 0;
        save.activeCounter = 0;
    }
    return true;
}

const Mission* nextAvailableMission(const SaveState& save) {
    std::size_t count = 0;
    const Mission* all = missions(count);
    const Mission* best = nullptr;
    for (std::size_t i = 0; i < count; ++i) {
        if (!isAvailable(save, static_cast<int>(i))) continue;
        if (best == nullptr || all[i].chainRank < best->chainRank) {
            best = &all[i];
        }
    }
    return best;
}

bool currentObjective(const MissionProgress& progress,
                      std::uint32_t& outLocKey,
                      const char*& outLocTable) {
    outLocKey = 0;
    outLocTable = nullptr;
    if (progress.state != MissionState::Active ||
        progress.missionIndex < 0) {
        return false;
    }
    std::size_t count = 0;
    const Mission* all = missions(count);
    if (static_cast<std::size_t>(progress.missionIndex) >= count) {
        return false;
    }
    const Mission& mission = all[progress.missionIndex];
    std::size_t stepCount = 0;
    const ScriptStep* steps = scriptSteps(mission.id, stepCount);
    if (steps == nullptr || progress.stepIndex < 0 ||
        static_cast<std::size_t>(progress.stepIndex) >= stepCount) {
        return false;
    }
    const int objectiveIndex = steps[progress.stepIndex].objectiveIndex;
    if (objectiveIndex < 0 ||
        static_cast<std::size_t>(objectiveIndex) >=
            mission.objectiveCount) {
        return false;
    }
    outLocKey = mission.objectives[objectiveIndex].locKey;
    outLocTable = mission.objectives[objectiveIndex].locTable;
    return outLocKey != 0;
}

AdvanceResult advanceObjective(SaveState& save,
                               MissionProgress& progress,
                               const ObjectiveEvent& event) {
    if (progress.state != MissionState::Active ||
        progress.missionIndex < 0) {
        return AdvanceResult::Ignored;
    }
    std::size_t count = 0;
    const Mission* all = missions(count);
    if (static_cast<std::size_t>(progress.missionIndex) >= count) {
        return AdvanceResult::Ignored;
    }
    const Mission& mission = all[progress.missionIndex];
    std::size_t stepCount = 0;
    const ScriptStep* steps = scriptSteps(mission.id, stepCount);
    if (steps == nullptr || progress.stepIndex < 0 ||
        static_cast<std::size_t>(progress.stepIndex) >= stepCount) {
        return AdvanceResult::Ignored;
    }
    // Never pay a reward twice for a mission the save already
    // marks completed (stale/fabricated progress object).
    if ((save.completedMask &
         (1U << static_cast<unsigned>(progress.missionIndex))) != 0) {
        progress.state = MissionState::Completed;
        return AdvanceResult::Ignored;
    }
    const ScriptStep& step = steps[progress.stepIndex];
    if (event.kind != step.kind) {
        return AdvanceResult::Ignored;
    }
    const auto insideMarker = [&]() {
        const float dx = event.playerPos[0] - step.marker[0];
        const float dy = event.playerPos[1] - step.marker[1];
        return std::isfinite(dx) && std::isfinite(dy) &&
               std::sqrt(dx * dx + dy * dy) <= step.markerRadius;
    };
    if (step.kind == ObjectiveKind::Defeat) {
        // KOs only count in the fight area around the marker.
        if (!insideMarker()) {
            return AdvanceResult::Ignored;
        }
        const int amount = std::max(0, std::min(event.amount, 1000));
        progress.counter =
            std::min(step.targetCount, progress.counter + amount);
        if (progress.counter < step.targetCount) {
            if (save.activeMission == progress.missionIndex) {
                save.activeCounter = progress.counter;
            }
            return AdvanceResult::Ignored;
        }
    } else if (step.kind == ObjectiveKind::Reach ||
               step.kind == ObjectiveKind::Talk ||
               step.kind == ObjectiveKind::Collect ||
               step.kind == ObjectiveKind::Photo) {
        if (!insideMarker()) {
            return AdvanceResult::Ignored;
        }
    } else if (!event.succeeded) {
        // Chase / Escape / Race failure event: step stays active
        // (failMission is the caller's explicit decision).
        return AdvanceResult::Ignored;
    }
    progress.counter = 0;
    ++progress.stepIndex;
    if (static_cast<std::size_t>(progress.stepIndex) < stepCount) {
        if (save.activeMission == progress.missionIndex) {
            save.activeStep = progress.stepIndex;
            save.activeCounter = 0;
        }
        return AdvanceResult::StepAdvanced;
    }
    progress.state = MissionState::Completed;
    save.completedMask |=
        1U << static_cast<unsigned>(progress.missionIndex);
    const Reward reward = rewardFor(mission.id);
    const auto addSaturating = [](std::int32_t& field, int delta) {
        const std::int64_t sum =
            static_cast<std::int64_t>(field) + delta;
        field = static_cast<std::int32_t>(
            std::max<std::int64_t>(0, std::min<std::int64_t>(
                                          sum, 2000000000LL)));
    };
    addSaturating(save.cashHkd, reward.cashHkd);
    addSaturating(save.triadXp, reward.triadXp);
    addSaturating(save.copXp, reward.copXp);
    addSaturating(save.faceXp, reward.faceXp);
    if (save.activeMission == progress.missionIndex) {
        save.activeMission = -1;
        save.activeStep = 0;
        save.activeCounter = 0;
    }
    return AdvanceResult::MissionComplete;
}

bool currentMarker(const MissionProgress& progress, float outPos[3],
                   float& outRadius, ObjectiveKind& outKind,
                   std::uint32_t& outLocKey) {
    if (progress.state != MissionState::Active ||
        progress.missionIndex < 0 || outPos == nullptr) {
        return false;
    }
    std::size_t count = 0;
    const Mission* all = missions(count);
    if (static_cast<std::size_t>(progress.missionIndex) >= count) {
        return false;
    }
    const Mission& mission = all[progress.missionIndex];
    std::size_t stepCount = 0;
    const ScriptStep* steps = scriptSteps(mission.id, stepCount);
    if (steps == nullptr || progress.stepIndex < 0 ||
        static_cast<std::size_t>(progress.stepIndex) >= stepCount) {
        return false;
    }
    const ScriptStep& step = steps[progress.stepIndex];
    outPos[0] = step.marker[0];
    outPos[1] = step.marker[1];
    outPos[2] = step.marker[2];
    outRadius = step.markerRadius;
    outKind = step.kind;
    outLocKey = step.objectiveIndex >= 0 &&
                        static_cast<std::size_t>(step.objectiveIndex) <
                            mission.objectiveCount
                    ? mission.objectives[step.objectiveIndex].locKey
                    : 0;
    return true;
}

} // namespace sdie::story

extern "C" {

int sdie_story_mission_count() {
    std::size_t count = 0;
    sdie::story::missions(count);
    return static_cast<int>(count);
}

int sdie_story_scene_count(int missionIndex) {
    std::size_t count = 0;
    const sdie::story::Mission* all = sdie::story::missions(count);
    if (missionIndex < 0 || static_cast<std::size_t>(missionIndex) >= count) {
        return -1;
    }
    return static_cast<int>(all[missionIndex].sceneCount);
}

int sdie_story_objective_count(int missionIndex) {
    std::size_t count = 0;
    const sdie::story::Mission* all = sdie::story::missions(count);
    if (missionIndex < 0 || static_cast<std::size_t>(missionIndex) >= count) {
        return -1;
    }
    return static_cast<int>(all[missionIndex].objectiveCount);
}

int sdie_story_mission_id(int missionIndex, char* buffer, int capacity) {
    std::size_t count = 0;
    const sdie::story::Mission* all = sdie::story::missions(count);
    if (missionIndex < 0 || static_cast<std::size_t>(missionIndex) >= count ||
        buffer == nullptr || capacity <= 0) {
        return -1;
    }
    const std::size_t length = std::strlen(all[missionIndex].id);
    if (static_cast<std::size_t>(capacity) <= length) {
        return -1;
    }
    std::memcpy(buffer, all[missionIndex].id, length + 1);
    return static_cast<int>(length);
}

std::uint32_t sdie_story_objective_key(int missionIndex, int objectiveIndex) {
    std::size_t count = 0;
    const sdie::story::Mission* all = sdie::story::missions(count);
    if (missionIndex < 0 || static_cast<std::size_t>(missionIndex) >= count) {
        return 0;
    }
    const sdie::story::Mission& mission = all[missionIndex];
    if (objectiveIndex < 0 ||
        static_cast<std::size_t>(objectiveIndex) >= mission.objectiveCount) {
        return 0;
    }
    return mission.objectives[objectiveIndex].locKey;
}

float sdie_story_mission_nis_seconds(int missionIndex) {
    std::size_t count = 0;
    const sdie::story::Mission* all = sdie::story::missions(count);
    if (missionIndex < 0 || static_cast<std::size_t>(missionIndex) >= count) {
        return -1.0F;
    }
    return sdie::story::totalNisSeconds(all[missionIndex]);
}


int sdie_story_script_step_count(int missionIndex) {
    std::size_t count = 0;
    const sdie::story::Mission* all = sdie::story::missions(count);
    if (missionIndex < 0 || static_cast<std::size_t>(missionIndex) >= count) {
        return -1;
    }
    std::size_t stepCount = 0;
    sdie::story::scriptSteps(all[missionIndex].id, stepCount);
    return static_cast<int>(stepCount);
}

int sdie_story_script_step(int missionIndex, int stepIndex, float* out) {
    std::size_t count = 0;
    const sdie::story::Mission* all = sdie::story::missions(count);
    if (out == nullptr || missionIndex < 0 ||
        static_cast<std::size_t>(missionIndex) >= count) {
        return 0;
    }
    std::size_t stepCount = 0;
    const sdie::story::ScriptStep* steps =
        sdie::story::scriptSteps(all[missionIndex].id, stepCount);
    if (steps == nullptr || stepIndex < 0 ||
        static_cast<std::size_t>(stepIndex) >= stepCount) {
        return 0;
    }
    const sdie::story::ScriptStep& step = steps[stepIndex];
    out[0] = step.marker[0];
    out[1] = step.marker[1];
    out[2] = step.marker[2];
    out[3] = step.markerRadius;
    out[4] = static_cast<float>(static_cast<int>(step.kind));
    out[5] = static_cast<float>(step.targetCount);
    out[6] = static_cast<float>(step.sceneIndex);
    return 1;
}

int sdie_story_reward(int missionIndex, int* out) {
    std::size_t count = 0;
    const sdie::story::Mission* all = sdie::story::missions(count);
    if (out == nullptr || missionIndex < 0 ||
        static_cast<std::size_t>(missionIndex) >= count) {
        return 0;
    }
    const sdie::story::Reward reward =
        sdie::story::rewardFor(all[missionIndex].id);
    out[0] = reward.cashHkd;
    out[1] = reward.triadXp;
    out[2] = reward.copXp;
    out[3] = reward.faceXp;
    return 1;
}

int sdie_story_chain_rank(int missionIndex) {
    std::size_t count = 0;
    const sdie::story::Mission* all = sdie::story::missions(count);
    if (missionIndex < 0 ||
        static_cast<std::size_t>(missionIndex) >= count) {
        return -1;
    }
    return all[missionIndex].chainRank;
}

const char* sdie_story_gameslice_id(int missionIndex) {
    std::size_t count = 0;
    const sdie::story::Mission* all = sdie::story::missions(count);
    if (missionIndex < 0 ||
        static_cast<std::size_t>(missionIndex) >= count) {
        return nullptr;
    }
    return all[missionIndex].gamesliceId;
}

std::uint32_t sdie_story_title_key(int missionIndex) {
    std::size_t count = 0;
    const sdie::story::Mission* all = sdie::story::missions(count);
    if (missionIndex < 0 ||
        static_cast<std::size_t>(missionIndex) >= count) {
        return 0;
    }
    return all[missionIndex].titleKey;
}

std::uint32_t sdie_story_prerequisite_mask(int missionIndex) {
    std::size_t count = 0;
    const sdie::story::Mission* all = sdie::story::missions(count);
    if (missionIndex < 0 ||
        static_cast<std::size_t>(missionIndex) >= count) {
        return 0;
    }
    return all[missionIndex].prerequisiteMask;
}

std::uint32_t sdie_story_step_objective_key(int missionIndex,
                                            int stepIndex) {
    std::size_t count = 0;
    const sdie::story::Mission* all = sdie::story::missions(count);
    if (missionIndex < 0 ||
        static_cast<std::size_t>(missionIndex) >= count) {
        return 0;
    }
    const sdie::story::Mission& mission = all[missionIndex];
    std::size_t stepCount = 0;
    const sdie::story::ScriptStep* steps =
        sdie::story::scriptSteps(mission.id, stepCount);
    if (steps == nullptr || stepIndex < 0 ||
        static_cast<std::size_t>(stepIndex) >= stepCount) {
        return 0;
    }
    const int objectiveIndex = steps[stepIndex].objectiveIndex;
    if (objectiveIndex < 0 ||
        static_cast<std::size_t>(objectiveIndex) >=
            mission.objectiveCount) {
        return 0;
    }
    return mission.objectives[objectiveIndex].locKey;
}

const char* sdie_story_step_objective_table(int missionIndex,
                                            int stepIndex) {
    std::size_t count = 0;
    const sdie::story::Mission* all = sdie::story::missions(count);
    if (missionIndex < 0 ||
        static_cast<std::size_t>(missionIndex) >= count) {
        return nullptr;
    }
    const sdie::story::Mission& mission = all[missionIndex];
    std::size_t stepCount = 0;
    const sdie::story::ScriptStep* steps =
        sdie::story::scriptSteps(mission.id, stepCount);
    if (steps == nullptr || stepIndex < 0 ||
        static_cast<std::size_t>(stepIndex) >= stepCount) {
        return nullptr;
    }
    const int objectiveIndex = steps[stepIndex].objectiveIndex;
    if (objectiveIndex < 0 ||
        static_cast<std::size_t>(objectiveIndex) >=
            mission.objectiveCount) {
        return nullptr;
    }
    return mission.objectives[objectiveIndex].locTable;
}

int sdie_story_save_new(std::uint8_t* out, int capacity) {
    if (out == nullptr || capacity < 0) return 0;
    const sdie::story::SaveState save;
    return sdie::story::serializeSave(
               save, out, static_cast<std::size_t>(capacity))
               ? 1
               : 0;
}

int sdie_story_save_validate(const std::uint8_t* data, int size) {
    if (data == nullptr || size < 0) return 0;
    sdie::story::SaveState save;
    return sdie::story::deserializeSave(
               data, static_cast<std::size_t>(size), save)
               ? 1
               : 0;
}

int sdie_story_save_field(const std::uint8_t* data, int size,
                          int field) {
    if (data == nullptr || size < 0) return INT32_MIN;
    sdie::story::SaveState save;
    if (!sdie::story::deserializeSave(
            data, static_cast<std::size_t>(size), save)) {
        return INT32_MIN;
    }
    switch (field) {
    case 0: return static_cast<int>(save.completedMask);
    case 1: return save.activeMission;
    case 2: return save.activeStep;
    case 3: return save.activeCounter;
    case 4: return save.cashHkd;
    case 5: return save.triadXp;
    case 6: return save.copXp;
    case 7: return save.faceXp;
    case 8: return static_cast<int>(save.introCompletedMask);
    default: return INT32_MIN;
    }
}

int sdie_story_save_with_intro_mask(const std::uint8_t* data,
                                    int size,
                                    std::uint32_t introMask,
                                    std::uint8_t* out, int capacity) {
    if (data == nullptr || out == nullptr || size < 0 ||
        capacity < 0) {
        return 0;
    }
    sdie::story::SaveState save;
    if (!sdie::story::deserializeSave(
            data, static_cast<std::size_t>(size), save)) {
        return 0;
    }
    save.introCompletedMask =
        introMask & sdie::story::kIntroAllDone;
    return sdie::story::serializeSave(
               save, out, static_cast<std::size_t>(capacity))
               ? 1
               : 0;
}

int sdie_story_is_available(std::uint32_t completedMask,
                            std::uint32_t introCompletedMask,
                            int missionIndex) {
    sdie::story::SaveState save;
    save.completedMask = completedMask;
    save.introCompletedMask = introCompletedMask;
    return sdie::story::isAvailable(save, missionIndex) ? 1 : 0;
}

} // extern "C"
