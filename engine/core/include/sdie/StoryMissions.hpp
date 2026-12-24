#pragma once

// StoryMissions 2.4.0: Act-1 mission chain after the first NIS
// (VENDOR_EXTORTION) as a data structure: Vendor Extortion -> Amanda
// -> Popstar lead (police case) -> Night Market Chase -> Mrs. Chu's
// Revenge -> Club Bam Bam -> Meet the New Boss -> Uncle Po ->
// Hotshot lead (police case). Every entry index, clip name, duration and frame count was
// verified offline against the user's real AnimationNIS.big/.bix
// (433 entries decoded, 0 errors; animation header = type 3, f32
// duration, u32 tracks, frames ~= duration*30, blocks of <=256
// frames) and every localization key against the real UI.big
// (419 german_* tables, 18,615 UTF-8 strings, all chunks parse
// exactly to their end). Scene markers (chunk 0xC762C801, entry 404)
// give the world-space bounding-box center and camera-cut frames.
//
// No proprietary text or assets are stored here: objectives and
// titles are u32 localization keys plus the german_* table name and
// must be resolved at runtime from the user's own UI.big through
// sdie::loc (Localization.hpp). The exact unlock order and the
// objective order inside a mission live in the game's mission
// scripts, which are not decoded yet; the chain order below follows
// scene/table naming and story logic and is marked as inferred.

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
    int animClipCount;       // anim chunks in entryIndex with a
                             // parseable animation header (incl.
                             // camera/light; static props excluded)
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
};

// The full chain in inferred play order (see header note).
const Mission* missions(std::size_t& count);
const Mission* findMission(const char* id);
// Next mission in the chain, nullptr for the last / unknown id.
const Mission* nextMission(const char* id);
// Sum of NIS durations of a mission in seconds.
float totalNisSeconds(const Mission& mission);
// Structural self-check: unique ids, NIS_ scene names, positive
// durations, frames ~= duration*30, nonzero objective keys.
bool validateChain();

// ------------------------------------------------------------------
// Mission scripting runtime (2.4.0). The data above says what the
// missions are; this layer says how they play: an ordered objective
// chain per mission with a HUD/minimap marker, a completion reward
// and a versioned save state. Objective kinds/markers are derived
// from the verified NIS scene markers and objective keys; exact
// trigger volumes and reward amounts live in the game's undecoded
// mission scripts, so radii/rewards here are engine design values
// (marked as such), not claimed originals.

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
struct SaveState {
    std::uint32_t version = 1;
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
};

inline constexpr std::size_t kSaveStateBytes = 64;
// Writes exactly kSaveStateBytes; returns false on small buffer.
bool serializeSave(const SaveState& save, std::uint8_t* out,
                   std::size_t capacity);
// Validates magic/version/checksum and field ranges.
bool deserializeSave(const std::uint8_t* data, std::size_t size,
                     SaveState& out);

// A mission is available when every earlier chain mission is
// completed (police cases sit in the chain at their unlock point
// and do not block the next triad mission once available).
bool isAvailable(const SaveState& save, int missionIndex);
MissionState missionState(const SaveState& save, int missionIndex);
// Starts a mission if available; fills progress. False otherwise.
bool startMission(const SaveState& save, int missionIndex,
                  MissionProgress& progress);

// Event fed by gameplay when something objective-relevant happens.
struct ObjectiveEvent {
    ObjectiveKind kind = ObjectiveKind::Reach;
    float playerPos[3] = {0.0F, 0.0F, 0.0F};
    int amount = 1; // Defeat: opponents beaten by this event
};

enum class AdvanceResult {
    Ignored,       // wrong kind / not active / outside marker
    StepAdvanced,  // moved to the next objective
    MissionComplete, // reward applied to save, next unlocked
};

// Advances the active mission. Reach/Talk/Collect/Photo steps
// complete when the event kind matches and the player is inside
// the marker radius; Defeat counts opponents; Chase/Escape/Race
// complete on a matching event (gameplay decides success).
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
// Scripting bridge: step count/kind/marker + reward per mission.
// kind matches sdie::story::ObjectiveKind order. Marker out:
// [x, y, z, radius, kind, targetCount, sceneIndex]; returns 1/0.
int sdie_story_script_step_count(int missionIndex);
int sdie_story_script_step(int missionIndex, int stepIndex, float* out);
// out: [cashHkd, triadXp, copXp, faceXp]
int sdie_story_reward(int missionIndex, int* out);
}
