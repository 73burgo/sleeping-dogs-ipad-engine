// FINAL RESET Vehicle/Traffic: converter (Global.big entry 421
// property sets) + traffic on original RoadNetwork lanes.
// Synthetic payload/network only; real-entry counts (4,821 sets,
// 165 vehicle properties, 46 spawnsets/316 entries/26 specials,
// 342 physical vehicles) are verified offline against the
// user's files, never from committed assets.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "sdie/RoadNetwork.hpp"
#include "sdie/Traffic.hpp"
#include "sdie/VehicleData.hpp"
#include "sdie/VehiclePhysics.hpp"

namespace {
int failures = 0;
void check(bool ok, const char* name) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", name);
    if (!ok) ++failures;
}
bool near(float a, float b, float eps = 0.01F) {
    return std::fabs(a - b) <= eps;
}

// --- Synthetic entry-421 payload builder (chunk format as
// verified on the real entry). ---
struct PayloadBuilder {
    std::vector<std::uint8_t> bytes;
    void word(std::size_t at, std::uint32_t v) {
        std::memcpy(bytes.data() + at, &v, 4);
    }
    void wordF(std::size_t at, float v) {
        std::memcpy(bytes.data() + at, &v, 4);
    }
    // Append one property-set chunk; returns its offset.
    std::size_t chunk(const std::string& name, std::uint32_t hash,
                      std::size_t total) {
        const std::size_t off = bytes.size();
        bytes.resize(off + total, 0);
        word(off, 0x5B9BF81EU);
        word(off + 4, static_cast<std::uint32_t>(total - 16));
        word(off + 8, static_cast<std::uint32_t>(total - 16));
        word(off + 28, hash);
        std::memcpy(bytes.data() + off + 44, name.data(),
                    std::min<std::size_t>(name.size(), 32));
        word(off + 80, 1);
        word(off + 84, 36);
        return off;
    }
};

std::vector<std::uint8_t> syntheticPayload() {
    PayloadBuilder b;
    // AI car properties with a 528-byte value array.
    const std::size_t ai = b.chunk("Vehicles-AI_TestProperties",
                                   0xA1, 816);
    b.word(ai + 88, 56);
    b.word(ai + 144, 4);
    b.word(ai + 148, 528);
    auto setField = [&](int index, float v) {
        b.wordF(ai + 152 + 4 * index, v);
    };
    setField(0, 2000.0F);   // mass
    setField(3, 90.0F);     // top speed km/h -> 25 m/s
    setField(15, 85.0F);    // power index
    setField(20, 240.0F);   // torque
    setField(58, 1.65F);
    setField(59, 1.55F);
    setField(66, 0.40F);
    setField(68, 0.46F);
    setField(105, 20500.0F);
    setField(106, 20500.0F);
    setField(111, 1.15F);
    // Physical vehicle referencing the AI set + mesh string.
    const std::size_t phys =
        b.chunk("object-physical-vehicle-Test01", 0xB1, 256);
    b.word(phys + 88, 56);
    b.word(phys + 160, 0xA1);
    std::memcpy(b.bytes.data() + phys + 200, "TEST01_BODY_A", 13);
    const std::size_t phys2 =
        b.chunk("object-physical-vehicle-Test02", 0xB2, 256);
    b.word(phys2 + 88, 56);
    b.word(phys2 + 160, 0xA1);
    // Spawnset (descriptor 56): [22,4,1,count=2], hashes at
    // descEnd+48=192, weights 16-aligned at 208.
    const std::size_t set =
        b.chunk("default-vehiclespawnset-test", 0xC1, 256);
    b.word(set + 88, 56);
    b.word(set + 156, 22);
    b.word(set + 160, 4);
    b.word(set + 164, 1);
    b.word(set + 168, 2);
    b.word(set + 192, 0xB1);
    b.word(set + 196, 0xB2);
    b.word(set + 208, 3); // weights 3:1
    b.word(set + 212, 1);
    return b.bytes;
}

