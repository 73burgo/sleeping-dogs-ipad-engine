#pragma once

// StoryMissions: twelve real Sleeping Dogs missions as data.
// NO invented story: every mission, NIS scene, objective key and
// unlock dependency below was verified 24.12.2026 offline against
// the user's own files (full audit: docs/STORY-MISSIONS.md):
//  - AnimationNIS.big/.bix (433 entries): NIS scene names, entry
//    indices, clip names, durations/frames, light-rig/face
//    entries, scene markers (entry 404, chunk 0xC762C801).
//  - UI.big/.bix (419 german_* tables, 18,615 strings): title,
//    description, objective and dialogue-table keys. Objectives
//    here are a playable subset of each mission's real objective
//    list (see below); every key resolves to the German string
//    its comment claims.
//  - Global.big entry 406 (283 QCMP-compressed metagame XML
//    chunks): mission definitions (gameslice children in play
//    order), objectives XML (real objective names/captions in
//    order) and the dependency graph that defines the unlock
//    order. The shipped graph (36 KB, incl. DLC/ambient items)
//    gives, for these twelve: M_VE -> M_NMC -> C_PS (Popstar,
//    interleaved: C_PS3 needs M_AM) -> M_AM -> M_BBC -> M_PB
//    (Not Ping / Pendrew's Bugs) and C_R (Hotshot, interleaved:
//    C_R4 needs M_WED) -> M_UP -> M_BTB -> M_WED -> M_MCR and
//    M_TNB (both after C_R4, parallel to each other). Earlier
//    chain orders in this file (Mrs. Chu / Meet the New Boss in
//    Act 1, Amanda before Popstar) were inferred and WRONG.
//    Alternate graphs in the same entry (demo chain, all-
//    DISABLED graph, an older partial graph) were not used.
//  - missions() storage order is stable (save-game mask bits)
//    and is NOT play order; Mission::chainRank is a linear
//    extension of the dependency graph and
//    Mission::prerequisiteMask holds the in-set prerequisites.
//    Prerequisites outside this table (M_GU, M_MB, M_CK1..3,
//    M_SS, ...) are named in externalPrerequisites and are not
//    enforced until those missions are added.
//
// No proprietary text or assets are stored here: objectives and
// titles are u32 localization keys plus the german_* table name
// and must be resolved at runtime from the user's own UI.big
// through sdie::loc (Localization.hpp).
//
// ENGINE PLACEHOLDERS (invented, clearly marked, not original):
// script-step radii, Defeat target counts and marker positions
// (NIS marker centres reused as objective markers). Real values
// live in the undecoded Skookum gameslice bytecode. Rewards are
// NOT placeholder-filled: they are OPEN/inert (all zero) until
// the rewards-progression property sets (Global.big entry 421)
// are decoded from the user's original data (Phase A).

#include <cstddef>
#include <cstdint>

