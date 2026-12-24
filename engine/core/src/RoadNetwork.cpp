#include "sdie/RoadNetwork.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <unordered_map>

namespace sdie::road {
namespace {

struct Reader {
    const std::uint8_t* d;
    std::size_t n;
    // -80 when the 80-byte chunk header was stripped by extraction;
    // all report offsets are relative to the full chunk.
    std::int64_t bias = 0;
    bool ok(std::size_t off, std::size_t len) const {
        const std::int64_t at = static_cast<std::int64_t>(off) + bias;
        return at >= 0 &&
               static_cast<std::size_t>(at) + len <= n;
    }
    std::int32_t i32(std::size_t off) const {
        std::int32_t v = 0;
        if (ok(off, 4)) {
            std::memcpy(&v, d + static_cast<std::size_t>(
                                     static_cast<std::int64_t>(off) + bias),
                        4);
        }
        return v;
    }
    float f32(std::size_t off) const {
        float v = 0;
        if (ok(off, 4)) {
            std::memcpy(&v, d + static_cast<std::size_t>(
                                     static_cast<std::int64_t>(off) + bias),
                        4);
        }
        return v;
    }
    std::uint8_t u8(std::size_t off) const {
        return ok(off, 1)
                   ? d[static_cast<std::size_t>(
                         static_cast<std::int64_t>(off) + bias)]
                   : 0;
    }
    std::size_t relPtr(std::size_t field) const {
        return static_cast<std::size_t>(
            static_cast<std::int64_t>(field) + i32(field));
    }
};

Vec3f bezier(const Vec3f& a, const Vec3f& b, const Vec3f& c,
             const Vec3f& e, float t) {
    const float u = 1.0f - t;
    const float w0 = u * u * u, w1 = 3 * u * u * t, w2 = 3 * u * t * t,
                w3 = t * t * t;
    return {w0 * a.x + w1 * b.x + w2 * c.x + w3 * e.x,
            w0 * a.y + w1 * b.y + w2 * c.y + w3 * e.y,
            w0 * a.z + w1 * b.z + w2 * c.z + w3 * e.z};
}

float dist3(const Vec3f& a, const Vec3f& b) {
    const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

} // namespace

bool parseRoadNetwork(const std::uint8_t* data, std::size_t size,
                      Network& out) {
    out = Network{};
    if (data == nullptr || size < 6828) return false;
    Reader r{data, size, 0};
    if (r.i32(88) <= 0 || r.i32(88) > 4096) {
        r.bias = -80; // header stripped
    }
    // Header counters (verified): segments/intersections/subset.
    const int segCount = r.i32(88);
    const int intCount = r.i32(96);
    if (segCount <= 0 || segCount > 4096 || intCount <= 0 ||
        intCount > 4096) {
        return false;
    }
    out.segments = segCount;
    out.intersections = intCount;
    const std::size_t segTable = 128;
    const std::size_t intTable = segTable + 4 * static_cast<std::size_t>(segCount);
    // sec0 record offset -> lane id, for successor resolution.
    std::unordered_map<std::size_t, int> laneBySec0;
    std::vector<std::size_t> sec0OfLane;

    auto parseObject = [&](std::size_t obj, bool intersection,
                           int objectIndex) {
        if (!r.ok(obj, 128)) return;
        const int numLanes = r.u8(obj + 32);
        if (numLanes <= 0 || numLanes > 32) return;
        // Intersection objects have no speed field (their +112 is
        // the lane pointer table); speed is derived from the
        // successor segment after topology resolution below.
        const float speed = intersection ? 0.0f : r.f32(obj + 112);
        const int densityA = intersection ? -1 : r.i32(obj + 60);
        const int densityB = intersection ? -1 : r.i32(obj + 64);
        const std::size_t lanePtrs = obj + (intersection ? 112 : 128);
        const std::size_t sec0 = r.relPtr(obj + 36);
        for (int i = 0; i < numLanes; ++i) {
            const std::size_t laneOff =
                r.relPtr(lanePtrs + 4 * static_cast<std::size_t>(i));
            if (!r.ok(laneOff, 44)) continue;
            const int knots = r.i32(laneOff + 16);
            if (knots < 2 || knots > 512) continue;
            Lane lane;
            lane.length = r.f32(laneOff + 4);
            lane.speed = speed;
            lane.objectIndex = objectIndex;
            lane.intersection = intersection;
            lane.densityA = densityA;
            lane.densityB = densityB;
            lane.pedestrian = !intersection && speed <= 0.0f;
            const int points = 3 * knots - 2;
            lane.control.reserve(static_cast<std::size_t>(points));
            for (int p = 0; p < points; ++p) {
                const std::size_t at =
                    laneOff + 44 + 12 * static_cast<std::size_t>(p);
                if (!r.ok(at, 12)) break;
                lane.control.push_back(
                    {r.f32(at), r.f32(at + 4), r.f32(at + 8)});
            }
            if (lane.control.size() < 4 || lane.length <= 0.0f ||
                !std::isfinite(lane.length) ||
                !std::isfinite(speed) || speed < 0.0f) continue;
            bool finite = true;
            lane.bbox[0] = lane.bbox[2] = lane.control.front().x;
            lane.bbox[1] = lane.bbox[3] = lane.control.front().y;
            for (const Vec3f& p : lane.control) {
                finite = finite && std::isfinite(p.x) &&
                         std::isfinite(p.y) && std::isfinite(p.z);
                lane.bbox[0] = std::min(lane.bbox[0], p.x);
                lane.bbox[1] = std::min(lane.bbox[1], p.y);
                lane.bbox[2] = std::max(lane.bbox[2], p.x);
                lane.bbox[3] = std::max(lane.bbox[3], p.y);
            }
            if (!finite) continue;
            const int laneId = static_cast<int>(out.lanes.size());
            // sec0 record i: pointer table at sec0, w16 = successor
            // start record (sec2 of the next object).
            if (r.ok(sec0 + 4 * static_cast<std::size_t>(i), 4)) {
                const std::size_t rec =
                    r.relPtr(sec0 + 4 * static_cast<std::size_t>(i));
                laneBySec0[rec] = laneId;
                sec0OfLane.push_back(rec);
            } else {
                sec0OfLane.push_back(0);
            }
            out.lanes.push_back(std::move(lane));
        }
    };

    for (int i = 0; i < segCount; ++i) {
        parseObject(r.relPtr(segTable + 4 * static_cast<std::size_t>(i)),
                    false, i);
    }
    for (int i = 0; i < intCount; ++i) {
        parseObject(r.relPtr(intTable + 4 * static_cast<std::size_t>(i)),
                    true, i);
    }
    if (out.lanes.empty()) return false;
    // Original directed topology: sec0 w16 -> successor sec2
    // record; sec2 w0 = count, w7.. = sec0 records of the lanes
    // starting there. No geometry fallback: an unresolved lane
    // simply ends (verified 4,893/4,893 resolve on real data).
    for (std::size_t i = 0; i < out.lanes.size(); ++i) {
        const std::size_t rec = sec0OfLane[i];
        if (rec == 0 || !r.ok(rec + 64, 4)) continue;
        const std::size_t sec2 = r.relPtr(rec + 64);
        if (!r.ok(sec2, 32)) continue;
        const int count = r.i32(sec2);
        if (count < 1 || count > 8 || !r.ok(sec2 + 28, 4 * static_cast<std::size_t>(count))) continue;
        for (int k = 0; k < count; ++k) {
            const std::size_t succSec0 =
                r.relPtr(sec2 + 28 + 4 * static_cast<std::size_t>(k));
            const auto it = laneBySec0.find(succSec0);
            if (it == laneBySec0.end() ||
                it->second == static_cast<int>(i)) continue;
            auto& succ = out.lanes[i].successors;
            if (std::find(succ.begin(), succ.end(), it->second) ==
                succ.end()) {
                succ.push_back(it->second);
            }
        }
        if (!out.lanes[i].successors.empty()) {
            out.lanes[i].successor = out.lanes[i].successors.front();
            ++out.topologyResolved;
        }
    }
    // Pedestrian intersection lanes: connect pedestrian segments
    // (successor or predecessor is a speed-0 segment lane).
    std::vector<std::vector<int>> predecessors(out.lanes.size());
    for (std::size_t i = 0; i < out.lanes.size(); ++i) {
        for (int succ : out.lanes[i].successors) {
            predecessors[static_cast<std::size_t>(succ)].push_back(
                static_cast<int>(i));
        }
    }
    for (std::size_t i = 0; i < out.lanes.size(); ++i) {
        Lane& lane = out.lanes[i];
        if (!lane.intersection) continue;
        auto touchesPedestrian = [&](const std::vector<int>& ids) {
            for (int id : ids) {
                const Lane& other = out.lanes[static_cast<std::size_t>(id)];
                if (!other.intersection && other.pedestrian) return true;
            }
            return false;
        };
        lane.pedestrian = touchesPedestrian(lane.successors) ||
                          touchesPedestrian(predecessors[i]);
    }
    // Intersection speed from the first drivable successor
    // segment (BFS over topology); pedestrian lanes stay 0.
    for (Lane& lane : out.lanes) {
        if (lane.pedestrian) ++out.pedestrianLanes;
        if (!lane.intersection || lane.pedestrian) continue;
        std::vector<int> queue = lane.successors;
        std::vector<char> seen(out.lanes.size(), 0);
        for (std::size_t head = 0; head < queue.size() && lane.speed <= 0.0f; ++head) {
            const int id = queue[head];
            if (id < 0 || seen[static_cast<std::size_t>(id)]) continue;
            seen[static_cast<std::size_t>(id)] = 1;
            const Lane& next = out.lanes[static_cast<std::size_t>(id)];
            if (!next.intersection && next.speed > 0.0f) {
                lane.speed = next.speed;
            } else {
                queue.insert(queue.end(), next.successors.begin(),
                             next.successors.end());
            }
        }
    }
    return true;
}

bool sampleLane(const Network& net, int laneId, float distance,
                Vec3f& pos, float& heading) {
    if (laneId < 0 ||
        laneId >= static_cast<int>(net.lanes.size()) ||
        !std::isfinite(distance)) {
        return false;
    }
    const Lane& lane = net.lanes[static_cast<std::size_t>(laneId)];
    const int segments =
        static_cast<int>((lane.control.size() + 2) / 3) - 1;
    if (segments < 1) return false;
    // Subdivide once and rescale arc distance to the chunk's
    // own length field: the chord sum underestimates the true
    // arc, and closestOnLane already rescales, so spawn
    // distance and travelled distance must use the same scale
    // (they diverged before, shifting spawn/headway points).
    struct SubPoint {
        Vec3f pos;
        float chord; // length of the sub-chord ending here
    };
    std::vector<SubPoint> points;
    points.reserve(static_cast<std::size_t>(segments) * 16 + 1);
    points.push_back({lane.control.front(), 0.0f});
    float total = 0.0f;
    for (int seg = 0; seg < segments; ++seg) {
        const Vec3f& a = lane.control[static_cast<std::size_t>(3 * seg)];
        const Vec3f& b =
            lane.control[static_cast<std::size_t>(3 * seg + 1)];
        const Vec3f& c =
            lane.control[static_cast<std::size_t>(3 * seg + 2)];
        const Vec3f& e =
            lane.control[static_cast<std::size_t>(3 * seg + 3)];
        Vec3f prev = a;
        for (int step = 1; step <= 16; ++step) {
            const Vec3f p = bezier(
                a, b, c, e, static_cast<float>(step) / 16.0f);
            const float chord = dist3(prev, p);
            total += chord;
            points.push_back({p, chord});
            prev = p;
        }
    }
    if (total <= 0.0001f) return false;
    float remaining = std::clamp(distance, 0.0f, lane.length) /
                      lane.length * total;
    for (std::size_t i = 1; i < points.size(); ++i) {
        const float chord = points[i].chord;
        if (remaining <= chord || i + 1 == points.size()) {
            const float f = chord > 0.0001f
                                ? std::clamp(remaining / chord, 0.0f, 1.0f)
                                : 0.0f;
            const Vec3f& prev = points[i - 1].pos;
            const Vec3f& p = points[i].pos;
            pos = {prev.x + (p.x - prev.x) * f,
                   prev.y + (p.y - prev.y) * f,
                   prev.z + (p.z - prev.z) * f};
            // Heading from the nearest non-degenerate chord:
            // atan2(0, 0) = 0 used to snap cars north on
            // duplicate control points.
            heading = 0.0f;
            for (std::size_t j = i; j >= 1; --j) {
                const float dx = points[j].pos.x - points[j - 1].pos.x;
                const float dy = points[j].pos.y - points[j - 1].pos.y;
                if (dx * dx + dy * dy > 1e-8f) {
                    heading = std::atan2(dx, dy);
                    break;
                }
                if (j == 1) break;
            }
            return true;
        }
        remaining -= chord;
    }
    pos = lane.control.back();
    heading = 0.0f;
    return true;
}

namespace {

// Closest point on the lane spline to (x, y): subdivides each
// Bezier segment, measures point-to-chord distance and returns
// the arc distance scaled to the chunk's own lane length.
bool closestOnLane(const Lane& lane, float x, float y,
                   float& lateral, float& along) {
    const int segments =
        static_cast<int>((lane.control.size() + 2) / 3) - 1;
    if (segments < 1) return false;
    float best = std::numeric_limits<float>::max();
    float bestAlong = 0.0f;
    float travelled = 0.0f;
    for (int s = 0; s < segments; ++s) {
        const Vec3f& a = lane.control[static_cast<std::size_t>(3 * s)];
        const Vec3f& b = lane.control[static_cast<std::size_t>(3 * s + 1)];
        const Vec3f& c = lane.control[static_cast<std::size_t>(3 * s + 2)];
        const Vec3f& e = lane.control[static_cast<std::size_t>(3 * s + 3)];
        Vec3f prev = a;
        for (int step = 1; step <= 8; ++step) {
            const Vec3f p = bezier(a, b, c, e,
                                   static_cast<float>(step) / 8.0f);
            const float abx = p.x - prev.x, aby = p.y - prev.y;
            const float len2 = abx * abx + aby * aby;
            const float chord = std::sqrt(len2);
            float t = 0.0f;
            if (len2 > 1e-8f) {
                t = std::clamp(((x - prev.x) * abx + (y - prev.y) * aby) /
                                   len2,
                               0.0f, 1.0f);
            }
            const float dx = x - (prev.x + abx * t);
            const float dy = y - (prev.y + aby * t);
            const float d2 = dx * dx + dy * dy;
            if (d2 < best) {
                best = d2;
                bestAlong = travelled + chord * t;
            }
            travelled += chord;
            prev = p;
        }
    }
    lateral = std::sqrt(best);
    // Chord sum underestimates arc length slightly; rescale to
    // the original length field so spawn distance matches the
    // distance sampleLane() will travel.
    along = travelled > 0.01f
                ? std::clamp(bestAlong * lane.length / travelled, 0.0f,
                             lane.length)
                : 0.0f;
    return true;
}

bool laneInClass(const Lane& lane, bool pedestrianOnly) {
    if (pedestrianOnly) return lane.pedestrian;
    return !lane.pedestrian && !lane.intersection && lane.speed > 0.0f;
}

std::vector<LanePick> candidatesNear(const Network& net, float x,
                                     float y, float radius,
                                     bool pedestrianOnly) {
    std::vector<LanePick> out;
    if (!std::isfinite(x) || !std::isfinite(y) ||
        !std::isfinite(radius) || radius < 0.0f) {
        return out;
    }
    for (int i = 0; i < static_cast<int>(net.lanes.size()); ++i) {
        const Lane& lane = net.lanes[static_cast<std::size_t>(i)];
        if (!laneInClass(lane, pedestrianOnly)) continue;
        // Control-polygon bbox prefilter (Bezier stays inside).
        if (x < lane.bbox[0] - radius || x > lane.bbox[2] + radius ||
            y < lane.bbox[1] - radius || y > lane.bbox[3] + radius) {
            continue;
        }
        float lateral = 0, along = 0;
        if (!closestOnLane(lane, x, y, lateral, along)) continue;
        if (lateral <= radius) out.push_back({i, along, lateral});
    }
    std::sort(out.begin(), out.end(), [](const LanePick& a,
                                         const LanePick& b) {
        if (a.lateralDistance != b.lateralDistance)
            return a.lateralDistance < b.lateralDistance;
        return a.lane < b.lane;
    });
    return out;
}

} // namespace

LanePick nearestLaneAt(const Network& net, float x, float y,
                       float maxDist, int seed, bool pedestrianOnly) {
    const auto candidates = candidatesNear(net, x, y, maxDist,
                                           pedestrianOnly);
    if (candidates.empty()) return {};
    if (seed == 0) return candidates.front();
    // Deterministic spread over the nearest few so simultaneous
    // spawns do not stack; never reaches past 6th nearest.
    const std::size_t spread = std::min<std::size_t>(candidates.size(), 6);
    std::uint32_t hash = static_cast<std::uint32_t>(seed) * 2654435761U;
    hash ^= hash >> 13U;
    return candidates[hash % spread];
}

int nearestLane(const Network& net, float x, float y, float maxDist,
                int seed) {
    return nearestLaneAt(net, x, y, maxDist, seed, false).lane;
}

std::vector<int> lanesNear(const Network& net, float x, float y,
                           float radius, bool pedestrianOnly,
                           std::size_t maxOut) {
    std::vector<int> out;
    for (const LanePick& pick :
         candidatesNear(net, x, y, radius, pedestrianOnly)) {
        if (out.size() >= maxOut) break;
        out.push_back(pick.lane);
    }
    return out;
}

bool laneClosest(const Network& net, int laneId, float x, float y,
                 float& lateralDistance, float& distanceAlong) {
    if (laneId < 0 ||
        laneId >= static_cast<int>(net.lanes.size()) ||
        !std::isfinite(x) || !std::isfinite(y)) {
        return false;
    }
    return closestOnLane(net.lanes[static_cast<std::size_t>(laneId)],
                         x, y, lateralDistance, distanceAlong);
}

int pickSuccessor(const Network& net, int laneId, int seed,
                  bool pedestrianOnly) {
    if (laneId < 0 || laneId >= static_cast<int>(net.lanes.size())) {
        return -1;
    }
    std::vector<int> options;
    for (int succ : net.lanes[static_cast<std::size_t>(laneId)].successors) {
        const Lane& lane = net.lanes[static_cast<std::size_t>(succ)];
        // Traffic additionally requires a positive speed: an
        // intersection lane whose derived speed stayed 0 has no
        // drivable continuation and must end the route here,
        // not after entering it.
        if (pedestrianOnly ? lane.pedestrian
                           : (!lane.pedestrian && lane.speed > 0.0f)) {
            options.push_back(succ);
        }
    }
    if (options.empty()) return -1;
    std::uint32_t hash =
        (static_cast<std::uint32_t>(seed) + 0x9E3779B9U) * 2654435761U;
    hash ^= hash >> 13U;
    return options[hash % options.size()];
}

} // namespace sdie::road

namespace {
sdie::road::Network gNetwork;
bool gLoaded = false;
} // namespace

namespace sdie::road {
const Network* loadedNetwork() {
    return gLoaded ? &gNetwork : nullptr;
}
} // namespace sdie::road

extern "C" int sdie_road_load(const std::uint8_t* chunk,
                              std::size_t size) {
    gLoaded = sdie::road::parseRoadNetwork(chunk, size, gNetwork);
    return gLoaded ? static_cast<int>(gNetwork.lanes.size()) : -1;
}

extern "C" int sdie_road_sample(int laneId, float distance, float* out) {
    if (!gLoaded) return 0;
    sdie::road::Vec3f pos;
    float heading = 0;
    if (!sdie::road::sampleLane(gNetwork, laneId, distance, pos,
                                heading)) {
        return 0;
    }
    const auto& lane = gNetwork.lanes[static_cast<std::size_t>(laneId)];
    out[0] = pos.x; out[1] = pos.y; out[2] = pos.z;
    out[3] = heading; out[4] = lane.length; out[5] = lane.speed;
    out[6] = static_cast<float>(lane.successor);
    return 1;
}

extern "C" int sdie_road_nearest(float x, float y, float maxDist,
                                 int seed) {
    if (!gLoaded) return -1;
    return sdie::road::nearestLane(gNetwork, x, y, maxDist, seed);
}

extern "C" int sdie_road_nearest_ex(float x, float y, float maxDist,
                                    int seed, int pedestrianOnly,
                                    float* out) {
    if (!gLoaded || out == nullptr) return -1;
    const auto pick = sdie::road::nearestLaneAt(
        gNetwork, x, y, maxDist, seed, pedestrianOnly != 0);
    out[0] = static_cast<float>(pick.lane);
    out[1] = pick.distanceAlong;
    out[2] = pick.lateralDistance;
    return pick.lane;
}

extern "C" int sdie_road_pick_successor(int laneId, int seed,
                                        int pedestrianOnly) {
    if (!gLoaded) return -1;
    return sdie::road::pickSuccessor(gNetwork, laneId, seed,
                                     pedestrianOnly != 0);
}

extern "C" int sdie_road_lanes_near(float x, float y, float radius,
                                    int pedestrianOnly, int* out,
                                    int maxOut) {
    if (!gLoaded || out == nullptr || maxOut <= 0) return 0;
    const auto lanes = sdie::road::lanesNear(
        gNetwork, x, y, radius, pedestrianOnly != 0,
        static_cast<std::size_t>(maxOut));
    for (std::size_t i = 0; i < lanes.size(); ++i) out[i] = lanes[i];
    return static_cast<int>(lanes.size());
}

extern "C" int sdie_road_lane_info(int laneId, float* out) {
    if (!gLoaded || out == nullptr || laneId < 0 ||
        laneId >= static_cast<int>(gNetwork.lanes.size())) {
        return 0;
    }
    const auto& lane = gNetwork.lanes[static_cast<std::size_t>(laneId)];
    out[0] = lane.speed;
    out[1] = lane.length;
    out[2] = lane.pedestrian ? 1.0f : 0.0f;
    out[3] = static_cast<float>(lane.successors.size());
    out[4] = static_cast<float>(lane.densityA);
    out[5] = static_cast<float>(lane.densityB);
    out[6] = lane.intersection ? 1.0f : 0.0f;
    return 1;
}
