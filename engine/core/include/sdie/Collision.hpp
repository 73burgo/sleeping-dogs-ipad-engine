#pragma once

// Collision 2.0.0: player capsule vs. instance AABBs + merged-geo
// triangles, with step-up, ground snap and wall slide.
//
// Coordinate convention: engine/render space, +Y up, metres. Game data
// is x/y ground plane with z up; the caller converts once when building
// the flat arrays (render = (x, z, -y) relative to the scene origin,
// exactly like gameToRender in PlayableGameView.swift). Everything in
// this module then works in the same space as the Swift player state.
//
// Why AABBs + triangles: normal city cells carry no Havok MOPP data in
// Game.big (only special areas do, see docs/COLLISION-2.0.md). Every
// scene instance does carry a local box (48 B) that transforms to a
// world AABB, and the merged CELL geometry provides real triangles.
// That pair is the collision source; MOPP is never parsed or copied.
//
// This header is additive: it changes no existing file. CMakeLists /
// Swift wiring is a separate integration step (see the doc).

#include <cstddef>
#include <cstdint>
#include <span>

#include "sdie/Math.hpp"

namespace sdie::collision {

struct Aabb {
    Vec3 min{};
    Vec3 max{};
};

struct Triangle {
    Vec3 a{};
    Vec3 b{};
    Vec3 c{};
};

// Vertical capsule. `feet` is the bottom centre (where the character
// stands), `height` the total height including both hemispheres.
// The swept segment runs from feet + (0, radius, 0) to
// feet + (0, height - radius, 0); height is clamped to >= 2*radius
// internally so a degenerate capsule behaves like a sphere.
struct Capsule {
    Vec3 feet{};
    float radius = 0.45F;  // matches the current Swift circle radius
    float height = 1.8F;
};

struct Params {
    // Highest ledge the capsule climbs without jumping (curbs, stall
    // bases). 0 disables step-up.
    float stepHeight = 0.45F;
    // How far below the feet the ground may drop while staying glued
    // (downhill / stairs) when grounded or falling.
    float snapDistance = 0.5F;
    // Walkable slope limit as cos(angle from +Y): contacts with
    // normal.y >= this are floor, normal.y <= -this are ceiling,
    // anything between is a wall. cos(50 deg) ~= 0.643.
    float maxSlopeCos = 0.643F;
    // Depenetration / slide iterations per substep.
    int maxIterations = 4;
};

// One penetration contact. `normal` points from the surface toward the
// capsule (the direction to push out), `depth` is how far the capsule
// surface is inside the shape, `point` the closest surface point,
// `surfaceTopY` the top of the shape (AABB max.y / triangle max y),
// which the step-up logic uses to judge climbability.
struct Contact {
    bool hit = false;
    Vec3 normal{0.0F, 1.0F, 0.0F};
    float depth = 0.0F;
    Vec3 point{};
    float surfaceTopY = 0.0F;
};

// Penetration of the capsule into one shape; hit == false when the
// capsule surface does not touch (distance >= radius). Touching
// exactly (depth 0) also reports no hit, so standing on the ground is
// stable and does not jitter.
[[nodiscard]] Contact capsuleVsAabb(const Capsule& capsule, const Aabb& box) noexcept;
[[nodiscard]] Contact capsuleVsTriangle(const Capsule& capsule,
                                        const Triangle& triangle) noexcept;

// Deepest wall contact (floor/ceiling normals excluded) at a position,
// or hit == false. Used by the mover and useful for spawn checks.
[[nodiscard]] Contact deepestWallContact(const Capsule& capsule,
                                         std::span<const Aabb> boxes,
                                         std::span<const Triangle> triangles,
                                         const Params& params) noexcept;

// Highest walkable surface under (x, z) whose height lies within
// [referenceY - downTolerance, referenceY + upTolerance]. Triangles
// are tested by barycentric interpolation in the XZ plane and must be
// walkable (normal.y >= params.maxSlopeCos, either winding); AABBs
// contribute their top face when the point is inside the footprint.
// Returns false when nothing qualifies (caller keeps its fallback
// ground height). On success writes height and surface normal.
[[nodiscard]] bool groundHeightAt(float x, float z, float referenceY,
                                  float upTolerance, float downTolerance,
                                  std::span<const Aabb> boxes,
                                  std::span<const Triangle> triangles,
                                  const Params& params, float& outHeight,
                                  Vec3& outNormal) noexcept;

// Wall slide: remove the component of `movement` that points into the
// wall, keeping the tangential part. `normal` need not be unit; a
// zero normal returns the movement unchanged. Movement away from the
// wall is also unchanged (no sticking).
[[nodiscard]] Vec3 slideMovement(Vec3 movement, Vec3 normal) noexcept;

struct MoveResult {
    Vec3 feet{};               // resolved position
    bool grounded = false;     // standing on a walkable surface
    bool hitWall = false;      // horizontal motion was blocked/slid
    bool hitCeiling = false;   // upward motion was blocked
    bool steppedUp = false;    // a ledge was climbed via step-up
    Vec3 groundNormal{0.0F, 1.0F, 0.0F};
    float groundHeight = 0.0F; // valid when grounded
};

// Move the capsule by `displacement` (one frame of intended motion,
// gravity already included by the caller) and resolve collisions:
//
//  1. Substeps of at most radius/2 so fast motion cannot tunnel
//     through thin walls (capped; see doc for the speed limit).
//  2. Horizontal motion with iterative depenetration; the remaining
//     motion is projected onto the wall plane (slide) each iteration.
//  3. If blocked and the obstacle top is within stepHeight, retry
//     lifted by stepHeight and snap back down onto the ledge.
//  4. Vertical motion, then ground snap: when falling or previously
//     grounded, feet glue to the highest surface within tolerance.
//     Upward motion stops at ceilings.
//
// `wasGrounded` is the previous frame's grounded flag; it enables
// snap-down over drops up to snapDistance while walking.
[[nodiscard]] MoveResult moveCapsule(const Capsule& capsule, Vec3 displacement,
                                     bool wasGrounded,
                                     std::span<const Aabb> boxes,
                                     std::span<const Triangle> triangles,
                                     const Params& params) noexcept;

} // namespace sdie::collision

