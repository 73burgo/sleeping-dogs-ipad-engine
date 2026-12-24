#pragma once

// RoadNetwork 2.1.0: original traffic lanes from Game.big entry 569,
// chunk 0x94132761 "RoadNetwork" (format verified offline on the
// user's files: 841 segments, 563 intersections, 4,893 lanes, each a
// cubic Bezier chain; direction = control-point order, left-hand
// traffic; topology via sec0 lane records w13/w16).
// All pointers in the chunk are signed i32 relative to the pointer
// field itself. Coordinates are game space (x/y ground, z up).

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
    float speed = 0;            // m/s segment speed (0 = pedestrian)
    int successor = -1;         // next lane id or -1
    int objectIndex = -1;
    bool intersection = false;
};

struct Network {
    std::vector<Lane> lanes;
    int segments = 0;
    int intersections = 0;
};

bool parseRoadNetwork(const std::uint8_t* data, std::size_t size,
                      Network& out);

// Position + heading (radians, atan2(dx, dy) in game space) at arc
// distance along the lane. Returns false for bad lane id.
bool sampleLane(const Network& net, int laneId, float distance,
                Vec3f& pos, float& heading);

// Nearest drivable lane (speed > 0) start/midpoint to (x, y) within
// maxDist; -1 when none. `seed` varies the pick among near lanes.
int nearestLane(const Network& net, float x, float y, float maxDist,
                int seed);

} // namespace sdie::road

extern "C" {
// Stateful bridge for Swift: load once, then sample per frame.
// Returns lane count or -1.
int sdie_road_load(const std::uint8_t* chunk, std::size_t size);
// out: [x, y, z, heading, length, speed, successor]
int sdie_road_sample(int laneId, float distance, float* out);
int sdie_road_nearest(float x, float y, float maxDist, int seed);
}
