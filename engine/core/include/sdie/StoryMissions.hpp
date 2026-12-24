#pragma once

// StoryMissions 2.3.0: Act-1 mission chain after the first NIS
// (VENDOR_EXTORTION) as a data structure: Vendor Extortion -> Amanda
// -> Popstar lead (police case) -> Night Market Chase -> Mrs. Chu's
// Revenge. Every entry index, clip name, duration and frame count was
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
}
