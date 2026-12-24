#include "sdie/Traffic.hpp"

#include <algorithm>
#include <cmath>

namespace sdie::traffic {
namespace {

float clampf(float v, float low, float high) {
    return std::min(high, std::max(low, v));
}

bool finite(float v) { return std::isfinite(v); }

float wrapAngle(float a) {
    while (a > 3.14159265f) a -= 6.28318531f;
    while (a < -3.14159265f) a += 6.28318531f;
    return a;
}

bool drivable(const road::Lane& lane) {
    return !lane.pedestrian && lane.speed > 0.0f &&
           finite(lane.speed) && lane.length > 0.0f;
}

} // namespace

Traffic::Traffic(Config config) : config_(config) {
    config_.maxVehicles = std::clamp(config_.maxVehicles, 0, 64);
    config_.spawnMinDistance =
        clampf(finite(config_.spawnMinDistance)
                   ? config_.spawnMinDistance
                   : 85.0f,
               10.0f, 400.0f);
    config_.spawnMaxDistance = clampf(
        finite(config_.spawnMaxDistance) ? config_.spawnMaxDistance
                                         : 170.0f,
        config_.spawnMinDistance + 5.0f, 600.0f);
    config_.despawnDistance = clampf(
        finite(config_.despawnDistance) ? config_.despawnDistance
                                        : 215.0f,
        config_.spawnMaxDistance + 5.0f, 900.0f);
    config_.minGap = clampf(
        finite(config_.minGap) ? config_.minGap : 2.2f, 0.5f, 10.0f);
    config_.headwaySeconds = clampf(
        finite(config_.headwaySeconds) ? config_.headwaySeconds : 0.9f,
        0.0f, 3.0f);
    config_.stopGap = clampf(
        finite(config_.stopGap) ? config_.stopGap : 1.2f, 0.2f, 10.0f);
    config_.corridorMargin = clampf(
        finite(config_.corridorMargin) ? config_.corridorMargin : 0.25f,
        0.0f, 2.0f);
}

void Traffic::reset() {
    vehicles_.clear();
    nextId_ = 0;
    spawnSequence_ = 0;
}

int Traffic::activeCount() const {
    int count = 0;
    for (const Vehicle& v : vehicles_) {
        if (v.active) ++count;
    }
    return count;
}

int Traffic::chooseSuccessor(const road::Network& net,
                             const Vehicle& vehicle) const {
    // Deterministic choice among the original topology edges:
    // same vehicle at the same route step always turns the same
    // way; no randomness, no geometry guessing.
    const int seed = vehicle.id * 1000003 + vehicle.routeStep * 97 + 1;
    return road::pickSuccessor(net, vehicle.lane, seed, false);
}

bool Traffic::addVehicle(const road::Network& net, int lane,
                         float dist, float speed,
                         const std::string& name,
                         const vehicle::HandlingSource& handling,
                         float length, float width) {
    if (lane < 0 || lane >= static_cast<int>(net.lanes.size()) ||
        !finite(dist) || !finite(speed) || length <= 0.0f ||
        width <= 0.0f) {
        return false;
    }
    const road::Lane& laneRef = net.lanes[static_cast<std::size_t>(lane)];
    if (!drivable(laneRef)) return false;
    Vehicle v;
    v.id = nextId_++;
    v.lane = lane;
    v.dist = clampf(dist, 0.0f, laneRef.length);
    v.speed = std::max(0.0f, speed);
    v.active = true;
    v.name = name;
    v.handling = handling;
    v.hasHandling = true;
    v.length = length;
    v.width = width;
    v.nextLane = chooseSuccessor(net, v);
    road::sampleLane(net, v.lane, v.dist, v.pos, v.heading);
    vehicles_.push_back(std::move(v));
    return true;
}

void Traffic::spawnStep(const road::Network& net,
                        const vehicledata::Database& db,
                        float playerX, float playerY,
                        float footprintLength, float footprintWidth) {
    if (activeCount() >= config_.maxVehicles ||
        spawnSetName_.empty() || footprintLength <= 0.0f ||
        footprintWidth <= 0.0f) {
        return;
    }
    const vehicledata::PropertySet* spawnSet =
        db.byName(spawnSetName_);
    if (spawnSet == nullptr || spawnSet->spawnEntries.empty()) {
        return; // unknown set: inert, no substitute composition
    }
    // Deterministic candidate scan over original drivable
    // segment lanes whose spline passes through the spawn ring.
    // One vehicle per lane per step, headway against existing
    // vehicles on the lane, angular-sector spread so the fleet
    // does not cluster on one street. Placement is a technical
    // streaming rule (outside render range), not original data.
    struct Candidate {
        int lane;
        float dist;
        float playerDist;
        int sector;
        float score;
    };
    std::vector<Candidate> candidates;
    const float ideal =
        (config_.spawnMinDistance + config_.spawnMaxDistance) * 0.5f;
    bool sectorUsed[8] = {};
    for (const Vehicle& v : vehicles_) {
        if (!v.active) continue;
        const float angle =
            std::atan2(v.pos.x - playerX, v.pos.y - playerY);
        int sector = static_cast<int>(
            (angle + 3.14159265f) / 6.28318531f * 8.0f);
        sectorUsed[std::clamp(sector, 0, 7)] = true;
    }
    for (int laneId = 0;
         laneId < static_cast<int>(net.lanes.size()); ++laneId) {
        const road::Lane& lane =
            net.lanes[static_cast<std::size_t>(laneId)];
        if (!drivable(lane) || lane.intersection) continue;
        if (playerX < lane.bbox[0] - config_.spawnMaxDistance ||
            playerX > lane.bbox[2] + config_.spawnMaxDistance ||
            playerY < lane.bbox[1] - config_.spawnMaxDistance ||
            playerY > lane.bbox[3] + config_.spawnMaxDistance) {
            continue;
        }
        float lateral = 0.0f;
        float along = 0.0f;
        if (!road::laneClosest(net, laneId, playerX, playerY, lateral,
                               along) ||
            lateral > config_.spawnMaxDistance) {
            continue;
        }
        // Scan arc positions around the closest point; the
        // spawn point must sit inside the ring in Euclidean
        // distance (the old code offset along the lane blindly
        // and could pop in beside Wei on a looping lane).
        const float from =
            std::max(0.0f, along - config_.spawnMaxDistance);
        const float to =
            std::min(lane.length, along + config_.spawnMaxDistance);
        for (float dist = from; dist <= to; dist += 5.0f) {
            if (lane.length - dist < 15.0f) continue;
            road::Vec3f pos;
            float heading = 0.0f;
            if (!road::sampleLane(net, laneId, dist, pos, heading)) {
                continue;
            }
            const float playerDist =
                std::hypot(pos.x - playerX, pos.y - playerY);
            if (playerDist < config_.spawnMinDistance ||
                playerDist > config_.spawnMaxDistance) {
                continue;
            }
            bool blocked = false;
            for (const Vehicle& v : vehicles_) {
                if (!v.active || v.lane != laneId) continue;
                const float gap = std::abs(v.dist - dist) -
                                  (v.length + footprintLength) * 0.5f;
                if (gap < config_.minGap + v.speed) {
                    blocked = true;
                    break;
                }
            }
            if (blocked) continue;
            const float angle =
                std::atan2(pos.x - playerX, pos.y - playerY);
            int sector = static_cast<int>(
                (angle + 3.14159265f) / 6.28318531f * 8.0f);
            sector = std::clamp(sector, 0, 7);
            Candidate candidate;
            candidate.lane = laneId;
            candidate.dist = dist;
            candidate.playerDist = playerDist;
            candidate.sector = sector;
            candidate.score = std::abs(playerDist - ideal) +
                              (sectorUsed[sector] ? 40.0f : 0.0f);
            candidates.push_back(candidate);
            break; // first ring point per lane is enough
        }
    }
    std::sort(candidates.begin(), candidates.end(),
              [](const Candidate& a, const Candidate& b) {
                  if (a.score != b.score) return a.score < b.score;
                  if (a.lane != b.lane) return a.lane < b.lane;
                  return a.dist < b.dist;
              });
    for (const Candidate& candidate : candidates) {
        if (activeCount() >= config_.maxVehicles) break;
        bool laneUsed = false;
        for (const Vehicle& v : vehicles_) {
            if (v.active && v.lane == candidate.lane) {
                laneUsed = true;
                break;
            }
        }
        if (laneUsed) continue;
        const vehicledata::SpawnEntry* entry =
            vehicledata::pickSpawnEntry(*spawnSet, spawnSequence_);
        if (entry == nullptr) return;
        ++spawnSequence_;
        // Convert identity -> AI handling through the original
        // references. A vehicle without converted handling is
        // not spawned with invented values.
        const vehicledata::PropertySet* physical =
            db.byHash(entry->vehicleHash);
        if (physical == nullptr) continue;
        const vehicledata::PropertySet* properties = nullptr;
        if (physical->aiPropertiesHash != 0) {
            properties = db.byHash(physical->aiPropertiesHash);
        }
        if (properties == nullptr &&
            physical->playerPropertiesHash != 0) {
            properties = db.byHash(physical->playerPropertiesHash);
        }
        vehicle::HandlingSource handling{};
        if (properties == nullptr ||
            !vehicledata::handlingFromValues(properties->values,
                                             handling)) {
            continue;
        }
        const road::Lane& lane =
            net.lanes[static_cast<std::size_t>(candidate.lane)];
        const float topSpeed = handling.topSpeedKmh / 3.6f;
        Vehicle v;
        v.id = nextId_++;
        v.lane = candidate.lane;
        v.dist = candidate.dist;
        v.speed = std::min(lane.speed, topSpeed);
        v.active = true;
        v.name = physical->name;
        v.propertiesName = properties->name;
        v.handling = handling;
        v.hasHandling = true;
        v.length = footprintLength;
        v.width = footprintWidth;
        v.nextLane = chooseSuccessor(net, v);
        road::sampleLane(net, v.lane, v.dist, v.pos, v.heading);
        vehicles_.push_back(std::move(v));
    }
}

void Traffic::step(const road::Network* net,
                   const vehicledata::Database* db, float dt,
                   float playerX, float playerY,
                   const Obstacle* obstacles,
                   std::size_t obstacleCount, float footprintLength,
                   float footprintWidth) {
    if (net == nullptr || db == nullptr || !finite(dt) || dt <= 0.0f ||
        !finite(playerX) || !finite(playerY)) {
        // No original data resident: inert. Existing vehicles
        // are dropped rather than driven on invented lanes.
        vehicles_.clear();
        return;
    }
    dt = std::min(dt, 0.05f);
    // Cull far/invalid vehicles before spawning so a teleport
    // refills the ring in the same step instead of leaving the
    // streets empty for a frame (and the lane-blocked check in
    // spawnStep sees only vehicles that will actually stay).
    for (Vehicle& v : vehicles_) {
        if (!v.active) continue;
        if (v.lane < 0 ||
            v.lane >= static_cast<int>(net->lanes.size()) ||
            !road::sampleLane(*net, v.lane, v.dist, v.pos, v.heading) ||
            std::hypot(v.pos.x - playerX, v.pos.y - playerY) >
                config_.despawnDistance) {
            v.active = false;
        }
    }
    vehicles_.erase(
        std::remove_if(vehicles_.begin(), vehicles_.end(),
                       [](const Vehicle& v) { return !v.active; }),
        vehicles_.end());
    spawnStep(*net, *db, playerX, playerY, footprintLength,
              footprintWidth);

    // Snapshot for following: all decisions use start-of-step
    // positions/speeds so the fleet cannot merge through each
    // other within one step.
    const std::vector<Vehicle> snapshot = vehicles_;

    for (Vehicle& v : vehicles_) {
        if (!v.active) continue;
        if (v.lane < 0 ||
            v.lane >= static_cast<int>(net->lanes.size())) {
            v.active = false;
            continue;
        }
        const road::Lane& lane =
            net->lanes[static_cast<std::size_t>(v.lane)];
        if (!drivable(lane) || !v.hasHandling) {
            v.active = false; // never drive a pedestrian lane
            continue;
        }
        road::sampleLane(*net, v.lane, v.dist, v.pos, v.heading);
        const float playerDist =
            std::hypot(v.pos.x - playerX, v.pos.y - playerY);
        if (playerDist > config_.despawnDistance) {
            v.active = false;
            continue;
        }

        const vehicle::Params params =
            vehicle::paramsForHandling(v.handling);
        // Target: original segment limit, converted vehicle top
        // speed, and curve speed from the lane geometry ahead
        // (lateral acceleration bounded by tyre friction:
        // a = mu * g, mu from the converted property set).
        float target = std::min(lane.speed, params.topSpeed);
        {
            const float lookahead =
                clampf(v.speed * 1.2f, 6.0f, 25.0f);
            float aheadDist = v.dist + lookahead;
            int aheadLane = v.lane;
            if (aheadDist > lane.length && v.nextLane >= 0 &&
                v.nextLane < static_cast<int>(net->lanes.size())) {
                aheadDist -= lane.length;
                aheadLane = v.nextLane;
            }
            if (aheadLane == v.lane) {
                aheadDist = std::min(aheadDist, lane.length);
            }
            road::Vec3f aheadPos;
            float aheadHeading = v.heading;
            if (road::sampleLane(*net, aheadLane, aheadDist, aheadPos,
                                 aheadHeading)) {
                const float turn =
                    std::abs(wrapAngle(aheadHeading - v.heading));
                const float curvature = turn / lookahead;
                if (curvature > 1e-4f) {
                    const float lateralAccel =
                        v.handling.tyreFriction * 9.81f;
                    target = std::min(
                        target, std::sqrt(lateralAccel / curvature));
                }
            }
        }

        // Leader: same lane ahead, or in the chosen successor
        // lane (queue across a junction). Gap is bumper to
        // bumper along the route.
        float leaderGap = 1e9f;
        float leaderSpeed = 0.0f;
        for (const Vehicle& other : snapshot) {
            if (!other.active || other.id == v.id) continue;
            float gap = 1e9f;
            if (other.lane == v.lane && other.dist > v.dist) {
                gap = (other.dist - other.length * 0.5f) -
                      (v.dist + v.length * 0.5f);
            } else if (v.nextLane >= 0 && other.lane == v.nextLane) {
                gap = (lane.length - (v.dist + v.length * 0.5f)) +
                      (other.dist - other.length * 0.5f);
            }
            if (gap < leaderGap) {
                leaderGap = gap;
                leaderSpeed = other.speed;
            }
        }

        // Obstacles ahead in the lane corridor (Wei, NPCs,
        // player's car): brake to a stop before them. The car
        // never pushes a pedestrian aside and never drives
        // through the player's car.
        const float forwardX = std::sin(v.heading);
        const float forwardY = std::cos(v.heading);
        const float rightX = forwardY;
        const float rightY = -forwardX;
        float obstacleAhead = 1e9f;
        float obstacleForwardSpeed = 0.0f;
        for (std::size_t i = 0; i < obstacleCount; ++i) {
            const Obstacle& obstacle = obstacles[i];
            if (!finite(obstacle.x) || !finite(obstacle.y)) continue;
            const float relX = obstacle.x - v.pos.x;
            const float relY = obstacle.y - v.pos.y;
            const float along = relX * forwardX + relY * forwardY;
            const float lateral = relX * rightX + relY * rightY;
            float extentAlong = obstacle.radius;
            float extentLateral = obstacle.radius;
            if (obstacle.kind == ObstacleKind::Vehicle) {
                const float cosDiff =
                    std::abs(std::cos(obstacle.heading - v.heading));
                const float sinDiff =
                    std::abs(std::sin(obstacle.heading - v.heading));
                extentAlong = cosDiff * obstacle.halfLength +
                              sinDiff * obstacle.halfWidth;
                extentLateral = sinDiff * obstacle.halfLength +
                                cosDiff * obstacle.halfWidth;
            }
            const float ahead = along - v.length * 0.5f - extentAlong;
            if (ahead < -v.length) continue; // behind us
            // Predicted lateral offset when we would reach the
            // obstacle (pedestrian crossing into the lane).
            const float obstacleRightSpeed =
                obstacle.vx * rightX + obstacle.vy * rightY;
            float predictedLateral = lateral;
            if (v.speed > 1.0f && ahead > 0.0f) {
                const float reachTime = ahead / v.speed;
                if (reachTime < 2.5f) {
                    predictedLateral =
                        lateral + obstacleRightSpeed * reachTime;
                }
            }
            const float corridor = v.width * 0.5f + extentLateral +
                                   config_.corridorMargin;
            if (std::abs(lateral) > corridor &&
                std::abs(predictedLateral) > corridor) {
                continue;
            }
            if (ahead < obstacleAhead) {
                obstacleAhead = ahead;
                obstacleForwardSpeed =
                    obstacle.vx * forwardX + obstacle.vy * forwardY;
            }
        }

        // Longitudinal control bounded by converted handling:
        // acceleration from the power-derived engine accel,
        // braking from the brake-torque-derived decel. The
        // fractions are this runtime's driver model (original
        // AI driver data is not decoded), the limits are not.
        const float comfortAccel = params.engineAccel * 0.45f;
        const float comfortBrake = params.brakeDecel * 0.6f;
        const float emergencyBrake = params.brakeDecel;
        float accel;
        if (target > 0.1f) {
            const float ratio = clampf(v.speed / target, 0.0f, 1.5f);
            accel = comfortAccel * (1.0f - ratio * ratio * ratio * ratio);
        } else {
            accel = -comfortBrake;
        }
        if (leaderGap < 1e8f) {
            const float desiredGap =
                config_.minGap + v.speed * config_.headwaySeconds +
                std::max(0.0f, v.speed * (v.speed - leaderSpeed) /
                                   (2.0f * std::sqrt(comfortAccel *
                                                     comfortBrake)));
            const float followAccel =
                comfortAccel *
                (1.0f - (desiredGap / std::max(leaderGap, 0.1f)) *
                            (desiredGap / std::max(leaderGap, 0.1f)));
            accel = std::min(accel, followAccel);
        }
        v.stoppedForObstacle = false;
        if (obstacleAhead < 1e8f) {
            const float closing = v.speed - obstacleForwardSpeed;
            if (obstacleAhead <= config_.stopGap && closing > -0.1f) {
                accel = -emergencyBrake;
                v.stoppedForObstacle = v.speed < 0.5f;
            } else if (closing > 0.0f) {
                const float stopSpeed = obstacleForwardSpeed +
                    std::sqrt(2.0f * comfortBrake *
                              std::max(0.0f, obstacleAhead -
                                                 config_.stopGap));
                if (v.speed > stopSpeed) {
                    accel = std::min(
                        accel, (stopSpeed - v.speed) / dt);
                }
            }
        }
        accel = clampf(accel, -emergencyBrake, comfortAccel);
        v.targetSpeed = target;
        float newSpeed = std::max(0.0f, v.speed + accel * dt);
        float travel = newSpeed * dt;
        // Hard clamps: never overlap the leader or enter the
        // obstacle, whatever the control law asked for.
        if (leaderGap < 1e8f) {
            const float allowed = std::max(
                0.0f, leaderGap - config_.minGap * 0.5f +
                          leaderSpeed * dt);
            travel = std::min(travel, allowed);
        }
        if (obstacleAhead < 1e8f) {
            const float allowed = std::max(
                0.0f, obstacleAhead - config_.stopGap * 0.5f +
                          std::max(0.0f, obstacleForwardSpeed) * dt);
            travel = std::min(travel, allowed);
            if (travel <= 0.0001f && obstacleAhead <=
                                           config_.stopGap + 0.5f) {
                v.stoppedForObstacle = true;
            }
        }
        newSpeed = dt > 0.0f ? travel / dt : 0.0f;
        v.speed = newSpeed;
        v.dist += travel;

        // Lane transitions along the original topology; the
        // overshoot carries into the successor (the old code
        // reset dist to 0 and lost it every junction).
        for (int hops = 0; hops < 4; ++hops) {
            const road::Lane& current =
                net->lanes[static_cast<std::size_t>(v.lane)];
            if (v.dist < current.length) break;
            const float overflow = v.dist - current.length;
            if (v.nextLane < 0 ||
                v.nextLane >= static_cast<int>(net->lanes.size()) ||
                !drivable(net->lanes[static_cast<std::size_t>(
                    v.nextLane)])) {
                v.active = false; // route ends: despawn
                break;
            }
            v.lane = v.nextLane;
            v.dist = overflow;
            ++v.routeStep;
            v.nextLane = chooseSuccessor(*net, v);
        }
        if (v.active) {
            road::sampleLane(*net, v.lane, v.dist, v.pos, v.heading);
        }
    }
    vehicles_.erase(
        std::remove_if(vehicles_.begin(), vehicles_.end(),
                       [](const Vehicle& v) { return !v.active; }),
        vehicles_.end());
}

} // namespace sdie::traffic

