#pragma once

// Ground classification for original scene instances (Phase A
// ground-truth, 24.12.2026). Single source of truth for the rule
// that used to live only in PlayableGameView.swift, so the Swift
// runtime and the host tests run exactly the same classification.
//
// Why this module exists (measured offline on Burhan's Game.big,
// Night Market, see PHASE-A-GROUND-TRUTH.md): the old rule coupled
// ground to rendering. Merged geo cells (CELL_*/NIGHTMARKET, w2==15,
// diag>80) were culled from the render batches near the player --
// and because collision triangles were built from the render
// placement list, their ground triangles vanished with them.
// Ground AABB boxes additionally required extent.x/y < 90 m, which
// excluded exactly the large merged ground cells. Result: holes in
// the walkable ground where the original geometry is present, and
// Wei fell through real streets.
//
// Corrected rule (no invented geometry, only decoupling):
//  * Ground triangles are eligible for every ground-surface
//    instance within reach, independent of any render cull
//    (merged-cell LOD, distance rings). Rendering may cull a cell;
//    the ground it carries may not be culled with it.
//  * A ground AABB box is eligible when its top is a plausible
//    street-level surface (flat, near ground level), regardless of
//    footprint size. Tall geo shells (building merged cells) get
//    no box -- their AABB top is a roof and would float Wei --
//    their real triangles carry the ground instead.
//  * Name/w2 role classification itself is unchanged from the
//    audited Swift rule (foliage/signs/water never ground,
//    BLOCKING/COLLISION proxies only ground for stairs).
//
// Coordinates are game space (x/y ground plane, z up), metres.

#include <cstddef>
#include <cstdint>

namespace sdie::ground {

enum Flags : std::uint32_t {
    FlagNone = 0,
    FlagFoliage = 1U << 0,        // trees/plants: never ground/wall
    FlagNonSolid = 1U << 1,       // signs/lamps/awnings/water/...
    FlagCollisionProxy = 1U << 2, // original BLOCKING/COLLISION
    FlagGeo = 1U << 3,            // w2 == 15 merged geo
    FlagGroundSurface = 1U << 4,  // may carry walkable ground
    FlagMergedRenderCull = 1U << 5, // render LOD cull (not ground!)
    FlagGroundBox = 1U << 6,      // AABB top may be stood on
    FlagGroundTriangles = 1U << 7 // triangles may be stood on
};

struct Input {
    const char* name = ""; // ref name, any case (may be nullptr)
    std::uint32_t w2 = 0;  // scene instance w2 (15 = geo/merged)
    float extentX = 0.0F;  // world AABB extents, game axes
    float extentY = 0.0F;
    float extentZ = 0.0F;
    float loZ = 0.0F;      // world AABB bottom (z up)
    float hiZ = 0.0F;      // world AABB top
    float groundZ = 0.0F;  // estimated street level near player
    float reach = 0.0F;    // centre distance - footprint radius
    float distance = 0.0F; // centre distance to player
    float diag = 0.0F;     // AABB diagonal
};

[[nodiscard]] std::uint32_t classify(const Input& input) noexcept;

// Lane-to-geo level pick (Phase 3 Teil A, measured on the
// original Night Market lanes, docs/GROUND-TRUTH.md): lane z is
// a coarse authored plane (exactly 16.00 across the whole
// market), while the real geo ground sits +0.11..+0.25 m above
// it in the east and +2.10 m above it on the raised west deck.
// No pedestrian sample has its nearest flat surface in the
// empty band (+2.90, +4.62) m above lane z; above that band
// only awnings/roofs follow. Seeding/snapping an actor that
// follows a lane must therefore accept levels up to
// kLaneLevelUp above the lane reference, and must pick the
// level NEAREST the reference -- picking the highest level in
// that window lands on stall props at 128/2325 truth samples,
// nearest at only 2/2325 (mean |diff| 0.114 m).
inline constexpr float kLaneLevelDown = 6.0F;
inline constexpr float kLaneLevelUp = 3.5F;

// Nearest candidate level to referenceZ within
// [referenceZ - down, referenceZ + up]; ties go to the higher
// level. Returns false when no finite candidate qualifies
// (caller keeps its fallback; no invented floor).
[[nodiscard]] bool pickGroundLevel(const float* levels,
                                   std::size_t count, float referenceZ,
                                   float down, float up,
                                   float& outLevel) noexcept;

} // namespace sdie::ground

extern "C" {
// Bitmask of sdie::ground::Flags. name is a NUL-terminated ref
// name (any case); all lengths/heights in game-space metres.
std::uint32_t sdie_ground_classify(const char* name, std::uint32_t w2,
                                   float extentX, float extentY,
                                   float extentZ, float loZ, float hiZ,
                                   float groundZ, float reach,
                                   float distance, float diag);
// Nearest-level pick (see pickGroundLevel). 1 found, 0 none.
int sdie_ground_pick_level(const float* levels, int count,
                           float referenceZ, float down, float up,
                           float* outLevel);
}
