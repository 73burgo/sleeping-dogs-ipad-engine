// CampaignRuntime implementation. Data comes exclusively from
// CampaignIntro (WTHK/GU objectives, slices, NIS markers) and
// SkookumGameslice mission bindings (VE/NMC objectives); this
// file adds only the activation state machine and spawn plan.

#include "sdie/CampaignRuntime.hpp"

#include "sdie/CampaignIntro.hpp"
#include "sdie/SkookumGameslice.hpp"

#include <cstring>
#include <vector>

namespace sdie::campaign {
namespace {

const char* const kScriptGatedReason =
    "activation/completion in undecoded Skookum bytecode (OPEN)";
const char* const kAwaitingScriptReason =
    "mission objectives exhausted but slices remain; slice/NIS "
    "timing is Skookum bytecode (OPEN)";

struct IndicatorInfo {
    const char* objective;
    const char* indicator;
    const char* blip;
    const char* corona;
};

// VE/NMC indicator/blip/corona from the objectives XML
// (Global.big entry 406, re-read 24.12.2026). Objectives not
// listed here have no <indicator> in the XML and stay
// ScriptGated: VE use-combat-prop / defeat-thugs x3, NMC start
// / defeat-courtyard / dumpster-thug.
const IndicatorInfo kVeNmcIndicators[] = {
    {"M_VE_START", "ProgressionTriggers_Missions-M_VE",
     "mission_start", "walk_mission"},
    {"M_VE_GO_TO_FIRST_VENDOR", "VEMission-KwanVendor:spawn",
     "social", ""},
    {"M_VE_EXTORT_FIRST_VENDOR", "VEMission-KwanVendor:spawn",
     "social", ""},
    {"M_VE_GO_TO_WATCH_VENDOR", "VEMission-WatchVendor:spawn",
     "social", ""},
    {"M_VE_EXTORT_WATCH_VENDOR", "VEMission-WatchVendor:spawn",
     "social", ""},
    {"M_VE_WATCH_VENDOR_GRAB_THUG",
     "VEMission-WatchVendor_Thug:spawn", "enemy", ""},
    {"M_VE_WATCH_VENDOR_DEFEAT_THUG",
     "VEMission-WatchVendor_Thug:spawn", "enemy", ""},
    {"M_VE_GO_TO_RATFINK_VENDOR",
     "VEMission-RatfinkVendor:spawn", "social", ""},
    {"M_VE_EXTORT_RATFINK_VENDOR",
     "VEMission-RatfinkVendor:spawn", "social", ""},
    {"M_VE_GO_TO_BULLIED_VENDOR",
     "VEMission-BulliedVendor:spawn", "social", ""},
    {"M_VE_HELP_BULLIED_VENDOR",
     "VEMission-BulliedVendor:spawn", "social", ""},
    {"M_VE_EXTORT_BULLIED_VENDOR",
     "VEMission-BulliedVendor:spawn", "social", ""},
    {"M_VE_GO_TO_CLOTHING_VENDOR",
     "VEMission-ClothingVendor:spawn",
     "store_clothing_objective", ""},
    {"M_VE_BUY_CLOTHING", "VEMission-ClothingVendor:spawn",
     "store_clothing_objective", ""},
    {"M_VE_RETURN_WITH_MONEY",
     "VEMission-ClothingVendor_WalkAwayDest", "mission_objective",
     ""},
    {"M_VE_TALK_TO_FAVOR_VENDOR", "VEMission-FavorVendor:spawn",
     "face_objective", ""},
    {"M_VE_RUSH_PACKAGE", "VEMission-FavorVendor_DeliveryDest",
     "event_objective", "walk_event"},
    {"M_VE_DELIVER_PACKAGE",
     "VEMission-FavorFight_Waitress:spawn", "event_objective", ""},
    {"M_VE_GO_TO_KITCHEN", "VEMission-FavorFight_KitchenDest",
     "mission_start", "walk_mission"},
    {"M_NMC_TALK_TO_PEDDLER", "NMCMission-FindMing_Peddler:spawn",
     "social", ""},
    {"M_NMC_FIND_MING", "NMCMission-Ming:spawn",
     "enemy_noncombat", ""},
    {"M_NMC_CONFRONT_MING", "NMCMission-Ming:spawn",
     "enemy_noncombat", ""},
    {"M_NMC_CHASE_MING", "NMCMission-Ming:spawn",
     "enemy_noncombat", ""},
    {"M_NMC_DEFEAT_ROOFTOP", "NMCMission-Ming:spawn", "enemy", ""},
    {"M_NMC_DEFEAT_MING", "NMCMission-Ming:spawn", "enemy", ""},
    {"M_NMC_PICK_UP_MING", "NMCMission-Ming:spawn",
     "enemy_noncombat", ""},
};

const IndicatorInfo* indicatorFor(const char* objective) {
    for (const IndicatorInfo& info : kVeNmcIndicators) {
        if (std::strcmp(info.objective, objective) == 0) {
            return &info;
        }
    }
    return nullptr;
}

std::vector<RuntimeObjective> buildChain() {
    std::vector<RuntimeObjective> chain;
    std::size_t count = 0;
    const intro::Objective* objectives =
        intro::introObjectives(count);
    for (std::size_t i = 0; i < count; ++i) {
        const bool hasIndicator =
            objectives[i].indicator != nullptr &&
            objectives[i].indicator[0] != '\0';
        RuntimeObjective objective{
            objectives[i].mission, objectives[i].name,
            objectives[i].caption, objectives[i].indicator,
            objectives[i].blip,
            hasIndicator ? Trigger::ReachIndicator
                         : Trigger::ScriptGated,
            hasIndicator ? "" : kScriptGatedReason,
            objectives[i].corona, ""};
        // M_GU_015 lists two enemy spawn indicators in the XML;
        // introObjectives() keeps only the first.
        if (std::strcmp(objectives[i].name, "M_GU_015") == 0) {
            objective.indicator2 =
                "GUMission-Spawner_ConroyThug_02:spawn";
        }
        chain.push_back(objective);
    }
    for (const char* missionId :
         {"vendor-extortion", "night-market-chase"}) {
        const skookum::MissionBinding* binding =
            skookum::findMissionBinding(missionId);
        if (binding == nullptr) continue;
        for (std::size_t i = 0; i < binding->objectiveCount; ++i) {
            const IndicatorInfo* info =
                indicatorFor(binding->objectives[i].name);
            RuntimeObjective objective{
                binding->gamesliceId, binding->objectives[i].name,
                binding->objectives[i].caption,
                info != nullptr ? info->indicator : "",
                info != nullptr ? info->blip : "",
                info != nullptr ? Trigger::ReachIndicator
                                : Trigger::ScriptGated,
                info != nullptr ? "" : kScriptGatedReason,
                info != nullptr ? info->corona : "", ""};
            chain.push_back(objective);
        }
    }
    return chain;
}

const std::vector<RuntimeObjective>& chain() {
    static const std::vector<RuntimeObjective> kChain =
        buildChain();
    return kChain;
}

const intro::Slice* sliceAt(std::size_t index) {
    std::size_t count = 0;
    const intro::Slice* slices = intro::introSlices(count);
    return index < count ? &slices[index] : nullptr;
}

bool missionObjectivesDone(const IntroRuntime& runtime) {
    const char* mission = currentMission(runtime);
    if (mission == nullptr) return true;
    const std::vector<RuntimeObjective>& objectives = chain();
    for (std::size_t i = runtime.objectiveIndex;
         i < objectives.size(); ++i) {
        if (std::strcmp(objectives[i].mission, mission) == 0) {
            return false;
        }
    }
    return true;
}

} // namespace

const RuntimeObjective* introObjectiveChain(std::size_t& count) {
    count = chain().size();
    return chain().data();
}

std::size_t objectiveCountForMission(const char* mission) {
    if (mission == nullptr) return 0;
    std::size_t count = 0;
    for (const RuntimeObjective& objective : chain()) {
        if (std::strcmp(objective.mission, mission) == 0) ++count;
    }
    return count;
}

const char* currentMission(const IntroRuntime& runtime) {
    if (runtime.finished) return nullptr;
    const intro::Slice* slice = sliceAt(runtime.sliceIndex);
    return slice != nullptr ? slice->mission : nullptr;
}

const char* currentSliceName(const IntroRuntime& runtime) {
    if (runtime.finished) return nullptr;
    const intro::Slice* slice = sliceAt(runtime.sliceIndex);
    return slice != nullptr ? slice->slice : nullptr;
}

const RuntimeObjective* activeObjective(
    const IntroRuntime& runtime) {
    if (runtime.finished) return nullptr;
    const char* mission = currentMission(runtime);
    if (mission == nullptr) return nullptr;
    const std::vector<RuntimeObjective>& objectives = chain();
    if (runtime.objectiveIndex >= objectives.size()) {
        return nullptr;
    }
    const RuntimeObjective& objective =
        objectives[runtime.objectiveIndex];
    // Objectives activate only inside their own mission; while
    // an earlier mission's slices run (e.g. M_STARTER has no
    // objectives) there is no active objective.
    if (std::strcmp(objective.mission, mission) != 0) {
        return nullptr;
    }
    return &objective;
}

const char* blockedReason(const IntroRuntime& runtime) {
    if (runtime.finished) return "";
    const RuntimeObjective* objective = activeObjective(runtime);
    if (objective != nullptr) return objective->blockedReason;
    // No active objective but slices remain: either M_STARTER
    // (script-driven intro) or objectives exhausted early.
    return kAwaitingScriptReason;
}

bool reachIndicator(IntroRuntime& runtime, const char* indicator) {
    const RuntimeObjective* objective = activeObjective(runtime);
    if (objective == nullptr || indicator == nullptr ||
        objective->trigger != Trigger::ReachIndicator ||
        (std::strcmp(objective->indicator, indicator) != 0 &&
         std::strcmp(objective->indicator2, indicator) != 0)) {
        return false;
    }
    ++runtime.objectiveIndex;
    return true;
}

bool scriptObjectiveDone(IntroRuntime& runtime,
                         const char* objectiveName) {
    const RuntimeObjective* objective = activeObjective(runtime);
    if (objective == nullptr || objectiveName == nullptr ||
        std::strcmp(objective->name, objectiveName) != 0) {
        return false;
    }
    ++runtime.objectiveIndex;
    return true;
}

bool advanceSlice(IntroRuntime& runtime, bool scriptSliceDone) {
    if (runtime.finished) return false;
    std::size_t count = 0;
    intro::introSlices(count);
    if (runtime.sliceIndex >= count) {
        runtime.finished = true;
        return false;
    }
    if (!scriptSliceDone && !missionObjectivesDone(runtime)) {
        return false;
    }
    ++runtime.sliceIndex;
    if (runtime.sliceIndex >= count) runtime.finished = true;
    return true;
}

SpawnPlan introSpawnPlan() {
    SpawnPlan plan{};
    plan.mission = "M_STARTER";
    plan.slice = "STARTER_1";
    plan.restoreMarker = "WTHKMission-Restore_1_Intro";
    plan.nisScene = "GAME_INTRO_OPENING";
    plan.anchor[0] = 0.0F;
    plan.anchor[1] = 0.0F;
    plan.anchor[2] = 0.0F;
    std::size_t count = 0;
    const intro::NisScene* scenes = intro::introNisScenes(count);
    for (std::size_t i = 0; i < count; ++i) {
        if (std::strcmp(scenes[i].scene, plan.nisScene) == 0) {
            plan.anchor[0] = scenes[i].markerCenter[0];
            plan.anchor[1] = scenes[i].markerCenter[1];
            plan.anchor[2] = scenes[i].markerCenter[2];
            break;
        }
    }
    const intro::MissionStep* missions =
        intro::introMissions(count);
    plan.forceTime = -1.0F;
    plan.forceWeather = "";
    for (std::size_t i = 0; i < count; ++i) {
        if (std::strcmp(missions[i].mission, "M_WTHK") == 0) {
            plan.forceTime = missions[i].forceTime;
            plan.forceWeather = missions[i].forceWeather;
            break;
        }
    }
    plan.headingKnown = false;
    plan.nisPlayable = false;
    plan.blockedReason =
        "spawn pose/heading and NIS playback not decoded "
        "(OPEN); anchor is the NIS marker centre, not a "
        "verified player spawn";
    return plan;
}

// Identified by in-record string in Game.big entry 4180
// (parse via GameplayObjects; values re-read 24.12.2026).
// Trigger records carry corona + trigger-name strings
// ("walk_mission"/"GU_1", "M_VE_START", "WTHK"); character
// spawns carry the character name. MrsBao -> tea vendor is
// inferred (only named female vendor spawn in GUMission, at
// the apothecary/tea objective area) and flagged as such.
const IntroAnchor kIntroAnchors[] = {
    {"WTHK", "ProgressionTriggers_Missions", 29, 0x03E5E907U,
     {1246.130F, -249.428F, 9.072F},
     {-0.0011F, -0.0010F, -0.6627F, 0.7488F}, "WTHK",
     "progression trigger (mission start)", false},
    {"GU_1", "ProgressionTriggers_Missions", 0, 0x80E56604U,
     {1212.006F, -243.626F, 9.076F},
     {-0.0020F, -0.0005F, 0.9736F, 0.2284F}, "GU_1",
     "progression trigger (mission start)", false},
    {"M_VE_START", "ProgressionTriggers_Missions", 7, 0xAAA92D7DU,
     {926.774F, -225.343F, 16.236F},
     {0.0F, 0.0F, 0.0200F, 0.9998F}, "M_VE_START",
     "progression trigger (mission start)", false},
    {"Jackie", "GUMission", 3, 0x0B85142EU,
     {1059.115F, -41.165F, 14.856F},
     {0.0F, 0.0F, 0.3184F, 0.9480F}, "Jackie",
     "character spawn (Spawner_Jackie_01)", false},
    {"Conroy", "GUMission", 19, 0x68A46B6CU,
     {894.776F, -212.962F, 16.100F},
     {0.0F, 0.0F, -0.8549F, 0.5188F}, "Conroy",
     "character spawn (Spawner_Conroy)", false},
    {"MrsBao", "GUMission", 25, 0x0F2FA703U,
     {1075.748F, -131.697F, 18.285F},
     {0.0F, 0.0F, 0.9587F, -0.2843F}, "MrsBao",
     "character spawn (tea vendor, inferred)", true},
    {"Peddler", "NMCMission", 8, 0x0088BE9EU,
     {976.813F, -291.804F, 18.100F},
     {0.0F, 0.0F, 1.0F, -0.0032F}, "Peddler",
     "character spawn (FindMing_Peddler)", false},
};

const IntroAnchor* introAnchors(std::size_t& count) {
    count = sizeof(kIntroAnchors) / sizeof(kIntroAnchors[0]);
    return kIntroAnchors;
}

const IntroAnchor* findIntroAnchor(const char* id) {
    if (id == nullptr) return nullptr;
    std::size_t count = 0;
    const IntroAnchor* anchors = introAnchors(count);
    for (std::size_t i = 0; i < count; ++i) {
        if (std::strcmp(anchors[i].id, id) == 0) return &anchors[i];
    }
    return nullptr;
}

const IntroAnchor* markerAnchorForObjective(
    const char* objectiveName) {
    if (objectiveName == nullptr) return nullptr;
    struct Mapping {
        const char* objective;
        const char* anchor;
    };
    // Only objectives whose indicator object is string-
    // identified. Everything else (VE vendors, Ming, Naz,
    // thug spawns) returns nullptr: no invented marker.
    static const Mapping kMappings[] = {
        {"WTHK", "WTHK"},
        {"M_GU_001", "GU_1"},
        {"M_GU_002", "Jackie"},
        {"M_GU_006", "Jackie"},
        {"M_GU_016", "Conroy"},
        {"M_GU_OBJ_VISIT_APOTHECARY", "MrsBao"},
        {"M_GU_OBJ_PURCHASE_TEA", "MrsBao"},
        {"M_VE_START", "M_VE_START"},
        {"M_NMC_TALK_TO_PEDDLER", "Peddler"},
    };
    for (const Mapping& mapping : kMappings) {
        if (std::strcmp(mapping.objective, objectiveName) == 0) {
            return findIntroAnchor(mapping.anchor);
        }
    }
    return nullptr;
}

// Camera clip inventory from the AnimationNIS scene entries
// (re-read 24.12.2026). CHASE_MID's clip is spelled "Camera"
// in the file; GAME_INTRO3 also has CAMERAINTON/CAMERAINTOFF.
const NisCameraClip kNisCameraClips[] = {
    {"GAME_INTRO_OPENING", "NIS_GAME_INTRO_OPENING_CAMERA", 22, 1},
    {"GAME_INTRO_NAZ_ARRESTED",
     "NIS_GAME_INTRO_NAZ_ARRESTED_CAMERA", 8, 1},
    {"GAME_INTRO_ARREST", "NIS_GAME_INTRO_ARREST_CAMERA", 6, 1},
    {"GAME_INTRO2", "NIS_GAME_INTRO2_CAMERA", 12, 1},
    {"GAME_INTRO3", "NIS_GAME_INTRO3_CAMERA", 10, 3},
    {"UNDERCOVER_INTRO", "NIS_UNDERCOVER_INTRO_CAMERA", 5, 1},
    {"UNDERCOVER_DOOR", "NIS_UNDERCOVER_DOOR_CAMERA", 4, 1},
    {"UNDERCOVER_TROUBLE", "NIS_UNDERCOVER_TROUBLE_CAMERA", 9, 1},
    {"UNDERCOVER_DOOR_KICK", "NIS_UNDERCOVER_DOOR_KICK_CAMERA", 8,
     1},
    {"UNDERCOVER_POST_TROUBLE",
     "NIS_UNDERCOVER_POST_TROUBLE_CAMERA", 5, 1},
    {"RESTAURANT_ESTABLISH", "NIS_RESTAURANT_ESTABLISH_CAMERA", 8,
     1},
    {"UNDERCOVER_MID", "NIS_UNDERCOVER_MID_CAMERA", 8, 1},
    {"UNDERCOVER_FIGHT", "NIS_UNDERCOVER_FIGHT_CAMERA", 6, 1},
    {"VENDOR_EXTORTION_INTRO",
     "NIS_VENDOR_EXTORTION_INTRO_CAMERA", 12, 1},
    {"VENDOR_EXTORTION_BULLY",
     "NIS_VENDOR_EXTORTION_BULLY_CAMERA", 7, 1},
    {"VENDOR_EXTORTION_OUTRO",
     "NIS_VENDOR_EXTORTION_OUTRO_CAMERA", 5, 1},
    {"CHASE_INTRO", "NIS_CHASE_INTRO_CAMERA", 10, 1},
    {"CHASE_INTRO2", "NIS_CHASE_INTRO2_CAMERA", 12, 1},
    {"CHASE_MID", "NIS_CHASE_MID_Camera", 7, 1},
    {"CHASE_OUTRO", "NIS_CHASE_OUTRO_CAMERA", 10, 1},
};

const NisCameraClip* introNisCameraClips(std::size_t& count) {
    count = sizeof(kNisCameraClips) / sizeof(kNisCameraClips[0]);
    return kNisCameraClips;
}

bool validateCampaignRuntime() {
    std::size_t count = 0;
    const RuntimeObjective* objectives =
        introObjectiveChain(count);
    if (count != 65) return false;
    if (objectiveCountForMission("M_WTHK") != 3 ||
        objectiveCountForMission("M_GU") != 29 ||
        objectiveCountForMission("M_VE") != 23 ||
        objectiveCountForMission("M_NMC") != 10) {
        return false;
    }
    // Mission order in the chain must be WTHK -> GU -> VE -> NMC.
    const char* order[] = {"M_WTHK", "M_GU", "M_VE", "M_NMC"};
    std::size_t stage = 0;
    for (std::size_t i = 0; i < count; ++i) {
        while (stage < 4 &&
               std::strcmp(objectives[i].mission, order[stage]) !=
                   0) {
            ++stage;
        }
        if (stage >= 4) return false;
        if (objectives[i].name == nullptr ||
            objectives[i].name[0] == '\0') {
            return false;
        }
        if (objectives[i].trigger == Trigger::ReachIndicator &&
            objectives[i].indicator[0] == '\0') {
            return false;
        }
        if (objectives[i].trigger == Trigger::ScriptGated &&
            objectives[i].blockedReason[0] == '\0') {
            return false;
        }
    }
    // VE/NMC indicators from the objectives XML: 19 + 7 carry
    // one, the rest stay ScriptGated.
    std::size_t veReach = 0;
    std::size_t nmcReach = 0;
    for (std::size_t i = 0; i < count; ++i) {
        if (objectives[i].trigger != Trigger::ReachIndicator) {
            continue;
        }
        if (std::strcmp(objectives[i].mission, "M_VE") == 0) {
            ++veReach;
        }
        if (std::strcmp(objectives[i].mission, "M_NMC") == 0) {
            ++nmcReach;
        }
    }
    if (veReach != 19 || nmcReach != 7) return false;
    std::size_t anchorCount = 0;
    const IntroAnchor* anchors = introAnchors(anchorCount);
    if (anchorCount != 7) return false;
    for (std::size_t i = 0; i < anchorCount; ++i) {
        if (anchors[i].identifiedBy[0] == '\0' ||
            anchors[i].pos[0] == 0.0F) {
            return false;
        }
    }
    if (markerAnchorForObjective("M_GU_002") == nullptr ||
        markerAnchorForObjective("M_NMC_FIND_MING") != nullptr ||
        markerAnchorForObjective("M_VE_GO_TO_FIRST_VENDOR") !=
            nullptr) {
        return false;
    }
    std::size_t cameraCount = 0;
    const NisCameraClip* cameras =
        introNisCameraClips(cameraCount);
    if (cameraCount != 20) return false;
    for (std::size_t i = 0; i < cameraCount; ++i) {
        if (cameras[i].cameraClip[0] == '\0' ||
            cameras[i].clipCount <= 0 ||
            cameras[i].cameraClipCount <= 0) {
            return false;
        }
    }
    const SpawnPlan plan = introSpawnPlan();
    return plan.anchor[0] != 0.0F && plan.forceTime > 0.0F &&
           !plan.headingKnown && !plan.nisPlayable;
}

} // namespace sdie::campaign

