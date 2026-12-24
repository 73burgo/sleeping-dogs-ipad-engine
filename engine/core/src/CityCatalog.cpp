#include "sdie/CityCatalog.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <utility>

namespace sdie {
namespace {
constexpr std::uint32_t kSceneType = 0x7480E00Bu;
constexpr std::uint32_t kMeshInfoType = 0x6DF963B3u;
constexpr std::uint32_t kTextureType = 0xCDBFA090u;
constexpr std::uint32_t kTempType = 0x5E73CDD7u;

std::uint32_t u32(const std::uint8_t* p) {
    return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) |
           (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
}
float f32(const std::uint8_t* p) {
    const std::uint32_t bits = u32(p);
    float value = 0;
    std::memcpy(&value, &bits, 4);
    return value;
}
bool rangeOk(std::size_t offset, std::size_t length, std::size_t limit) {
    return offset <= limit && length <= limit - offset;
}
std::string fixedName(const std::uint8_t* p, std::size_t capacity) {
    std::size_t length = 0;
    while (length < capacity && p[length] != 0) ++length;
    return std::string(reinterpret_cast<const char*>(p), length);
}
bool sentinelBBox(const std::array<float, 6>& bbox) {
    return bbox[3] - bbox[0] > 10000.0F || bbox[4] - bbox[1] > 10000.0F ||
           !std::isfinite(bbox[0]) || !std::isfinite(bbox[1]) ||
           !std::isfinite(bbox[3]) || !std::isfinite(bbox[4]);
}
float bboxDistance(const std::array<float, 6>& bbox, float x, float y) {
    const float dx = std::max({bbox[0] - x, 0.0F, x - bbox[3]});
    const float dy = std::max({bbox[1] - y, 0.0F, y - bbox[4]});
    return std::sqrt(dx * dx + dy * dy);
}
} // namespace

CatalogEntry parseCatalogEntry(const std::uint8_t* perm, std::size_t permSize,
                               int entryIndex) {
    CatalogEntry out;
    if (!perm || permSize < 16 || u32(perm) == kTempType) return out;
    std::size_t offset = 0;
    while (offset + 16 <= permSize) {
        const std::uint32_t type = u32(perm + offset);
        const std::uint32_t size1 = u32(perm + offset + 4);
        const std::uint32_t fourth = u32(perm + offset + 12);
        const std::size_t total = 16 + std::size_t(size1);
        if (size1 < 64 || !rangeOk(offset, total, permSize)) break;
        std::size_t resourceBase = offset + 16;
        if (fourth > 0 && fourth + 64 <= size1) resourceBase += fourth;
        std::uint32_t resourceId = 0;
        std::string name;
        if (rangeOk(resourceBase, 64, offset + total)) {
            resourceId = u32(perm + resourceBase + 12);
            name = fixedName(perm + resourceBase + 28, 36);
        }
        if (type == kMeshInfoType && resourceId != 0) {
            out.meshIds.push_back(resourceId);
        } else if (type == kTextureType && resourceId != 0) {
            out.textureIds.push_back(resourceId);
            if (!name.empty())
                out.textureNames.emplace_back(resourceId, name);
        } else if (type == kSceneType && total >= 192) {
            const std::uint8_t* chunk = perm + offset;
            const std::uint32_t w0 = u32(chunk + 80);
            const std::size_t refCount = w0 & 0xFFFFu;
            const std::size_t refsStart = std::size_t(u32(chunk + 88)) + 104;
            if (refCount <= 8192 &&
                rangeOk(refsStart, refCount * 112, total)) {
                CatalogScene scene;
                scene.name = std::move(name);
                scene.resourceId = resourceId;
                scene.entryIndex = entryIndex;
                for (int axis = 0; axis < 6; ++axis)
                    scene.worldBBox[std::size_t(axis)] =
                        f32(chunk + 112 + axis * 4);
                scene.instanceCount = w0 >> 16;
                scene.refModelIds.reserve(refCount);
                for (std::size_t i = 0; i < refCount; ++i)
                    scene.refModelIds.push_back(
                        u32(chunk + refsStart + i * 112 + 12));
                out.scenes.push_back(std::move(scene));
            }
        }
        offset += total;
    }
    return out;
}

std::vector<std::uint8_t> serializeCatalogEntry(const CatalogEntry& entry) {
    std::vector<std::uint8_t> blob;
    auto put32 = [&](std::uint32_t value) {
        for (int i = 0; i < 4; ++i)
            blob.push_back(static_cast<std::uint8_t>(value >> (i * 8)));
    };
    auto putF32 = [&](float value) {
        std::uint32_t bits = 0;
        std::memcpy(&bits, &value, 4);
        put32(bits);
    };
    put32(0x54434453u); // 'SDCT'
    put32(static_cast<std::uint32_t>(entry.scenes.size()));
    put32(static_cast<std::uint32_t>(entry.meshIds.size()));
    put32(static_cast<std::uint32_t>(entry.textureIds.size()));
    for (const auto& scene : entry.scenes) {
        put32(static_cast<std::uint32_t>(scene.name.size()));
        blob.insert(blob.end(), scene.name.begin(), scene.name.end());
        put32(scene.resourceId);
        put32(static_cast<std::uint32_t>(scene.entryIndex));
        for (float value : scene.worldBBox) putF32(value);
        put32(scene.instanceCount);
        put32(static_cast<std::uint32_t>(scene.refModelIds.size()));
        for (std::uint32_t id : scene.refModelIds) put32(id);
    }
    for (std::uint32_t id : entry.meshIds) put32(id);
    for (std::uint32_t id : entry.textureIds) put32(id);
    put32(static_cast<std::uint32_t>(entry.textureNames.size()));
    for (const auto& [id, name] : entry.textureNames) {
        put32(id);
        put32(static_cast<std::uint32_t>(name.size()));
        blob.insert(blob.end(), name.begin(), name.end());
    }
    return blob;
}

EntryStreamingPlan planEntryStreaming(
    const std::vector<CatalogScene>& catalog,
    const std::unordered_map<std::uint32_t, int>& meshEntryById,
    const std::vector<bool>& wasActive,
    const std::unordered_set<int>& residentEntries,
    float playerX, float playerY, const EntryStreamingBudget& budget) {
    EntryStreamingPlan plan;
    plan.lod.assign(catalog.size(), LevelOfDetail::Culled);
    // Sanitise radii/caps: NaN or negative values must not turn
    // into "prefetch/evict everything" (all comparisons false).
    EntryStreamingBudget clean = budget;
    auto radius = [](float value, float fallback) {
        return std::isfinite(value) ? std::max(value, 0.0F) : fallback;
    };
    clean.prefetchRadius = radius(budget.prefetchRadius, 0.0F);
    clean.evictRadius =
        std::max(radius(budget.evictRadius, clean.prefetchRadius),
                 clean.prefetchRadius);
    clean.maxResidentEntries = clean.maxResidentEntries;
    clean.maxLoadsPerPlan = std::max(budget.maxLoadsPerPlan, 0);
    // Day/night/festival variants of one placement set
    // (NP_NIGHTMARKET_04 + __NIGHT + __FESTIVAL, verified offline
    // on Game.big): streaming all of them double-places props and
    // ate 12 of 28 active-scene slots / 14,674 instances at the
    // Night Market spawn, starving real neighbouring cells. A
    // variant whose base scene exists never activates or
    // prefetches; night lighting comes from the emissive-sign
    // shader path on the base placement.
    std::unordered_set<std::string> baseNames;
    for (const auto& scene : catalog) {
        const std::string& name = scene.name;
        auto endsWith = [&name](const char* suffix) {
            const std::size_t n = std::strlen(suffix);
            return name.size() >= n &&
                   name.compare(name.size() - n, n, suffix) == 0;
        };
        if (!endsWith("__NIGHT") && !endsWith("__FESTIVAL"))
            baseNames.insert(name);
    }
    auto isVariant = [&baseNames](const std::string& name) {
        for (const char* suffix : {"__NIGHT", "__FESTIVAL"}) {
            const std::size_t n = std::strlen(suffix);
            if (name.size() > n &&
                name.compare(name.size() - n, n, suffix) == 0 &&
                baseNames.count(name.substr(0, name.size() - n)))
                return true;
        }
        return false;
    };
    std::vector<SceneCell> cells(catalog.size());
    std::vector<float> distances(catalog.size(), 0.0F);
    for (std::size_t i = 0; i < catalog.size(); ++i) {
        cells[i].entryIndex = catalog[i].entryIndex;
        for (int k = 0; k < 6; ++k)
            cells[i].bbox[k] = catalog[i].worldBBox[std::size_t(k)];
        cells[i].instanceCount =
            static_cast<int>(catalog[i].instanceCount);
        if (catalog[i].variantOfBase || isVariant(catalog[i].name)) {
            // Park the bbox far away: planner culls it, prefetch
            // skips it, residency evicts its entries.
            for (int k = 0; k < 6; ++k) cells[i].bbox[k] = 1.0e7F;
            distances[i] = std::numeric_limits<float>::max();
        } else {
            distances[i] = sentinelBBox(catalog[i].worldBBox)
                ? std::numeric_limits<float>::max()
                : bboxDistance(catalog[i].worldBBox, playerX, playerY);
        }
    }
    const StreamingPlan scenePlan =
        planSceneStreaming(cells, wasActive, playerX, playerY,
                           clean.scenes);
    plan.activeScenes = scenePlan.activeScenes;
    plan.activeInstances = scenePlan.activeInstances;
    for (std::size_t i = 0; i < catalog.size(); ++i)
        plan.lod[i] = scenePlan.entries[i].lod;

    // Needed entries with the distance of their nearest referencing
    // scene, so decode order and residency priority follow the
    // player. Prefetch cells are not rendered yet; their entries
    // decode ahead so arrival is seamless.
    std::unordered_map<int, float> neededDistance;
    std::unordered_set<int> activeEntries;
    auto noteEntry = [&](int entry, float distance, bool active) {
        if (entry < 0) return;
        const auto it = neededDistance.find(entry);
        if (it == neededDistance.end() || distance < it->second)
            neededDistance[entry] = distance;
        if (active) activeEntries.insert(entry);
    };
    for (std::size_t i = 0; i < catalog.size(); ++i) {
        const float distance = distances[i];
        if (distance > clean.evictRadius) continue;
        const bool active =
            plan.lod[i] != LevelOfDetail::Culled;
        noteEntry(catalog[i].entryIndex, distance, active);
        for (std::uint32_t modelId : catalog[i].refModelIds) {
            const auto it = meshEntryById.find(modelId);
            if (it != meshEntryById.end())
                noteEntry(it->second, distance, active);
        }
    }
    // Hysteresis: new entries load inside the prefetch radius,
    // resident entries stay until the evict radius, so walking a
    // cell boundary does not thrash decode/evict.
    std::vector<std::pair<float, int>> needed;
    needed.reserve(neededDistance.size());
    for (const auto& [entry, distance] : neededDistance)
        if (distance <= clean.prefetchRadius ||
            residentEntries.count(entry))
            needed.emplace_back(distance, entry);
    // Active-cell entries first (ground/scene Wei stands on),
    // then nearest prefetch. Load order follows this too, so a
    // plan never spends its decode slice on far prefetch while
    // the street under Wei is still missing.
    std::sort(needed.begin(), needed.end(),
              [&activeEntries](const auto& a, const auto& b) {
                  const bool aActive = activeEntries.count(a.second);
                  const bool bActive = activeEntries.count(b.second);
                  if (aActive != bActive) return aActive;
                  return a < b;
              });
    // Residency cap bounds prefetch only: truncating an active
    // entry evicted the scene/meshes under Wei and the drain
    // loop then reloaded them (hole + thrash). Active entries
    // always stay needed, even past the cap.
    const std::size_t cap = std::max<std::size_t>(
        static_cast<std::size_t>(clean.maxResidentEntries),
        activeEntries.size());
    if (needed.size() > cap) needed.resize(cap);
    std::unordered_set<int> neededSet;
    for (const auto& [distance, entry] : needed) {
        (void)distance;
        neededSet.insert(entry);
        plan.neededEntries.push_back(entry);
        if (!residentEntries.count(entry) &&
            static_cast<int>(plan.loadEntries.size()) <
                clean.maxLoadsPerPlan)
            plan.loadEntries.push_back(entry);
    }
    for (int entry : residentEntries)
        if (!neededSet.count(entry)) plan.unloadEntries.push_back(entry);
    std::sort(plan.unloadEntries.begin(), plan.unloadEntries.end());
    return plan;
}
} // namespace sdie

