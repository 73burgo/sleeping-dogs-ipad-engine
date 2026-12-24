#pragma once

// VehicleData: converter for the original vehicle property sets
// in Global.big entry 421 (the user's own files; nothing
// proprietary is committed, this parses at runtime / in offline
// probes). FINAL RESET rule: original data -> native runtime
// only. Where a field's semantics are not proven, it is exposed
// raw and marked, never silently turned into invented content.
//
// Verified offline on the real entry (24.12.2026, probe in /tmp,
// payload 3,829,360 bytes): 4,821 property-set chunks of type
// 0x5B9BF81E walk cleanly to the payload end; every chunk name
// is stored in a 36-byte field at +44 (e.g.
// "default-vehiclespawnset-np_comm_day"), the set hash at +28
// is unique per chunk.
//   - 181 "Vehicles-*Propert*" sets (non-audio; the 36-byte
//     name field truncates long names at 35 chars, so older
//     counts of 165 missed the truncated ones): 129 car sets
//     with a 528-byte value array (type word 4 at +144, size at
//     +148, floats at +152), 29 bike sets (type 2, 604 bytes),
//     16 boat sets (type 0, 224 bytes), 7 Generic/Base/misc
//     schema sets without a value array. 105 are AI variants
//     (Vehicles-AI_*), 24 of those race variants. All 129 car
//     sets convert to handling values.
//   - 47 "default-vehiclespawnset-*" sets (46 + manifest): the
//     manifest lists the other sets; each set carries a vehicle
//     list (physical-vehicle hashes + integer weights, 316
//     entries total, all resolve) and optionally special
//     entries (vehicle hash + float, 26 total). Which spawnset
//     applies to which district/time is NOT decoded yet: the
//     name encodes district/day-night (np_comm_day etc.) but no
//     zone reference was found in entry 421 or the RoadNetwork
//     chunk, so callers must not invent a mapping.
//   - 342 "object-physical-vehicle-*" objects: 164 reference an
//     AI property set, 191 a player property set (hash
//     references inside the chunk), 339 carry a mesh-name
//     string. This is the original link spawnset -> vehicle ->
//     handling/mesh.
//
// Handling field semantics ([0] mass, [3] top speed km/h, ...)
// remain identified by magnitude/cross-vehicle pattern, not by
// name (property names are not stored); see VehiclePhysics.hpp.
// The converter therefore returns the raw value array plus the
// identified fields, and the physics layer decides what it can
// honestly use.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "sdie/VehiclePhysics.hpp"

namespace sdie::vehicledata {

enum class SetKind {
    Other,
    VehicleProperties, // Vehicles-*Properties (non-audio)
    VehicleAudio,      // Vehicles-Audio-*
    SpawnSet,          // default-vehiclespawnset-*
    PhysicalVehicle,   // object-physical-vehicle-*
};

struct SpawnEntry {
    std::uint32_t vehicleHash = 0;
    std::string vehicleName; // physical-vehicle set name
    int weight = 0;          // original integer weight
};

struct SpawnSpecial {
    std::uint32_t vehicleHash = 0;
    std::string vehicleName;
    float value = 0.0f; // semantics unproven (5.0 / 90.0 seen)
};

struct PropertySet {
    std::string name; // as stored (36-byte field at +44)
    std::uint32_t hash = 0;
    SetKind kind = SetKind::Other;
    // VehicleProperties only: type word at +144 (4 car, 2 bike,
    // 0 boat/misc) and the raw float value array at +152.
    int valueType = -1;
    std::vector<float> values;
    // SpawnSet only.
    std::vector<SpawnEntry> spawnEntries;
    std::vector<SpawnSpecial> spawnSpecials;
    // PhysicalVehicle only: referenced property-set hashes
    // (AI variant and player variant, 0 when absent) and the
    // first mesh-name-like string found in the chunk.
    std::uint32_t aiPropertiesHash = 0;
    std::uint32_t playerPropertiesHash = 0;
    std::string meshName;
};

struct Database {
    std::vector<PropertySet> sets;
    int vehiclePropertySets = 0;
    int aiPropertySets = 0;
    int spawnSets = 0;
    int physicalVehicles = 0;

    const PropertySet* byHash(std::uint32_t hash) const;
    const PropertySet* byName(const std::string& name) const;
};

// Parse a decompressed Global.big entry 421 payload. Returns
// false when the chunk walk does not cover the payload (wrong
// entry / truncated data): the caller must then keep vehicle
// systems that depend on this data inert, not fall back to
// invented values.
bool parsePropertySets(const std::uint8_t* data, std::size_t size,
                       Database& out);

// Identified handling fields from a car/bike value array.
// Returns false when the array is too short or a field is
// non-finite/out of the range seen in the real data.
bool handlingFromValues(const std::vector<float>& values,
                        vehicle::HandlingSource& out);

// Deterministic weighted pick from a spawnset: sequenceIndex
// walks the original weight distribution without randomness
// (entry i is chosen for a contiguous block of indices
// proportional to its weight, cycling). Returns nullptr for an
// empty set. Original spawn *timing/placement* rules are not
// decoded; this only converts the original composition.
const SpawnEntry* pickSpawnEntry(const PropertySet& spawnSet,
                                 std::uint64_t sequenceIndex);

// Database loaded through the C bridge (nullptr when entry 421
// was not extracted: dependent systems stay inert).
const Database* loadedDatabase();

} // namespace sdie::vehicledata

extern "C" {
// Stateful bridge for Swift (same style as RoadNetwork).
// Load the decompressed Global.big entry 421 payload once.
// Returns the number of vehicle property sets, or -1.
int sdie_vehicledata_load(const std::uint8_t* payload,
                          std::size_t size);
// Counts for diagnostics: out = [sets, vehicleProps, aiProps,
// spawnSets, physicalVehicles]. Returns 1 when loaded.
int sdie_vehicledata_counts(int* out);
}
