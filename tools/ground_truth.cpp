// Ground-Truth host tool (Phase 2, Direktive 24.12.2026).
//
// Reads Burhan's own original game files (local only, path passed
// on the command line; nothing proprietary is embedded or written
// into the repo) and proves, on real Night Market placement data:
//   * how the previous Swift ground classification (name lists,
//     w2==15, extent<90 / reach<95 caps, AABB tops, 55 m / 90k
//     triangle cap) covers the original RoadNetwork lanes,
//   * where the gaps are and which concrete instance/rule causes
//     each gap,
//   * what the real walkable triangles say instead (any up-facing
//     original triangle, no name gate).
// Outputs numbers (stdout + report.txt) and PPM classification /
// height images into the output directory (keep it private: the
// images are derived from proprietary placement data).
//
// Usage: ground_truth <game-files-dir> <output-dir>
#include "sdie/CityCatalog.hpp"
#include "sdie/PermTemp.hpp"
#include "sdie/Qcmp.hpp"
#include "sdie/RoadNetwork.hpp"
#include "sdie/SceneChunk.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

using namespace sdie;

namespace {

std::string g_dir;
struct BixEntry { std::uint32_t hash, offWords, loadOff, comp, extra, decomp; };
std::vector<BixEntry> g_entries;
std::ifstream g_big;
std::uint64_t g_bigSize = 0;
std::unordered_map<std::uint32_t, int> g_byHash;
std::unordered_map<std::uint32_t, std::vector<int>> g_bySize;

std::uint32_t rd32(const std::uint8_t* p) {
    return p[0] | (p[1] << 8) | (p[2] << 16) |
           (static_cast<std::uint32_t>(p[3]) << 24);
}

bool loadBix() {
    std::ifstream f(g_dir + "/Game.bix", std::ios::binary);
    std::vector<std::uint8_t> all((std::istreambuf_iterator<char>(f)),
                                  std::istreambuf_iterator<char>());
    if (all.size() < 144) return false;
    const std::uint32_t count = rd32(&all[88]);
    if (144 + static_cast<std::size_t>(count) * 24 > all.size()) return false;
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::uint8_t* p = &all[144 + i * 24];
        BixEntry e{rd32(p), rd32(p + 4), rd32(p + 8),
                   rd32(p + 12), rd32(p + 16), rd32(p + 20)};
        g_byHash[e.hash] = static_cast<int>(g_entries.size());
        g_bySize[e.decomp].push_back(static_cast<int>(g_entries.size()));
        g_entries.push_back(e);
    }
    g_big.open(g_dir + "/Game.big", std::ios::binary);
    g_big.seekg(0, std::ios::end);
    g_bigSize = static_cast<std::uint64_t>(g_big.tellg());
    std::printf("BIX entries=%u BIG bytes=%llu\n", count,
                static_cast<unsigned long long>(g_bigSize));
    return true;
}

std::vector<std::uint8_t> readRegion(std::uint64_t off, std::uint64_t len) {
    if (off >= g_bigSize || len == 0) return {};
    len = std::min(len, g_bigSize - off);
    std::vector<std::uint8_t> buf(len);
    g_big.seekg(static_cast<std::streamoff>(off));
    g_big.read(reinterpret_cast<char*>(buf.data()),
               static_cast<std::streamsize>(len));
    buf.resize(static_cast<std::size_t>(g_big.gcount()));
    return buf;
}

// Same entry decode as the app: payload at offWords*4, QCMP magic
// after a variable prefix, decompressed size must match the BIX.
bool decodeEntry(int idx, std::vector<std::uint8_t>& out) {
    const BixEntry& e = g_entries[idx];
    const std::uint64_t off = static_cast<std::uint64_t>(e.offWords) * 4;
    if (e.comp == 0) {
        out = readRegion(off, e.decomp);
        return out.size() == e.decomp;
    }
    const std::uint64_t qlen = static_cast<std::uint64_t>(e.comp) + e.extra;
    const std::uint64_t window =
        std::max(qlen, static_cast<std::uint64_t>(e.loadOff) + 64);
    auto region = readRegion(off, std::min<std::uint64_t>(window, 16777216));
    for (std::size_t i = 0; i + 4 <= region.size(); ++i) {
        if (std::memcmp(&region[i], "QCMP", 4) &&
            std::memcmp(&region[i], "PMCQ", 4))
            continue;
        auto data = readRegion(off + i, qlen);
        auto r = decompressQcmp(data.data(), data.size());
        if (r.success && r.data.size() == e.decomp) {
            out = std::move(r.data);
            return true;
        }
    }
    return false;
}

bool isTemp(const std::vector<std::uint8_t>& d) {
    return d.size() >= 16 && d[0] == 0xD7 && d[1] == 0xCD &&
           d[2] == 0x73 && d[3] == 0x5E;
}

bool parseEntryMeshes(int idx, PermTempResult& res) {
    std::vector<std::uint8_t> perm;
    if (!decodeEntry(idx, perm) || isTemp(perm)) return false;
    PermTempLimits lim;
    lim.maxTextures = 0; // geometry only, no texture decode
    lim.maxMeshes = 100000;
    lim.maxVertices = 8000000;
    lim.maxIndices = 24000000;
    res = parsePermTempPair(perm.data(), perm.size(), nullptr, 0, lim);
    return true;
}

struct Catalog {
    std::vector<CatalogScene> scenes;
    std::unordered_map<std::uint32_t, int> meshEntry;
};

bool buildCatalog(Catalog& cat, const std::string& cachePath) {
    std::ifstream cf(cachePath, std::ios::binary);
    if (cf) {
        auto get32 = [&]() {
            std::uint32_t v = 0;
            cf.read(reinterpret_cast<char*>(&v), 4);
            return v;
        };
        if (get32() == 0x47545231) { // "GTR1"
            const std::uint32_t ns = get32();
            for (std::uint32_t i = 0; i < ns; ++i) {
                CatalogScene s;
                const std::uint32_t nl = get32();
                s.name.resize(nl);
                cf.read(s.name.data(), nl);
                s.resourceId = get32();
                s.entryIndex = static_cast<int>(get32());
                for (int k = 0; k < 6; ++k) {
                    const std::uint32_t b = get32();
                    std::memcpy(&s.worldBBox[k], &b, 4);
                }
                s.instanceCount = get32();
                const std::uint32_t nr = get32();
                for (std::uint32_t j = 0; j < nr; ++j)
                    s.refModelIds.push_back(get32());
                cat.scenes.push_back(std::move(s));
            }
            const std::uint32_t nm = get32();
            for (std::uint32_t i = 0; i < nm; ++i) {
                const std::uint32_t id = get32();
                cat.meshEntry[id] = static_cast<int>(get32());
            }
            std::printf("catalog cache: scenes=%zu meshIds=%zu\n",
                        cat.scenes.size(), cat.meshEntry.size());
            return true;
        }
    }
    int decoded = 0, failed = 0;
    for (int i = 0; i < static_cast<int>(g_entries.size()); ++i) {
        std::vector<std::uint8_t> perm;
        if (!decodeEntry(i, perm)) { ++failed; continue; }
        if (isTemp(perm)) continue;
        ++decoded;
        CatalogEntry ce = parseCatalogEntry(perm.data(), perm.size(), i);
        for (auto& s : ce.scenes) cat.scenes.push_back(std::move(s));
        for (std::uint32_t id : ce.meshIds)
            if (!cat.meshEntry.count(id)) cat.meshEntry[id] = i;
    }
    std::printf("catalog built: permDecoded=%d decodeFailed=%d scenes=%zu "
                "meshIds=%zu\n", decoded, failed, cat.scenes.size(),
                cat.meshEntry.size());
    std::ofstream of(cachePath, std::ios::binary);
    if (of) {
        auto put32 = [&](std::uint32_t v) {
            of.write(reinterpret_cast<const char*>(&v), 4);
        };
        put32(0x47545231);
        put32(static_cast<std::uint32_t>(cat.scenes.size()));
        for (const auto& s : cat.scenes) {
            put32(static_cast<std::uint32_t>(s.name.size()));
            of.write(s.name.data(), static_cast<std::streamsize>(s.name.size()));
            put32(s.resourceId);
            put32(static_cast<std::uint32_t>(s.entryIndex));
            for (int k = 0; k < 6; ++k) {
                std::uint32_t b;
                std::memcpy(&b, &s.worldBBox[k], 4);
                put32(b);
            }
            put32(s.instanceCount);
            put32(static_cast<std::uint32_t>(s.refModelIds.size()));
            for (std::uint32_t id : s.refModelIds) put32(id);
        }
        put32(static_cast<std::uint32_t>(cat.meshEntry.size()));
        for (const auto& kv : cat.meshEntry) {
            put32(kv.first);
            put32(static_cast<std::uint32_t>(kv.second));
        }
    }
    return true;
}

std::string upper(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(c));
    return s;
}
bool hasAny(const std::string& name, std::initializer_list<const char*> toks) {
    for (const char* t : toks)
        if (name.find(t) != std::string::npos) return true;
    return false;
}

struct Placed {
    std::string scene;
    std::string name; // upper-cased ref name
    std::uint32_t modelId = 0;
    std::uint32_t w2 = 0;
    std::array<float, 16> matrix{};
    std::array<float, 3> lo{}, hi{}; // world AABB, game axes (z up)
    bool collisionProxy = false;
    bool skippedHelper = false; // DECAL/BLOB/RAINSTOPPER (old rule)
    bool oldGround = false;     // old Swift groundSurface
    bool oldBoxKept = false;    // old extent/reach caps for the AABB
};

std::array<float, 3> xform(const std::array<float, 3>& v,
                           const std::array<float, 16>& m) {
    return {v[0] * m[0] + v[1] * m[4] + v[2] * m[8] + m[12],
            v[0] * m[1] + v[1] * m[5] + v[2] * m[9] + m[13],
            v[0] * m[2] + v[1] * m[6] + v[2] * m[10] + m[14]};
}

struct Tri {
    std::array<float, 3> a, b, c;
    int placed = -1;
    float nz = 0; // normalized z of face normal (abs applied later)
};

bool pointInTri2D(float px, float py, const Tri& t, float& zOut) {
    const float d = (t.b[1] - t.c[1]) * (t.a[0] - t.c[0]) +
                    (t.c[0] - t.b[0]) * (t.a[1] - t.c[1]);
    if (std::fabs(d) < 1e-9f) return false;
    const float u = ((t.b[1] - t.c[1]) * (px - t.c[0]) +
                     (t.c[0] - t.b[0]) * (py - t.c[1])) / d;
    const float v = ((t.c[1] - t.a[1]) * (px - t.c[0]) +
                     (t.a[0] - t.c[0]) * (py - t.c[1])) / d;
    const float w = 1 - u - v;
    if (u < -1e-4f || v < -1e-4f || w < -1e-4f) return false;
    zOut = u * t.a[2] + v * t.b[2] + w * t.c[2];
    return true;
}

