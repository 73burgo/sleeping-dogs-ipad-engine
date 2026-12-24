#pragma once

// CampaignIntro: the real opening campaign sequence
//   M_STARTER -> M_WTHK -> M_GU -> M_VE -> M_NMC
//   (-> E_OutToOpenWorld)
// as metadata extracted 24.12.2026 offline from the user's own
// files. NO invented story, no proprietary text/assets stored:
// captions/dialogue are $-keys / german_* table names / u32 keys
// resolved at runtime from the user's UI.big, NIS/audio are
// entry/stream ids into the user's AnimationNIS.big / SFX.pck.
// Full evidence + status audit: docs/CAMPAIGN-INTRO.md.
//
// Sources (all re-read for this module, not copied from docs):
//  - Global.big entry 406 metagame XML: definition children in
//    play order, objectives XML (name/caption/indicator blip +
//    corona), shipped dependency graph (666 items).
//  - Global.big Skookum binaries 937 (M_WTHK), 149 (M_GU),
//    372 (M_VE), 220 (M_NMC): \\Global\\NIS\\ literals,
//    $MISSION_* FAIL/WARN/TUTORIAL keys, Play_* audio events,
//    Settings_* names. Literal order is layout order, NOT play
//    order; exact NIS trigger timing is in the undecoded
//    expression bytecode (OPEN).
//  - AnimationNIS.big (433 entries): NIS clip entries, Wei-clip
//    duration/frames, light-rig entries, marker centres/cuts
//    (entry 404).
//  - UI.big: german_WTHK_*/GU_*/VE_*/NMC_* dialogue tables
//    (entry + string count), german_NIS (2063, 1858 strings),
//    HUD/minimap texture names + dimensions (entry 526 etc.).
//  - SFX.pck: NIS dialogue streams (6ch/32kHz Wwise Vorbis,
//    cue labels NIS_<SCENE>_<SPEAKER>_<n> with sample-position
//    cues) and HIRC event existence for every Play_* name
//    (656 banks, 35,155 objects, 2,750 events).
//
// STATUS TAXONOMY (strict, see docs/CAMPAIGN-INTRO.md): every
// subsystem carries a Status; FOUND/EXTRACTED/CONVERTED are
// about data, INTEGRATED about linkage, FUNCTIONAL about the
// running app, VERIFIED about an executed check. This catalog
// is EXTRACTED+CONVERTED and host-VERIFIED; it is NOT yet
// FUNCTIONAL gameplay: the iPad app still starts in the Night
// Market slice with an invented 4-target chain and only plays
// the Vendor-Extortion intro NIS (Wei+Winston, invented
// subtitle timing). Claiming more would be fake.

#include <cstddef>
#include <cstdint>

