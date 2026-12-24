#include "sdie/RoadNetwork.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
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
    struct PendingLink { int lane; std::size_t w16Target; };
    std::vector<PendingLink> links;

    auto parseObject = [&](std::size_t obj, bool intersection,
                           int objectIndex) {
        if (!r.ok(obj, 128)) return;
        const int numLanes = r.u8(obj + 32);
        if (numLanes <= 0 || numLanes > 32) return;
        const float speed = intersection ? 8.33f : r.f32(obj + 112);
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
            const int points = 3 * knots - 2;
            lane.control.reserve(static_cast<std::size_t>(points));
            for (int p = 0; p < points; ++p) {
                const std::size_t at =
                    laneOff + 44 + 12 * static_cast<std::size_t>(p);
                if (!r.ok(at, 12)) break;
                lane.control.push_back(
                    {r.f32(at), r.f32(at + 4), r.f32(at + 8)});
            }
            if (lane.control.size() < 4 || lane.length <= 0.0f) continue;
            const int laneId = static_cast<int>(out.lanes.size());
            // sec0 record i: pointer table at sec0, w16 = successor
            // start record (sec2 of the next object).
            if (r.ok(sec0 + 4 * static_cast<std::size_t>(i), 4)) {
                const std::size_t rec =
                    r.relPtr(sec0 + 4 * static_cast<std::size_t>(i));
                laneBySec0[rec] = laneId;
                if (r.ok(rec + 68, 4)) {
                    links.push_back({laneId, r.relPtr(rec + 64)});
                }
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
    // Successor by geometry: nearest lane start to this lane's end
    // (sec0 w16 topology exists but intersection record layout
    // varies; end/start points coincide at junctions, verified
    // offline). Spatial hash on lane starts, 8 m cells.
    std::unordered_map<std::int64_t, std::vector<int>> starts;
    auto cellKey = [](float x, float y) {
        const auto gx = static_cast<std::int64_t>(std::floor(x / 8.0f)) + 4096;
        const auto gy = static_cast<std::int64_t>(std::floor(y / 8.0f)) + 4096;
        return gx * 16384 + gy;
    };
    for (int i = 0; i < static_cast<int>(out.lanes.size()); ++i) {
        const Vec3f& start = out.lanes[static_cast<std::size_t>(i)].control.front();
        starts[cellKey(start.x, start.y)].push_back(i);
    }
    for (int i = 0; i < static_cast<int>(out.lanes.size()); ++i) {
        Lane& lane = out.lanes[static_cast<std::size_t>(i)];
        const Vec3f& end = lane.control.back();
        float best = 64.0f; // 8 m squared
        int bestId = -1;
        for (int gx = -1; gx <= 1; ++gx) {
            for (int gy = -1; gy <= 1; ++gy) {
                const auto it = starts.find(
                    cellKey(end.x + gx * 8.0f, end.y + gy * 8.0f));
                if (it == starts.end()) continue;
                for (const int cand : it->second) {
                    if (cand == i) continue;
                    const Vec3f& start =
                        out.lanes[static_cast<std::size_t>(cand)].control.front();
                    const float dx = start.x - end.x;
                    const float dy = start.y - end.y;
                    const float d2 = dx * dx + dy * dy;
                    if (d2 < best) { best = d2; bestId = cand; }
                }
            }
        }
        lane.successor = bestId;
    }
    (void)links;
    (void)laneBySec0;
    return true;
}

bool sampleLane(const Network& net, int laneId, float distance,
                Vec3f& pos, float& heading) {
    if (laneId < 0 ||
        laneId >= static_cast<int>(net.lanes.size())) {
        return false;
    }
    const Lane& lane = net.lanes[static_cast<std::size_t>(laneId)];
    const int segments =
        static_cast<int>((lane.control.size() + 2) / 3) - 1;
    if (segments < 1) return false;
    float remaining = std::clamp(distance, 0.0f, lane.length);
    // Walk Bezier segments with numeric arc length (16 steps each);
    // lanes near the player only, so this stays cheap.
    for (int s = 0; s < segments; ++s) {
        const Vec3f& a = lane.control[static_cast<std::size_t>(3 * s)];
        const Vec3f& b = lane.control[static_cast<std::size_t>(3 * s + 1)];
        const Vec3f& c = lane.control[static_cast<std::size_t>(3 * s + 2)];
        const Vec3f& e = lane.control[static_cast<std::size_t>(3 * s + 3)];
        Vec3f prev = a;
        for (int step = 1; step <= 16; ++step) {
            const float t = static_cast<float>(step) / 16.0f;
            const Vec3f p = bezier(a, b, c, e, t);
            const float segLen = dist3(prev, p);
            if (remaining <= segLen || (s == segments - 1 && step == 16)) {
                const float f = segLen > 0.0001f
                                    ? std::clamp(remaining / segLen, 0.0f, 1.0f)
                                    : 0.0f;
                pos = {prev.x + (p.x - prev.x) * f,
                       prev.y + (p.y - prev.y) * f,
                       prev.z + (p.z - prev.z) * f};
                heading = std::atan2(p.x - prev.x, p.y - prev.y);
                return true;
            }
            remaining -= segLen;
            prev = p;
        }
    }
    pos = lane.control.back();
    heading = 0.0f;
    return true;
}

int nearestLane(const Network& net, float x, float y, float maxDist,
                int seed) {
    int best = -1;
    float bestScore = maxDist;
    for (int i = 0; i < static_cast<int>(net.lanes.size()); ++i) {
        const Lane& lane = net.lanes[static_cast<std::size_t>(i)];
        if (lane.speed <= 0.0f || lane.intersection) continue;
        const Vec3f& mid = lane.control[lane.control.size() / 2];
        const float dx = mid.x - x, dy = mid.y - y;
        const float d = std::sqrt(dx * dx + dy * dy);
        // Seed spreads cars over nearby lanes instead of one lane.
        const float score = d + static_cast<float>((i + seed * 37) % 53);
        if (d < maxDist && score < bestScore + 53.0f && best < 0) {
            best = i;
            bestScore = score;
        } else if (d < maxDist && score < bestScore) {
            best = i;
            bestScore = score;
        }
    }
    return best;
}

} // namespace sdie::road

namespace {
sdie::road::Network gNetwork;
bool gLoaded = false;
} // namespace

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
