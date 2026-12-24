#include "sdie/ChunkTree.hpp"
#include "sdie/Collision.hpp"
#include "sdie/CombatAI.hpp"
#include "sdie/Crowd.hpp"
#include "sdie/CityCatalog.hpp"
#include "sdie/DdsDecode.hpp"
#include "sdie/DynamicResolution.hpp"
#include "sdie/EngineInfo.hpp"
#include "sdie/FrameStats.hpp"
#include "sdie/GameDataInventory.hpp"
#include "sdie/HavokAnim.hpp"
#include "sdie/Math.hpp"
#include "sdie/PermTemp.hpp"
#include "sdie/SceneChunk.hpp"
#include "sdie/DdsDecode.hpp"
#include "sdie/Qcmp.hpp"
#include "sdie/ResourceSignature.hpp"
#include "sdie/RoadNetwork.hpp"
#include "sdie/StoryMissions.hpp"
#include "sdie/WorldStreaming.hpp"
#include "sdie/WwiseHirc.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <iostream>
#include <string_view>

namespace {

bool nearlyEqual(double left, double right, double epsilon = 0.0001) {
    return std::abs(left - right) <= epsilon;
}

bool check(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        return false;
    }
    return true;
}


// Builds a synthetic QCMP entry. `bigEndian` selects the stored "QCMP"
// magic with big-endian fields; otherwise stored "PMC Q" (little-endian
// 0x51434D50) with little-endian fields.
std::vector<std::uint8_t> makeQcmp(const std::vector<std::uint8_t>& stream,
                                   std::int64_t uncompressedSize,
                                   bool bigEndian = true,
                                   std::uint16_t type = 1,
                                   std::uint16_t version = 1,
                                   std::uint32_t dataOffset = 64) {
    std::vector<std::uint8_t> entry(64, 0);
    const char* magic = bigEndian ? "QCMP" : "PMCQ";
    std::copy(magic, magic + 4, entry.begin());
    auto put16 = [&](std::size_t offset, std::uint16_t value) {
        if (bigEndian) {
            entry[offset] = static_cast<std::uint8_t>(value >> 8);
            entry[offset + 1] = static_cast<std::uint8_t>(value);
        } else {
            entry[offset] = static_cast<std::uint8_t>(value);
            entry[offset + 1] = static_cast<std::uint8_t>(value >> 8);
        }
    };
    auto put32 = [&](std::size_t offset, std::uint32_t value) {
        for (int index = 0; index < 4; ++index) {
            const int shift = bigEndian ? (3 - index) * 8 : index * 8;
            entry[offset + static_cast<std::size_t>(index)] =
                static_cast<std::uint8_t>(value >> shift);
        }
    };
    auto put64 = [&](std::size_t offset, std::uint64_t value) {
        for (int index = 0; index < 8; ++index) {
            const int shift = bigEndian ? (7 - index) * 8 : index * 8;
            entry[offset + static_cast<std::size_t>(index)] =
                static_cast<std::uint8_t>(value >> shift);
        }
    };
    put16(4, type);
    put16(6, version);
    put32(8, dataOffset);
    put32(12, 0);
    put64(16, static_cast<std::uint64_t>(64 + stream.size()));
    put64(24, static_cast<std::uint64_t>(uncompressedSize));
    put64(32, 0x1122334455667788ULL);
    entry.insert(entry.end(), stream.begin(), stream.end());
    return entry;
}

std::string asString(const std::vector<std::uint8_t>& bytes) {
    return {bytes.begin(), bytes.end()};
}


// --- Chunk tree fixtures (synthetic; no game data) ---
void appendLe32(std::vector<std::uint8_t>& bytes, std::uint32_t value) {
    for (int index = 0; index < 4; ++index) {
        bytes.push_back(static_cast<std::uint8_t>((value >> (index * 8)) & 0xFFU));
    }
}

std::vector<std::uint8_t> makeChunkRaw(std::uint32_t typeId, std::uint32_t size1,
                                       std::uint32_t size2,
                                       const std::vector<std::uint8_t>& payload,
                                       std::uint32_t fourthWord = 0) {
    std::vector<std::uint8_t> chunk;
    appendLe32(chunk, typeId);
    appendLe32(chunk, size1);
    appendLe32(chunk, size2);
    appendLe32(chunk, fourthWord);
    chunk.insert(chunk.end(), payload.begin(), payload.end());
    return chunk;
}

std::vector<std::uint8_t> makeChunk(std::uint32_t typeId,
                                    const std::vector<std::uint8_t>& payload,
                                    std::uint32_t fourthWord = 0) {
    const auto size = static_cast<std::uint32_t>(payload.size());
    return makeChunkRaw(typeId, size, size, payload, fourthWord);
}

std::vector<std::uint8_t> makeVertexPayload(int vertexCount) {
    std::vector<std::uint8_t> payload;
    for (int index = 0; index < vertexCount; ++index) {
        const float coords[3] = {static_cast<float>(index % 7) - 3.0F,
                                 static_cast<float>(index % 5) * 0.5F,
                                 static_cast<float>(index) * 0.25F - 2.0F};
        for (const float coord : coords) {
            std::uint32_t bits = 0;
            std::memcpy(&bits, &coord, sizeof(bits));
            appendLe32(payload, bits);
        }
    }
    return payload;
}

std::vector<std::uint8_t> makeIndexPayload() {
    std::vector<std::uint8_t> payload;
    for (std::uint16_t triangle = 0; triangle < 12; ++triangle) {
        const std::uint16_t base = static_cast<std::uint16_t>((triangle * 2) % 20);
        const std::uint16_t indices[3] = {base,
                                          static_cast<std::uint16_t>(base + 1),
                                          static_cast<std::uint16_t>(base + 3)};
        for (const std::uint16_t index : indices) {
            payload.push_back(static_cast<std::uint8_t>(index & 0xFFU));
            payload.push_back(static_cast<std::uint8_t>(index >> 8));
        }
    }
    return payload;
}

} // namespace

