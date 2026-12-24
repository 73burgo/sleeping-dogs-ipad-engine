#pragma once

// Traffic: ambient vehicles on the ORIGINAL RoadNetwork lanes
// (Game.big entry 569) with vehicle composition and handling
// limits converted from the ORIGINAL property sets (Global.big
// entry 421, see VehicleData). FINAL RESET rules:
//   - No random spawns/paths: spawn composition walks the
//     original spawnset weights deterministically, routes follow
//     the original directed lane topology, successor choice is a
//     deterministic function of vehicle id + route step.
//   - No invented fallback: without the RoadNetwork chunk or
//     without entry 421 the system is inert (zero vehicles).
//     The old straight-line fallback cars and the stage car are
//     gone.
//   - Speed is bounded by the original segment speed limit and
//     the vehicle's converted AI top speed; acceleration and
//     braking are bounded by the converted handling values.
//     Traffic never exceeds either, never reverses, and brakes
//     to a stop for a leader, for Wei, for pedestrians and for
//     the player's car instead of pushing through them (the old
//     code shoved Wei aside and merged through other cars).
//
// Honestly OPEN (not decoded, therefore not claimed):
//   - Which spawnset applies to which district/time, original
//     traffic density, spawn/despawn radii, headway and driver
//     behaviour (overtaking, traffic lights sec4/sec5, horns,
//     drivers inside cars). Config values below are technical
//     streaming/safety parameters of this runtime, explicitly
//     not original data; the spawnset is chosen by the caller
//     by name until the zone mapping is decoded.
//   - Vehicle meshes per spawnset identity: the state carries
//     the original vehicle name, but the renderer currently
//     only has the LIMO01/CUNGSAU meshes resident, so identity
//     and rendered model can still differ (BUG-014).

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "sdie/RoadNetwork.hpp"
#include "sdie/VehicleData.hpp"
#include "sdie/VehiclePhysics.hpp"

namespace sdie::traffic {

struct Config {
    // Frame budget, not original density (density fields in the
    // RoadNetwork segment records are exposed but unproven).
    int maxVehicles = 6;
    // Spawn ring around the player: outside the render cap so
    // cars never pop in visibly, inside the despawn radius.
    float spawnMinDistance = 85.0f;
    float spawnMaxDistance = 170.0f;
    float despawnDistance = 215.0f;
    // Safety parameters of this runtime (see header): minimum
    // bumper gap and time headway for following, stop gap
    // before an obstacle, lateral margin for the obstacle
    // corridor. Not original driver data.
    float minGap = 2.2f;
    float headwaySeconds = 0.9f;
    float stopGap = 1.2f;
    float corridorMargin = 0.25f;
};

enum class ObstacleKind {
    Pedestrian, // Wei / NPC: radius = body radius
    Vehicle,    // player's car: halfLength/halfWidth + heading
};

// World-space obstacle in game coordinates (x/y ground).
// heading uses the RoadNetwork convention atan2(dx, dy).
struct Obstacle {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float radius = 0.38f;     // pedestrian body radius
    float halfLength = 0.38f; // vehicle only
    float halfWidth = 0.38f;  // vehicle only
    float heading = 0.0f;     // vehicle only
    ObstacleKind kind = ObstacleKind::Pedestrian;
};

struct Vehicle {
    int id = -1;
    int lane = -1;
    int nextLane = -1; // chosen original successor, -1 = route ends
    float dist = 0.0f; // arc distance along lane (centre)
    float speed = 0.0f;
    int routeStep = 0;
    bool active = false;
    bool stoppedForObstacle = false;
    float targetSpeed = 0.0f;
    // Original identity from the spawnset conversion.
    std::string name; // physical-vehicle set name
    std::string propertiesName; // AI property set used
    vehicle::HandlingSource handling{};
    bool hasHandling = false;
    // Footprint of the rendered mesh (caller-supplied from real
    // mesh bounds); used for gaps/corridor, not invented here.
    float length = 0.0f;
    float width = 0.0f;
    // Last sampled pose (game space), for rendering/obstacles.
    road::Vec3f pos{};
    float heading = 0.0f;
};

class Traffic {
  public:
    explicit Traffic(Config config = {});

    void reset();
    const Config& config() const { return config_; }
    const std::vector<Vehicle>& vehicles() const { return vehicles_; }
    int activeCount() const;

    // Spawnset selection by stored name (e.g.
    // "default-vehiclespawnset-np_comm_day"). Until the
    // district/time mapping is
    // decoded the caller picks; an unknown name disables
    // spawning instead of substituting another set.
    void setSpawnSetName(std::string name) {
        spawnSetName_ = std::move(name);
    }

    // Advance one step. Spawns (deterministic ring placement on
    // original drivable lanes, composition from the spawnset
    // weights), following across junctions, obstacle braking,
    // despawn beyond the ring or at a route end. footprint is
    // the rendered mesh size; without road network, vehicle
    // data, spawnset or footprint the system stays inert.
    void step(const road::Network* net,
              const vehicledata::Database* db, float dt,
              float playerX, float playerY,
              const Obstacle* obstacles, std::size_t obstacleCount,
              float footprintLength, float footprintWidth);

    // Test/mission hook: place one vehicle on a lane directly
    // (still original lane + converted handling only).
    bool addVehicle(const road::Network& net, int lane, float dist,
                    float speed, const std::string& name,
                    const vehicle::HandlingSource& handling,
                    float length, float width);

  private:
    void spawnStep(const road::Network& net,
                   const vehicledata::Database& db, float playerX,
                   float playerY, float footprintLength,
                   float footprintWidth);
    int chooseSuccessor(const road::Network& net,
                        const Vehicle& vehicle) const;

    Config config_;
    std::vector<Vehicle> vehicles_;
    std::string spawnSetName_;
    int nextId_ = 0;
    std::uint64_t spawnSequence_ = 0;
};

} // namespace sdie::traffic

extern "C" {
// Stateful bridge for Swift. Uses the loaded RoadNetwork and
// VehicleData databases; inert until both are loaded.
// obstacles: obstacleCount x [x, y, vx, vy, radius, halfLength,
// halfWidth, heading, kind] in game coordinates, kind 0 =
// pedestrian, 1 = vehicle. Returns active vehicle count.
void sdie_traffic_reset(int maxVehicles);
void sdie_traffic_set_spawnset(const char* name);
int sdie_traffic_step(float dt, float playerX, float playerY,
                      const float* obstacles, int obstacleCount,
                      float footprintLength, float footprintWidth);
// out: [x, y, z, heading, speed, stoppedForObstacle, lane, dist]
// game space. Returns 1 or 0.
int sdie_traffic_get(int index, float* out);
}
