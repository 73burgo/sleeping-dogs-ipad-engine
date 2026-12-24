// Physics foundation scenarios: one World, role-filtered
// shapes, fixed timestep, shared character body, vehicle OBB.
// Synthetic shapes only; original-data inventory (MOPP/Parkour/
// NavMesh FOUND, internals OPEN) is in docs/PHYSICS-FOUNDATION.md.
#include <cmath>
#include <cstdio>
#include <vector>

#include "sdie/Collision.hpp"
#include "sdie/Physics.hpp"

namespace {
int failures = 0;
void check(bool ok, const char* name) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", name);
    if (!ok) ++failures;
}
bool near(float a, float b, float eps = 0.02F) {
    return std::fabs(a - b) <= eps;
}

using namespace sdie;
using collision::BoxShape;
using collision::ShapeGround;
using collision::ShapeSolid;
using collision::TriangleShape;
using collision::World;

TriangleShape triShape(Vec3 a, Vec3 b, Vec3 c, std::uint32_t flags) {
    TriangleShape shape{};
    shape.triangle = {a, b, c};
    shape.flags = flags;
    return shape;
}
BoxShape box(float x0, float y0, float z0, float x1, float y1, float z1,
             std::uint32_t flags = ShapeSolid | ShapeGround) {
    return {{{x0, y0, z0}, {x1, y1, z1}}, flags};
}

// Street slab top y=0 plus a wall at x>=2.
World streetAndWall() {
    World world;
    world.setShapes(
        std::vector<BoxShape>{box(-20, -1, -20, 20, 0, 20, ShapeGround),
                              box(2, 0, -5, 3, 3, 5, ShapeSolid)},
        {});
    return world;
}
} // namespace

