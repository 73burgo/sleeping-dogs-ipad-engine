// Ground classification tests (Phase A ground-truth).
//
// Fixture values are measured from Burhan's real Game.big at the
// Night Market spawn (1039,-240,16.1), offline 24.12.2026 --
// instance names/extents/heights only, no proprietary assets.
// They pin the exact failure that made Wei fall through the
// market street: merged geo cells carrying the ground were
// render-culled near the player and their ground triangles were
// dropped with them, while the road geo ground box was excluded
// by the extent<90 m footprint cap (old rule: 0/354 original
// pedestrian-lane samples within 70 m had any ground; corrected
// rule: 354/354, triangle-only 264/354 = the full truth set).
//
// Optional real-fixture gate: set SDIE_GAME_DIR to a local folder
// with Burhan's Game.bix/Game.big (never in the repo) and the
// test additionally verifies the archive shape + RoadNetwork
// chunk the ground-truth measurement relied on. Without the env
// var it prints SKIP and the measured-value tests still run.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

#include "sdie/GroundClassify.hpp"
#include "sdie/Qcmp.hpp"
#include "sdie/RoadNetwork.hpp"

namespace {
int failures = 0;
void check(bool ok, const char* name) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", name);
    if (!ok) ++failures;
}
using namespace sdie::ground;

Input inst(const char* name, std::uint32_t w2, float ex, float ey,
           float ez, float loZ, float hiZ, float reach, float dist) {
    Input in;
    in.name = name;
    in.w2 = w2;
    in.extentX = ex;
    in.extentY = ey;
    in.extentZ = ez;
    in.loZ = loZ;
    in.hiZ = hiZ;
    in.groundZ = 16.0F; // histogram street level at NM spawn
    in.reach = reach;
    in.distance = dist;
    in.diag = std::sqrt(ex * ex + ey * ey + ez * ez);
    return in;
}

std::uint32_t rd32(const std::uint8_t* p) {
    return p[0] | (p[1] << 8) | (p[2] << 16) |
           (static_cast<std::uint32_t>(p[3]) << 24);
}

void realFixtureGate() {
    const char* dir = std::getenv("SDIE_GAME_DIR");
    if (dir == nullptr || dir[0] == '\0') {
        std::printf("SKIP real fixture (SDIE_GAME_DIR unset)\n");
        return;
    }
    const std::string base = std::string(dir) + "/";
    std::ifstream bix(base + "Game.bix", std::ios::binary);
    std::vector<std::uint8_t> all((std::istreambuf_iterator<char>(bix)),
                                  std::istreambuf_iterator<char>());
    check(all.size() >= 144 && rd32(&all[88]) == 5299,
          "real fixture: Game.bix has 5299 entries");
    if (all.size() < 144 + 570 * 24) return;
    // Entry 569 carries the RoadNetwork chunk (ground-truth lanes).
    const std::uint8_t* e = &all[144 + 569 * 24];
    const std::uint32_t offWords = rd32(e + 4);
    const std::uint32_t comp = rd32(e + 12);
    const std::uint32_t extra = rd32(e + 16);
    const std::uint32_t decomp = rd32(e + 20);
    std::ifstream big(base + "Game.big", std::ios::binary);
    big.seekg(0, std::ios::end);
    const std::uint64_t bigSize = static_cast<std::uint64_t>(big.tellg());
    check(bigSize == 1738502144ULL, "real fixture: Game.big size");
    const std::uint64_t off = static_cast<std::uint64_t>(offWords) * 4;
    std::vector<std::uint8_t> perm;
    if (comp == 0) {
        perm.resize(decomp);
        big.seekg(static_cast<std::streamoff>(off));
        big.read(reinterpret_cast<char*>(perm.data()), decomp);
    } else {
        const std::uint64_t qlen =
            static_cast<std::uint64_t>(comp) + extra;
        std::vector<std::uint8_t> region(
            static_cast<std::size_t>(std::min<std::uint64_t>(
                qlen + 65536, bigSize - off)));
        big.seekg(static_cast<std::streamoff>(off));
        big.read(reinterpret_cast<char*>(region.data()),
                 static_cast<std::streamsize>(region.size()));
        for (std::size_t i = 0; i + 4 <= region.size() && perm.empty();
             ++i) {
            if (std::memcmp(&region[i], "QCMP", 4) != 0 &&
                std::memcmp(&region[i], "PMCQ", 4) != 0) {
                continue;
            }
            auto r = sdie::decompressQcmp(
                region.data() + i,
                static_cast<std::size_t>(std::min<std::uint64_t>(
                    qlen, region.size() - i)));
            if (r.success && r.data.size() == decomp) perm = r.data;
        }
    }
    check(perm.size() == decomp, "real fixture: entry 569 decodes");
    bool roadOk = false;
    std::size_t at = 0;
    while (at + 80 <= perm.size()) {
        const std::uint32_t size1 = rd32(&perm[at + 4]);
        const std::size_t total = 16 + static_cast<std::size_t>(size1);
        if (size1 <= 64 || at + total > perm.size()) break;
        const std::uint32_t fourth = rd32(&perm[at + 12]);
        std::size_t rb = at + 16;
        if (fourth > 0 && fourth + 64 <= size1) rb += fourth;
        if (rb + 64 <= at + total) {
            std::string nm(
                reinterpret_cast<const char*>(&perm[rb + 28]), 36);
            nm = nm.c_str();
            if (nm == "RoadNetwork") {
                sdie::road::Network net;
                roadOk = sdie::road::parseRoadNetwork(&perm[at], total,
                                                      net) &&
                         net.lanes.size() == 4893 &&
                         net.segments == 841;
            }
        }
        at += total;
    }
    check(roadOk, "real fixture: RoadNetwork 4893 lanes / 841 segments");
}
} // namespace