namespace sdie::intro {

// Bit flags, deliberately not a ladder: a thing can be FOUND
// and EXTRACTED without being INTEGRATED or FUNCTIONAL.
enum Status : std::uint32_t {
    StatusNone = 0,
    StatusFound = 1U << 0,      // located in the real files
    StatusExtracted = 1U << 1,  // metadata read out offline
    StatusConverted = 1U << 2,  // represented in engine data/code
    StatusIntegrated = 1U << 3, // linked + reachable from app code
    StatusFunctional = 1U << 4, // works in the running app
    StatusVerified = 1U << 5,   // executed check passed (host/device)
    StatusPlaceholder = 1U << 6, // invented/inferred, must be replaced
    StatusOpen = 1U << 7,       // known gap, not decoded yet
};

struct SubsystemStatus {
    const char* subsystem;
    std::uint32_t status; // Status bitmask
    const char* evidence; // file/entry/test that proves the claim
    const char* gap;      // what is still missing/fake, "" if none
};
const SubsystemStatus* subsystemStatuses(std::size_t& count);

// One gameslice child of a mission definition, in play order.
struct Slice {
    const char* mission;     // "M_WTHK"
    const char* slice;       // "WTHK_1_Intro"
    const char* scriptClass; // definition XML <scriptclass>
    const char* restoreMarker; // "" if none in definition XML
    float forceTime;         // locked clock, -1 = not in XML
    const char* forceWeather; // "" if none in XML
    bool checkpoint;         // child checkpoint="true"
};
const Slice* introSlices(std::size_t& count);

struct MissionStep {
    const char* mission;      // gameslice id
    const char* titleKey;     // $SGTITLE_* caption key
    const char* prerequisite; // dependency graph, "" = start
    int globalEntry;          // Skookum binary entry, -1 unknown
    std::uint32_t classCount;
    const char* restoreMarker;
    const char* saveOverride; // definition XML, "" if none
    float forceTime;
    const char* forceWeather;
};
const MissionStep* introMissions(std::size_t& count);

// Objective from objectives XML, XML order. VE/NMC objective
// lists already live in skookum::missionBindings(); WTHK/GU
// are added here (they were missing everywhere).
struct Objective {
    const char* mission;
    const char* name;    // e.g. "M_GU_002"
    const char* caption; // $-key; "" = plaintext in XML (not stored)
    const char* indicator; // game-object name, "" = none
    const char* blip;      // minimap blip type, "" = none
    const char* corona;    // world corona type, "" = none
    bool autoflash;
};
const Objective* introObjectives(std::size_t& count);

// NIS scene. sliceAssignment is INFERRED from definition slice
// titles + scene names (StatusPlaceholder for the assignment
// only); scene/entry/duration/marker are extracted facts.
struct NisScene {
    const char* mission;
    const char* scene;       // "GAME_INTRO_OPENING" (NIS_ prefix
                             // in AnimationNIS chunk names)
    const char* sliceGuess;  // inferred gameslice, may be ""
    int entryIndex;          // AnimationNIS entry with clips
    int lightRigEntry;       // -1 = none found in scan
    int faceEntry;           // -1 = none found in scan
    float durationSeconds;   // scene clip duration (30 fps;
                             // Wei clip where present), 0 = unknown
    int frames;
    int animClipCount;       // anim chunks in entryIndex
    float markerCenter[3];   // entry 404 bbox centre, game space
    int markerCutCount;      // camera-cut/event frames in marker
    std::uint32_t dialogueStreamId; // SFX.pck stream, 0 = none found
    int dialogueCueCount;    // cue labels in that stream
    float dialogueSeconds;   // stream samples / 32000
};
const NisScene* introNisScenes(std::size_t& count);

struct DialogueTable {
    const char* mission;
    const char* locTable; // german_* in UI.big
    int uiEntryIndex;
    int stringCount;
};
const DialogueTable* introDialogueTables(std::size_t& count);

// Wwise event names referenced as literals in the mission
// Skookum binary AND verified to exist as HIRC Event objects
// in SFX.pck. When each fires is bytecode semantics (OPEN).
struct AudioEvent {
    const char* mission;
    const char* eventName;
};
const AudioEvent* introAudioEvents(std::size_t& count);

// $MISSION_* FAIL/WARN/TUTORIAL keys referenced in bytecode.
struct ScriptKey {
    const char* mission;
    const char* key;
};
const ScriptKey* introScriptKeys(std::size_t& count);

// Original HUD/minimap texture catalog (UI.big). Layout sizes
// in ContentView.swift are engine guesses (Placeholder); the
// texture names/dimensions/entries below are extracted facts.
struct HudTexture {
    const char* name;
    int uiEntryIndex; // perm entry carrying the descriptor
    int width;
    int height;
    const char* role;
};
const HudTexture* hudTextures(std::size_t& count);

// Minimap world->chip-pixel transform. CONVERTED, not original:
// fitted offline by template-matching MINIMAP_CELL textures
// into the stitched MMAP_CHIP canvas (residual < 0.01 px);
// the original GFx formula is not decoded (OPEN).
struct MinimapTransform {
    float pxPerMetreX; // px = a*x + b
    float offsetX;
    float pxPerMetreY; // py = c - a*y (y north up)
    float offsetY;
    int chipPixels;    // MMAP_CHIP_* tile edge
    int canvasWidth;   // stitched chip canvas
    int canvasHeight;
};
MinimapTransform minimapTransform();
// Chip texture name pattern, e.g. "MMAP_CHIP_2560_1792_WORLDMAP".
const char* minimapChipPattern();

// Structural self-check over all tables above (unique names,
// chain order, positive durations, stream/cue consistency,
// HUD entries). Host-verified by sdie_intro_tests.
bool validateCampaignIntro();

} // namespace sdie::intro

extern "C" {
// Swift bridge (same style as StoryMissions/Skookum bridges).
// Linkage only: calling these from Swift does not by itself
// make the intro sequence functional gameplay.
int sdie_intro_mission_count();
int sdie_intro_slice_count();
int sdie_intro_objective_count();
int sdie_intro_nis_count();
int sdie_intro_validate(); // 1 = validateCampaignIntro()
}
