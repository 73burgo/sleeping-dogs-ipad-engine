#include "sdie/VehiclePhysics.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <string>

namespace sdie::vehicle {
namespace {

float clampf(float value, float low, float high) {
    return std::min(high, std::max(low, value));
}

float finiteOr(float value, float fallback) {
    return std::isfinite(value) ? value : fallback;
}

// Caller params are normally the decoded table, but a zero/NaN
// field must degrade to sane values, not divide by zero.
Params sanitized(const Params& in) {
    Params p = in;
    p.wheelBase = clampf(finiteOr(p.wheelBase, 2.85f), 0.8f, 6.0f);
    p.topSpeed = clampf(finiteOr(p.topSpeed, 38.0f), 5.0f, 60.0f);
    p.boostTopSpeed = clampf(
        finiteOr(p.boostTopSpeed, p.topSpeed), p.topSpeed,
        70.0f);
    p.reverseTopSpeed =
        clampf(finiteOr(p.reverseTopSpeed, 9.0f), 2.0f, 15.0f);
    p.maxSteerLowSpeed =
        clampf(finiteOr(p.maxSteerLowSpeed, 0.62f), 0.05f, 1.2f);
    p.maxSteerHighSpeed = clampf(
        finiteOr(p.maxSteerHighSpeed, 0.15f), 0.02f,
        p.maxSteerLowSpeed);
    p.engineAccel = clampf(finiteOr(p.engineAccel, 11.5f), 1.0f, 25.0f);
    p.brakeDecel = clampf(finiteOr(p.brakeDecel, 15.0f), 1.0f, 30.0f);
    p.handbrakeDecel =
        clampf(finiteOr(p.handbrakeDecel, 8.5f), 0.5f, 30.0f);
    p.gripNormal = clampf(finiteOr(p.gripNormal, 9.0f), 0.5f, 20.0f);
    p.gripHandbrake =
        clampf(finiteOr(p.gripHandbrake, 2.1f), 0.2f, 20.0f);
    p.maxLateralAccel =
        clampf(finiteOr(p.maxLateralAccel, 11.0f), 2.0f, 25.0f);
    p.driftLateralAccel =
        clampf(finiteOr(p.driftLateralAccel, 15.0f), 2.0f, 30.0f);
    p.maxYawRate = clampf(finiteOr(p.maxYawRate, 2.6f), 0.5f, 5.0f);
    p.massKg = clampf(finiteOr(p.massKg, 2000.0f), 100.0f, 40000.0f);
    p.rollingDrag = clampf(finiteOr(p.rollingDrag, 0.55f), 0.0f, 3.0f);
    p.aeroDrag = clampf(finiteOr(p.aeroDrag, 0.003f), 0.0f, 0.02f);
    p.steerAttackRate =
        clampf(finiteOr(p.steerAttackRate, 5.5f), 0.5f, 20.0f);
    p.steerReturnRate =
        clampf(finiteOr(p.steerReturnRate, 7.5f), 0.5f, 20.0f);
    p.driftYawBoost =
        clampf(finiteOr(p.driftYawBoost, 1.55f), 1.0f, 3.0f);
    p.boostAccelScale =
        clampf(finiteOr(p.boostAccelScale, 1.35f), 1.0f, 2.5f);
    p.collisionRestitution =
        clampf(finiteOr(p.collisionRestitution, 0.16f), 0.0f, 0.6f);
    p.collisionBounceMinSpeed =
        clampf(finiteOr(p.collisionBounceMinSpeed, 3.5f), 0.0f, 20.0f);
    return p;
}

void sanitizeState(State& s) {
    s.x = finiteOr(s.x, 0.0f);
    s.z = finiteOr(s.z, 0.0f);
    s.yaw = finiteOr(s.yaw, 0.0f);
    s.velX = finiteOr(s.velX, 0.0f);
    s.velZ = finiteOr(s.velZ, 0.0f);
    s.steerAngle = clampf(finiteOr(s.steerAngle, 0.0f), -1.2f, 1.2f);
    s.driftTime = std::max(0.0f, finiteOr(s.driftTime, 0.0f));
    s.impactShake =
        clampf(finiteOr(s.impactShake, 0.0f), 0.0f, 1.0f);
}

float approach(float value, float target, float maxDelta) {
    if (value < target) {
        return std::min(target, value + maxDelta);
    }
    return std::max(target, value - maxDelta);
}

// Decoded handling sources, one representative vehicle per class
// (Global.big entry 421, Vehicles-*Properties; field semantics in
// the header). Order matches VehicleClass ids.
//   mass, topKmh, power, torque, friction, brakeF, brakeR,
//   steerRad, wheelBase, steerSensitivity
constexpr std::array<HandlingSource, 10> kHandlingSources{{
    // Sedan: Exec (625MHC01/Taxi/NeoV are near-identical)
    {2000.0f, 130.0f, 85.0f, 240.0f, 1.15f, 20500.0f, 20500.0f,
     0.46f, 3.20f, 0.40f},
    // Compact: 860MHC (Prime8C/Enterprise similar, 1200 kg)
    {1000.0f, 120.0f, 85.0f, 220.0f, 1.15f, 20500.0f, 20500.0f,
     0.46f, 3.20f, 0.40f},
    // Sports: Blast (Velocita/WanganGSX/Tuono/Etalon/Lowin
    // 135 km/h, power 120, friction 1.5-2.0)
    {1400.0f, 135.0f, 130.0f, 235.0f, 1.50f, 10000.0f, 1500.0f,
     1.00f, 3.50f, 0.45f},
    // SUV: CopSUV (RidgeSport 3000 kg, 110 km/h, power 80)
    {3000.0f, 125.0f, 80.0f, 800.0f, 2.00f, 20000.0f, 6500.0f,
     0.35f, 3.60f, 0.38f},
    // Truck: CungSau (Aggressor identical; the drivable pickup)
    {8000.0f, 90.0f, 60.0f, 900.0f, 1.15f, 15000.0f, 5000.0f,
     0.42f, 3.20f, 0.32f},
    // Van: Movit (GenericVan 2800 kg / 130 km/h / power 65)
    {5000.0f, 100.0f, 65.0f, 650.0f, 1.15f, 25000.0f, 10000.0f,
     0.42f, 2.80f, 0.35f},
    // Limo: Limo (Bismarck near-identical, torque 340)
    {2800.0f, 130.0f, 65.0f, 250.0f, 1.15f, 25000.0f, 25000.0f,
     0.42f, 3.10f, 0.35f},
    // Police: CopCruiser (DampfrossCop heavier, power 100)
    {1000.0f, 125.0f, 100.0f, 200.0f, 1.00f, 12000.0f, 5000.0f,
     0.45f, 3.20f, 0.35f},
    // Bike: CS750R (Drag979/Sting/1100NAR01 135 km/h).
    // Wheelbase is a design value: bike hardpoint offsets do not
    // sum to a bike wheelbase, and the bicycle model is a car
    // approximation for bikes until a lean model exists.
    {650.0f, 130.0f, 100.0f, 130.0f, 1.00f, 3000.0f, 1000.0f,
     0.22f, 1.45f, 0.50f},
    // Scooter: LittleBear (Citta near-identical)
    {450.0f, 90.0f, 65.0f, 130.0f, 1.00f, 2500.0f, 600.0f,
     0.22f, 1.25f, 0.50f},
}};

bool containsName(const std::string& upper, const char* needle) {
    return upper.find(needle) != std::string::npos;
}

} // namespace

const HandlingSource& handlingSource(VehicleClass vehicleClass) {
    const int index = static_cast<int>(vehicleClass);
    if (index < 0 ||
        index >= static_cast<int>(kHandlingSources.size())) {
        return kHandlingSources[0];
    }
    return kHandlingSources[static_cast<std::size_t>(index)];
}

Params paramsForClass(VehicleClass vehicleClass) {
    return paramsForHandling(handlingSource(vehicleClass));
}

Params paramsForHandling(const HandlingSource& s) {
    Params p;
    p.massKg = s.massKg;
    p.wheelBase = s.wheelBaseM;
    p.topSpeed = s.topSpeedKmh / 3.6f;
    // Boost has no decoded original field; disabled instead
    // of the invented +18% (FINAL RESET, BUG-014).
    p.boostTopSpeed = p.topSpeed;
    p.boostAccelScale = 1.0f;
    p.reverseTopSpeed = clampf(p.topSpeed * 0.25f, 6.0f, 10.0f);
    // Acceleration from the decoded power index, mass-adjusted:
    // sedan 85 -> ~11 m/s^2 (2.4.0 feel), sports 130 -> ~14.5,
    // truck 60 at 8 t -> ~7.5.
    p.engineAccel = clampf(
        (5.0f + 0.07f * s.powerIndex) *
            std::pow(2000.0f / s.massKg, 0.15f),
        5.5f, 14.5f);
    // Braking from decoded brake torque per mass, floored by tyre
    // friction (the sports template's low brake torque would
    // otherwise brake worse than a truck).
    p.brakeDecel = clampf(
        std::max((s.brakeTorqueFrontNm + s.brakeTorqueRearNm) /
                     s.massKg * 0.75f,
                 9.0f * s.tyreFriction) *
            std::pow(2000.0f / s.massKg, 0.2f),
        6.0f, 15.5f);
    p.handbrakeDecel = p.brakeDecel * 0.57f;
    // Grip and lateral cap scale with decoded tyre friction;
    // calibrated so friction 1.15 reproduces the 2.4.0 sedan.
    p.gripNormal = clampf(7.8f * s.tyreFriction, 6.0f, 11.0f);
    p.gripHandbrake = p.gripNormal * 0.23f;
    p.maxLateralAccel =
        clampf(9.6f * s.tyreFriction, 8.0f, 14.0f);
    p.driftLateralAccel = p.maxLateralAccel * 1.36f;
    p.driftYawBoost =
        clampf(1.55f * s.tyreFriction / 1.15f, 1.3f, 1.9f);
    // Steering lock from the decoded max angle (the bicycle model
    // needs more lock at parking speed than the raw Havok angle).
    p.maxSteerLowSpeed =
        clampf(s.maxSteerAngleRad * 1.35f, 0.34f, 0.85f);
    p.maxSteerHighSpeed = p.maxSteerLowSpeed * 0.24f;
    p.steerAttackRate =
        clampf(5.5f * s.steerSensitivity / 0.40f, 3.2f, 8.0f);
    p.steerReturnRate = p.steerAttackRate * 1.36f;
    p.maxYawRate = clampf(2.6f * 2.85f / s.wheelBaseM, 1.6f, 3.2f);
    p.rollingDrag = 0.55f * std::pow(s.massKg / 2000.0f, 0.2f);
    // Aero drag per class so full throttle actually settles at
    // the decoded top speed: at top speed the faded engine force
    // is 0.35 * engineAccel, which drag must match there. With
    // the sedan aero value light/powerful classes overshot their
    // top speed and the heavy limo never reached it.
    p.aeroDrag = clampf(
        (0.35f * p.engineAccel - p.rollingDrag) /
            (p.topSpeed * p.topSpeed),
        0.0012f, 0.008f);
    // Heavy vehicles bounce and shake less on impact.
    p.collisionRestitution =
        clampf(0.16f * 2000.0f / s.massKg, 0.05f, 0.22f);
    return p;
}

VehicleClass classForVehicleName(std::string_view name) {
    std::string upper(name);
    for (char& c : upper) {
        c = static_cast<char>(
            std::toupper(static_cast<unsigned char>(c)));
    }
    // Order matters: COPSUV before COP, COPBIKE before COP,
    // CUNGSAU (truck) before generic substrings.
    if (containsName(upper, "LIMO") ||
        containsName(upper, "BISMARCK")) {
        return VehicleClass::Limo;
    }
    if (containsName(upper, "CUNGSAU") ||
        containsName(upper, "AGGRESSOR") ||
        containsName(upper, "CANZI") ||
        containsName(upper, "FIRETRUCK") ||
        containsName(upper, "HTRAM")) {
        return VehicleClass::Truck;
    }
    if (containsName(upper, "COPSUV") ||
        containsName(upper, "RIDGESPORT")) {
        return VehicleClass::Suv;
    }
    if (containsName(upper, "COPBIKE") ||
        containsName(upper, "CS750R") ||
        containsName(upper, "DRAG979") ||
        containsName(upper, "STING") ||
        containsName(upper, "1100NAR") ||
        containsName(upper, "270DX") ||
        containsName(upper, "DX305") ||
        containsName(upper, "MVR")) {
        return VehicleClass::Bike;
    }
    if (containsName(upper, "LITTLEBEAR") ||
        containsName(upper, "CITTA")) {
        return VehicleClass::Scooter;
    }
    if (containsName(upper, "COP") ||
        containsName(upper, "DAMPFROSSCOP")) {
        return VehicleClass::Police;
    }
    if (containsName(upper, "BLAST") ||
        containsName(upper, "VELOCITA") ||
        containsName(upper, "WANGAN") ||
        containsName(upper, "TUONO") ||
        containsName(upper, "ETALON") ||
        containsName(upper, "LOWIN") ||
        containsName(upper, "HASSHA") ||
        containsName(upper, "KYOUKAN") ||
        containsName(upper, "BISAI") ||
        containsName(upper, "LOEWE") ||
        containsName(upper, "TERRE") ||
        containsName(upper, "TAIKAI")) {
        return VehicleClass::Sports;
    }
    if (containsName(upper, "MOVIT") ||
        containsName(upper, "GENERICVAN") ||
        containsName(upper, "YUNSONG") ||
        containsName(upper, "CHEER") ||
        containsName(upper, "GOPHER") ||
        containsName(upper, "GUIDE")) {
        return VehicleClass::Van;
    }
    if (containsName(upper, "860MHC") ||
        containsName(upper, "PRIME8C") ||
        containsName(upper, "ENTERPRISE") ||
        containsName(upper, "600COUPE")) {
        return VehicleClass::Compact;
    }
    return VehicleClass::Sedan;
}

Params paramsForVehicleName(std::string_view name) {
    return paramsForClass(classForVehicleName(name));
}

StepResult step(State& s, const Params& rawParams, const Input& in,
                float dt) {
    StepResult result{};
    const Params p = sanitized(rawParams);
    sanitizeState(s);
    // NaN throttle/steer are NEUTRAL. clampf alone mapped NaN to
    // the low bound: full brake/reverse and full left lock.
    const float throttle =
        clampf(finiteOr(in.throttle, 0.0f), -1.0f, 1.0f);
    const float steerInput =
        clampf(finiteOr(in.steer, 0.0f), -1.0f, 1.0f);
    if (!std::isfinite(dt) || dt <= 0.0f) {
        // Report the real current speed; returning 0 made the
        // HUD/audio speed flicker to zero on a zero-dt frame.
        result.speed = s.velX * std::sin(s.yaw) +
                       s.velZ * std::cos(s.yaw);
        return result;
    }
    dt = std::min(dt, 0.05f);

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
    // Overspeed (boost just released, downhill, collision bounce)
    // decays through drag instead of a hard clamp: releasing
    // Turbo used to cut ~7 m/s in a single frame. Only an
    // absolute sanity cap remains.
    if (forwardSpeed > topSpeed) {
        accel -= std::min((forwardSpeed - topSpeed) / dt,
                          3.0f + (forwardSpeed - topSpeed) * 0.8f);
    } else if (forwardSpeed < -p.reverseTopSpeed) {
        accel += std::min((-p.reverseTopSpeed - forwardSpeed) / dt,
                          3.0f + (-p.reverseTopSpeed - forwardSpeed) *
                                     0.8f);
    }
    forwardSpeed += accel * dt;
    forwardSpeed = clampf(forwardSpeed, -(p.reverseTopSpeed + 4.0f),
                          p.boostTopSpeed + 2.0f);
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
    // Keep yaw bounded: after an hour of turning, an unbounded
    // float yaw loses the precision sin/cos need and steering
    // goes vague. Callers treat yaw as an angle, wrap-safe.
    while (s.yaw > 3.14159265f) s.yaw -= 6.28318531f;
    while (s.yaw < -3.14159265f) s.yaw += 6.28318531f;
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
    result.fovKick =
        topSpeed > 15.0f
            ? clampf((std::abs(forwardSpeed) - 14.0f) /
                         (topSpeed - 14.0f),
                     0.0f, 1.0f)
            : clampf(std::abs(forwardSpeed) / topSpeed, 0.0f, 1.0f);
    result.engineLoad = clampf(
        0.25f + 0.75f * speedFactor + (throttle > 0.0f ? 0.15f : 0.0f),
        0.0f, 1.0f);
    return result;
}

float applyCollision(State& s, const Params& rawParams,
                     float intendedX, float intendedZ, float actualX,
                     float actualZ, float dt) {
    const Params p = sanitized(rawParams);
    sanitizeState(s);
    if (!std::isfinite(dt) || dt <= 0.0f ||
        !std::isfinite(intendedX) || !std::isfinite(intendedZ) ||
        !std::isfinite(actualX) || !std::isfinite(actualZ)) {
        return 0.0f; // NaN displacement must not poison velocity
    }
    const float blockedX = intendedX - actualX;
    const float blockedZ = intendedZ - actualZ;
    const float blocked = std::hypot(blockedX, blockedZ);
    const float intended = std::hypot(intendedX, intendedZ);
    // Any real blocked displacement removes the into-wall
    // velocity component, however shallow the scrape: the old
    // "blocked share < 25% = ignore" rule let the car slide
    // along walls at full speed with its velocity still pointing
    // into the wall every frame. Bounce/shake below stay gated
    // on impact speed, so scrapes stay scrapes.
    if (blocked < 0.02f || intended < 0.001f) {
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
        // Mass from the handling table: an 8 t truck shrugs off
        // hits that shake a scooter (2 t sedan = 2.4.0 feel).
        const float massScale = clampf(
            std::sqrt(2000.0f / std::max(p.massKg, 100.0f)),
            0.45f, 1.8f);
        s.impactShake =
            std::min(1.0f, intoWall / 14.0f * massScale);
        s.driftTime = 0.0f;
    }
    return intoWall;
}

} // namespace sdie::vehicle

