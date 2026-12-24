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

std::vector<RuntimeObjective> buildChain() {
    std::vector<RuntimeObjective> chain;
    std::size_t count = 0;
    const intro::Objective* objectives =
        intro::introObjectives(count);
    for (std::size_t i = 0; i < count; ++i) {
        const bool hasIndicator =
            objectives[i].indicator != nullptr &&
            objectives[i].indicator[0] != '\0';
        chain.push_back({objectives[i].mission, objectives[i].name,
                         objectives[i].caption,
                         objectives[i].indicator, objectives[i].blip,
                         hasIndicator ? Trigger::ReachIndicator
                                      : Trigger::ScriptGated,
                         hasIndicator ? "" : kScriptGatedReason});
    }
    // VE/NMC objectives carry no indicator data in the bindings
    // (name + caption only), so every one is ScriptGated until
    // the objectives-XML indicators / bytecode are decoded.
    for (const char* missionId :
         {"vendor-extortion", "night-market-chase"}) {
        const skookum::MissionBinding* binding =
            skookum::findMissionBinding(missionId);
        if (binding == nullptr) continue;
        for (std::size_t i = 0; i < binding->objectiveCount; ++i) {
            chain.push_back({binding->gamesliceId,
                             binding->objectives[i].name,
                             binding->objectives[i].caption, "", "",
                             Trigger::ScriptGated,
                             kScriptGatedReason});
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
        std::strcmp(objective->indicator, indicator) != 0) {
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
}
