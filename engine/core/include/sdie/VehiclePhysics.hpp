#pragma once

// Vehicle physics 2.4.0: arcade bicycle model for the drivable car,
// tuned toward the original Sleeping Dogs feel (heavy sedan, strong
// brakes, handbrake drift) rather than a simulation. Pure logic, no
// rendering; the Swift layer owns collision (moveWithCollision against
// the real scene AABBs) and feeds the blocked displacement back via
// applyCollision so impacts kill speed and bounce instead of sliding
// along walls at full throttle.
//
// Coordinate convention matches PlayableGameView render space:
// position is (x, z) on the ground plane, forward = (sin yaw,
// cos yaw), steer input +1 = stick right, which decreases yaw while
// driving forward (same sign as the pre-2.4 inline driving code).
//
// Handling table (2.5.0): decoded offline from the user's own
// Global.big, entry 421, which holds the Vehicles-*Properties
// property sets (165 sets: GenericCar/Bike/Boat bases plus one set
// per vehicle, AI variants included). Each leaf set carries the
// full flattened value array (528 bytes cars, 604 bikes) in schema
// offset order; GenericCarProperties additionally carries the
// hash->offset map (132 properties). Property *names* are not
// stored in the archive and the name hash did not match any tested
// standard hash, so field semantics below are identified by
// magnitude and cross-vehicle pattern, not by name:
//   [0]   mass kg (scooter 450, sedan 2000, fire truck 30000)
//   [3]   top speed km/h (truck 90, sedan 130, sports 135,
//         AI race variants 150-200, AI_Terre_Slow 100)
//   [15]  power/acceleration index (van/limo 65, sedan 85,
//         sports 120-130, AI race 200, AI taxi 0)
//   [20]  engine torque Nm (sedan ~240, truck 900, AI race
//         variants boosted to 500-800)
//   [58]+[59] front/rear hardpoint offsets, summed as wheelbase
//         for cars (sedan 1.65+1.55); bikes use design values
//   [66]  steering sensitivity (truck 0.32, sedan 0.40,
//         sports 0.45-0.65)
//   [68]  max steering angle rad (SUV 0.35, sedan 0.46,
//         Blast 1.0, bikes 0.22)
//   [105]/[106] brake torque front/rear Nm (generic 20500/20500,
//         sports template 10000/1500-5000)
//   [111] tyre friction (generic 1.15, sports 1.5-2.0, cop 1.0)
// Also verified in the same sets: RPM trio [17..19]
// (600/5500/7000 sedan), shift RPM [78]/[79], gear ratios
// [83..87]. Vehicles.big holds meshes only (no handling strings);
// SeekFreeBoot likewise. Only the derived class table below is in
// the repo, no proprietary assets. Params{} stays the 2.4.0 sedan
// default as the fallback for unknown vehicles.

#include <string_view>