namespace sdie::story {

enum class MissionKind {
    Triad,      // green story mission (GameplayAct1 objectives)
    PoliceCase, // blue case lead (Gameplay objectives, parallel track)
};

struct NisScene {
    const char* sceneName;   // e.g. "NIS_AMANDA_STORY_INTRO"
    const char* role;        // "intro" / "mid" / "outro" / ...
    int entryIndex;          // AnimationNIS entry with the anim clips
    int lightRigEntry;       // entry of *_LIGHTRIG chunk, -1 if none
    int faceEntry;           // entry of *_F / *_FACE clips, -1 if none
    float durationSeconds;   // verified clip duration (30 fps)
    int frames;              // verified frame count
    int animClipCount;       // ALL anim chunks in entryIndex with
                             // a parseable animation header (incl.
                             // camera/light/props; re-verified
                             // 24.12.2026, 19 counts corrected)
    const char* weiClip;     // full chunk name or nullptr (no Wei)
    const char* cameraClip;  // full chunk name or nullptr
    bool hasMarker;          // scene marker in entry 404
    float markerCenter[3];   // world bbox center (valid if hasMarker)
    int markerCutCount;      // camera-cut/event frames in marker
};

struct Objective {
    std::uint32_t locKey;    // key into the german_* table below
    const char* locTable;    // e.g. "german_GameplayAct1"
};

struct DialogueTable {
    const char* locTable;    // german_* scene dialogue table
    int uiEntryIndex;        // entry index inside UI.big
    int stringCount;         // verified string count
};

struct Mission {
    const char* id;          // stable id, e.g. "amanda"
    const char* code;        // original mission code, e.g. "AM"
    MissionKind kind;
    std::uint32_t titleKey;  // 0 if none verified
    const char* titleTable;
    std::uint32_t descriptionKey; // 0 if none verified
    const char* descriptionTable;
    const NisScene* scenes;
    std::size_t sceneCount;
    const Objective* objectives;
    std::size_t objectiveCount;
    const DialogueTable* dialogueTables;
    std::size_t dialogueTableCount;
    const char* gamesliceId; // metagame mission id, e.g. "M_VE",
                             // "C_PS" (Popstar case), "C_R"
    std::uint32_t prerequisiteMask; // bits over missions()
                             // indices that must be completed
                             // first (dependency graph, in-set)
    const char* externalPrerequisites; // full dependency text,
                             // incl. missions not in this table
    int chainRank;           // 0-based rank in a linear extension
                             // of the dependency graph (play
                             // order; parallel missions such as
                             // M_MCR/M_TNB rank arbitrarily)
};

// All missions in stable storage order (NOT play order; use
// chainRank / prerequisiteMask for order).
const Mission* missions(std::size_t& count);
const Mission* findMission(const char* id);
// Next mission by chainRank, nullptr for the last / unknown id.
const Mission* nextMission(const char* id);
// Sum of NIS durations of a mission in seconds.
float totalNisSeconds(const Mission& mission);
// Structural self-check: unique ids, NIS_ scene names, positive
// durations, frames ~= duration*30, nonzero objective keys,
// chainRank permutation, prerequisites ranked before dependents.
bool validateChain();

// ------------------------------------------------------------------
// Mission scripting runtime (2.4.0). The data above says what the
// missions are; this layer says how they play: an ordered objective
// chain per mission with a HUD/minimap marker and a versioned
// save state. ENGINE PLACEHOLDERS: objective kinds, step
// subset/order, marker positions (NIS centres reused), radii and
// target counts are engine design values, not original data (see
// top comment). Completion pays NO reward yet: reward amounts
// are OPEN (entry 421 undecoded) and stay zero/inert.

enum class ObjectiveKind {
    Reach,   // go to the marker (follow / drive / enter)
    Talk,    // interact with a person at the marker
    Defeat,  // beat targetCount opponents
    Chase,   // catch / follow the target to the marker area
    Escape,  // lose the police / leave the area
    Collect, // pick up / hand over an item at the marker
    Photo,   // photograph the target (police cases)
    Race,    // win / place in a street race
};

struct ScriptStep {
    int objectiveIndex;     // into Mission::objectives
    ObjectiveKind kind;
    float marker[3];        // world marker (game space, z up)
    float markerRadius;     // metres; Reach/Talk complete inside
    int targetCount;        // Defeat: opponents to beat, else 1
    int sceneIndex;         // NIS scene played before this step, -1
};

struct Reward {
    int cashHkd = 0;
    int triadXp = 0;
    int copXp = 0;
    int faceXp = 0;
};
// OPEN: reward amounts are not decoded yet. Real values must
// come from the rewards-progression property sets in Global.big
// entry 421 (user's original data); until then rewardFor() and
// sdie_story_reward() return all-zero and advanceObjective()
// pays nothing. No invented amounts anywhere (Phase A removed
// the former placeholder table).
inline constexpr bool kRewardsDecodedFromOriginalData = false;

// Script steps for a mission (nullptr/0 for unknown id). Steps are
// in play order and reference the mission's objective keys.
const ScriptStep* scriptSteps(const char* missionId, std::size_t& count);
Reward rewardFor(const char* missionId);

enum class MissionState {
    Locked,
    Available,
    Active,
    Completed,
    Failed,
};

struct MissionProgress {
    int missionIndex = -1; // into missions()
    int stepIndex = 0;
    int counter = 0;       // Defeat progress within the step
    MissionState state = MissionState::Locked;
    float elapsedSeconds = 0.0F;
};

// Whole-game save state: fixed layout, serialisable to a flat byte
// buffer with version + checksum so the Swift layer can store it
// in the app container and survive app updates.
// Intro-chain completion bits (SaveState::introCompletedMask):
// the real opening order M_STARTER -> M_WTHK -> M_GU must finish
// before Vendor Extortion unlocks (dependency graph, Global.big
// entry 406). Before Teil C nothing enforced this, so a new game
// could start at M_VE and skip the whole opening.
inline constexpr std::uint32_t kIntroStarterDone = 1U << 0;
inline constexpr std::uint32_t kIntroWthkDone = 1U << 1;
inline constexpr std::uint32_t kIntroGuDone = 1U << 2;
inline constexpr std::uint32_t kIntroAllDone =
    kIntroStarterDone | kIntroWthkDone | kIntroGuDone;

struct SaveState {
    // v2 (Teil C): bytes 60..63 carry introCompletedMask.
    // deserializeSave still accepts v1 (intro mask = 0).
    std::uint32_t version = 2;
    std::uint32_t completedMask = 0; // bit per missions() index
    std::int32_t activeMission = -1;
    std::int32_t activeStep = 0;
    std::int32_t activeCounter = 0;
    std::int32_t cashHkd = 0;
    std::int32_t triadXp = 0;
    std::int32_t copXp = 0;
    std::int32_t faceXp = 0;
    float playerPos[3] = {0.0F, 0.0F, 0.0F};
    float playSeconds = 0.0F;
    std::uint32_t introCompletedMask = 0; // kIntro*Done bits
};

inline constexpr std::size_t kSaveStateBytes = 64;
// Writes exactly kSaveStateBytes; returns false on small buffer.
bool serializeSave(const SaveState& save, std::uint8_t* out,
                   std::size_t capacity);
// Validates magic/version/checksum and field ranges.
bool deserializeSave(const std::uint8_t* data, std::size_t size,
                     SaveState& out);

// A mission is available when its in-set prerequisites
// (Mission::prerequisiteMask, from the real dependency graph)
// are completed and it is not completed itself. The intro
// prerequisite of Vendor Extortion (M_GU) IS enforced via
// SaveState::introCompletedMask; other external prerequisites
// (M_MB, M_CK1..3, ...) are documented in
// Mission::externalPrerequisites and not enforced until those
// missions exist as playable entries.
bool isAvailable(const SaveState& save, int missionIndex);
MissionState missionState(const SaveState& save, int missionIndex);
// Starts a mission if available; fills progress. False otherwise.
// NOTE: this overload cannot record the active mission in the
// save; prefer the SaveState& overload below (Teil C root cause:
// missionState() never reported Active and advanceObjective()
// could not sync step/counter into the save).
bool startMission(const SaveState& save, int missionIndex,
                  MissionProgress& progress);
// Starts a mission and records it as the save's active mission
// (step 0, counter 0). False when locked/completed/already active
// with a different mission.
bool startMission(SaveState& save, int missionIndex,
                  MissionProgress& progress);
// Marks the active mission failed: progress state Failed, save
// active slot cleared, no reward, mission stays available for a
// restart from step 0 (checkpoint = mission start until real
// restore markers are wired). False when nothing is active.
bool failMission(SaveState& save, MissionProgress& progress);
// First available mission by chainRank (real play order), or
// nullptr when every mission is locked/completed. This is what
// the HUD marker / pause menu should point at, never storage
// order.
const Mission* nextAvailableMission(const SaveState& save);
// Objective (loc key + german_* table) of the current script
// step, for HUD text resolved through the named loc table.
bool currentObjective(const MissionProgress& progress,
                      std::uint32_t& outLocKey,
                      const char*& outLocTable);

// Event fed by gameplay when something objective-relevant happens.
struct ObjectiveEvent {
    ObjectiveKind kind = ObjectiveKind::Reach;
    float playerPos[3] = {0.0F, 0.0F, 0.0F};
    int amount = 1; // Defeat: opponents beaten by this event
    // Chase/Escape/Race: gameplay must report success explicitly;
    // a matching event with succeeded=false (caught, lost the
    // race, timer out) never advances the step. Before Teil C
    // any matching event anywhere completed these steps.
    bool succeeded = true;
};

enum class AdvanceResult {
    Ignored,       // wrong kind / not active / outside marker
    StepAdvanced,  // moved to the next objective
    MissionComplete, // completed + next unlocked; reward OPEN
                     // (zero/inert until entry 421 decoded)
};

// Advances the active mission. Reach/Talk/Collect/Photo/Defeat
// steps only count while the player is inside the marker radius
// (Defeat KOs across the map used to advance the step);
// Chase/Escape/Race need a matching event with succeeded=true.
// A mission already marked completed in the save never completes
// twice. Completion currently pays no cash/XP: rewards are OPEN
// (see kRewardsDecodedFromOriginalData), never invented.
AdvanceResult advanceObjective(SaveState& save,
                               MissionProgress& progress,
                               const ObjectiveEvent& event);

// Current HUD/minimap marker for the active mission, if any.
bool currentMarker(const MissionProgress& progress, float outPos[3],
                   float& outRadius, ObjectiveKind& outKind,
                   std::uint32_t& outLocKey);

} // namespace sdie::story

