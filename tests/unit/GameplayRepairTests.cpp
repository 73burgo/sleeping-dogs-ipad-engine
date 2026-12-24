// Regression tests for the Teil B gameplay repair pass:
// CombatAI (civilian rule, de-aggro, leash, NaN safety, weapon
// foundation), Crowd (panic decisions, vehicle jump-aside,
// ground height, density, rejoin flow), VehiclePhysics (boost
// release, NaN inputs, yaw wrap, shallow scrape).
//
// Standalone: g++ -std=c++20 -Iengine/core/include
//   engine/core/src/CombatAI.cpp engine/core/src/Crowd.cpp
//   engine/core/src/VehiclePhysics.cpp
//   tests/unit/GameplayRepairTests.cpp -o /tmp/gameplay_tests
// TODO(parent): wire into CMakeLists.txt as sdie_gameplay_tests
// (CMake was outside the Teil B file ownership).

#include "sdie/CombatAI.hpp"
#include "sdie/Crowd.hpp"
#include "sdie/VehiclePhysics.hpp"

#include <cmath>
#include <iostream>
#include <limits>

namespace {
bool check(bool ok, const char* name) {
    if (!ok) {
        std::cerr << "FAILED: " << name << '\n';
    }
    return ok;
}
const float kNaN = std::numeric_limits<float>::quiet_NaN();
} // namespace