namespace sdie::vehicle {

struct Params {
    float wheelBase = 2.85f;        // metres, sedan
    float maxSteerLowSpeed = 0.62f; // rad at parking speed
    float maxSteerHighSpeed = 0.15f;// rad at top speed
    float steerAttackRate = 5.5f;   // 1/s toward target angle
    float steerReturnRate = 7.5f;   // 1/s back to centre
    float topSpeed = 38.0f;         // m/s forward (~137 km/h)
    // Boost ("Turbo") has no decoded original field: the old
    // +18% was invented and is disabled (FINAL RESET). Boost
    // input is inert until a real field is identified.
    float boostTopSpeed = 38.0f;    // == topSpeed, no boost
    float reverseTopSpeed = 9.0f;   // m/s
    float engineAccel = 11.5f;      // m/s^2 at standstill
    float boostAccelScale = 1.0f;   // inert, see above
    float brakeDecel = 15.0f;       // m/s^2 service brake
    float handbrakeDecel = 8.5f;    // m/s^2 rear-axle only
    float rollingDrag = 0.55f;      // m/s^2 constant
    float aeroDrag = 0.0030f;       // quadratic coefficient
    // Lateral velocity decay rates (1/s): high = planted tyres,
    // low = sliding. Handbrake locks the rear axle, so the car
    // keeps its sideways momentum and the nose rotates into a drift.
    float gripNormal = 9.0f;
    float gripHandbrake = 2.1f;
    float driftYawBoost = 1.55f;    // extra rotation while drifting
    float maxYawRate = 2.6f;        // rad/s cap at low speed
    // Lateral-acceleration cap: yaw rate is limited to
    // maxLateralAccel / speed, which is what keeps the car stable
    // at top speed (small wheel angles alone still spin it, because
    // the forward-speed component drops as the nose rotates).
    float maxLateralAccel = 11.0f;  // m/s^2, grippy cornering
    float driftLateralAccel = 15.0f; // m/s^2 while handbraking
    float collisionRestitution = 0.16f; // bounce on hard impacts
    float collisionBounceMinSpeed = 3.5f; // m/s into the wall
    float massKg = 2000.0f; // decoded [0]; scales bounce/shake
};

// Vehicle classes wired to the decoded handling table. The integer
// values are the C-bridge class ids; do not renumber.
enum class VehicleClass : int {
    Sedan = 0,
    Compact = 1,
    Sports = 2,
    Suv = 3,
    Truck = 4,
    Van = 5,
    Limo = 6,
    Police = 7,
    Bike = 8,
    Scooter = 9,
    Count = 10,
};

// Raw decoded source values for one representative vehicle per
// class (see header comment for field identification). Kept in the
// API so tests and diagnostics can show where Params came from.
struct HandlingSource {
    float massKg;
    float topSpeedKmh;
    float powerIndex;
    float engineTorqueNm;
    float tyreFriction;
    float brakeTorqueFrontNm;
    float brakeTorqueRearNm;
    float maxSteerAngleRad;
    float wheelBaseM;
    float steerSensitivity;
};

const HandlingSource& handlingSource(VehicleClass vehicleClass);

// Derive bicycle-model Params from the decoded source values.
// Formulas are calibrated so the sedan lands on the 2.4.0 feel
// (grip 9.0, lateral cap 11.0, brake ~15, steer lock 0.62).
Params paramsForClass(VehicleClass vehicleClass);

// Derive Params from one converted original property set
// (VehicleData converter, Global.big entry 421). Same formulas
// as paramsForClass; the class table is only the fallback when
// entry 421 was not extracted.
Params paramsForHandling(const HandlingSource& source);

// Map a mesh/vehicle name (LIMO01, CUNGSAU, BLAST, CS750R, ...)
// to a class, case-insensitive substring match. Unknown names fall
// back to Sedan.
VehicleClass classForVehicleName(std::string_view name);
Params paramsForVehicleName(std::string_view name);

struct State {
    float x = 0.0f;
    float z = 0.0f;
    float yaw = 0.0f;
    float velX = 0.0f;   // world-space ground velocity
    float velZ = 0.0f;
    float steerAngle = 0.0f; // smoothed, + = right
    float driftTime = 0.0f;  // seconds in current drift
    float impactShake = 0.0f;// decays, for camera feedback
};

struct Input {
    float throttle = 0.0f; // -1 brake/reverse .. +1 gas
    float steer = 0.0f;    // -1 left .. +1 right
    bool handbrake = false;
    bool boost = false;
};

struct StepResult {
    float deltaX = 0.0f;    // desired displacement this step
    float deltaZ = 0.0f;
    float speed = 0.0f;     // signed forward speed, m/s
    float slipAngle = 0.0f; // rad between nose and velocity
    bool drifting = false;
    float fovKick = 0.0f;   // 0..1 speed factor for camera FOV
    float engineLoad = 0.0f;// 0..1, future audio pitch
};

// Full-repair pass (Teil B): NaN inputs are neutral (a NaN
// throttle used to clamp to full brake/reverse, NaN steer to
// full lock), releasing boost decays speed instead of hard-
// cutting it to top speed in one frame, yaw stays normalised
// over long drives, and shallow wall scrapes remove the
// into-wall velocity instead of sliding along walls forever.
//
// Advance the car one step. Position in State is NOT integrated:
// the caller moves the car through collision and reports the result
// via applyCollision, then writes the final position back. Velocity,
// yaw and steering are integrated here.
StepResult step(State& state, const Params& params, const Input& input,
                float dt);

// Feed back collision: `intended` is the StepResult displacement,
// `actual` what collision allowed. The velocity component that was
// blocked is removed (plus a small bounce on hard hits); tangential
// velocity survives so the car scrapes along walls and loses speed.
// Returns impact speed into the obstacle (0 when unobstructed).
float applyCollision(State& state, const Params& params,
                     float intendedX, float intendedZ,
                     float actualX, float actualZ, float dt);

} // namespace sdie::vehicle

extern "C" {
// Flat bridge for Swift.
// state in/out: [x, z, yaw, velX, velZ, steerAngle, driftTime,
//                impactShake]
// out: [deltaX, deltaZ, speed, slipAngle, drifting, fovKick,
//       engineLoad]
void sdie_vehicle_step(float* state, float dt, float throttle,
                       float steer, int handbrake, int boost,
                       float* out);
// Returns impact speed (m/s into the obstacle).
float sdie_vehicle_collide(float* state, float intendedX,
                           float intendedZ, float actualX,
                           float actualZ, float dt);
// Per-class variants (2.5.0 handling table). vehicleClass is a
// sdie::vehicle::VehicleClass id; out-of-range ids use Sedan.
void sdie_vehicle_step_class(float* state, float dt, float throttle,
                             float steer, int handbrake, int boost,
                             int vehicleClass, float* out);
float sdie_vehicle_collide_class(float* state, float intendedX,
                                 float intendedZ, float actualX,
                                 float actualZ, float dt,
                                 int vehicleClass);
// Class id for a vehicle/mesh name, Sedan when unknown.
int sdie_vehicle_class_for_name(const char* name);
// Decoded top speed (m/s, no boost) for HUD/diagnostics.
float sdie_vehicle_top_speed(int vehicleClass);
}
