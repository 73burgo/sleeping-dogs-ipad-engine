#include "sdie/VehiclePhysics.hpp"

#include <algorithm>
#include <cmath>

namespace sdie::vehicle {
namespace {

float clampf(float value, float low, float high) {
    return std::min(high, std::max(low, value));
}

float approach(float value, float target, float maxDelta) {
    if (value < target) {
        return std::min(target, value + maxDelta);
    }
    return std::max(target, value - maxDelta);
}

} // namespace

StepResult step(State& s, const Params& p, const Input& in, float dt) {
    StepResult result{};
    if (dt <= 0.0f) {
        return result;
    }
    dt = std::min(dt, 0.05f);
    const float throttle = clampf(in.throttle, -1.0f, 1.0f);
    const float steerInput = clampf(in.steer, -1.0f, 1.0f);

    const float forwardX = std::sin(s.yaw);
    const float forwardZ = std::cos(s.yaw);
    // Right vector for forward (sin, cos) in xz render space.
    const float rightX = forwardZ;
    const float rightZ = -forwardX;

    float forwardSpeed = s.velX * forwardX + s.velZ * forwardZ;
    float lateralSpeed = s.velX * rightX + s.velZ * rightZ;

    // Steering: full lock only at low speed, small angles at speed
    // so the car stays stable on straights; the smoothed angle gives
    // the wheel weight instead of instant direction changes.
    const float topSpeed = in.boost ? p.boostTopSpeed : p.topSpeed;
    const float speedFactor =
        clampf(std::abs(forwardSpeed) / topSpeed, 0.0f, 1.0f);
    const float maxSteer = p.maxSteerLowSpeed +
        (p.maxSteerHighSpeed - p.maxSteerLowSpeed) *
            std::sqrt(speedFactor);
    const float targetSteer = steerInput * maxSteer;
    const float steerRate = std::abs(targetSteer) > std::abs(s.steerAngle)
        ? p.steerAttackRate
        : p.steerReturnRate;
    s.steerAngle = approach(s.steerAngle, targetSteer, steerRate * dt);

    // Longitudinal forces. Negative throttle while rolling forward is
    // the service brake; only near standstill does it become reverse,
    // like the original. Engine force fades toward top speed.
    float accel = 0.0f;
    if (in.handbrake) {
        accel -= std::copysign(
            std::min(p.handbrakeDecel,
                     std::abs(forwardSpeed) / dt),
            forwardSpeed);
    } else if (throttle > 0.0f) {
        const float fade = clampf(
            1.0f - std::max(forwardSpeed, 0.0f) / topSpeed, 0.0f, 1.0f);
        accel += throttle * p.engineAccel *
            (in.boost ? p.boostAccelScale : 1.0f) *
            (0.35f + 0.65f * fade);
        if (forwardSpeed < 0.0f) {
            accel += p.brakeDecel * 0.7f; // braking out of reverse
        }
    } else if (throttle < 0.0f) {
        if (forwardSpeed > 0.6f) {
            accel += throttle * p.brakeDecel;
        } else {
            const float fade = clampf(
                1.0f - std::max(-forwardSpeed, 0.0f) /
                    p.reverseTopSpeed,
                0.0f, 1.0f);
            accel += throttle * p.engineAccel * 0.55f *
                (0.25f + 0.75f * fade);
        }
    }
    // Drag always opposes motion and settles the car at standstill.
    const float drag = p.rollingDrag +
        p.aeroDrag * forwardSpeed * std::abs(forwardSpeed);
    accel -= std::copysign(
        std::min(std::abs(drag), std::abs(forwardSpeed) / dt),
        forwardSpeed);
    forwardSpeed += accel * dt;
    forwardSpeed = clampf(forwardSpeed, -p.reverseTopSpeed,
                          topSpeed + 2.0f);
    if (throttle == 0.0f && !in.handbrake &&
        std::abs(forwardSpeed) < 0.08f) {
        forwardSpeed = 0.0f;
    }

    // Yaw from the bicycle model. Sign: steer right (+) decreases
    // yaw while moving forward (render-space convention, see header);
    // reversing flips it automatically through forwardSpeed.
    const bool drifting = in.handbrake &&
        std::abs(forwardSpeed) > 6.0f &&
        std::abs(steerInput) > 0.25f;
    float yawRate = -forwardSpeed / p.wheelBase *
        std::tan(s.steerAngle);
    if (drifting) {
        yawRate *= p.driftYawBoost;
    }
    const float latAccelCap = drifting ? p.driftLateralAccel
                                       : p.maxLateralAccel;
    const float yawCap = std::min(
        p.maxYawRate,
        latAccelCap / std::max(std::abs(forwardSpeed), 1.0f));
    yawRate = clampf(yawRate, -yawCap, yawCap);
    s.yaw += yawRate * dt;
    s.driftTime = drifting ? s.driftTime + dt : 0.0f;

    // Tyre grip, in world space: rebuild velocity along the OLD
    // heading with the new longitudinal speed, then re-decompose
    // along the NEW heading. The rotation itself creates the
    // lateral component (velocity keeps pointing where the car was
    // going while the nose turns); grip decays it. Carrying the
    // components across the rotation instead would rotate the
    // velocity with the car and slip could never build up.
    s.velX = forwardX * forwardSpeed + rightX * lateralSpeed;
    s.velZ = forwardZ * forwardSpeed + rightZ * lateralSpeed;
    const float newForwardX = std::sin(s.yaw);
    const float newForwardZ = std::cos(s.yaw);
    const float newRightX = newForwardZ;
    const float newRightZ = -newForwardX;
    forwardSpeed = s.velX * newForwardX + s.velZ * newForwardZ;
    lateralSpeed = s.velX * newRightX + s.velZ * newRightZ;
    const float grip = in.handbrake ? p.gripHandbrake : p.gripNormal;
    lateralSpeed *= std::exp(-grip * dt);
    s.velX = newForwardX * forwardSpeed + newRightX * lateralSpeed;
    s.velZ = newForwardZ * forwardSpeed + newRightZ * lateralSpeed;

    s.impactShake = std::max(0.0f, s.impactShake - dt * 2.5f);

    result.deltaX = s.velX * dt;
    result.deltaZ = s.velZ * dt;
    result.speed = forwardSpeed;
    const float speed = std::hypot(s.velX, s.velZ);
    result.slipAngle = speed > 0.5f
        ? std::atan2(std::abs(lateralSpeed), std::abs(forwardSpeed))
        : 0.0f;
    result.drifting = drifting || result.slipAngle > 0.28f;
    result.fovKick = clampf(
        (std::abs(forwardSpeed) - 14.0f) / (topSpeed - 14.0f),
        0.0f, 1.0f);
    result.engineLoad = clampf(
        0.25f + 0.75f * speedFactor + (throttle > 0.0f ? 0.15f : 0.0f),
        0.0f, 1.0f);
    return result;
}

float applyCollision(State& s, const Params& p, float intendedX,
                     float intendedZ, float actualX, float actualZ,
                     float dt) {
    if (dt <= 0.0f) {
        return 0.0f;
    }
    const float blockedX = intendedX - actualX;
    const float blockedZ = intendedZ - actualZ;
    const float blocked = std::hypot(blockedX, blockedZ);
    const float intended = std::hypot(intendedX, intendedZ);
    // Small corrections are the capsule sliding along a wall, not an
    // impact; only react when a real share of the move was blocked.
    if (blocked < 0.02f || intended < 0.001f ||
        blocked < intended * 0.25f) {
        return 0.0f;
    }
    // Obstacle normal points from the wall toward the car, opposite
    // the blocked displacement.
    const float normalX = -blockedX / blocked;
    const float normalZ = -blockedZ / blocked;
    const float intoWall = -(s.velX * normalX + s.velZ * normalZ);
    if (intoWall <= 0.0f) {
        return 0.0f;
    }
    // Remove the into-wall velocity; bounce a little on hard hits so
    // a head-on crash feels like a crash, not glue. Tangential
    // velocity is scrubbed by friction against the wall.
    const float bounce = intoWall > p.collisionBounceMinSpeed
        ? intoWall * p.collisionRestitution
        : 0.0f;
    s.velX += normalX * (intoWall + bounce);
    s.velZ += normalZ * (intoWall + bounce);
    const float tangentX = -normalZ;
    const float tangentZ = normalX;
    const float tangentSpeed = s.velX * tangentX + s.velZ * tangentZ;
    const float scrub = std::min(0.55f, intoWall * 0.02f);
    s.velX -= tangentX * tangentSpeed * scrub;
    s.velZ -= tangentZ * tangentSpeed * scrub;
    if (intoWall > 2.0f) {
        s.impactShake = std::min(1.0f, intoWall / 14.0f);
        s.driftTime = 0.0f;
    }
    return intoWall;
}

} // namespace sdie::vehicle

