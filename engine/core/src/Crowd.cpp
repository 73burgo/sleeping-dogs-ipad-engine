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

// Closest distance from a point to a segment (long sidewalk
// segments cross the spawn ring even when both ends are outside).
float segmentDistance(Vec2 point, Vec2 a, Vec2 b) {
    const Vec2 ab = sub(b, a);
    const float len2 = ab.x * ab.x + ab.y * ab.y;
    const float t = len2 > 0.0F
                        ? std::clamp((sub(point, a).x * ab.x +
                                      sub(point, a).y * ab.y) /
                                         len2,
                                     0.0F, 1.0F)
                        : 0.0F;
    return dist(point, add(a, scale(ab, t)));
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
    config_.spawnRadius = std::clamp(config_.spawnRadius, 10.0F, 120.0F);
    config_.minSpawnDistance =
        std::clamp(config_.minSpawnDistance, 4.0F, config_.spawnRadius);
    config_.despawnRadius =
        std::max(config_.despawnRadius, config_.spawnRadius + 5.0F);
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
    for (Ped& ped : peds_) {
        ped.active = false;
        ped.segment = -1;
    }
}

void Crowd::beginSegmentReplace() {
    segments_.clear();
    segmentLength_.clear();
    for (Ped& ped : peds_) {
        if (!ped.active) {
            continue;
        }
        ped.segment = -1;
        if (ped.state == PedState::Walk ||
            ped.state == PedState::Idle) {
            // Rejoin picks the closest replacement segment on the
            // next step; fleeing peds finish their panic first.
            ped.state = PedState::Rejoin;
            ped.stateTime = 0.0F;
            ped.speed = 0.0F;
        }
    }
}

void Crowd::configure(float densityPer100m, float marketDensityBoost,
                      float minSpawnDistance) {
    config_.densityPer100m = std::clamp(densityPer100m, 0.0F, 30.0F);
    config_.marketDensityBoost =
        std::clamp(marketDensityBoost, 1.0F, 6.0F);
    config_.minSpawnDistance =
        std::clamp(minSpawnDistance, 4.0F, config_.spawnRadius);
}