// --- C bridge for Swift (flat arrays, no C++ types) ------------------
// boxes:     6 floats per AABB     (min xyz, max xyz), render space
// triangles: 9 floats per triangle (a xyz, b xyz, c xyz), render space
// Counts are element counts, not float counts. Null pointers are only
// accepted together with a zero count. Return 0 on success, negative
// on invalid arguments (nothing is written then).
extern "C" {

// capsule: feet xyz, radius, height (5 floats)
// displacement: xyz (3 floats); wasGrounded: 0/1
// params: stepHeight, snapDistance, maxSlopeCos (3 floats) or null
//         for defaults
// out: feet xyz, grounded, hitWall, hitCeiling, steppedUp,
//      groundNormal xyz, groundHeight (11 floats)
int sdie_collision_move(const float* capsule, const float* displacement,
                        int wasGrounded, const float* boxes, int boxCount,
                        const float* triangles, int triangleCount,
                        const float* params, float* out);

// Highest walkable surface under (x, z) within the tolerances around
// referenceY. Returns 1 when found (outHeight/outNormal written,
// outNormal may be null), 0 when no surface qualifies, negative on
// invalid arguments. params as above (maxSlopeCos is used).
int sdie_collision_ground_height(float x, float z, float referenceY,
                                 float upTolerance, float downTolerance,
                                 const float* boxes, int boxCount,
                                 const float* triangles, int triangleCount,
                                 const float* params, float* outHeight,
                                 float* outNormal);

// out = movement projected onto the wall plane (slide). movement,
// normal and out are 3 floats each; out may alias movement.
int sdie_collision_slide(const float* movement, const float* normal,
                         float* out);

} // extern "C"
