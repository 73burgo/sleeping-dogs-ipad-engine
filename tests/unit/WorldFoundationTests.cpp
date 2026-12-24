// FINAL RESET Worker C: world/streaming/collision/NPC/traffic
// foundation. RoadNetwork topology + pedestrian-lane class,
// directed crowd segments, spawn-clearance geometry helpers.
// Synthetic networks only; real-chunk counts are verified
// offline against the user's files (docs/FINAL-RESET-WORLD.md),
// never from committed assets.
#include <cmath>
#include <cstdio>
#include <vector>

#include "sdie/Collision.hpp"
#include "sdie/Crowd.hpp"
#include "sdie/RoadNetwork.hpp"
#include "sdie/WorldStreaming.hpp"

namespace {
int failures = 0;
void check(bool ok, const char* name) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", name);
    if (!ok) ++failures;
}
bool near(float a, float b, float eps = 0.01F) {
    return std::fabs(a - b) <= eps;
}

sdie::road::Lane straightLane(float x0, float y0, float x1, float y1,
                              float speed, bool pedestrian,
                              bool intersection) {
    sdie::road::Lane lane;
    lane.control = {{x0, y0, 0}, {x0 + (x1 - x0) / 3, y0 + (y1 - y0) / 3, 0},
                    {x0 + 2 * (x1 - x0) / 3, y0 + 2 * (y1 - y0) / 3, 0},
                    {x1, y1, 0}};
    lane.length = std::hypot(x1 - x0, y1 - y0);
    lane.speed = speed;
    lane.pedestrian = pedestrian;
    lane.intersection = intersection;
    lane.bbox[0] = std::min(x0, x1);
    lane.bbox[1] = std::min(y0, y1);
    lane.bbox[2] = std::max(x0, x1);
    lane.bbox[3] = std::max(y0, y1);
    return lane;
}
} // namespace

int main() {
    using namespace sdie;
    // --- RoadNetwork queries on a synthetic network. ---
    road::Network net;
    // 0: long drivable lane passing beside origin (midpoint far).
    net.lanes.push_back(straightLane(-500, 10, 500, 10, 13.89F, false, false));
    // 1: short drivable lane, midpoint near origin but spline 30 m away.
    net.lanes.push_back(straightLane(-5, 30, 5, 30, 8.33F, false, false));
    // 2: pedestrian lane through origin.
    net.lanes.push_back(straightLane(-50, 0, 50, 0, 0.0F, true, false));
    // 3: pedestrian intersection lane continuing lane 2.
    net.lanes.push_back(straightLane(50, 0, 70, 0, 0.0F, true, true));
    // 4: drivable intersection lane continuing lane 0.
    net.lanes.push_back(straightLane(500, 10, 520, 10, 13.89F, false, true));
    net.lanes[0].successors = {4, 3}; // incl. a pedestrian edge
    net.lanes[2].successors = {3};

    const auto pick = road::nearestLaneAt(net, 0, 0, 100, 0, false);
    check(pick.lane == 0, "nearest drivable uses spline distance, not midpoint");
    check(near(pick.lateralDistance, 10.0F, 0.5F),
          "nearest lateral distance is to the spline");
    check(near(pick.distanceAlong, 500.0F, 5.0F),
          "spawn distance along lane is the closest point, not lane start");
    const auto pedPick = road::nearestLaneAt(net, 0, 0, 100, 0, true);
    check(pedPick.lane == 2, "pedestrian pick only returns pedestrian lanes");
    check(road::nearestLaneAt(net, 0, 0, 5, 0, false).lane == -1,
          "no drivable lane inside radius -> -1 (inert, no invention)");
    check(road::pickSuccessor(net, 0, 1, false) == 4,
          "traffic successor never enters a pedestrian lane");
    check(road::pickSuccessor(net, 0, 1, true) == 3,
          "pedestrian successor only follows pedestrian edges");
    check(road::pickSuccessor(net, 1, 1, false) == -1,
          "unresolved topology ends the route instead of guessing");
    const auto nearPed = road::lanesNear(net, 0, 0, 60, true, 8);
    check(nearPed.size() == 2 && nearPed[0] == 2,
          "lanesNear pedestrian class, nearest first");
    check(road::nearestLane(net, 0, 0, 100, 0) == 0,
          "legacy nearestLane wrapper keeps drivable semantics");

    // --- Crowd directed segments: original lane direction only. ---
    {
        crowd::Config config;
        config.maxPeds = 16;
        config.minSpawnDistance = 4.0F;
        config.densityPer100m = 30.0F;
        crowd::Crowd crowd(config);
        crowd::Segment seg;
        seg.a = {-40, 0};
        seg.b = {40, 0};
        seg.z = 3.0F;
        seg.width = 1.2F;
        seg.kind = crowd::SegmentKind::Market;
        seg.directed = true;
        check(crowd.addSegment(seg) == 0, "directed segment accepted");
        bool allForward = true;
        bool anyActive = false;
        for (int frame = 0; frame < 600; ++frame) {
            crowd.step(1.0F / 30.0F, {0, 0}, 3.0F, {0, 0}, nullptr, 0);
            for (const auto& ped : crowd.peds()) {
                if (!ped.active) continue;
                anyActive = true;
                if (ped.state == crowd::PedState::Walk &&
                    ped.direction != 1) {
                    allForward = false;
                }
            }
        }
        check(anyActive, "directed crowd spawns on the lane");
        check(allForward, "directed crowd never walks the lane backwards");
    }
    {
        // No segments at all -> inert, zero peds (no invented NPCs).
        crowd::Crowd crowd;
        const auto stats = crowd.step(0.1F, {0, 0}, 0, {0, 0}, nullptr, 0);
        check(stats.active == 0 && stats.target == 0,
              "crowd without original segments stays inert");
    }

    // --- Streaming planner: cell under player always activates. ---
    {
        std::vector<SceneCell> cells(2);
        cells[0].bbox[0] = -10; cells[0].bbox[1] = -10;
        cells[0].bbox[3] = 10;  cells[0].bbox[4] = 10;
        cells[0].instanceCount = 999999; // over budget alone
        cells[1].bbox[0] = 100; cells[1].bbox[1] = 100;
        cells[1].bbox[3] = 120; cells[1].bbox[4] = 120;
        cells[1].instanceCount = 10;
        const auto plan = planSceneStreaming(cells, {false, false}, 0, 0);
        check(plan.entries[0].lod == LevelOfDetail::Near,
              "scene containing the player activates over instance budget");
    }

    // --- Collision ground: highest walkable surface, slope gate. ---
    {
        using namespace collision;
        const std::vector<Aabb> boxes = {
            {{-5, 0, -5}, {5, 0.2F, 5}},   // street slab top 0.2
            {{-5, 0, -5}, {5, 3.0F, 5}},   // roof top 3.0
        };
        float height = -1;
        Vec3 normal{};
        const bool found = groundHeightAt(0, 0, 0.1F, 0.45F, 4.5F,
                                          boxes, {}, Params{},
                                          height, normal);
        check(found && near(height, 0.2F),
              "ground height picks street, not roof above step-up");
    }

    std::printf(failures == 0 ? "ALL PASS\n" : "%d FAILURES\n", failures);
    return failures == 0 ? 0 : 1;
}
