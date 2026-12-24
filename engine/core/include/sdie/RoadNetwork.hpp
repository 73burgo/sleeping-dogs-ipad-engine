#pragma once

// RoadNetwork: original traffic/pedestrian lanes from Game.big
// entry 569, chunk 0x94132761 "RoadNetwork" (format verified
// offline on the user's files 24.12.2026: 841 segments, 563
// intersections, 4,893 lanes, each a cubic Bezier chain; direction
// = control-point order, left-hand traffic).
//
// FINAL RESET (Worker C): routing uses the original directed
// topology, not geometry guessing. Each lane's sec0 record w16
// points at the successor start-point record (sec2 of the next
// object); that record's w7.. list the sec0 records of every lane
// starting there (1-4 successors: straight/turn choices at
// junctions). Verified on the real chunk: 4,893/4,893 lanes
// resolve, successor start coincides with lane end (max gap
// 0.07 m). The previous nearest-start geometry successor lost
// every turn choice and could route traffic onto pedestrian
// intersection lanes (242 such topology edges exist).
//
// Pedestrian lanes are original data too: 70 segments carry
// speed 0 (140 lanes, 8.1 km, e.g. the Night Market loop) and
// the intersection lanes connecting them. Ambient pedestrians
// may only walk those lanes; everywhere else there is no
// original pedestrian network in this chunk and the crowd stays
// inert instead of inventing sidewalk lines (see
// docs/FINAL-RESET-WORLD.md).
//
// All pointers in the chunk are signed i32 relative to the
// pointer field itself. Coordinates are game space (x/y ground,
// z up).

#include <cstddef>
#include <cstdint>
#include <vector>

namespace sdie::road {

struct Vec3f {
    float x = 0, y = 0, z = 0;
};

struct Lane {
    std::vector<Vec3f> control; // 3X-2 points, X knots
    float length = 0;
    // Segment speed limit m/s from the chunk (0 = pedestrian
    // segment). Intersection lanes carry no speed field; theirs
    // is derived from the first drivable successor segment
    // (0 for pedestrian intersection lanes), never a constant.
    float speed = 0;
    // Original directed successors (sec0 w16 -> sec2 w7..).
    // Empty when the topology does not resolve: the caller must
    // despawn/stop, not invent a route.
    std::vector<int> successors;
    // First successor, kept for existing callers; -1 if none.
    int successor = -1;
    int objectIndex = -1;
    bool intersection = false;
    // Speed-0 segment lane, or intersection lane connecting
    // pedestrian segments. Traffic must never enter these;
    // pedestrians may only walk these.
    bool pedestrian = false;
    // Segment fields +60/+64 (density candidates, semantics not
    // yet proven; -1 on intersection lanes). Exposed for audit,
    // not used to invent spawn counts.
    int densityA = -1;
    int densityB = -1;
    // Ground-plane bbox of the control polygon (query prefilter).
    float bbox[4] = {0, 0, 0, 0}; // min x, min y, max x, max y
};

struct Network {
    std::vector<Lane> lanes;
    int segments = 0;
    int intersections = 0;
    int pedestrianLanes = 0;
    int topologyResolved = 0; // lanes with >= 1 successor
};

bool parseRoadNetwork(const std::uint8_t* data, std::size_t size,
                      Network& out);

// Position + heading (radians, atan2(dx, dy) in game space) at arc
// distance along the lane. Returns false for bad lane id.
bool sampleLane(const Network& net, int laneId, float distance,
                Vec3f& pos, float& heading);

struct LanePick {
    int lane = -1;
    float distanceAlong = 0;   // arc distance of closest point
    float lateralDistance = 0; // ground distance to the spline
};

// Nearest lane of the requested class to (x, y), measured to the
// actual spline (the old midpoint test missed long lanes passing
// beside the player and picked lanes 2-3x farther at Central /
// Victoria Park). pedestrianOnly=false selects drivable segment
// lanes (speed > 0, never pedestrian/intersection lanes);
// true selects original pedestrian lanes (incl. their connecting
// intersection lanes). `seed` deterministically spreads the pick
// among the nearest few candidates so a fleet does not stack on
// one lane; seed 0 is the true nearest.
LanePick nearestLaneAt(const Network& net, float x, float y,
                       float maxDist, int seed, bool pedestrianOnly);

// Nearest drivable lane to (x, y) within maxDist; -1 when none.
int nearestLane(const Network& net, float x, float y, float maxDist,
                int seed);

// Lane ids of the requested class whose spline comes within
// `radius` of (x, y), nearest first, at most maxOut.
std::vector<int> lanesNear(const Network& net, float x, float y,
                           float radius, bool pedestrianOnly,
                           std::size_t maxOut);

// Closest point on one lane's spline to (x, y): lateral
// distance and arc distance along the lane. False for bad id.
bool laneClosest(const Network& net, int laneId, float x, float y,
                 float& lateralDistance, float& distanceAlong);

// Network loaded through the C bridge (nullptr when the
// RoadNetwork chunk was not extracted: traffic stays inert).
const Network* loadedNetwork();

// Deterministic successor choice among the original topology
// edges of the requested class (traffic: non-pedestrian;
// pedestrian: pedestrian only). -1 when the lane has no such
// successor (route ends; despawn instead of inventing one).
int pickSuccessor(const Network& net, int laneId, int seed,
                  bool pedestrianOnly);

} // namespace sdie::road

extern "C" {
// Stateful bridge for Swift: load once, then sample per frame.
// Returns lane count or -1.
int sdie_road_load(const std::uint8_t* chunk, std::size_t size);
// out: [x, y, z, heading, length, speed, successor]
int sdie_road_sample(int laneId, float distance, float* out);
int sdie_road_nearest(float x, float y, float maxDist, int seed);
// out: [lane, distanceAlong, lateralDistance]; returns lane or -1.
int sdie_road_nearest_ex(float x, float y, float maxDist, int seed,
                         int pedestrianOnly, float* out);
// Original-topology successor of the requested class, or -1.
int sdie_road_pick_successor(int laneId, int seed, int pedestrianOnly);
// Writes up to maxOut lane ids (nearest first), returns count.
int sdie_road_lanes_near(float x, float y, float radius,
                         int pedestrianOnly, int* out, int maxOut);
// out: [speed, length, pedestrian, successorCount, densityA,
//       densityB, intersection]; returns 1 or 0.
int sdie_road_lane_info(int laneId, float* out);
}