int main() {
    // --- Fixed timestep: rate independence + hitch drop. ---
    {
        physics::FixedStepper stepper{};
        int steps30 = 0;
        for (int i = 0; i < 30; ++i) {
            steps30 += stepper.advance(1.0F / 30.0F).steps;
        }
        physics::FixedStepper stepper120{};
        int steps120 = 0;
        for (int i = 0; i < 120; ++i) {
            steps120 += stepper120.advance(1.0F / 120.0F).steps;
        }
        check(steps30 == 60 && steps120 == 60,
              "fixed step: 30Hz and 120Hz both simulate 60 steps/s");
        physics::FixedStepper hitch{};
        const auto advance = hitch.advance(1.0F);
        check(advance.steps == 6 && advance.dropped > 0.89F,
              "fixed step: 1s hitch capped at 0.1s, rest dropped");
        check(hitch.advance(0.0F).steps == 0 &&
                  hitch.advance(-1.0F).steps == 0,
              "fixed step: zero/negative dt runs no step");
        const Vec3 mid = physics::interpolate({0, 0, 0}, {2, 4, -2}, 0.5F);
        check(near(mid.x, 1) && near(mid.y, 2) && near(mid.z, -1),
              "interpolate midpoint for render sync");
    }

    // --- Roles: canopy is neither ground nor wall; ground-only
    //     slab does not block; solid-only proxy is not stood on
    //     above step height via ground query. ---
    {
        World world;
        world.setShapes(
            std::vector<BoxShape>{
                box(-20, -1, -20, 20, 0, 20, ShapeGround),
                // Awning at head height, no roles: must not lift
                // or block (the tree/awning ratchet bug).
                box(-2, 1.6F, -2, 2, 1.7F, 2, 0),
                // BLOCKING-style proxy wall, solid only.
                box(2, 0, -5, 3, 3, 5, ShapeSolid)},
            {});
        check(world.boxCount() == 2,
              "world drops role-less shapes entirely");
        physics::CharacterState state{{0, 0, 0}, 0, true};
        for (int i = 0; i < 60; ++i) {
            physics::stepCharacter(
                world, state, {{3.4F, 0, 0}, false},
                physics::CharacterParams{}, 1.0F / 60.0F);
        }
        check(state.feet.x <= 2.0F - 0.38F + 0.02F && state.grounded &&
                  near(state.feet.y, 0),
              "character slides/stops at solid proxy, stays on street");
        float height = -99;
        Vec3 normal{};
        check(world.groundHeightAt(2.5F, 0, 0, 0.45F, 4.5F,
                                   collision::Params{}, height,
                                   normal) &&
                  near(height, 0),
              "ground query ignores solid-only proxy top (no roof stand)");
    }

    // --- Character: jump arc, ceiling, landing, ledge, step. ---
    {
        World world = streetAndWall();
        physics::CharacterState state{{0, 0, 0}, 0, true};
        float apex = 0;
        bool landed = false;
        for (int i = 0; i < 120; ++i) {
            const auto result = physics::stepCharacter(
                world, state, {{0, 0, 0}, i == 0},
                physics::CharacterParams{}, 1.0F / 60.0F);
            apex = std::max(apex, state.feet.y);
            landed = landed || result.landed;
        }
        check(apex > 1.0F && apex < 1.4F && landed && state.grounded &&
                  near(state.feet.y, 0),
              "jump rises ~1.2m, lands, grounded again");
        // No double jump: jump input mid-air does nothing.
        physics::CharacterState air{{0, 1, 0}, 0, false};
        physics::stepCharacter(world, air, {{0, 0, 0}, true},
                               physics::CharacterParams{},
                               1.0F / 60.0F);
        check(air.velocityY < 0, "no double jump while airborne");
    }
    {
        // Low ceiling: head stops, no sideways teleport.
        World world;
        world.setShapes(
            std::vector<BoxShape>{box(-20, -1, -20, 20, 0, 20, ShapeGround),
                                  box(-5, 2.0F, -5, 5, 2.4F, 5, ShapeSolid)},
            {});
        physics::CharacterState state{{0, 0, 0}, 0, true};
        bool ceiling = false;
        float apex = 0;
        for (int i = 0; i < 60; ++i) {
            const auto result = physics::stepCharacter(
                world, state, {{0, 0, 0}, i == 0},
                physics::CharacterParams{}, 1.0F / 60.0F);
            ceiling = ceiling || result.hitCeiling;
            apex = std::max(apex, state.feet.y);
        }
        check(ceiling && apex <= 0.21F,
              "jump under 2.0m ceiling bonks head, feet stay low");
    }
    {
        // Walk off a ledge: grounded clears, then falls.
        World world;
        world.setShapes(
            std::vector<BoxShape>{box(-20, -1, -20, 0, 0, 20, ShapeGround),
                                  box(0, -4, -20, 20, -3, 20, ShapeGround)},
            {});
        physics::CharacterState state{{-1, 0, 0}, 0, true};
        bool becameAirborne = false;
        for (int i = 0; i < 180; ++i) {
            physics::stepCharacter(world, state, {{3.4F, 0, 0}, false},
                                   physics::CharacterParams{},
                                   1.0F / 60.0F);
            becameAirborne = becameAirborne || !state.grounded;
        }
        check(becameAirborne && state.grounded &&
                  near(state.feet.y, -3),
              "walking off 3m ledge falls and lands below");
    }
    {
        // Step-up kerb 0.3m while grounded; 1m wall blocks;
        // airborne step-up does not climb.
        World world;
        world.setShapes(
            std::vector<BoxShape>{box(-20, -1, -20, 20, 0, 20, ShapeGround),
                                  box(1, 0, -5, 6, 0.3F, 5)},
            {});
        physics::CharacterState state{{0, 0, 0}, 0, true};
        bool stepped = false;
        for (int i = 0; i < 60; ++i) {
            const auto result = physics::stepCharacter(
                world, state, {{3.4F, 0, 0}, false},
                physics::CharacterParams{}, 1.0F / 60.0F);
            stepped = stepped || result.steppedUp;
        }
        check(stepped && near(state.feet.y, 0.3F),
              "grounded step-up climbs 0.3m kerb");
    }

    // --- Tunnelling: sprint + teleport-sized displacement. ---
    {
        World world;
        world.setShapes(
            std::vector<BoxShape>{box(-50, -1, -50, 50, 0, 50, ShapeGround),
                                  // Thin railing proxy 0.05m.
                                  box(2, 0, -5, 2.05F, 1.2F, 5, ShapeSolid)},
            {});
        const auto fast = world.moveCapsule(
            {{0, 0, 0}, 0.38F, 1.8F}, {10, 0, 0}, true,
            collision::Params{});
        check(fast.feet.x <= 2.0F - 0.38F + 0.02F && fast.hitWall,
              "10m displacement cannot tunnel thin railing");
        const auto huge = world.moveCapsule(
            {{0, 0, 0}, 0.38F, 1.8F}, {500, 0, 0}, true,
            collision::Params{});
        check(huge.truncated && huge.feet.x <= 2.0F - 0.38F + 0.02F,
              "500m displacement truncated, still blocked by railing");
    }

    // --- Spawn inside geometry: shallow pushes out, deep does
    //     not teleport but is reported to spawn checks. ---
    {
        World world;
        world.setShapes(
            std::vector<BoxShape>{box(-20, -1, -20, 20, 0, 20, ShapeGround),
                                  box(-5, 0, -5, 5, 10, 5, ShapeSolid)},
            {});
        collision::Capsule inside{{0, 0, 0}, 0.38F, 1.8F};
        const bool moved = world.depenetrate(inside, collision::Params{});
        check(!moved && near(inside.feet.x, 0),
              "deep-inside building: no teleport out");
        const auto contact =
            world.deepestWallContact(inside, collision::Params{});
        check(contact.hit && contact.depth > 2.0F,
              "spawn check still sees deep penetration");
        World stall;
        stall.setShapes(
            std::vector<BoxShape>{box(-20, -1, -20, 20, 0, 20, ShapeGround),
                                  box(0.2F, 0, -1, 1.2F, 2, 1, ShapeSolid)},
            {});
        collision::Capsule shallow{{0, 0, 0}, 0.38F, 1.8F};
        check(stall.depenetrate(shallow, collision::Params{}) &&
                  shallow.feet.x <= 0.2F - 0.38F + 0.02F,
              "shallow stall overlap depenetrates (NPC steering)");
    }

    // --- Ground: ramp slope gate + triangle roles. ---
    {
        World world;
        // 30-degree ramp triangle strip, ground+solid.
        const TriangleShape ramp = triShape({0, 0, -5}, {4, 2.3F, -5}, {4, 2.3F, 5}, ShapeGround | ShapeSolid);
        const TriangleShape ramp2 = triShape({0, 0, -5}, {4, 2.3F, 5}, {0, 0, 5}, ShapeGround | ShapeSolid);
        world.setShapes({}, std::vector<TriangleShape>{ramp, ramp2});
        float height = -99;
        Vec3 normal{};
        check(world.groundHeightAt(2, 0, 1.15F, 0.5F, 0.5F,
                                   collision::Params{}, height,
                                   normal) &&
                  near(height, 1.15F, 0.05F) && normal.y > 0.8F,
              "ramp ground height interpolates with slope normal");
    }

    // --- Nearest-level ground (crowd lane snap, Phase 3):
    //     measured Night Market levels relative to lane z=0:
    //     west deck +2.10, stall prop +3.30. Highest-pick in a
    //     wide window lands on the prop; nearest-pick on deck.
    {
        World world;
        world.setShapes(
            std::vector<BoxShape>{
                box(-20, 1.10F, -20, 20, 2.10F, 20, ShapeGround),
                box(-2, 3.20F, -2, 2, 3.30F, 2, ShapeGround)},
            {});
        float height = -99;
        Vec3 normal{};
        check(world.groundHeightAt(0, 0, 0, 3.5F, 4.5F,
                                   collision::Params{}, height,
                                   normal) &&
                  near(height, 3.30F),
              "highest-pick wide window lands on stall prop");
        check(world.groundHeightNearestAt(0, 0, 0, 3.5F, 4.5F,
                                          collision::Params{}, height,
                                          normal) &&
                  near(height, 2.10F),
              "nearest-pick snaps crowd to west deck level");
        check(!world.groundHeightNearestAt(0, 0, 0, 1.0F, 4.5F,
                                           collision::Params{}, height,
                                           normal),
              "old up=1.0 crowd window misses deck (sunk NPCs)");
    }

    // --- Vehicle OBB: wall, corner rotation, kerb, ground. ---
    {
        World world;
        world.setShapes(
            std::vector<BoxShape>{box(-30, -1, -30, 30, 0, 30, ShapeGround),
                                  box(5, 0, -10, 6, 3, 10, ShapeSolid)},
            {});
        physics::VehicleFootprint footprint{};
        // Nose-first (yaw 90deg = forward +X) into the wall.
        const auto hit = physics::moveVehicle(
            world, {{0, 0, 0}, 1.5707963F}, {10, 0, 0}, 0, footprint);
        check(hit.hit && hit.pose.position.x <=
                             5.0F - footprint.halfLength + 0.05F,
              "vehicle nose stops at wall (OBB, not centre circle)");
        // Fast drive cannot tunnel the 1m wall.
        const auto fast = physics::moveVehicle(
            world, {{0, 0, 0}, 1.5707963F}, {46.0F / 60.0F, 0, 0}, 0,
            footprint);
        check(!fast.hit || fast.pose.position.x < 5.0F,
              "vehicle step at boost speed stays this side");
        // Rotation sweep: parked beside wall, swing nose into it.
        const auto swing = physics::moveVehicle(
            world, {{3.4F, 0, 0}, 0}, {0, 0, 0}, 1.2F, footprint);
        check(swing.hit && swing.pose.position.x < 3.4F,
              "rotating vehicle corner collides and pushes back");
        // Kerb 0.2m is driven over (stepHeight 0.25), barrier
        // 0.6m is not.
        World kerb;
        kerb.setShapes(
            std::vector<BoxShape>{box(-30, -1, -30, 30, 0, 30, ShapeGround),
                                  box(5, 0, -10, 6, 0.2F, 10, ShapeSolid)},
            {});
        const auto over = physics::moveVehicle(
            kerb, {{0, 0, 0}, 1.5707963F}, {8, 0, 0}, 0, footprint);
        check(!over.hit && over.pose.position.x > 6.0F,
              "vehicle drives over 0.2m kerb");
        World barrier;
        barrier.setShapes(
            std::vector<BoxShape>{box(-30, -1, -30, 30, 0, 30, ShapeGround),
                                  box(5, 0, -10, 6, 0.6F, 10, ShapeSolid)},
            {});
        const auto blocked = physics::moveVehicle(
            barrier, {{0, 0, 0}, 1.5707963F}, {8, 0, 0}, 0, footprint);
        check(blocked.hit &&
                  blocked.pose.position.x <=
                      5.0F - footprint.halfLength + 0.05F,
              "vehicle blocked by 0.6m barrier");
    }
    {
        // Four-wheel ground: slope pitch, no centre-point float.
        World world;
        const TriangleShape ramp = triShape({-10, 0, -10}, {10, 2, -10}, {10, 2, 10}, ShapeGround);
        const TriangleShape ramp2 = triShape({-10, 0, -10}, {10, 2, 10}, {-10, 0, 10}, ShapeGround);
        world.setShapes({}, std::vector<TriangleShape>{ramp, ramp2});
        float y = 0, pitch = 0, roll = 0;
        const bool ok = physics::vehicleGround(
            world, {{0, 1, 0}, 1.5707963F},
            physics::VehicleFootprint{}, y, pitch, roll);
        check(ok && near(y, 1.0F, 0.05F) && pitch > 0.05F,
              "vehicle ground averages wheels, pitch on slope");
    }

    // --- Actor pairs + camera raycast. ---
    {
        physics::CircleBody player{{0, 0, 0}, 0.38F, 1.8F};
        physics::CircleBody car{{1.0F, 0, 0}, 2.0F, 1.5F};
        check(physics::resolveCirclePair(player, car, 1.0F) &&
                  near(player.position.x, -(2.38F - 1.0F)) &&
                  near(car.position.x, 1.0F),
              "car pushes player fully (shareA=1), car unmoved");
        physics::CircleBody above{{0, 3, 0}, 0.38F, 1.8F};
        physics::CircleBody below{{0, 0, 0}, 0.38F, 1.8F};
        check(!physics::resolveCirclePair(above, below, 0.5F),
              "actors on different storeys do not collide");
        physics::CircleBody same1{{0, 0, 0}, 0.38F, 1.8F};
        physics::CircleBody same2{{0, 0, 0}, 0.38F, 1.8F};
        check(physics::resolveCirclePair(same1, same2, 0.5F) &&
                  std::isfinite(same1.position.x),
              "coincident actors separate deterministically");
    }
    {
        World world = streetAndWall();
        const float hit = world.raycast({0, 1.5F, 0}, {1, 0, 0}, 10,
                                        ShapeSolid | ShapeGround);
        check(near(hit, 2.0F, 0.01F), "camera raycast hits wall at 2m");
        const float miss = world.raycast({0, 1.5F, 0}, {-1, 0, 0}, 10,
                                         ShapeSolid);
        check(miss < 0, "camera raycast miss returns -1");
        const float inside = world.raycast({2.5F, 1.5F, 0}, {1, 0, 0},
                                           10, ShapeSolid);
        check(inside < 0, "raycast from inside prop does not collapse");
    }

    // --- C bridge roundtrip (Swift path). ---
    {
        const float boxes[12] = {-20, -1, -20, 20, 0, 20,
                                 2,   0,  -5,  3,  3, 5};
        const float flags[2] = {2, 1};
        check(sdie_physics_world_set(boxes, flags, 2, nullptr, nullptr,
                                     0) == 0,
              "bridge world set");
        float state[5] = {0, 0, 0, 0, 1};
        const float wish[3] = {7.6F, 0, 0};
        float out[5] = {};
        for (int i = 0; i < 60; ++i) {
            sdie_physics_character_step(state, wish, 0, 1.0F / 60.0F,
                                        out);
        }
        check(state[0] <= 2.0F - 0.38F + 0.02F && state[4] == 1.0F,
              "bridge character sprint stops at wall, grounded");
        float accumulator = 0;
        float alpha = 0;
        check(sdie_physics_fixed_advance(&accumulator, 1.0F / 30.0F,
                                         &alpha) == 2,
              "bridge fixed advance: 30Hz frame = 2 steps");
        sdie_physics_world_clear();
        int boxCount = -1, triCount = -1;
        sdie_physics_world_counts(&boxCount, &triCount);
        check(boxCount == 0 && triCount == 0, "bridge world clear");
    }

    std::printf(failures == 0 ? "ALL PASS\n" : "%d FAILURES\n", failures);
    return failures == 0 ? 0 : 1;
}