int main() {
    bool passed = true;

    passed &= check(!sdie::engineName().empty(), "engine name is present");
    passed &= check(sdie::engineVersion() == "1.1.0", "engine version is 1.1.0");
    passed &= check(std::string_view(sdie_engine_name()) == sdie::engineName(), "C bridge returns engine name");

    sdie::FrameStats stats;
    passed &= check(stats.sampleCount() == 0, "frame stats start empty");
    passed &= check(nearlyEqual(stats.averageFramesPerSecond(), 0.0), "empty FPS is zero");

    stats.addFrame(16.6667);
    stats.addFrame(16.6667);
    stats.addFrame(33.3333);
    stats.addFrame(-1.0);
    stats.addFrame(0.0);

    passed &= check(stats.sampleCount() == 3, "invalid frame times are ignored");
    passed &= check(nearlyEqual(stats.averageFrameTimeMilliseconds(), 22.2222, 0.001), "average frame time");
    passed &= check(nearlyEqual(stats.averageFramesPerSecond(), 45.0, 0.01), "average FPS");
    passed &= check(nearlyEqual(stats.worstFrameTimeMilliseconds(), 33.3333), "worst frame time");
    passed &= check(nearlyEqual(stats.onePercentLowFramesPerSecond(), 30.0, 0.01), "1% low FPS");

    stats.reset();
    passed &= check(stats.sampleCount() == 0, "frame stats reset");

    const sdie::Vec3 normalized = sdie::normalize({3.0F, 0.0F, 4.0F});
    passed &= check(nearlyEqual(sdie::length(normalized), 1.0), "vector normalization");
    passed &= check(nearlyEqual(sdie::dot({1.0F, 2.0F, 3.0F}, {4.0F, 5.0F, 6.0F}), 32.0), "vector dot product");

    const sdie::Mat4 translated = sdie::Mat4::translation({2.0F, 3.0F, 4.0F});
    const sdie::Vec3 translatedPoint = translated.transformPoint({1.0F, 1.0F, 1.0F});
    passed &= check(nearlyEqual(translatedPoint.x, 3.0) &&
                    nearlyEqual(translatedPoint.y, 4.0) &&
                    nearlyEqual(translatedPoint.z, 5.0), "matrix translation");

    const sdie::Mat4 view = sdie::Mat4::lookAt({0.0F, 0.0F, 5.0F}, {0.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F});
    const sdie::Vec3 viewedOrigin = view.transformPoint({0.0F, 0.0F, 0.0F});
    passed &= check(nearlyEqual(viewedOrigin.x, 0.0) &&
                    nearlyEqual(viewedOrigin.y, 0.0) &&
                    nearlyEqual(viewedOrigin.z, -5.0), "look-at camera transform");

    sdie::DynamicResolutionController resolution;
    bool resolutionChanged = false;
    for (int frame = 0; frame < 60; ++frame) {
        resolutionChanged = resolution.addFrameTime(25.0F) || resolutionChanged;
    }
    passed &= check(resolutionChanged, "dynamic resolution reacts to slow frames");
    passed &= check(resolution.scale() < 1.0F && resolution.scale() >= 0.55F,
                    "dynamic resolution scale stays in range");
    resolution.reset();
    passed &= check(nearlyEqual(resolution.scale(), 1.0), "dynamic resolution reset");

    const sdie::WorldStreaming streaming(36.0F, 2);
    passed &= check(streaming.cellForPosition(0.0F, 0.0F) == sdie::CellCoord{0, 0},
                    "origin belongs to central cell");
    passed &= check(streaming.cellForPosition(17.9F, -17.9F) == sdie::CellCoord{0, 0},
                    "central cell extends to half cell size");
    passed &= check(streaming.cellForPosition(18.0F, -18.1F) == sdie::CellCoord{1, -1},
                    "cell lookup handles positive and negative boundaries");
    passed &= check(streaming.cellForPosition(-54.1F, 54.1F) == sdie::CellCoord{-2, 2},
                    "cell lookup handles distant positions");
    passed &= check(nearlyEqual(streaming.cellCenterX({2, -1}), 72.0), "cell center x");
    passed &= check(nearlyEqual(streaming.cellCenterZ({2, -1}), -36.0), "cell center z");

    const std::vector<sdie::CellCoord> cells = streaming.cellsInRadius({3, -2});
    passed &= check(cells.size() == 25, "radius two streams twenty-five cells");
    passed &= check(cells.front() == sdie::CellCoord{1, -4}, "streaming radius starts at minimum corner");
    passed &= check(cells.back() == sdie::CellCoord{5, 0}, "streaming radius ends at maximum corner");
    passed &= check(streaming.lodForDistance(0.0F) == sdie::LevelOfDetail::Near, "near LOD selection");
    passed &= check(streaming.lodForDistance(60.0F) == sdie::LevelOfDetail::Medium, "medium LOD selection");
    passed &= check(streaming.lodForDistance(100.0F) == sdie::LevelOfDetail::Far, "far LOD selection");
    passed &= check(streaming.lodForDistance(140.0F) == sdie::LevelOfDetail::Culled, "culled LOD selection");
    passed &= check(streaming.lodForCell({2, 2}, 0.0F, 0.0F) == sdie::LevelOfDetail::Far,
                    "corner cell uses far LOD");
    passed &= check(sdie::CellCoordHash{}({1, 2}) != sdie::CellCoordHash{}({2, 1}),
                    "cell hash distinguishes axis order");

    // City scene streaming (1.8.0): bbox distance, hysteresis, LOD
    // tiers and the instance budget, on real district coordinates
    // (Night Market / Central / Kennedy Town / Aberdeen bboxes).
    {
        auto cell = [](int entry, float x0, float y0, float x1, float y1,
                       int instances) {
            sdie::SceneCell c;
            c.entryIndex = entry;
            c.bbox[0] = x0; c.bbox[1] = y0; c.bbox[2] = 0;
            c.bbox[3] = x1; c.bbox[4] = y1; c.bbox[5] = 150;
            c.instanceCount = instances;
            return c;
        };
        const std::vector<sdie::SceneCell> city = {
            cell(1496, 959, -342, 1170, -127, 2508),   // Night Market
            cell(519, -137, 363, 289, 813, 2898),       // Central/Soho
            cell(4317, -810, 467, -522, 816, 3183),     // Kennedy Town
            cell(5176, -496, -339, -208, -41, 2946),    // Aberdeen
            cell(1190, 776, -455, 1170, -94, 3260),     // North Point
        };
        passed &= check(nearlyEqual(
            sdie::sceneBBoxDistance(city[0], 1039, -240), 0.0),
            "player inside Night Market bbox");
        const auto atMarket = sdie::planSceneStreaming(
            city, std::vector<bool>(city.size(), false), 1039, -240);
        passed &= check(atMarket.entries[0].lod == sdie::LevelOfDetail::Near &&
                        atMarket.entries[0].load,
                        "Night Market loads near at spawn");
        passed &= check(atMarket.entries[4].lod == sdie::LevelOfDetail::Near,
                        "overlapping North Point cell also active");
        passed &= check(atMarket.entries[1].lod == sdie::LevelOfDetail::Culled &&
                        atMarket.entries[2].lod == sdie::LevelOfDetail::Culled &&
                        atMarket.entries[3].lod == sdie::LevelOfDetail::Culled,
                        "far districts culled at Night Market");
        // Hysteresis: 390 m outside the bbox keeps a loaded scene,
        // but does not load a fresh one (load 340 < 390 < unload 440;
        // radii raised in 2.5.0 when instancing replaced the
        // density-killing render budget).
        const std::vector<sdie::SceneCell> one = {city[0]};
        const auto kept = sdie::planSceneStreaming(one, {true}, 1039, 263);
        passed &= check(kept.entries[0].lod == sdie::LevelOfDetail::Far &&
                        !kept.entries[0].unload,
                        "hysteresis keeps loaded scene at 390 m");
        const auto fresh = sdie::planSceneStreaming(one, {false}, 1039, 263);
        passed &= check(fresh.entries[0].lod == sdie::LevelOfDetail::Culled,
                        "fresh scene does not load at 390 m");
        const auto dropped = sdie::planSceneStreaming(one, {true}, 1039, 400);
        passed &= check(dropped.entries[0].unload,
                        "scene unloads beyond 440 m");
        // Budget: nearest scenes win, the rest stay culled.
        sdie::StreamingBudget tight;
        tight.maxActiveInstances = 3000;
        const auto capped = sdie::planSceneStreaming(
            city, std::vector<bool>(city.size(), false), 1039, -240, tight);
        // Nearest containing scene always activates (ground under
        // Wei); the instance budget caps every additional scene.
        passed &= check(capped.activeScenes == 1,
                        "instance budget caps active scenes");
        // Walking Central -> Kennedy Town swaps the active district.
        const auto atCentral = sdie::planSceneStreaming(
            city, std::vector<bool>(city.size(), false), 76, 588);
        const auto atKennedy = sdie::planSceneStreaming(
            city, {false, true, false, false, false}, -666, 641);
        passed &= check(atCentral.entries[1].lod == sdie::LevelOfDetail::Near,
                        "Central active in Central");
        passed &= check(atKennedy.entries[2].lod == sdie::LevelOfDetail::Near &&
                        atKennedy.entries[1].unload,
                        "Kennedy Town loads, Central unloads");
        // The cell Wei stands in always activates, even if its
        // instance count alone exceeds the residency budget;
        // otherwise the ground under him is a streaming hole.
        const std::vector<sdie::SceneCell> huge = {
            cell(999, 900, -400, 1200, -100, 200000)};
        const auto hugePlan = sdie::planSceneStreaming(
            huge, {false}, 1039, -240);
        passed &= check(hugePlan.activeScenes == 1 &&
                        hugePlan.entries[0].lod ==
                            sdie::LevelOfDetail::Near,
                        "containing cell activates over instance cap");
        const std::vector<sdie::SceneCell> sentinel = {
            cell(572, -100000, -100000, 100000, 100000, 3)};
        const auto sentinelPlan = sdie::planSceneStreaming(
            sentinel, {false}, 1039, -240);
        passed &= check(sentinelPlan.activeScenes == 0,
                        "sentinel bbox scene never streams in");
    }

    // Full city catalog + on-demand entry streaming (1.9.0):
    // catalog parse of a synthetic perm (scene + MeshInfo + texture
    // chunks), blob serialization, and the entry planner walking
    // Night Market -> Central -> Kennedy Town without gaps.
    {
        auto put32 = [](std::vector<std::uint8_t>& buf, std::size_t off,
                        std::uint32_t value) {
            for (int i = 0; i < 4; ++i)
                buf[off + std::size_t(i)] =
                    static_cast<std::uint8_t>(value >> (i * 8));
        };
        auto putF = [&](std::vector<std::uint8_t>& buf, std::size_t off,
                        float value) {
            std::uint32_t bits = 0;
            std::memcpy(&bits, &value, 4);
            put32(buf, off, bits);
        };
        auto chunkHeader = [&](std::vector<std::uint8_t>& buf,
                               std::size_t off, std::uint32_t type,
                               std::uint32_t total, std::uint32_t id,
                               const char* name) {
            put32(buf, off, type);
            put32(buf, off + 4, total - 16);
            put32(buf, off + 8, total - 16);
            put32(buf, off + 12, 0);
            put32(buf, off + 16 + 12, id); // resourceId vc[3]
            std::memcpy(buf.data() + off + 16 + 28, name,
                        std::strlen(name));
        };
        // Scene chunk: 2 refs, 3 instances, refs at 192.
        const std::uint32_t sceneTotal = 192 + 112 * 2 - 16 + 80 * 3 +
                                         48 * 3;
        std::vector<std::uint8_t> perm(sceneTotal + 96 + 96, 0);
        chunkHeader(perm, 0, 0x7480E00Bu, sceneTotal, 777,
                    "CELL_85");
        put32(perm, 80, 2 | (3u << 16));       // R=2, I=3
        put32(perm, 84, 0 | (1u << 16));       // C2=0, C3=1
        put32(perm, 88, 192 - 104);            // refs offset
        put32(perm, 92, 192 + 112 * 2 - 16 - 92);
        put32(perm, 96, 192 + 112 * 2 - 16 + 80 * 3 - 96);
        const float bbox[6] = {-137, 363, 0, 289, 813, 150};
        for (int i = 0; i < 6; ++i)
            putF(perm, 112 + std::size_t(i) * 4, bbox[i]);
        put32(perm, 192 + 12, 1001);           // ref model ids
        put32(perm, 192 + 112 + 12, 1002);
        chunkHeader(perm, sceneTotal, 0x6DF963B3u, 96, 1001, "MESH_A");
        chunkHeader(perm, sceneTotal + 96, 0xCDBFA090u, 96, 2001,
                    "TEX_A_D");
        const auto catalogEntry =
            sdie::parseCatalogEntry(perm.data(), perm.size(), 519);
        passed &= check(catalogEntry.scenes.size() == 1 &&
                        catalogEntry.scenes[0].name == "CELL_85" &&
                        catalogEntry.scenes[0].entryIndex == 519 &&
                        catalogEntry.scenes[0].instanceCount == 3 &&
                        catalogEntry.scenes[0].refModelIds.size() == 2 &&
                        catalogEntry.scenes[0].refModelIds[1] == 1002 &&
                        catalogEntry.meshIds.size() == 1 &&
                        catalogEntry.meshIds[0] == 1001 &&
                        catalogEntry.textureIds.size() == 1 &&
                        catalogEntry.textureIds[0] == 2001 &&
                        catalogEntry.textureNames.size() == 1 &&
                        catalogEntry.textureNames[0].second == "TEX_A_D",
                        "catalog entry parses scene/mesh/texture ids");
        const auto blob = sdie::serializeCatalogEntry(catalogEntry);
        passed &= check(blob.size() > 16 && blob[0] == 'S' &&
                        blob[1] == 'D' && blob[2] == 'C' &&
                        blob[3] == 'T',
                        "catalog blob magic");
        std::size_t blobSize = 0;
        passed &= check(sdie_parse_catalog_entry(
                            perm.data(), perm.size(), 519, nullptr, 0,
                            &blobSize) == 1 &&
                        blobSize == blob.size(),
                        "catalog bridge size query");
        passed &= check(sdie::parseCatalogEntry(perm.data(), 40, 1)
                            .scenes.empty(),
                        "catalog parse rejects truncated perm");

        // Entry planner over a three-district catalog.
        auto catalogScene = [](const char* name, int entry, float x0,
                               float y0, float x1, float y1,
                               std::uint32_t instances,
                               std::vector<std::uint32_t> refs) {
            sdie::CatalogScene scene;
            scene.name = name;
            scene.entryIndex = entry;
            scene.worldBBox = {x0, y0, 0, x1, y1, 150};
            scene.instanceCount = instances;
            scene.refModelIds = std::move(refs);
            return scene;
        };
        const std::vector<sdie::CatalogScene> catalog = {
            catalogScene("NP_NIGHTMARKET_04", 1496, 959, -342, 1170,
                         -127, 2508, {11, 12}),
            catalogScene("CELL_85", 519, -137, 363, 289, 813, 2898,
                         {21, 22}),
            catalogScene("CELL_25", 4317, -810, 467, -522, 816, 3183,
                         {31}),
            catalogScene("CELL_211", 5176, -496, -339, -208, -41,
                         2946, {41}),
        };
        const std::unordered_map<std::uint32_t, int> meshEntry = {
            {11, 1388}, {12, 1164}, {21, 1471}, {22, 1515},
            {31, 3667}, {41, 1388}};
        const std::vector<bool> none(catalog.size(), false);
        const auto atMarket = sdie::planEntryStreaming(
            catalog, meshEntry, none, {}, 1039, -240);
        passed &= check(atMarket.activeScenes >= 1 &&
                        atMarket.lod[0] == sdie::LevelOfDetail::Near,
                        "entry plan activates Night Market");
        passed &= check(std::find(atMarket.loadEntries.begin(),
                                  atMarket.loadEntries.end(),
                                  1496) != atMarket.loadEntries.end() &&
                        std::find(atMarket.loadEntries.begin(),
                                  atMarket.loadEntries.end(),
                                  1388) != atMarket.loadEntries.end(),
                        "entry plan loads scene + ref-target entries");
        passed &= check(std::find(atMarket.loadEntries.begin(),
                                  atMarket.loadEntries.end(),
                                  519) == atMarket.loadEntries.end(),
                        "entry plan does not load far Central");
        // Resident Night Market entries evict once in Kennedy Town;
        // Central/Kennedy entries load instead (seamless walk).
        const auto atKennedy = sdie::planEntryStreaming(
            catalog, meshEntry, {true, false, false, false},
            {1496, 1388, 1164}, -666, 641);
        passed &= check(atKennedy.lod[2] == sdie::LevelOfDetail::Near &&
                        std::find(atKennedy.unloadEntries.begin(),
                                  atKennedy.unloadEntries.end(),
                                  1496) != atKennedy.unloadEntries.end() &&
                        std::find(atKennedy.loadEntries.begin(),
                                  atKennedy.loadEntries.end(),
                                  4317) != atKennedy.loadEntries.end(),
                        "entry plan swaps districts across the city");
        // Prefetch: 400 m outside Central loads its entries before
        // the cell itself activates (load radius 340 m, prefetch
        // radius 470 m).
        const auto approaching = sdie::planEntryStreaming(
            catalog, meshEntry, none, {}, 76, -37);
        passed &= check(approaching.lod[1] ==
                            sdie::LevelOfDetail::Culled &&
                        std::find(approaching.loadEntries.begin(),
                                  approaching.loadEntries.end(),
                                  519) != approaching.loadEntries.end(),
                        "entry plan prefetches ahead of arrival");
        // Load cap bounds the decode queue per replan.
        sdie::EntryStreamingBudget cappedBudget;
        cappedBudget.maxLoadsPerPlan = 2;
        const auto cappedPlan = sdie::planEntryStreaming(
            catalog, meshEntry, none, {}, 1039, -240, cappedBudget);
        passed &= check(cappedPlan.loadEntries.size() == 2,
                        "entry plan caps loads per plan");
        // __NIGHT/__FESTIVAL variants of an existing base scene
        // never activate or prefetch (they double-place props and
        // starved real cells at the Night Market spawn); a
        // variant without a base scene still streams.
        const std::vector<sdie::CatalogScene> variantCatalog = {
            catalogScene("NP_NIGHTMARKET_04", 1496, 959, -342, 1170,
                         -127, 2508, {11}),
            catalogScene("NP_NIGHTMARKET_04__NIGHT", 1052, 959, -342,
                         1170, -127, 2508, {11}),
            catalogScene("NP_NIGHTMARKET_04__FESTIVAL", 3147, 959,
                         -342, 1170, -127, 2622, {11}),
            catalogScene("CELL_999__NIGHT", 777, 959, -342, 1170,
                         -127, 100, {11}),
        };
        const auto variantPlan = sdie::planEntryStreaming(
            variantCatalog, meshEntry,
            std::vector<bool>(variantCatalog.size(), false), {},
            1039, -240);
        passed &= check(
            variantPlan.lod[0] == sdie::LevelOfDetail::Near &&
            variantPlan.lod[1] == sdie::LevelOfDetail::Culled &&
            variantPlan.lod[2] == sdie::LevelOfDetail::Culled &&
            variantPlan.lod[3] == sdie::LevelOfDetail::Near &&
            std::find(variantPlan.loadEntries.begin(),
                      variantPlan.loadEntries.end(),
                      1052) == variantPlan.loadEntries.end() &&
            std::find(variantPlan.loadEntries.begin(),
                      variantPlan.loadEntries.end(),
                      3147) == variantPlan.loadEntries.end(),
            "entry plan excludes night/festival variants");
    }

    {
        // Active-cell entries are never evicted/truncated by the
        // residency cap: cap bounds prefetch only. A resident
        // active entry must not appear in unloadEntries.
        auto catalogScene2 = [](const char* name, int entry,
                                float x0, float y0, float x1,
                                float y1, std::uint32_t instances,
                                std::vector<std::uint32_t> refs) {
            sdie::CatalogScene scene;
            scene.name = name; scene.entryIndex = entry;
            scene.worldBBox = {x0, y0, 0, x1, y1, 150};
            scene.instanceCount = instances;
            scene.refModelIds = std::move(refs);
            return scene;
        };
        const std::vector<sdie::CatalogScene> cat = {
            catalogScene2("NP_NIGHTMARKET_04", 1496, 959, -342,
                          1170, -127, 2508, {11, 12})};
        const std::unordered_map<std::uint32_t, int> meshEntry2 = {
            {11, 1388}, {12, 1164}};
        sdie::EntryStreamingBudget tiny;
        tiny.maxResidentEntries = 1;
        const auto plan = sdie::planEntryStreaming(
            cat, meshEntry2, {false}, {1496, 1388, 1164},
            1039, -240, tiny);
        auto has = [](const std::vector<int>& v, int x) {
            return std::find(v.begin(), v.end(), x) != v.end();
        };
        passed &= check(has(plan.neededEntries, 1496) &&
                        has(plan.neededEntries, 1388) &&
                        has(plan.neededEntries, 1164) &&
                        !has(plan.unloadEntries, 1496) &&
                        !has(plan.unloadEntries, 1388) &&
                        !has(plan.unloadEntries, 1164),
                        "active entries survive residency cap");
    }
    passed &= check(sdie::classifyGameDataPath("sdhdship.exe") == sdie::GameDataCategory::ExecutableOrLibrary,
                    "game data executable classification");
    passed &= check(sdie::classifyGameDataPath("Game.big") == sdie::GameDataCategory::BigArchive,
                    "game data BIG classification");
    passed &= check(sdie::classifyGameDataPath("data/Audio/SD2/SFX.pck") == sdie::GameDataCategory::WwisePackage,
                    "game data PCK classification");
    passed &= check(sdie_game_data_category("UI.bix") ==
                        static_cast<int>(sdie::GameDataCategory::BixIndex),
                    "game data C bridge classification");

    const std::vector<sdie::GameDataFile> definitiveFiles = {
        {"sdhdship.exe", 100}, {"Game.big", 1000}, {"Game.bix", 200},
        {"Global.big", 300}, {"Global.bix", 200},
        {"Characters.big", 400}, {"Characters.bix", 200},
        {"Animation.big", 300}, {"Animation.bix", 200},
        {"UI.big", 300}, {"UI.bix", 200},
        {"Vehicles.big", 300}, {"Vehicles.bix", 200},
        {"GameHD.big", 900}, {"GameHD.bix", 200},
        {"GameHD2.big", 300}, {"GameHD2.bix", 200},
        {"CharactersHD.big", 300}, {"CharactersHD.bix", 200},
        {"AnimationNIS.big", 300}, {"AnimationNIS.bix", 200},
        {"PrefabData.big", 100}, {"PrefabData.bix", 200},
        {"data/Audio/SD2/SFX.pck", 800},
        {"data/Audio/SD2/English(US).pck", 700},
        {"data/Movies/intro.bik", 600},
    };
    const sdie::GameDataSummary definitiveSummary = sdie::summarizeGameData(definitiveFiles);
    passed &= check(definitiveSummary.edition == sdie::GameEdition::DefinitiveEdition,
                    "Definitive Edition detection");
    passed &= check(definitiveSummary.missingCoreFiles.empty(),
                    "complete Definitive Edition inventory has no missing core files");
    passed &= check(definitiveSummary.largestFiles.front().relativePath == "Game.big",
                    "largest game data file");
    passed &= check(definitiveSummary.categories[
                        static_cast<std::size_t>(sdie::GameDataCategory::BigArchive)].fileCount == 11,
                    "BIG category count");

    // Burhan's target install: German Steam original (2012), not Definitive.
    // AnimationNIS and optional HD texture archives must not flip detection
    // to Definitive/mixed, and GameHD2/PrefabData must not be reported missing.
    const std::vector<sdie::GameDataFile> germanOriginalFiles = {
        {"HKShip.exe", 100}, {"Game.big", 1000}, {"Game.bix", 200},
        {"Global.big", 300}, {"Global.bix", 200},
        {"Characters.big", 400}, {"Characters.bix", 200},
        {"Animation.big", 300}, {"Animation.bix", 200},
        {"AnimationNIS.big", 300}, {"AnimationNIS.bix", 200},
        {"UI.big", 300}, {"UI.bix", 200},
        {"Vehicles.big", 300}, {"Vehicles.bix", 200},
        {"SeekFreeBoot.big", 100}, {"SeekFreeBoot.bix", 200},
        {"GameHD.big", 900}, {"GameHD.bix", 200},
        {"CharactersHD.big", 300}, {"CharactersHD.bix", 200},
        {"Data/Audio/HK/SFX.pck", 800},
        {"Data/Audio/HK/German.pck", 700},
        {"Data/movies/intro.bik", 600},
    };
    const sdie::GameDataSummary germanOriginalSummary =
        sdie::summarizeGameData(germanOriginalFiles);
    passed &= check(germanOriginalSummary.edition == sdie::GameEdition::Original2012,
                    "German original detection despite AnimationNIS/HD archives");
    passed &= check(germanOriginalSummary.missingCoreFiles.empty(),
                    "complete German original inventory has no missing core files");
    passed &= check(std::find(germanOriginalSummary.missingCoreFiles.begin(),
                              germanOriginalSummary.missingCoreFiles.end(),
                              "gamehd2.big") == germanOriginalSummary.missingCoreFiles.end(),
                    "GameHD2 is not missing for original");
    passed &= check(germanOriginalSummary.germanVersionLikely,
                    "German language package marker detection");
    passed &= check(germanOriginalSummary.languagePackages.size() == 1 &&
                        germanOriginalSummary.languagePackages.front() == "Data/Audio/HK/German.pck",
                    "German language package inventory");

    std::vector<sdie::GameDataFile> originalWithoutSeekFreeBoot = germanOriginalFiles;
    originalWithoutSeekFreeBoot.erase(
        std::remove_if(originalWithoutSeekFreeBoot.begin(), originalWithoutSeekFreeBoot.end(),
                       [](const sdie::GameDataFile& file) {
                           return file.relativePath.starts_with("SeekFreeBoot.");
                       }),
        originalWithoutSeekFreeBoot.end());
    const sdie::GameDataSummary seekFreeSummary =
        sdie::summarizeGameData(originalWithoutSeekFreeBoot);
    passed &= check(seekFreeSummary.missingCoreFiles.empty(),
                    "SeekFreeBoot absence is not a hard missing-core claim");
    passed &= check(!seekFreeSummary.warnings.empty(),
                    "SeekFreeBoot absence produces heuristic warning");

    const sdie::GameDataSummary incompleteSummary = sdie::summarizeGameData({
        {"HKShip.exe", 100}, {"Game.big", 1000},
    });
    passed &= check(incompleteSummary.edition == sdie::GameEdition::Original2012,
                    "original edition detection");
    passed &= check(!incompleteSummary.missingCoreFiles.empty(),
                    "incomplete inventory reports missing files");
    passed &= check(!incompleteSummary.warnings.empty(),
                    "unpaired BIG produces a warning");

    std::array<std::uint8_t, sdie::bixHeaderSize> bixHeader{};
    bixHeader[0] = 168;
    bixHeader[1] = 64;
    bixHeader[2] = 92;
    bixHeader[3] = 44;
    const std::uint32_t syntheticEntryCount = 3;
    const std::uint32_t syntheticFileSize =
        static_cast<std::uint32_t>(sdie::bixHeaderSize + syntheticEntryCount * sdie::bixEntrySize);
    // Real verified layout: length fields store fileSize - 16, entry
    // count at 88, entries-offset value 52 at 92 (92 + 52 = 144),
    // debug name at 44, archive name at 112.
    const std::uint32_t declaredLength = syntheticFileSize - 16;
    const std::uint32_t syntheticEntriesOffsetRaw = 52;
    for (int index = 0; index < 4; ++index) {
        const auto byte = static_cast<std::uint8_t>((declaredLength >> (index * 8)) & 0xFFU);
        bixHeader[static_cast<std::size_t>(4 + index)] = byte;
        bixHeader[static_cast<std::size_t>(8 + index)] = byte;
        bixHeader[static_cast<std::size_t>(88 + index)] =
            static_cast<std::uint8_t>((syntheticEntryCount >> (index * 8)) & 0xFFU);
        bixHeader[static_cast<std::size_t>(92 + index)] =
            static_cast<std::uint8_t>((syntheticEntriesOffsetRaw >> (index * 8)) & 0xFFU);
    }
    const std::string syntheticArchiveName = "Game";
    std::copy(syntheticArchiveName.begin(), syntheticArchiveName.end(),
              bixHeader.begin() + 44);
    std::copy(syntheticArchiveName.begin(), syntheticArchiveName.end(),
              bixHeader.begin() + 112);
    const sdie::BixHeaderInfo bixInfo =
        sdie::parseBixHeader(bixHeader.data(), bixHeader.size(), syntheticFileSize);
    passed &= check(bixInfo.valid, "synthetic BIX header validation");
    passed &= check(bixInfo.entryCount == syntheticEntryCount, "synthetic BIX entry count");
    passed &= check(bixInfo.archiveName == syntheticArchiveName, "synthetic BIX archive name");
    passed &= check(bixInfo.debugName == syntheticArchiveName, "synthetic BIX debug name");
    passed &= check(bixInfo.entriesOffsetRaw == syntheticEntriesOffsetRaw,
                    "synthetic BIX entries offset raw value");
    passed &= check(bixInfo.directoryOffset == 144, "synthetic BIX directory offset");
    passed &= check(bixInfo.declaredLengthMinus16 == declaredLength,
                    "synthetic BIX declared length is file size minus 16");
    passed &= check(!sdie::parseBixHeader(bixHeader.data(), 16, syntheticFileSize).valid,
                    "truncated BIX header rejection");
    bixHeader[0] = 0;
    passed &= check(!sdie::parseBixHeader(bixHeader.data(), bixHeader.size(), syntheticFileSize).valid,
                    "invalid BIX magic rejection");
    bixHeader[0] = 168;
    {
        std::array<std::uint8_t, sdie::bixHeaderSize> fallbackHeader = bixHeader;
        std::fill(fallbackHeader.begin() + 112, fallbackHeader.begin() + 144, 0);
        const sdie::BixHeaderInfo fallbackInfo = sdie::parseBixHeader(
            fallbackHeader.data(), fallbackHeader.size(), syntheticFileSize);
        passed &= check(fallbackInfo.valid &&
                            fallbackInfo.archiveName == syntheticArchiveName,
                        "BIX archive name falls back to debug name");
        std::array<std::uint8_t, sdie::bixHeaderSize> badOffsetHeader = bixHeader;
        badOffsetHeader[92] = 51;
        passed &= check(!sdie::parseBixHeader(badOffsetHeader.data(),
                                              badOffsetHeader.size(),
                                              syntheticFileSize)
                             .valid,
                        "unsupported BIX entries offset rejection");
    }

    std::vector<std::uint8_t> bixFile(syntheticFileSize, 0);
    std::copy(bixHeader.begin(), bixHeader.end(), bixFile.begin());
    const std::array<std::array<std::uint32_t, 6>, 3> syntheticEntries{{
        {{0x11111111U, 0U, 10U, 5U, 2U, 100U}},
        {{0x22222222U, 25U, 0xFFFFFFFFU, 2U, 7U, 200U}},
        {{0x11111111U, 1000U, 0U, 0U, 0U, 0U}},
    }};
    for (std::size_t entryIndex = 0; entryIndex < syntheticEntries.size(); ++entryIndex) {
        for (std::size_t word = 0; word < syntheticEntries[entryIndex].size(); ++word) {
            const std::size_t offset = sdie::bixHeaderSize + entryIndex * sdie::bixEntrySize + word * 4;
            const std::uint32_t value = syntheticEntries[entryIndex][word];
            for (int byteIndex = 0; byteIndex < 4; ++byteIndex) {
                bixFile[offset + static_cast<std::size_t>(byteIndex)] =
                    static_cast<std::uint8_t>((value >> (byteIndex * 8)) & 0xFFU);
            }
        }
    }

    const sdie::BixDirectoryInfo directory =
        sdie::parseBixDirectory(bixFile.data(), bixFile.size(), bixFile.size(), 1000);
    passed &= check(directory.valid, "synthetic BIX directory validation");
    passed &= check(directory.parsedEntryCount == 3, "synthetic BIX parsed entry count");
    passed &= check(directory.entries.size() == 3, "synthetic BIX stored entries");
    passed &= check(directory.entries[0].hash == 0x11111111U, "BIX raw hash word");
    passed &= check(directory.entries[0].payloadOffsetBytes == 0, "BIX derived payload offset");
    passed &= check(directory.entries[0].loadOffset == 10U, "BIX load offset word");
    passed &= check(directory.entries[0].compressedLengthBytes == 5,
                    "BIX compressed size is word 3, not a sum");
    passed &= check(directory.entries[0].compressedExtra == 2U,
                    "BIX compressed extra word preserved");
    passed &= check(directory.entries[0].prefixLengthBytes == 0 &&
                        directory.entries[0].qcmpOffsetBytes == 0 &&
                        directory.entries[0].qcmpLengthBytes == 7 &&
                        directory.entries[0].storedLengthBytes == 7,
                    "compressed BIG nominal region is compressed plus extra, "
                    "loadOffset is not a stored prefix");
    const sdie::BigEntryLayout layout = sdie::bigEntryLayout(directory.entries[0]);
    passed &= check(layout.compressed && layout.prefixOffsetBytes == 0 &&
                        layout.prefixLengthBytes == 0 &&
                        layout.qcmpOffsetBytes == 0 && layout.storedLengthBytes == 7,
                    "BIG entry layout helper before magic resolution");
    const sdie::BigEntryLayout resolved =
        sdie::resolveBigEntryLayout(directory.entries[0], 3, 1000);
    passed &= check(resolved.prefixLengthBytes == 3 &&
                        resolved.qcmpOffsetBytes == 3 &&
                        resolved.qcmpLengthBytes == 7 &&
                        resolved.qcmpReadLengthBytes == 7 &&
                        resolved.storedLengthBytes == 10,
                    "resolved BIG layout reads compressed plus extra from magic");
    const sdie::BigEntryLayout clamped =
        sdie::resolveBigEntryLayout(directory.entries[0], 3, 8);
    passed &= check(clamped.qcmpReadLengthBytes == 5,
                    "resolved BIG layout clamps QCMP read to BIG size");
    passed &= check(directory.entries[0].payloadRangeWithinBig, "BIX payload range inside BIG");
    passed &= check(directory.entries[1].payloadOffsetBytes == 100, "BIX offset word multiplied by four");
    passed &= check(directory.entries[1].compressedLengthBytes == 2,
                    "BIX compressed size ignores load offset word");
    passed &= check(directory.entriesOutsideBig == 1, "BIX outside-BIG diagnostics");
    passed &= check(directory.duplicateHashEntries == 1, "BIX duplicate hash diagnostics");
    passed &= check(directory.zeroCompressedLengthEntries == 1, "BIX zero compressed length diagnostics");
    passed &= check(directory.zeroDecompressedLengthEntries == 1,
                    "BIX zero decompressed length diagnostics");

    const sdie::BixDirectoryInfo prefixDirectory = sdie::parseBixDirectory(
        bixFile.data(), sdie::bixHeaderSize + sdie::bixEntrySize, bixFile.size(), 1000, 1);
    passed &= check(prefixDirectory.valid, "BIX directory prefix sample validation");
    passed &= check(prefixDirectory.parsedEntryCount == 1, "BIX directory prefix parsed count");
    passed &= check(!prefixDirectory.warnings.empty(), "BIX directory prefix warning");

    const sdie::BixDirectoryInfo truncatedDirectory = sdie::parseBixDirectory(
        bixFile.data(), sdie::bixHeaderSize + 10, bixFile.size(), 1000);
    passed &= check(truncatedDirectory.valid, "BIX partial entry bytes are ignored safely");
    passed &= check(truncatedDirectory.parsedEntryCount == 0, "BIX partial entry is not parsed");

    std::vector<std::uint8_t> trailingBix = bixFile;
    trailingBix.push_back(0x7F);
    const std::uint32_t trailingDeclaredLength =
        static_cast<std::uint32_t>(trailingBix.size() - 16);
    for (int index = 0; index < 4; ++index) {
        const auto byte = static_cast<std::uint8_t>((trailingDeclaredLength >> (index * 8)) & 0xFFU);
        trailingBix[static_cast<std::size_t>(4 + index)] = byte;
        trailingBix[static_cast<std::size_t>(8 + index)] = byte;
    }
    const sdie::BixDirectoryInfo trailingDirectory = sdie::parseBixDirectory(
        trailingBix.data(), trailingBix.size(), trailingBix.size(), 1000);
    passed &= check(trailingDirectory.valid, "BIX trailing bytes do not invalidate directory");
    passed &= check(trailingDirectory.trailingBytes == 1, "BIX trailing byte count");


    // --- QCMP decompression (synthetic fixtures only; no game data) ---
    {
        // Literal run: op 2 => 3 literal bytes.
        const auto entry = makeQcmp({2, 'A', 'B', 'C'}, 3);
        const sdie::QcmpResult result = sdie::decompressQcmp(entry.data(), entry.size());
        passed &= check(result.success, "QCMP literal decompression");
        passed &= check(asString(result.data) == "ABC", "QCMP literal output");
        passed &= check(result.header.endian == sdie::QcmpEndian::Big,
                        "QCMP big-endian magic detection");
        passed &= check(result.header.uncompressedHash == 0x1122334455667788ULL,
                        "QCMP header hash preserved");
    }
    {
        // Little-endian variant of the same literal payload.
        const auto entry = makeQcmp({2, 'A', 'B', 'C'}, 3, false);
        const sdie::QcmpResult result = sdie::decompressQcmp(entry.data(), entry.size());
        passed &= check(result.success && asString(result.data) == "ABC",
                        "QCMP little-endian decompression");
        passed &= check(result.header.endian == sdie::QcmpEndian::Little,
                        "QCMP little-endian magic detection");
    }
    {
        // Literal "ABCD", back-reference mode 2 (length 3, offset 4),
        // then mode 1 reusing ring slot 0 (length 3, offset 4).
        const auto entry = makeQcmp(
            {3, 'A', 'B', 'C', 'D', static_cast<std::uint8_t>(2 << 5), 4,
             static_cast<std::uint8_t>(1 << 5)}, 10);
        const sdie::QcmpResult result = sdie::decompressQcmp(entry.data(), entry.size());
        passed &= check(result.success, "QCMP back-reference decompression");
        passed &= check(asString(result.data) == "ABCDABCDAB",
                        "QCMP back-reference and ring reuse output");
    }
    {
        // Overlapping back-reference with explicit length byte (mode 7):
        // literal "A", then length 6 at offset 1 repeats "A".
        const auto entry = makeQcmp(
            {0, 'A', static_cast<std::uint8_t>(7 << 5), 1, 5}, 7);
        const sdie::QcmpResult result = sdie::decompressQcmp(entry.data(), entry.size());
        passed &= check(result.success && asString(result.data) == "AAAAAAA",
                        "QCMP overlapping mode-7 back-reference");
    }
    {
        // Ring wraparound: 32 length-3 references fill the ring, the 33rd
        // (length 4) overwrites slot 0, and a mode-1 opcode must then use
        // the length-4 entry. Total: 4 + 32*3 + 4 + 4 = 108 bytes.
        std::vector<std::uint8_t> stream = {3, 'A', 'B', 'C', 'D'};
        for (int index = 0; index < 32; ++index) {
            stream.push_back(static_cast<std::uint8_t>(2 << 5));
            stream.push_back(4);
        }
        stream.push_back(static_cast<std::uint8_t>(3 << 5));
        stream.push_back(4);
        stream.push_back(static_cast<std::uint8_t>(1 << 5));
        const auto entry = makeQcmp(stream, 108);
        const sdie::QcmpResult result = sdie::decompressQcmp(entry.data(), entry.size());
        passed &= check(result.success && result.data.size() == 108,
                        "QCMP ring buffer wraparound");
        passed &= check(result.success &&
                            asString({result.data.end() - 4, result.data.end()}) == "ABCD",
                        "QCMP ring wraparound output pattern");
    }
    {
        // Corrupt inputs must fail cleanly, never read out of bounds.
        const auto truncated = makeQcmp({2, 'A'}, 3);
        passed &= check(!sdie::decompressQcmp(truncated.data(), 40).success,
                        "QCMP truncated header rejection");
        const auto badType = makeQcmp({0, 'A'}, 1, true, 2, 1);
        passed &= check(!sdie::decompressQcmp(badType.data(), badType.size()).success,
                        "QCMP unsupported type rejection");
        const auto badOffset = makeQcmp({0, 'A'}, 1, true, 1, 1, 32);
        passed &= check(!sdie::decompressQcmp(badOffset.data(), badOffset.size()).success,
                        "QCMP unsupported data offset rejection");
        auto oversized = makeQcmp({0, 'A'}, 1);
        oversized[23] = 0xFF; // compressedSize low byte (big-endian) -> huge
        passed &= check(!sdie::decompressQcmp(oversized.data(), oversized.size()).success,
                        "QCMP compressed size beyond input rejection");
        const auto capped = makeQcmp({2, 'A', 'B', 'C'}, 3);
        passed &= check(!sdie::decompressQcmp(capped.data(), capped.size(), 2).success,
                        "QCMP output safety cap");
        const auto literalOverrun = makeQcmp({5, 'A', 'B'}, 6);
        passed &= check(!sdie::decompressQcmp(literalOverrun.data(),
                                              literalOverrun.size()).success,
                        "QCMP literal overrun rejection");
        const auto badBackref = makeQcmp(
            {0, 'A', static_cast<std::uint8_t>(2 << 5), 4}, 4);
        passed &= check(!sdie::decompressQcmp(badBackref.data(), badBackref.size()).success,
                        "QCMP back-reference before output start rejection");
        const auto undefinedRing = makeQcmp({static_cast<std::uint8_t>(1 << 5)}, 3);
        passed &= check(!sdie::decompressQcmp(undefinedRing.data(),
                                              undefinedRing.size()).success,
                        "QCMP undefined ring entry rejection");
        const auto missingLength = makeQcmp(
            {0, 'A', static_cast<std::uint8_t>(7 << 5), 1}, 4);
        passed &= check(!sdie::decompressQcmp(missingLength.data(),
                                              missingLength.size()).success,
                        "QCMP missing length byte rejection");
        const std::vector<std::uint8_t> notQcmp = {'N', 'O', 'P', 'E'};
        passed &= check(!sdie::hasQcmpMagic(notQcmp.data(), notQcmp.size()),
                        "QCMP magic negative check");
        passed &= check(!sdie::decompressQcmp(nullptr, 0).success,
                        "QCMP null input rejection");
    }

    {
        // Headerless raw QCMP: exact expected output, consumed bytes and
        // trailing padding are reported.
        const std::vector<std::uint8_t> stream = {
            3, 'A', 'B', 'C', 'D', static_cast<std::uint8_t>(2 << 5), 4, 0xEE, 0xEE};
        const sdie::QcmpResult result =
            sdie::decompressRawQcmp(stream.data(), stream.size(), 7);
        passed &= check(result.success && asString(result.data) == "ABCDABC",
                        "raw QCMP exact-size decompression");
        passed &= check(result.consumedCompressedBytes == 7 &&
                            result.trailingCompressedBytes == 2,
                        "raw QCMP consumed/trailing bytes");
        passed &= check(!sdie::decompressRawQcmp(stream.data(), stream.size(), 8).success,
                        "raw QCMP stream ending before exact size rejection");
        passed &= check(!sdie::decompressRawQcmp(stream.data(), stream.size(), 6).success,
                        "raw QCMP overrunning exact size rejection");
        passed &= check(!sdie::decompressRawQcmp(stream.data(), stream.size(), 7, 6).success,
                        "raw QCMP safety cap");
        const std::vector<std::uint8_t> truncated = {2, 'A'};
        passed &= check(!sdie::decompressRawQcmp(truncated.data(), truncated.size(), 3).success,
                        "raw QCMP truncated literal rejection");
        const std::vector<std::uint8_t> badBackref = {
            0, 'A', static_cast<std::uint8_t>(2 << 5), 4};
        passed &= check(!sdie::decompressRawQcmp(badBackref.data(), badBackref.size(), 4).success,
                        "raw QCMP back-reference before output start rejection");
        passed &= check(sdie::decompressRawQcmp(nullptr, 0, 0).success,
                        "raw QCMP empty output");
        // C bridge used by Swift.
        std::array<std::uint8_t, 7> bridgeOutput{};
        std::size_t bridgeConsumed = 0;
        std::array<char, 128> bridgeError{};
        const int bridgeStatus = sdie_qcmp_decompress_raw(
            stream.data(), stream.size(), bridgeOutput.data(), bridgeOutput.size(),
            &bridgeConsumed, bridgeError.data(), bridgeError.size());
        passed &= check(bridgeStatus == 1 && bridgeConsumed == 7 &&
                            asString({bridgeOutput.begin(), bridgeOutput.end()}) == "ABCDABC",
                        "raw QCMP C bridge");
    }

    {
        // Synthetic BIG entry: variable prefix, then QCMP header/stream.
        // BIX compressed = QCMP object size, extra = 2 trailing bytes,
        // loadOffset is only the logical perm/temp split. The nominal
        // stored region (compressed+extra at the entry offset) contains
        // the prefix plus only part of the QCMP object; reading
        // compressed+extra bytes from the magic must succeed.
        const std::vector<std::uint8_t> prefix = {0x90, 0xA0, 0xBF, 0xCD,
                                                  0x20, 0x01, 0x00, 0x00};
        const auto qcmp = makeQcmp({2, 'A', 'B', 'C'}, 3, false);
        const std::size_t compressed = qcmp.size();
        const std::size_t extra = 2;
        std::vector<std::uint8_t> big = prefix;
        big.insert(big.end(), qcmp.begin(), qcmp.end());
        big.insert(big.end(), extra, 0xEE);
        const std::size_t nominalStored = compressed + extra;
        const std::vector<std::uint8_t> nominalRegion(
            big.begin(), big.begin() + static_cast<std::ptrdiff_t>(nominalStored));
        std::size_t magicOffset = nominalRegion.size();
        for (std::size_t index = 0; index + 4 <= nominalRegion.size(); ++index) {
            if (sdie::hasQcmpMagic(nominalRegion.data() + index, 4)) {
                magicOffset = index;
                break;
            }
        }
        passed &= check(magicOffset == prefix.size(),
                        "QCMP magic found after variable entry prefix");
        sdie::BixDirectoryEntry entry;
        entry.payloadOffsetBytes = 0;
        entry.loadOffset = 1;
        entry.compressedLength = static_cast<std::uint32_t>(compressed);
        entry.compressedLengthBytes = compressed;
        entry.compressedExtra = static_cast<std::uint32_t>(extra);
        entry.decompressedLength = 3;
        entry.qcmpLengthBytes = compressed + extra;
        entry.storedLengthBytes = nominalStored;
        const sdie::BigEntryLayout entryLayout =
            sdie::resolveBigEntryLayout(entry, magicOffset, big.size());
        passed &= check(entryLayout.prefixLengthBytes == prefix.size() &&
                            entryLayout.qcmpReadLengthBytes == compressed + extra &&
                            entryLayout.storedLengthBytes ==
                                prefix.size() + compressed + extra,
                        "synthetic prefix plus QCMP entry layout");
        const sdie::QcmpResult result = sdie::decompressQcmp(
            big.data() + entryLayout.qcmpOffsetBytes,
            static_cast<std::size_t>(entryLayout.qcmpReadLengthBytes));
        passed &= check(result.success && asString(result.data) == "ABC",
                        "QCMP decompression from magic after prefix");
        passed &= check(result.header.compressedSize ==
                                static_cast<std::int64_t>(compressed) &&
                            result.header.uncompressedSize == 3 &&
                            result.consumedCompressedBytes == compressed &&
                            result.trailingCompressedBytes == 0,
                        "QCMP header sizes and consumed bytes after prefix");
    }

    // --- Resource signature classification ---
    {
        auto classify = [](const std::vector<std::uint8_t>& bytes) {
            return sdie::classifyResource(bytes.data(), bytes.size()).kind;
        };
        passed &= check(classify({0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A}) ==
                            sdie::ResourceKind::PngImage,
                        "PNG signature");
        passed &= check(classify({0xFF, 0xD8, 0xFF, 0xE0}) ==
                            sdie::ResourceKind::JpegImage,
                        "JPEG signature");
        const std::string xml = "<?xml version=\"1.0\"?><root/>";
        passed &= check(classify({xml.begin(), xml.end()}) == sdie::ResourceKind::XmlText,
                        "XML signature");
        const std::string json = "  {\"key\": 1}";
        passed &= check(classify({json.begin(), json.end()}) == sdie::ResourceKind::JsonText,
                        "JSON signature");
        const std::string text = "plain readable text\n";
        passed &= check(classify({text.begin(), text.end()}) ==
                            sdie::ResourceKind::PlainText,
                        "plain text signature");
        passed &= check(classify({'B', 'I', 'K', 'i', 0, 0}) ==
                            sdie::ResourceKind::BinkVideo,
                        "Bink signature");
        passed &= check(classify({'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E'}) ==
                            sdie::ResourceKind::RiffWaveAudio,
                        "RIFF/WAVE signature");
        passed &= check(classify({'B', 'K', 'H', 'D', 0, 0}) ==
                            sdie::ResourceKind::WwiseSoundBank,
                        "Wwise BKHD signature");
        passed &= check(classify({'A', 'K', 'P', 'K', 0, 0}) ==
                            sdie::ResourceKind::WwisePackage,
                        "Wwise AKPK signature");
        passed &= check(classify({0x01, 0x02, 0x03, 0x04}) ==
                            sdie::ResourceKind::Unknown,
                        "unknown signature");
        passed &= check(classify({}) == sdie::ResourceKind::Unknown,
                        "empty payload signature");

        // Synthetic DDS with DX10 extension header.
        std::vector<std::uint8_t> dds(148, 0);
        std::copy_n("DDS ", 4, dds.begin());
        auto putLe32 = [&](std::size_t offset, std::uint32_t value) {
            for (int index = 0; index < 4; ++index) {
                dds[offset + static_cast<std::size_t>(index)] =
                    static_cast<std::uint8_t>(value >> (index * 8));
            }
        };
        putLe32(4, 124);
        putLe32(12, 256); // height
        putLe32(16, 512); // width
        putLe32(28, 9);   // mipmaps
        putLe32(76, 32);  // pixel format size
        std::copy_n("DX10", 4, dds.begin() + 84);
        putLe32(128, 98); // DXGI_FORMAT_BC7_UNORM
        putLe32(132, 3);  // TEXTURE2D
        putLe32(140, 1);  // array size
        const sdie::ResourceClassification ddsResult =
            sdie::classifyResource(dds.data(), dds.size());
        passed &= check(ddsResult.kind == sdie::ResourceKind::DdsTexture, "DDS signature");
        passed &= check(ddsResult.dds.has_value() && ddsResult.dds->width == 512 &&
                            ddsResult.dds->height == 256 &&
                            ddsResult.dds->mipMapCount == 9 &&
                            ddsResult.dds->fourCc == "DX10" &&
                            ddsResult.dds->hasDx10Header &&
                            ddsResult.dds->dxgiFormat == 98,
                        "DDS header metadata");
        std::vector<std::uint8_t> badDds = dds;
        badDds[4] = 0;
        passed &= check(classify(badDds) != sdie::ResourceKind::DdsTexture,
                        "DDS invalid header size rejection");
        std::vector<std::uint8_t> embeddedPayload = {0x7A, 0x6B, 0xCE, 0x90,
                                                     0x5C, 0, 0, 0,
                                                     0x5C, 0, 0, 0,
                                                     0, 0, 0, 0};
        embeddedPayload.insert(embeddedPayload.end(), dds.begin(), dds.end());
        const auto embedded = sdie::findEmbeddedImage(
            embeddedPayload.data(), embeddedPayload.size());
        passed &= check(embedded.has_value() &&
                            embedded->kind == sdie::ResourceKind::DdsTexture &&
                            embedded->offset == 16 &&
                            embedded->dds.has_value() &&
                            embedded->dds->width == 512,
                        "embedded DDS signature search");
        const sdie::ChunkHeaderInfo chunk = sdie::parseChunkHeader(
            embeddedPayload.data(), embeddedPayload.size());
        passed &= check(chunk.present && chunk.typeId == 0x90CE6B7AU &&
                            chunk.declaredSize1 == 0x5C &&
                            chunk.declaredSize2 == 0x5C &&
                            chunk.sizesWithinPayload,
                        "uncompressed chunk header parsing");
        std::vector<std::uint8_t> embeddedPng(20, 0);
        const std::array<std::uint8_t, 8> pngMagic = {
            0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
        std::copy(pngMagic.begin(), pngMagic.end(), embeddedPng.begin() + 4);
        embeddedPng[15] = 13;
        std::copy_n("IHDR", 4, embeddedPng.begin() + 16);
        // Too short for IHDR dimensions: must not be accepted.
        passed &= check(!sdie::findEmbeddedImage(embeddedPng.data(), embeddedPng.size()),
                        "truncated embedded PNG rejection");
    }

    {
        auto makeDds = [](std::uint32_t width, std::uint32_t height,
                          const char* fourCc, std::size_t payloadSize) {
            std::vector<std::uint8_t> dds(128 + payloadSize, 0);
            std::copy_n("DDS ", 4, dds.begin());
            auto put = [&](std::size_t offset, std::uint32_t value) {
                for (int i = 0; i < 4; ++i)
                    dds[offset + static_cast<std::size_t>(i)] =
                        static_cast<std::uint8_t>(value >> (i * 8));
            };
            put(4, 124); put(12, height); put(16, width); put(76, 32);
            if (fourCc != nullptr) std::copy_n(fourCc, 4, dds.begin() + 84);
            return dds;
        };
        auto put32 = [](std::vector<std::uint8_t>& bytes, std::size_t offset,
                        std::uint32_t value) {
            for (int i = 0; i < 4; ++i)
                bytes[offset + static_cast<std::size_t>(i)] =
                    static_cast<std::uint8_t>(value >> (i * 8));
        };
        // DXT1: red endpoint, all indices 0.
        auto dxt1 = makeDds(4, 4, "DXT1", 8);
        dxt1[128] = 0x00; dxt1[129] = 0xF8;
        auto decoded = sdie::decodeDdsTexture(dxt1.data(), dxt1.size());
        passed &= check(decoded.success && decoded.texture.rgba.size() == 64 &&
                            decoded.texture.rgba[0] == 255 &&
                            decoded.texture.rgba[1] == 0 &&
                            decoded.texture.rgba[3] == 255,
                        "DXT1 decode");
        // DXT3 explicit alpha 0xF, green endpoint.
        auto dxt3 = makeDds(4, 4, "DXT3", 16);
        for (int i = 0; i < 8; ++i) dxt3[128 + i] = 0xFF;
        dxt3[136] = 0xE0; dxt3[137] = 0x07;
        decoded = sdie::decodeDdsTexture(dxt3.data(), dxt3.size());
        passed &= check(decoded.success && decoded.texture.rgba[1] == 255 &&
                            decoded.texture.rgba[3] == 255,
                        "DXT3 decode");
        // DXT5 alpha endpoint 255, indices 0, blue endpoint.
        auto dxt5 = makeDds(4, 4, "DXT5", 16);
        dxt5[128] = 255; dxt5[136] = 0x1F;
        decoded = sdie::decodeDdsTexture(dxt5.data(), dxt5.size());
        passed &= check(decoded.success && decoded.texture.rgba[2] == 255 &&
                            decoded.texture.rgba[3] == 255,
                        "DXT5 decode");
        // Uncompressed BGRA masks.
        auto bgra = makeDds(2, 1, nullptr, 8);
        put32(bgra, 20, 8); put32(bgra, 88, 32);
        put32(bgra, 92, 0x00FF0000); put32(bgra, 96, 0x0000FF00);
        put32(bgra, 100, 0x000000FF); put32(bgra, 104, 0xFF000000);
        bgra[128] = 10; bgra[129] = 20; bgra[130] = 30; bgra[131] = 40;
        decoded = sdie::decodeDdsTexture(bgra.data(), bgra.size());
        passed &= check(decoded.success && decoded.texture.rgba[0] == 30 &&
                            decoded.texture.rgba[1] == 20 &&
                            decoded.texture.rgba[2] == 10 &&
                            decoded.texture.rgba[3] == 40,
                        "uncompressed BGRA decode");
        // BC7 passthrough for native Metal upload.
        std::vector<std::uint8_t> bc7(148 + 16, 0);
        std::copy_n("DDS ", 4, bc7.begin());
        auto putBc7 = [&](std::size_t offset, std::uint32_t value) {
            put32(bc7, offset, value);
        };
        putBc7(4, 124); putBc7(12, 4); putBc7(16, 4); putBc7(76, 32);
        std::copy_n("DX10", 4, bc7.begin() + 84);
        putBc7(128, 98);
        decoded = sdie::decodeDdsTexture(bc7.data(), bc7.size());
        passed &= check(decoded.success && decoded.texture.isBc7 &&
                            decoded.texture.bc7Blocks.size() == 16,
                        "BC7 passthrough");
        passed &= check(!sdie::decodeDdsTexture(dxt1.data(), 132).success,
                        "truncated DDS rejection");
    }


    // --- Chunk tree parsing and geometry candidates ---
    {
        passed &= check(sdie::isKnownChunkTypeId(0x90CE6B7AU) &&
                            sdie::isKnownChunkTypeId(0xAEDF1081U) &&
                            !sdie::isKnownChunkTypeId(0x12345678U),
                        "known chunk type IDs");

        // Parent payload: 8 junk bytes, then a vertex chunk and an index
        // chunk; plus a second top-level chunk after the parent.
        std::vector<std::uint8_t> parentPayload(8, 0xAB);
        const auto vertexChunk = makeChunk(0x1418DD74U, makeVertexPayload(24));
        const auto indexChunk = makeChunk(0x12345678U, makeIndexPayload());
        parentPayload.insert(parentPayload.end(), vertexChunk.begin(), vertexChunk.end());
        parentPayload.insert(parentPayload.end(), indexChunk.begin(), indexChunk.end());
        std::vector<std::uint8_t> data = makeChunk(0x90CE6B7AU, parentPayload, 7);
        const auto sibling = makeChunk(0x8ACF9964U, {1, 2, 3, 4});
        data.insert(data.end(), sibling.begin(), sibling.end());

        const sdie::ChunkTreeResult tree = sdie::parseChunkTree(data.data(), data.size());
        passed &= check(tree.success, "chunk tree parses nested chunks");
        passed &= check(tree.topLevelCount == 2 && tree.chunkCount == 4,
                        "chunk tree counts top-level and nested chunks");
        passed &= check(tree.maxDepth == 2, "chunk tree max depth");
        passed &= check(tree.trailingBytes == 0, "chunk tree has no trailing bytes");
        passed &= check(tree.roots.size() == 2 &&
                            tree.roots[0].children.size() == 2 &&
                            tree.roots[0].fourthWord == 7 &&
                            tree.roots[0].totalSize == tree.roots[0].payloadSize + 16,
                        "chunk tree structure and header fields");
        passed &= check(tree.typeFrequencies.size() == 4,
                        "chunk type frequency statistics");
        passed &= check(tree.vertexCandidateCount == 1 &&
                            tree.indexCandidateCount == 1 &&
                            tree.modelCandidateCount == 1,
                        "vertex, index and model-container candidates");
        bool vertexOk = false;
        bool indexOk = false;
        for (const auto& candidate : tree.candidates) {
            passed &= check(candidate.score >= 60 && candidate.score <= 100 &&
                                !candidate.reason.empty(),
                            "candidate score and reason present");
            if (candidate.kind == sdie::GeometryCandidateKind::VertexBuffer) {
                vertexOk = candidate.stride == 12 && candidate.elementCount == 24 &&
                           candidate.extentX > 0.0F && candidate.extentZ > 0.0F;
            }
            if (candidate.kind == sdie::GeometryCandidateKind::IndexBuffer) {
                indexOk = candidate.elementCount == 36 && candidate.maxIndex < 36;
            }
        }
        passed &= check(vertexOk, "vertex candidate stride/count/extent");
        passed &= check(indexOk, "index candidate count/max");

        const std::string summary = sdie::summarizeChunkTree(tree);
        passed &= check(summary.find('\n') == std::string::npos &&
                            summary.find("chunks=4") != std::string::npos &&
                            summary.find("depth=2") != std::string::npos &&
                            summary.find("0x90CE6B7A:1") != std::string::npos &&
                            summary.find("candidates=3") != std::string::npos,
                        "chunk summary is compact and one-line");

        // C bridge with the exact Swift-facing signature.
        std::array<char, 512> summaryBuffer{};
        int bridgeChunks = -1;
        int bridgeDepth = -1;
        int bridgeCandidates = -1;
        const int bridgeStatus = sdie_analyze_chunks(
            data.data(), data.size(), summaryBuffer.data(), summaryBuffer.size(),
            &bridgeChunks, &bridgeDepth, &bridgeCandidates);
        passed &= check(bridgeStatus == 1 && bridgeChunks == 4 && bridgeDepth == 2 &&
                            bridgeCandidates == 3 &&
                            std::string(summaryBuffer.data()) == summary,
                        "chunk C bridge counts and summary");
        std::array<char, 8> tinyBuffer{};
        passed &= check(sdie_analyze_chunks(data.data(), data.size(), tinyBuffer.data(),
                                            tinyBuffer.size(), nullptr, nullptr,
                                            nullptr) == 1 &&
                            tinyBuffer.back() == '\0',
                        "chunk C bridge truncates safely and accepts null outs");
        passed &= check(sdie_analyze_chunks(nullptr, 0, summaryBuffer.data(),
                                            summaryBuffer.size(), &bridgeChunks,
                                            &bridgeDepth, &bridgeCandidates) == 0 &&
                            bridgeChunks == 0 && bridgeDepth == 0 &&
                            bridgeCandidates == 0,
                        "chunk C bridge rejects empty input with zero counts");

        // Caps: depth 1 keeps only top-level chunks, chunk cap stops early.
        sdie::ChunkParseOptions shallow;
        shallow.maxDepth = 1;
        const auto shallowTree = sdie::parseChunkTree(data.data(), data.size(), shallow);
        passed &= check(shallowTree.chunkCount == 2 && shallowTree.maxDepth == 1,
                        "chunk depth cap");
        sdie::ChunkParseOptions capped;
        capped.maxChunks = 2;
        const auto cappedTree = sdie::parseChunkTree(data.data(), data.size(), capped);
        passed &= check(cappedTree.chunkCount <= 2 && cappedTree.chunkCapReached,
                        "chunk count cap");
    }
    {
        // Broken sizes must fail/skip cleanly, never read out of bounds.
        const auto mismatched = makeChunkRaw(0x90CE6B7AU, 4, 8, {1, 2, 3, 4});
        passed &= check(!sdie::parseChunkTree(mismatched.data(), mismatched.size()).success,
                        "chunk size1/size2 mismatch rejection");
        const auto oversized = makeChunkRaw(0x90CE6B7AU, 100000, 100000, {1, 2, 3, 4});
        passed &= check(!sdie::parseChunkTree(oversized.data(), oversized.size()).success,
                        "chunk declared size beyond buffer rejection");
        const std::vector<std::uint8_t> truncated = {0x7A, 0x6B, 0xCE, 0x90, 4, 0, 0, 0};
        passed &= check(!sdie::parseChunkTree(truncated.data(), truncated.size()).success,
                        "truncated chunk header rejection");
        passed &= check(!sdie::parseChunkTree(nullptr, 0).success,
                        "null chunk data rejection");

        // Broken nested headers are skipped; the parent still parses.
        std::vector<std::uint8_t> parentPayload;
        const auto brokenChild = makeChunkRaw(0x1418DD74U, 9999, 9999, {1, 2, 3, 4});
        parentPayload.insert(parentPayload.end(), brokenChild.begin(), brokenChild.end());
        const auto parent = makeChunk(0x90CE6B7AU, parentPayload);
        const auto parentTree = sdie::parseChunkTree(parent.data(), parent.size());
        passed &= check(parentTree.success && parentTree.chunkCount == 1,
                        "broken nested chunk skipped safely");

        // Valid chunk followed by garbage: success with trailing bytes.
        std::vector<std::uint8_t> withTail = makeChunk(0x5E73CDD7U, {9, 9, 9, 9});
        withTail.insert(withTail.end(), {0xFF, 0xFF, 0xFF, 0xFF, 1, 2, 3});
        const auto tailTree = sdie::parseChunkTree(withTail.data(), withTail.size());
        passed &= check(tailTree.success && tailTree.chunkCount == 1 &&
                            tailTree.trailingBytes == 7 && !tailTree.warnings.empty(),
                        "trailing garbage after valid chunk reported");

        // Implausible payloads must not become geometry candidates:
        // NaN floats are not vertices, huge uint16 values are not indices.
        std::vector<std::uint8_t> nanPayload;
        for (int index = 0; index < 36; ++index) {
            appendLe32(nanPayload, 0x7FC00000U);
        }
        const auto nanChunk = makeChunk(0xE7F23AEEU, nanPayload);
        const auto nanTree = sdie::parseChunkTree(nanChunk.data(), nanChunk.size());
        passed &= check(nanTree.success && nanTree.vertexCandidateCount == 0,
                        "NaN payload is not a vertex candidate");
        std::vector<std::uint8_t> hugeIndexPayload;
        for (std::uint32_t index = 0; index < 36; ++index) {
            const auto value = static_cast<std::uint16_t>(60000 - index);
            hugeIndexPayload.push_back(static_cast<std::uint8_t>(value & 0xFFU));
            hugeIndexPayload.push_back(static_cast<std::uint8_t>(value >> 8));
        }
        const auto hugeIndexChunk = makeChunk(0xCDBFA090U, hugeIndexPayload);
        const auto hugeIndexTree =
            sdie::parseChunkTree(hugeIndexChunk.data(), hugeIndexChunk.size());
        passed &= check(hugeIndexTree.success && hugeIndexTree.indexCandidateCount == 0,
                        "implausible max index is not an index candidate");
    }


    // --- Perm/temp synthetic fixture (no game data) ---
    {
        auto resourceChunk = [](std::uint32_t type, std::uint32_t resourceId,
                                const std::vector<std::uint8_t>& fields) {
            std::vector<std::uint8_t> payload;
            for (int i = 0; i < 7; ++i)
                appendLe32(payload, i == 3 ? resourceId : 0);
            const char name[36] = "synthetic";
            payload.insert(payload.end(), name, name + 36);
            payload.insert(payload.end(), fields.begin(), fields.end());
            return makeChunk(type, payload);
        };
        auto words = [](const std::vector<std::int32_t>& values) {
            std::vector<std::uint8_t> bytes;
            for (auto value : values)
                appendLe32(bytes, static_cast<std::uint32_t>(value));
            return bytes;
        };
        std::vector<std::uint8_t> perm;
        // Material 77 -> diffuse texture 42.
        {
            // Real material layout (census 24.12.2026): 8-word
            // header, then 32-byte parameter records
            // [paramHash, w1, 0,0,0,0, valueId, typeTag];
            // typeTag 0x8B43FABF = texture.
            auto fields = words({0, 0, 0, 0, 1, 0, 0, 0});
            auto slot = words({static_cast<std::int32_t>(0xDCE06689U),
                               0, 0, 0, 0, 0, 42,
                               static_cast<std::int32_t>(0x8B43FABFU)});
            fields.insert(fields.end(), slot.begin(), slot.end());
            auto chunk = resourceChunk(0xF5F8516FU, 77, fields);
            perm.insert(perm.end(), chunk.begin(), chunk.end());
        }
        // Streams: vertex 10 (stride 16, int16 scaled), uv 11, index 12.
        auto streamChunk = [&](std::uint32_t id, std::int32_t stride,
                               std::int32_t count,
                               const std::vector<std::uint8_t>& data) {
            std::vector<std::int32_t> header(32, 0);
            header[3] = stride;
            header[4] = count;
            auto fields = words(header);
            fields.insert(fields.end(), data.begin(), data.end());
            auto chunk = resourceChunk(0x7A971479U, id, fields);
            perm.insert(perm.end(), chunk.begin(), chunk.end());
        };
        std::vector<std::uint8_t> vertexData;
        const std::int16_t positions[3][3] = {{0, 0, 0}, {16384, 0, 0}, {0, 16384, 0}};
        for (auto& position : positions) {
            for (auto component : position) {
                const auto raw = static_cast<std::uint16_t>(component);
                vertexData.push_back(static_cast<std::uint8_t>(raw));
                vertexData.push_back(static_cast<std::uint8_t>(raw >> 8));
            }
            vertexData.insert(vertexData.end(), 10, 0);
        }
        streamChunk(10, 16, 3, vertexData);
        std::vector<std::uint8_t> uvData;
        for (int i = 0; i < 3; ++i) {
            uvData.insert(uvData.end(), {0, 0, 0, 0x3C}); // half 0, half 1
        }
        streamChunk(11, 4, 3, uvData);
        streamChunk(12, 2, 3, {0, 0, 1, 0, 2, 0});
        // MeshInfo: one mesh, material 77, streams 12/10/11, one triangle.
        {
            std::vector<std::int32_t> fields(15 + 17, 0);
            fields[15 + 1] = 1;
            auto bytes = words(fields);
            appendLe32(bytes, 4); // offset to entry after the offset list
            std::vector<std::int32_t> entry(36, 0);
            entry[3] = 77;
            entry[11] = 12;
            entry[15] = 10;
            entry[23] = 11;
            entry[29] = 0;
            entry[30] = 1;
            auto entryBytes = words(entry);
            bytes.insert(bytes.end(), entryBytes.begin(), entryBytes.end());
            auto chunk = resourceChunk(0x6DF963B3U, 99, bytes);
            perm.insert(perm.end(), chunk.begin(), chunk.end());
        }
        // Texture descriptor 42: DXT1, vn[3] = 64 | 64<<16, payload at
        // absolute temp offset 16 (after the 16-byte temp header).
        {
            std::vector<std::int32_t> vn(55, 0);
            vn[1] = 1;
            vn[3] = 64 | (64 << 16);
            vn[12] = 16;
            vn[13] = 2048;
            auto fields = words(vn);
            fields.insert(fields.end(), 4, 0);
            auto chunk = resourceChunk(0xCDBFA090U, 42, fields);
            passed &= check(chunk.size() == 304, "texture descriptor is 304 bytes");
            perm.insert(perm.end(), chunk.begin(), chunk.end());
        }
        // Temp is a SEPARATE entry: 16-byte 0x5E73CDD7 header + DXT1.
        std::vector<std::uint8_t> temp;
        appendLe32(temp, 0x5E73CDD7U);
        temp.insert(temp.end(), 12, 0);
        temp.insert(temp.end(), 2048, 0xFF);
        passed &= check(sdie::isTempPayload(temp.data(), temp.size()) &&
                            !sdie::isTempPayload(perm.data(), perm.size()),
                        "temp payload header recognized");
        passed &= check(sdie::permTempRequiredSize(perm.data(), perm.size()) ==
                            temp.size(),
                        "perm/temp pairing size = max(vn12+vn13)");
        const auto result = sdie::parsePermTempPair(
            perm.data(), perm.size(), temp.data(), temp.size());
        passed &= check(result.tempPaired &&
                            result.tempRequiredSize == temp.size(),
                        "perm/temp pair reported");
        passed &= check(result.success, "perm/temp parse succeeds");
        passed &= check(result.textureDescriptors == 1 &&
                            result.textures.size() == 1,
                        "perm/temp texture extracted");
        if (!result.textures.empty()) {
            passed &= check(result.textures[0].width == 64 &&
                                result.textures[0].height == 64 &&
                                result.textures[0].rgba.size() == 64 * 64 * 4,
                            "perm/temp texture dimensions and RGBA size");
        }
        passed &= check(result.materialSlots.size() == 1 &&
                            result.materialSlots[0].slotType == 0xDCE06689U &&
                            result.materialSlots[0].textureId == 42 &&
                            result.diffuseMappedMeshes == 1,
                        "perm/temp material slots and diffuse mapping reported");
        passed &= check(sdie::textureNameScore("OBJ_LANTERNRED001_D") >
                            sdie::textureNameScore("MINIMAP_CELL_15") &&
                        sdie::textureNameScore("BUILDING_WALL_D") >
                            sdie::textureNameScore("FX_DECL_BULLETWOOD_N_01"),
                        "visible diffuse texture names outrank minimap/FX");
        passed &= check(result.materialChunks == 1 && result.streamChunks == 3 &&
                            result.meshInfoChunks == 1,
                        "perm/temp chunk counts");
        passed &= check(result.meshes.size() == 1, "perm/temp mesh extracted");
        if (!result.meshes.empty()) {
            const auto& mesh = result.meshes[0];
            passed &= check(mesh.vertices.size() == 3 &&
                                mesh.indices.size() == 3 &&
                                mesh.textureIndex == 0 &&
                                mesh.diffuseTextureId == 42,
                            "perm/temp mesh streams and material mapping");
            passed &= check(nearlyEqual(mesh.vertices[1].position[0], 4.0) &&
                                nearlyEqual(mesh.vertices[2].position[1], 4.0) &&
                                nearlyEqual(mesh.vertices[0].uv[1], 1.0),
                            "perm/temp vertex and UV decoding");
        }
        const auto blob = sdie::serializePermTemp(result);
        passed &= check(blob.size() > 4 && blob[0] == 'S' && blob[1] == 'D' &&
                            blob[2] == 'P' && blob[3] == 'T',
                        "perm/temp blob magic");
        // Missing/truncated temp must be reported, not crash; the mesh
        // still parses from perm alone.
        const auto truncated = sdie::parsePermTempPair(
            perm.data(), perm.size(), temp.data(), 16);
        passed &= check(truncated.textures.empty() &&
                            !truncated.errors.empty() &&
                            truncated.meshes.size() == 1,
                        "perm/temp truncated temp reported, mesh kept");
        const auto noTemp = sdie::parsePermTempPair(
            perm.data(), perm.size(), nullptr, 0);
        passed &= check(noTemp.textures.empty() && !noTemp.tempPaired,
                        "perm without temp entry yields no textures");
    }

    if (!passed) {
        return 1;
    }

    // --- 1.3.0: separate perm/temp entries, direct BC decode ---
    {
        // ATI2/BC5 decodes to RG channels.
        std::vector<std::uint8_t> ati2(16, 0);
        ati2[0] = 200; ati2[1] = 200; ati2[8] = 40; ati2[9] = 40;
        const auto decodedAti2 =
            sdie::decodeBcTexture(ati2.data(), ati2.size(), 4, 4, 5);
        passed &= check(decodedAti2.success &&
                            decodedAti2.texture.rgba.size() == 4 * 4 * 4 &&
                            decodedAti2.texture.rgba[0] == 200 &&
                            decodedAti2.texture.rgba[1] == 40,
                        "ATI2/BC5 decode");

        auto resourceChunk = [](std::uint32_t type, std::uint32_t resourceId,
                                const std::string& name,
                                const std::vector<std::uint8_t>& fields) {
            std::vector<std::uint8_t> payload;
            for (int i = 0; i < 7; ++i)
                appendLe32(payload, i == 3 ? resourceId : 0);
            char nameBuffer[36] = {};
            std::memcpy(nameBuffer, name.data(),
                        std::min(name.size(), std::size_t(35)));
            payload.insert(payload.end(), nameBuffer, nameBuffer + 36);
            payload.insert(payload.end(), fields.begin(), fields.end());
            return makeChunk(type, payload);
        };
        auto words = [](const std::vector<std::int32_t>& values) {
            std::vector<std::uint8_t> bytes;
            for (auto value : values)
                appendLe32(bytes, static_cast<std::uint32_t>(value));
            return bytes;
        };
        // Non-square DXT5 128x64: base mip 8192 bytes, mip chain 10912.
        std::vector<std::uint8_t> perm;
        {
            auto fields = words({0, 0, 0, 0, 2, 0, 0, 0});
            auto slotA = words({static_cast<std::int32_t>(0xCB460EC7U),
                                0, 0, 0, 0, 0, 999,
                                static_cast<std::int32_t>(0x8B43FABFU)});
            auto slotB = words({static_cast<std::int32_t>(0xDCE06689U),
                                0, 0, 0, 0, 0, 42,
                                static_cast<std::int32_t>(0x8B43FABFU)});
            fields.insert(fields.end(), slotA.begin(), slotA.end());
            fields.insert(fields.end(), slotB.begin(), slotB.end());
            auto material = resourceChunk(0xF5F8516FU, 77, "mat", fields);
            perm.insert(perm.end(), material.begin(), material.end());
            std::vector<std::int32_t> vn(55, 0);
            vn[1] = 3;                      // DXT5
            vn[3] = 128 | (64 << 16);       // width | height << 16
            vn[12] = 16;                    // after temp header
            vn[13] = 10912;                 // base + mips
            auto texFields = words(vn);
            texFields.insert(texFields.end(), 4, 0);
            auto texture = resourceChunk(0xCDBFA090U, 42,
                                         "SRF_BRICKWALLOLD001_D", texFields);
            perm.insert(perm.end(), texture.begin(), texture.end());
        }
        std::vector<std::uint8_t> temp;
        appendLe32(temp, 0x5E73CDD7U);
        temp.insert(temp.end(), 12, 0);
        // Smooth BC3 blocks: alpha endpoints + colour endpoints.
        for (int by = 0; by < 16; ++by)
            for (int bx = 0; bx < 32; ++bx) {
                temp.push_back(255); temp.push_back(255);
                temp.insert(temp.end(), 6, 0);
                const std::uint16_t c0 = static_cast<std::uint16_t>(
                    ((8 + bx / 2) << 11) | ((20 + by) << 5) | 8);
                temp.push_back(std::uint8_t(c0));
                temp.push_back(std::uint8_t(c0 >> 8));
                temp.push_back(std::uint8_t(c0));
                temp.push_back(std::uint8_t(c0 >> 8));
                temp.insert(temp.end(), 4, 0);
            }
        temp.resize(16 + 10912, 0); // mip tail
        passed &= check(sdie::permTempRequiredSize(perm.data(), perm.size()) ==
                            temp.size(),
                        "non-square pair size matches temp entry");
        const auto result = sdie::parsePermTempPair(
            perm.data(), perm.size(), temp.data(), temp.size());
        passed &= check(result.textures.size() == 1 &&
                            result.textures[0].width == 128 &&
                            result.textures[0].height == 64 &&
                            result.textures[0].formatCode == 3 &&
                            result.textures[0].validationScore >= 90 &&
                            result.textures[0].variants.size() == 1,
                        "DXT5 non-square direct decode validated");
        passed &= check(result.textures.size() == 1 &&
                            result.textures[0].bcBlocks.size() == 10912,
                        "raw BC mip chain kept for native upload");
        const auto blob8 = sdie::serializePermTemp(result);
        passed &= check(blob8.size() > 8 && blob8[4] == 8,
                        "perm/temp blob version 8");
        passed &= check(result.materialSlots.size() == 2,
                        "material slots reported for diffuse choice");
    }

    {
        std::vector<std::uint8_t> smooth(64 * 64 * 4, 0);
        std::vector<std::uint8_t> noise(64 * 64 * 4, 0);
        std::uint32_t rng = 12345;
        for (std::size_t i = 0; i < 64 * 64; ++i) {
            smooth[i * 4] = std::uint8_t((i % 64) * 2);
            smooth[i * 4 + 1] = std::uint8_t((i / 64) * 2);
            smooth[i * 4 + 2] = 80;
            smooth[i * 4 + 3] = 255;
            for (int ch = 0; ch < 3; ++ch) {
                rng = rng * 1664525u + 1013904223u;
                noise[i * 4 + ch] = std::uint8_t(rng >> 24);
            }
            noise[i * 4 + 3] = 255;
        }
        check(sdie::imageSmoothnessScore(smooth.data(), 64, 64) >= 80,
               "smooth image scores high");
        check(sdie::imageSmoothnessScore(noise.data(), 64, 64) < 50,
               "noise image scores low");
    }

    // --- 1.6.0: scene chunk 0x7480E00B placement parser ---
    {
        // R=1 ref, I=2 instances (root + one prop), C2=0, C3=1.
        // total = 192 + 0 + 112 - 16 + 160 + 96 = 544 (like entry 2033).
        std::vector<std::uint8_t> perm(544, 0);
        auto put32 = [&](std::size_t off, std::uint32_t v) {
            for (int i = 0; i < 4; ++i)
                perm[off + std::size_t(i)] = std::uint8_t(v >> (i * 8));
        };
        auto putF = [&](std::size_t off, float v) {
            std::uint32_t bits = 0;
            std::memcpy(&bits, &v, 4);
            put32(off, bits);
        };
        put32(0, 0x7480E00BU);
        put32(4, 544 - 16);
        put32(8, 544 - 16);
        put32(16 + 12, 777); // resource id
        std::memcpy(perm.data() + 44, "NP_TEST", 7);
        put32(80, 1 | (2u << 16)); // R=1, I=2
        put32(84, 0 | (1u << 16)); // C2=0, C3=1
        // refsStart=192 -> off0=88; instancesStart=288 -> off1=196;
        // boxesStart=448 -> off2=352.
        put32(88, 88); put32(92, 196); put32(96, 352);
        const float bbox[6] = {959, -340, 10, 1063, -126, 147};
        for (int i = 0; i < 6; ++i) putF(112 + std::size_t(i) * 4, bbox[i]);
        put32(192 + 12, 4242); // ref model id
        std::memcpy(perm.data() + 192 + 32, "LOB_Stall_A", 11);
        // Instance 1 at 288+80=368: w3 = refsStart-28-offset = -204.
        put32(368, 99); put32(368 + 8, 15);
        put32(368 + 12, static_cast<std::uint32_t>(-204));
        for (int i = 0; i < 16; ++i)
            putF(368 + 16 + std::size_t(i) * 4, (i % 5 == 0) ? 1.0f : 0.0f);
        putF(368 + 16 + 12 * 4, 1011.4f);
        putF(368 + 16 + 13 * 4, -233.6f);
        putF(368 + 16 + 14 * 4, 78.7f);
        const float box[6] = {-52, -106, -68, 52, 106, 68};
        for (int i = 0; i < 3; ++i) putF(448 + 48 + std::size_t(i) * 4, box[i]);
        for (int i = 0; i < 3; ++i)
            putF(448 + 48 + 16 + std::size_t(i) * 4, box[3 + i]);
        const auto scenes = sdie::parseSceneChunks(perm.data(), perm.size());
        passed &= check(scenes.size() == 1 && scenes[0].name == "NP_TEST" &&
                            scenes[0].resourceId == 777 &&
                            scenes[0].sizeFormulaOk,
                        "scene chunk header and size formula");
        passed &= check(scenes.size() == 1 && scenes[0].refs.size() == 1 &&
                            scenes[0].refs[0].modelId == 4242 &&
                            scenes[0].refs[0].name == "LOB_Stall_A" &&
                            scenes[0].instances.size() == 2 &&
                            scenes[0].instances[0].refIndex == -1 &&
                            scenes[0].instances[1].refIndex == 0 &&
                            scenes[0].instances[1].w2 == 15 &&
                            nearlyEqual(scenes[0].instances[1].matrix[12], 1011.4, 0.01) &&
                            nearlyEqual(scenes[0].instances[1].box[5], 68.0),
                        "scene refs, instances, matrix and box");
        passed &= check(sdie::parseSceneChunks(nullptr, 0).empty() &&
                            sdie::parseSceneChunks(perm.data(), 100).empty(),
                        "scene parser rejects truncated input");
        if (!passed) return 1;
    }
    // Havok animation (1.7.0): synthetic skeleton + spline clip in
    // the verified packfile layout (no proprietary assets).
    {
        auto put32 = [](std::vector<std::uint8_t>& buf, std::size_t at,
                        std::uint32_t v) {
            for (int i = 0; i < 4; ++i)
                buf[at + i] = static_cast<std::uint8_t>(v >> (8 * i));
        };
        auto putF = [&](std::vector<std::uint8_t>& buf, std::size_t at,
                        float v) {
            std::uint32_t bits = 0;
            std::memcpy(&bits, &v, 4);
            put32(buf, at, bits);
        };
        // Skeleton chunk: 3 bones, names after rig name, ref pose.
        std::vector<std::uint8_t> skelChunk(80 + 1400, 0);
        put32(skelChunk, 4, static_cast<std::uint32_t>(skelChunk.size() - 16));
        auto* pack = skelChunk.data() + 80;
        put32(skelChunk, 80 + 416, 3);
        const std::int16_t parents[3] = {-1, 0, 1};
        std::memcpy(pack + 512, parents, sizeof(parents));
        const char* names = "hkaSkeleton\0TestRig\0BoneA\0BoneB\0BoneC\0";
        std::memcpy(pack + 600, names, 38);
        for (int i = 0; i < 3; ++i) {
            const std::size_t at = 80 + 1024 + std::size_t(i) * 48;
            putF(skelChunk, at + 8, i == 0 ? 0.0F : 1.0F); // pos z
            putF(skelChunk, at + 28, 1.0F);                // quat w
            putF(skelChunk, at + 32, 1.0F);
            putF(skelChunk, at + 36, 1.0F);
            putF(skelChunk, at + 40, 1.0F);
        }
        sdie::Skeleton skeleton;
        passed &= check(sdie::parseSkeletonChunk(
                            skelChunk.data(), skelChunk.size(), skeleton) &&
                            skeleton.boneCount() == 3 &&
                            skeleton.boneIndex("BoneB") == 1 &&
                            skeleton.parents[2] == 1,
                        "havok skeleton chunk parses");
        passed &= check(!sdie::parseSkeletonChunk(skelChunk.data(), 100,
                                                  skeleton),
                        "havok skeleton rejects truncated chunk");
        // Reference pose skinning matrices are identity.
        sdie::AnimPose refPose;
        passed &= check(sdie::samplePoseBlend(skeleton, nullptr, 0, true,
                                              nullptr, 0, true, 0, refPose),
                        "havok reference pose samples");
        const auto refMats = sdie::skinMatrices(skeleton, refPose);
        passed &= check(refMats.size() == 3 &&
                            nearlyEqual(refMats[1][0], 1.0) &&
                            nearlyEqual(refMats[1][5], 1.0) &&
                            nearlyEqual(refMats[1][10], 1.0) &&
                            nearlyEqual(refMats[1][3], 0.0) &&
                            nearlyEqual(refMats[1][11], 0.0),
                        "havok skin matrices identity at reference pose");
        // Clip: one track on bone 1, position-x spline 0 -> 3 over
        // 30 frames; static identity rotation on the same track is
        // exercised through a second clip below.
        std::vector<std::uint8_t> clipChunk(80 + 700, 0);
        put32(clipChunk, 4, static_cast<std::uint32_t>(clipChunk.size() - 16));
        auto* cpack = clipChunk.data() + 80;
        cpack[448] = 1; // binding: track 0 -> bone 1
        const std::size_t off = 80 + 400;
        put32(clipChunk, off, 3);
        putF(clipChunk, off + 4, 1.0F);                    // duration
        put32(clipChunk, off + 8, 1);                      // tracks
        put32(clipChunk, off + 32, 31);                    // frames
        put32(clipChunk, off + 36, 1);                     // blocks
        put32(clipChunk, off + 40, 256);                   // max/block
        putF(clipChunk, off + 56, 1.0F / 30.0F);           // frame dur
        put32(clipChunk, off + 60 + 4, 1);                 // blockOffsets size
        put32(clipChunk, off + 60 + 4 * 12 + 4, 24);       // data size
        const std::size_t dataStart = 80 + 564;
        clipChunk[dataStart] = 0x45;      // quantization
        clipChunk[dataStart + 1] = 0x10;  // pos: dynamic x
        std::size_t p = dataStart + 4;
        clipChunk[p] = 1; clipChunk[p + 1] = 0; // spline count 1
        clipChunk[p + 2] = 1;                   // degree 1
        clipChunk[p + 3] = 0; clipChunk[p + 4] = 0;
        clipChunk[p + 5] = 30; clipChunk[p + 6] = 30; // knots
        p += 7;
        while ((p - 80) % 4 != 0) ++p; // align in packfile space
        putF(clipChunk, p, 0.0F);      // range min
        putF(clipChunk, p + 4, 3.0F);  // range max
        p += 8;
        clipChunk[p + 2] = 0xFF; clipChunk[p + 3] = 0xFF; // cps 0, 65535
        sdie::AnimClip clip;
        passed &= check(sdie::parseAnimationChunk(
                            clipChunk.data(), clipChunk.size(), clip) &&
                            clip.frames == 31 &&
                            clip.boneIndices.size() == 1 &&
                            clip.boneIndices[0] == 1,
                        "havok spline clip parses");
        sdie::AnimPose pose;
        passed &= check(sdie::samplePose(skeleton, clip, 0.5F, false, pose) &&
                            nearlyEqual(pose.worldPos[1].x, 1.5, 0.01) &&
                            nearlyEqual(pose.worldPos[1].z, 1.0, 0.01) &&
                            nearlyEqual(pose.worldPos[2].x, 1.5, 0.01),
                        "havok spline evaluation + FK");
        passed &= check(!sdie::parseAnimationChunk(clipChunk.data(), 100,
                                                   clip),
                        "havok clip rejects truncated chunk");
        // C bridge used by the Swift renderer.
        char nameBuffer[256] = {};
        passed &= check(sdie_skeleton_bone_names(
                            skelChunk.data(), skelChunk.size(), nameBuffer,
                            sizeof(nameBuffer)) == 3 &&
                            std::string(nameBuffer).find("BoneB") !=
                                std::string::npos,
                        "havok bridge bone names");
        float matrices[3 * 12] = {};
        float rootDuration[4] = {};
        passed &= check(sdie_sample_skin_matrices(
                            skelChunk.data(), skelChunk.size(),
                            clipChunk.data(), clipChunk.size(), 0.5F, 0,
                            nullptr, 0, 0, 1, 0, matrices, 3,
                            rootDuration) == 3 &&
                            nearlyEqual(matrices[12 + 3], 1.5, 0.01) &&
                            nearlyEqual(rootDuration[3], 1.0, 0.01),
                        "havok bridge skin matrices + duration");
        if (!passed) return 1;
    }
    // Collision (2.0.0): capsule vs wall AABB slides instead of
    // passing through; ground height from a flat triangle.
    {
        const float capsule[5] = {0.0F, 0.0F, 0.0F, 0.38F, 1.8F};
        const float displacement[3] = {2.0F, 0.0F, 1.0F};
        // Wall at x >= 1, floor box top at y = 0.
        const float boxes[12] = {
            1.0F, -1.0F, -5.0F, 3.0F, 3.0F, 5.0F,
            -5.0F, -1.0F, -5.0F, 5.0F, 0.0F, 5.0F};
        float out[11] = {};
        const int rc = sdie_collision_move(
            capsule, displacement, 1, boxes, 2, nullptr, 0,
            nullptr, out);
        passed &= check(rc == 0, "collision move succeeds");
        passed &= check(out[0] <= 1.0F - 0.38F + 0.02F,
                        "capsule stops at wall, no pass-through");
        passed &= check(out[2] > 0.5F, "capsule slides along wall");
        float height = -99.0F;
        const int found = sdie_collision_ground_height(
            0.0F, 0.0F, 0.2F, 0.55F, 4.5F, boxes, 2, nullptr, 0,
            nullptr, &height, nullptr);
        passed &= check(found == 1 && nearlyEqual(height, 0.0, 0.01),
                        "ground height from AABB top");
    }

    // Combat AI (2.5.0): approach -> circle -> telegraph (counter
    // window) -> strike damages Wei -> recover; hits stun; KO ends.
    {
        using namespace sdie::combat;
        Enemy e;
        // Zivilisten-Regel: proximity alone never aggros. Only an
        // explicit mission/story aggro flag starts a fight.
        auto r = stepEnemy(e, 0.1F, 1.2F, false, true, 0.0F, false);
        passed &= check(r.state == EnemyState::Idle && r.advance == 0 &&
                        r.damageToPlayer == 0,
                        "combat civilian does not attack on proximity");
        r = stepEnemy(e, 0.1F, 8.0F, true, true, 0.0F, false);
        passed &= check(r.state == EnemyState::Approach && r.advance > 0,
                        "combat enemy aggros and approaches");
        r = stepEnemy(e, 0.1F, 1.8F, true, true, 0.0F, false);
        passed &= check(r.state == EnemyState::Circle,
                        "combat enemy circles at fight distance");
        for (int i = 0; i < 20 && e.state != EnemyState::Telegraph; ++i) {
            r = stepEnemy(e, 0.1F, 1.8F, true, true, 0.0F, false);
        }
        passed &= check(e.state == EnemyState::Telegraph &&
                            r.counterWindow,
                        "combat telegraph opens counter window");
        float damage = 0.0F;
        for (int i = 0; i < 20 && e.state != EnemyState::Recover; ++i) {
            r = stepEnemy(e, 0.1F, 1.8F, true, true, 0.0F, false);
            damage += r.damageToPlayer;
        }
        passed &= check(damage > 0.0F && e.state == EnemyState::Recover,
                        "combat strike damages Wei then recovers");
        const float hpBefore = e.health;
        r = stepEnemy(e, 0.1F, 1.8F, true, true, comboDamage(0), false);
        passed &= check(e.state == EnemyState::HitStun &&
                            e.health < hpBefore,
                        "combat Wei hit stuns enemy");
        r = stepEnemy(e, 0.1F, 1.8F, true, true, 0.0F, true);
        passed &= check(e.health <= hpBefore - comboDamage(0) -
                            kCounterDamage + 0.01F,
                        "combat counter deals heavy damage");
        e.health = 5.0F;
        r = stepEnemy(e, 0.1F, 1.8F, true, true, comboDamage(4), false);
        passed &= check(e.state == EnemyState::KnockedOut &&
                            r.justKnockedOut,
                        "combat enemy KO at zero health");
        // Only one attacker at a time: no slot, no telegraph.
        Enemy waiter;
        waiter.state = EnemyState::Circle;
        for (int i = 0; i < 30; ++i) {
            stepEnemy(waiter, 0.1F, 1.8F, true, false, 0.0F, false);
        }
        passed &= check(waiter.state == EnemyState::Circle,
                        "combat attack slot limits attackers");
        passed &= check(comboDamage(4) > comboDamage(0),
                        "combat combo damage escalates");
    }

    {
        sdie::road::Network net;
        const std::uint8_t tiny[16] = {};
        passed &= check(!sdie::road::parseRoadNetwork(tiny, sizeof(tiny), net),
                        "road parser rejects truncated chunk");
        passed &= check(sdie_road_load(tiny, sizeof(tiny)) == -1,
                        "road bridge rejects truncated chunk");
    }

    // Wwise HIRC event audio (2.4): Event -> Play action -> container
    // -> Sound/Track -> media, on a synthetic version-65 bank built
    // with the layouts verified against the real game banks.
    {
        using namespace sdie;
        passed &= check(wwiseIdHash("init") == 1355168291U,
                        "hirc name hash matches Init bank id");
        passed &= check(wwiseIdHash("PLAY_FOOTSTEPS") ==
                            wwiseIdHash("play_footsteps"),
                        "hirc name hash is case-insensitive");

        auto put32 = [](std::vector<std::uint8_t>& out, std::uint32_t v) {
            for (int i = 0; i < 4; ++i) {
                out.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
            }
        };
        auto object = [&](std::vector<std::uint8_t>& hirc, std::uint8_t type,
                          std::uint32_t id,
                          const std::vector<std::uint8_t>& body) {
            hirc.push_back(type);
            put32(hirc, static_cast<std::uint32_t>(4 + body.size()));
            put32(hirc, id);
            hirc.insert(hirc.end(), body.begin(), body.end());
        };
        auto nodeBase = [&](std::vector<std::uint8_t>& body,
                            std::uint32_t parent) {
            body.push_back(0); // override parent FX
            body.push_back(0); // FX count
            put32(body, 0);    // bus id
            put32(body, parent);
        };
        auto embeddedSound = [&](std::uint32_t media, std::uint32_t parent) {
            std::vector<std::uint8_t> body;
            put32(body, hircPluginVorbis);
            put32(body, hircStreamEmbedded);
            put32(body, media);
            put32(body, 777);  // bank id
            put32(body, 1234); // offset in bank
            put32(body, 567);  // media size
            body.push_back(0);
            nodeBase(body, parent);
            return body;
        };
        auto streamedSound = [&](std::uint32_t media, std::uint32_t parent) {
            std::vector<std::uint8_t> body;
            put32(body, hircPluginVorbis);
            put32(body, hircStreamStreamed);
            put32(body, media);
            put32(body, media);
            body.push_back(0);
            nodeBase(body, parent);
            return body;
        };
        auto container = [&](std::uint32_t parent) {
            std::vector<std::uint8_t> body;
            nodeBase(body, parent);
            body.resize(16, 0);
            return body;
        };
        auto action = [&](std::uint8_t actionType, std::uint32_t target) {
            std::vector<std::uint8_t> body{3, actionType};
            put32(body, target);
            body.resize(13, 0);
            return body;
        };
        auto event = [&](std::vector<std::uint32_t> actions) {
            std::vector<std::uint8_t> body;
            put32(body, static_cast<std::uint32_t>(actions.size()));
            for (std::uint32_t id : actions) {
                put32(body, id);
            }
            return body;
        };

        std::vector<std::uint8_t> hirc;
        put32(hirc, 16); // object count
        object(hirc, 2, 1001, embeddedSound(5001, 2001));
        object(hirc, 2, 1002, streamedSound(5002, 2001));
        object(hirc, 5, 2001, container(0)); // random container
        object(hirc, 3, 3001, action(4, 2001)); // Play
        object(hirc, 3, 3002, action(1, 2001)); // Stop
        object(hirc, 4, 4001, event({3001, 3002}));
        object(hirc, 2, 1003, embeddedSound(5003, 2002));
        object(hirc, 2, 1004, streamedSound(5004, 2002));
        object(hirc, 9, 2002, container(0)); // blend container
        object(hirc, 3, 3003, action(4, 2002));
        object(hirc, 4, 4002, event({3003}));
        {
            std::vector<std::uint8_t> segment(42, 0);
            segment[34] = 1; // track count at 34 + 5 * property count
            segment[38] = 0xED; // track id 1005 = 0x3ED
            segment[39] = 0x03;
            object(hirc, 10, 2003, segment);
            std::vector<std::uint8_t> track;
            put32(track, 1); // source count
            put32(track, hircPluginVorbis);
            put32(track, hircStreamStreamed);
            put32(track, 5005);
            put32(track, 5005);
            track.push_back(0);
            object(hirc, 11, 1005, track);
        }
        object(hirc, 3, 3004, action(4, 2003));
        object(hirc, 4, 4003, event({3004}));
        {
            std::vector<std::uint8_t> synth(40, 0);
            synth[2] = 0x66; // synth plugin 0x00660002, no media file
            synth[0] = 0x02;
            object(hirc, 2, 1006, synth);
        }
        // (16 objects above; the synth sound has no Play event here.)

        std::vector<std::uint8_t> bank;
        bank.insert(bank.end(), {'B', 'K', 'H', 'D'});
        put32(bank, 8);
        put32(bank, 65);  // bank version
        put32(bank, 777); // bank id
        bank.insert(bank.end(), {'H', 'I', 'R', 'C'});
        put32(bank, static_cast<std::uint32_t>(hirc.size()));
        bank.insert(bank.end(), hirc.begin(), hirc.end());

        const HircBank parsed = parseHircBank(bank.data(), bank.size());
        passed &= check(parsed.success && parsed.version == 65 &&
                            parsed.bankId == 777 &&
                            parsed.objects.size() == 16,
                        "hirc bank parses with object count");
        passed &= check(parsed.typeCounts[4] == 3 &&
                            parsed.typeCounts[2] == 5,
                        "hirc type counts");

        WwiseHircIndex index;
        passed &= check(index.addBank(bank.data(), bank.size()),
                        "hirc index accepts bank");
        passed &= check(index.eventCount() == 3 && index.bankCount() == 1,
                        "hirc index stats");

        // Random container: one of the two sounds, seed-dependent,
        // embedded fields carried through when that child is picked.
        bool sawEmbedded = false;
        bool sawStreamed = false;
        for (std::uint32_t seed = 1; seed <= 32; ++seed) {
            const HircEventResolution r = index.resolveEvent(4001, seed);
            passed &= check(r.found && r.sounds.size() == 1 &&
                                r.nonPlayActionTypes.size() == 1 &&
                                r.nonPlayActionTypes[0] == 1,
                            "hirc event resolves play, reports stop");
            if (!r.sounds.empty() && r.sounds[0].mediaId == 5001) {
                sawEmbedded = true;
                passed &= check(r.sounds[0].streamType ==
                                        hircStreamEmbedded &&
                                    r.sounds[0].bankId == 777 &&
                                    r.sounds[0].offsetInBank == 1234 &&
                                    r.sounds[0].mediaSize == 567 &&
                                    r.sounds[0].viaObjectId == 2001,
                                "hirc embedded media location");
            }
            if (!r.sounds.empty() && r.sounds[0].mediaId == 5002) {
                sawStreamed = true;
                passed &= check(r.sounds[0].streamType ==
                                    hircStreamStreamed,
                                "hirc streamed media");
            }
        }
        passed &= check(sawEmbedded && sawStreamed,
                        "hirc random container varies with seed");

        // Blend container layers all children.
        const HircEventResolution blend = index.resolveEvent(4002);
        passed &= check(blend.sounds.size() == 2,
                        "hirc blend resolves all children");
        // Music segment -> track -> streamed media.
        const HircEventResolution music = index.resolveEvent(4003);
        passed &= check(music.sounds.size() == 1 &&
                            music.sounds[0].mediaId == 5005,
                        "hirc music segment resolves track media");
        // Unknown event and synth sound produce no media.
        passed &= check(!index.resolveEvent(999999).found,
                        "hirc unknown event not found");
        passed &= check(index.resolveObject(1006, 777).empty(),
                        "hirc synth sound has no media");

        // Truncated bank is rejected, index unchanged.
        passed &= check(!index.addBank(bank.data(), bank.size() - 3),
                        "hirc truncated bank rejected");
        passed &= check(index.bankCount() == 1,
                        "hirc index unchanged after bad bank");

        // C ABI used by Swift.
        void* handle = sdie_hirc_create();
        passed &= check(handle != nullptr &&
                            sdie_hirc_add_bank(handle, bank.data(),
                                               bank.size()) == 1,
                        "hirc C ABI add bank");
        std::uint32_t mediaIds[4] = {};
        std::uint32_t streamTypes[4] = {};
        const int written = sdie_hirc_resolve_event(
            handle, 4002, 1, mediaIds, streamTypes, nullptr, nullptr,
            nullptr, 4);
        passed &= check(written == 2 && mediaIds[0] == 5003 &&
                            mediaIds[1] == 5004,
                        "hirc C ABI resolve event");
        std::uint32_t banks = 0;
        std::uint32_t objects = 0;
        std::uint32_t events = 0;
        sdie_hirc_stats(handle, &banks, &objects, &events);
        passed &= check(banks == 1 && objects == 16 && events == 3,
                        "hirc C ABI stats");
        passed &= check(sdie_wwise_id_hash("init") == 1355168291U,
                        "hirc C ABI name hash");
        sdie_hirc_destroy(handle);
    }

    // Crowd (2.5.0): dense sidewalk flow from real NPC sets,
    // spawn/despawn ring, avoidance, panic reactions, perf caps.
    {
        using namespace sdie::crowd;
        std::size_t setCount = 0;
        const NpcSet* sets = npcSets(setCount);
        passed &= check(setCount >= 24, "crowd npc set catalog size");
        bool setsSane = true;
        for (std::size_t i = 0; i < setCount; ++i) {
            setsSane &= sets[i].bodyEntry >= 0 && sets[i].headEntry >= 0 &&
                        sets[i].bodyName != nullptr &&
                        sets[i].headName != nullptr;
        }
        passed &= check(setsSane, "crowd npc sets have verified entries");
        passed &= check(std::string(walkClip(0)) == "PED_Walk_CYC_2" &&
                            std::string(idleClip(0)) ==
                                "PED_Idle_HandsInPockets",
                        "crowd real PED clip names");

        Config config;
        config.maxPeds = 500; // must clamp to the iPad hard cap
        config.seed = 42;
        // Explicit test density: the runtime default is 0
        // (disabled) until original TrueCrowd data is decoded.
        config.densityPer100m = 9.0F;
        config.marketDensityBoost = 2.2F;
        Crowd crowd(config);
        passed &= check(crowd.config().maxPeds == 96,
                        "crowd population hard cap clamps");
        // Street grid around origin: sidewalks + a market lane.
        for (int i = -2; i <= 2; ++i) {
            const float c = static_cast<float>(i) * 30.0F;
            crowd.addSegment({{-90.0F, c}, {90.0F, c}, 10.0F, 3.0F,
                              SegmentKind::Sidewalk});
            crowd.addSegment({{c, -90.0F}, {c, 90.0F}, 10.0F, 3.0F,
                              SegmentKind::Sidewalk});
        }
        crowd.addSegment({{-60.0F, 8.0F}, {60.0F, 8.0F}, 10.0F, 5.0F,
                          SegmentKind::Market});
        passed &= check(crowd.addSegment({{0.0F, 0.0F}, {0.4F, 0.0F},
                                          0.0F, 2.0F,
                                          SegmentKind::Sidewalk}) == -1,
                        "crowd rejects degenerate segment");

        StepStats crowdStats;
        for (int frame = 0; frame < 240; ++frame) {
            crowdStats = crowd.step(1.0F / 30.0F, {0.0F, 0.0F}, 10.0F,
                               {0.0F, 0.0F}, nullptr, 0);
        }
        passed &= check(crowdStats.active >= 24,
                        "crowd reaches dense population");
        passed &= check(crowdStats.active <= crowd.config().maxPeds,
                        "crowd respects population cap");
        bool noPopIn = true;
        bool setsUsed = false;
        int distinctSets[64] = {};
        for (const Ped& ped : crowd.peds()) {
            if (!ped.active) continue;
            const float d = std::sqrt(ped.pos.x * ped.pos.x +
                                      ped.pos.y * ped.pos.y);
            noPopIn &= d <= crowd.config().despawnRadius + 1.0F;
            if (ped.setIndex >= 0 && ped.setIndex < 64) {
                distinctSets[ped.setIndex] = 1;
            }
        }
        int distinct = 0;
        for (int v : distinctSets) distinct += v;
        setsUsed = distinct >= 8;
        passed &= check(noPopIn, "crowd peds stay inside despawn ring");
        passed &= check(setsUsed, "crowd uses varied real npc sets");

        // Determinism: same seed + segments => same population.
        Crowd again(config);
        for (int i = -2; i <= 2; ++i) {
            const float c = static_cast<float>(i) * 30.0F;
            again.addSegment({{-90.0F, c}, {90.0F, c}, 10.0F, 3.0F,
                              SegmentKind::Sidewalk});
            again.addSegment({{c, -90.0F}, {c, 90.0F}, 10.0F, 3.0F,
                              SegmentKind::Sidewalk});
        }
        again.addSegment({{-60.0F, 8.0F}, {60.0F, 8.0F}, 10.0F, 5.0F,
                          SegmentKind::Market});
        StepStats againStats;
        for (int frame = 0; frame < 240; ++frame) {
            againStats = again.step(1.0F / 30.0F, {0.0F, 0.0F}, 10.0F,
                                    {0.0F, 0.0F}, nullptr, 0);
        }
        passed &= check(againStats.active == crowdStats.active,
                        "crowd simulation is deterministic");

        // Combat panic: peds near the fight flee, then calm down
        // and rejoin the sidewalk flow.
        const Threat fight{ThreatKind::Combat, {0.0F, 0.0F},
                           {0.0F, 0.0F}, 26.0F};
        int fleeing = 0;
        for (int frame = 0; frame < 30; ++frame) {
            const StepStats s = crowd.step(1.0F / 30.0F, {0.0F, 0.0F},
                                           10.0F, {0.0F, 0.0F},
                                           &fight, 1);
            fleeing = std::max(fleeing, s.fleeing);
        }
        passed &= check(fleeing >= 3, "crowd flees from combat");
        for (int frame = 0; frame < 30 * 14; ++frame) {
            crowdStats = crowd.step(1.0F / 30.0F, {0.0F, 0.0F}, 10.0F,
                               {0.0F, 0.0F}, nullptr, 0);
        }
        passed &= check(crowdStats.fleeing == 0 && crowdStats.active >= 20,
                        "crowd calms down and rejoins flow");

        // Fast vehicle: peds in its path jump aside; a slow car
        // scares nobody.
        const Threat slowCar{ThreatKind::Vehicle, {-40.0F, 0.0F},
                             {2.0F, 0.0F}, 0.0F};
        crowdStats = crowd.step(1.0F / 30.0F, {0.0F, 0.0F}, 10.0F,
                           {0.0F, 0.0F}, &slowCar, 1);
        passed &= check(crowdStats.fleeing == 0,
                        "crowd ignores slow vehicle");
        const Threat fastCar{ThreatKind::Vehicle, {-20.0F, 0.0F},
                             {16.0F, 0.0F}, 0.0F};
        fleeing = 0;
        for (int frame = 0; frame < 20; ++frame) {
            const StepStats s = crowd.step(1.0F / 30.0F, {0.0F, 0.0F},
                                           10.0F, {0.0F, 0.0F},
                                           &fastCar, 1);
            fleeing = std::max(fleeing, s.fleeing);
        }
        passed &= check(fleeing >= 1,
                        "crowd jumps aside from fast vehicle");

        // Despawn/recycle: teleporting Wei far away empties the
        // old ring and repopulates around the new position.
        for (int frame = 0; frame < 30 * 6; ++frame) {
            crowdStats = crowd.step(1.0F / 30.0F, {500.0F, 500.0F}, 10.0F,
                               {0.0F, 0.0F}, nullptr, 0);
        }
        passed &= check(crowdStats.active == 0,
                        "crowd despawns outside segment area");

        // C bridge used by Swift. Explicit test density: the
        // runtime default is 0/disabled (translator rule).
        sdie_crowd_reset(7, 32);
        sdie_crowd_configure(9.0F, 2.2F, 16.0F);
        passed &= check(sdie_crowd_add_segment(-80.0F, 20.0F, 80.0F,
                                               20.0F, 10.0F, 3.0F,
                                               0) == 0,
                        "crowd bridge adds segment");
        sdie_crowd_add_segment(-80.0F, -20.0F, 80.0F, -20.0F, 10.0F,
                               5.0F, 2);
        int bridgeActive = 0;
        for (int frame = 0; frame < 180; ++frame) {
            bridgeActive = sdie_crowd_step(1.0F / 30.0F, 0.0F, 0.0F,
                                           10.0F, 0.0F, 0.0F,
                                           nullptr, 0);
        }
        float pedOut[9] = {};
        passed &= check(bridgeActive > 0 &&
                            sdie_crowd_get(0, pedOut) == 1 &&
                            sdie_crowd_get(9999, pedOut) == 0,
                        "crowd bridge steps and reads peds");
        passed &= check(sdie_crowd_set_count() ==
                                static_cast<int>(setCount) &&
                            sdie_crowd_set_body_entry(0) == 27 &&
                            sdie_crowd_set_head_entry(0) == 2863 &&
                            sdie_crowd_set_body_entry(9999) == -1,
                        "crowd bridge npc set entries");
    }

    // Mission scripting (2.5.0): extended chain, objective chain
    // with markers, OPEN/zero rewards, unlock rules, save-state
    // roundtrip.
    {
        using namespace sdie::story;
        std::size_t missionCount = 0;
        const Mission* all = missions(missionCount);
        passed &= check(missionCount == 12 && validateChain(),
                        "story chain extended to twelve missions");
        passed &= check(std::strcmp(all[5].id, "club-bam-bam") == 0 &&
                            std::strcmp(all[6].id,
                                        "meet-the-new-boss") == 0 &&
                            std::strcmp(all[7].id, "uncle-po") == 0 &&
                            std::strcmp(all[8].id, "hotshot-lead") == 0 &&
                            all[8].kind == MissionKind::PoliceCase,
                        "story next missions after mrs chu");
        const Mission* bamBam = findMission("club-bam-bam");
        passed &= check(bamBam != nullptr && bamBam->sceneCount == 3 &&
                            bamBam->scenes[1].entryIndex == 164 &&
                            bamBam->scenes[1].faceEntry == 272 &&
                            nearlyEqual(bamBam->scenes[1].durationSeconds,
                                        34.233, 0.01),
                        "club bam bam NIS data verified");
        const Mission* newBoss = findMission("meet-the-new-boss");
        passed &= check(newBoss != nullptr &&
                            newBoss->sceneCount == 7 &&
                            newBoss->scenes[0].entryIndex == 268 &&
                            newBoss->scenes[6].frames == 3350,
                        "meet the new boss NIS data verified");
        const Mission* unclePo = findMission("uncle-po");
        passed &= check(unclePo != nullptr &&
                            unclePo->sceneCount == 6 &&
                            unclePo->scenes[4].weiClip == nullptr,
                        "uncle po patsy scene has no Wei clip");
        // Real dependency graph (Global.big metagame XML): Mrs Chu and
        // Meet the New Boss are late Act-2 missions after the wedding.
        passed &= check(nextMission("mrs-chus-revenge") == newBoss &&
                            nextMission("hotshot-lead") != nullptr &&
                            std::strcmp(nextMission("hotshot-lead")->id,
                                        "uncle-po") == 0 &&
                            nextMission("not-ping-lead") != nullptr &&
                            std::strcmp(nextMission("not-ping-lead")->id,
                                        "hotshot-lead") == 0 &&
                            nextMission("meet-the-new-boss") == nullptr,
                        "story chain order from real graph");

        // Every mission has a script whose steps reference real
        // objectives and NIS scenes.
        bool scriptsSane = true;
        for (std::size_t i = 0; i < missionCount; ++i) {
            std::size_t stepCount = 0;
            const ScriptStep* steps = scriptSteps(all[i].id, stepCount);
            scriptsSane &= steps != nullptr && stepCount > 0;
            for (std::size_t s = 0; steps != nullptr && s < stepCount;
                 ++s) {
                scriptsSane &=
                    steps[s].objectiveIndex >= 0 &&
                    static_cast<std::size_t>(steps[s].objectiveIndex) <
                        all[i].objectiveCount &&
                    steps[s].markerRadius > 0.0F &&
                    steps[s].sceneIndex <
                        static_cast<int>(all[i].sceneCount);
            }
            // Rewards OPEN (entry 421 undecoded): exactly zero,
            // never an invented amount (Phase A).
            const Reward reward = rewardFor(all[i].id);
            scriptsSane &= reward.cashHkd == 0 &&
                           reward.triadXp == 0 &&
                           reward.copXp == 0 && reward.faceXp == 0;
        }
        passed &= check(scriptsSane,
                        "mission scripts sane, rewards OPEN/zero");

        // Unlock rules: triad chain gates, police cases parallel.
        // Teil C: Vendor Extortion also needs the real intro
        // chain M_STARTER -> M_WTHK -> M_GU first.
        SaveState save;
        passed &= check(!isAvailable(save, 0),
                        "vendor extortion locked before intro");
        save.introCompletedMask = kIntroAllDone;
        passed &= check(isAvailable(save, 0) && !isAvailable(save, 1) &&
                            missionState(save, 5) ==
                                MissionState::Locked,
                        "mission unlock starts at vendor extortion");
        // Amanda unlocks after Popstar lead 2 (real graph), not before.
        save.completedMask = 0xDU; // vendor + popstar + night market chase
        passed &= check(isAvailable(save, 1) && !isAvailable(save, 5),
                        "amanda after popstar, bam bam still locked");

        // Play Club Bam Bam end to end through the objective chain.
        save.completedMask = 0x6U; // amanda + popstar done (real prereqs)
        MissionProgress progress;
        passed &= check(startMission(save, 5, progress),
                        "club bam bam starts after amanda");
        save.activeMission = 5;
        float marker[3] = {};
        float radius = 0.0F;
        ObjectiveKind kind = ObjectiveKind::Reach;
        std::uint32_t locKey = 0;
        passed &= check(currentMarker(progress, marker, radius, kind,
                                      locKey) &&
                            locKey == 0x77A27BCBU &&
                            kind == ObjectiveKind::Reach,
                        "mission marker exposes objective key");
        ObjectiveEvent farEvent;
        farEvent.kind = ObjectiveKind::Reach;
        farEvent.playerPos[0] = marker[0] + 500.0F;
        farEvent.playerPos[1] = marker[1];
        passed &= check(advanceObjective(save, progress, farEvent) ==
                            AdvanceResult::Ignored,
                        "reach objective needs marker proximity");
        const int cashBefore = save.cashHkd;
        AdvanceResult result = AdvanceResult::Ignored;
        for (int guard = 0; guard < 40 &&
                            progress.state == MissionState::Active;
             ++guard) {
            passed &= check(currentMarker(progress, marker, radius,
                                          kind, locKey),
                            "active mission always has a marker");
            ObjectiveEvent event;
            event.kind = kind;
            event.playerPos[0] = marker[0];
            event.playerPos[1] = marker[1];
            event.playerPos[2] = marker[2];
            event.amount = 99;
            result = advanceObjective(save, progress, event);
        }
        passed &= check(result == AdvanceResult::MissionComplete &&
                            progress.state == MissionState::Completed &&
                            save.cashHkd == cashBefore &&
                            save.triadXp == 0 && save.copXp == 0 &&
                            save.faceXp == 0 &&
                            missionState(save, 5) ==
                                MissionState::Completed &&
                            isAvailable(save, 11),
                        "mission completion pays no invented reward"
                        " and unlocks not ping");

        // Defeat counter: partial progress does not advance.
        MissionProgress bossProgress;
        save.completedMask |= (1U << 10) | (1U << 8) | (1U << 9) |
            (1U << 7) | (1U << 0) | (1U << 3) | (1U << 11); // wedding+hotshot+bride+uncle+vendor+chase (prereq-consistent)
        passed &= check(startMission(save, 6, bossProgress),
                        "meet the new boss starts");
        save.activeMission = 6;
        ObjectiveEvent talk;
        talk.kind = ObjectiveKind::Talk;
        passed &= check(currentMarker(bossProgress, marker, radius,
                                      kind, locKey),
                        "new boss marker");
        talk.playerPos[0] = marker[0];
        talk.playerPos[1] = marker[1];
        passed &= check(advanceObjective(save, bossProgress, talk) ==
                            AdvanceResult::StepAdvanced,
                        "talk objective advances");
        ObjectiveEvent hit;
        hit.kind = ObjectiveKind::Defeat;
        hit.amount = 2;
        // Defeat only counts inside the marker area (Teil C);
        // refresh the marker for the defeat step first.
        passed &= check(currentMarker(bossProgress, marker, radius,
                                      kind, locKey),
                        "new boss defeat marker");
        hit.playerPos[0] = marker[0];
        hit.playerPos[1] = marker[1];
        passed &= check(advanceObjective(save, bossProgress, hit) ==
                                AdvanceResult::Ignored &&
                            bossProgress.counter == 2 &&
                            save.activeCounter == 2,
                        "defeat objective counts opponents");
        hit.amount = 3;
        passed &= check(advanceObjective(save, bossProgress, hit) ==
                            AdvanceResult::StepAdvanced,
                        "defeat objective completes at target count");

        // Save-state serialisation roundtrip + corruption check.
        save.playerPos[0] = 903.5F;
        save.playerPos[1] = 80.2F;
        save.playerPos[2] = 12.0F;
        save.playSeconds = 3600.0F;
        std::uint8_t buffer[kSaveStateBytes] = {};
        passed &= check(serializeSave(save, buffer, sizeof(buffer)),
                        "save state serialises");
        SaveState loaded;
        passed &= check(deserializeSave(buffer, sizeof(buffer),
                                        loaded) &&
                            loaded.completedMask == save.completedMask &&
                            loaded.cashHkd == save.cashHkd &&
                            loaded.activeMission == 6 &&
                            nearlyEqual(loaded.playerPos[0], 903.5, 0.01),
                        "save state roundtrips");
        buffer[24] ^= 0xFFU;
        passed &= check(!deserializeSave(buffer, sizeof(buffer), loaded),
                        "save state checksum rejects corruption");
        passed &= check(!serializeSave(save, buffer, 8),
                        "save state rejects small buffer");

        // Scripting C bridge.
        passed &= check(sdie_story_mission_count() == 12 &&
                            sdie_story_script_step_count(5) == 10 &&
                            sdie_story_script_step_count(99) == -1,
                        "story bridge script step count");
        float stepOut[7] = {};
        passed &= check(sdie_story_script_step(5, 4, stepOut) == 1 &&
                            stepOut[4] == 2.0F && stepOut[5] == 3.0F,
                        "story bridge defeat step");
        int rewardOut[4] = {-1, -1, -1, -1};
        passed &= check(sdie_story_reward(7, rewardOut) == 1 &&
                            rewardOut[0] == 0 && rewardOut[1] == 0 &&
                            rewardOut[2] == 0 && rewardOut[3] == 0,
                        "story bridge reward OPEN/zero, not invented");
    }

    if (!passed) {
        return 1;
    }
    std::cout << "All engine core tests passed.\n";
    return 0;
}
