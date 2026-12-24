// Standalone tests for sdie::vehicle (VehiclePhysics 2.4.0).
// Build with:
//   c++ -std=c++20 -I engine/core/include
//       engine/core/src/VehiclePhysics.cpp
//       tests/unit/VehiclePhysicsTests.cpp -o /tmp/vehicle_tests
// Also wired into CMake as sdie_vehicle_tests.

#include "sdie/VehiclePhysics.hpp"

#include <cmath>
#include <iostream>
#include <string_view>

namespace {

bool check(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        return false;
    }
    return true;
}

using namespace sdie::vehicle;

// Simulate free driving (no collision): integrate position here the
// way the Swift layer does after moveWithCollision.
StepResult drive(State& s, const Input& in, float seconds) {
    const Params params;
    StepResult result{};
    const float dt = 1.0f / 60.0f;
    const int steps = static_cast<int>(seconds / dt);
    for (int i = 0; i < steps; ++i) {
        result = step(s, params, in, dt);
        s.x += result.deltaX;
        s.z += result.deltaZ;
    }
    return result;
}

} // namespace

int main() {
    bool passed = true;
    const Params params;

    // Acceleration: full throttle reaches a plausible sedan speed,
    // never exceeds top speed, and boost goes faster.
    {
        State s;
        Input in;
        in.throttle = 1.0f;
        const auto r = drive(s, in, 3.0f);
        passed &= check(r.speed > 18.0f && r.speed < 30.0f,
                        "0-3s full throttle speed plausible");
        const auto top = drive(s, in, 20.0f);
        passed &= check(top.speed <= params.topSpeed + 0.5f &&
                            top.speed > params.topSpeed - 3.0f,
                        "settles near top speed");
        passed &= check(top.fovKick > 0.9f, "fov kick at top speed");
        // Boost has no decoded original field and is disabled
        // (FINAL RESET): boost input must not raise top speed.
        State boosted;
        in.boost = true;
        const auto rb = drive(boosted, in, 25.0f);
        passed &= check(rb.speed <= params.topSpeed + 0.5f,
                        "boost inert without original data");
    }

    // Braking: negative throttle stops the car quickly and only then
    // reverses, capped at reverse top speed.
    {
        State s;
        Input gas;
        gas.throttle = 1.0f;
        drive(s, gas, 4.0f);
        Input brake;
        brake.throttle = -1.0f;
        const auto stopped = drive(s, brake, 2.5f);
        passed &= check(std::abs(stopped.speed) < 6.0f,
                        "brake sheds speed fast");
        const auto reversed = drive(s, brake, 6.0f);
        passed &= check(reversed.speed < -4.0f &&
                            reversed.speed >=
                                -params.reverseTopSpeed - 0.1f,
                        "reverse capped");
    }

    // Steering sign matches the pre-2.4 Swift code: stick right (+1)
    // decreases yaw while driving forward; reversing flips it.
    {
        State s;
        s.yaw = 3.14159265f;
        Input in;
        in.throttle = 0.6f;
        in.steer = 1.0f;
        drive(s, in, 1.5f);
        passed &= check(s.yaw < 3.14159265f - 0.15f,
                        "steer right decreases yaw forward");
        State r;
        r.yaw = 0.0f;
        Input rev;
        rev.throttle = -1.0f;
        rev.steer = 1.0f;
        drive(r, rev, 2.0f);
        passed &= check(r.yaw > 0.1f, "steer right increases yaw "
                                      "in reverse");
    }

    // Speed-sensitive steering: same stick input turns far less at
    // top speed than in town (stability), but still turns.
    {
        State slow;
        Input in;
        in.throttle = 0.35f;
        in.steer = 1.0f;
        drive(slow, in, 3.0f);
        State fast;
        Input gas;
        gas.throttle = 1.0f;
        drive(fast, gas, 15.0f);
        const float yawBefore = fast.yaw;
        Input steerOnly;
        steerOnly.throttle = 1.0f;
        steerOnly.steer = 1.0f;
        drive(fast, steerOnly, 1.0f);
        const float fastTurn = std::abs(fast.yaw - yawBefore);
        passed &= check(std::abs(slow.steerAngle) >
                            std::abs(fast.steerAngle) * 1.8f,
                        "steering angle shrinks with speed");
        passed &= check(fastTurn > 0.05f && fastTurn < 0.9f,
                        "high-speed turn rate bounded");
    }

    // Handbrake drift: slip angle grows, car keeps most speed, and
    // releasing the handbrake restores grip (slip decays).
    {
        State s;
        Input gas;
        gas.throttle = 1.0f;
        drive(s, gas, 5.0f);
        Input drift;
        drift.throttle = 0.7f;
        drift.steer = 1.0f;
        drift.handbrake = true;
        const auto r = drive(s, drift, 0.8f);
        passed &= check(r.drifting, "handbrake + steer drifts");
        passed &= check(r.slipAngle > 0.15f,
                        "drift builds slip angle");
        passed &= check(s.driftTime > 0.5f, "drift time tracked");
        Input recover;
        recover.throttle = 0.7f;
        const auto after = drive(s, recover, 1.2f);
        passed &= check(after.slipAngle < r.slipAngle * 0.5f,
                        "grip returns after handbrake");
    }

    // Collision: head-on wall kills forward speed with a small
    // bounce and shake; a glancing scrape keeps tangential speed;
    // an unobstructed move is untouched.
    {
        State s;
        s.yaw = 0.0f; // forward = +z
        s.velZ = 20.0f;
        const float impact = applyCollision(
            s, params, 0.0f, 0.33f, 0.0f, 0.02f, 1.0f / 60.0f);
        passed &= check(impact > 15.0f, "head-on impact reported");
        passed &= check(s.velZ < 0.0f && s.velZ > -6.0f,
                        "head-on bounce is small");
        passed &= check(s.impactShake > 0.5f, "impact shake set");

        State scrape;
        scrape.yaw = 0.0f;
        scrape.velX = 6.0f;
        scrape.velZ = 18.0f;
        applyCollision(scrape, params, 0.1f, 0.3f, 0.1f, 0.05f,
                       1.0f / 60.0f);
        passed &= check(scrape.velX > 3.0f,
                        "scrape keeps tangential speed");
        passed &= check(std::abs(scrape.velZ) < 4.0f,
                        "scrape kills into-wall speed");

        State free;
        free.velZ = 10.0f;
        const float none = applyCollision(
            free, params, 0.0f, 0.16f, 0.0f, 0.16f, 1.0f / 60.0f);
        passed &= check(none == 0.0f && free.velZ == 10.0f,
                        "unobstructed move untouched");
    }

    // Coast-down and standstill: no throttle settles to exactly 0,
    // steering at standstill does not rotate the car.
    {
        State s;
        Input gas;
        gas.throttle = 1.0f;
        drive(s, gas, 2.0f);
        Input coast;
        const auto r = drive(s, coast, 30.0f);
        passed &= check(r.speed == 0.0f, "coast settles to zero");
        const float yaw = s.yaw;
        Input steerOnly;
        steerOnly.steer = 1.0f;
        drive(s, steerOnly, 1.0f);
        passed &= check(std::abs(s.yaw - yaw) < 0.001f,
                        "no rotation at standstill");
    }

    // C bridge round-trips the flat state arrays.
    {
        float state[8] = {0, 0, 0, 0, 0, 0, 0, 0};
        float out[7] = {};
        for (int i = 0; i < 180; ++i) {
            sdie_vehicle_step(state, 1.0f / 60.0f, 1.0f, 0.0f, 0, 0,
                              out);
            state[0] += out[0];
            state[1] += out[1];
        }
        passed &= check(out[2] > 15.0f && state[1] > 20.0f,
                        "C bridge drives forward");
        const float impact = sdie_vehicle_collide(
            state, 0.0f, 0.4f, 0.0f, 0.0f, 1.0f / 60.0f);
        passed &= check(impact > 10.0f && state[4] < 2.0f,
                        "C bridge collision stops car");
    }

    // Handling table (2.5.0, decoded from Global.big entry 421
    // Vehicles-*Properties): class ordering must match the data
    // (sports fastest/grippiest, truck slowest/heaviest, sedan
    // near the 2.4.0 defaults), names map to classes, unknown
    // names fall back to sedan.
    {
        const auto sedan = paramsForClass(VehicleClass::Sedan);
        const auto sports = paramsForClass(VehicleClass::Sports);
        const auto truck = paramsForClass(VehicleClass::Truck);
        const auto limo = paramsForClass(VehicleClass::Limo);
        const auto bike = paramsForClass(VehicleClass::Bike);
        const auto scooter = paramsForClass(VehicleClass::Scooter);
        passed &= check(sedan.massKg == 2000.0f &&
                            truck.massKg == 8000.0f &&
                            scooter.massKg == 450.0f,
                        "decoded masses");
        passed &= check(sports.topSpeed > sedan.topSpeed &&
                            sedan.topSpeed > truck.topSpeed &&
                            truck.topSpeed > 24.0f &&
                            truck.topSpeed < 26.0f,
                        "decoded top speeds (135/130/90 km/h)");
        passed &= check(sports.engineAccel > sedan.engineAccel &&
                            sedan.engineAccel > truck.engineAccel,
                        "power index accel ordering");
        passed &= check(sports.gripNormal > sedan.gripNormal &&
                            sedan.gripNormal > 8.5f &&
                            sedan.gripNormal < 9.5f,
                        "friction grip, sedan = 2.4 feel");
        passed &= check(sedan.brakeDecel > 13.0f &&
                            sedan.brakeDecel < 17.0f &&
                            truck.brakeDecel < sedan.brakeDecel,
                        "brake torque ordering");
        passed &= check(limo.massKg == 2800.0f &&
                            limo.engineAccel < sedan.engineAccel,
                        "limo heavier and slower than sedan");
        passed &= check(bike.topSpeed > scooter.topSpeed &&
                            bike.wheelBase < sedan.wheelBase,
                        "bike vs scooter");
        passed &= check(
            classForVehicleName("LIMO01_MT00_BODY_A") ==
                    VehicleClass::Limo &&
                classForVehicleName("CUNGSAU01") ==
                    VehicleClass::Truck &&
                classForVehicleName("Blast") ==
                    VehicleClass::Sports &&
                classForVehicleName("CS750R01") ==
                    VehicleClass::Bike &&
                classForVehicleName("CopSUV") ==
                    VehicleClass::Suv &&
                classForVehicleName("625MHC01") ==
                    VehicleClass::Sedan &&
                classForVehicleName("unknown-thing") ==
                    VehicleClass::Sedan,
            "name to class mapping with sedan fallback");
        // Every class drives sanely: reaches near its decoded top
        // speed, never far beyond boost top speed.
        for (int id = 0;
             id < static_cast<int>(VehicleClass::Count); ++id) {
            const auto p = paramsForClass(
                static_cast<VehicleClass>(id));
            State s;
            Input in;
            in.throttle = 1.0f;
            const float dt = 1.0f / 60.0f;
            StepResult r{};
            for (int i = 0; i < 60 * 30; ++i) {
                r = step(s, p, in, dt);
                s.x += r.deltaX;
                s.z += r.deltaZ;
            }
            passed &= check(r.speed > p.topSpeed - 3.0f &&
                                r.speed <= p.topSpeed + 0.5f,
                            "class settles near decoded top speed");
        }
        // C bridge class variants + name lookup.
        passed &= check(sdie_vehicle_class_for_name("LIMO01") == 6 &&
                            sdie_vehicle_class_for_name(nullptr) == 0,
                        "C bridge class lookup");
        passed &= check(sdie_vehicle_top_speed(4) > 24.0f &&
                            sdie_vehicle_top_speed(4) < 26.0f &&
                            sdie_vehicle_top_speed(99) ==
                                sedan.topSpeed,
                        "C bridge top speed, invalid = sedan");
        float state[8] = {0, 0, 0, 0, 0, 0, 0, 0};
        float out[7] = {};
        for (int i = 0; i < 60 * 20; ++i) {
            sdie_vehicle_step_class(state, 1.0f / 60.0f, 1.0f,
                                    0.0f, 0, 0, 4, out);
            state[0] += out[0];
            state[1] += out[1];
        }
        passed &= check(out[2] > 20.0f && out[2] < 26.0f,
                        "C bridge truck capped at 90 km/h");
    }

    if (passed) {
        std::cout << "VehiclePhysics tests passed\n";
        return 0;
    }
    return 1;
}