void writePpm(const std::string& path, int w, int h,
              const std::vector<std::array<std::uint8_t, 3>>& px) {
    std::ofstream f(path, std::ios::binary);
    f << "P6\n" << w << " " << h << "\n255\n";
    f.write(reinterpret_cast<const char*>(px.data()),
            static_cast<std::streamsize>(px.size() * 3));
    std::printf("wrote %s (%dx%d)\n", path.c_str(), w, h);
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: ground_truth <game-files-dir> <output-dir>\n");
        return 2;
    }
    g_dir = argv[1];
    const std::string outDir = argv[2];
    if (!loadBix()) { std::printf("BIX load failed\n"); return 1; }

    Catalog cat;
    if (!buildCatalog(cat, outDir + "/catalog.cache")) return 1;

    // Night Market scenes (base cells; variants listed separately).
    std::vector<const CatalogScene*> nm;
    for (const auto& s : cat.scenes)
        if (upper(s.name).find("NIGHTMARKET") != std::string::npos)
            nm.push_back(&s);
    std::printf("NIGHTMARKET scenes=%zu\n", nm.size());
    for (const auto* s : nm)
        std::printf("  %s entry=%d instances=%u bbox=[%.1f %.1f %.1f].."
                    "[%.1f %.1f %.1f]\n", s->name.c_str(), s->entryIndex,
                    s->instanceCount, s->worldBBox[0], s->worldBBox[1],
                    s->worldBBox[2], s->worldBBox[3], s->worldBBox[4],
                    s->worldBBox[5]);
    if (nm.empty()) return 1;

    // Spawn / ground reference from the app (Night Market).
    const float spawnX = 1039.0f, spawnY = -240.0f, groundZ = 16.1f;

    // Collect placed instances of all NM base scenes, deduped the
    // same way the app dedupes overlapping cells.
    std::vector<Placed> placed;
    std::set<std::string> seen;
    std::array<float, 4> area{1e9f, 1e9f, -1e9f, -1e9f}; // minx miny maxx maxy
    for (const auto* s : nm) {
        if (s->name.find("__") != std::string::npos) continue;
        area[0] = std::min(area[0], s->worldBBox[0]);
        area[1] = std::min(area[1], s->worldBBox[1]);
        area[2] = std::max(area[2], s->worldBBox[3]);
        area[3] = std::max(area[3], s->worldBBox[4]);
    }
    // All base scenes intersecting the NM area: the street west /
    // north of the market lives in neighbour cells, and the app
    // streams those too. Ground truth must not stop at the
    // NIGHTMARKET name.
    std::vector<const CatalogScene*> cells;
    for (const auto& s : cat.scenes) {
        if (s.name.find("__") != std::string::npos) continue;
        if (s.worldBBox[3] < area[0] - 30 || s.worldBBox[0] > area[2] + 30 ||
            s.worldBBox[4] < area[1] - 30 || s.worldBBox[1] > area[3] + 30)
            continue;
        cells.push_back(&s);
    }
    std::printf("base scenes intersecting NM area+30m=%zu\n", cells.size());
    for (const auto* s : cells)
        std::printf("  cell %s entry=%d instances=%u\n", s->name.c_str(),
                    s->entryIndex, s->instanceCount);
    for (const auto* s : cells) {
        std::vector<std::uint8_t> perm;
        if (!decodeEntry(s->entryIndex, perm)) {
            std::printf("scene entry %d decode FAILED\n", s->entryIndex);
            continue;
        }
        for (const SceneData& scene : parseSceneChunks(perm.data(), perm.size())) {
            if (scene.name != s->name) continue;
            for (const SceneInstance& inst : scene.instances) {
                if (inst.refIndex < 0 ||
                    inst.refIndex >= static_cast<int>(scene.refs.size()))
                    continue;
                const SceneRef& ref = scene.refs[inst.refIndex];
                std::string key = std::to_string(ref.modelId);
                for (float v : inst.matrix)
                    key += "," + std::to_string(
                        static_cast<long long>(std::llround(v * 50.0f)));
                if (!seen.insert(key).second) continue;
                Placed p;
                p.scene = scene.name;
                p.name = upper(ref.name);
                p.modelId = ref.modelId;
                p.w2 = inst.w2;
                p.matrix = inst.matrix;
                p.lo = {1e9f, 1e9f, 1e9f};
                p.hi = {-1e9f, -1e9f, -1e9f};
                for (int corner = 0; corner < 8; ++corner) {
                    std::array<float, 3> local{
                        corner & 1 ? inst.box[3] : inst.box[0],
                        corner & 2 ? inst.box[4] : inst.box[1],
                        corner & 4 ? inst.box[5] : inst.box[2]};
                    auto w = xform(local, inst.matrix);
                    for (int k = 0; k < 3; ++k) {
                        p.lo[k] = std::min(p.lo[k], w[k]);
                        p.hi[k] = std::max(p.hi[k], w[k]);
                    }
                }
                const float ex = p.hi[0] - p.lo[0], ey = p.hi[1] - p.lo[1],
                            ez = p.hi[2] - p.lo[2];
                const bool foliage = hasAny(p.name, {"FOL_", "LEAV", "PALM",
                    "TREE", "TRUNK", "BRANCH", "BUSH", "IVY", "GRASS",
                    "FLOWER", "PLANT", "HEDGE"});
                const bool water = hasAny(p.name, {"SRF_WATER",
                    "WATERSURFACE", "WATERGROUND", "WATERLEVEL"});
                const bool nonSolid = foliage || water ||
                    hasAny(p.name, {"SGN_", "SIGN", "LAMP", "LIGHT",
                        "LANTERN", "DECAL", "BLOB", "WIRE", "CABLE",
                        "BANNER", "FLAG", "AWNING", "CANOPY", "TARP"});
                const bool groundName = hasAny(p.name, {"ROAD", "GROUND",
                    "GRND", "FLOOR", "STAIR", "RAMP", "SIDEWALK", "PAVER",
                    "PAVEMENT", "PLAZA", "STREET", "ASPHALT", "MARKETFLOOR",
                    "GEO", "CELL_", "TERRAIN", "LAWN"});
                p.collisionProxy = hasAny(p.name, {"COLLISION", "BLOCKING"});
                p.skippedHelper = hasAny(p.name, {"DECAL", "RAINSTOPPER"}) ||
                                  p.name.rfind("BLOB", 0) == 0;
                const bool isGeo = inst.w2 == 15;
                // Old Swift rule, verbatim semantics.
                p.oldGround = !foliage && !water &&
                    (p.collisionProxy
                         ? p.name.find("STAIR") != std::string::npos
                         : (isGeo || groundName ||
                            (ez < 0.55f && p.lo[2] <= groundZ + 1.0f &&
                             !nonSolid)));
                // Old AABB caps: reach<95 (player at the instance =>
                // always true locally), extent.x/y < 90.
                p.oldBoxKept = ex < 90.0f && ey < 90.0f;
                placed.push_back(std::move(p));
            }
        }
    }
    std::printf("placed instances (deduped)=%zu area x[%.1f..%.1f] "
                "y[%.1f..%.1f]\n", placed.size(), area[0], area[2],
                area[1], area[3]);

    // Meshes for every referenced model id.
    std::unordered_map<std::uint32_t, std::vector<const PermMesh*>> meshById;
    std::vector<PermTempResult> keepAlive;
    {
        std::set<int> entriesNeeded;
        std::set<std::uint32_t> modelsNeeded;
        for (const auto& p : placed) {
            modelsNeeded.insert(p.modelId);
            auto it = cat.meshEntry.find(p.modelId);
            if (it != cat.meshEntry.end()) entriesNeeded.insert(it->second);
        }
        std::printf("models needed=%zu mesh entries needed=%zu\n",
                    modelsNeeded.size(), entriesNeeded.size());
        for (int e : entriesNeeded) {
            PermTempResult res;
            if (!parseEntryMeshes(e, res)) continue;
            keepAlive.push_back(std::move(res));
        }
        for (const auto& res : keepAlive)
            for (const PermMesh& m : res.meshes)
                if (modelsNeeded.count(m.resourceId))
                    meshById[m.resourceId].push_back(&m);
        std::size_t resolved = 0;
        for (std::uint32_t id : modelsNeeded)
            if (meshById.count(id)) ++resolved;
        std::printf("models resolved to meshes=%zu/%zu\n", resolved,
                    modelsNeeded.size());
    }

    // World triangles of all placed instances (original geometry).
    std::vector<Tri> tris;
    std::vector<std::size_t> triCountByPlaced(placed.size(), 0);
    for (std::size_t i = 0; i < placed.size(); ++i) {
        auto it = meshById.find(placed[i].modelId);
        if (it == meshById.end()) continue;
        for (const PermMesh* m : it->second) {
            for (std::size_t k = 0; k + 2 < m->indices.size(); k += 3) {
                Tri t;
                t.placed = static_cast<int>(i);
                const std::uint32_t idx[3] = {m->indices[k], m->indices[k + 1],
                                              m->indices[k + 2]};
                bool ok = true;
                std::array<float, 3>* corners[3] = {&t.a, &t.b, &t.c};
                for (int c = 0; c < 3; ++c) {
                    if (idx[c] >= m->vertices.size()) { ok = false; break; }
                    *corners[c] = xform(m->vertices[idx[c]].position,
                                        placed[i].matrix);
                }
                if (!ok) continue;
                const float ux = t.b[0] - t.a[0], uy = t.b[1] - t.a[1],
                            uz = t.b[2] - t.a[2];
                const float vx = t.c[0] - t.a[0], vy = t.c[1] - t.a[1],
                            vz = t.c[2] - t.a[2];
                const float nx = uy * vz - uz * vy, ny = uz * vx - ux * vz,
                            nz = ux * vy - uy * vx;
                const float len = std::sqrt(nx * nx + ny * ny + nz * nz);
                t.nz = len > 1e-9f ? nz / len : 0.0f;
                tris.push_back(t);
                ++triCountByPlaced[i];
            }
        }
    }
    std::printf("world triangles=%zu\n", tris.size());

    // Spatial hash over triangles (4 m cells) for point queries.
    std::unordered_map<long long, std::vector<int>> grid;
    auto cellKey = [](int cx, int cy) {
        return (static_cast<long long>(cx) << 32) ^
               (static_cast<unsigned int>(cy));
    };
    for (int i = 0; i < static_cast<int>(tris.size()); ++i) {
        const Tri& t = tris[i];
        const float mnx = std::min({t.a[0], t.b[0], t.c[0]});
        const float mxx = std::max({t.a[0], t.b[0], t.c[0]});
        const float mny = std::min({t.a[1], t.b[1], t.c[1]});
        const float mxy = std::max({t.a[1], t.b[1], t.c[1]});
        for (int cx = static_cast<int>(std::floor(mnx / 4));
             cx <= static_cast<int>(std::floor(mxx / 4)); ++cx)
            for (int cy = static_cast<int>(std::floor(mny / 4));
                 cy <= static_cast<int>(std::floor(mxy / 4)); ++cy)
                grid[cellKey(cx, cy)].push_back(i);
    }

    // RoadNetwork lanes (Game.big entry 569 chunk 0x94132761).
    road::Network net;
    {
        std::vector<std::uint8_t> perm;
        bool ok = false;
        if (decodeEntry(569, perm)) {
            for (std::size_t i = 0; i + 16 <= perm.size(); i += 4) {
                if (rd32(&perm[i]) == 0x94132761u) {
                    const std::uint32_t sz = rd32(&perm[i + 4]);
                    if (i + 16 + sz <= perm.size())
                        ok = road::parseRoadNetwork(&perm[i], 16 + sz, net);
                    break;
                }
            }
        }
        std::printf("road network ok=%d lanes=%zu pedestrian=%d\n", ok,
                    net.lanes.size(), net.pedestrianLanes);
        if (!ok) return 1;
    }

    // Sample lanes inside the NM area (+10 m), every 0.5 m.
    struct Sample {
        float x, y, laneZ;
        int lane;
        bool pedestrian;
        float dist = 0;    // arc distance along the lane
        float heading = 0; // lane heading at the sample
        // old rule results
        bool oldBox = false; float oldBoxTop = 0;
        bool oldTri = false; float oldTriZ = 0;
        // truth: highest up-facing original triangle at/below laneZ+1.2
        bool truth = false; float truthZ = 0; int truthPlaced = -1;
        bool truthProxy = false; float truthProxyZ = 0;
    };
    std::vector<Sample> samples;
    const float cosSlope = 0.643f; // cos(50 deg), app default
    for (int li = 0; li < static_cast<int>(net.lanes.size()); ++li) {
        const road::Lane& lane = net.lanes[li];
        if (lane.bbox[2] < area[0] - 10 || lane.bbox[0] > area[2] + 10 ||
            lane.bbox[3] < area[1] - 10 || lane.bbox[1] > area[3] + 10)
            continue;
        for (float d = 0; d <= lane.length; d += 0.5f) {
            road::Vec3f pos;
            float heading = 0;
            if (!road::sampleLane(net, li, d, pos, heading)) continue;
            if (pos.x < area[0] - 10 || pos.x > area[2] + 10 ||
                pos.y < area[1] - 10 || pos.y > area[3] + 10)
                continue;
            Sample s;
            s.x = pos.x; s.y = pos.y; s.laneZ = pos.z;
            s.lane = li; s.pedestrian = lane.pedestrian;
            s.dist = d; s.heading = heading;
            samples.push_back(s);
        }
    }
    std::printf("lane samples in NM area=%zu\n", samples.size());

    // Old AABB ground boxes (with caps) + truth AABB list.
    for (Sample& s : samples) {
        float bestOld = -1e9f;
        for (const Placed& p : placed) {
            if (!p.oldGround || !p.oldBoxKept || p.skippedHelper) continue;
            if (s.x < p.lo[0] || s.x > p.hi[0] || s.y < p.lo[1] ||
                s.y > p.hi[1])
                continue;
            if (p.hi[2] > bestOld && p.hi[2] <= s.laneZ + 2.0f) {
                bestOld = p.hi[2];
                s.oldBox = true;
                s.oldBoxTop = p.hi[2];
            }
        }
        // Triangles at this point.
        auto git = grid.find(cellKey(
            static_cast<int>(std::floor(s.x / 4)),
            static_cast<int>(std::floor(s.y / 4))));
        if (git == grid.end()) continue;
        float bestTruth = -1e9f, bestOldTri = -1e9f, bestProxy = -1e9f;
        for (int ti : git->second) {
            const Tri& t = tris[ti];
            if (std::fabs(t.nz) < cosSlope) continue; // not walkable
            float z = 0;
            if (!pointInTri2D(s.x, s.y, t, z)) continue;
            if (z > s.laneZ + 1.2f || z < s.laneZ - 6.0f) continue;
            const Placed& p = placed[t.placed];
            if (p.skippedHelper) continue;
            if (z > bestTruth) {
                bestTruth = z;
                s.truth = true; s.truthZ = z; s.truthPlaced = t.placed;
            }
            if (p.collisionProxy && z > bestProxy) {
                bestProxy = z;
                s.truthProxy = true; s.truthProxyZ = z;
            }
            // Old triangle rule: only oldGround instances, resident
            // mesh, instance centre within 55 m of the player
            // (player assumed at the sample), 90k cap ignored here
            // (counted separately below).
            if (p.oldGround) {
                const float cx = (p.lo[0] + p.hi[0]) / 2 - s.x;
                const float cy = (p.lo[1] + p.hi[1]) / 2 - s.y;
                // app uses reach = centreDist - diagXY/2 < 55
                const float diagXY = std::hypot(p.hi[0] - p.lo[0],
                                                p.hi[1] - p.lo[1]);
                if (std::hypot(cx, cy) - diagXY / 2 < 55.0f &&
                    z > bestOldTri) {
                    bestOldTri = z;
                    s.oldTri = true; s.oldTriZ = z;
                }
            }
        }
    }

    // ---- Statistics -------------------------------------------------
    auto stats = [&](const char* label, bool pedOnly, bool all) {
        long n = 0, truth = 0, oldBox = 0, oldTri = 0, oldAny = 0;
        long gapOld = 0, gapTruth = 0;
        double boxErrSum = 0; long boxErrN = 0; float boxErrMax = 0;
        double triErrSum = 0; long triErrN = 0;
        for (const Sample& s : samples) {
            if (!all && s.pedestrian != pedOnly) continue;
            ++n;
            truth += s.truth;
            oldBox += s.oldBox;
            oldTri += s.oldTri;
            oldAny += (s.oldBox || s.oldTri);
            if (s.truth && !s.oldBox && !s.oldTri) ++gapOld;
            if (!s.truth) ++gapTruth;
            if (s.oldBox && s.truth) {
                const float e = std::fabs(s.oldBoxTop - s.truthZ);
                boxErrSum += e; ++boxErrN;
                boxErrMax = std::max(boxErrMax, e);
            }
            if (s.oldTri && s.truth) {
                triErrSum += std::fabs(s.oldTriZ - s.truthZ);
                ++triErrN;
            }
        }
        std::printf("[%s] samples=%ld truthTri=%ld oldBox=%ld oldTri=%ld "
                    "oldAny=%ld gapOldRule=%ld noTruthTri=%ld\n",
                    label, n, truth, oldBox, oldTri, oldAny, gapOld, gapTruth);
        if (boxErrN)
            std::printf("    AABB-top vs truth: mean|err|=%.3f m max=%.3f m "
                        "(n=%ld)\n", boxErrSum / boxErrN, boxErrMax, boxErrN);
        if (triErrN)
            std::printf("    oldTri vs truth:   mean|err|=%.3f m (n=%ld)\n",
                        triErrSum / triErrN, triErrN);
    };
    stats("all lanes", false, true);
    stats("pedestrian", true, false);
    stats("drivable", false, false);

    // Who provides truth where the old rule has a gap?
    std::map<std::string, long> gapProviders;
    std::map<std::string, long> truthProviders;
    std::vector<const Sample*> gapSamples;
    for (const Sample& s : samples) {
        if (s.truth && s.truthPlaced >= 0)
            truthProviders[placed[s.truthPlaced].name]++;
        if (s.truth && !s.oldBox && !s.oldTri) {
            gapSamples.push_back(&s);
            if (s.truthPlaced >= 0)
                gapProviders[placed[s.truthPlaced].name]++;
        }
    }
    std::printf("top truth providers:\n");
    {
        std::vector<std::pair<long, std::string>> v;
        for (auto& kv : truthProviders) v.push_back({kv.second, kv.first});
        std::sort(v.rbegin(), v.rend());
        for (std::size_t i = 0; i < std::min<std::size_t>(v.size(), 15); ++i)
            std::printf("  %6ld  %s\n", v[i].first, v[i].second.c_str());
    }
    std::printf("gap providers (truth exists, old rule misses):\n");
    {
        std::vector<std::pair<long, std::string>> v;
        for (auto& kv : gapProviders) v.push_back({kv.second, kv.first});
        std::sort(v.rbegin(), v.rend());
        for (std::size_t i = 0; i < std::min<std::size_t>(v.size(), 25); ++i)
            std::printf("  %6ld  %s\n", v[i].first, v[i].second.c_str());
        std::printf("  distinct gap provider names=%zu gapSamples=%zu\n",
                    v.size(), gapSamples.size());
    }
    // Properties of gap-provider instances vs oldGround instances.
    {
        std::set<int> gapInst, groundInst;
        for (const Sample* s : gapSamples)
            if (s->truthPlaced >= 0) gapInst.insert(s->truthPlaced);
        for (std::size_t i = 0; i < placed.size(); ++i)
            if (placed[i].oldGround) groundInst.insert(static_cast<int>(i));
        auto describe = [&](const char* label, const std::set<int>& set) {
            long w2geo = 0, proxy = 0, bigExtent = 0, noMesh = 0;
            float maxEx = 0, maxEy = 0, maxEz = 0;
            std::map<std::uint32_t, long> w2hist;
            for (int i : set) {
                const Placed& p = placed[i];
                w2hist[p.w2]++;
                w2geo += p.w2 == 15;
                proxy += p.collisionProxy;
                const float ex = p.hi[0] - p.lo[0], ey = p.hi[1] - p.lo[1],
                            ez = p.hi[2] - p.lo[2];
                bigExtent += (ex >= 90 || ey >= 90);
                maxEx = std::max(maxEx, ex);
                maxEy = std::max(maxEy, ey);
                maxEz = std::max(maxEz, ez);
                noMesh += triCountByPlaced[i] == 0;
            }
            std::printf("[%s] instances=%zu w2==15:%ld proxy:%ld "
                        "extent>=90:%ld noMeshTris:%ld maxExtent=%.1fx%.1fx%.1f "
                        "w2hist:", label, set.size(), w2geo, proxy, bigExtent,
                        noMesh, maxEx, maxEy, maxEz);
            for (auto& kv : w2hist) std::printf(" %u:%ld", kv.first, kv.second);
            std::printf("\n");
        };
        describe("gap providers", gapInst);
        describe("oldGround", groundInst);
    }
    // Instances the old rule calls ground but whose AABB top is far
    // above the walkable truth (roof-as-ground / snap-up hazard).
    {
        long hazard = 0;
        std::map<std::string, long> hazardNames;
        for (const Sample& s : samples)
            if (s.oldBox && s.truth && s.oldBoxTop - s.truthZ > 0.55f) {
                ++hazard;
                // find provider name again (cheap enough at this scale
                // only via truthPlaced when same instance; approximate
                // with truth provider for the report)
                if (s.truthPlaced >= 0)
                    hazardNames[placed[s.truthPlaced].name]++;
            }
        std::printf("samples where old AABB top > truth+0.55m: %ld\n", hazard);
    }
    // Spawn point check.
    {
        float best = -1e9f;
        int bestPlaced = -1;
        auto git = grid.find(cellKey(
            static_cast<int>(std::floor(spawnX / 4)),
            static_cast<int>(std::floor(spawnY / 4))));
        if (git != grid.end())
            for (int ti : git->second) {
                const Tri& t = tris[ti];
                if (std::fabs(t.nz) < cosSlope) continue;
                float z = 0;
                if (pointInTri2D(spawnX, spawnY, t, z) && z > best &&
                    z <= groundZ + 1.2f) {
                    best = z;
                    bestPlaced = t.placed;
                }
            }
        std::printf("spawn (%.0f,%.0f): truth ground z=%.3f by %s "
                    "(app groundZ=%.1f)\n", spawnX, spawnY, best,
                    bestPlaced >= 0 ? placed[bestPlaced].name.c_str() : "-",
                    groundZ);
    }

    // Diagnose samples without truth: is there any original
    // triangle at the point at all (any slope / any height)?
    {
        long noTriAtAll = 0, onlySteep = 0, zAbove = 0, zBelow = 0;
        std::map<std::string, long> nearestNames;
        double dzSum = 0; long dzN = 0; float dzMin = 1e9f, dzMax = -1e9f;
        for (const Sample& s : samples) {
            if (s.truth) continue;
            auto git = grid.find(cellKey(
                static_cast<int>(std::floor(s.x / 4)),
                static_cast<int>(std::floor(s.y / 4))));
            bool any = false, anyFlat = false;
            float bestDz = 1e9f;
            int bestPlaced = -1;
            if (git != grid.end())
                for (int ti : git->second) {
                    const Tri& t = tris[ti];
                    float z = 0;
                    if (!pointInTri2D(s.x, s.y, t, z)) continue;
                    any = true;
                    if (std::fabs(t.nz) >= cosSlope) {
                        anyFlat = true;
                        if (std::fabs(z - s.laneZ) < std::fabs(bestDz)) {
                            bestDz = z - s.laneZ;
                            bestPlaced = t.placed;
                        }
                    }
                }
            if (!any) ++noTriAtAll;
            else if (!anyFlat) ++onlySteep;
            else {
                if (bestDz > 1.2f) ++zAbove;
                else if (bestDz < -6.0f) ++zBelow;
                dzSum += bestDz; ++dzN;
                dzMin = std::min(dzMin, bestDz);
                dzMax = std::max(dzMax, bestDz);
                if (bestPlaced >= 0) nearestNames[placed[bestPlaced].name]++;
            }
        }
        std::printf("[no-truth diagnosis] noTriAtAll=%ld onlySteep=%ld "
                    "flatButAboveWindow=%ld flatButBelowWindow=%ld\n",
                    noTriAtAll, onlySteep, zAbove, zBelow);
        if (dzN)
            std::printf("    nearest flat dz vs laneZ: mean=%.2f min=%.2f "
                        "max=%.2f (n=%ld)\n", dzSum / dzN, dzMin, dzMax, dzN);
        {
            std::map<int,long> h;
            for (const Sample& s : samples) {
                if (s.truth || !s.pedestrian) continue;
                auto git = grid.find(cellKey(
                    static_cast<int>(std::floor(s.x / 4)),
                    static_cast<int>(std::floor(s.y / 4))));
                float bestDz = 1e9f;
                if (git != grid.end())
                    for (int ti : git->second) {
                        const Tri& t = tris[ti];
                        if (std::fabs(t.nz) < cosSlope) continue;
                        float z = 0;
                        if (pointInTri2D(s.x, s.y, t, z) &&
                            std::fabs(z - s.laneZ) < std::fabs(bestDz))
                            bestDz = z - s.laneZ;
                    }
                if (bestDz < 1e8f) h[static_cast<int>(std::floor(bestDz))]++;
            }
            std::printf("    ped no-truth nearest dz by 1m bucket:");
            for (auto& kv : h) std::printf(" [%d]=%ld", kv.first, kv.second);
            std::printf("\n");
        }
        std::vector<std::pair<long, std::string>> v;
        for (auto& kv : nearestNames) v.push_back({kv.second, kv.first});
        std::sort(v.rbegin(), v.rend());
        for (std::size_t i = 0; i < std::min<std::size_t>(v.size(), 10); ++i)
            std::printf("    nearest %6ld  %s\n", v[i].first, v[i].second.c_str());
    }
    // Old triangle-cap simulation at the spawn and at every 20th
    // pedestrian sample: ground-role triangles within reach<55 of
    // the player, in placed order (nearest first), cap 90,000.
    // Question: does the cap starve the ground under the player?
    {
        auto capCheck = [&](float px, float py, const char* label) {
            std::vector<int> order;
            for (std::size_t i = 0; i < placed.size(); ++i) {
                const Placed& p = placed[i];
                if (p.skippedHelper || triCountByPlaced[i] == 0) continue;
                const float cx = (p.lo[0] + p.hi[0]) / 2 - px;
                const float cy = (p.lo[1] + p.hi[1]) / 2 - py;
                const float diagXY = std::hypot(p.hi[0] - p.lo[0],
                                                p.hi[1] - p.lo[1]);
                if (std::hypot(cx, cy) - diagXY / 2 < 55.0f)
                    order.push_back(static_cast<int>(i));
            }
            std::sort(order.begin(), order.end(), [&](int a, int b) {
                return (placed[a].oldGround ? 0 : 1) <
                       (placed[b].oldGround ? 0 : 1);
            });
            long groundTris = 0, totalTris = 0;
            for (int i : order) {
                totalTris += static_cast<long>(triCountByPlaced[i]);
                if (placed[i].oldGround)
                    groundTris += static_cast<long>(triCountByPlaced[i]);
            }
            std::printf("[cap %s] instancesIn55m=%zu groundTris=%ld "
                        "totalTris=%ld cap90000 %s\n", label, order.size(),
                        groundTris, totalTris,
                        groundTris > 90000 ? "EXCEEDED by ground alone"
                                           : "ok for ground");
        };
        capCheck(spawnX, spawnY, "spawn");
        int checked = 0;
        long exceeded = 0;
        for (std::size_t i = 0; i < samples.size(); i += 20) {
            if (!samples[i].pedestrian) continue;
            long groundTris = 0;
            for (std::size_t j = 0; j < placed.size(); ++j) {
                const Placed& p = placed[j];
                if (!p.oldGround || p.skippedHelper) continue;
                const float cx = (p.lo[0] + p.hi[0]) / 2 - samples[i].x;
                const float cy = (p.lo[1] + p.hi[1]) / 2 - samples[i].y;
                const float diagXY = std::hypot(p.hi[0] - p.lo[0],
                                                p.hi[1] - p.lo[1]);
                if (std::hypot(cx, cy) - diagXY / 2 < 55.0f)
                    groundTris += static_cast<long>(triCountByPlaced[j]);
            }
            ++checked;
            if (groundTris > 90000) ++exceeded;
        }
        std::printf("[cap ped-lane sweep] positions=%d groundTris>90k at "
                    "%ld\n", checked, exceeded);
    }

    // Height offset truth vs lane z (justifies the query window
    // from data, not from a guessed threshold).
    {
        std::map<int, long> hist; // dz bucketed by 0.25 m
        double sum = 0; long n = 0; float mn = 1e9f, mx = -1e9f;
        for (const Sample& s : samples) {
            if (!s.truth) continue;
            const float dz = s.truthZ - s.laneZ;
            hist[static_cast<int>(std::floor(dz / 0.25f))]++;
            sum += dz; ++n;
            mn = std::min(mn, dz); mx = std::max(mx, dz);
        }
        std::printf("[truthZ-laneZ] n=%ld mean=%.3f min=%.3f max=%.3f\n",
                    n, sum / n, mn, mx);
        for (auto& kv : hist)
            std::printf("    dz [%+.2f..%+.2f): %ld\n", kv.first * 0.25,
                        kv.first * 0.25 + 0.25, kv.second);
    }
    // Corrected rule evaluation: ground = highest up-facing
    // original triangle at the point (no name/w2 gate, no extent
    // cap, no global triangle cap; spatial hash cell only).
    // Window relative to lane z here; in the app relative to feet.
    {
        long covered = 0, examinedMax = 0;
        double examinedSum = 0;
        for (const Sample& s : samples) {
            auto git = grid.find(cellKey(
                static_cast<int>(std::floor(s.x / 4)),
                static_cast<int>(std::floor(s.y / 4))));
            if (git == grid.end()) continue;
            examinedSum += static_cast<double>(git->second.size());
            examinedMax = std::max(examinedMax,
                                   static_cast<long>(git->second.size()));
            float best = -1e9f;
            for (int ti : git->second) {
                const Tri& t = tris[ti];
                if (std::fabs(t.nz) < cosSlope) continue;
                if (placed[t.placed].skippedHelper) continue;
                float z = 0;
                if (pointInTri2D(s.x, s.y, t, z) &&
                    z <= s.laneZ + 1.2f && z >= s.laneZ - 6.0f)
                    best = std::max(best, z);
            }
            if (best > -1e8f) ++covered;
        }
        std::printf("[corrected rule] covered=%ld/%zu trisPerQuery "
                    "mean=%.0f max=%ld (4 m hash cell, no global cap)\n",
                    covered, samples.size(),
                    examinedSum / static_cast<double>(samples.size()),
                    examinedMax);
    }
    // Bogus-extent instances (data hygiene for the AABB path).
    {
        long huge = 0;
        for (const Placed& p : placed)
            if (p.hi[0] - p.lo[0] > 1000 || p.hi[1] - p.lo[1] > 1000)
                ++huge;
        std::printf("[hygiene] instances with extent>1000m: %ld of %zu\n",
                    huge, placed.size());
    }

    // Walk simulation along pedestrian lanes: feet height carried
    // from sample to sample (0.5 m steps), ground query window
    // [feet-0.55, feet+0.55] (snap/step), corrected rule (any
    // up-facing original triangle). Starts at laneZ of first
    // covered sample per lane.
    {
        long total = 0, covered = 0, lost = 0;
        int curLane = -1;
        float feet = 0;
        bool haveFeet = false;
        for (const Sample& s : samples) {
            if (!s.pedestrian) continue;
            if (s.lane != curLane) { curLane = s.lane; haveFeet = false; }
            ++total;
            const float ref = haveFeet ? feet : s.laneZ;
            auto git = grid.find(cellKey(
                static_cast<int>(std::floor(s.x / 4)),
                static_cast<int>(std::floor(s.y / 4))));
            float best = -1e9f;
            if (git != grid.end())
                for (int ti : git->second) {
                    const Tri& t = tris[ti];
                    if (std::fabs(t.nz) < cosSlope) continue;
                    if (placed[t.placed].skippedHelper) continue;
                    float z = 0;
                    if (pointInTri2D(s.x, s.y, t, z) &&
                        z <= ref + 0.55f && z >= ref - 1.0f &&
                        (best < -1e8f ||
                         std::fabs(z - ref) < std::fabs(best - ref)))
                        best = z;
                }
            if (best > -1e8f) { ++covered; feet = best; haveFeet = true; }
            else if (haveFeet) ++lost;
        }
        std::printf("[walk sim ped lanes] samples=%ld covered=%ld "
                    "lostAfterStart=%ld\n", total, covered, lost);
    }

    // ---- Phase 3 Teil A: Westsegment + Walk-Simulation ----------
    // Every no-truth sample gets a category with evidence; walk
    // variants test feet-relative windows against the runtime
    // rule (highest surface in [feet-down, feet+up]).
    {
        std::printf("\n===== PHASE 3 TEIL A =====\n");
        struct Hit { float z; float nz; int placed; };
        auto hitsAt = [&](float x, float y, std::vector<Hit>& out) {
            out.clear();
            auto git = grid.find(cellKey(
                static_cast<int>(std::floor(x / 4)),
                static_cast<int>(std::floor(y / 4))));
            if (git == grid.end()) return;
            for (int ti : git->second) {
                const Tri& t = tris[static_cast<std::size_t>(ti)];
                float z = 0;
                if (pointInTri2D(x, y, t, z))
                    out.push_back({z, t.nz, t.placed});
            }
        };
        auto isFlat = [&](const Hit& h) {
            return std::fabs(h.nz) >= cosSlope &&
                   !placed[static_cast<std::size_t>(h.placed)]
                        .skippedHelper;
        };
        struct Diag {
            int cat = 0; // 0 truth, see catNames below
            bool any = false, anyFlat = false, anySteep = false;
            bool helperInWindow = false;
            bool flatAbove = false, flatBelow = false;
            float aboveDz = 1e9f, belowDz = -1e9f, nearestFlatDz = 1e9f;
            float nearestSteepDz = 1e9f;
            int abovePlaced = -1, belowPlaced = -1;
            int nearestFlatPlaced = -1, helperPlaced = -1;
            int flatCount = 0, steepCount = 0;
            bool inBlocking = false; float blockingTop = -1e9f;
            int tallCount = 0; bool inTallShell = false;
            float boundaryDist = 0; // signed, + inside NM area
            float lateralTruth = -1; // m to truth-window flat, -1 none<=10
            float perpPlus2 = 1e9f, perpMinus2 = 1e9f; // nearest flat dz
        };
        const char* catNames[] = {
            "truth", "helper-only-in-window", "no-triangle-at-all",
            "only-steep", "flat-above-only dz<=3.5",
            "flat-above-only dz>3.5", "flat-below-only",
            "flat-both-sides-gap"};
        std::vector<Diag> diag(samples.size());
        std::vector<Hit> hits;
        for (std::size_t i = 0; i < samples.size(); ++i) {
            const Sample& s = samples[i];
            Diag& d = diag[i];
            d.boundaryDist = std::min(
                std::min(s.x - area[0], area[2] - s.x),
                std::min(s.y - area[1], area[3] - s.y));
            if (s.truth) { d.cat = 0; continue; }
            hitsAt(s.x, s.y, hits);
            d.any = !hits.empty();
            for (const Hit& h : hits) {
                const float dz = h.z - s.laneZ;
                const Placed& p = placed[static_cast<std::size_t>(h.placed)];
                if (std::fabs(h.nz) >= cosSlope && p.skippedHelper &&
                    dz >= -6.0f && dz <= 1.2f) {
                    d.helperInWindow = true;
                    d.helperPlaced = h.placed;
                }
                if (isFlat(h)) {
                    d.anyFlat = true;
                    ++d.flatCount;
                    if (std::fabs(dz) < std::fabs(d.nearestFlatDz)) {
                        d.nearestFlatDz = dz;
                        d.nearestFlatPlaced = h.placed;
                    }
                    if (dz > 1.2f) {
                        d.flatAbove = true;
                        if (dz < d.aboveDz) {
                            d.aboveDz = dz; d.abovePlaced = h.placed;
                        }
                    } else if (dz < -6.0f) {
                        d.flatBelow = true;
                        if (dz > d.belowDz) {
                            d.belowDz = dz; d.belowPlaced = h.placed;
                        }
                    }
                } else if (std::fabs(h.nz) < cosSlope) {
                    d.anySteep = true;
                    ++d.steepCount;
                    if (std::fabs(dz) < std::fabs(d.nearestSteepDz))
                        d.nearestSteepDz = dz;
                }
            }
            if (d.helperInWindow) d.cat = 1;
            else if (!d.any) d.cat = 2;
            else if (!d.anyFlat) d.cat = 3;
            else if (d.flatAbove && d.flatBelow) d.cat = 7;
            else if (d.flatAbove) d.cat = d.aboveDz <= 3.5f ? 4 : 5;
            else if (d.flatBelow) d.cat = 6;
            else d.cat = 3; // flat only in window would be truth
            // Building footprint / tall shell containing the point.
            for (const Placed& p : placed) {
                if (s.x < p.lo[0] || s.x > p.hi[0] || s.y < p.lo[1] ||
                    s.y > p.hi[1])
                    continue;
                if (p.collisionProxy) {
                    d.inBlocking = true;
                    d.blockingTop = std::max(d.blockingTop, p.hi[2]);
                }
                const float ez = p.hi[2] - p.lo[2];
                if (ez > 3.0f && ez < 1000.0f && p.lo[2] < s.laneZ &&
                    p.hi[2] > s.laneZ + 2.0f) {
                    ++d.tallCount;
                    if (p.w2 == 15) d.inTallShell = true;
                }
            }
            // Lateral search: truth-window flat surface sideways?
            const float radii[] = {0.5f, 1.0f, 1.5f, 2.0f, 3.0f,
                                   4.0f, 5.0f, 7.0f, 10.0f};
            for (float r : radii) {
                bool found = false;
                for (int a = 0; a < 12 && !found; ++a) {
                    const float ang = static_cast<float>(a) * 0.5235988f;
                    hitsAt(s.x + r * std::cos(ang),
                           s.y + r * std::sin(ang), hits);
                    for (const Hit& h : hits)
                        if (isFlat(h) && h.z >= s.laneZ - 6.0f &&
                            h.z <= s.laneZ + 1.2f) { found = true; break; }
                }
                if (found) { d.lateralTruth = r; break; }
            }
            // Perpendicular nearest-flat dz at +/-2 m (sidewalk test).
            const float dx = std::sin(s.heading), dy = std::cos(s.heading);
            for (int side = 0; side < 2; ++side) {
                const float off = side == 0 ? 2.0f : -2.0f;
                hitsAt(s.x + dy * off, s.y - dx * off, hits);
                float best = 1e9f;
                for (const Hit& h : hits)
                    if (isFlat(h) &&
                        std::fabs(h.z - s.laneZ) < std::fabs(best))
                        best = h.z - s.laneZ;
                if (side == 0) d.perpPlus2 = best; else d.perpMinus2 = best;
            }
        }
        // Category table (all / pedestrian / drivable).
        for (int c = 1; c < 8; ++c) {
            long n = 0, ped = 0;
            for (std::size_t i = 0; i < samples.size(); ++i)
                if (diag[i].cat == c) { ++n; ped += samples[i].pedestrian; }
            if (n)
                std::printf("[cat %d] %-28s n=%ld ped=%ld drivable=%ld\n",
                            c, catNames[c], n, ped, n - ped);
        }
        // Per-category evidence summary.
        for (int c = 1; c < 8; ++c) {
            long n = 0, blocking = 0, tallShell = 0, steep = 0;
            long latNone = 0, latNear = 0;
            float bMin = 1e9f, bMax = -1e9f, dzMin = 1e9f, dzMax = -1e9f;
            double dzSum = 0; long dzN = 0;
            std::map<std::string, long> providers;
            for (std::size_t i = 0; i < samples.size(); ++i) {
                if (diag[i].cat != c) continue;
                ++n;
                blocking += diag[i].inBlocking;
                tallShell += diag[i].inTallShell;
                steep += diag[i].anySteep;
                if (diag[i].lateralTruth < 0) ++latNone;
                else if (diag[i].lateralTruth <= 2.0f) ++latNear;
                bMin = std::min(bMin, diag[i].boundaryDist);
                bMax = std::max(bMax, diag[i].boundaryDist);
                if (diag[i].nearestFlatPlaced >= 0) {
                    providers[placed[static_cast<std::size_t>(
                        diag[i].nearestFlatPlaced)].name]++;
                    dzMin = std::min(dzMin, diag[i].nearestFlatDz);
                    dzMax = std::max(dzMax, diag[i].nearestFlatDz);
                    dzSum += diag[i].nearestFlatDz; ++dzN;
                }
            }
            if (!n) continue;
            std::printf("  cat%d evidence: inBlocking=%ld inTallShell=%ld "
                        "steepAtPoint=%ld lateralTruth<=2m:%ld none<=10m:%ld "
                        "boundaryDist[%.1f..%.1f]",
                        c, blocking, tallShell, steep, latNear, latNone,
                        bMin, bMax);
            if (dzN)
                std::printf(" nearestFlatDz mean=%.2f [%.2f..%.2f]",
                            dzSum / static_cast<double>(dzN), dzMin, dzMax);
            std::printf("\n");
            std::vector<std::pair<long, std::string>> v;
            for (auto& kv : providers) v.push_back({kv.second, kv.first});
            std::sort(v.rbegin(), v.rend());
            for (std::size_t k = 0; k < std::min<std::size_t>(v.size(), 6); ++k)
                std::printf("    provider %6ld %s\n", v[k].first,
                            v[k].second.c_str());
        }
        // CSV dump of all 871 (private output dir only).
        {
            std::ofstream csv(outDir + "/west871.csv");
            csv << "x,y,lane,laneType,intersection,speed,dist,laneZ,cat,"
                   "nearestFlatDz,nearestFlatName,nearestFlatScene,"
                   "aboveDz,aboveName,belowDz,belowName,steep,steepDz,"
                   "flatCount,steepCount,inBlocking,blockingTop,tallCount,"
                   "boundaryDist,lateralTruth,perpPlus2Dz,perpMinus2Dz\n";
            for (std::size_t i = 0; i < samples.size(); ++i) {
                if (samples[i].truth) continue;
                const Sample& s = samples[i];
                const Diag& d = diag[i];
                const road::Lane& lane = net.lanes[static_cast<std::size_t>(s.lane)];
                auto nameOf = [&](int idx) {
                    return idx >= 0 ? placed[static_cast<std::size_t>(idx)].name
                                    : std::string("-");
                };
                auto sc = [&](int idx) {
                    return idx >= 0 ? placed[static_cast<std::size_t>(idx)].scene
                                    : std::string("-");
                };
                char buf[1024];
                std::snprintf(buf, sizeof(buf),
                    "%.2f,%.2f,%d,%s,%d,%.2f,%.1f,%.3f,%d,%.3f,%s,%s,"
                    "%.3f,%s,%.3f,%s,%d,%.3f,%d,%d,%d,%.3f,%d,%.2f,%.1f,"
                    "%.3f,%.3f\n",
                    s.x, s.y, s.lane, s.pedestrian ? "ped" : "drv",
                    lane.intersection ? 1 : 0, lane.speed, s.dist, s.laneZ,
                    d.cat, d.nearestFlatDz, nameOf(d.nearestFlatPlaced).c_str(),
                    sc(d.nearestFlatPlaced).c_str(), d.aboveDz,
                    nameOf(d.abovePlaced).c_str(), d.belowDz,
                    nameOf(d.belowPlaced).c_str(), d.anySteep ? 1 : 0,
                    d.nearestSteepDz, d.flatCount, d.steepCount,
                    d.inBlocking ? 1 : 0, d.blockingTop, d.tallCount,
                    d.boundaryDist, d.lateralTruth, d.perpPlus2,
                    d.perpMinus2);
                csv << buf;
            }
            std::printf("wrote %s/west871.csv\n", outDir.c_str());
        }
        // West segment: pedestrian, nearest flat dz in [2,3).
        std::vector<std::size_t> west;
        for (std::size_t i = 0; i < samples.size(); ++i)
            if (!samples[i].truth && samples[i].pedestrian &&
                diag[i].nearestFlatDz >= 2.0f &&
                diag[i].nearestFlatDz < 3.0f)
                west.push_back(i);
        {
            float mnx = 1e9f, mxx = -1e9f, mny = 1e9f, mxy = -1e9f;
            float lzMin = 1e9f, lzMax = -1e9f, dzMin = 1e9f, dzMax = -1e9f;
            double lzSum = 0, dzSum = 0, geoSum = 0;
            std::map<int, long> byLane;
            std::map<std::string, long> byScene, byName;
            long steep = 0, below = 0, blocking = 0, latNear = 0, latNone = 0;
            for (std::size_t i : west) {
                const Sample& s = samples[i];
                mnx = std::min(mnx, s.x); mxx = std::max(mxx, s.x);
                mny = std::min(mny, s.y); mxy = std::max(mxy, s.y);
                lzMin = std::min(lzMin, s.laneZ);
                lzMax = std::max(lzMax, s.laneZ);
                dzMin = std::min(dzMin, diag[i].nearestFlatDz);
                dzMax = std::max(dzMax, diag[i].nearestFlatDz);
                lzSum += s.laneZ; dzSum += diag[i].nearestFlatDz;
                geoSum += s.laneZ + diag[i].nearestFlatDz;
                byLane[s.lane]++;
                if (diag[i].nearestFlatPlaced >= 0) {
                    const Placed& p = placed[static_cast<std::size_t>(
                        diag[i].nearestFlatPlaced)];
                    byScene[p.scene]++; byName[p.name]++;
                }
                steep += diag[i].anySteep;
                below += diag[i].flatBelow;
                blocking += diag[i].inBlocking;
                if (diag[i].lateralTruth < 0) ++latNone;
                else if (diag[i].lateralTruth <= 2.0f) ++latNear;
            }
            const double n = static_cast<double>(west.size());
            std::printf("[west] n=%zu bbox x[%.1f..%.1f] y[%.1f..%.1f] "
                        "laneZ mean=%.3f [%.3f..%.3f] geoZ mean=%.3f "
                        "dz mean=%.3f [%.3f..%.3f]\n",
                        west.size(), mnx, mxx, mny, mxy, lzSum / n, lzMin,
                        lzMax, geoSum / n, dzSum / n, dzMin, dzMax);
            std::printf("[west] steepAtPoint=%ld flatBelowWindow=%ld "
                        "inBlocking=%ld lateral<=2m:%ld none<=10m:%ld "
                        "lanes=%zu\n", steep, below, blocking, latNear,
                        latNone, byLane.size());
            for (auto& kv : byLane)
                std::printf("  west lane %d n=%ld\n", kv.first, kv.second);
            for (auto& kv : byName)
                std::printf("  west provider %ld %s\n", kv.second,
                            kv.first.c_str());
            for (auto& kv : byScene)
                std::printf("  west scene %ld %s\n", kv.second,
                            kv.first.c_str());
            // Perpendicular profile evidence at +/-2 m.
            long pIn = 0, mIn = 0, bothAbove = 0;
            for (std::size_t i : west) {
                const bool pin = diag[i].perpPlus2 >= -6.0f &&
                                 diag[i].perpPlus2 <= 1.2f;
                const bool min2 = diag[i].perpMinus2 >= -6.0f &&
                                  diag[i].perpMinus2 <= 1.2f;
                pIn += pin; mIn += min2;
                bothAbove += (diag[i].perpPlus2 > 1.2f &&
                              diag[i].perpMinus2 > 1.2f);
            }
            std::printf("[west] perp+2m inWindow=%ld perp-2m inWindow=%ld "
                        "bothSidesAbove=%ld\n", pIn, mIn, bothAbove);
        }
        // Per-lane no-truth table + continuity (laneZ vs geo).
        {
            std::map<int, std::vector<std::size_t>> byLane;
            for (std::size_t i = 0; i < samples.size(); ++i)
                byLane[samples[i].lane].push_back(i);
            std::vector<std::pair<long, int>> order;
            for (auto& kv : byLane) {
                long nt = 0;
                for (std::size_t i : kv.second) nt += !samples[i].truth;
                if (nt >= 5) order.push_back({nt, kv.first});
            }
            std::sort(order.rbegin(), order.rend());
            for (auto& pr : order) {
                const int li = pr.second;
                const road::Lane& lane = net.lanes[static_cast<std::size_t>(li)];
                const auto& idx = byLane[li];
                float lzMin = 1e9f, lzMax = -1e9f, dzMin = 1e9f, dzMax = -1e9f;
                double dzSum = 0; long dzN = 0, truthN = 0;
                for (std::size_t i : idx) {
                    lzMin = std::min(lzMin, samples[i].laneZ);
                    lzMax = std::max(lzMax, samples[i].laneZ);
                    truthN += samples[i].truth;
                    if (!samples[i].truth &&
                        diag[i].nearestFlatPlaced >= 0) {
                        dzMin = std::min(dzMin, diag[i].nearestFlatDz);
                        dzMax = std::max(dzMax, diag[i].nearestFlatDz);
                        dzSum += diag[i].nearestFlatDz; ++dzN;
                    }
                }
                std::printf("[lane %d] %s%s len=%.1f speed=%.2f samples=%zu "
                            "truth=%ld noTruth=%ld laneZ[%.2f..%.2f] "
                            "first(%.1f,%.1f,%.2f) last(%.1f,%.1f,%.2f)",
                            li, lane.pedestrian ? "ped" : "drv",
                            lane.intersection ? "/isect" : "", lane.length,
                            lane.speed, idx.size(), truthN, pr.first, lzMin,
                            lzMax, samples[idx.front()].x,
                            samples[idx.front()].y, samples[idx.front()].laneZ,
                            samples[idx.back()].x, samples[idx.back()].y,
                            samples[idx.back()].laneZ);
                if (dzN)
                    std::printf(" noTruthDz mean=%.2f [%.2f..%.2f]",
                                dzSum / static_cast<double>(dzN), dzMin, dzMax);
                std::printf(" succ:");
                for (int su : lane.successors) std::printf(" %d", su);
                std::printf(" ctrlZ:");
                for (const auto& c : lane.control)
                    std::printf(" %.2f", c.z);
                std::printf("\n");
            }
            // Successor start-z vs lane end-z for west lanes.
            std::set<int> westLanes;
            for (std::size_t i : west) westLanes.insert(samples[i].lane);
            for (int li : westLanes) {
                const road::Lane& lane = net.lanes[static_cast<std::size_t>(li)];
                road::Vec3f endPos; float hd = 0;
                road::sampleLane(net, li, lane.length, endPos, hd);
                road::Vec3f startPos;
                road::sampleLane(net, li, 0.0f, startPos, hd);
                std::printf("[westlane %d] start(%.1f,%.1f,%.3f) "
                            "end(%.1f,%.1f,%.3f) len=%.1f\n", li,
                            startPos.x, startPos.y, startPos.z, endPos.x,
                            endPos.y, endPos.z, lane.length);
                for (int su : lane.successors) {
                    road::Vec3f sp;
                    if (road::sampleLane(net, su, 0.0f, sp, hd))
                        std::printf("    succ %d start(%.1f,%.1f,%.3f) "
                                    "dzVsEnd=%.3f ped=%d\n", su, sp.x, sp.y,
                                    sp.z, sp.z - endPos.z,
                                    net.lanes[static_cast<std::size_t>(su)]
                                        .pedestrian ? 1 : 0);
                }
                // Predecessors.
                for (int pi = 0; pi < static_cast<int>(net.lanes.size());
                     ++pi) {
                    const road::Lane& pl = net.lanes[static_cast<std::size_t>(pi)];
                    if (std::find(pl.successors.begin(), pl.successors.end(),
                                  li) == pl.successors.end())
                        continue;
                    road::Vec3f ep;
                    if (road::sampleLane(net, pi, pl.length, ep, hd))
                        std::printf("    pred %d end(%.1f,%.1f,%.3f) "
                                    "dzVsStart=%.3f ped=%d\n", pi, ep.x, ep.y,
                                    ep.z, startPos.z - ep.z,
                                    pl.pedestrian ? 1 : 0);
                }
            }
        }
        // Nearest drivable sample to each west sample (same street?).
        {
            double distSum = 0, dzLaneSum = 0;
            float distMax = 0;
            long drvTruth = 0;
            for (std::size_t i : west) {
                float best = 1e18f; std::size_t bestJ = 0;
                for (std::size_t j = 0; j < samples.size(); ++j) {
                    if (samples[j].pedestrian) continue;
                    const float ddx = samples[j].x - samples[i].x;
                    const float ddy = samples[j].y - samples[i].y;
                    const float dd = ddx * ddx + ddy * ddy;
                    if (dd < best) { best = dd; bestJ = j; }
                }
                distSum += std::sqrt(best);
                distMax = std::max(distMax, std::sqrt(best));
                dzLaneSum += samples[bestJ].laneZ - samples[i].laneZ;
                drvTruth += samples[bestJ].truth;
            }
            const double n = static_cast<double>(west.size());
            std::printf("[west] nearest drivable sample: dist mean=%.2f "
                        "max=%.2f laneZdiff mean=%.3f drivableHasTruth=%ld\n",
                        distSum / n, distMax, dzLaneSum / n, drvTruth);
        }
        // RD_NP_NIGHTMARKET_01 instances: transform sanity + role.
        {
            long inst = 0, truthProv = 0;
            for (const Sample& s : samples)
                if (s.truth && s.truthPlaced >= 0 &&
                    placed[static_cast<std::size_t>(s.truthPlaced)].name
                            .find("RD_NP_NIGHTMARKET_01") != std::string::npos)
                    ++truthProv;
            for (std::size_t i = 0; i < placed.size(); ++i) {
                const Placed& p = placed[i];
                if (p.name.find("RD_NP_NIGHTMARKET_01") == std::string::npos)
                    continue;
                ++inst;
                const auto& m = p.matrix;
                auto colNorm = [&](int c) {
                    return std::sqrt(m[c] * m[c] + m[c + 4] * m[c + 4] +
                                     m[c + 8] * m[c + 8]);
                };
                const float det =
                    m[0] * (m[5] * m[10] - m[6] * m[9]) -
                    m[1] * (m[4] * m[10] - m[6] * m[8]) +
                    m[2] * (m[4] * m[9] - m[5] * m[8]);
                std::printf("[RD inst] scene=%s model=%u w2=%u tris=%zu "
                            "aabb[%.1f %.1f %.2f]..[%.1f %.1f %.2f] "
                            "colNorms=%.3f/%.3f/%.3f det=%.3f "
                            "trans=(%.2f,%.2f,%.2f)\n",
                            p.scene.c_str(), p.modelId, p.w2,
                            triCountByPlaced[i], p.lo[0], p.lo[1], p.lo[2],
                            p.hi[0], p.hi[1], p.hi[2], colNorm(0), colNorm(1),
                            colNorm(2), det, m[12], m[13], m[14]);
            }
            std::printf("[RD] instances=%ld truthProviderSamples=%ld\n",
                        inst, truthProv);
            // All placed matrices: orthonormality stats.
            long nonOrtho = 0;
            for (const Placed& p : placed) {
                const auto& m = p.matrix;
                for (int c = 0; c < 3; ++c) {
                    const float nrm = std::sqrt(m[c] * m[c] +
                        m[c + 4] * m[c + 4] + m[c + 8] * m[c + 8]);
                    if (std::fabs(nrm - 1.0f) > 0.01f) { ++nonOrtho; break; }
                }
            }
            std::printf("[transform] placed with non-unit column norm: "
                        "%ld/%zu\n", nonOrtho, placed.size());
        }
        // Collision proxies + no-mesh instances containing no-truth pts.
        {
            long proxies = 0;
            std::map<std::string, long> proxyNames, noMeshNames, w2hist;
            for (const Placed& p : placed) proxies += p.collisionProxy;
            for (std::size_t i = 0; i < samples.size(); ++i) {
                if (samples[i].truth) continue;
                for (std::size_t j = 0; j < placed.size(); ++j) {
                    const Placed& p = placed[j];
                    if (samples[i].x < p.lo[0] || samples[i].x > p.hi[0] ||
                        samples[i].y < p.lo[1] || samples[i].y > p.hi[1])
                        continue;
                    if (p.collisionProxy) proxyNames[p.name]++;
                    if (triCountByPlaced[j] == 0) noMeshNames[p.name]++;
                    w2hist[std::to_string(p.w2)]++;
                }
            }
            std::printf("[proxy] placed collisionProxy=%ld; containing "
                        "no-truth points:\n", proxies);
            for (auto& kv : proxyNames)
                std::printf("    %6ld %s\n", kv.second, kv.first.c_str());
            std::printf("[nomesh] containing no-truth points:\n");
            std::vector<std::pair<long, std::string>> v;
            for (auto& kv : noMeshNames) v.push_back({kv.second, kv.first});
            std::sort(v.rbegin(), v.rend());
            for (std::size_t k = 0; k < std::min<std::size_t>(v.size(), 12); ++k)
                std::printf("    %6ld %s\n", v[k].first, v[k].second.c_str());
            std::printf("[containing w2 hist]");
            for (auto& kv : w2hist)
                std::printf(" %s:%ld", kv.first.c_str(), kv.second);
            std::printf("\n");
        }
        // Stack examples: all flat levels at representative points.
        auto printStack = [&](std::size_t i, const char* label) {
            const Sample& s = samples[i];
            hitsAt(s.x, s.y, hits);
            std::vector<Hit> flat;
            for (const Hit& h : hits) if (isFlat(h)) flat.push_back(h);
            std::sort(flat.begin(), flat.end(),
                      [](const Hit& a, const Hit& b) { return a.z < b.z; });
            std::printf("[stack %s] (%.1f,%.1f) lane=%d laneZ=%.3f "
                        "flatHits=%zu levels:", label, s.x, s.y, s.lane,
                        s.laneZ, flat.size());
            float last = -1e9f;
            for (const Hit& h : flat) {
                if (h.z - last < 0.05f) continue;
                last = h.z;
                std::printf(" %.2f(%s)", h.z - s.laneZ,
                            placed[static_cast<std::size_t>(h.placed)]
                                .name.c_str());
            }
            std::printf("\n");
        };
        if (!west.empty()) {
            printStack(west.front(), "west-first");
            printStack(west[west.size() / 2], "west-mid");
            printStack(west.back(), "west-last");
        }
        for (int c = 2; c < 8; ++c)
            for (std::size_t i = 0; i < samples.size(); ++i)
                if (diag[i].cat == c) {
                    char lbl[32];
                    std::snprintf(lbl, sizeof(lbl), "cat%d-first", c);
                    printStack(i, lbl);
                    break;
                }
        // Variant (__NIGHT/__FESTIVAL) + neighbour-cell hypotheses:
        // load those scenes separately, keep only instances whose
        // AABB contains a no-truth point, query the 871 against
        // that geometry alone.
        {
            std::set<std::string> baseKeys;
            for (const Placed& p : placed) {
                std::string key = std::to_string(p.modelId);
                for (float v : p.matrix)
                    key += "," + std::to_string(
                        static_cast<long long>(std::llround(v * 50.0f)));
                baseKeys.insert(key);
            }
            std::set<std::string> cellIds;
            for (const CatalogScene* s : cells)
                cellIds.insert(s->name + "@" +
                               std::to_string(s->entryIndex));
            std::vector<std::size_t> noTruthIdx;
            for (std::size_t i = 0; i < samples.size(); ++i)
                if (!samples[i].truth) noTruthIdx.push_back(i);
            auto loadExtra = [&](const char* label, auto&& scenePred) {
                std::vector<const CatalogScene*> scenes;
                for (const auto& s : cat.scenes)
                    if (scenePred(s)) scenes.push_back(&s);
                std::vector<Placed> placed2;
                std::set<std::string> seen2;
                std::map<std::string, long> sceneInst, sceneOverlap;
                for (const CatalogScene* s : scenes) {
                    std::vector<std::uint8_t> perm;
                    if (!decodeEntry(s->entryIndex, perm)) continue;
                    for (const SceneData& scene :
                         parseSceneChunks(perm.data(), perm.size())) {
                        if (scene.name != s->name) continue;
                        for (const SceneInstance& inst : scene.instances) {
                            if (inst.refIndex < 0 ||
                                inst.refIndex >=
                                    static_cast<int>(scene.refs.size()))
                                continue;
                            const SceneRef& ref =
                                scene.refs[static_cast<std::size_t>(
                                    inst.refIndex)];
                            std::string key = std::to_string(ref.modelId);
                            for (float v : inst.matrix)
                                key += "," + std::to_string(
                                    static_cast<long long>(
                                        std::llround(v * 50.0f)));
                            if (!seen2.insert(key).second) continue;
                            sceneInst[scene.name]++;
                            if (baseKeys.count(key)) sceneOverlap[scene.name]++;
                            Placed p;
                            p.scene = scene.name;
                            p.name = upper(ref.name);
                            p.modelId = ref.modelId;
                            p.w2 = inst.w2;
                            p.matrix = inst.matrix;
                            p.lo = {1e9f, 1e9f, 1e9f};
                            p.hi = {-1e9f, -1e9f, -1e9f};
                            for (int corner = 0; corner < 8; ++corner) {
                                std::array<float, 3> local{
                                    corner & 1 ? inst.box[3] : inst.box[0],
                                    corner & 2 ? inst.box[4] : inst.box[1],
                                    corner & 4 ? inst.box[5] : inst.box[2]};
                                auto w = xform(local, inst.matrix);
                                for (int k = 0; k < 3; ++k) {
                                    p.lo[static_cast<std::size_t>(k)] =
                                        std::min(p.lo[static_cast<std::size_t>(k)], w[static_cast<std::size_t>(k)]);
                                    p.hi[static_cast<std::size_t>(k)] =
                                        std::max(p.hi[static_cast<std::size_t>(k)], w[static_cast<std::size_t>(k)]);
                                }
                            }
                            p.collisionProxy =
                                hasAny(p.name, {"COLLISION", "BLOCKING"});
                            p.skippedHelper =
                                hasAny(p.name, {"DECAL", "RAINSTOPPER"}) ||
                                p.name.rfind("BLOB", 0) == 0;
                            placed2.push_back(std::move(p));
                        }
                    }
                }
                // Keep instances containing a no-truth point.
                std::vector<Placed> filt;
                for (const Placed& p : placed2) {
                    if (p.hi[0] - p.lo[0] > 1000.0f ||
                        p.hi[1] - p.lo[1] > 1000.0f)
                        continue;
                    for (std::size_t i : noTruthIdx) {
                        if (samples[i].x >= p.lo[0] - 1.0f &&
                            samples[i].x <= p.hi[0] + 1.0f &&
                            samples[i].y >= p.lo[1] - 1.0f &&
                            samples[i].y <= p.hi[1] + 1.0f) {
                            filt.push_back(p);
                            break;
                        }
                    }
                }
                // Local mesh load for filtered models.
                std::set<int> entriesNeeded;
                std::set<std::uint32_t> modelsNeeded;
                for (const Placed& p : filt) {
                    modelsNeeded.insert(p.modelId);
                    auto it = cat.meshEntry.find(p.modelId);
                    if (it != cat.meshEntry.end())
                        entriesNeeded.insert(it->second);
                }
                std::vector<PermTempResult> keep2;
                for (int e : entriesNeeded) {
                    PermTempResult res;
                    if (parseEntryMeshes(e, res))
                        keep2.push_back(std::move(res));
                }
                std::unordered_map<std::uint32_t,
                                   std::vector<const PermMesh*>> mesh2;
                for (const auto& res : keep2)
                    for (const PermMesh& m : res.meshes)
                        if (modelsNeeded.count(m.resourceId))
                            mesh2[m.resourceId].push_back(&m);
                std::vector<Tri> tris2;
                for (std::size_t i = 0; i < filt.size(); ++i) {
                    auto it = mesh2.find(filt[i].modelId);
                    if (it == mesh2.end()) continue;
                    for (const PermMesh* m : it->second)
                        for (std::size_t k = 0; k + 2 < m->indices.size();
                             k += 3) {
                            Tri t;
                            t.placed = static_cast<int>(i);
                            const std::uint32_t idx[3] = {
                                m->indices[k], m->indices[k + 1],
                                m->indices[k + 2]};
                            bool ok = true;
                            std::array<float, 3>* corners[3] = {&t.a, &t.b,
                                                                &t.c};
                            for (int c = 0; c < 3; ++c) {
                                if (idx[c] >= m->vertices.size()) {
                                    ok = false; break;
                                }
                                *corners[c] = xform(
                                    m->vertices[idx[c]].position,
                                    filt[i].matrix);
                            }
                            if (!ok) continue;
                            const float ux = t.b[0] - t.a[0],
                                        uy = t.b[1] - t.a[1],
                                        uz = t.b[2] - t.a[2];
                            const float vx = t.c[0] - t.a[0],
                                        vy = t.c[1] - t.a[1],
                                        vz = t.c[2] - t.a[2];
                            const float nx = uy * vz - uz * vy,
                                        ny = uz * vx - ux * vz,
                                        nz = ux * vy - uy * vx;
                            const float len = std::sqrt(nx * nx + ny * ny +
                                                        nz * nz);
                            t.nz = len > 1e-9f ? nz / len : 0.0f;
                            tris2.push_back(t);
                        }
                }
                std::unordered_map<long long, std::vector<int>> grid2;
                for (int i = 0; i < static_cast<int>(tris2.size()); ++i) {
                    const Tri& t = tris2[static_cast<std::size_t>(i)];
                    const float mnx = std::min({t.a[0], t.b[0], t.c[0]});
                    const float mxx = std::max({t.a[0], t.b[0], t.c[0]});
                    const float mny = std::min({t.a[1], t.b[1], t.c[1]});
                    const float mxy = std::max({t.a[1], t.b[1], t.c[1]});
                    for (int cx = static_cast<int>(std::floor(mnx / 4));
                         cx <= static_cast<int>(std::floor(mxx / 4)); ++cx)
                        for (int cy = static_cast<int>(std::floor(mny / 4));
                             cy <= static_cast<int>(std::floor(mxy / 4));
                             ++cy)
                            grid2[cellKey(cx, cy)].push_back(i);
                }
                long anyTri = 0, flatWindow = 0, cat2Window = 0, cat2Any = 0;
                std::map<std::string, long> fillNames;
                for (std::size_t i : noTruthIdx) {
                    const Sample& s = samples[i];
                    auto git = grid2.find(cellKey(
                        static_cast<int>(std::floor(s.x / 4)),
                        static_cast<int>(std::floor(s.y / 4))));
                    bool any = false, fill = false;
                    int fillPlaced = -1;
                    if (git != grid2.end())
                        for (int ti : git->second) {
                            const Tri& t = tris2[static_cast<std::size_t>(ti)];
                            float z = 0;
                            if (!pointInTri2D(s.x, s.y, t, z)) continue;
                            any = true;
                            if (std::fabs(t.nz) >= cosSlope &&
                                !filt[static_cast<std::size_t>(t.placed)]
                                     .skippedHelper &&
                                z >= s.laneZ - 6.0f &&
                                z <= s.laneZ + 1.2f) {
                                fill = true; fillPlaced = t.placed;
                            }
                        }
                    anyTri += any; flatWindow += fill;
                    if (diag[i].cat == 2) {
                        cat2Any += any; cat2Window += fill;
                    }
                    if (fill && fillPlaced >= 0)
                        fillNames[filt[static_cast<std::size_t>(fillPlaced)]
                                      .name]++;
                }
                std::printf("[extra %s] scenes=%zu placedDedup=%zu "
                            "filtered=%zu tris=%zu query871: anyTri=%ld "
                            "flatInWindow=%ld (cat2 any=%ld window=%ld)\n",
                            label, scenes.size(), placed2.size(), filt.size(),
                            tris2.size(), anyTri, flatWindow, cat2Any,
                            cat2Window);
                for (auto& kv : sceneInst)
                    if (kv.first.find("NIGHTMARKET") != std::string::npos)
                        std::printf("    scene %s instances=%ld "
                                    "keyOverlapBase=%ld\n", kv.first.c_str(),
                                    kv.second, sceneOverlap[kv.first]);
                std::vector<std::pair<long, std::string>> v;
                for (auto& kv : fillNames) v.push_back({kv.second, kv.first});
                std::sort(v.rbegin(), v.rend());
                for (std::size_t k = 0;
                     k < std::min<std::size_t>(v.size(), 8); ++k)
                    std::printf("    fill %6ld %s\n", v[k].first,
                                v[k].second.c_str());
            };
            loadExtra("variants __NIGHT/__FESTIVAL area+30",
                      [&](const CatalogScene& s) {
                          return s.name.find("__") != std::string::npos &&
                                 !(s.worldBBox[3] < area[0] - 30 ||
                                   s.worldBBox[0] > area[2] + 30 ||
                                   s.worldBBox[4] < area[1] - 30 ||
                                   s.worldBBox[1] > area[3] + 30);
                      });
            loadExtra("neighbour base cells area+120 not in +30 set",
                      [&](const CatalogScene& s) {
                          return s.name.find("__") == std::string::npos &&
                                 !cellIds.count(s.name + "@" +
                                                std::to_string(s.entryIndex)) &&
                                 !(s.worldBBox[3] < area[0] - 120 ||
                                   s.worldBBox[0] > area[2] + 120 ||
                                   s.worldBBox[4] < area[1] - 120 ||
                                   s.worldBBox[1] > area[3] + 120);
                      });
        }
        // Step deltas between consecutive truth samples (window
        // justification from data, not guessed thresholds).
        {
            std::vector<float> dTruth, dLane;
            for (std::size_t i = 1; i < samples.size(); ++i) {
                const Sample& a = samples[i - 1];
                const Sample& b = samples[i];
                if (a.lane != b.lane || !a.pedestrian) continue;
                if (std::fabs(b.dist - a.dist - 0.5f) > 0.01f) continue;
                dLane.push_back(b.laneZ - a.laneZ);
                if (a.truth && b.truth)
                    dTruth.push_back(b.truthZ - a.truthZ);
            }
            auto pct = [&](std::vector<float> v, const char* label) {
                std::sort(v.begin(), v.end());
                if (v.empty()) return;
                auto at = [&](double q) {
                    return v[static_cast<std::size_t>(
                        q * static_cast<double>(v.size() - 1))];
                };
                long up45 = 0, down100 = 0;
                for (float x : v) {
                    up45 += x > 0.45f;
                    down100 += x < -1.0f;
                }
                std::printf("[step %s] n=%zu min=%.3f p1=%.3f p50=%.3f "
                            "p99=%.3f max=%.3f >+0.45:%ld <-1.0:%ld\n",
                            label, v.size(), v.front(), at(0.01), at(0.5),
                            at(0.99), v.back(), up45, down100);
            };
            pct(dTruth, "truthZ delta per 0.5m ped");
            pct(dLane, "laneZ delta per 0.5m ped");
        }
        // Walk simulation v2: feet-relative variants.
        {
            struct WPoint {
                float x, y, laneZ, dist;
                int lane;
                int sampleIdx = -1;
                std::vector<float> levels; // flat non-helper z, sorted
            };
            struct WRun {
                int lane;
                std::vector<WPoint> pts;
            };
            std::map<std::pair<int, long long>, int> sampleByLaneDist;
            long pedSamples = 0;
            for (std::size_t i = 0; i < samples.size(); ++i)
                if (samples[i].pedestrian) {
                    ++pedSamples;
                    sampleByLaneDist[{samples[i].lane,
                                      std::llround(samples[i].dist * 2)}] =
                        static_cast<int>(i);
                }
            auto buildRuns = [&](float step) {
                std::vector<WRun> runs;
                for (int li = 0; li < static_cast<int>(net.lanes.size());
                     ++li) {
                    const road::Lane& lane = net.lanes[static_cast<std::size_t>(li)];
                    if (!lane.pedestrian) continue;
                    if (lane.bbox[2] < area[0] - 10 ||
                        lane.bbox[0] > area[2] + 10 ||
                        lane.bbox[3] < area[1] - 10 ||
                        lane.bbox[1] > area[3] + 10)
                        continue;
                    WRun cur; cur.lane = li;
                    float lastD = -1e9f;
                    const int steps = static_cast<int>(lane.length / step);
                    for (int k = 0; k <= steps; ++k) {
                        const float d = static_cast<float>(k) * step;
                        road::Vec3f pos; float hd = 0;
                        if (!road::sampleLane(net, li, d, pos, hd)) continue;
                        if (pos.x < area[0] - 10 || pos.x > area[2] + 10 ||
                            pos.y < area[1] - 10 || pos.y > area[3] + 10)
                            continue;
                        if (!cur.pts.empty() && d - lastD > step * 1.5f) {
                            runs.push_back(std::move(cur));
                            cur = WRun{}; cur.lane = li;
                        }
                        lastD = d;
                        WPoint wp;
                        wp.x = pos.x; wp.y = pos.y; wp.laneZ = pos.z;
                        wp.dist = d; wp.lane = li;
                        auto it = sampleByLaneDist.find(
                            {li, std::llround(d * 2)});
                        if (it != sampleByLaneDist.end() &&
                            std::fabs(samples[static_cast<std::size_t>(
                                              it->second)].dist - d) < 0.01f)
                            wp.sampleIdx = it->second;
                        hitsAt(wp.x, wp.y, hits);
                        for (const Hit& h : hits)
                            if (isFlat(h)) wp.levels.push_back(h.z);
                        std::sort(wp.levels.begin(), wp.levels.end());
                        cur.pts.push_back(std::move(wp));
                    }
                    if (!cur.pts.empty()) runs.push_back(std::move(cur));
                }
                return runs;
            };
            struct WalkCfg {
                const char* label;
                float step;
                bool highest;   // false = nearest to ref (Phase 2)
                float up, down; // feet window
                bool seedWide;  // seed [laneZ-6, laneZ+1.2] highest
                bool reacquire; // counted separately, not continuous
                bool graphCarry;
                float seedHi = 1.2f; // wide-seed top vs laneZ
                bool graphFallback = false; // drop poisoned carry
                int seedMode = 0; // 0 highest, 1 nearest laneZ, 2 lowest
            };
            auto runWalk = [&](const std::vector<WRun>& runs,
                               const WalkCfg& cfg) {
                std::vector<char> covered(samples.size(), 0);
                long lost = 0, unseeded = 0, reacq = 0;
                // Graph carry: end feet per lane from previous pass.
                std::map<int, float> endFeet;
                std::map<int, std::pair<float, float>> endPos;
                const int passes = cfg.graphCarry ? 6 : 1;
                for (int pass = 0; pass < passes; ++pass) {
                    std::fill(covered.begin(), covered.end(), 0);
                    lost = 0; unseeded = 0; reacq = 0;
                    std::map<int, float> newEndFeet;
                    std::map<int, std::pair<float, float>> newEndPos;
                    // Predecessor map lane -> preds.
                    for (const WRun& run : runs) {
                        float feet = 0;
                        bool have = false;
                        if (cfg.graphCarry && pass > 0) {
                            // Seed from any predecessor end near start.
                            for (int pi = 0;
                                 pi < static_cast<int>(net.lanes.size());
                                 ++pi) {
                                const road::Lane& pl =
                                    net.lanes[static_cast<std::size_t>(pi)];
                                if (std::find(pl.successors.begin(),
                                              pl.successors.end(),
                                              run.lane) ==
                                    pl.successors.end())
                                    continue;
                                auto it = endFeet.find(pi);
                                if (it == endFeet.end()) continue;
                                const auto& ep = endPos[pi];
                                const float ddx = ep.first - run.pts.front().x;
                                const float ddy = ep.second - run.pts.front().y;
                                if (ddx * ddx + ddy * ddy < 4.0f) {
                                    feet = it->second; have = true; break;
                                }
                            }
                        }
                        if (have && cfg.graphFallback) {
                            bool anyIn = false;
                            for (float z : run.pts.front().levels)
                                if (z >= feet - cfg.down &&
                                    z <= feet + cfg.up)
                                    anyIn = true;
                            if (!anyIn) have = false;
                        }
                        for (const WPoint& wp : run.pts) {
                            float best = -1e9f;
                            if (!have) {
                                const float lo = cfg.seedWide
                                    ? wp.laneZ - 6.0f : wp.laneZ - cfg.down;
                                const float hi = cfg.seedWide
                                    ? wp.laneZ + cfg.seedHi : wp.laneZ + cfg.up;
                                for (float z : wp.levels) {
                                    if (z < lo || z > hi) continue;
                                    if (cfg.seedMode == 1) {
                                        if (best < -1e8f ||
                                            std::fabs(z - wp.laneZ) <
                                                std::fabs(best - wp.laneZ))
                                            best = z;
                                    } else if (cfg.seedMode == 2) {
                                        if (best < -1e8f || z < best)
                                            best = z;
                                    } else {
                                        best = std::max(best, z);
                                    }
                                }
                                if (!cfg.seedWide && !cfg.highest) {
                                    best = -1e9f;
                                    for (float z : wp.levels)
                                        if (z >= lo && z <= hi &&
                                            (best < -1e8f ||
                                             std::fabs(z - wp.laneZ) <
                                                 std::fabs(best - wp.laneZ)))
                                            best = z;
                                }
                            } else {
                                for (float z : wp.levels) {
                                    if (z < feet - cfg.down ||
                                        z > feet + cfg.up)
                                        continue;
                                    if (cfg.highest)
                                        best = std::max(best, z);
                                    else if (best < -1e8f ||
                                             std::fabs(z - feet) <
                                                 std::fabs(best - feet))
                                        best = z;
                                }
                                if (best < -1e8f && cfg.reacquire) {
                                    for (float z : wp.levels)
                                        if (z >= feet - 6.0f &&
                                            z <= feet + 3.5f &&
                                            (best < -1e8f ||
                                             std::fabs(z - feet) <
                                                 std::fabs(best - feet)))
                                            best = z;
                                    if (best > -1e8f) ++reacq;
                                }
                            }
                            if (best > -1e8f) {
                                feet = best; have = true;
                                if (wp.sampleIdx >= 0)
                                    covered[static_cast<std::size_t>(
                                        wp.sampleIdx)] = 1;
                            } else if (have) {
                                if (wp.sampleIdx >= 0) ++lost;
                            } else if (wp.sampleIdx >= 0) {
                                ++unseeded;
                            }
                        }
                        if (have) {
                            newEndFeet[run.lane] = feet;
                            newEndPos[run.lane] = {run.pts.back().x,
                                                   run.pts.back().y};
                        }
                    }
                    endFeet = newEndFeet;
                    endPos = newEndPos;
                }
                long cov = 0;
                for (std::size_t i = 0; i < samples.size(); ++i)
                    cov += covered[i] && samples[i].pedestrian;
                std::printf("[walk %s] covered=%ld/%ld lostAfterStart=%ld "
                            "unseeded=%ld reacquires=%ld\n", cfg.label, cov,
                            pedSamples, lost, unseeded, reacq);
                return covered;
            };
            const std::vector<WRun> runs05 = buildRuns(0.5f);
            const std::vector<WRun> runs01 = buildRuns(0.1f);
            std::printf("[walk] runs05=%zu runs01=%zu\n", runs05.size(),
                        runs01.size());
            runWalk(runs05, {"W0 phase2 nearest [feet-1,feet+0.55] 0.5m",
                             0.5f, false, 0.55f, 1.0f, false, false, false});
            runWalk(runs05, {"W1 runtime highest [feet-4.5,feet+0.45] 0.5m",
                             0.5f, true, 0.45f, 4.5f, false, false, false});
            runWalk(runs05, {"W2 highest [feet-1,feet+0.55] 0.5m",
                             0.5f, true, 0.55f, 1.0f, false, false, false});
            runWalk(runs05, {"W3 W2 + wide seed 0.5m",
                             0.5f, true, 0.55f, 1.0f, true, false, false});
            std::vector<char> best = runWalk(
                runs01, {"W4 W3 + 0.1m substeps", 0.1f, true, 0.55f, 1.0f,
                         true, false, false});
            runWalk(runs01, {"W5 W4 + graph carry across successors",
                             0.1f, true, 0.55f, 1.0f, true, false, true});
            runWalk(runs01, {"W6 W4 + reacquire (not continuous)",
                             0.1f, true, 0.55f, 1.0f, true, true, false});
            runWalk(runs01, {"W7 highest [feet-0.55,feet+0.55] wide seed 0.1m",
                             0.1f, true, 0.55f, 0.55f, true, false, false});
            runWalk(runs01, {"W8 runtime [feet-4.5,feet+0.45] wide seed 0.1m",
                             0.1f, true, 0.45f, 4.5f, true, false, false});
            runWalk(runs01, {"W9 highest [feet-4.5,feet+0.55] wide seed 0.1m",
                             0.1f, true, 0.55f, 4.5f, true, false, false});
            runWalk(runs05, {"W10 W3 + geo seed hi=+3.5 0.5m",
                             0.5f, true, 0.55f, 1.0f, true, false, false,
                             3.5f});
            std::vector<char> bestGeo = runWalk(
                runs01, {"W11 W10 + 0.1m substeps", 0.1f, true, 0.55f,
                         1.0f, true, false, false, 3.5f});
            runWalk(runs01, {"W12 runtime window + geo seed 0.1m",
                             0.1f, true, 0.45f, 4.5f, true, false, false,
                             3.5f});
            runWalk(runs05, {"W13 nearest [feet-1,feet+0.55] geo seed 0.5m",
                             0.5f, false, 0.55f, 1.0f, true, false, false,
                             3.5f});
            runWalk(runs01, {"W14 W11 + graph carry w/ fallback",
                             0.1f, true, 0.55f, 1.0f, true, false, true,
                             3.5f, true});
            runWalk(runs01, {"W15 runtime window, geo seed NEAREST hi=+3.5 0.1m",
                             0.1f, true, 0.45f, 4.5f, true, false, false,
                             3.5f, false, 1});
            std::vector<char> bestCrowd = runWalk(
                runs01, {"W16 crowd snap nearest-to-feet [feet-4.5,feet+3.5] geo seed nearest 0.1m",
                             0.1f, false, 3.5f, 4.5f, true, false, false,
                             3.5f, false, 1});
            {
                std::map<int, long> unc;
                for (std::size_t i = 0; i < samples.size(); ++i)
                    if (samples[i].pedestrian && !bestCrowd[i])
                        unc[diag[i].cat]++;
                std::printf("[walk W16 uncovered by cat]");
                for (auto& kv : unc)
                    std::printf(" cat%d=%ld", kv.first, kv.second);
                std::printf("\n");
            }
            runWalk(runs01, {"W17 nearest-to-feet [feet-1,feet+3.5] geo seed nearest 0.1m",
                             0.1f, false, 3.5f, 1.0f, true, false, false,
                             3.5f, false, 1});
            runWalk(runs05, {"W18 crowd snap W16 at 0.5m",
                             0.5f, false, 3.5f, 4.5f, true, false, false,
                             3.5f, false, 1});
            // Feet trace W16 (crowd snap) on transition lanes.
            for (int tl : {985, 989, 990}) {
                for (const WRun& run : runs01) {
                    if (run.lane != tl) continue;
                    float feet = 0; bool have = false;
                    std::printf("[trace W16 lane %d]", tl);
                    for (std::size_t k = 0; k < run.pts.size(); ++k) {
                        const WPoint& wp = run.pts[k];
                        float bestLvl = -1e9f;
                        const float ref = have ? feet : wp.laneZ;
                        const float lo = have ? feet - 4.5f : wp.laneZ - 6.0f;
                        const float hi = have ? feet + 3.5f : wp.laneZ + 3.5f;
                        for (float z : wp.levels)
                            if (z >= lo && z <= hi &&
                                (bestLvl < -1e8f ||
                                 std::fabs(z - ref) <
                                     std::fabs(bestLvl - ref)))
                                bestLvl = z;
                        if (bestLvl > -1e8f) {
                            feet = bestLvl; have = true;
                        }
                        if (k % 40 == 0)
                            std::printf(" d=%.0f:%s%.2f", wp.dist,
                                        bestLvl > -1e8f ? "" : "LOST@",
                                        have ? feet : wp.laneZ);
                    }
                    std::printf("\n");
                }
            }
            {
                std::map<int, long> unc, uncLane;
                for (std::size_t i = 0; i < samples.size(); ++i)
                    if (samples[i].pedestrian && !bestGeo[i]) {
                        unc[diag[i].cat]++;
                        uncLane[samples[i].lane]++;
                    }
                std::printf("[walk W11 uncovered by cat]");
                for (auto& kv : unc)
                    std::printf(" cat%d=%ld", kv.first, kv.second);
                std::printf(" by lane>=4:");
                for (auto& kv : uncLane)
                    if (kv.second >= 4)
                        std::printf(" %d:%ld", kv.first, kv.second);
                std::printf("\n");
            }
            // Uncovered in W4 by category.
            {
                std::map<int, long> unc;
                for (std::size_t i = 0; i < samples.size(); ++i)
                    if (samples[i].pedestrian && !best[i])
                        unc[diag[i].cat]++;
                std::printf("[walk W4 uncovered by cat]");
                for (auto& kv : unc)
                    std::printf(" cat%d(%s)=%ld", kv.first,
                                catNames[kv.first], kv.second);
                std::printf("\n");
            }
        }
        // Profiles + transitions along key lanes (ramp evidence).
        {
            auto levelsAt = [&](float x, float y, float laneZ) {
                hitsAt(x, y, hits);
                std::vector<float> lv;
                for (const Hit& h : hits)
                    if (isFlat(h) && h.z >= laneZ - 6.0f &&
                        h.z <= laneZ + 8.0f)
                        lv.push_back(h.z);
                std::sort(lv.begin(), lv.end());
                std::vector<float> cl;
                for (float v : lv)
                    if (cl.empty() || v - cl.back() >= 0.05f) cl.push_back(v);
                return cl;
            };
            const int profLanes[] = {989, 990, 985, 986, 977, 981, 983,
                                     1696, 1704};
            for (int li : profLanes) {
                const road::Lane& lane = net.lanes[static_cast<std::size_t>(li)];
                std::printf("[profile lane %d] len=%.1f laneZ0=%.2f\n", li,
                            lane.length, lane.control.front().z);
                for (float d = 0; d <= lane.length; d += 4.0f) {
                    road::Vec3f pos; float hd = 0;
                    if (!road::sampleLane(net, li, d, pos, hd)) continue;
                    std::printf("  d=%6.1f (%.1f,%.1f) levels:", d, pos.x,
                                pos.y);
                    for (float v : levelsAt(pos.x, pos.y, pos.z))
                        std::printf(" %.2f", v);
                    std::printf("\n");
                }
            }
            const int transLanes[] = {989, 990, 985, 986};
            for (int li : transLanes) {
                const road::Lane& lane = net.lanes[static_cast<std::size_t>(li)];
                float prevLow = -1e9f, prevD = 0;
                std::printf("[transition lane %d] lowest-flat changes:\n",
                            li);
                for (float d = 0; d <= lane.length; d += 0.25f) {
                    road::Vec3f pos; float hd = 0;
                    if (!road::sampleLane(net, li, d, pos, hd)) continue;
                    const auto lv = levelsAt(pos.x, pos.y, pos.z);
                    const float low = lv.empty() ? -1e9f : lv.front();
                    if (prevLow > -1e8f && low > -1e8f &&
                        std::fabs(low - prevLow) > 0.2f)
                        std::printf("  d=%.2f..%.2f (%.1f,%.1f) low %.2f -> "
                                    "%.2f (step %.2f over 0.25m)\n",
                                    prevD, d, pos.x, pos.y, prevLow, low,
                                    low - prevLow);
                    if (low > -1e8f) { prevLow = low; prevD = d; }
                }
            }
            // Geo-seed rule validation on all pedestrian samples:
            // highest flat in [laneZ-6, laneZ+seedHi].
            for (float seedHi : {1.2f, 3.5f}) {
                long exists = 0, propPick = 0, truthAgree = 0;
                std::map<int, long> byCat;
                for (std::size_t i = 0; i < samples.size(); ++i) {
                    if (!samples[i].pedestrian) continue;
                    hitsAt(samples[i].x, samples[i].y, hits);
                    float best = -1e9f;
                    for (const Hit& h : hits)
                        if (isFlat(h) && h.z >= samples[i].laneZ - 6.0f &&
                            h.z <= samples[i].laneZ + seedHi)
                            best = std::max(best, h.z);
                    if (best < -1e8f) continue;
                    ++exists;
                    byCat[diag[i].cat]++;
                    if (samples[i].truth) {
                        if (best > samples[i].truthZ + 0.55f) ++propPick;
                        else ++truthAgree;
                    }
                }
                std::printf("[geo-seed hi=+%.1f] ped exists=%ld/3147 "
                            "truthAgree=%ld propPickAboveTruth=%ld byCat:",
                            seedHi, exists, truthAgree, propPick);
                for (auto& kv : byCat)
                    std::printf(" cat%d=%ld", kv.first, kv.second);
                std::printf("\n");
            }
            // Category detail by lane (cat2 north loop, cat5, east cat4).
            for (int c : {2, 5}) {
                std::map<int, long> byLane;
                std::map<int, long> dzBucket;
                for (std::size_t i = 0; i < samples.size(); ++i)
                    if (diag[i].cat == c) {
                        byLane[samples[i].lane]++;
                        if (diag[i].nearestFlatPlaced >= 0)
                            dzBucket[static_cast<int>(std::floor(
                                diag[i].nearestFlatDz))]++;
                    }
                std::printf("[cat%d by lane]", c);
                for (auto& kv : byLane)
                    std::printf(" %d:%ld", kv.first, kv.second);
                std::printf(" dzBuckets:");
                for (auto& kv : dzBucket)
                    std::printf(" [%d]=%ld", kv.first, kv.second);
                std::printf("\n");
            }
            std::printf("[cat4 east x>1100]");
            for (std::size_t i = 0; i < samples.size(); ++i)
                if (diag[i].cat == 4 && samples[i].x > 1100.0f)
                    std::printf(" lane%d(%.1f,%.1f,dz=%.2f,%s)",
                                samples[i].lane, samples[i].x, samples[i].y,
                                diag[i].nearestFlatDz,
                                diag[i].nearestFlatPlaced >= 0
                                    ? placed[static_cast<std::size_t>(
                                          diag[i].nearestFlatPlaced)]
                                          .name.c_str()
                                    : "-");
            std::printf("\n");
            // RD triangle height histogram + staircase proxy at west.
            {
                std::map<int, long> zhist;
                long rdTris = 0;
                for (const Tri& t : tris) {
                    if (placed[static_cast<std::size_t>(t.placed)].name.find(
                            "RD_NP_NIGHTMARKET_01") == std::string::npos)
                        continue;
                    ++rdTris;
                    const float cz = (t.a[2] + t.b[2] + t.c[2]) / 3.0f;
                    zhist[static_cast<int>(std::floor(cz))]++;
                }
                std::printf("[RD tris] n=%ld centroidZ buckets:", rdTris);
                for (auto& kv : zhist)
                    std::printf(" [%d]=%ld", kv.first, kv.second);
                std::printf("\n");
                long stair = 0;
                std::map<std::string, long> stairNames;
                for (std::size_t i : west)
                    for (const Placed& p : placed) {
                        if (!p.collisionProxy ||
                            p.name.find("STAIRCASE") == std::string::npos)
                            continue;
                        if (samples[i].x >= p.lo[0] &&
                            samples[i].x <= p.hi[0] &&
                            samples[i].y >= p.lo[1] &&
                            samples[i].y <= p.hi[1]) {
                            ++stair;
                            stairNames[p.name]++;
                            break;
                        }
                    }
                std::printf("[west] in staircase-proxy AABB: %ld/%zu",
                            stair, west.size());
                for (auto& kv : stairNames)
                    std::printf(" %s=%ld", kv.first.c_str(), kv.second);
                std::printf("\n");
            }
        }
        // Nearest-level seed validation (crowd snap rule candidate).
        {
            for (int mode = 1; mode <= 2; ++mode) {
                long exists = 0, propPick = 0, agree = 0;
                double diffSum = 0;
                std::map<int, long> byCat;
                for (std::size_t i = 0; i < samples.size(); ++i) {
                    if (!samples[i].pedestrian) continue;
                    hitsAt(samples[i].x, samples[i].y, hits);
                    float best = -1e9f;
                    for (const Hit& h : hits) {
                        if (!isFlat(h) ||
                            h.z < samples[i].laneZ - 6.0f ||
                            h.z > samples[i].laneZ + 3.5f)
                            continue;
                        if (mode == 1) {
                            if (best < -1e8f ||
                                std::fabs(h.z - samples[i].laneZ) <
                                    std::fabs(best - samples[i].laneZ))
                                best = h.z;
                        } else if (best < -1e8f || h.z < best) {
                            best = h.z;
                        }
                    }
                    if (best < -1e8f) continue;
                    ++exists;
                    byCat[diag[i].cat]++;
                    if (samples[i].truth) {
                        diffSum += std::fabs(best - samples[i].truthZ);
                        if (best > samples[i].truthZ + 0.55f) ++propPick;
                        else ++agree;
                    }
                }
                std::printf("[seed %s hi=+3.5] ped exists=%ld/3147 "
                            "truthAgree=%ld propPick=%ld mean|diff|=%.3f "
                            "byCat:", mode == 1 ? "NEAREST-laneZ" : "LOWEST",
                            exists, agree, propPick,
                            agree + propPick > 0
                                ? diffSum / static_cast<double>(agree + propPick)
                                : 0.0);
                for (auto& kv : byCat)
                    std::printf(" cat%d=%ld", kv.first, kv.second);
                std::printf("\n");
            }
            // Stateless crowd snap: nearest level to laneZ per sample
            // is exactly the NEAREST seed existence above (2920);
            // uncovered = cat2 + cat5 (no level in band).
        }
        // Images: category map, longitudinal + cross sections.
        {
            const int W = 1100, H = 1100;
            const float pad = 15.0f;
            const float minx = area[0] - pad, maxx = area[2] + pad;
            const float miny = area[1] - pad, maxy = area[3] + pad;
            auto toPx = [&](float x, float y, int& px, int& py) {
                px = static_cast<int>((x - minx) / (maxx - minx) *
                                      static_cast<float>(W - 1));
                py = H - 1 - static_cast<int>((y - miny) / (maxy - miny) *
                                              static_cast<float>(H - 1));
            };
            std::vector<std::array<std::uint8_t, 3>> img(
                static_cast<std::size_t>(W * H), {18, 18, 22});
            auto dot = [&](float x, float y,
                           std::array<std::uint8_t, 3> col, int r) {
                int px, py;
                toPx(x, y, px, py);
                for (int dy = -r; dy <= r; ++dy)
                    for (int dx = -r; dx <= r; ++dx) {
                        const int xx = px + dx, yy = py + dy;
                        if (xx >= 0 && xx < W && yy >= 0 && yy < H)
                            img[static_cast<std::size_t>(yy * W + xx)] = col;
                    }
            };
            // Area boundary rectangle.
            for (float t = 0; t <= 1.0f; t += 0.001f) {
                dot(area[0] + t * (area[2] - area[0]), area[1],
                    {90, 90, 90}, 0);
                dot(area[0] + t * (area[2] - area[0]), area[3],
                    {90, 90, 90}, 0);
                dot(area[0], area[1] + t * (area[3] - area[1]),
                    {90, 90, 90}, 0);
                dot(area[2], area[1] + t * (area[3] - area[1]),
                    {90, 90, 90}, 0);
            }
            const std::array<std::array<std::uint8_t, 3>, 8> catCol = {{
                {40, 90, 50},    // truth dark green
                {0, 220, 220},   // helper cyan
                {255, 255, 255}, // no tri white
                {255, 0, 255},   // steep magenta
                {255, 60, 40},   // above <=3.5 red (west)
                {255, 150, 0},   // above >3.5 orange
                {70, 120, 255},  // below blue
                {255, 230, 0},   // both yellow
            }};
            for (std::size_t i = 0; i < samples.size(); ++i)
                if (samples[i].truth)
                    dot(samples[i].x, samples[i].y, catCol[0], 1);
            for (std::size_t i = 0; i < samples.size(); ++i)
                if (!samples[i].truth)
                    dot(samples[i].x, samples[i].y,
                        catCol[static_cast<std::size_t>(diag[i].cat)], 2);
            dot(spawnX, spawnY, {255, 255, 0}, 4);
            writePpm(outDir + "/west-categories.ppm", W, H, img);
        }
        // Longitudinal section along the lane with most west samples.
        {
            std::map<int, long> byLane;
            for (std::size_t i : west) byLane[samples[i].lane]++;
            int bestLane = -1; long bestN = 0;
            for (auto& kv : byLane)
                if (kv.second > bestN) { bestN = kv.second; bestLane = kv.first; }
            if (bestLane >= 0) {
                const road::Lane& lane =
                    net.lanes[static_cast<std::size_t>(bestLane)];
                const int W = 1500, H = 700;
                std::vector<std::array<std::uint8_t, 3>> img(
                    static_cast<std::size_t>(W * H), {16, 16, 20});
                // z range from lane + levels.
                float zMin = 1e9f, zMax = -1e9f;
                struct Col { float d, laneZ; std::vector<Hit> hits; };
                std::vector<Col> cols;
                for (float d = 0; d <= lane.length; d += 0.25f) {
                    road::Vec3f pos; float hd = 0;
                    if (!road::sampleLane(net, bestLane, d, pos, hd))
                        continue;
                    Col c; c.d = d; c.laneZ = pos.z;
                    hitsAt(pos.x, pos.y, c.hits);
                    zMin = std::min(zMin, pos.z);
                    zMax = std::max(zMax, pos.z);
                    for (const Hit& h : c.hits)
                        if (h.z > pos.z - 8.0f && h.z < pos.z + 8.0f) {
                            zMin = std::min(zMin, h.z);
                            zMax = std::max(zMax, h.z);
                        }
                    cols.push_back(std::move(c));
                }
                zMin -= 1.0f; zMax += 1.0f;
                auto plot = [&](float d, float z,
                                std::array<std::uint8_t, 3> col, int r) {
                    const int px = static_cast<int>(
                        d / lane.length * static_cast<float>(W - 1));
                    const int py = H - 1 - static_cast<int>(
                        (z - zMin) / (zMax - zMin) *
                        static_cast<float>(H - 1));
                    for (int dy = -r; dy <= r; ++dy)
                        for (int dx = -r; dx <= r; ++dx) {
                            const int xx = px + dx, yy = py + dy;
                            if (xx >= 0 && xx < W && yy >= 0 && yy < H)
                                img[static_cast<std::size_t>(yy * W + xx)] =
                                    col;
                        }
                };
                for (const Col& c : cols) {
                    for (const Hit& h : c.hits) {
                        if (h.z < zMin || h.z > zMax) continue;
                        if (isFlat(h))
                            plot(c.d, h.z, {70, 140, 255}, 1);
                        else if (std::fabs(h.nz) < cosSlope)
                            plot(c.d, h.z, {120, 80, 40}, 0);
                    }
                    plot(c.d, c.laneZ, {255, 230, 0}, 1);
                }
                writePpm(outDir + "/west-longitudinal.ppm", W, H, img);
                std::printf("[longitudinal] lane=%d len=%.1f z[%.2f..%.2f] "
                            "yellow=laneZ blue=flat geo brown=steep\n",
                            bestLane, lane.length, zMin, zMax);
            }
        }
        // Cross section at the west sample nearest the west centroid.
        if (!west.empty()) {
            double cx = 0, cy = 0;
            for (std::size_t i : west) { cx += samples[i].x; cy += samples[i].y; }
            cx /= static_cast<double>(west.size());
            cy /= static_cast<double>(west.size());
            std::size_t mid = west.front();
            double bestD = 1e18;
            for (std::size_t i : west) {
                const double ddx = samples[i].x - cx, ddy = samples[i].y - cy;
                if (ddx * ddx + ddy * ddy < bestD) {
                    bestD = ddx * ddx + ddy * ddy; mid = i;
                }
            }
            const Sample& s = samples[mid];
            const float dx = std::sin(s.heading), dy = std::cos(s.heading);
            const int W = 1500, H = 700;
            std::vector<std::array<std::uint8_t, 3>> img(
                static_cast<std::size_t>(W * H), {16, 16, 20});
            struct Col { float off; std::vector<Hit> hits; };
            std::vector<Col> cols;
            float zMin = s.laneZ - 4.0f, zMax = s.laneZ + 6.0f;
            for (float off = -25.0f; off <= 25.0f; off += 0.25f) {
                Col c; c.off = off;
                hitsAt(s.x + dy * off, s.y - dx * off, c.hits);
                cols.push_back(std::move(c));
            }
            auto plot = [&](float off, float z,
                            std::array<std::uint8_t, 3> col, int r) {
                const int px = static_cast<int>((off + 25.0f) / 50.0f *
                                                static_cast<float>(W - 1));
                const int py = H - 1 - static_cast<int>(
                    (z - zMin) / (zMax - zMin) * static_cast<float>(H - 1));
                for (int ddy = -r; ddy <= r; ++ddy)
                    for (int ddx = -r; ddx <= r; ++ddx) {
                        const int xx = px + ddx, yy = py + ddy;
                        if (xx >= 0 && xx < W && yy >= 0 && yy < H)
                            img[static_cast<std::size_t>(yy * W + xx)] = col;
                    }
            };
            for (const Col& c : cols)
                for (const Hit& h : c.hits) {
                    if (h.z < zMin || h.z > zMax) continue;
                    if (isFlat(h)) plot(c.off, h.z, {70, 140, 255}, 1);
                    else if (std::fabs(h.nz) < cosSlope)
                        plot(c.off, h.z, {200, 120, 40}, 0);
                }
            plot(0.0f, s.laneZ, {255, 230, 0}, 4);
            writePpm(outDir + "/west-cross.ppm", W, H, img);
            std::printf("[cross] at (%.1f,%.1f) lane=%d laneZ=%.3f "
                        "heading=%.2f z[%.2f..%.2f] yellow=lane point "
                        "blue=flat orange=steep, x=perp offset -25..25m\n",
                        s.x, s.y, s.lane, s.laneZ, s.heading, zMin, zMax);
            // Numeric cross profile every 2 m: flat levels near laneZ.
            for (float off = -20.0f; off <= 20.0f; off += 2.0f) {
                hitsAt(s.x + dy * off, s.y - dx * off, hits);
                std::vector<float> lv;
                for (const Hit& h : hits)
                    if (isFlat(h) && h.z > s.laneZ - 6.0f &&
                        h.z < s.laneZ + 8.0f)
                        lv.push_back(h.z - s.laneZ);
                std::sort(lv.begin(), lv.end());
                std::printf("  cross off=%+.0f flatDz:", off);
                float last = -1e9f;
                for (float v : lv) {
                    if (v - last < 0.05f) continue;
                    last = v;
                    std::printf(" %+.2f", v);
                }
                std::printf("\n");
            }
        }
    }

    // ---- Images -----------------------------------------------------
    const int W = 1100, H = 1100;
    const float pad = 15.0f;
    const float minx = area[0] - pad, maxx = area[2] + pad;
    const float miny = area[1] - pad, maxy = area[3] + pad;
    auto toPx = [&](float x, float y, int& px, int& py) {
        px = static_cast<int>((x - minx) / (maxx - minx) * (W - 1));
        py = H - 1 - static_cast<int>((y - miny) / (maxy - miny) * (H - 1));
    };
    // 1) Classification top-down: instance AABBs by old class.
    {
        std::vector<std::array<std::uint8_t, 3>> img(
            W * H, {24, 24, 28});
        auto rect = [&](const Placed& p,
                        std::array<std::uint8_t, 3> col) {
            int x0, y0, x1, y1;
            toPx(p.lo[0], p.hi[1], x0, y0);
            toPx(p.hi[0], p.lo[1], x1, y1);
            x0 = std::max(0, std::min(x0, W - 1));
            x1 = std::max(0, std::min(x1, W - 1));
            y0 = std::max(0, std::min(y0, H - 1));
            y1 = std::max(0, std::min(y1, H - 1));
            for (int y = y0; y <= y1; ++y)
                for (int x = x0; x <= x1; ++x) img[y * W + x] = col;
        };
        // paint order: other, proxy, geo-not-ground, old ground
        for (const Placed& p : placed)
            if (!p.oldGround && !p.collisionProxy && p.w2 != 15)
                rect(p, {70, 70, 78});
        for (const Placed& p : placed)
            if (p.collisionProxy) rect(p, {60, 90, 200});
        for (const Placed& p : placed)
            if (!p.oldGround && p.w2 == 15) rect(p, {200, 60, 60});
        for (const Placed& p : placed)
            if (p.oldGround && p.oldBoxKept) rect(p, {50, 170, 80});
        for (const Placed& p : placed)
            if (p.oldGround && !p.oldBoxKept) rect(p, {240, 200, 40});
        // lanes + gaps on top
        for (const Sample& s : samples) {
            int px, py;
            toPx(s.x, s.y, px, py);
            if (px < 0 || px >= W || py < 0 || py >= H) continue;
            std::array<std::uint8_t, 3> col = {235, 235, 235};
            if (s.truth && !s.oldBox && !s.oldTri) col = {255, 0, 255};
            else if (!s.truth) col = {255, 120, 0};
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx) {
                    const int x = px + dx, y = py + dy;
                    if (x >= 0 && x < W && y >= 0 && y < H)
                        img[y * W + x] = col;
                }
        }
        writePpm(outDir + "/classification.ppm", W, H, img);
    }
    // 2) Height truth along lanes: truth z (blue..red), gaps magenta.
    {
        std::vector<std::array<std::uint8_t, 3>> img(W * H, {16, 16, 20});
        for (const Sample& s : samples) {
            int px, py;
            toPx(s.x, s.y, px, py);
            if (px < 0 || px >= W || py < 0 || py >= H) continue;
            std::array<std::uint8_t, 3> col;
            if (!s.truth) col = {255, 0, 255};
            else {
                const float t = std::max(0.0f, std::min(1.0f,
                    (s.truthZ - 10.0f) / 14.0f));
                col = {static_cast<std::uint8_t>(40 + 215 * t),
                       static_cast<std::uint8_t>(80 + 120 * (1 - t)),
                       static_cast<std::uint8_t>(220 - 180 * t)};
            }
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx) {
                    const int x = px + dx, y = py + dy;
                    if (x >= 0 && x < W && y >= 0 && y < H)
                        img[y * W + x] = col;
                }
        }
        writePpm(outDir + "/lane-height-truth.ppm", W, H, img);
    }
    std::printf("done\n");
    return 0;
}
