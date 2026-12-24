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
// Parameters are sedan defaults (the drivable mesh is LIMO01 /
// CUNGSAU pickup): no handling table has been decoded from the game
// files yet, so every value lives in Params and can be replaced once
// real data is extracted. Nothing here is copied from game data.

namespace sdie::vehicle {

struct Params {
    float wheelBase = 2.85f;        // metres, sedan
    float maxSteerLowSpeed = 0.62f; // rad at parking speed
    float maxSteerHighSpeed = 0.15f;// rad at top speed
    float steerAttackRate = 5.5f;   // 1/s toward target angle
    float steerReturnRate = 7.5f;   // 1/s back to centre
    float topSpeed = 38.0f;         // m/s forward (~137 km/h)
    float boostTopSpeed = 46.0f;    // m/s with boost ("Turbo")
    float reverseTopSpeed = 9.0f;   // m/s
    float engineAccel = 11.5f;      // m/s^2 at standstill
    float boostAccelScale = 1.35f;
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
};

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
}