namespace {
sdie::traffic::Traffic gTraffic;
} // namespace

extern "C" void sdie_traffic_reset(int maxVehicles) {
    sdie::traffic::Config config;
    config.maxVehicles = maxVehicles;
    const std::string spawnSet = ""; // caller re-sets after reset
    gTraffic = sdie::traffic::Traffic(config);
    gTraffic.setSpawnSetName(spawnSet);
}

extern "C" void sdie_traffic_set_spawnset(const char* name) {
    gTraffic.setSpawnSetName(name != nullptr ? name : "");
}

extern "C" int sdie_traffic_step(float dt, float playerX,
                                 float playerY,
                                 const float* obstacles,
                                 int obstacleCount,
                                 float footprintLength,
                                 float footprintWidth) {
    std::vector<sdie::traffic::Obstacle> parsed;
    if (obstacles != nullptr && obstacleCount > 0) {
        parsed.reserve(static_cast<std::size_t>(obstacleCount));
        for (int i = 0; i < obstacleCount; ++i) {
            const float* o = obstacles + 9 * i;
            sdie::traffic::Obstacle obstacle;
            obstacle.x = o[0];
            obstacle.y = o[1];
            obstacle.vx = o[2];
            obstacle.vy = o[3];
            obstacle.radius = o[4];
            obstacle.halfLength = o[5];
            obstacle.halfWidth = o[6];
            obstacle.heading = o[7];
            obstacle.kind = o[8] > 0.5f
                                ? sdie::traffic::ObstacleKind::Vehicle
                                : sdie::traffic::ObstacleKind::Pedestrian;
            parsed.push_back(obstacle);
        }
    }
    gTraffic.step(sdie::road::loadedNetwork(),
                  sdie::vehicledata::loadedDatabase(), dt, playerX,
                  playerY, parsed.data(), parsed.size(),
                  footprintLength, footprintWidth);
    return gTraffic.activeCount();
}

extern "C" int sdie_traffic_get(int index, float* out) {
    if (out == nullptr || index < 0 ||
        index >= static_cast<int>(gTraffic.vehicles().size())) {
        return 0;
    }
    const sdie::traffic::Vehicle& v =
        gTraffic.vehicles()[static_cast<std::size_t>(index)];
    out[0] = v.pos.x;
    out[1] = v.pos.y;
    out[2] = v.pos.z;
    out[3] = v.heading;
    out[4] = v.speed;
    out[5] = v.stoppedForObstacle ? 1.0f : 0.0f;
    out[6] = static_cast<float>(v.lane);
    out[7] = v.dist;
    return 1;
}
