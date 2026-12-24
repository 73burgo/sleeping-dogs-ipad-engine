#include "sdie/StoryMissions.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

// Data verified 24.12.2026 offline on the user's real
// AnimationNIS.big/.bix and UI.big/.bix (see StoryMissions.hpp).
// Only metadata (names, indices, durations, loc keys) -- no assets,
// no proprietary strings.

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
    {"NIS_AMANDA_STORY_INTRO", "intro", 332, 360, -1, 51.667F, 1551, 4,
     "NIS_AMANDA_STORY_INTRO_WEI", "NIS_AMANDA_STORY_INTRO_CAMERA",
     true, {898.3F, -132.0F, 27.4F}, 15},
    {"NIS_AMANDA_STORY_MID", "mid", 84, 211, -1, 73.333F, 2201, 11,
     "NIS_AMANDA_STORY_MID_WEI", "NIS_AMANDA_STORY_MID_CAMERA",
     true, {902.4F, -465.3F, 12.3F}, 33},
    // Older 61/63-track rig, no light rig, no scene marker.
    {"NIS_AMANDA_STORY_WALKING", "walking", 380, -1, -1, 10.667F, 321, 3,
     "NIS_AMANDA_STORY_WALKING_WEI", "NIS_AMANDA_STORY_WALKING_CAM",
     false, {0.0F, 0.0F, 0.0F}, 0},
    {"NIS_AMANDA_STORY_OUTRO", "outro", 204, 61, -1, 84.733F, 2543, 6,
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
    {"NIS_POPSTAR_CASE_WEI", "mid", 63, -1, -1, 14.5F, 436, 2,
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
    {"NIS_CHASE_INTRO", "intro", 188, 191, -1, 50.667F, 1521, 8,
     "NIS_CHASE_INTRO_WEI", "NIS_CHASE_INTRO_CAMERA",
     true, {908.3F, -223.2F, 21.4F}, 14},
    // Face clip NIS_CHASE_INTRO2_MING_FACE (entry 293) is shorter
    // (8.958 s / 269 frames) than the scene itself.
    {"NIS_CHASE_INTRO2", "intro2", 131, 27, 293, 10.467F, 315, 12,
     "NIS_CHASE_INTRO2_WEI", "NIS_CHASE_INTRO2_CAMERA",
     true, {1006.9F, -299.5F, 17.1F}, 80},
    {"NIS_CHASE_MID", "mid", 121, 95, 153, 4.5F, 136, 5,
     nullptr, "NIS_CHASE_MID_Camera",
     true, {1008.0F, -250.1F, 29.8F}, 1},
    {"NIS_CHASE_OUTRO", "outro", 372, 246, -1, 26.933F, 809, 9,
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
     56.067F, 1683, 5,
     "NIS_MRS_CHUS_REVENGE_INTRO_WEI", "NIS_MRS_CHUS_REVENGE_INTRO_CAMERA",
     true, {906.4F, -224.2F, 21.6F}, 13},
    // Marker bbox of ARGUE spans the whole map (center unreliable);
    // stored as found, do not use it as a spawn position.
    {"NIS_MRS_CHUS_REVENGE_ARGUE", "argue", 54, 18, 345,
     12.167F, 366, 4,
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
    {"NIS_BAMBAM_INTRO", "intro", 162, 34, -1, 30.167F, 906, 5,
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
    {"NIS_NEW_BOSS_INTRO", "intro", 268, 327, -1, 96.033F, 2882, 8,
     "NIS_NEW_BOSS_INTRO_WEI", "NIS_NEW_BOSS_INTRO_CAMERA",
     true, {915.2F, 77.1F, 29.4F}, 31},
    {"NIS_NEW_BOSS_MID", "mid", 421, 366, -1, 19.7F, 592, 12,
     "NIS_NEW_BOSS_MID_WEI", "NIS_NEW_BOSS_MID_CAMERA",
     true, {843.4F, 27.9F, 23.5F}, 62},
    // Wei clip exists but carries no animation header (static).
    {"NIS_NEW_BOSS_JACKIE_CAR", "jackie-car", 347, 304, -1,
     3.333F, 101, 4,
     "NIS_NEW_BOSS_JACKIE_CAR_WEI", "NIS_NEW_BOSS_JACKIE_CAR_CAMERA",
     true, {1264.6F, 42.8F, 50.5F}, 13},
    {"NIS_NEW_BOSS_CHASE", "chase", 140, 285, -1, 23.933F, 719, 10,
     "NIS_NEW_BOSS_CHASE_WEI", "NIS_NEW_BOSS_CHASE_CAMERA",
     true, {551.4F, 451.0F, 20.4F}, 83},
    {"NIS_NEW_BOSS_TACKLE", "tackle", 0, -1, -1, 4.8F, 145, 3,
     "NIS_NEW_BOSS_TACKLE_WEI", "NIS_NEW_BOSS_TACKLE_CAMERA",
     true, {923.9F, 670.3F, 18.9F}, 35},
    {"NIS_NEW_BOSS_OUTRO", "outro", 39, 88, -1, 13.3F, 400, 3,
     "NIS_NEW_BOSS_OUTRO_WEI", "NIS_NEW_BOSS_OUTRO_CAMERA",
     true, {926.3F, 658.1F, 20.1F}, 7},
    // Clips of this scene ship without the NIS_ prefix (only the
    // light clip has it); scene name keeps the NIS_ form.
    {"NIS_NEW_BOSS_BROKEN_NOSE", "broken-nose", 282, 427, -1,
     111.633F, 3350, 5,
     "NEW_BOSS_BROKEN_NOSE_WEI", "NEW_BOSS_BROKEN_NOSE_CAMERA",
     true, {925.0F, 842.0F, 7.0F}, 17},
};
const Objective kNewBossObjectives[] = {
    {0xD792B9F7U, "german_GameplayAct1"}, // meet Winston at the club
    {0x1487D239U, "german_GameplayAct1"}, // beat the thugs
    {0x2F817B19U, "german_Global"},       // beat Ponytail
    {0xCB7F2D54U, "german_GameplayAct1"}, // escape the cops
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
    {0x35306821U, "german_Gameplay"},     // pick up Roland
    {0x3CB2534FU, "german_Gameplay"},     // drive Hua Hua to Roland's aide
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
    {0x35648D5BU, "german_Gameplay"}, // lead 1: make a mark street racing
    {0x38734EF8U, "german_Gameplay"}, // lead 2: drive to the construction site
    {0x3CC438E2U, "german_Gameplay"}, // lead 3: improve driving reputation
    {0x22F5034AU, "german_Gameplay"}, // lead 4: meet Ace
    {0x2912D7E2U, "german_Gameplay"}, // follow Hotshot to the pickup
    {0x3172E004U, "german_Gameplay"}, // bug Hotshot's car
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
     kVendorDialogue, countOf(kVendorDialogue)},
    {"amanda", "AM", MissionKind::Triad,
     0xEFEC7A57U, "german_GameplayAct1",
     0x86EEC23FU, "german_Global",
     kAmandaScenes, countOf(kAmandaScenes),
     kAmandaObjectives, countOf(kAmandaObjectives),
     kAmandaDialogue, countOf(kAmandaDialogue)},
    {"popstar-lead", "PS", MissionKind::PoliceCase,
     0x18C013AFU, "german_Gameplay",
     0U, nullptr,
     kPopstarScenes, countOf(kPopstarScenes),
     kPopstarObjectives, countOf(kPopstarObjectives),
     kPopstarDialogue, countOf(kPopstarDialogue)},
    {"night-market-chase", "NMC", MissionKind::Triad,
     0x0B8B2F6CU, "german_GameplayAct1",
     0x4C54CED3U, "german_Global",
     kChaseScenes, countOf(kChaseScenes),
     kChaseObjectives, countOf(kChaseObjectives),
     kChaseDialogue, countOf(kChaseDialogue)},
    {"mrs-chus-revenge", "MCR", MissionKind::Triad,
     0x2020CC53U, "german_Global",
     0x48B547A9U, "german_Global",
     kMrsChuScenes, countOf(kMrsChuScenes),
     kMrsChuObjectives, countOf(kMrsChuObjectives),
     kMrsChuDialogue, countOf(kMrsChuDialogue)},
    {"club-bam-bam", "BBC", MissionKind::Triad,
     0xF95D74A7U, "german_GameplayAct1",
     0xF31D4DD6U, "german_Global",
     kBamBamScenes, countOf(kBamBamScenes),
     kBamBamObjectives, countOf(kBamBamObjectives),
     kBamBamDialogue, countOf(kBamBamDialogue)},
    {"meet-the-new-boss", "TNB", MissionKind::Triad,
     0xFEC69D12U, "german_Global",
     0x7EA8406CU, "german_Global",
     kNewBossScenes, countOf(kNewBossScenes),
     kNewBossObjectives, countOf(kNewBossObjectives),
     kNewBossDialogue, countOf(kNewBossDialogue)},
    {"uncle-po", "UP", MissionKind::Triad,
     0xA31919DDU, "german_Global",
     0x235030DCU, "german_Global",
     kUnclePoScenes, countOf(kUnclePoScenes),
     kUnclePoObjectives, countOf(kUnclePoObjectives),
     kUnclePoDialogue, countOf(kUnclePoDialogue)},
    {"hotshot-lead", "R", MissionKind::PoliceCase,
     0x54176EEFU, "german_Gameplay",
     0U, nullptr,
     kHotshotScenes, countOf(kHotshotScenes),
     kHotshotObjectives, countOf(kHotshotObjectives),
     kHotshotDialogue, countOf(kHotshotDialogue)},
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
    if (id == nullptr) {
        return nullptr;
    }
    for (std::size_t i = 0; i + 1 < countOf(kMissions); ++i) {
        if (std::strcmp(kMissions[i].id, id) == 0) {
            return &kMissions[i + 1];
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
            mission.objectiveCount == 0 || mission.titleKey == 0) {
            return false;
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
    }
    return true;
}


// ------------------------------------------------------------------
// Mission scripting runtime (2.4.0, see header). Markers reuse the
// verified NIS scene-marker centres; radii/target counts/rewards
// are engine design values until the mission scripts are decoded.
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
    return true;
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
    if (save.version != 1) {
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
        save.activeStep < 0 || save.activeStep > 64 ||
        save.activeCounter < 0 || save.cashHkd < 0 ||
        save.triadXp < 0 || save.copXp < 0 || save.faceXp < 0 ||
        !std::isfinite(save.playerPos[0]) ||
        !std::isfinite(save.playerPos[1]) ||
        !std::isfinite(save.playerPos[2]) ||
        !std::isfinite(save.playSeconds) || save.playSeconds < 0.0F) {
        return false;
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
    // Earlier triad missions gate progress; earlier police cases
    // are parallel leads and never block the story.
    for (int i = 0; i < missionIndex; ++i) {
        if (all[i].kind == MissionKind::Triad &&
            (save.completedMask & (1U << static_cast<unsigned>(i))) ==
                0) {
            return false;
        }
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
    const ScriptStep& step = steps[progress.stepIndex];
    if (event.kind != step.kind) {
        return AdvanceResult::Ignored;
    }
    if (step.kind == ObjectiveKind::Defeat) {
        progress.counter += std::max(0, event.amount);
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
        const float dx = event.playerPos[0] - step.marker[0];
        const float dy = event.playerPos[1] - step.marker[1];
        if (std::sqrt(dx * dx + dy * dy) > step.markerRadius) {
            return AdvanceResult::Ignored;
        }
    }
    // Chase / Escape / Race: matching event means gameplay success.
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
    save.cashHkd += reward.cashHkd;
    save.triadXp += reward.triadXp;
    save.copXp += reward.copXp;
    save.faceXp += reward.faceXp;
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

} // extern "C"
