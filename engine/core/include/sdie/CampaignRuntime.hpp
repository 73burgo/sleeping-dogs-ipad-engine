#pragma once

// CampaignRuntime (FINAL RESET, Worker B): first playable intro
// path driven only by extracted original data -- no invented
// story, no free-roam random spawn, no fake completion.
//
// What is real here:
//  - Slice order M_STARTER -> M_WTHK -> M_GU -> M_VE -> M_NMC
//    (CampaignIntro, metagame definition XML + dependency graph).
//  - Objective chain: WTHK (3) + GU (29) from introObjectives()
//    with indicator/blip/corona, VE (23) + NMC (10) from
//    skookum::missionBindings() (name + $-caption, XML order).
//  - Spawn anchor: GAME_INTRO_OPENING NIS marker centre
//    (AnimationNIS entry 404) + WTHK force time/weather.
//
// What is honestly BLOCKED (StatusOpen, never faked):
//  - Objective activation order/timing, fail conditions and
//    slice->objective mapping live in the undecoded Skookum
//    expression bytecode. Objectives without an indicator in
//    the XML are therefore ScriptGated: they can only complete
//    via an explicit script event naming the objective (the
//    future interpreter's job), never by proximity or a timer.
//  - Player spawn pose/heading and NIS playback (actors, camera,
//    light rig) are not decoded/functional; the spawn plan
//    reports the marker anchor and flags the pose as unknown
//    instead of inventing a heading.
//
// Status: CONVERTED + host-tested. NOT integrated into
// PlayableGameView yet (it still uses the invented 4-target
// chain), NOT functional gameplay, NOT device-verified.
// See docs/FINAL-RESET-CAMPAIGN.md.

#include <cstddef>
#include <cstdint>

namespace sdie::campaign {

enum class Trigger {
    // Objective XML carries an indicator game-object name:
    // reaching that indicator may complete it. The indicator's
    // world position is still OPEN (spawn/trigger records in
    // Game.big gameplay chunks are not decoded), so callers must
    // supply the reached indicator name, not a radius guess.
    ReachIndicator,
    // No indicator in the XML: activation/completion is decided
    // by Skookum bytecode (OPEN). Only an explicit script event
    // naming this objective completes it.
    ScriptGated,
};

struct RuntimeObjective {
    const char* mission;   // "M_WTHK" / "M_GU" / "M_VE" / "M_NMC"
    const char* name;      // objective name from objectives XML
    const char* caption;   // $-key, resolve via user's UI.big
    const char* indicator; // "" when the XML has none
    const char* blip;      // minimap blip type, "" when none
    Trigger trigger;
    const char* blockedReason; // "" for ReachIndicator
};

// Full intro objective chain in mission order, XML order inside
// each mission: 3 + 29 + 23 + 10 = 65. XML order is extracted
// fact; activation order is bytecode (OPEN) -- the runtime
// therefore activates strictly in this order and says so.
const RuntimeObjective* introObjectiveChain(std::size_t& count);
std::size_t objectiveCountForMission(const char* mission);

// Deterministic intro state machine. Events are explicit caller
// decisions; nothing advances on a timer or by distance.
struct IntroRuntime {
    std::size_t sliceIndex = 0;     // into intro::introSlices()
    std::size_t objectiveIndex = 0; // into introObjectiveChain()
    bool finished = false;          // past M_NMC (open world)
};

const char* currentMission(const IntroRuntime& runtime);
const char* currentSliceName(const IntroRuntime& runtime);
// Active objective, or nullptr when the current mission has no
// objectives left / runtime finished. A nullptr while slices
// remain means BLOCKED awaiting script (slice timing is
// bytecode), see blockedReason().
const RuntimeObjective* activeObjective(const IntroRuntime& runtime);
const char* blockedReason(const IntroRuntime& runtime);

// Complete the active objective by reaching its indicator.
// Fails (no state change) for ScriptGated objectives and when
// the name does not match the active indicator exactly.
bool reachIndicator(IntroRuntime& runtime, const char* indicator);
// Complete the active objective via a script event naming it
// exactly. This is the only path for ScriptGated objectives and
// models what a future Skookum interpreter would emit; the app
// must not synthesize these events from timers/proximity.
bool scriptObjectiveDone(IntroRuntime& runtime,
                         const char* objectiveName);
// Advance one gameslice. Refused while the current mission
// still has incomplete objectives, unless the caller passes
// scriptSliceDone=true (explicit script decision, e.g. NIS
// slice finished). Returns false when already finished/refused.
bool advanceSlice(IntroRuntime& runtime, bool scriptSliceDone);

// First-spawn plan for "Neues Spiel": original intro anchor,
// explicitly not the Night Market free-roam spawn.
struct SpawnPlan {
    const char* mission;      // "M_STARTER"
    const char* slice;        // "STARTER_1"
    const char* restoreMarker; // definition XML
    const char* nisScene;     // "GAME_INTRO_OPENING"
    float anchor[3];          // NIS marker centre, game space
    float forceTime;          // WTHK locked clock (23.5)
    const char* forceWeather; // "heavyrain"
    bool headingKnown;        // false: spawn pose not decoded
    bool nisPlayable;         // false: NIS player not functional
    const char* blockedReason;
};
SpawnPlan introSpawnPlan();

bool validateCampaignRuntime();

} // namespace sdie::campaign

extern "C" {
// Swift bridge (linkage only; not yet consumed by the app).
int sdie_campaign_objective_count();
int sdie_campaign_validate();
const char* sdie_campaign_spawn_slice();
const char* sdie_campaign_spawn_scene();
void sdie_campaign_spawn_anchor(float* out3);
}