namespace {

// vehicleClass < 0 keeps the 2.4.0 sedan defaults (Params{});
// valid ids use the decoded handling table, invalid ids Sedan.
sdie::vehicle::Params bridgeParams(int vehicleClass) {
    if (vehicleClass < 0) {
        return sdie::vehicle::Params{};
    }
    return sdie::vehicle::paramsForClass(
        static_cast<sdie::vehicle::VehicleClass>(vehicleClass));
}

sdie::vehicle::State bridgeState(const float* state) {
    sdie::vehicle::State s;
    s.x = state[0];
    s.z = state[1];
    s.yaw = state[2];
    s.velX = state[3];
    s.velZ = state[4];
    s.steerAngle = state[5];
    s.driftTime = state[6];
    s.impactShake = state[7];
    return s;
}

} // namespace

extern "C" {

void sdie_vehicle_step_class(float* state, float dt, float throttle,
                             float steer, int handbrake, int boost,
                             int vehicleClass, float* out) {
    if (state == nullptr || out == nullptr) {
        return;
    }
    sdie::vehicle::State s = bridgeState(state);
    sdie::vehicle::Input in;
    in.throttle = throttle;
    in.steer = steer;
    in.handbrake = handbrake != 0;
    in.boost = boost != 0;
    const auto params = bridgeParams(vehicleClass);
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

void sdie_vehicle_step(float* state, float dt, float throttle,
                       float steer, int handbrake, int boost,
                       float* out) {
    sdie_vehicle_step_class(state, dt, throttle, steer, handbrake,
                            boost, -1, out);
}

float sdie_vehicle_collide_class(float* state, float intendedX,
                                 float intendedZ, float actualX,
                                 float actualZ, float dt,
                                 int vehicleClass) {
    if (state == nullptr) {
        return 0.0f;
    }
    sdie::vehicle::State s = bridgeState(state);
    const auto params = bridgeParams(vehicleClass);
    const float impact = sdie::vehicle::applyCollision(
        s, params, intendedX, intendedZ, actualX, actualZ, dt);
    state[3] = s.velX;
    state[4] = s.velZ;
    state[6] = s.driftTime;
    state[7] = s.impactShake;
    return impact;
}

float sdie_vehicle_collide(float* state, float intendedX,
                           float intendedZ, float actualX,
                           float actualZ, float dt) {
    return sdie_vehicle_collide_class(state, intendedX, intendedZ,
                                      actualX, actualZ, dt, -1);
}

int sdie_vehicle_class_for_name(const char* name) {
    if (name == nullptr) {
        return 0;
    }
    return static_cast<int>(
        sdie::vehicle::classForVehicleName(name));
}

float sdie_vehicle_top_speed(int vehicleClass) {
    return bridgeParams(vehicleClass).topSpeed;
}

} // extern "C"
