#pragma once

// GameplayObjects: translator for the original gameplay-object
// sets (chunk type 0xE7F23AEE in Game.big, e.g. entry 4180 with
// 571 sets / 15,197 objects: VEMission, GUMission, NMCMission,
// WTHKMission, ProgressionTriggers_Missions, Locations, ...).
// Verified offline 24.12.2026 against the user's own files:
// every set in entry 4180 parses (offset table -> object
// records), counts match the chunk headers exactly.
//
// Format (extracted fact):
//  - 80-byte resource header, set name at +44, resource id +28.
//  - +88: 5, +92: object count, +96: 144, +100: 44,
//    +120: world bbox (min xyz, max xyz, game space z-up).
//  - Self-relative offset table (base 240, Locations 256):
//    target_i = tablePos_i + u32(tablePos_i), each target is an
//    object record starting with 0x24; records are sorted and
//    tile the rest of the chunk.
//  - Record: 0x24, size, nameHash (symbol hash function still
//    UNKNOWN -- object identity cannot be resolved from the
//    hash alone), flags, property descriptors + values. Some
//    records carry plain strings (character name, behaviour
//    .act, trigger name, corona type); those are the only
//    honest identification source until the hash is cracked.
//  - Transform: many records contain a unit quaternion (xyzw)
//    followed by a world position. The descriptor-level layout
//    varies (inline value vs sub-property-set with strings), so
//    the parser accepts the first candidate that validates:
//    unit quaternion, finite position inside the set bbox
//    (+60 m margin). Logic-only objects have no such candidate
//    and report hasTransform=false instead of a guessed pose.
//    Census entry 4180 (C++ parser, offline harness): 571/571
//    sets parse (12 empty), 15,197 objects, 15,176 with a
//    validated transform candidate (GU 111/111, VE 139/139,
//    NMC 130/130, WTHK 373/373, ProgressionTriggers_Missions
//    42/42, Locations 416/416, EndLocations 169/169).
//
// This module stores no proprietary data; it parses the user's
// chunk bytes at runtime. Status: CONVERTED + host-tested +
// offline-verified on the real entry; NOT yet consumed by the
// app gameplay (no spawn/trigger wiring), NOT device-verified.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace sdie::gameplay {

inline constexpr std::uint32_t kGameplayChunkType = 0xE7F23AEEU;

struct GameplayObject {
    std::size_t index = 0;
    std::size_t recordOffset = 0; // within the chunk
    std::size_t recordSize = 0;
    std::uint32_t nameHash = 0; // symbol hash, function OPEN
    bool hasTransform = false;
    float quat[4] = {0.0F, 0.0F, 0.0F, 1.0F}; // xyzw, game space
    float pos[3] = {0.0F, 0.0F, 0.0F};        // game space, z-up
    // Plain strings inside the record (character/behaviour/
    // trigger/corona names), deduplicated, file order.
    std::vector<std::string> strings;
};

struct GameplaySet {
    bool valid = false;
    std::string error;
    std::string setName;
    std::uint32_t resourceId = 0;
    float bbox[6] = {0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F};
    std::vector<GameplayObject> objects;
    std::size_t transformCount() const;
};

// Parses one whole 0xE7F23AEE chunk (header included) as stored
// in a decompressed Game.big entry. Bounds-checked; malformed
// input yields valid=false with an error string, never a guess.
GameplaySet parseGameplayChunk(const std::uint8_t* chunk,
                               std::size_t chunkSize);

// First object whose record strings contain `text` exactly, or
// nullptr. This is identification by in-record string, the only
// honest name resolution while the symbol hash is unknown.
const GameplayObject* findObjectByString(const GameplaySet& set,
                                         const char* text);

} // namespace sdie::gameplay

extern "C" {
// Swift bridge (diagnostic/linkage): object count of a gameplay
// chunk, or -1 when it does not parse; transform-candidate count
// likewise. Parsing the user's bytes does not by itself wire
// spawns/triggers into gameplay.
int sdie_gameplay_object_count(const std::uint8_t* chunk,
                               std::size_t chunkSize);
int sdie_gameplay_transform_count(const std::uint8_t* chunk,
                                  std::size_t chunkSize);
}