extern "C" {

void sdie_vehicle_step(float* state, float dt, float throttle,
                       float steer, int handbrake, int boost,
                       float* out) {
    if (state == nullptr || out == nullptr) {
        return;
    }
    sdie::vehicle::State s;
    s.x = state[0];
    s.z = state[1];
    s.yaw = state[2];
    s.velX = state[3];
    s.velZ = state[4];
    s.steerAngle = state[5];
    s.driftTime = state[6];
    s.impactShake = state[7];
    sdie::vehicle::Input in;
    in.throttle = throttle;
    in.steer = steer;
    in.handbrake = handbrake != 0;
    in.boost = boost != 0;
    const sdie::vehicle::Params params;
    const auto result = sdie::vehicle::step(s, params, in, dt);
    state[0] = s.x;
    state[1] = s.z;
    state[2] = s.yaw;
    state[3] = s.velX;
    state[4] = s.velZ;
    state[5] = s.steerAngle;
    state[6] = s.driftTime;
    state[7] = s.impactShake;
    out[0] = result.deltaX;
    out[1] = result.deltaZ;
    out[2] = result.speed;
    out[3] = result.slipAngle;
    out[4] = result.drifting ? 1.0f : 0.0f;
    out[5] = result.fovKick;
    out[6] = result.engineLoad;
}

float sdie_vehicle_collide(float* state, float intendedX,
                           float intendedZ, float actualX,
                           float actualZ, float dt) {
    if (state == nullptr) {
        return 0.0f;
    }
    sdie::vehicle::State s;
    s.x = state[0];
    s.z = state[1];
    s.yaw = state[2];
    s.velX = state[3];
    s.velZ = state[4];
    s.steerAngle = state[5];
    s.driftTime = state[6];
    s.impactShake = state[7];
    const sdie::vehicle::Params params;
    const float impact = sdie::vehicle::applyCollision(
        s, params, intendedX, intendedZ, actualX, actualZ, dt);
    state[3] = s.velX;
    state[4] = s.velZ;
    state[6] = s.driftTime;
    state[7] = s.impactShake;
    return impact;
}

} // extern "C"