int Crowd::addSegment(const Segment& segment) {
    const float len = dist(segment.a, segment.b);
    if (len < 1.0F) {
        return -1;
    }
    Segment copy = segment;
    copy.width = std::clamp(copy.width, 0.8F, 12.0F);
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
        const Vec2 mid = scale(add(seg.a, seg.b), 0.5F);
        // Segments partly inside the spawn ring contribute; a long
        // segment whose midpoint is outside still feeds the ring.
        const float nearest = segmentDistance(playerPos, seg.a, seg.b);
        if (nearest > config_.spawnRadius &&
            dist(mid, playerPos) > config_.spawnRadius) {
            continue;
        }
        weightedLength += segmentLength_[i] *
                          kindDensity(seg.kind, config_.marketDensityBoost);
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
    for (int attempt = 0; attempt < 24; ++attempt) {
        float totalWeight = 0.0F;
        for (std::size_t i = 0; i < segments_.size(); ++i) {
            const Segment& seg = segments_[i];
            const float nearest =
                segmentDistance(playerPos, seg.a, seg.b);
            if (nearest > config_.spawnRadius) {
                continue;
            }
            totalWeight += segmentLength_[i] *
                           kindDensity(seg.kind,
                                       config_.marketDensityBoost);
        }
        if (totalWeight <= 0.0F) {
            return false;
        }
        float pick = rand01() * totalWeight;
        std::size_t chosen = segments_.size();
        for (std::size_t i = 0; i < segments_.size(); ++i) {
            const Segment& seg = segments_[i];
            const float nearest =
                segmentDistance(playerPos, seg.a, seg.b);
            if (nearest > config_.spawnRadius) {
                continue;
            }
            pick -= segmentLength_[i] *
                    kindDensity(seg.kind, config_.marketDensityBoost);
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
        const Vec2 pos = add(seg.a, scale(dir, along));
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
        ped.direction = rand01() < 0.5F ? 1 : -1;
        // Right-hand flow: lateral offset sign follows direction.
        const float halfWidth = std::max(0.2F, seg.width * 0.5F - 0.35F);
        ped.lateral = static_cast<float>(ped.direction) *
                      (0.25F + rand01() * 0.6F) * halfWidth;
        ped.pos = pos;
        ped.z = seg.z;
        ped.walkSpeed = (1.05F + rand01() * 0.65F) *
                        kindSpeedFactor(seg.kind);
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
        const Vec2 dir = normalized(atA ? sub(seg.b, seg.a)
                                        : sub(seg.a, seg.b));
        const float straight =
            dir.x * headingDir.x + dir.y * headingDir.y; // -1..1
        const float score = (straight + 1.4F) * (0.55F + rand01() * 0.7F) *
                            kindDensity(seg.kind,
                                        config_.marketDensityBoost);
        if (score > bestScore) {
            bestScore = score;
            best = static_cast<int>(i);
        }
    }
    return best;
}

void Crowd::enterFlee(Ped& ped, Vec2 awayFrom, float seconds) {
    ped.state = PedState::Flee;
    ped.stateTime = -seconds; // counts up to 0 = calm down
    ped.fleeDir = normalized(sub(ped.pos, awayFrom));
    ped.segment = -1;
}

StepStats Crowd::step(float dt, Vec2 playerPos, float playerZ,
                      Vec2 playerVelocity, const Threat* threats,
                      std::size_t threatCount) {
    StepStats stats;
    if (dt <= 0.0F) {
        stats.active = activeCount();
        return stats;
    }
    dt = std::min(dt, 0.1F); // tab-switch / hitch guard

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
                if (threat.kind == ThreatKind::Vehicle) {
                    // Only peds actually in the car's path jump
                    // aside: ahead of it and close to its line.
                    const float carSpeed = length(threat.velocity);
                    if (carSpeed < 4.0F) {
                        react = false;
                    } else {
                        const Vec2 carDir = normalized(threat.velocity);
                        const Vec2 toPed = sub(ped.pos, threat.pos);
                        const float ahead =
                            toPed.x * carDir.x + toPed.y * carDir.y;
                        const float side = std::abs(
                            toPed.x * carDir.y - toPed.y * carDir.x);
                        react = ahead > 0.0F && ahead < radius &&
                                side < 2.4F;
                        seconds = 1.6F;
                    }
                } else if (threat.kind == ThreatKind::Combat) {
                    // Outer ring only flees sometimes; the rest
                    // keep walking (original crowd watches fights).
                    react = d <= radius * 0.55F ||
                            (d <= radius && rand01() < 0.35F);
                    seconds = 3.2F;
                } else if (threat.kind == ThreatKind::Gunshot) {
                    seconds = 4.5F;
                } else if (threat.kind == ThreatKind::Bump) {
                    seconds = 0.9F;
                }
                if (react) {
                    enterFlee(ped, threat.pos, seconds);
                }
            }
        }
    }

    int steerBudget = config_.fullSteerBudget;
    for (Ped& ped : peds_) {
        if (!ped.active) {
            continue;
        }
        ped.stateTime += dt;
        Vec2 velocity{0.0F, 0.0F};

        switch (ped.state) {
        case PedState::Idle:
            ped.speed = 0.0F;
            if (ped.stateTime > 2.5F + ped.phase) {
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
                if (d < bestDist) {
                    bestDist = d;
                    bestSeg = static_cast<int>(i);
                    bestAlong = t * segmentLength_[i];
                    bestPoint = point;
                }
            }
            if (bestSeg < 0 || ped.stateTime > 12.0F) {
                ped.active = false; // lost ped: recycle via spawner
                ped.segment = -1;
                ++stats.despawned;
                continue;
            }
            if (bestDist < 0.45F) {
                ped.segment = bestSeg;
                ped.along = bestAlong;
                ped.direction = rand01() < 0.5F ? 1 : -1;
                ped.lateral = 0.0F;
                ped.state = PedState::Walk;
                ped.stateTime = 0.0F;
            } else {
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
            ped.along += static_cast<float>(ped.direction) *
                         ped.walkSpeed * dt;
            ped.speed = ped.walkSpeed;
            velocity = scale(walkDir, ped.walkSpeed);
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
                    ped.walkSpeed =
                        std::clamp(ped.walkSpeed, 0.9F, 1.9F) *
                        kindSpeedFactor(nextSeg.kind) /
                        kindSpeedFactor(seg.kind);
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
            ped.pos = add(add(cur.a, scale(curDir, ped.along)),
                          scale(normal, ped.lateral));
            ped.z = cur.z;
            break;
        }
        }

        if (ped.state == PedState::Flee ||
            ped.state == PedState::Rejoin) {
            ped.pos = add(ped.pos, scale(velocity, dt));
            ped.z += (playerZ - ped.z) * std::min(1.0F, dt * 2.0F);
        }

        // Separation + player avoidance (budgeted: nearest peds
        // first because peds_ order is spawn order, and far peds
        // only need the cheap segment anchor above).
        if (ped.state == PedState::Walk && steerBudget > 0 &&
            dist(ped.pos, playerPos) < 34.0F) {
            --steerBudget;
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
            ped.pos = add(ped.pos, scale(push, dt * 3.0F));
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

int sdie_crowd_step(float dt, float playerX, float playerY,
                    float playerZ, float playerVx, float playerVy,
                    const float* threats, int threatCount) {
    sdie::crowd::Threat parsed[16];
    int count = 0;
    if (threats != nullptr && threatCount > 0) {
        count = std::min(threatCount, 16);
        for (int i = 0; i < count; ++i) {
            const float* row = threats + i * 6;
            const int kind = static_cast<int>(row[0]);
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