extern "C" {
int sdie_campaign_objective_count() {
    std::size_t count = 0;
    sdie::campaign::introObjectiveChain(count);
    return static_cast<int>(count);
}
int sdie_campaign_validate() {
    return sdie::campaign::validateCampaignRuntime() ? 1 : 0;
}
const char* sdie_campaign_spawn_slice() {
    return sdie::campaign::introSpawnPlan().slice;
}
const char* sdie_campaign_spawn_scene() {
    return sdie::campaign::introSpawnPlan().nisScene;
}
void sdie_campaign_spawn_anchor(float* out3) {
    if (out3 == nullptr) return;
    const sdie::campaign::SpawnPlan plan =
        sdie::campaign::introSpawnPlan();
    out3[0] = plan.anchor[0];
    out3[1] = plan.anchor[1];
    out3[2] = plan.anchor[2];
}
int sdie_campaign_reach_indicator_count() {
    std::size_t count = 0;
    const sdie::campaign::RuntimeObjective* objectives =
        sdie::campaign::introObjectiveChain(count);
    int reach = 0;
    for (std::size_t i = 0; i < count; ++i) {
        if (objectives[i].trigger ==
            sdie::campaign::Trigger::ReachIndicator) {
            ++reach;
        }
    }
    return reach;
}
int sdie_campaign_anchor_count() {
    std::size_t count = 0;
    sdie::campaign::introAnchors(count);
    return static_cast<int>(count);
}
int sdie_campaign_nis_camera_count() {
    std::size_t count = 0;
    sdie::campaign::introNisCameraClips(count);
    return static_cast<int>(count);
}
}