int main() {
    bool passed = true;
    using namespace sdie;

    // --- Combat: civilians never attack, even when hit. ---
    {
        combat::Enemy civilian;
        for (int i = 0; i < 50; ++i) {
            const auto r = combat::stepEnemy(
                civilian, 0.1F, 1.2F, false, true, 0.0F, false);
            passed &= check(r.state == combat::EnemyState::Idle &&
                                r.damageToPlayer == 0.0F,
                            "civilian proximity never aggros");
        }
        // Wei punches him: stagger, then stand down, no retaliation.
        combat::stepEnemy(civilian, 0.1F, 1.2F, false, true, 7.0F,
                          false);
        passed &= check(civilian.state == combat::EnemyState::HitStun,
                        "hit civilian staggers");
        float damage = 0.0F;
        for (int i = 0; i < 50; ++i) {
            damage += combat::stepEnemy(civilian, 0.1F, 1.2F, false,
                                        true, 0.0F, false)
                          .damageToPlayer;
        }
        passed &= check(civilian.state == combat::EnemyState::Idle &&
                            damage == 0.0F,
                        "hit civilian stands down, never attacks");
        // Counter flag alone on a civilian is ignored.
        combat::Enemy bystander;
        combat::stepEnemy(bystander, 0.1F, 1.2F, false, true, 0.0F,
                          true);
        passed &= check(bystander.health == 100.0F &&
                            bystander.state == combat::EnemyState::Idle,
                        "counter flag on civilian ignored");
    }
    // --- Combat: de-aggro / leash / NaN safety. ---
    {
        combat::Enemy e;
        e.state = combat::EnemyState::Telegraph;
        e.stateTime = 0.5F;
        const auto r =
            combat::stepEnemy(e, 0.1F, 1.8F, false, true, 0.0F, false);
        passed &= check(r.state == combat::EnemyState::Idle &&
                            r.damageToPlayer == 0.0F,
                        "de-aggro cancels telegraph strike");
        combat::Enemy chaser;
        chaser.state = combat::EnemyState::Approach;
        passed &= check(
            combat::stepEnemy(chaser, 0.1F, 80.0F, true, true, 0.0F,
                              false)
                    .state == combat::EnemyState::Idle,
            "leash ends escaped chase");
        combat::Enemy hitch;
        hitch.state = combat::EnemyState::Telegraph;
        combat::stepEnemy(hitch, kNaN, kNaN, true, true, kNaN, false);
        passed &= check(std::isfinite(hitch.stateTime) &&
                            std::isfinite(hitch.health),
                        "NaN frame does not poison enemy");
        // Bridge guards.
        float in[7] = {100, 99, 0, 0, 1, 0, 0};
        float out[13] = {};
        sdie_combat_step(in, 0.1F, 1.8F, 0, 1, 0.0F, 0, out);
        passed &= check(out[1] == 0.0F, "bridge bad state -> Idle");
        sdie_combat_step(nullptr, 0.1F, 1.8F, 0, 1, 0.0F, 0, out);
        sdie_combat_step(in, 0.1F, 1.8F, 0, 1, 0.0F, 0, nullptr);
    }
    // --- Weapon foundation: inert without decoded params. ---
    {
        combat::WeaponState w;
        w.ammoInMagazine = 10;
        w.reserveAmmo = 20;
        const combat::WeaponParams undecoded{};
        const auto r = combat::stepWeapon(w, undecoded, 0.1F, true,
                                          false, 5.0F, 0.0F, 0.3F, 0.5F);
        passed &= check(!r.fired && w.ammoInMagazine == 10,
                        "undecoded weapon is inert (no fake gun)");
    }
    {
        combat::WeaponParams p;
        p.damage = 30.0F;
        p.range = 40.0F;
        p.fireInterval = 0.15F;
        p.magazineSize = 6;
        p.reloadTime = 1.2F;
        p.spreadRad = 0.0F;
        p.automatic = false;
        combat::WeaponState w;
        w.ammoInMagazine = 2;
        w.reserveAmmo = 10;
        auto r = combat::stepWeapon(w, p, 0.016F, true, false, 10.0F,
                                    0.0F, 0.3F, 0.5F);
        passed &= check(r.fired && r.hit && r.damage == 30.0F &&
                            w.ammoInMagazine == 1,
                        "weapon fires and hits centred target");
        // Semi-auto: holding does not refire (dt clamps to
        // 0.1 s per step, so step frames like the game does).
        combat::stepWeapon(w, p, 0.1F, true, false, 10.0F, 0.0F,
                           0.3F, 0.5F);
        r = combat::stepWeapon(w, p, 0.1F, true, false, 10.0F, 0.0F,
                               0.3F, 0.5F);
        passed &= check(!r.fired, "semi-auto needs trigger release");
        // Out of range: fires, cannot hit.
        combat::stepWeapon(w, p, 0.016F, false, false, 10.0F, 0.0F,
                           0.3F, 0.5F);
        r = combat::stepWeapon(w, p, 0.016F, true, false, 90.0F, 0.0F,
                               0.3F, 0.5F);
        passed &= check(r.fired && !r.hit, "weapon range cutoff");
        // Empty + trigger with reserve starts reload; reload
        // blocks fire and refills from reserve.
        combat::stepWeapon(w, p, 0.016F, false, false, 10.0F, 0.0F,
                           0.3F, 0.5F);
        combat::stepWeapon(w, p, 0.1F, false, false, 10.0F, 0.0F,
                           0.3F, 0.5F);
        r = combat::stepWeapon(w, p, 0.1F, true, false, 10.0F, 0.0F,
                               0.3F, 0.5F);
        passed &= check(r.reloadStarted && !r.fired,
                        "empty trigger starts reload");
        bool finished = false;
        for (int i = 0; i < 30 && !finished; ++i) {
            finished = combat::stepWeapon(w, p, 0.1F, false, false,
                                          10.0F, 0.0F, 0.3F, 0.5F)
                           .reloadFinished;
        }
        passed &= check(finished && w.ammoInMagazine == 6 &&
                            w.reserveAmmo == 4,
                        "reload refills from reserve");
        // Spread can miss a small disc; centred spread hits.
        p.spreadRad = 0.05F;
        w.cooldown = 0.0F;
        r = combat::stepWeapon(w, p, 0.016F, true, false, 20.0F, 0.0F,
                               0.3F, 1.0F);
        passed &= check(r.fired && !r.hit, "spread deviation can miss");
    }

    // --- Crowd: sanitising, density, panic behaviour. ---
    {
        crowd::Crowd c;
        passed &= check(
            c.addSegment({{kNaN, 0}, {10, 0}, 0, 3,
                          crowd::SegmentKind::Sidewalk}) == -1,
            "crowd rejects NaN segment");
        c.configure(kNaN, kNaN, kNaN);
        passed &= check(std::isfinite(c.config().densityPer100m) &&
                            std::isfinite(c.config().minSpawnDistance),
                        "crowd NaN configure sanitised");
    }
    {
        // One long segment clipping the ring must not pin the
        // target at the cap.
        crowd::Config cfg;
        cfg.maxPeds = 48;
        cfg.seed = 5;
        cfg.densityPer100m = 9.0F; // test fixture, runtime is 0
        crowd::Crowd c(cfg);
        c.addSegment({{-500, 54}, {500, 54}, 0, 3,
                      crowd::SegmentKind::Sidewalk});
        const auto stats = c.step(1.0F / 30, {0, 0}, 0, {0, 0},
                                  nullptr, 0);
        passed &= check(stats.target < 10,
                        "density counts ring-clipped length only");
    }
    {
        crowd::Config cfg;
        cfg.maxPeds = 500; // clamps to the 96 hard cap
        cfg.seed = 42;
        cfg.densityPer100m = 9.0F;
        cfg.marketDensityBoost = 2.2F;
        crowd::Crowd c(cfg);
        for (int i = -2; i <= 2; ++i) {
            const float p = static_cast<float>(i) * 30.0F;
            c.addSegment({{-90, p}, {90, p}, 10, 3,
                          crowd::SegmentKind::Sidewalk});
            c.addSegment({{p, -90}, {p, 90}, 10, 3,
                          crowd::SegmentKind::Sidewalk});
        }
        c.addSegment({{-60, 8}, {60, 8}, 10, 5,
                      crowd::SegmentKind::Market});
        for (int f = 0; f < 240; ++f) {
            c.step(1.0F / 30, {0, 0}, 10, {0, 0}, nullptr, 0);
        }
        passed &= check(c.activeCount() >= 24, "crowd populates");
        // Combat outer ring: one decision per cooldown, so a
        // sustained fight does not empty the whole ring.
        const crowd::Threat fight{crowd::ThreatKind::Combat, {0, 0},
                                  {0, 0}, 26.0F};
        int fleeing = 0;
        for (int f = 0; f < 30; ++f) {
            fleeing = std::max(
                fleeing,
                c.step(1.0F / 30, {0, 0}, 10, {0, 0}, &fight, 1)
                    .fleeing);
        }
        passed &= check(fleeing >= 3 && fleeing < c.activeCount(),
                        "combat panic: inner flees, outer watches");
        // Fleeing peds keep their own ground height even if Wei
        // is far above them.
        bool heightKept = true;
        for (const auto& ped : c.peds()) {
            if (ped.active && ped.state == crowd::PedState::Flee) {
                heightKept &= std::abs(ped.z - 10.0F) < 1.5F;
            }
        }
        passed &= check(heightKept, "fleeing ped keeps ground height");
        // Calm down + rejoin restores flow lateral (not all zero).
        for (int f = 0; f < 30 * 14; ++f) {
            c.step(1.0F / 30, {0, 0}, 10, {0, 0}, nullptr, 0);
        }
        int lateralised = 0;
        int walking = 0;
        for (const auto& ped : c.peds()) {
            if (ped.active && ped.state == crowd::PedState::Walk) {
                ++walking;
                if (std::abs(ped.lateral) > 0.05F) {
                    ++lateralised;
                }
            }
        }
        passed &= check(walking > 0 && lateralised > walking / 2,
                        "rejoin restores flow lateral");
        // Walk speed stays in pedestrian range.
        bool speedSane = true;
        for (const auto& ped : c.peds()) {
            if (ped.active) {
                speedSane &= ped.walkSpeed <= 2.2F;
            }
        }
        passed &= check(speedSane, "walk speed pedestrian range");
    }
    {
        // Vehicle jump-aside is perpendicular, and reaction
        // distance scales with car speed.
        crowd::Config cfg;
        cfg.seed = 3;
        cfg.minSpawnDistance = 4.0F;
        cfg.densityPer100m = 9.0F;
        crowd::Crowd c(cfg);
        c.addSegment({{-60, 0}, {60, 0}, 0, 3,
                      crowd::SegmentKind::Sidewalk});
        for (int f = 0; f < 300; ++f) {
            c.step(1.0F / 30, {0, 0}, 0, {0, 0}, nullptr, 0);
        }
        const crowd::Threat car{crowd::ThreatKind::Vehicle, {-25, 0},
                                {16, 0}, 14.0F};
        bool anyFlee = false;
        bool perpendicular = true;
        for (int f = 0; f < 10; ++f) {
            c.step(1.0F / 30, {0, 0}, 0, {0, 0}, &car, 1);
            for (const auto& ped : c.peds()) {
                if (ped.active &&
                    ped.state == crowd::PedState::Flee) {
                    anyFlee = true;
                    // Mostly sideways (|y| component dominates).
                    perpendicular &=
                        std::abs(ped.fleeDir.y) >
                        std::abs(ped.fleeDir.x);
                }
            }
        }
        passed &= check(anyFlee && perpendicular,
                        "vehicle panic jumps perpendicular");
    }

    // --- NPC foundation (FINAL RESET B): translator rule,
    // hostility gate, density accounting, spread, remap. ---
    {
        // Default density 0: spawning disabled until original
        // TrueCrowd data is decoded (no invented population).
        crowd::Crowd c;
        c.addSegment({{-90, 20}, {90, 20}, 0, 3,
                      crowd::SegmentKind::Sidewalk});
        const auto stats = c.step(1.0F / 30, {0, 0}, 0, {0, 0},
                                  nullptr, 0);
        passed &= check(stats.target == 0 && stats.active == 0,
                        "crowd disabled without original density");
        // Duplicate / reversed pieces are rejected so lane
        // length is never double-counted.
        passed &= check(
            c.addSegment({{-90, 20}, {90, 20}, 0, 3,
                          crowd::SegmentKind::Sidewalk}) == -1 &&
                c.addSegment({{90, 20}, {-90, 20}, 0, 3,
                              crowd::SegmentKind::Sidewalk}) == -1 &&
                c.segmentCount() == 1,
            "crowd rejects duplicate segments");
    }
    {
        // Annulus accounting: segment through the centre,
        // length in 55 m ring = 110 m, inside the 16 m
        // no-spawn circle = 32 m, annulus = 78 m; density
        // 10/100 m -> target 8, not the old full-circle 11.
        crowd::Config cfg;
        cfg.seed = 7;
        cfg.densityPer100m = 10.0F;
        crowd::Crowd c(cfg);
        c.addSegment({{-90, 0}, {90, 0}, 0, 3,
                      crowd::SegmentKind::Sidewalk});
        const auto stats = c.step(1.0F / 30, {0, 0}, 0, {0, 0},
                                  nullptr, 0);
        passed &= check(stats.target == 8,
                        "density counts spawn annulus only");
    }
    {
        // Occupancy spread: two parallel directed lanes both
        // receive peds; neither carries the whole population.
        crowd::Config cfg;
        cfg.seed = 11;
        cfg.maxPeds = 48;
        cfg.densityPer100m = 20.0F;
        crowd::Crowd c(cfg);
        crowd::Segment a;
        a.a = {-90, 25}; a.b = {90, 25}; a.width = 1.5F;
        a.directed = true;
        crowd::Segment b;
        b.a = {90, 28}; b.b = {-90, 28}; b.width = 1.5F;
        b.directed = true;
        c.addSegment(a);
        c.addSegment(b);
        for (int f = 0; f < 600; ++f) {
            c.step(1.0F / 30, {0, 0}, 0, {0, 0}, nullptr, 0);
        }
        int perSegment[2] = {0, 0};
        for (const auto& ped : c.peds()) {
            if (ped.active && ped.segment >= 0 && ped.segment < 2) {
                ++perSegment[ped.segment];
            }
        }
        passed &= check(perSegment[0] >= 3 && perSegment[1] >= 3,
                        "spawns spread over resident lanes");
        // Segment-window remap: identical pieces re-registered
        // keep peds walking instead of mass-rejoining.
        const int before = c.activeCount();
        c.beginSegmentReplace();
        c.addSegment(a);
        c.addSegment(b);
        c.step(1.0F / 30, {0, 0}, 0, {0, 0}, nullptr, 0);
        int walking = 0;
        int rejoining = 0;
        for (const auto& ped : c.peds()) {
            if (!ped.active) continue;
            walking += ped.state == crowd::PedState::Walk ? 1 : 0;
            rejoining += ped.state == crowd::PedState::Rejoin ? 1 : 0;
        }
        passed &= check(before > 0 && walking >= before - 2 &&
                            rejoining <= 2,
                        "segment remap keeps crowd walking");
    }
    {
        // Persistent separation + follow: on one directed
        // lane, walkers do not end up stacked on each other.
        crowd::Config cfg;
        cfg.seed = 13;
        cfg.maxPeds = 32;
        cfg.densityPer100m = 20.0F;
        crowd::Crowd c(cfg);
        crowd::Segment seg;
        seg.a = {-90, 25}; seg.b = {90, 25}; seg.width = 1.5F;
        seg.directed = true;
        c.addSegment(seg);
        for (int f = 0; f < 900; ++f) {
            c.step(1.0F / 30, {0, 0}, 0, {0, 0}, nullptr, 0);
        }
        float minPair = 1e9F;
        const auto& peds = c.peds();
        for (std::size_t i = 0; i < peds.size(); ++i) {
            if (!peds[i].active ||
                peds[i].state != crowd::PedState::Walk) continue;
            for (std::size_t j = i + 1; j < peds.size(); ++j) {
                if (!peds[j].active ||
                    peds[j].state != crowd::PedState::Walk) continue;
                const float dx = peds[i].pos.x - peds[j].pos.x;
                const float dy = peds[i].pos.y - peds[j].pos.y;
                minPair = std::min(minPair, std::sqrt(dx * dx + dy * dy));
            }
        }
        passed &= check(c.activeCount() >= 6 && minPair > 0.25F,
                        "walkers separate instead of stacking");
    }
    {
        // Hostility gate: designation AND reason required;
        // civilians never attack through the gated overload.
        using namespace combat;
        passed &= check(!mayAggro(Hostility{}),
                        "hostility gate: default never hostile");
        passed &= check(!mayAggro(Hostility{false,
                                            AggroReason::MissionScript}),
                        "hostility gate: civilian with reason safe");
        passed &= check(!mayAggro(Hostility{true, AggroReason::None}),
                        "hostility gate: designated without reason safe");
        passed &= check(mayAggro(Hostility{true,
                                           AggroReason::MissionObjective}),
                        "hostility gate: mission hostile may aggro");
        passed &= check(sdie_combat_may_aggro(0, 1) == 0 &&
                            sdie_combat_may_aggro(1, 0) == 0 &&
                            sdie_combat_may_aggro(1, 99) == 0 &&
                            sdie_combat_may_aggro(1, 2) == 1,
                        "hostility gate bridge");
        Enemy civilian;
        float damage = 0.0F;
        for (int i = 0; i < 100; ++i) {
            damage += stepEnemy(civilian, 0.1F, 1.2F,
                                Hostility{false,
                                          AggroReason::MissionScript},
                                true, i == 10 ? 7.0F : 0.0F, false)
                          .damageToPlayer;
        }
        passed &= check(damage == 0.0F &&
                            civilian.state == EnemyState::Idle,
                        "gated civilian never attacks, even hit");
    }

    // --- Vehicle: overspeed decay, NaN, yaw, scrape. ---
    // Boost itself is disabled (no decoded original field,
    // FINAL RESET); the decay path is exercised with explicit
    // overspeed params so a future decoded boost field does
    // not reintroduce the hard cut.
    {
        auto p =
            vehicle::paramsForClass(vehicle::VehicleClass::Sedan);
        p.boostTopSpeed = p.topSpeed * 1.18F;
        p.boostAccelScale = 1.35F;
        vehicle::State s;
        vehicle::Input in;
        in.throttle = 1.0F;
        in.boost = true;
        vehicle::StepResult r;
        for (int i = 0; i < 60 * 25; ++i) {
            r = vehicle::step(s, p, in, 1.0F / 60);
        }
        const float boosted = r.speed;
        in.boost = false;
        r = vehicle::step(s, p, in, 1.0F / 60);
        passed &= check(boosted > p.topSpeed + 2.0F &&
                            r.speed > boosted - 0.5F,
                        "boost release decays, no hard cut");
        for (int i = 0; i < 60 * 20; ++i) {
            r = vehicle::step(s, p, in, 1.0F / 60);
        }
        passed &= check(r.speed <= p.topSpeed + 0.5F &&
                            r.speed > p.topSpeed - 3.0F,
                        "settles back at decoded top speed");
    }
    {
        vehicle::State s;
        vehicle::Input in;
        in.throttle = kNaN;
        in.steer = kNaN;
        const auto r = vehicle::step(s, vehicle::Params{}, in,
                                     1.0F / 60);
        passed &= check(std::isfinite(r.speed) &&
                            std::abs(r.speed) < 0.01F &&
                            std::abs(s.steerAngle) < 0.01F,
                        "NaN throttle/steer are neutral");
        vehicle::State spin;
        vehicle::Input circle;
        circle.throttle = 0.6F;
        circle.steer = 1.0F;
        for (int i = 0; i < 60 * 120; ++i) {
            vehicle::step(spin, vehicle::Params{}, circle, 1.0F / 60);
        }
        passed &= check(std::abs(spin.yaw) <= 3.1416F,
                        "yaw stays normalised");
        vehicle::State scrape;
        scrape.velX = 20.0F;
        scrape.velZ = 2.0F;
        const float impact = vehicle::applyCollision(
            scrape, vehicle::Params{}, 0.33F, 0.033F, 0.33F, 0.0F,
            1.0F / 60);
        passed &= check(impact > 0.0F && scrape.velZ < 0.5F &&
                            scrape.velX > 15.0F,
                        "shallow scrape kills into-wall speed");
        vehicle::State nanCar;
        nanCar.velZ = 10.0F;
        passed &= check(vehicle::applyCollision(
                            nanCar, vehicle::Params{}, kNaN, 0, 0, 0,
                            1.0F / 60) == 0.0F &&
                            nanCar.velZ == 10.0F,
                        "NaN collision displacement ignored");
    }

    if (passed) {
        std::cout << "Gameplay repair tests passed\n";
        return 0;
    }
    return 1;
}
