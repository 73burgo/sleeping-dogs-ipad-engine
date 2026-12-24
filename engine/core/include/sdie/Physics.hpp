#pragma once

// Physics foundation: ONE fixed-step simulation over ONE
// collision::World for every actor. Before this, the player used
// a Swift 2D circle resolver (radius 0.38, step 0.5, head 1.7,
// slope 0.55), enemies the same resolver plus a teleporting
// ground snap, crowd NPCs no world collision at all (lane anchor
// + steering, straight through stalls), the drivable car three
// sequentially-resolved circles with no yaw sweep and a
// centre-point ground sample, traffic no collision/ground at
// all, and everything integrated with variable render dt clamped
// to 0.05 s. The host-tested C++ capsule was never wired in.
//
// Now: fixed 60 Hz steps (accumulator, hitch time dropped not
// stretched), characters (player/NPC/enemy) share stepCharacter,
// vehicles move as an oriented footprint with rotation sweep and
// four-wheel ground sampling, actor-vs-actor is one circle-pair
// resolver. Coordinates: render space, +Y up, metres (see
// Collision.hpp). Original MOPP/Parkour/NavMesh internals are
// NOT decoded (FOUND only, see docs/PHYSICS-FOUNDATION.md); the
// world shapes are instance AABBs + placed-geometry triangles
// incl. the original BLOCKING/COLLISION proxies.

#include <cstdint>

#include "sdie/Collision.hpp"
#include "sdie/Math.hpp"

namespace sdie::physics {

// --- Fixed timestep ---------------------------------------------
// Deterministic simulation independent of display rate: a 30 Hz
// frame runs two steps, a 120 Hz frame runs one every other
// frame, a hitch longer than maxFrame is dropped (slow motion
// for that frame) instead of one huge tunnelling step.
struct FixedStepper {
    float stepSeconds = 1.0F / 60.0F;
    float maxFrameSeconds = 0.1F;
    float accumulator = 0.0F;

    struct Advance {
        int steps = 0;
        float alpha = 0.0F;   // accumulator/step, for interpolation
        float dropped = 0.0F; // hitch time discarded this frame
    };
    Advance advance(float frameDt) noexcept;
    void reset() noexcept { accumulator = 0.0F; }
};

// Render/physics sync helper: render position between the last
// two physics states. At the app's locked 60 Hz presentation
// alpha is ~0 and this is the current state; it exists so a
// future 120 Hz mode interpolates instead of juddering.
[[nodiscard]] Vec3 interpolate(Vec3 previous, Vec3 current,
                               float alpha) noexcept;

// --- Character (player / NPC / enemy, same body) -----------------
// OPEN: radius/height/gravity/jump/step values are technical
// COMPAT parameters, not decoded original values. They shape
// feel only; no content is invented from them. Decoding the
// original character-controller values remains open.
struct CharacterParams {
    float radius = 0.38F;  // the radius Swift always used
    float height = 1.8F;
    float stepHeight = 0.45F;
    float snapDistance = 0.5F;
    float maxSlopeCos = 0.643F; // cos(50 deg)
    float gravity = 16.0F;      // m/s^2, matches prior feel
    float jumpSpeed = 6.2F;     // m/s, matches prior feel
    float terminalVelocity = 30.0F;
    float maxWishSpeed = 20.0F; // knockback headroom, anti-teleport
};

struct CharacterState {
    Vec3 feet{};
    float velocityY = 0.0F;
    bool grounded = false;
};

struct CharacterInput {
    Vec3 wishVelocity{}; // XZ only; Y is gravity/jump owned here
    bool jump = false;
    // No fallback floor: where no original ground shape is
    // resident the character falls and the gap stays visible /
    // OPEN. An invented histogram floor would be Eigenbau, not
    // translation (Burhan's rule).
};

struct CharacterResult {
    bool hitWall = false;
    bool hitCeiling = false;
    bool steppedUp = false;
    bool landed = false; // airborne -> grounded this step
    bool truncated = false;
    Vec3 groundNormal{0.0F, 1.0F, 0.0F};
    float groundHeight = 0.0F;
};

// One fixed step. dt is subdivided internally if a caller passes
// more than 1/30 s, so gravity/jump arcs are step-rate stable.
CharacterResult stepCharacter(const collision::World& world,
                              CharacterState& state,
                              const CharacterInput& input,
                              const CharacterParams& params,
                              float dt);

// --- Vehicle footprint -------------------------------------------
// Oriented rectangle (XZ) + height interval. Forward is
// (sin yaw, cos yaw) in XZ, matching PlayableGameView and
// VehiclePhysics. Rotation is swept: substeps bound corner
// travel to 0.1 m, so swinging the nose cannot clip a corner
// through a wall the centre circle would have missed.
// Footprint dimensions must come from the original vehicle
// mesh bounds (caller-measured); the defaults here are only a
// neutral sedan-sized placeholder for tests. Height/step are
// OPEN technical parameters, not decoded originals.
struct VehicleFootprint {
    float halfLength = 2.2F;
    float halfWidth = 0.95F;
    float height = 1.5F;
    float stepHeight = 0.25F; // kerbs yes, barriers no
};

struct VehiclePose {
    Vec3 position{}; // ground centre
    float yaw = 0.0F;
};

struct VehicleMoveResult {
    VehiclePose pose{};
    bool hit = false;
    Vec3 normal{};        // XZ push-out normal of deepest hit
    float penetration = 0.0F;
    bool truncated = false;
    // Four-wheel ground sampling at the final pose.
    bool grounded = false;
    float groundY = 0.0F;
    float pitch = 0.0F; // rad, nose up positive
    float roll = 0.0F;  // rad, right side up positive
};

VehicleMoveResult moveVehicle(const collision::World& world,
                              const VehiclePose& pose, Vec3 deltaXZ,
                              float yawDelta,
                              const VehicleFootprint& footprint);

// Ground height/pitch/roll from the four wheel contact points.
// Returns false when fewer than two wheels find ground within
// tolerance of the pose height (caller keeps its last height).
bool vehicleGround(const collision::World& world,
                   const VehiclePose& pose,
                   const VehicleFootprint& footprint, float& outY,
                   float& outPitch, float& outRoll);

// --- Actor vs actor ----------------------------------------------
struct CircleBody {
    Vec3 position{}; // feet/ground centre
    float radius = 0.38F;
    float height = 1.8F;
};

// Push two overlapping XZ circles apart (height intervals must
// overlap). `shareA` is the fraction of the correction applied
// to A (0 = A immovable, e.g. a car pushing the player; 0.5 =
// equal). Returns true when they overlapped. Deterministic
// separation direction even for coincident centres.
bool resolveCirclePair(CircleBody& a, CircleBody& b,
                       float shareA) noexcept;

} // namespace sdie::physics

