#pragma once

// SkookumGameslice: demand-loaded SkookumScript binaries and the
// metagame mission catalog, decoded 24.12.2026 offline from the
// user's own Global.big (2012 DE). NO invented story: every name,
// key, entry index and dependency below is metadata read from
// those files; no proprietary text or assets are stored here.
// Objective/title captions are $-keys that must be resolved at
// runtime from the user's own UI.big (see Localization.hpp).
// Full audit: docs/SKOOKUM-GAMESLICES.md.
//
// Verified container facts (Global.big, 1177 entries, 0 decode
// failures): 711 entries are demand-loaded Skookum binaries
// (4,305,410 bytes total). Each starts with a little-endian u32
// class count (1..15; 1425 classes in total, i.e. a mission
// container class + its child gameslice classes + helpers),
// followed by the first class's 32-bit symbol hash. The main
// class hierarchy binary is entry 97 (1,076,815 bytes, different
// header, not parsed here). Class/routine symbol hashes use an
// unidentified hash function (CRC32/FNV/DJB/Jenkins/Murmur3/
// xxHash32 over the known scriptclass names all miss), so class
// names are taken from the metagame XML, not from the hashes.
//
// String literals inside the expression trees use a validated
// node encoding: 0x04 <u16> 0x04 <u32 length> <bytes> (printable
// ASCII, no NUL). Scanning all 711 binaries with that pattern
// yields 49,537 literals in 704 entries, including 299 unique
// $MISSION_* keys and 218 \\Global\\NIS\\... scene paths. Literal
// order in a binary is class/routine layout order, NOT play
// order; play order comes from the metagame definition children
// and the dependency graph (entry 406), objective order from the
// objectives XML (entry 406). The expression-tree opcodes
// themselves (invocation/branch/spawn semantics, radii, fail
// timers) are NOT yet decoded.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace sdie::skookum {

enum class LiteralKind {
    Other,
    MissionKey, // $MISSION_* / $CASE_* localization key
    NisPath,    // \\Global\\NIS\\... scene path
    SpawnName,  // SP_* spawn-set name
    Settings,   // Settings_* scene-settings name
    TitleKey,   // $SGTITLE_* mission title key (Teil C)
    GlobalKey,  // $GLOBAL_* tutorial/UI key (Teil C)
    AudioEvent, // Play_*/play_*/Stop_*/stop_* Wwise event (Teil C)
};

struct GamesliceLiteral {
    std::size_t offset = 0; // byte offset inside the binary
    std::string text;
    LiteralKind kind = LiteralKind::Other;
};

struct GamesliceBinary {
    bool valid = false;
    std::uint32_t classCount = 0;
    std::uint32_t firstClassSymbol = 0;
    std::vector<GamesliceLiteral> literals; // in file order
    std::size_t missionKeyCount = 0;
    std::size_t nisPathCount = 0;
    std::size_t audioEventCount = 0; // Play_*/Stop_* literals
    std::string error;
};

// Parses one decompressed demand-loaded Skookum binary (a single
// Global.big entry payload). Bounds-checked; never reads past
// dataSize. Literal texts are returned to the caller (they come
// from the user's own files at runtime, nothing is embedded).
// Teil C hardening: class count must be in the verified 1..15
// range (the entry-97 main hierarchy has a different header and
// is rejected instead of being misparsed), literal count is
// capped, and a literal must not run into the 8-byte header.
GamesliceBinary parseGamesliceBinary(const std::uint8_t* data,
                                     std::size_t dataSize);

LiteralKind classifyLiteral(const std::string& text);

// ------------------------------------------------------------------
// Metagame mission catalog (Global.big entry 406: 107 definition,
// 99 objectives, 8 dependency XML documents; the shipped main
// dependency graph has 666 graphitems / 626 unique names, where a
// repeated name means multiple AND requirements).