extern "C" int sdie_parse_catalog_entry(const std::uint8_t* perm,
                                        std::size_t permSize,
                                        int entryIndex,
                                        std::uint8_t* output,
                                        std::size_t outputCapacity,
                                        std::size_t* outputSize) {
    if (!perm) return 0;
    const auto blob = sdie::serializeCatalogEntry(
        sdie::parseCatalogEntry(perm, permSize, entryIndex));
    if (outputSize) *outputSize = blob.size();
    if (!output) return 1;
    if (outputCapacity < blob.size()) return 0;
    std::memcpy(output, blob.data(), blob.size());
    return 1;
}

extern "C" int sdie_plan_entry_streaming(
    const int* sceneEntries, const float* sceneBBoxes,
    const int* sceneInstanceCounts, const int* refOffsets,
    const std::uint32_t* refModelIds, int sceneCount,
    const std::uint32_t* meshIds, const int* meshEntries, int meshIdCount,
    const std::uint8_t* wasActive, const std::uint8_t* sceneIsVariant,
    const int* residentEntries,
    int residentCount, float playerX, float playerY,
    std::uint8_t* lodOut, int* loadOut, int* loadCount,
    int* unloadOut, int* unloadCount) {
    if (sceneCount < 0 || meshIdCount < 0 || residentCount < 0 ||
        !lodOut || !loadOut || !loadCount || !unloadOut || !unloadCount ||
        (sceneCount > 0 && (!sceneEntries || !sceneBBoxes ||
                            !sceneInstanceCounts || !refOffsets ||
                            !wasActive || !sceneIsVariant)) ||
        (meshIdCount > 0 && (!meshIds || !meshEntries)) ||
        (residentCount > 0 && !residentEntries))
        return -1;
    *loadCount = 0;
    *unloadCount = 0;
    std::vector<sdie::CatalogScene> catalog(
        static_cast<std::size_t>(sceneCount));
    std::vector<bool> was(static_cast<std::size_t>(sceneCount));
    for (int i = 0; i < sceneCount; ++i) {
        const auto u = static_cast<std::size_t>(i);
        catalog[u].entryIndex = sceneEntries[i];
        for (int k = 0; k < 6; ++k)
            catalog[u].worldBBox[std::size_t(k)] =
                sceneBBoxes[u * 6 + static_cast<std::size_t>(k)];
        catalog[u].instanceCount =
            static_cast<std::uint32_t>(std::max(sceneInstanceCounts[i], 0));
        was[u] = wasActive[i] != 0;
        catalog[u].variantOfBase = sceneIsVariant[i] != 0;
        const int begin = refOffsets[i];
        const int end = refOffsets[i + 1];
        if (begin < 0 || end < begin) return -1;
        if (end > begin) {
            // Non-empty refs without a buffer used to be silently
            // dropped (scene streamed without its meshes).
            if (!refModelIds) return -1;
            catalog[u].refModelIds.assign(refModelIds + begin,
                                         refModelIds + end);
        }
    }
    std::unordered_map<std::uint32_t, int> meshEntryById;
    meshEntryById.reserve(static_cast<std::size_t>(meshIdCount) * 2);
    for (int i = 0; i < meshIdCount; ++i)
        meshEntryById.emplace(meshIds[i], meshEntries[i]);
    std::unordered_set<int> resident;
    for (int i = 0; i < residentCount; ++i)
        resident.insert(residentEntries[i]);
    const auto plan = sdie::planEntryStreaming(catalog, meshEntryById, was,
                                               resident, playerX, playerY);
    for (int i = 0; i < sceneCount; ++i)
        lodOut[i] = static_cast<std::uint8_t>(
            plan.lod[static_cast<std::size_t>(i)]);
    *loadCount = static_cast<int>(plan.loadEntries.size());
    for (int i = 0; i < *loadCount; ++i) loadOut[i] = plan.loadEntries[std::size_t(i)];
    *unloadCount = static_cast<int>(plan.unloadEntries.size());
    for (int i = 0; i < *unloadCount; ++i)
        unloadOut[i] = plan.unloadEntries[std::size_t(i)];
    return plan.activeScenes;
}
