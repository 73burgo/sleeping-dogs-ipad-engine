#include "sdie/Crowd.hpp"

#include <algorithm>
#include <cmath>

namespace sdie::crowd {
namespace {

// Verified 24.12.2026 on the user's Characters.big (see header).
// Body/head names + entry indices only, no assets.
const NpcSet kSets[] = {
    {"AM_020_SKIN_BODY_A_MT00", 27, "AM_020_SKIN_HEAD_A_MT00", 2863, false},
    {"AM_012_SKIN_BODY_A_MT00", 165, "AM_H_001_SKIN_HEAD_A_MT00", 3128, false},
    {"AM_B_014_SKIN_BODY_A_MT00", 131, "AM_H_004_SKIN_HEAD_A_MT00", 1150, false},
    {"AM_048_SKIN_BOBY_A_MT00", 163, "AM_048_SKIN_HEAD_A_MT00", 2692, false},
    {"AM_126_SKIN_BODY_A_MT00", 195, "AM_126_SKIN_HEAD_A_MT00", 2727, false},
    {"AM_109_SKIN_BODY_A_MT00", 1578, "AM_109_SKIN_HEAD_A_MT00", 3366, false},
    {"AM_040_SKIN_BODY_A_MT00", 522, "AM_040_SKIN_HEAD_A_MT00", 2565, false},
    {"AM_015_SKIN_BODY_A_MT00", 2102, "AM_015_SKIN_HEAD_A_MT00", 1018, false},
    {"AM_033_SKIN_BODY_A_MT00", 1963, "AM_033_SKIN_HEAD_A_MT00", 3041, false},
    {"AM_102_SKIN_BODY_A_MT00", 3829, "AM_102_SKIN_HEAD_A_MT00", 1254, false},
    {"AM_117_SKIN_BODY_A_MT00", 2071, "AM_117_SKIN_HEAD_A_MT00", 983, false},
    {"AM_OLDMAN_SKIN_BODY_A_MT00", 3681, "AM_OLDMAN_SKIN_HEAD_A_MT00", 875, false},
    {"AS_STREETWORKER2_SKIN_BODY_A_MT00", 9, "AM_H_005_SKIN_HEAD_A_MT00", 3044, false},
    {"AS_BEGGAR_SKIN_BODY_A_MT00", 1751, "AM_H_006_SKIN_HEAD_A_MT00", 1071, false},
    {"AS_HARDHAT_SKIN_BODY_A_MT00", 3902, "AM_H_007_SKIN_HEAD_A_MT00", 2978, false},
    {"AS_COOK_SKIN_BODY_A_MT00", 3164, "AM_H_008_SKIN_HEAD_A_MT00", 1441, false},
    {"AF_024_SKIN_BODY_A_MT00", 0, "AF_024_SKIN_HEAD_A_MT00", 2829, true},
    {"AF_012_SKIN_BODY_A_MT00", 3, "AF_012_SKIN_HEAD_A_MT00", 2826, true},
    {"AF_016_SKIN_BODY_A_MT00", 189, "AF_016_SKIN_HEAD_A_MT00", 2732, true},
    {"AF_048_SKIN_BODY_A_MT00", 4, "AF_H_001_SKIN_HEAD_A_MT00", 3019, true},
    {"AF_B_010_SKIN_BODY_A_MT00", 92, "AF_H_002_SKIN_HEAD_A_MT00", 1036, true},
    {"AF_014_SKIN_BODY_A_MT00", 244, "AF_014_SKIN_HEAD_A_MT00", 2800, true},
    {"AF_019_SKIN_BODY_A_MT00", 2270, "AF_019_SKIN_HEAD_A_MT00", 715, true},
    {"AF_021_SKIN_BODY_A_MT00", 2163, "AF_021_SKIN_HEAD_A_MT00", 3152, true},
    {"AF_011_SKIN_BODY_A_MT00", 2067, "AF_011_SKIN_HEAD_A_MT00", 996, true},
    {"AS_FEMALEVENDOR_SKIN_BODY_A_MT00", 2572, "AF_H_003_SKIN_HEAD_A_MT00", 2942, true},
    {"AS_WAITRESSLOW_SKIN_BODY_A_MT00", 1745, "AF_H_004_SKIN_HEAD_A_MT00", 1247, true},
    {"AS_RICHOLDWOMAN_SKIN_BODY_A_MT00", 2481, "AF_H_OLDWOMEN_SKIN_HEAD_A_MT00", 1877, true},
};

constexpr float kFleeSpeed = 4.6F;
constexpr float kRejoinSpeed = 2.2F;
constexpr float kSeparationRadius = 0.85F;
constexpr float kPlayerAvoidRadius = 1.6F;

Vec2 sub(Vec2 a, Vec2 b) { return {a.x - b.x, a.y - b.y}; }
Vec2 add(Vec2 a, Vec2 b) { return {a.x + b.x, a.y + b.y}; }
Vec2 scale(Vec2 a, float s) { return {a.x * s, a.y * s}; }
float length(Vec2 a) { return std::sqrt(a.x * a.x + a.y * a.y); }
Vec2 normalized(Vec2 a) {
    const float len = length(a);
    return len > 1e-5F ? scale(a, 1.0F / len) : Vec2{0.0F, 1.0F};
}
float dist(Vec2 a, Vec2 b) { return length(sub(a, b)); }

bool finiteVec(Vec2 v) {
    return std::isfinite(v.x) && std::isfinite(v.y);
}

float finiteOr(float value, float fallback) {
    return std::isfinite(value) ? value : fallback;
}

// Length of segment a-b inside the circle (centre, radius):
// density/spawn weight must count only what is actually in the
// ring, or one long road through the ring edge inflates the
// target population to the cap everywhere.
float lengthInsideCircle(Vec2 a, Vec2 b, Vec2 centre, float radius) {
    const Vec2 ab = sub(b, a);
    const Vec2 ac = sub(a, centre);
    const float qa = ab.x * ab.x + ab.y * ab.y;
    if (qa <= 0.0F) {
        return 0.0F;
    }
    const float qb = 2.0F * (ac.x * ab.x + ac.y * ab.y);
    const float qc = ac.x * ac.x + ac.y * ac.y - radius * radius;
    const float disc = qb * qb - 4.0F * qa * qc;
    if (disc <= 0.0F) {
        return qc < 0.0F ? std::sqrt(qa) : 0.0F;
    }
    const float root = std::sqrt(disc);
    const float t0 = std::clamp((-qb - root) / (2.0F * qa), 0.0F, 1.0F);
    const float t1 = std::clamp((-qb + root) / (2.0F * qa), 0.0F, 1.0F);
    return std::max(0.0F, t1 - t0) * std::sqrt(qa);
}

float kindDensity(SegmentKind kind, float marketBoost) {
    switch (kind) {
    case SegmentKind::Market: return marketBoost;
    case SegmentKind::RoadEdge: return 0.55F;
    case SegmentKind::Crossing: return 0.35F;
    case SegmentKind::Sidewalk: return 1.0F;
    }
    return 1.0F;
}

float kindSpeedFactor(SegmentKind kind) {
    switch (kind) {
    case SegmentKind::Market: return 0.78F;   // browsing pace
    case SegmentKind::Crossing: return 1.25F; // hurry across
    case SegmentKind::RoadEdge: return 1.05F;
    case SegmentKind::Sidewalk: return 1.0F;
    }
    return 1.0F;
}

float defaultThreatRadius(ThreatKind kind) {
    switch (kind) {
    case ThreatKind::Combat: return 9.0F;
    case ThreatKind::Vehicle: return 14.0F;
    case ThreatKind::Gunshot: return 32.0F;
    case ThreatKind::Bump: return 1.2F;
    }
    return 9.0F;
}

} // namespace

const NpcSet* npcSets(std::size_t& count) {
    count = sizeof(kSets) / sizeof(kSets[0]);
    return kSets;
}

const char* walkClip(int variant) {
    static const char* kClips[] = {"PED_Walk_CYC_2", "PED_Walk_CYC_3",
                                   "PED_Walk_Fast_CYC"};
    const int count = static_cast<int>(sizeof(kClips) / sizeof(kClips[0]));
    return kClips[((variant % count) + count) % count];
}

const char* idleClip(int variant) {
    static const char* kClips[] = {"PED_Idle_HandsInPockets",
                                   "PED_Idle_HandsBehindBack",
                                   "PED_Stand_CrossArms",
                                   "PED_Stand_LookWatch",
                                   "PED_Stand_Idle"};
    const int count = static_cast<int>(sizeof(kClips) / sizeof(kClips[0]));
    return kClips[((variant % count) + count) % count];
}

Crowd::Crowd(Config config) : config_(config), rngState_(config.seed) {
    // Sanitise caps: the iPad frame budget is a hard ceiling, not
    // a suggestion (separation steering is O(n^2) within budget).
    config_.maxPeds = std::clamp(config_.maxPeds, 0, 96);
    config_.spawnRadius =
        std::clamp(finiteOr(config_.spawnRadius, 55.0F), 10.0F, 120.0F);
    config_.minSpawnDistance = std::clamp(
        finiteOr(config_.minSpawnDistance, 16.0F), 4.0F,
        config_.spawnRadius);
    config_.despawnRadius = std::max(
        finiteOr(config_.despawnRadius, 78.0F),
        config_.spawnRadius + 5.0F);
    // Density default 0 = disabled until original TrueCrowd
    // data is decoded (translator rule, see header).
    config_.densityPer100m =
        std::clamp(finiteOr(config_.densityPer100m, 0.0F), 0.0F, 30.0F);
    config_.marketDensityBoost =
        std::clamp(finiteOr(config_.marketDensityBoost, 1.0F), 1.0F, 6.0F);
    config_.maxSpawnPerStep = std::clamp(config_.maxSpawnPerStep, 1, 24);
    config_.fullSteerBudget =
        std::clamp(config_.fullSteerBudget, 0, config_.maxPeds);
    if (rngState_ == 0) {
        rngState_ = 0x5D1E2401U;
    }
    peds_.resize(static_cast<std::size_t>(config_.maxPeds));
}

float Crowd::rand01() {
    // xorshift32: deterministic across host/device for tests.
    rngState_ ^= rngState_ << 13U;
    rngState_ ^= rngState_ >> 17U;
    rngState_ ^= rngState_ << 5U;
    return static_cast<float>(rngState_ >> 8U) / 16777216.0F;
}

void Crowd::clearSegments() {
    segments_.clear();
    segmentLength_.clear();
    previousSegments_.clear();
    remapPending_ = false;
    for (Ped& ped : peds_) {
        ped.active = false;
        ped.segment = -1;
    }
}

void Crowd::beginSegmentReplace() {
    // Keep the old pieces: lane sampling is deterministic, so
    // most pieces reappear identically in the new window and
    // their peds keep walking (remap on the next step) instead
    // of the whole crowd converging on nearest points.
    previousSegments_ = segments_;
    remapPending_ = true;
    segments_.clear();
    segmentLength_.clear();
}

void Crowd::configure(float densityPer100m, float marketDensityBoost,
                      float minSpawnDistance) {
    config_.densityPer100m = std::clamp(
        finiteOr(densityPer100m, config_.densityPer100m), 0.0F, 30.0F);
    config_.marketDensityBoost = std::clamp(
        finiteOr(marketDensityBoost, config_.marketDensityBoost),
        1.0F, 6.0F);
    config_.minSpawnDistance = std::clamp(
        finiteOr(minSpawnDistance, config_.minSpawnDistance), 4.0F,
        config_.spawnRadius);
}

int Crowd::addSegment(const Segment& segment) {
    if (!finiteVec(segment.a) || !finiteVec(segment.b) ||
        !std::isfinite(segment.z)) {
        return -1; // a NaN segment poisons every ped routed on it
    }
    const float len = dist(segment.a, segment.b);
    if (len < 1.0F) {
        return -1;
    }
    // Reject exact duplicates (same or reversed endpoints):
    // overlapping connector/segment pieces registered twice
    // double-counted lane length in the density target and
    // stacked spawns on the same corridor.
    for (const Segment& existing : segments_) {
        const bool same = dist(existing.a, segment.a) < 0.05F &&
                          dist(existing.b, segment.b) < 0.05F;
        const bool reversed = dist(existing.a, segment.b) < 0.05F &&
                              dist(existing.b, segment.a) < 0.05F;
        if (same || reversed) {
            return -1;
        }
    }
    Segment copy = segment;
    copy.width =
        std::clamp(finiteOr(copy.width, 2.4F), 0.8F, 12.0F);
    if (static_cast<int>(copy.kind) < 0 ||
        static_cast<int>(copy.kind) > 3) {
        copy.kind = SegmentKind::Sidewalk;
    }
    segments_.push_back(copy);
    segmentLength_.push_back(len);
    return static_cast<int>(segments_.size()) - 1;
}

int Crowd::activeCount() const {
    int count = 0;
    for (const Ped& ped : peds_) {
        count += ped.active ? 1 : 0;
    }
    return count;
}

int Crowd::pickSet() {
    std::size_t count = 0;
    npcSets(count);
    // Stride by a prime so consecutive spawns rarely share a set
    // and the male/female halves of the catalog both appear.
    setCursor_ = (setCursor_ + 11) % static_cast<int>(count);
    return setCursor_;
}

int Crowd::targetPopulation(Vec2 playerPos) const {
    float weightedLength = 0.0F;
    for (std::size_t i = 0; i < segments_.size(); ++i) {
        const Segment& seg = segments_[i];
        // Only the spawn ANNULUS feeds the density target: the
        // part inside minSpawnDistance can never spawn there,
        // yet it used to inflate the target and concentrate
        // every spawn in the remaining ring. A long segment
        // clipping the ring edge likewise counts only its
        // in-annulus length, never its full length.
        const float annulus =
            lengthInsideCircle(seg.a, seg.b, playerPos,
                               config_.spawnRadius) -
            lengthInsideCircle(seg.a, seg.b, playerPos,
                               config_.minSpawnDistance);
        weightedLength += std::max(0.0F, annulus) *
                          kindDensity(seg.kind,
                                      config_.marketDensityBoost);
    }
    const float target = weightedLength / 100.0F * config_.densityPer100m;
    return std::clamp(static_cast<int>(std::lround(target)), 0,
                      config_.maxPeds);
}

bool Crowd::spawnOne(Vec2 playerPos) {
    Ped* slot = nullptr;
    for (Ped& ped : peds_) {
        if (!ped.active) {
            slot = &ped;
            break;
        }
    }
    if (slot == nullptr || segments_.empty()) {
        return false;
    }
    // Weighted pick over segments intersecting the spawn annulus.
    // Weights (ring-clipped length x kind density) are computed
    // once, not per attempt: with 240 streamed segments the old
    // per-attempt recomputation dominated the spawn step.
    std::vector<float> weights(segments_.size(), 0.0F);
    float totalWeight = 0.0F;
    for (std::size_t i = 0; i < segments_.size(); ++i) {
        const Segment& seg = segments_[i];
        const float annulus =
            lengthInsideCircle(seg.a, seg.b, playerPos,
                               config_.spawnRadius) -
            lengthInsideCircle(seg.a, seg.b, playerPos,
                               config_.minSpawnDistance);
        // Occupancy penalty: a piece already carrying peds is
        // less likely to receive the next spawn, so the
        // population spreads over the resident lanes instead of
        // stacking on the single heaviest corridor piece.
        int occupants = 0;
        for (const Ped& other : peds_) {
            if (other.active &&
                other.segment == static_cast<int>(i)) {
                ++occupants;
            }
        }
        weights[i] = std::max(0.0F, annulus) *
                     kindDensity(seg.kind,
                                 config_.marketDensityBoost) /
                     (1.0F + static_cast<float>(occupants));
        totalWeight += weights[i];
    }
    if (totalWeight <= 0.0F) {
        return false;
    }
    for (int attempt = 0; attempt < 24; ++attempt) {
        float pick = rand01() * totalWeight;
        std::size_t chosen = segments_.size();
        for (std::size_t i = 0; i < segments_.size(); ++i) {
            if (weights[i] <= 0.0F) {
                continue;
            }
            pick -= weights[i];
            if (pick <= 0.0F) {
                chosen = i;
                break;
            }
        }
        if (chosen >= segments_.size()) {
            continue;
        }
        const Segment& seg = segments_[chosen];
        const float len = segmentLength_[chosen];
        const float along = rand01() * len;
        const Vec2 dir = scale(sub(seg.b, seg.a), 1.0F / len);
        const int direction =
            seg.directed ? 1 : (rand01() < 0.5F ? 1 : -1);
        // Left-hand flow (Hong Kong): lateral offset sign follows
        // direction so opposing flows pass on consistent sides.
        const float halfWidth = std::max(0.2F, seg.width * 0.5F - 0.35F);
        const float lateral = static_cast<float>(direction) *
                              (0.25F + rand01() * 0.6F) * halfWidth;
        const Vec2 normal{-dir.y, dir.x};
        // Spawn already at the anchored position (centreline +
        // lateral) with the walk heading: spawning on the
        // centreline facing north popped peds sideways and spun
        // them around on their first visible frames.
        const Vec2 pos = add(add(seg.a, scale(dir, along)),
                             scale(normal, lateral));
        const float playerDist = dist(pos, playerPos);
        if (playerDist < config_.minSpawnDistance ||
            playerDist > config_.spawnRadius) {
            continue; // no pop-in, no out-of-ring spawns
        }
        bool crowded = false;
        for (const Ped& other : peds_) {
            if (other.active && dist(other.pos, pos) < 1.1F) {
                crowded = true;
                break;
            }
        }
        if (crowded) {
            continue;
        }
        Ped& ped = *slot;
        ped = Ped{};
        ped.active = true;
        ped.segment = static_cast<int>(chosen);
        ped.along = along;
        ped.direction = direction;
        ped.lateral = lateral;
        ped.pos = pos;
        ped.z = seg.z;
        const Vec2 walkDir = scale(dir, static_cast<float>(direction));
        ped.heading = std::atan2(walkDir.x, walkDir.y);
        ped.baseWalkSpeed = 1.05F + rand01() * 0.65F;
        ped.walkSpeed = std::clamp(
            ped.baseWalkSpeed * kindSpeedFactor(seg.kind), 0.7F, 2.2F);
        ped.setIndex = pickSet();
        ped.clipVariant = static_cast<int>(rand01() * 5.0F);
        ped.phase = rand01() * 4.0F;
        ped.state = PedState::Walk;
        return true;
    }
    return false;
}

void Crowd::despawnFar(Vec2 playerPos, StepStats& stats) {
    for (Ped& ped : peds_) {
        if (ped.active &&
            dist(ped.pos, playerPos) > config_.despawnRadius) {
            ped.active = false;
            ped.segment = -1;
            ++stats.despawned;
        }
    }
}

int Crowd::nextSegment(int current, Vec2 at, Vec2 headingDir) {
    // Junction choice: segments sharing the endpoint we reached,
    // weighted toward continuing straight (original flow feel).
    int best = -1;
    float bestScore = -1.0F;
    for (std::size_t i = 0; i < segments_.size(); ++i) {
        if (static_cast<int>(i) == current) {
            continue;
        }
        const Segment& seg = segments_[i];
        const bool atA = dist(seg.a, at) < 1.6F;
        const bool atB = dist(seg.b, at) < 1.6F;
        if (!atA && !atB) {
            continue;
        }
        // A directed lane piece may only be entered at its start:
        // entering at b would walk the original lane backwards.
        if (seg.directed && !atA) {
            continue;
        }
        const Vec2 dir = normalized(atA ? sub(seg.b, seg.a)
                                        : sub(seg.a, seg.b));
        const float straight =
            dir.x * headingDir.x + dir.y * headingDir.y; // -1..1
        // No U-turn onto the opposing lane at a piece boundary,
        // and no kind-density funnel: the old score multiplied
        // by the market boost, so every junction choice drained
        // the crowd into market pieces (concentration). Choice
        // is straightness with a deterministic spread only;
        // original successor topology is OPEN (pieces lose lane
        // identity, see docs/FINAL-RESET-NPC.md).
        if (straight < -0.5F) {
            continue;
        }
        const float score =
            (straight + 1.4F) * (0.55F + rand01() * 0.7F);
        if (score > bestScore) {
            bestScore = score;
            best = static_cast<int>(i);
        }
    }
    return best;
}

void Crowd::enterFlee(Ped& ped, Vec2 awayFrom, float seconds) {
    enterFleeDir(ped, sub(ped.pos, awayFrom), seconds);
}

void Crowd::enterFleeDir(Ped& ped, Vec2 direction, float seconds) {
    ped.state = PedState::Flee;
    ped.stateTime = -seconds; // counts up to 0 = calm down
    ped.fleeDir = normalized(direction);
    ped.segment = -1;
}

StepStats Crowd::step(float dt, Vec2 playerPos, float playerZ,
                      Vec2 playerVelocity, const Threat* threats,
                      std::size_t threatCount) {
    StepStats stats;
    if (!std::isfinite(dt) || dt <= 0.0F || !finiteVec(playerPos)) {
        // Never let a NaN frame poison the whole population.
        stats.active = activeCount();
        stats.target = stats.active;
        return stats;
    }
    dt = std::min(dt, 0.1F); // tab-switch / hitch guard
    playerZ = finiteOr(playerZ, 0.0F);
    if (!finiteVec(playerVelocity)) {
        playerVelocity = {0.0F, 0.0F};
    }
    for (Ped& ped : peds_) {
        if (ped.active) {
            ped.threatCooldown =
                std::max(0.0F, ped.threatCooldown - dt);
        }
    }

    if (remapPending_) {
        remapPending_ = false;
        for (Ped& ped : peds_) {
            if (!ped.active || ped.segment < 0 ||
                ped.segment >=
                    static_cast<int>(previousSegments_.size())) {
                continue;
            }
            const Segment& old =
                previousSegments_[static_cast<std::size_t>(ped.segment)];
            int match = -1;
            for (std::size_t i = 0; i < segments_.size(); ++i) {
                if (dist(segments_[i].a, old.a) < 0.6F &&
                    dist(segments_[i].b, old.b) < 0.6F) {
                    match = static_cast<int>(i);
                    break;
                }
            }
            if (match >= 0) {
                // Same original lane piece in the new window:
                // keep walking it, no rejoin convergence.
                ped.segment = match;
            } else {
                ped.segment = -1;
                if (ped.state == PedState::Walk ||
                    ped.state == PedState::Idle) {
                    ped.state = PedState::Rejoin;
                    ped.stateTime = 0.0F;
                    ped.speed = 0.0F;
                }
            }
        }
        previousSegments_.clear();
    }

    despawnFar(playerPos, stats);
    stats.target = targetPopulation(playerPos);
    spawnCooldown_ -= dt;
    if (spawnCooldown_ <= 0.0F) {
        int budget = config_.maxSpawnPerStep;
        while (activeCount() < stats.target && budget-- > 0) {
            if (!spawnOne(playerPos)) {
                break;
            }
            ++stats.spawned;
        }
        spawnCooldown_ = 0.12F;
    }

    // Threat reactions first so fleeing starts this frame.
    if (threats != nullptr) {
        for (std::size_t t = 0; t < threatCount; ++t) {
            const Threat& threat = threats[t];
            if (!finiteVec(threat.pos)) {
                continue;
            }
            const float radius = threat.radius > 0.0F
                                     ? threat.radius
                                     : defaultThreatRadius(threat.kind);
            for (Ped& ped : peds_) {
                if (!ped.active || ped.state == PedState::Flee) {
                    continue;
                }
                const float d = dist(ped.pos, threat.pos);
                bool react = d <= radius;
                float seconds = 2.6F;
                Vec2 fleeDirection = sub(ped.pos, threat.pos);
                if (threat.kind == ThreatKind::Vehicle) {
                    // Only peds actually in the car's path jump
                    // aside: ahead of it and close to its line.
                    const float carSpeed = finiteVec(threat.velocity)
                                               ? length(threat.velocity)
                                               : 0.0F;
                    if (carSpeed < 4.0F) {
                        react = false;
                    } else {
                        const Vec2 carDir = normalized(threat.velocity);
                        const Vec2 toPed = sub(ped.pos, threat.pos);
                        const float ahead =
                            toPed.x * carDir.x + toPed.y * carDir.y;
                        const float side =
                            toPed.x * carDir.y - toPed.y * carDir.x;
                        // Reaction distance scales with car
                        // speed (~1.2 s time-to-arrival): a fixed
                        // 14 m radius at 16 m/s gave peds under
                        // 0.9 s to jump aside.
                        const float aheadLimit = std::min(
                            34.0F,
                            std::max(radius, carSpeed * 1.2F));
                        react = ahead > 0.0F && ahead < aheadLimit &&
                                std::abs(side) < 2.4F;
                        seconds = 1.6F;
                        // Jump PERPENDICULAR out of the path (plus
                        // a little forward), not away from the car
                        // along the road where it catches up. A
                        // ped dead-centre picks a side by phase.
                        const float sideSign =
                            std::abs(side) > 0.05F
                                ? (side > 0.0F ? 1.0F : -1.0F)
                                : (ped.phase > 2.0F ? 1.0F : -1.0F);
                        const Vec2 perpendicular{carDir.y * sideSign,
                                                 -carDir.x * sideSign};
                        fleeDirection =
                            add(perpendicular, scale(carDir, 0.35F));
                    }
                } else if (threat.kind == ThreatKind::Combat) {
                    // Inner ring always flees. Outer ring decides
                    // ONCE per cooldown: the caller re-sends the
                    // combat threat every frame of a fight, and
                    // re-rolling 35% per frame made the whole
                    // outer ring flee within a few frames instead
                    // of watching like the original crowd.
                    if (d <= radius * 0.55F) {
                        react = true;
                    } else if (d <= radius &&
                               ped.threatCooldown <= 0.0F) {
                        ped.threatCooldown = 2.5F;
                        react = rand01() < 0.35F;
                    } else {
                        react = false;
                    }
                    seconds = 3.2F;
                } else if (threat.kind == ThreatKind::Gunshot) {
                    seconds = 4.5F;
                } else if (threat.kind == ThreatKind::Bump) {
                    // Sprint bump is re-sent every frame Wei runs
                    // through the crowd; one stagger per cooldown
                    // instead of a flee/rejoin/flee loop.
                    react = d <= radius && ped.threatCooldown <= 0.0F;
                    if (react) {
                        ped.threatCooldown = 1.5F;
                    }
                    seconds = 0.9F;
                }
                if (react) {
                    enterFleeDir(ped, fleeDirection, seconds);
                }
            }
        }
    }

    // Separation budget goes to the NEAREST walkers first; spawn
    // order starved the peds around Wei whenever early-spawned
    // far peds consumed the whole budget.
    std::vector<int> steerOrder;
    {
        std::vector<std::pair<float, int>> byDistance;
        for (int i = 0; i < static_cast<int>(peds_.size()); ++i) {
            const Ped& ped = peds_[static_cast<std::size_t>(i)];
            if (ped.active) {
                const float d = dist(ped.pos, playerPos);
                if (d < 34.0F) {
                    byDistance.emplace_back(d, i);
                }
            }
        }
        std::sort(byDistance.begin(), byDistance.end());
        const int budget = std::min(
            config_.fullSteerBudget,
            static_cast<int>(byDistance.size()));
        steerOrder.reserve(static_cast<std::size_t>(budget));
        for (int i = 0; i < budget; ++i) {
            steerOrder.push_back(
                byDistance[static_cast<std::size_t>(i)].second);
        }
        std::sort(steerOrder.begin(), steerOrder.end());
    }
    std::size_t steerCursor = 0;
    for (int pedIndex = 0; pedIndex < static_cast<int>(peds_.size());
         ++pedIndex) {
        Ped& ped = peds_[static_cast<std::size_t>(pedIndex)];
        if (!ped.active) {
            continue;
        }
        ped.stateTime += dt;
        Vec2 velocity{0.0F, 0.0F};

        switch (ped.state) {
        case PedState::Idle:
            ped.speed = 0.0F;
            // Wei standing on top of a paused ped ends the pause
            // (step aside into the flow) instead of clipping
            // through a statue.
            if (dist(ped.pos, playerPos) < 1.2F ||
                ped.stateTime > 2.5F + ped.phase) {
                ped.state = PedState::Walk;
                ped.stateTime = 0.0F;
            }
            break;
        case PedState::Flee: {
            ++stats.fleeing;
            velocity = scale(ped.fleeDir, kFleeSpeed);
            ped.speed = kFleeSpeed;
            if (ped.stateTime >= 0.0F) {
                ped.state = PedState::Rejoin;
                ped.stateTime = 0.0F;
            }
            break;
        }
        case PedState::Rejoin: {
            // Head for the closest point on any nearby segment.
            float bestDist = 1e9F;
            int bestSeg = -1;
            float bestAlong = 0.0F;
            Vec2 bestPoint = ped.pos;
            for (std::size_t i = 0; i < segments_.size(); ++i) {
                const Segment& seg = segments_[i];
                const Vec2 ab = sub(seg.b, seg.a);
                const float len2 = ab.x * ab.x + ab.y * ab.y;
                const float t = std::clamp(
                    (sub(ped.pos, seg.a).x * ab.x +
                     sub(ped.pos, seg.a).y * ab.y) /
                        len2,
                    0.0F, 1.0F);
                const Vec2 point = add(seg.a, scale(ab, t));
                const float d = dist(ped.pos, point);
                // Rejoining a directed piece at its very end
                // despawns the ped a frame later (visible pop);
                // prefer a piece with room to walk.
                if (seg.directed &&
                    t * segmentLength_[i] >
                        segmentLength_[i] - 1.5F) {
                    continue;
                }
                if (d < bestDist) {
                    bestDist = d;
                    bestSeg = static_cast<int>(i);
                    bestAlong = t * segmentLength_[i];
                    bestPoint = point;
                }
            }
            if (bestSeg < 0) {
                // No segments right now (segment window swap):
                // wait in place instead of popping out in view;
                // far peds are recycled by despawnFar.
                ped.speed = 0.0F;
                break;
            }
            // Ground height follows the segment being rejoined,
            // never Wei's height (he may be on a roof/bridge).
            ped.z += (segments_[static_cast<std::size_t>(bestSeg)].z -
                      ped.z) *
                     std::min(1.0F, dt * 2.0F);
            if (bestDist < 0.45F) {
                const Segment& seg =
                    segments_[static_cast<std::size_t>(bestSeg)];
                const float segLen =
                    segmentLength_[static_cast<std::size_t>(bestSeg)];
                ped.segment = bestSeg;
                ped.along = bestAlong;
                ped.direction =
                    seg.directed ? 1 : (rand01() < 0.5F ? 1 : -1);
                // Restore flow lateral: rejoining at lateral 0
                // collapsed the whole crowd onto segment
                // centrelines after every segment-window swap.
                const float halfWidth =
                    std::max(0.2F, seg.width * 0.5F - 0.35F);
                ped.lateral = static_cast<float>(ped.direction) *
                              (0.25F + rand01() * 0.6F) * halfWidth;
                ped.walkSpeed = std::clamp(
                    ped.baseWalkSpeed * kindSpeedFactor(seg.kind),
                    0.7F, 2.2F);
                const Vec2 dir = scale(sub(seg.b, seg.a), 1.0F / segLen);
                const Vec2 walkDir =
                    scale(dir, static_cast<float>(ped.direction));
                ped.heading = std::atan2(walkDir.x, walkDir.y);
                ped.state = PedState::Walk;
                ped.stateTime = 0.0F;
            } else {
                // Walk back however far it is: despawning a lost
                // ped after 12 s popped him out in plain view.
                velocity = scale(normalized(sub(bestPoint, ped.pos)),
                                 kRejoinSpeed);
                ped.speed = kRejoinSpeed;
            }
            break;
        }
        case PedState::Walk: {
            if (ped.segment < 0 ||
                ped.segment >= static_cast<int>(segments_.size())) {
                ped.state = PedState::Rejoin;
                ped.stateTime = 0.0F;
                break;
            }
            const Segment& seg =
                segments_[static_cast<std::size_t>(ped.segment)];
            const float len =
                segmentLength_[static_cast<std::size_t>(ped.segment)];
            const Vec2 dir = scale(sub(seg.b, seg.a), 1.0F / len);
            const Vec2 walkDir =
                scale(dir, static_cast<float>(ped.direction));
            // Follow behaviour (technique): a ped close ahead
            // in the same flow caps this ped's speed instead of
            // being walked through -- the old constant speed
            // funnelled faster peds into slower ones and the
            // separation push could not undo the overlap.
            float effectiveSpeed = ped.walkSpeed;
            for (const Ped& other : peds_) {
                if (!other.active || &other == &ped ||
                    other.state != PedState::Walk) {
                    continue;
                }
                const Vec2 delta = sub(other.pos, ped.pos);
                const float ahead =
                    delta.x * walkDir.x + delta.y * walkDir.y;
                const float side =
                    std::abs(delta.x * walkDir.y -
                             delta.y * walkDir.x);
                if (ahead > 0.05F && ahead < 1.1F && side < 0.6F) {
                    const float factor = std::clamp(
                        (ahead - 0.45F) / 0.65F, 0.2F, 1.0F);
                    effectiveSpeed =
                        std::min(effectiveSpeed,
                                 ped.walkSpeed * factor);
                }
            }
            ped.along += static_cast<float>(ped.direction) *
                         effectiveSpeed * dt;
            ped.speed = effectiveSpeed;
            velocity = scale(walkDir, effectiveSpeed);
            // Occasional pause, more often in the market.
            const float pauseChance =
                (seg.kind == SegmentKind::Market ? 0.010F : 0.004F) * dt;
            if (rand01() < pauseChance) {
                ped.state = PedState::Idle;
                ped.stateTime = 0.0F;
                velocity = {0.0F, 0.0F};
                ped.speed = 0.0F;
                break;
            }
            if (ped.along < 0.0F || ped.along > len) {
                const Vec2 at = ped.along < 0.0F ? seg.a : seg.b;
                const int next = nextSegment(ped.segment, at, walkDir);
                if (next >= 0) {
                    const Segment& nextSeg =
                        segments_[static_cast<std::size_t>(next)];
                    const bool startAtA = dist(nextSeg.a, at) < 1.6F;
                    ped.segment = next;
                    ped.direction = startAtA ? 1 : -1;
                    ped.along = startAtA
                                    ? 0.0F
                                    : segmentLength_[static_cast<
                                          std::size_t>(next)];
                    const float halfWidth =
                        std::max(0.2F, nextSeg.width * 0.5F - 0.35F);
                    ped.lateral =
                        static_cast<float>(ped.direction) *
                        (0.25F + rand01() * 0.6F) * halfWidth;
                    ped.walkSpeed = std::clamp(
                        ped.baseWalkSpeed *
                            kindSpeedFactor(nextSeg.kind),
                        0.7F, 2.2F);
                } else if (seg.directed) {
                    // Original lane ends with no successor segment
                    // resident: leave the network instead of
                    // walking the lane backwards. The population
                    // top-up respawns inside the ring.
                    ped.active = false;
                    ped.segment = -1;
                    ped.speed = 0.0F;
                    break;
                } else {
                    // Dead end: turn around like a real pedestrian.
                    ped.direction = -ped.direction;
                    ped.along = std::clamp(ped.along, 0.0F, len);
                    ped.lateral = -ped.lateral;
                }
            }
            // Anchor to the segment centreline + lateral offset;
            // separation/player sidesteps are added below and
            // decay back because the anchor recomputes each step.
            const Segment& cur =
                segments_[static_cast<std::size_t>(ped.segment)];
            const float curLen =
                segmentLength_[static_cast<std::size_t>(ped.segment)];
            const Vec2 curDir = scale(sub(cur.b, cur.a), 1.0F / curLen);
            const Vec2 normal{-curDir.y, curDir.x};
            ped.pos = add(add(add(cur.a, scale(curDir, ped.along)),
                              scale(normal, ped.lateral)),
                          ped.steerOffset);
            ped.z = cur.z;
            break;
        }
        }

        if (ped.state == PedState::Flee ||
            ped.state == PedState::Rejoin) {
            ped.pos = add(ped.pos, scale(velocity, dt));
            // Height stays the ped's own ground (segment z from
            // before the panic / rejoin target z above). Lerping
            // to playerZ floated the crowd up to Wei whenever he
            // stood on a roof, bridge or stall.
            (void)playerZ;
        }

        // Separation + player avoidance (budgeted: nearest peds
        // first because peds_ order is spawn order, and far peds
        // only need the cheap segment anchor above).
        const bool steerThisPed =
            steerCursor < steerOrder.size() &&
            steerOrder[steerCursor] == pedIndex;
        if (steerThisPed) {
            ++steerCursor;
        }
        // Separation applies in every state (fleeing/rejoining
        // peds used to stack on the same escape line) and
        // accumulates into steerOffset for anchored walkers.
        ped.steerOffset =
            scale(ped.steerOffset, std::max(0.0F, 1.0F - dt * 1.5F));
        if (steerThisPed) {
            Vec2 push{0.0F, 0.0F};
            for (const Ped& other : peds_) {
                if (!other.active || &other == &ped) {
                    continue;
                }
                const Vec2 delta = sub(ped.pos, other.pos);
                const float d = length(delta);
                if (d > 1e-4F && d < kSeparationRadius) {
                    push = add(push, scale(delta, (kSeparationRadius - d) /
                                                      d * 0.55F));
                }
            }
            const Vec2 fromPlayer = sub(ped.pos, playerPos);
            const float playerDist = length(fromPlayer);
            const float playerSpeed = length(playerVelocity);
            if (playerDist > 1e-4F && playerDist < kPlayerAvoidRadius) {
                // Sidestep perpendicular when Wei runs at the ped,
                // step back when he just stands close.
                const Vec2 away = scale(fromPlayer, 1.0F / playerDist);
                const float strength =
                    (kPlayerAvoidRadius - playerDist) *
                    (playerSpeed > 2.5F ? 1.15F : 0.55F);
                push = add(push, scale(away, strength));
            }
            if (ped.state == PedState::Walk) {
                ped.steerOffset =
                    add(ped.steerOffset, scale(push, dt * 3.0F));
                const float offsetLen = length(ped.steerOffset);
                if (offsetLen > 1.2F) {
                    ped.steerOffset =
                        scale(ped.steerOffset, 1.2F / offsetLen);
                }
                ped.pos = add(ped.pos, scale(push, dt * 3.0F));
            } else {
                ped.pos = add(ped.pos, scale(push, dt * 3.0F));
            }
        }

        if (length(velocity) > 0.05F) {
            const float targetHeading =
                std::atan2(velocity.x, velocity.y);
            float diff = targetHeading - ped.heading;
            while (diff > 3.14159265F) diff -= 6.28318531F;
            while (diff < -3.14159265F) diff += 6.28318531F;
            ped.heading += diff * std::min(1.0F, dt * 7.0F);
        }
    }

    stats.active = activeCount();
    return stats;
}

} // namespace sdie::crowd