struct MissionDefinition {
    const char* name;        // e.g. "M_VE", "C_PS1"
    const char* scriptClass; // e.g. "VEMission"
    const char* titleKey;    // e.g. "$SGTITLE_VENDOR_EXTORTION"
    const char* const* children; // child gameslices, play order
    std::size_t childCount;
    const char* const* prerequisites; // dependency-graph prerequisites
    std::size_t prerequisiteCount;
    int globalEntry; // Global.big entry of its Skookum binary,
                     // identified by exact mission-name literals
                     // (>=10 hits) or objective/settings literals;
                     // -1 = not identified yet
    std::uint32_t classCount;    // classes in that binary
    std::uint32_t byteSize;      // decompressed binary size
    std::uint32_t firstClassSymbol;
    const char* restoreMarker;   // "" if none in definition XML
    const char* completeMarker;  // "" if none
};

// All <mission> definitions from the metagame XML (82; demo/MP
// missions included and named as such, nothing filtered out).
const MissionDefinition* missionDefinitions(std::size_t& count);
const MissionDefinition* findMissionDefinition(const char* name);

// ------------------------------------------------------------------
// Binding of the twelve playable story missions (StoryMissions)
// to their real Skookum binaries, NIS scenes and objectives.

struct ObjectiveRef {
    const char* name;    // e.g. "M_VE_GO_TO_FIRST_VENDOR"
    const char* caption; // e.g. "$MISSION_VENDOREXTORTION_..."
};

struct GamesliceEntryRef {
    int globalEntry;
    std::uint32_t classCount;
    std::uint32_t byteSize;
    std::uint32_t firstClassSymbol;
    std::uint32_t literalCount;
};

struct MissionBinding {
    const char* missionId;   // StoryMissions id, e.g. "amanda"
    const char* gamesliceId; // e.g. "M_AM" (cases: "C_PS"/"C_R")
    const GamesliceEntryRef* entries; // Skookum binaries, play order
    std::size_t entryCount;
    // NIS scene basenames referenced by \\Global\\NIS\\ literals
    // in those binaries, unique, in literal (layout) order.
    const char* const* nisScenes;
    std::size_t nisSceneCount;
    // Full objective list from the objectives XML, in XML order
    // (StoryMissions objectives are a playable subset of these).
    const ObjectiveRef* objectives;
    std::size_t objectiveCount;
    // $MISSION_*/$CASE_* FAIL/WARN keys referenced in the
    // bytecode (fail conditions exist in the scripts; their
    // trigger semantics are not decoded yet).
    const char* const* failKeys;
    std::size_t failKeyCount;
};

const MissionBinding* missionBindings(std::size_t& count);
const MissionBinding* findMissionBinding(const char* missionId);

// Structural self-check: unique definition names, children and
// requirements resolve to known graph/definition names or are
// documented externals, bindings reference known StoryMissions
// ids, objective captions are $-keys, NIS names are non-empty.
// Mission spawn sets from Game.big gameplay objects
// (chunk 0xE7F23AEE, entry 4180): name + world bbox (game space,
// z up, same coordinates as StoryMissions NIS markers). The
// bbox at chunk+120 is min/max of the spawn area; individual
// spawn-point records inside the chunk are not decoded yet.
struct SpawnSet {
    const char* name; // e.g. "SP_M_VE_1"
    int gameEntry;
    float bboxMin[3];
    float bboxMax[3];
};
const SpawnSet* missionSpawnSets(std::size_t& count);

bool validateCatalog();

} // namespace sdie::skookum

extern "C" {
// Swift bridge (same style as StoryMissions bridge).
int sdie_skookum_definition_count();
int sdie_skookum_binding_count();
// Global.big entry of a binding's first binary, -1 on bad index.
int sdie_skookum_binding_entry(int bindingIndex);
int sdie_skookum_binding_objective_count(int bindingIndex);
int sdie_skookum_binding_nis_count(int bindingIndex);
// Definition metadata for menus (Teil C): name, gameslice
// children count, prerequisite count/name (dependency graph).
const char* sdie_skookum_definition_name(int definitionIndex);
int sdie_skookum_definition_child_count(int definitionIndex);
int sdie_skookum_definition_prereq_count(int definitionIndex);
const char* sdie_skookum_definition_prereq(int definitionIndex,
                                           int prereqIndex);
}