extern "C" {
// Swift bridge (same style as Localization/HavokAnim bridges).
int sdie_story_mission_count();
int sdie_story_scene_count(int missionIndex);
int sdie_story_objective_count(int missionIndex);
// Writes the mission id (NUL-terminated) into buffer; returns its
// length or -1 on bad index / too-small buffer.
int sdie_story_mission_id(int missionIndex, char* buffer, int capacity);
// Localization key of an objective, 0 on bad index. Resolve the
// German text via sdie_loc_lookup() after loading UI.big tables.
std::uint32_t sdie_story_objective_key(int missionIndex, int objectiveIndex);
float sdie_story_mission_nis_seconds(int missionIndex);
// Scripting bridge: step count/kind/marker per mission, plus
// the (currently OPEN/all-zero) reward query below.
// kind matches sdie::story::ObjectiveKind order. Marker out:
// [x, y, z, radius, kind, targetCount, sceneIndex]; returns 1/0.
int sdie_story_script_step_count(int missionIndex);
int sdie_story_script_step(int missionIndex, int stepIndex, float* out);
// out: [cashHkd, triadXp, copXp, faceXp]. OPEN: always all
// zero until rewards are decoded from Global.big entry 421;
// returns 1 for a valid mission index, 0 otherwise.
int sdie_story_reward(int missionIndex, int* out);
// Mission metadata for menus/HUD (Teil C): chain rank (play
// order), gameslice id, title loc key, prerequisite mask.
// -1 / 0 / nullptr on bad index.
int sdie_story_chain_rank(int missionIndex);
const char* sdie_story_gameslice_id(int missionIndex);
std::uint32_t sdie_story_title_key(int missionIndex);
std::uint32_t sdie_story_prerequisite_mask(int missionIndex);
// Objective loc key + table of a script step (table name is
// static storage, e.g. "german_GameplayAct1").
std::uint32_t sdie_story_step_objective_key(int missionIndex,
                                            int stepIndex);
const char* sdie_story_step_objective_table(int missionIndex,
                                            int stepIndex);
// Save bridge: fixed 64-byte blob the Swift layer persists.
// sdie_story_save_new writes a fresh v2 save; _validate returns
// 1 when deserializeSave accepts the blob; _field reads one
// field by index (0 completedMask, 1 activeMission, 2 activeStep,
// 3 activeCounter, 4 cash, 5 triadXp, 6 copXp, 7 faceXp,
// 8 introCompletedMask) or INT32_MIN on a bad blob/index.
int sdie_story_save_new(std::uint8_t* out, int capacity);
int sdie_story_save_validate(const std::uint8_t* data, int size);
int sdie_story_save_field(const std::uint8_t* data, int size,
                          int field);
// Availability of a mission given completed + intro masks
// (1 = available). Lets the menu grey out locked missions
// without duplicating the dependency rules in Swift.
// Returns a copy of the save blob with introCompletedMask set
// (validated; 1 on success). Used when an intro slice finishes.
int sdie_story_save_with_intro_mask(const std::uint8_t* data,
                                    int size,
                                    std::uint32_t introMask,
                                    std::uint8_t* out, int capacity);
int sdie_story_is_available(std::uint32_t completedMask,
                            std::uint32_t introCompletedMask,
                            int missionIndex);
}