namespace {
sdie::crowd::Crowd& bridgeCrowd() {
    static sdie::crowd::Crowd crowd;
    return crowd;
}
} // namespace

extern "C" {

void sdie_crowd_reset(unsigned int seed, int maxPeds) {
    sdie::crowd::Config config;
    config.seed = seed;
    config.maxPeds = maxPeds;
    bridgeCrowd() = sdie::crowd::Crowd(config);
}

void sdie_crowd_configure(float densityPer100m,
                          float marketDensityBoost,
                          float minSpawnDistance) {
    bridgeCrowd().configure(densityPer100m, marketDensityBoost,
                            minSpawnDistance);
}

void sdie_crowd_begin_segments() {
    bridgeCrowd().beginSegmentReplace();
}

int sdie_crowd_add_segment(float ax, float ay, float bx, float by,
                           float z, float width, int kind) {
    sdie::crowd::Segment segment;
    segment.a = {ax, ay};
    segment.b = {bx, by};
    segment.z = z;
    segment.width = width;
    segment.kind = kind >= 0 && kind <= 3
                       ? static_cast<sdie::crowd::SegmentKind>(kind)
                       : sdie::crowd::SegmentKind::Sidewalk;
    return bridgeCrowd().addSegment(segment);
}

int sdie_crowd_add_segment_directed(float ax, float ay, float bx,
                                    float by, float z, float width,
                                    int kind) {
    sdie::crowd::Segment segment;
    segment.a = {ax, ay};
    segment.b = {bx, by};
    segment.z = z;
    segment.width = width;
    segment.kind = kind >= 0 && kind <= 3
                       ? static_cast<sdie::crowd::SegmentKind>(kind)
                       : sdie::crowd::SegmentKind::Sidewalk;
    segment.directed = true;
    return bridgeCrowd().addSegment(segment);
}

int sdie_crowd_step(float dt, float playerX, float playerY,
                    float playerZ, float playerVx, float playerVy,
                    const float* threats, int threatCount) {
    sdie::crowd::Threat parsed[16];
    int count = 0;
    if (threats != nullptr && threatCount > 0) {
        count = std::min(threatCount, 16);
        for (int i = 0; i < count; ++i) {
            const float* row = threats + i * 6;
            const int kind =
                std::isfinite(row[0]) ? static_cast<int>(row[0]) : -1;
            parsed[i].kind = kind >= 0 && kind <= 3
                                 ? static_cast<sdie::crowd::ThreatKind>(kind)
                                 : sdie::crowd::ThreatKind::Combat;
            parsed[i].pos = {row[1], row[2]};
            parsed[i].velocity = {row[3], row[4]};
            parsed[i].radius = row[5];
        }
    }
    const auto stats = bridgeCrowd().step(
        dt, {playerX, playerY}, playerZ, {playerVx, playerVy},
        count > 0 ? parsed : nullptr, static_cast<std::size_t>(count));
    return stats.active;
}

int sdie_crowd_get(int index, float* out) {
    if (out == nullptr || index < 0) {
        return 0;
    }
    int seen = 0;
    for (const sdie::crowd::Ped& ped : bridgeCrowd().peds()) {
        if (!ped.active) {
            continue;
        }
        if (seen++ != index) {
            continue;
        }
        out[0] = ped.pos.x;
        out[1] = ped.pos.y;
        out[2] = ped.z;
        out[3] = ped.heading;
        out[4] = ped.speed;
        out[5] = static_cast<float>(static_cast<int>(ped.state));
        out[6] = static_cast<float>(ped.setIndex);
        out[7] = static_cast<float>(ped.clipVariant);
        out[8] = ped.phase;
        return 1;
    }
    return 0;
}

int sdie_crowd_set_count() {
    std::size_t count = 0;
    sdie::crowd::npcSets(count);
    return static_cast<int>(count);
}

int sdie_crowd_set_body_entry(int setIndex) {
    std::size_t count = 0;
    const sdie::crowd::NpcSet* sets = sdie::crowd::npcSets(count);
    if (setIndex < 0 || static_cast<std::size_t>(setIndex) >= count) {
        return -1;
    }
    return sets[setIndex].bodyEntry;
}

int sdie_crowd_set_head_entry(int setIndex) {
    std::size_t count = 0;
    const sdie::crowd::NpcSet* sets = sdie::crowd::npcSets(count);
    if (setIndex < 0 || static_cast<std::size_t>(setIndex) >= count) {
        return -1;
    }
    return sets[setIndex].headEntry;
}

int sdie_crowd_set_female(int setIndex) {
    std::size_t count = 0;
    const sdie::crowd::NpcSet* sets = sdie::crowd::npcSets(count);
    if (setIndex < 0 || static_cast<std::size_t>(setIndex) >= count) {
        return -1;
    }
    return sets[setIndex].female ? 1 : 0;
}

} // extern "C"
