#include "sdie/StoryMissions.hpp"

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

} // extern "C"
