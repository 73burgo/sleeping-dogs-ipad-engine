#include "sdie/VehicleData.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <unordered_map>

namespace sdie::vehicledata {
namespace {

constexpr std::uint32_t kPropertySetType = 0x5B9BF81EU;

std::uint32_t read32(const std::uint8_t* d, std::size_t off) {
    std::uint32_t v = 0;
    std::memcpy(&v, d + off, 4);
    return v;
}

float readF32(const std::uint8_t* d, std::size_t off) {
    float v = 0.0f;
    std::memcpy(&v, d + off, 4);
    return v;
}

bool startsWith(const std::string& s, const char* prefix) {
    return s.rfind(prefix, 0) == 0;
}

SetKind classify(const std::string& name) {
    if (startsWith(name, "default-vehiclespawnset-")) {
        return SetKind::SpawnSet;
    }
    if (startsWith(name, "object-physical-vehicle-")) {
        return SetKind::PhysicalVehicle;
    }
    if (startsWith(name, "Vehicles-Audio-")) {
        return SetKind::VehicleAudio;
    }
    // "Propert" not "Properties": the 36-byte name field
    // truncates long set names (35 usable chars), e.g.
    // "Vehicles-AI_Thug_RidgeSportProperti".
    if (startsWith(name, "Vehicles-") &&
        name.find("Propert") != std::string::npos) {
        return SetKind::VehicleProperties;
    }
    return SetKind::Other;
}

} // namespace

const PropertySet* Database::byHash(std::uint32_t hash) const {
    for (const PropertySet& set : sets) {
        if (set.hash == hash) return &set;
    }
    return nullptr;
}

const PropertySet* Database::byName(const std::string& name) const {
    for (const PropertySet& set : sets) {
        if (set.name == name) return &set;
    }
    return nullptr;
}

bool parsePropertySets(const std::uint8_t* data, std::size_t size,
                       Database& out) {
    out = Database{};
    if (data == nullptr || size < 80) return false;
    // First pass: chunk walk. Chunk = 16-byte header (type,
    // size, size, 0) + resource; name at +44 (32 bytes), set
    // hash at +28. The walk must cover the payload exactly,
    // as verified on the real entry; anything else is not
    // entry 421 and must not be guessed at.
    struct RawChunk {
        std::size_t off;
        std::size_t total;
    };
    std::vector<RawChunk> raw;
    std::size_t off = 0;
    while (off + 80 <= size) {
        if (read32(data, off) != kPropertySetType) return false;
        const std::uint32_t body = read32(data, off + 4);
        const std::size_t total = 16 + static_cast<std::size_t>(body);
        if (body <= 64 || off + total > size) return false;
        raw.push_back({off, total});
        off += total;
    }
    if (off != size || raw.empty()) return false;

    out.sets.reserve(raw.size());
    std::unordered_map<std::uint32_t, std::size_t> indexByHash;
    for (const RawChunk& chunk : raw) {
        PropertySet set;
        const char* namePtr =
            reinterpret_cast<const char*>(data + chunk.off + 44);
        std::size_t nameLen = 0;
        while (nameLen < 36 && namePtr[nameLen] != '\0') ++nameLen;
        set.name.assign(namePtr, nameLen);
        set.hash = read32(data, chunk.off + 28);
        set.kind = classify(set.name);
        indexByHash[set.hash] = out.sets.size();
        out.sets.push_back(std::move(set));
    }

    auto resolveName = [&](std::uint32_t hash) -> std::string {
        const auto it = indexByHash.find(hash);
        return it == indexByHash.end()
                   ? std::string()
                   : out.sets[it->second].name;
    };

    for (std::size_t i = 0; i < raw.size(); ++i) {
        const RawChunk& chunk = raw[i];
        PropertySet& set = out.sets[i];
        const std::uint8_t* d = data + chunk.off;
        switch (set.kind) {
        case SetKind::VehicleProperties: {
            ++out.vehiclePropertySets;
            if (startsWith(set.name, "Vehicles-AI_")) {
                ++out.aiPropertySets;
            }
            if (chunk.total > 152) {
                const int type = static_cast<int>(read32(d, 144));
                const std::uint32_t bytes = read32(d, 148);
                // Car 528 / bike 604 / boat 224 in the real
                // data; accept any sane array that fits.
                if ((type == 0 || type == 2 || type == 4) &&
                    bytes >= 16 && bytes % 4 == 0 &&
                    152 + bytes <= chunk.total) {
                    set.valueType = type;
                    set.values.reserve(bytes / 4);
                    for (std::uint32_t b = 0; b < bytes; b += 4) {
                        set.values.push_back(readF32(d, 152 + b));
                    }
                }
            }
            break;
        }
        case SetKind::SpawnSet: {
            ++out.spawnSets;
            if (set.name.find("manifest") != std::string::npos) {
                break; // lists the other sets, no vehicles
            }
            // Descriptor length at +88; the vehicle-array header
            // inside it carries the pattern [22, 4, 1, count]
            // (verified on all 46 real sets). Hashes follow at
            // descriptorEnd + 48, integer weights after the
            // hashes, 16-byte aligned.
            const std::size_t descEnd = 88 + read32(d, 88);
            std::uint32_t count = 0;
            for (std::size_t at = 88; at + 16 <= descEnd + 48 &&
                                      at + 16 <= chunk.total;
                 at += 4) {
                if (read32(d, at) == 22 && read32(d, at + 4) == 4 &&
                    read32(d, at + 8) == 1) {
                    count = read32(d, at + 12);
                    break;
                }
            }
            const std::size_t hashes = descEnd + 48;
            std::size_t weights = hashes + 4 * count;
            weights = (weights + 15) & ~std::size_t(15);
            if (count == 0 || count > 64 ||
                weights + 4 * count > chunk.total) {
                break;
            }
            bool resolved = true;
            for (std::uint32_t k = 0; k < count; ++k) {
                SpawnEntry entry;
                entry.vehicleHash = read32(d, hashes + 4 * k);
                entry.vehicleName = resolveName(entry.vehicleHash);
                entry.weight =
                    static_cast<int>(read32(d, weights + 4 * k));
                if (entry.vehicleName.empty() || entry.weight < 0) {
                    resolved = false;
                    break;
                }
                set.spawnEntries.push_back(std::move(entry));
            }
            if (!resolved) {
                set.spawnEntries.clear();
                break;
            }
            // Optional special entries after the weights: a
            // second header [40, 26, 4, 1, count], then 80-byte
            // blocks with the vehicle hash at +120 from the
            // header start and a float at +128 (verified: 26
            // specials across the real sets, all resolve).
            const std::size_t after = weights + 4 * count;
            if (after + 20 <= chunk.total &&
                read32(d, after + 8) == 4 &&
                read32(d, after + 12) == 1) {
                const std::uint32_t specials = read32(d, after + 16);
                if (specials > 0 && specials <= 16) {
                    for (std::uint32_t k = 0; k < specials; ++k) {
                        const std::size_t hashAt =
                            after + 120 + 80 * k;
                        if (hashAt + 12 > chunk.total) break;
                        SpawnSpecial special;
                        special.vehicleHash = read32(d, hashAt);
                        special.vehicleName =
                            resolveName(special.vehicleHash);
                        special.value = readF32(d, hashAt + 8);
                        if (!special.vehicleName.empty() &&
                            std::isfinite(special.value)) {
                            set.spawnSpecials.push_back(
                                std::move(special));
                        }
                    }
                }
            }
            break;
        }
        case SetKind::PhysicalVehicle: {
            ++out.physicalVehicles;
            // Property-set references are plain hash words in
            // the chunk (AI set and/or player set).
            for (std::size_t at = 80; at + 4 <= chunk.total;
                 at += 4) {
                const std::uint32_t word = read32(d, at);
                const auto it = indexByHash.find(word);
                if (it == indexByHash.end()) continue;
                const PropertySet& target = out.sets[it->second];
                if (target.kind != SetKind::VehicleProperties) {
                    continue;
                }
                if (startsWith(target.name, "Vehicles-AI_")) {
                    if (set.aiPropertiesHash == 0) {
                        set.aiPropertiesHash = word;
                    }
                } else if (set.playerPropertiesHash == 0) {
                    set.playerPropertiesHash = word;
                }
            }
            // First mesh-name-like string (printable, >= 5
            // chars, contains a digit or underscore as vehicle
            // mesh names do); the set's own name field is
            // before +80 and excluded.
            for (std::size_t at = 80; at < chunk.total;) {
                const std::uint8_t c = d[at];
                if (c >= 32 && c < 127) {
                    std::size_t end = at;
                    while (end < chunk.total && d[end] >= 32 &&
                           d[end] < 127) {
                        ++end;
                    }
                    if (end - at >= 5 && set.meshName.empty()) {
                        set.meshName.assign(
                            reinterpret_cast<const char*>(d + at),
                            end - at);
                    }
                    at = end;
                } else {
                    ++at;
                }
            }
            break;
        }
        default:
            break;
        }
    }
    return out.vehiclePropertySets > 0;
}

bool handlingFromValues(const std::vector<float>& values,
                        vehicle::HandlingSource& out) {
    // Field indices identified by magnitude/pattern (see
    // VehiclePhysics.hpp); ranges are the min/max seen across
    // the 129 real car sets, widened slightly. A set outside
    // them is not converted rather than clamped into fiction.
    if (values.size() < 112) return false;
    auto field = [&](std::size_t index, float low, float high,
                     float& target) {
        const float v = values[index];
        if (!std::isfinite(v) || v < low || v > high) return false;
        target = v;
        return true;
    };
    vehicle::HandlingSource result{};
    float front = 0.0f;
    float rear = 0.0f;
    if (!field(0, 100.0f, 40000.0f, result.massKg) ||
        !field(3, 30.0f, 260.0f, result.topSpeedKmh) ||
        !field(15, 0.0f, 260.0f, result.powerIndex) ||
        !field(20, 0.0f, 12000.0f, result.engineTorqueNm) ||
        !field(58, 0.5f, 6.0f, front) ||
        !field(59, 0.5f, 6.0f, rear) ||
        !field(66, 0.05f, 1.0f, result.steerSensitivity) ||
        !field(68, 0.1f, 1.2f, result.maxSteerAngleRad) ||
        !field(105, 0.0f, 40000.0f, result.brakeTorqueFrontNm) ||
        !field(106, 0.0f, 40000.0f, result.brakeTorqueRearNm) ||
        !field(111, 0.5f, 2.5f, result.tyreFriction)) {
        return false;
    }
    result.wheelBaseM = front + rear;
    if (result.wheelBaseM < 1.0f || result.wheelBaseM > 12.0f) {
        return false;
    }
    out = result;
    return true;
}

const SpawnEntry* pickSpawnEntry(const PropertySet& spawnSet,
                                 std::uint64_t sequenceIndex) {
    std::uint64_t totalWeight = 0;
    for (const SpawnEntry& entry : spawnSet.spawnEntries) {
        if (entry.weight > 0) {
            totalWeight += static_cast<std::uint64_t>(entry.weight);
        }
    }
    if (totalWeight == 0) return nullptr;
    std::uint64_t slot = sequenceIndex % totalWeight;
    for (const SpawnEntry& entry : spawnSet.spawnEntries) {
        if (entry.weight <= 0) continue;
        if (slot < static_cast<std::uint64_t>(entry.weight)) {
            return &entry;
        }
        slot -= static_cast<std::uint64_t>(entry.weight);
    }
    return nullptr;
}

} // namespace sdie::vehicledata

namespace {
sdie::vehicledata::Database gDatabase;
bool gLoaded = false;
} // namespace

namespace sdie::vehicledata {
const Database* loadedDatabase() {
    return gLoaded ? &gDatabase : nullptr;
}
} // namespace sdie::vehicledata

extern "C" int sdie_vehicledata_load(const std::uint8_t* payload,
                                     std::size_t size) {
    gLoaded =
        sdie::vehicledata::parsePropertySets(payload, size, gDatabase);
    return gLoaded ? gDatabase.vehiclePropertySets : -1;
}

extern "C" int sdie_vehicledata_counts(int* out) {
    if (!gLoaded || out == nullptr) return 0;
    out[0] = static_cast<int>(gDatabase.sets.size());
    out[1] = gDatabase.vehiclePropertySets;
    out[2] = gDatabase.aiPropertySets;
    out[3] = gDatabase.spawnSets;
    out[4] = gDatabase.physicalVehicles;
    return 1;
}