// --- C bridge for Swift ------------------------------------------
// One persistent world (rebuilt on streaming changes), flat
// arrays. Boxes: 6 floats (min xyz, max xyz) + 1 flag float per
// box in a parallel array; triangles: 9 floats + 1 flag float.
// Flags: 1 = solid, 2 = ground. Return 0 ok, negative invalid.
extern "C" {

int sdie_physics_world_set(const float* boxes, const float* boxFlags,
                           int boxCount, const float* triangles,
                           const float* triangleFlags,
                           int triangleCount);
void sdie_physics_world_clear(void);
int sdie_physics_world_counts(int* outBoxes, int* outTriangles);

// Fixed-step accumulator: *accumulator in/out, returns step
// count for this frame, *outAlpha = interpolation fraction.
int sdie_physics_fixed_advance(float* accumulator, float frameDt,
                               float* outAlpha);

// state in/out: feet xyz, velocityY, grounded (5 floats)
// wish: velocity xyz (y ignored); out: hitWall, hitCeiling,
// steppedUp, landed, groundHeight (5 floats)
int sdie_physics_character_step(float* state, const float* wish,
                                int jump, float dt, float* out);

// Capsule displacement move against the world (enemy/NPC).
// capsule: feet xyz, radius, height; out: feet xyz, grounded,
// hitWall, hitCeiling, steppedUp (7 floats)
int sdie_physics_move_capsule(const float* capsule,
                              const float* displacement,
                              int wasGrounded, float* out);

// Push capsule out of solid shapes; capsule in/out feet xyz,
// radius, height. Returns 1 when moved, 0 clear, negative error.
int sdie_physics_depenetrate(float* capsule);

// Ground height from ground-role shapes only. 1 found, 0 none.
int sdie_physics_ground_height(float x, float z, float referenceY,
                               float upTolerance, float downTolerance,
                               float* outHeight);

// Nearest-level ground height for lane-following actors (crowd):
// lane z is a coarse authored plane, real geo ground can sit
// metres above it (Night Market west deck +2.10 m); nearest
// level to the reference avoids stall-prop picks that a wide
// highest-pick window makes (Phase 3 Teil A). 1 found, 0 none.
int sdie_physics_ground_height_nearest(float x, float z,
                                       float referenceY,
                                       float upTolerance,
                                       float downTolerance,
                                       float* outHeight);

// pose in/out: position xyz, yaw; delta xyz (y ignored);
// footprint: halfLength, halfWidth, height, stepHeight
// out: hit, normal x, normal z, penetration, grounded, groundY,
//      pitch, roll (8 floats)
int sdie_physics_vehicle_move(float* pose, const float* delta,
                              float yawDelta, const float* footprint,
                              float* out);

// Camera raycast vs solid|ground shapes. Returns hit distance
// or -1. origin/direction: 3 floats each.
float sdie_physics_raycast(const float* origin,
                           const float* direction, float maxDistance);

} // extern "C"
