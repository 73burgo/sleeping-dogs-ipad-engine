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
// STATUS TAXONOMY (strict, unified with docs/BUG-DATABASE.md
// section 0 in Teil C): FOUND/EXTRACTED/CONVERTED are about
// data, INTEGRATED means reachable in the running app,
// FUNCTIONAL means INTEGRATED + end-to-end evidence (host test,
// offline simulation on the real files, software render), and
// VERIFIED means confirmed by Burhan on the iPad in exactly
// this build -- host tests alone are StatusHostTested, never
// VERIFIED. Last device evidence overall is 2.2.0 Build 29
// (negative: city almost empty); 2.5.0 Build 32 was local-only
// and never device-tested, so nothing from 2.3+ is VERIFIED.
// This catalog is EXTRACTED+CONVERTED+host-tested; playable
// intro gameplay is NOT functional yet. Claiming more would
// be fake.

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
    StatusVerified = 1U << 5,   // confirmed on Burhan's iPad in
                                // this build (device evidence only)
    StatusHostTested = 1U << 8, // host test / offline check passed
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

// ------------------------------------------------------------------
// Intro sequencer (Teil C foundation): walks the real slice order
// M_STARTER -> M_WTHK -> M_GU -> M_VE -> M_NMC from the definition
// XML. It deliberately does NOT invent gameplay: advancing is an
// explicit caller decision (slice finished / NIS skipped), and
// the current objective list per mission comes from
// introObjectives() (WTHK/GU) resp. skookum::missionBindings()
// (VE/NMC). What it fixes: "Neues Spiel" used to jump straight
// into the Vendor Extortion NIS, skipping the whole opening.
struct IntroProgress {
    std::size_t sliceIndex = 0; // into introSlices()
    bool finished = false;      // past M_NMC (open world)
};
const Slice* currentSlice(const IntroProgress& progress);
// Advances one slice; returns false when already finished.
// Crossing into M_VE requires the caller to have recorded the
// intro completion in the story save (kIntroAllDone) -- the
// sequencer only reports the boundary via introMaskFor().
bool advanceSlice(IntroProgress& progress);
// Story-save intro mask implied by having completed every slice
// before `progress` (kIntro*Done bits from StoryMissions.hpp,
// returned as a plain mask to avoid a header cycle).
std::uint32_t introMaskFor(const IntroProgress& progress);
// NIS scenes assigned (inferred) to a slice name: how many, and
// the n-th one (nullptr when out of range).
std::size_t sceneCountForSlice(const char* sliceName);
const NisScene* sceneForSlice(const char* sliceName, std::size_t n);
// Dialogue stream id for a scene name, 0 when none was found in
// SFX.pck (e.g. UNDERCOVER_DOOR) -- callers must not invent one.
std::uint32_t dialogueStreamForScene(const char* sceneName);

// Minimap math in core (Teil C) so SwiftUI and host tests share
// one formula instead of a copied Swift duplicate: world game
// position -> chip-canvas pixel, chip origin for a pixel, and
// blip clamping to the minimap ring.
void worldToMapPixel(float gameX, float gameY, float& outPx,
                     float& outPy);
void chipOriginForPixel(float px, float py, int& outChipX,
                        int& outChipY);
// Clamps a blip offset (points, centre-relative) to ringRadius;
// returns true when the blip sits on the ring edge (off-window).
bool clampBlipOffset(float dx, float dy, float ringRadius,
                     float& outDx, float& outDy);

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
// Per-component status for the dev menu (Teil C): name, status
// bitmask, evidence and gap strings (static storage).
int sdie_intro_status_count();
const char* sdie_intro_status_name(int index);
std::uint32_t sdie_intro_status_flags(int index);
const char* sdie_intro_status_evidence(int index);
const char* sdie_intro_status_gap(int index);
// Slice sequencer bridge: total slices, mission/slice name of a
// slice index, intro mask after completing slices [0, index).
const char* sdie_intro_slice_mission(int sliceIndex);
const char* sdie_intro_slice_name(int sliceIndex);
std::uint32_t sdie_intro_mask_for_slice(int sliceIndex);
// Minimap bridge: out[0..1] = canvas pixel for a game position.
void sdie_minimap_pixel(float gameX, float gameY, float* out);
}