sdie::road::Lane straightLane(float x0, float y0, float x1, float y1,
                              float speed, bool pedestrian = false,
                              bool intersection = false) {
    sdie::road::Lane lane;
    lane.control = {{x0, y0, 0},
                    {x0 + (x1 - x0) / 3, y0 + (y1 - y0) / 3, 0},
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

sdie::vehicle::HandlingSource testHandling() {
    sdie::vehicle::HandlingSource h{};
    h.massKg = 2000.0F;
    h.topSpeedKmh = 130.0F;
    h.powerIndex = 85.0F;
    h.engineTorqueNm = 240.0F;
    h.tyreFriction = 1.15F;
    h.brakeTorqueFrontNm = 20500.0F;
    h.brakeTorqueRearNm = 20500.0F;
    h.maxSteerAngleRad = 0.46F;
    h.wheelBaseM = 3.2F;
    h.steerSensitivity = 0.40F;
    return h;
}
} // namespace

int main() {
    using namespace sdie;

    // --- Converter: synthetic entry 421. ---
    vehicledata::Database db;
    const auto payload = syntheticPayload();
    check(vehicledata::parsePropertySets(payload.data(),
                                         payload.size(), db),
          "converter parses property-set payload");
    check(db.vehiclePropertySets == 1 && db.aiPropertySets == 1 &&
              db.spawnSets == 1 && db.physicalVehicles == 2,
          "converter counts by kind");
    const auto* spawnSet = db.byName("default-vehiclespawnset-test");
    check(spawnSet != nullptr && spawnSet->spawnEntries.size() == 2 &&
              spawnSet->spawnEntries[0].weight == 3 &&
              spawnSet->spawnEntries[0].vehicleName ==
                  "object-physical-vehicle-Test01",
          "spawnset entries + weights converted");
    const auto* physical = db.byHash(0xB1);
    check(physical != nullptr &&
              physical->aiPropertiesHash == 0xA1 &&
              physical->meshName == "TEST01_BODY_A",
          "physical vehicle -> AI properties + mesh name");
    vehicle::HandlingSource handling{};
    const auto* ai = db.byHash(0xA1);
    check(ai != nullptr &&
              vehicledata::handlingFromValues(ai->values, handling) &&
              handling.massKg == 2000.0F &&
              near(handling.topSpeedKmh, 90.0F) &&
              near(handling.wheelBaseM, 3.2F, 0.001F),
          "handling fields converted from value array");
    // Deterministic weighted pick: 3:1 distribution, no random.
    int first = 0;
    for (std::uint64_t i = 0; i < 40; ++i) {
        const auto* entry =
            vehicledata::pickSpawnEntry(*spawnSet, i);
        if (entry != nullptr && entry->vehicleHash == 0xB1) ++first;
    }
    check(first == 30, "weighted pick follows original weights");
    // Wrong/truncated payload is rejected, not guessed.
    vehicledata::Database bad;
    check(!vehicledata::parsePropertySets(payload.data(),
                                          payload.size() - 8, bad),
          "truncated payload rejected");
    check(!vehicledata::parsePropertySets(nullptr, 0, bad),
          "empty payload rejected");

    // --- Boost is disabled (no decoded original field). ---
    {
        const auto params =
            vehicle::paramsForClass(vehicle::VehicleClass::Sedan);
        check(params.boostTopSpeed == params.topSpeed &&
                  params.boostAccelScale == 1.0F,
              "invented boost disabled");
    }

    // --- RoadNetwork fixes. ---
    {
        road::Network net;
        net.lanes.push_back(straightLane(0, 0, 0, 100, 13.89F));
        net.lanes.push_back(
            straightLane(0, 100, 0, 120, 0.0F, false, true));
        net.lanes[0].successors = {1};
        check(road::pickSuccessor(net, 0, 1, false) == -1,
              "traffic successor requires positive speed");
        road::Vec3f pos;
        float heading = -1.0F;
        check(road::sampleLane(net, 0, 50.0F, pos, heading) &&
                  near(pos.y, 50.0F, 0.5F) && near(heading, 0.0F, 0.01F),
              "sampleLane arc distance + heading");
        float lateral = 0.0F;
        float along = 0.0F;
        check(road::laneClosest(net, 0, 10.0F, 30.0F, lateral, along) &&
                  near(lateral, 10.0F, 0.5F) && near(along, 30.0F, 0.5F),
              "laneClosest lateral/along");
    }

    // --- Traffic: inert without original data. ---
    {
        traffic::Traffic traffic;
        traffic.setSpawnSetName("default-vehiclespawnset-test");
        traffic.step(nullptr, &db, 0.016F, 0, 0, nullptr, 0, 7.14F,
                     2.08F);
        check(traffic.activeCount() == 0,
              "no RoadNetwork -> no traffic (inert)");
        road::Network net;
        net.lanes.push_back(straightLane(-300, 0, 300, 0, 13.89F));
        traffic.step(&net, nullptr, 0.016F, 0, 0, nullptr, 0, 7.14F,
                     2.08F);
        check(traffic.activeCount() == 0,
              "no entry 421 -> no traffic (inert)");
        traffic.setSpawnSetName("default-vehiclespawnset-unknown");
        traffic.step(&net, &db, 0.016F, 0, 0, nullptr, 0, 7.14F,
                     2.08F);
        check(traffic.activeCount() == 0,
              "unknown spawnset -> inert, no substitute");
    }

    // --- Traffic: deterministic ring spawn on original lane,
    // composition + handling from the spawnset conversion. ---
    {
        road::Network net;
        net.lanes.push_back(straightLane(-400, 0, 400, 0, 13.89F));
        net.lanes.push_back(straightLane(-400, 30, 400, 30, 0.0F,
                                         true)); // pedestrian
        auto runOnce = [&]() {
            traffic::Config config;
            config.maxVehicles = 1;
            traffic::Traffic traffic(config);
            traffic.setSpawnSetName("default-vehiclespawnset-test");
            traffic.step(&net, &db, 0.016F, 0, 0, nullptr, 0, 7.14F,
                         2.08F);
            return traffic;
        };
        auto a = runOnce();
        auto b = runOnce();
        check(a.activeCount() == 1, "spawn fills one vehicle");
        const auto& v = a.vehicles().front();
        const float playerDist = std::hypot(v.pos.x, v.pos.y);
        check(v.lane == 0 && playerDist >= 85.0F &&
                  playerDist <= 170.0F,
              "spawn only in ring on drivable lane, never ped lane");
        check(v.name == "object-physical-vehicle-Test01" &&
                  v.propertiesName == "Vehicles-AI_TestProperties" &&
                  near(v.handling.topSpeedKmh, 90.0F),
              "spawn identity + AI handling from conversion");
        check(b.vehicles().front().dist == v.dist &&
                  b.vehicles().front().name == v.name,
              "spawn is deterministic (no random)");
        check(v.speed <= 13.89F + 0.01F,
              "spawn speed bounded by segment limit");
    }

    // --- Following: follower stops behind a stopped leader,
    // never overlaps, across a junction successor too. ---
    {
        road::Network net;
        net.lanes.push_back(straightLane(0, 0, 200, 0, 13.89F));
        net.lanes.push_back(
            straightLane(200, 0, 230, 0, 13.89F, false, true));
        net.lanes.push_back(straightLane(230, 0, 430, 0, 13.89F));
        net.lanes[0].successors = {1};
        net.lanes[1].successors = {2};
        traffic::Traffic traffic;
        // Leader held stopped inside the intersection lane
        // (converted top speed 0 = cannot move).
        auto held = testHandling();
        held.topSpeedKmh = 0.0F;
        traffic.addVehicle(net, 1, 15.0F, 0.0F, "leader", held,
                           4.4F, 1.9F);
        traffic.addVehicle(net, 0, 120.0F, 13.0F, "follower",
                           testHandling(), 4.4F, 1.9F);
        bool overlapped = false;
        for (int i = 0; i < 60 * 30; ++i) {
            traffic.step(&net, &db, 1.0F / 60.0F, 150, 0, nullptr, 0,
                         4.4F, 1.9F);
            const auto& vehicles = traffic.vehicles();
            if (vehicles.size() == 2) {
                const float leaderRoute = 200.0F + vehicles[0].dist;
                const float followerRoute =
                    (vehicles[1].lane == 0 ? 0.0F : 200.0F) +
                    vehicles[1].dist;
                if (leaderRoute - followerRoute < 4.4F) {
                    overlapped = true;
                }
            }
        }
        check(!overlapped, "follower never overlaps leader at junction");
        check(traffic.vehicles().size() == 2 &&
                  traffic.vehicles()[1].speed < 0.5F,
              "follower stops behind stopped leader");
    }

    // --- Obstacle: brakes for a pedestrian in the lane, stops
    // before them, resumes when clear; ignores beside-lane. ---
    {
        road::Network net;
        net.lanes.push_back(straightLane(0, 0, 400, 0, 13.89F));
        traffic::Traffic traffic;
        traffic.addVehicle(net, 0, 50.0F, 13.0F, "car",
                           testHandling(), 4.4F, 1.9F);
        traffic::Obstacle ped;
        ped.x = 120.0F;
        ped.y = 0.0F;
        ped.radius = 0.38F;
        float maxX = 0.0F;
        for (int i = 0; i < 60 * 20; ++i) {
            traffic.step(&net, &db, 1.0F / 60.0F, 80, 0, &ped, 1,
                         4.4F, 1.9F);
            maxX = std::max(maxX, traffic.vehicles()[0].pos.x);
        }
        check(maxX < 120.0F - 2.2F,
              "traffic stops before pedestrian, no run-over");
        check(traffic.vehicles()[0].speed < 0.5F &&
                  traffic.vehicles()[0].stoppedForObstacle,
              "stopped-for-obstacle state reported");
        ped.y = 20.0F; // steps aside
        for (int i = 0; i < 60 * 5; ++i) {
            traffic.step(&net, &db, 1.0F / 60.0F, 80, 0, &ped, 1,
                         4.4F, 1.9F);
        }
        check(traffic.vehicles()[0].pos.x > maxX + 5.0F,
              "traffic resumes when obstacle clears");
    }

    // --- Player vehicle obstacle: no driving through Wei's car. ---
    {
        road::Network net;
        net.lanes.push_back(straightLane(0, 0, 400, 0, 13.89F));
        traffic::Traffic traffic;
        traffic.addVehicle(net, 0, 50.0F, 13.0F, "car",
                           testHandling(), 7.14F, 2.08F);
        traffic::Obstacle playerCar;
        playerCar.x = 120.0F;
        playerCar.y = 0.0F;
        playerCar.kind = traffic::ObstacleKind::Vehicle;
        playerCar.halfLength = 3.57F;
        playerCar.halfWidth = 1.04F;
        playerCar.heading = 1.5707963F; // facing +x like the lane
        float maxX = 0.0F;
        for (int i = 0; i < 60 * 20; ++i) {
            traffic.step(&net, &db, 1.0F / 60.0F, 80, 0, &playerCar,
                         1, 7.14F, 2.08F);
            maxX = std::max(maxX, traffic.vehicles()[0].pos.x);
        }
        check(maxX + 3.57F < 120.0F - 3.57F + 0.6F,
              "traffic stops behind player car without overlap");
    }

    // --- Speed limits: segment limit and converted top speed,
    // route end despawns, pedestrian successor never entered. ---
    {
        road::Network net;
        net.lanes.push_back(straightLane(0, 0, 600, 0, 22.22F));
        net.lanes.push_back(straightLane(600, 0, 700, 0, 0.0F, true));
        net.lanes[0].successors = {1}; // only a pedestrian edge
        traffic::Traffic traffic;
        auto slow = testHandling();
        slow.topSpeedKmh = 90.0F; // 25 m/s > segment 22.22
        traffic.addVehicle(net, 0, 10.0F, 0.0F, "car", slow, 4.4F,
                           1.9F);
        float maxSpeed = 0.0F;
        for (int i = 0; i < 60 * 60 && traffic.activeCount() > 0;
             ++i) {
            traffic.step(&net, &db, 1.0F / 60.0F, 300, 0, nullptr, 0,
                         4.4F, 1.9F);
            if (traffic.activeCount() > 0) {
                maxSpeed =
                    std::max(maxSpeed, traffic.vehicles()[0].speed);
            }
        }
        check(maxSpeed <= 22.22F + 0.05F,
              "speed bounded by original segment limit");
        check(traffic.activeCount() == 0,
              "route end despawns instead of entering ped lane");
    }

    // --- Despawn far + respawn in ring after teleport. ---
    {
        road::Network net;
        net.lanes.push_back(straightLane(-2000, 0, 2000, 0, 13.89F));
        traffic::Config config;
        config.maxVehicles = 2;
        traffic::Traffic traffic(config);
        traffic.setSpawnSetName("default-vehiclespawnset-test");
        traffic.step(&net, &db, 0.016F, 0, 0, nullptr, 0, 7.14F,
                     2.08F);
        check(traffic.activeCount() >= 1, "initial spawn near player");
        traffic.step(&net, &db, 0.016F, 1500, 0, nullptr, 0, 7.14F,
                     2.08F);
        bool allInRing = traffic.activeCount() > 0;
        for (const auto& v : traffic.vehicles()) {
            const float d = std::hypot(v.pos.x - 1500.0F, v.pos.y);
            if (d < 80.0F || d > 220.0F) allInRing = false;
        }
        check(allInRing, "teleport despawns far, respawns in ring");
    }

    std::printf(failures == 0 ? "ALL PASS\n" : "%d FAILURES\n",
                failures);
    return failures == 0 ? 0 : 1;
}