int main() {
    // NP_NIGHTMARKET_04: tall merged geo shell whose triangles
    // carry the market street (truth provider for 122/354 lane
    // samples). Render-culled near Wei, ground must survive;
    // no ground box (AABB top is a 147 m roof).
    {
        const auto f = classify(inst("NP_NightMarket_04", 15, 105, 214,
                                     137.1F, 10.1F, 147.3F, -91, 28));
        check(f & FlagGroundSurface, "NM04 geo is ground surface");
        check(f & FlagMergedRenderCull, "NM04 render-culled near Wei");
        check(f & FlagGroundTriangles,
              "NM04 ground triangles survive render cull");
        check(!(f & FlagGroundBox), "NM04 tall shell gets no ground box");
    }
    // NP_NIGHTMARKET_02: same, truth provider for 142/354.
    {
        const auto f = classify(inst("NP_NightMarket_02", 15, 96, 63,
                                     155.3F, 7.8F, 163.1F, -10, 47));
        check((f & FlagGroundTriangles) && (f & FlagMergedRenderCull) &&
                  !(f & FlagGroundBox),
              "NM02 ground triangles survive, no roof box");
    }
    // ROAD01_NP_NIGHTMARKET_GEO (CELL_276): the flat road geo,
    // 201x204 m, top z=16.3. Old extent<90 cap excluded its
    // ground box; corrected rule keeps box + triangles. Its box
    // is the fallback covering lane samples with no triangle
    // (measured height deviation vs lane z: mean/max 0.264 m).
    {
        const auto f = classify(inst(
            "road01_NP_NightMarket_Geo_Cell_276_c", 15, 201, 204, 0.6F,
            15.6F, 16.3F, -112, 31));
        check(f & FlagGroundSurface, "road geo is ground surface");
        check(f & FlagGroundBox,
              "road geo ground box despite 201m footprint");
        check(f & FlagGroundTriangles, "road geo ground triangles");
        check(f & FlagMergedRenderCull, "road geo render-culled");
    }
    // kLocationNightmarketFoundation01: flat foundation plate.
    {
        const auto f = classify(inst(
            "kLocationNightmarketFoundation01_NP_", 15, 29, 101, 0.1F,
            16.0F, 16.1F, 39, 92));
        check((f & FlagGroundBox) && (f & FlagGroundTriangles),
              "foundation plate box+triangles");
    }
    // Foliage / signs / water never become ground.
    {
        const auto tree = classify(
            inst("FOL_TREE_01", 0, 4, 4, 6, 16.0F, 22.0F, 10, 12));
        check((tree & FlagFoliage) && !(tree & FlagGroundSurface) &&
                  !(tree & FlagGroundTriangles) &&
                  !(tree & FlagGroundBox),
              "foliage never ground");
        const auto sign = classify(
            inst("SGN_SIGN_01", 0, 3, 0.2F, 2, 18.0F, 20.0F, 5, 6));
        check((sign & FlagNonSolid) && !(sign & FlagGroundSurface),
              "sign never ground");
        const auto water = classify(inst("SRF_WATER_01", 15, 50, 50,
                                         0.1F, 12.0F, 12.1F, 0, 20));
        check(!(water & FlagGroundSurface), "water never ground");
    }
    // Original BLOCKING proxy: solid, ground only for stairs.
    {
        const auto block = classify(inst(
            "NPBLOCKING_BLDFOOTPRINTCOMBINED_5000", 15, 190, 193, 8.2F,
            10.0F, 18.2F, -60, 40));
        check((block & FlagCollisionProxy) &&
                  !(block & FlagGroundSurface),
              "blocking footprint is not ground");
        const auto stair = classify(inst("BLOCKING_STAIRCASE_01", 0, 2,
                                         6, 3, 16.0F, 19.0F, 5, 8));
        check((stair & FlagGroundSurface) &&
                  (stair & FlagGroundTriangles),
              "stair proxy carries ground triangles");
    }
    // Reach gates: far ground does not enter the collision set.
    {
        const auto far = classify(inst("ROAD_FAR", 15, 201, 204, 0.6F,
                                       15.6F, 16.3F, 200, 260));
        check(!(far & FlagGroundTriangles) && !(far & FlagGroundBox),
              "far road geo excluded by reach");
    }
    // C bridge agrees with the C++ rule (Swift uses the bridge).
    {
        const auto viaBridge = sdie_ground_classify(
            "NP_NightMarket_04", 15, 105, 214, 137.1F, 10.1F, 147.3F,
            16.0F, -91, 28, 260.0F);
        check(viaBridge & FlagGroundTriangles,
              "C bridge: NM04 ground triangles");
    }
    // Lane-to-geo level pick (Phase 3 Teil A, measured levels
    // from the original Night Market lanes): lane z is exactly
    // 16.00 across the market; east geo ground is 16.11/16.23,
    // the raised west deck is 18.10/18.21, stall props sit at
    // ~19.3-21.7, awnings/roofs at laneZ+4.62 and above. The
    // nearest level in [ref-6, ref+3.5] is the ground plane;
    // the highest level in that window is a prop at 128/2325
    // truth samples (nearest: 2/2325, docs/GROUND-TRUTH.md).
    {
        float out = -1.0F;
        const float west[] = {18.10F, 18.21F, 21.37F};
        check(pickGroundLevel(west, 3, 16.0F, kLaneLevelDown,
                              kLaneLevelUp, out) &&
                  std::fabs(out - 18.10F) < 0.001F,
              "west deck: nearest level to lane z is the deck");
        const float east[] = {16.11F, 16.23F, 19.30F, 20.88F};
        check(pickGroundLevel(east, 4, 16.0F, kLaneLevelDown,
                              kLaneLevelUp, out) &&
                  std::fabs(out - 16.11F) < 0.001F,
              "east market: nearest level is geo ground, not prop");
        // Crowd snap while walking: reference = previous feet.
        check(pickGroundLevel(west, 3, 16.23F, 4.5F, kLaneLevelUp,
                              out) &&
                  std::fabs(out - 18.10F) < 0.001F,
              "crowd snap climbs the west deck edge");
        // Measured transition levels at the deck edge (lane 989
        // d=64-68): intermediate tread 16.45, then east ground.
        const float edge[] = {16.22F, 16.45F};
        check(pickGroundLevel(edge, 2, 18.12F, 4.5F, kLaneLevelUp,
                              out) &&
                  std::fabs(out - 16.45F) < 0.001F,
              "crowd snap drops back via transition tread");
        // North loop: only awning/roof levels above the band --
        // no level qualifies, no invented floor.
        const float roofOnly[] = {20.82F, 22.02F, 54.10F};
        check(!pickGroundLevel(roofOnly, 3, 14.10F, kLaneLevelDown,
                               kLaneLevelUp, out),
              "roof-only levels above band: no ground invented");
        check(!pickGroundLevel(nullptr, 0, 16.0F, kLaneLevelDown,
                               kLaneLevelUp, out),
              "no levels: no ground");
        const float withNan[] = {std::nanf(""), 18.10F};
        check(pickGroundLevel(withNan, 2, 16.0F, kLaneLevelDown,
                              kLaneLevelUp, out) &&
                  std::fabs(out - 18.10F) < 0.001F,
              "NaN level ignored");
        check(sdie_ground_pick_level(west, 3, 16.0F, kLaneLevelDown,
                                     kLaneLevelUp, &out) == 1 &&
                  std::fabs(out - 18.10F) < 0.001F,
              "C bridge: west deck level pick");
    }
    realFixtureGate();
    std::printf("%s (%d failures)\n",
                failures == 0 ? "ALL OK" : "FAILED", failures);
    return failures == 0 ? 0 : 1;
}
