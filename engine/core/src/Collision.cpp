#include "sdie/Collision.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

// Self-contained on purpose: only the Vec3 layout from Math.hpp is
// used, no Math.cpp symbols, so this file compiles and links
// standalone (g++ -std=c++20 -Wall -c) for offline tests.

namespace sdie::collision {
namespace {

constexpr float kEpsilon = 1.0e-6F;
// Contacts shallower than this are treated as touching, not
// penetrating, so resting contact does not jitter.
constexpr float kDepthEpsilon = 1.0e-4F;

Vec3 add(Vec3 a, Vec3 b) noexcept { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec3 sub(Vec3 a, Vec3 b) noexcept { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3 scale(Vec3 a, float s) noexcept { return {a.x * s, a.y * s, a.z * s}; }
float dotV(Vec3 a, Vec3 b) noexcept { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 crossV(Vec3 a, Vec3 b) noexcept {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x};
}
float lengthSquared(Vec3 a) noexcept { return dotV(a, a); }
float lengthV(Vec3 a) noexcept { return std::sqrt(lengthSquared(a)); }
Vec3 normalizeOr(Vec3 a, Vec3 fallback) noexcept {
    const float len = lengthV(a);
    return len > kEpsilon ? scale(a, 1.0F / len) : fallback;
}
float clampFloat(float v, float lo, float hi) noexcept {
    return std::max(lo, std::min(v, hi));
}

// Capsule segment endpoints (sphere centres), sanitised.
void capsuleSegment(const Capsule& capsule, Vec3& bottom, Vec3& top,
                    float& radius) noexcept {
    radius = std::max(capsule.radius, 0.01F);
    const float height = std::max(capsule.height, 2.0F * radius);
    bottom = {capsule.feet.x, capsule.feet.y + radius, capsule.feet.z};
    top = {capsule.feet.x, capsule.feet.y + height - radius, capsule.feet.z};
}

Vec3 closestPointOnSegment(Vec3 point, Vec3 a, Vec3 b) noexcept {
    const Vec3 ab = sub(b, a);
    const float denom = lengthSquared(ab);
    if (denom <= kEpsilon) {
        return a;
    }
    const float t = clampFloat(dotV(sub(point, a), ab) / denom, 0.0F, 1.0F);
    return add(a, scale(ab, t));
}

// Closest point on a triangle (Ericson, Real-Time Collision
// Detection, 5.1.5). Degenerate triangles degrade to their edges.
Vec3 closestPointOnTriangle(Vec3 point, Vec3 a, Vec3 b, Vec3 c) noexcept {
    const Vec3 ab = sub(b, a);
    const Vec3 ac = sub(c, a);
    const Vec3 ap = sub(point, a);
    const float d1 = dotV(ab, ap);
    const float d2 = dotV(ac, ap);
    if (d1 <= 0.0F && d2 <= 0.0F) {
        return a;
    }
    const Vec3 bp = sub(point, b);
    const float d3 = dotV(ab, bp);
    const float d4 = dotV(ac, bp);
    if (d3 >= 0.0F && d4 <= d3) {
        return b;
    }
    const float vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0F && d1 >= 0.0F && d3 <= 0.0F) {
        const float v = d1 / (d1 - d3);
        return add(a, scale(ab, v));
    }
    const Vec3 cp = sub(point, c);
    const float d5 = dotV(ab, cp);
    const float d6 = dotV(ac, cp);
    if (d6 >= 0.0F && d5 <= d6) {
        return c;
    }
    const float vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0F && d2 >= 0.0F && d6 <= 0.0F) {
        const float w = d2 / (d2 - d6);
        return add(a, scale(ac, w));
    }
    const float va = d3 * d6 - d5 * d4;
    if (va <= 0.0F && (d4 - d3) >= 0.0F && (d5 - d6) >= 0.0F) {
        const float w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
        return add(b, scale(sub(c, b), w));
    }
    const float denom = 1.0F / (va + vb + vc);
    const float v = vb * denom;
    const float w = vc * denom;
    return add(a, add(scale(ab, v), scale(ac, w)));
}

Vec3 closestPointOnAabb(Vec3 point, const Aabb& box) noexcept {
    return {clampFloat(point.x, box.min.x, box.max.x),
            clampFloat(point.y, box.min.y, box.max.y),
            clampFloat(point.z, box.min.z, box.max.z)};
}

// Closest points between two segments (Ericson 5.1.9).
void closestSegmentSegment(Vec3 p1, Vec3 q1, Vec3 p2, Vec3 q2, Vec3& c1,
                           Vec3& c2) noexcept {
    const Vec3 d1 = sub(q1, p1);
    const Vec3 d2 = sub(q2, p2);
    const Vec3 r = sub(p1, p2);
    const float a = dotV(d1, d1);
    const float e = dotV(d2, d2);
    const float f = dotV(d2, r);
    float s = 0.0F;
    float t = 0.0F;
    if (a <= kEpsilon && e <= kEpsilon) {
        c1 = p1;
        c2 = p2;
        return;
    }
    if (a <= kEpsilon) {
        t = clampFloat(f / e, 0.0F, 1.0F);
    } else {
        const float c = dotV(d1, r);
        if (e <= kEpsilon) {
            s = clampFloat(-c / a, 0.0F, 1.0F);
        } else {
            const float b = dotV(d1, d2);
            const float denom = a * e - b * b;
            s = denom > kEpsilon
                    ? clampFloat((b * f - c * e) / denom, 0.0F, 1.0F)
                    : 0.0F;
            t = (b * s + f) / e;
            if (t < 0.0F) {
                t = 0.0F;
                s = clampFloat(-c / a, 0.0F, 1.0F);
            } else if (t > 1.0F) {
                t = 1.0F;
                s = clampFloat((b - c) / a, 0.0F, 1.0F);
            }
        }
    }
    c1 = add(p1, scale(d1, s));
    c2 = add(p2, scale(d2, t));
}

// Closest pair between the capsule segment and a convex shape given
// by its closest-point function. Candidates: segment endpoints and
// segment-vs-edge pairs (supplied by the caller through `edges`), then
// alternating projection between segment and shape, which converges
// for convex sets and covers the segment-parallel-to-face case that
// endpoint/edge candidates miss.
struct ClosestPair {
    Vec3 onSegment{};
    Vec3 onShape{};
    float distance = 0.0F;
};

template <typename ClosestFn>
ClosestPair closestSegmentShape(Vec3 segA, Vec3 segB, ClosestFn closestOnShape,
                                const Vec3 (*edges)[2], std::size_t edgeCount) {
    ClosestPair best{};
    best.onSegment = segA;
    best.onShape = closestOnShape(segA);
    best.distance = lengthV(sub(segA, best.onShape));
    const auto consider = [&best](Vec3 onSegment, Vec3 onShape) {
        const float d = lengthV(sub(onSegment, onShape));
        if (d < best.distance) {
            best = {onSegment, onShape, d};
        }
    };
    consider(segB, closestOnShape(segB));
    for (std::size_t i = 0; i < edgeCount; ++i) {
        Vec3 c1{};
        Vec3 c2{};
        closestSegmentSegment(segA, segB, edges[i][0], edges[i][1], c1, c2);
        consider(c1, c2);
    }
    Vec3 segPoint = scale(add(segA, segB), 0.5F);
    for (int i = 0; i < 8; ++i) {
        const Vec3 shapePoint = closestOnShape(segPoint);
        consider(segPoint, shapePoint);
        segPoint = closestPointOnSegment(shapePoint, segA, segB);
    }
    return best;
}

bool capsuleBoundsOverlap(const Capsule& capsule, Vec3 lo, Vec3 hi,
                          float margin) noexcept {
    const float r = std::max(capsule.radius, 0.01F) + margin;
    const float height = std::max(capsule.height, 2.0F * capsule.radius);
    return capsule.feet.x + r >= lo.x && capsule.feet.x - r <= hi.x &&
           capsule.feet.z + r >= lo.z && capsule.feet.z - r <= hi.z &&
           capsule.feet.y + height + margin >= lo.y &&
           capsule.feet.y - margin <= hi.y;
}

enum class ContactFilter { All, Wall, Ceiling };

bool passesFilter(Vec3 normal, ContactFilter filter,
                  const Params& params) noexcept {
    switch (filter) {
    case ContactFilter::All:
        return true;
    case ContactFilter::Wall:
        return std::fabs(normal.y) < params.maxSlopeCos;
    case ContactFilter::Ceiling:
        return normal.y <= -params.maxSlopeCos;
    }
    return true;
}

Contact deepestContact(const Capsule& capsule, std::span<const Aabb> boxes,
                       std::span<const Triangle> triangles,
                       const Params& params, ContactFilter filter) noexcept {
    Contact deepest{};
    for (const Aabb& box : boxes) {
        if (!capsuleBoundsOverlap(capsule, box.min, box.max, 0.0F)) {
            continue;
        }
        const Contact contact = capsuleVsAabb(capsule, box);
        if (contact.hit && contact.depth > deepest.depth &&
            passesFilter(contact.normal, filter, params)) {
            deepest = contact;
        }
    }
    for (const Triangle& triangle : triangles) {
        const Vec3 lo{std::min({triangle.a.x, triangle.b.x, triangle.c.x}),
                      std::min({triangle.a.y, triangle.b.y, triangle.c.y}),
                      std::min({triangle.a.z, triangle.b.z, triangle.c.z})};
        const Vec3 hi{std::max({triangle.a.x, triangle.b.x, triangle.c.x}),
                      std::max({triangle.a.y, triangle.b.y, triangle.c.y}),
                      std::max({triangle.a.z, triangle.b.z, triangle.c.z})};
        if (!capsuleBoundsOverlap(capsule, lo, hi, 0.0F)) {
            continue;
        }
        const Contact contact = capsuleVsTriangle(capsule, triangle);
        if (contact.hit && contact.depth > deepest.depth &&
            passesFilter(contact.normal, filter, params)) {
            deepest = contact;
        }
    }
    return deepest;
}

Params sanitise(const Params& params) noexcept {
    Params out = params;
    auto finiteOr = [](float value, float fallback) {
        return std::isfinite(value) ? value : fallback;
    };
    out.stepHeight = std::max(finiteOr(params.stepHeight, 0.45F), 0.0F);
    out.snapDistance = std::max(finiteOr(params.snapDistance, 0.5F), 0.0F);
    out.maxSlopeCos =
        clampFloat(finiteOr(params.maxSlopeCos, 0.643F), 0.0F, 1.0F);
    out.maxIterations = std::max(1, std::min(params.maxIterations, 16));
    return out;
}

bool finiteVec(Vec3 value) noexcept {
    return std::isfinite(value.x) && std::isfinite(value.y) &&
           std::isfinite(value.z);
}

struct SlideOutcome {
    Vec3 feet{};
    bool hitWall = false;
    float progress = 0.0F; // displacement achieved along desired dir
};

// Horizontal move with depenetration + slide projection of the
// remaining motion. Vertical position is untouched.
SlideOutcome slideHorizontal(const Capsule& capsule, Vec3 horizontal,
                             std::span<const Aabb> boxes,
                             std::span<const Triangle> triangles,
                             const Params& params) noexcept {
    SlideOutcome outcome{};
    outcome.feet = capsule.feet;
    const float desiredLength = lengthV(horizontal);
    if (desiredLength <= kEpsilon) {
        return outcome;
    }
    const Vec3 desiredDir = scale(horizontal, 1.0F / desiredLength);
    Vec3 remaining = horizontal;
    for (int i = 0; i < params.maxIterations; ++i) {
        if (lengthSquared(remaining) <= kEpsilon * kEpsilon) {
            break;
        }
        Capsule probe = capsule;
        probe.feet = add(outcome.feet, remaining);
        const Contact contact =
            deepestContact(probe, boxes, triangles, params,
                           ContactFilter::Wall);
        if (!contact.hit) {
            outcome.feet = probe.feet;
            remaining = {};
            break;
        }
        outcome.hitWall = true;
        // Push out horizontally. Moving along the unit horizontal
        // normal changes the surface distance by |normal.xz| per
        // metre, hence the division.
        Vec3 flatNormal{contact.normal.x, 0.0F, contact.normal.z};
        const float flatLength = lengthV(flatNormal);
        if (flatLength <= kEpsilon) {
            break;
        }
        flatNormal = scale(flatNormal, 1.0F / flatLength);
        outcome.feet = add(probe.feet,
                           scale(flatNormal, contact.depth / flatLength));
        // Slide: project the not-yet-achieved motion onto the wall
        // plane and retry from the pushed-out position.
        const Vec3 achieved = sub(outcome.feet, capsule.feet);
        remaining = slideMovement(sub(horizontal, achieved), flatNormal);
        if (lengthV(remaining) > desiredLength) {
            remaining = scale(remaining, desiredLength / lengthV(remaining));
        }
    }
    outcome.progress = dotV(sub(outcome.feet, capsule.feet), desiredDir);
    return outcome;
}

} // namespace

Contact capsuleVsAabb(const Capsule& capsule, const Aabb& box) noexcept {
    Contact contact{};
    contact.surfaceTopY = box.max.y;
    Vec3 segA{};
    Vec3 segB{};
    float radius = 0.0F;
    capsuleSegment(capsule, segA, segB, radius);

    const Vec3 corners[8] = {
        {box.min.x, box.min.y, box.min.z}, {box.max.x, box.min.y, box.min.z},
        {box.max.x, box.min.y, box.max.z}, {box.min.x, box.min.y, box.max.z},
        {box.min.x, box.max.y, box.min.z}, {box.max.x, box.max.y, box.min.z},
        {box.max.x, box.max.y, box.max.z}, {box.min.x, box.max.y, box.max.z},
    };
    const Vec3 edges[12][2] = {
        {corners[0], corners[1]}, {corners[1], corners[2]},
        {corners[2], corners[3]}, {corners[3], corners[0]},
        {corners[4], corners[5]}, {corners[5], corners[6]},
        {corners[6], corners[7]}, {corners[7], corners[4]},
        {corners[0], corners[4]}, {corners[1], corners[5]},
        {corners[2], corners[6]}, {corners[3], corners[7]},
    };
    const ClosestPair pair = closestSegmentShape(
        segA, segB,
        [&box](Vec3 point) { return closestPointOnAabb(point, box); }, edges,
        12);

    if (pair.distance > kEpsilon) {
        const float depth = radius - pair.distance;
        if (depth <= kDepthEpsilon) {
            return contact;
        }
        contact.hit = true;
        contact.depth = depth;
        contact.point = pair.onShape;
        contact.normal = scale(sub(pair.onSegment, pair.onShape),
                               1.0F / pair.distance);
        return contact;
    }

    // Segment intersects the box: push out along the axis of least
    // overlap between the capsule bounds and the box.
    const float height = std::max(capsule.height, 2.0F * radius);
    const float capMin[3] = {capsule.feet.x - radius, capsule.feet.y,
                             capsule.feet.z - radius};
    const float capMax[3] = {capsule.feet.x + radius,
                             capsule.feet.y + height,
                             capsule.feet.z + radius};
    const float boxMin[3] = {box.min.x, box.min.y, box.min.z};
    const float boxMax[3] = {box.max.x, box.max.y, box.max.z};
    int axis = 0;
    float overlap = 0.0F;
    float direction = 1.0F;
    for (int i = 0; i < 3; ++i) {
        const float pushPositive = boxMax[i] - capMin[i];
        const float pushNegative = capMax[i] - boxMin[i];
        const float least = std::min(pushPositive, pushNegative);
        if (i == 0 || least < overlap) {
            axis = i;
            overlap = least;
            direction = pushPositive <= pushNegative ? 1.0F : -1.0F;
        }
    }
    if (overlap <= kDepthEpsilon) {
        return contact;
    }
    contact.hit = true;
    contact.depth = overlap;
    contact.point = pair.onShape;
    contact.normal = {};
    if (axis == 0) {
        contact.normal.x = direction;
    } else if (axis == 1) {
        contact.normal.y = direction;
    } else {
        contact.normal.z = direction;
    }
    return contact;
}

Contact capsuleVsTriangle(const Capsule& capsule,
                          const Triangle& triangle) noexcept {
    Contact contact{};
    contact.surfaceTopY =
        std::max({triangle.a.y, triangle.b.y, triangle.c.y});
    Vec3 segA{};
    Vec3 segB{};
    float radius = 0.0F;
    capsuleSegment(capsule, segA, segB, radius);

    const Vec3 edges[3][2] = {{triangle.a, triangle.b},
                              {triangle.b, triangle.c},
                              {triangle.c, triangle.a}};
    const ClosestPair pair = closestSegmentShape(
        segA, segB,
        [&triangle](Vec3 point) {
            return closestPointOnTriangle(point, triangle.a, triangle.b,
                                          triangle.c);
        },
        edges, 3);

    if (pair.distance > kEpsilon) {
        const float depth = radius - pair.distance;
        if (depth <= kDepthEpsilon) {
            return contact;
        }
        contact.hit = true;
        contact.depth = depth;
        contact.point = pair.onShape;
        contact.normal = scale(sub(pair.onSegment, pair.onShape),
                               1.0F / pair.distance);
        return contact;
    }

    // Segment crosses the triangle: push along the face normal,
    // oriented toward the capsule centre.
    Vec3 normal = normalizeOr(
        crossV(sub(triangle.b, triangle.a), sub(triangle.c, triangle.a)),
        {0.0F, 1.0F, 0.0F});
    const Vec3 centre = scale(add(segA, segB), 0.5F);
    if (dotV(sub(centre, triangle.a), normal) < 0.0F) {
        normal = scale(normal, -1.0F);
    }
    contact.hit = true;
    contact.depth = radius;
    contact.point = pair.onShape;
    contact.normal = normal;
    return contact;
}

Contact deepestWallContact(const Capsule& capsule,
                           std::span<const Aabb> boxes,
                           std::span<const Triangle> triangles,
                           const Params& params) noexcept {
    return deepestContact(capsule, boxes, triangles, sanitise(params),
                          ContactFilter::Wall);
}

bool groundHeightInternal(float x, float z, float referenceY,
                          float upTolerance, float downTolerance,
                          std::span<const Aabb> boxes,
                          std::span<const Triangle> triangles,
                          const Params& params, float aabbExpand,
                          float aabbExpandMaxHeight, float& outHeight,
                          Vec3& outNormal) noexcept {
    if (!std::isfinite(x) || !std::isfinite(z) ||
        !std::isfinite(referenceY)) {
        return false;
    }
    const Params clean = sanitise(params);
    const float up = std::isfinite(upTolerance)
        ? std::max(upTolerance, 0.0F) : 0.0F;
    const float down = std::isfinite(downTolerance)
        ? std::max(downTolerance, 0.0F) : 0.0F;
    const float highest = referenceY + up;
    const float lowest = referenceY - down;
    bool found = false;
    float best = lowest;
    Vec3 bestNormal{0.0F, 1.0F, 0.0F};

    for (const Aabb& box : boxes) {
        const bool insideFootprint = x >= box.min.x && x <= box.max.x &&
                                     z >= box.min.z && z <= box.max.z;
        const bool insideExpanded =
            x >= box.min.x - aabbExpand && x <= box.max.x + aabbExpand &&
            z >= box.min.z - aabbExpand && z <= box.max.z + aabbExpand;
        if (!insideFootprint &&
            (!insideExpanded || box.max.y > aabbExpandMaxHeight)) {
            continue;
        }
        const float height = box.max.y;
        if (height >= lowest && height <= highest &&
            (!found || height > best)) {
            found = true;
            best = height;
            bestNormal = {0.0F, 1.0F, 0.0F};
        }
    }

    for (const Triangle& triangle : triangles) {
        // Barycentric test in the XZ (ground) plane.
        const float denom =
            (triangle.b.z - triangle.c.z) * (triangle.a.x - triangle.c.x) +
            (triangle.c.x - triangle.b.x) * (triangle.a.z - triangle.c.z);
        if (!std::isfinite(denom) || std::fabs(denom) <= kEpsilon) {
            continue; // vertical/degenerate/NaN: not ground. A NaN
                      // triangle used to produce a NaN "best"
                      // height (every comparison false).
        }
        const float w0 =
            ((triangle.b.z - triangle.c.z) * (x - triangle.c.x) +
             (triangle.c.x - triangle.b.x) * (z - triangle.c.z)) /
            denom;
        const float w1 =
            ((triangle.c.z - triangle.a.z) * (x - triangle.c.x) +
             (triangle.a.x - triangle.c.x) * (z - triangle.c.z)) /
            denom;
        const float w2 = 1.0F - w0 - w1;
        if (w0 < -1.0e-6F || w1 < -1.0e-6F || w2 < -1.0e-6F) {
            continue;
        }
        const float height =
            w0 * triangle.a.y + w1 * triangle.b.y + w2 * triangle.c.y;
        if (!std::isfinite(height) || height < lowest ||
            height > highest || (found && height <= best)) {
            continue;
        }
        // Walkable slope, either winding (merged geo winding is not
        // guaranteed). The tolerance window above is what stops the
        // underside of a bridge from counting as ground.
        Vec3 normal = normalizeOr(
            crossV(sub(triangle.b, triangle.a), sub(triangle.c, triangle.a)),
            {0.0F, 0.0F, 0.0F});
        if (std::fabs(normal.y) < clean.maxSlopeCos) {
            continue;
        }
        if (normal.y < 0.0F) {
            normal = scale(normal, -1.0F);
        }
        found = true;
        best = height;
        bestNormal = normal;
    }

    if (found) {
        outHeight = best;
        outNormal = bestNormal;
    }
    return found;
}

bool groundHeightAt(float x, float z, float referenceY, float upTolerance,
                    float downTolerance, std::span<const Aabb> boxes,
                    std::span<const Triangle> triangles, const Params& params,
                    float& outHeight, Vec3& outNormal) noexcept {
    return groundHeightInternal(x, z, referenceY, upTolerance, downTolerance,
                                boxes, triangles, params, 0.0F, 0.0F,
                                outHeight, outNormal);
}

Vec3 slideMovement(Vec3 movement, Vec3 normal) noexcept {
    const float normalLength = lengthV(normal);
    if (normalLength <= kEpsilon) {
        return movement;
    }
    const Vec3 unit = scale(normal, 1.0F / normalLength);
    const float into = dotV(movement, unit);
    if (into >= 0.0F) {
        return movement; // moving away from / along the wall: no stick
    }
    return sub(movement, scale(unit, into));
}

MoveResult moveCapsule(const Capsule& capsule, Vec3 displacement,
                       bool wasGrounded, std::span<const Aabb> boxes,
                       std::span<const Triangle> triangles,
                       const Params& params) noexcept {
    const Params clean = sanitise(params);
    MoveResult result{};
    result.feet = capsule.feet;
    result.grounded = wasGrounded;
    if (!finiteVec(capsule.feet) || !finiteVec(displacement) ||
        !std::isfinite(capsule.radius) ||
        !std::isfinite(capsule.height) || capsule.radius <= 0.0F ||
        capsule.height <= 0.0F) {
        // Non-finite input must not reach the substep count
        // (cast of ceil(inf) is UB) or poison the position.
        return result;
    }

    // Substeps of at most radius/2 against tunnelling. The cap bounds
    // the safe speed: 32 * radius/2 per call (7.2 m/frame at the
    // default radius, far beyond walk/run/jump speeds).
    const float distance = lengthV(displacement);
    const int substeps = std::max(
        1, std::min(32, static_cast<int>(std::ceil(
                            distance / (0.5F * capsule.radius)))));
    const Vec3 step = scale(displacement, 1.0F / static_cast<float>(substeps));

    Capsule current = capsule;
    bool grounded = wasGrounded;
    for (int i = 0; i < substeps; ++i) {

        // 1) Horizontal motion with wall slide, plus step-up retry.
        const Vec3 horizontal{step.x, 0.0F, step.z};
        if (lengthSquared(horizontal) > kEpsilon * kEpsilon) {
            const SlideOutcome slid =
                slideHorizontal(current, horizontal, boxes, triangles, clean);
            result.hitWall = result.hitWall || slid.hitWall;
            bool acceptedStep = false;
            const float desired = lengthV(horizontal);
            if (clean.stepHeight > 0.0F &&
                slid.progress < desired - 1.0e-4F) {
                Capsule lifted = current;
                lifted.feet.y += clean.stepHeight;
                const Contact headroom = deepestContact(
                    lifted, boxes, triangles, clean, ContactFilter::All);
                if (!headroom.hit) {
                    const SlideOutcome liftedSlide = slideHorizontal(
                        lifted, horizontal, boxes, triangles, clean);
                    float groundY = 0.0F;
                    Vec3 groundNormal{0.0F, 1.0F, 0.0F};
                    // Landing query expands AABB footprints by the
                    // capsule radius: the centre is still beside the
                    // ledge when the step starts, so a centre-point
                    // query would find the street, not the ledge top.
                    const bool hasGround = groundHeightInternal(
                        liftedSlide.feet.x, liftedSlide.feet.z,
                        current.feet.y + clean.stepHeight, 0.01F,
                        clean.stepHeight + clean.snapDistance, boxes,
                        triangles, clean, capsule.radius,
                        current.feet.y + clean.stepHeight + 0.01F, groundY,
                        groundNormal);
                    if (hasGround &&
                        groundY <= current.feet.y + clean.stepHeight + 1.0e-3F &&
                        liftedSlide.progress > slid.progress + 1.0e-4F) {
                        Capsule landed = current;
                        landed.feet = {liftedSlide.feet.x, groundY,
                                       liftedSlide.feet.z};
                        const Contact wall = deepestContact(
                            landed, boxes, triangles, clean,
                            ContactFilter::Wall);
                        if (!wall.hit) {
                            current.feet = landed.feet;
                            grounded = true;
                            result.steppedUp = true;
                            result.groundHeight = groundY;
                            result.groundNormal = groundNormal;
                            acceptedStep = true;
                        }
                    }
                }
            }
            if (!acceptedStep) {
                current.feet = slid.feet;
            }
        }

        // Reference height for the ground snap: after horizontal
        // motion / step-up, before vertical motion. Using the
        // substep start height would snap a successful step-up
        // straight back down to the street.
        const float preVerticalY = current.feet.y;

        // 2) Vertical motion.
        current.feet.y += step.y;
        if (step.y > 0.0F) {
            grounded = false;
            for (int j = 0; j < clean.maxIterations; ++j) {
                const Contact ceiling = deepestContact(
                    current, boxes, triangles, clean, ContactFilter::Ceiling);
                if (!ceiling.hit) {
                    break;
                }
                current.feet = add(current.feet,
                                   scale(ceiling.normal, ceiling.depth));
                result.hitCeiling = true;
            }
        }

        // 3) Ground snap / landing. While grounded the surface may
        // rise by stepHeight (slope, curb); while falling only a
        // hair, so a ledge beside the feet is not snapped onto.
        if (step.y <= 0.0F || grounded) {
            const float upTolerance = grounded ? clean.stepHeight : 0.05F;
            const float downTolerance =
                clean.snapDistance + std::max(0.0F, -step.y);
            float groundY = 0.0F;
            Vec3 groundNormal{0.0F, 1.0F, 0.0F};
            // AABB tops within the capsule radius also support the
            // feet (standing on a ledge edge), but only when the top
            // is at/below feet level, so walking beside a curb on
            // the street does not snap up onto it.
            const bool hasGround = groundHeightInternal(
                current.feet.x, current.feet.z, preVerticalY, upTolerance,
                downTolerance, boxes, triangles, clean, capsule.radius,
                preVerticalY + 0.02F, groundY, groundNormal);
            if (hasGround &&
                current.feet.y <= groundY + clean.snapDistance) {
                current.feet.y = groundY;
                grounded = true;
                result.groundHeight = groundY;
                result.groundNormal = groundNormal;
            } else if (hasGround && grounded &&
                       current.feet.y > groundY + clean.snapDistance) {
                grounded = false; // walked off a drop: start falling
            } else if (!hasGround && step.y < 0.0F) {
                grounded = false;
            }
        }

        // 4) Final wall depenetration (vertical motion can push the
        // capsule into a slope/wall the horizontal pass cleared).
        for (int j = 0; j < clean.maxIterations; ++j) {
            const Contact wall = deepestContact(current, boxes, triangles,
                                                clean, ContactFilter::Wall);
            if (!wall.hit) {
                break;
            }
            Vec3 flatNormal{wall.normal.x, 0.0F, wall.normal.z};
            const float flatLength = lengthV(flatNormal);
            if (flatLength <= kEpsilon) {
                break;
            }
            flatNormal = scale(flatNormal, 1.0F / flatLength);
            current.feet = add(
                current.feet, scale(flatNormal, wall.depth / flatLength));
            result.hitWall = true;
        }
    }

    result.feet = current.feet;
    result.grounded = grounded;
    if (!grounded) {
        result.groundHeight = current.feet.y;
    }
    return result;
}

} // namespace sdie::collision

namespace {

bool finiteFloat(float value) { return std::isfinite(value); }

bool readParams(const float* params, sdie::collision::Params& out) {
    if (params == nullptr) {
        return true;
    }
    if (!finiteFloat(params[0]) || !finiteFloat(params[1]) ||
        !finiteFloat(params[2])) {
        return false;
    }
    out.stepHeight = params[0];
    out.snapDistance = params[1];
    out.maxSlopeCos = params[2];
    return true;
}

bool readShapes(const float* boxes, int boxCount, const float* triangles,
                int triangleCount,
                std::vector<sdie::collision::Aabb>& outBoxes,
                std::vector<sdie::collision::Triangle>& outTriangles) {
    if (boxCount < 0 || triangleCount < 0 || boxCount > 1000000 ||
        triangleCount > 4000000) {
        return false;
    }
    if ((boxCount > 0 && boxes == nullptr) ||
        (triangleCount > 0 && triangles == nullptr)) {
        return false;
    }
    outBoxes.reserve(static_cast<std::size_t>(boxCount));
    for (int i = 0; i < boxCount; ++i) {
        const float* b = boxes + static_cast<std::size_t>(i) * 6;
        for (int k = 0; k < 6; ++k) {
            if (!finiteFloat(b[k])) return false;
        }
        // Normalise min/max so a swapped box from the caller still
        // collides instead of silently never matching.
        outBoxes.push_back({{std::min(b[0], b[3]), std::min(b[1], b[4]),
                             std::min(b[2], b[5])},
                            {std::max(b[0], b[3]), std::max(b[1], b[4]),
                             std::max(b[2], b[5])}});
    }
    outTriangles.reserve(static_cast<std::size_t>(triangleCount));
    for (int i = 0; i < triangleCount; ++i) {
        const float* t = triangles + static_cast<std::size_t>(i) * 9;
        for (int k = 0; k < 9; ++k) {
            if (!finiteFloat(t[k])) return false;
        }
        outTriangles.push_back({{t[0], t[1], t[2]},
                                {t[3], t[4], t[5]},
                                {t[6], t[7], t[8]}});
    }
    return true;
}

} // namespace

extern "C" int sdie_collision_move(const float* capsule,
                                   const float* displacement, int wasGrounded,
                                   const float* boxes, int boxCount,
                                   const float* triangles, int triangleCount,
                                   const float* params, float* out) {
    if (capsule == nullptr || displacement == nullptr || out == nullptr) {
        return -1;
    }
    for (int i = 0; i < 5; ++i) {
        if (!finiteFloat(capsule[i])) {
            return -2;
        }
    }
    for (int i = 0; i < 3; ++i) {
        if (!finiteFloat(displacement[i])) {
            return -2;
        }
    }
    if (capsule[3] <= 0.0F || capsule[4] <= 0.0F) {
        return -3;
    }
    sdie::collision::Params clean{};
    if (!readParams(params, clean)) {
        return -4;
    }
    std::vector<sdie::collision::Aabb> boxList;
    std::vector<sdie::collision::Triangle> triangleList;
    if (!readShapes(boxes, boxCount, triangles, triangleCount, boxList,
                    triangleList)) {
        return -5;
    }
    const sdie::collision::Capsule player{
        {capsule[0], capsule[1], capsule[2]}, capsule[3], capsule[4]};
    const sdie::collision::MoveResult result = sdie::collision::moveCapsule(
        player, {displacement[0], displacement[1], displacement[2]},
        wasGrounded != 0, boxList, triangleList, clean);
    out[0] = result.feet.x;
    out[1] = result.feet.y;
    out[2] = result.feet.z;
    out[3] = result.grounded ? 1.0F : 0.0F;
    out[4] = result.hitWall ? 1.0F : 0.0F;
    out[5] = result.hitCeiling ? 1.0F : 0.0F;
    out[6] = result.steppedUp ? 1.0F : 0.0F;
    out[7] = result.groundNormal.x;
    out[8] = result.groundNormal.y;
    out[9] = result.groundNormal.z;
    out[10] = result.groundHeight;
    return 0;
}

extern "C" int sdie_collision_ground_height(float x, float z, float referenceY,
                                            float upTolerance,
                                            float downTolerance,
                                            const float* boxes, int boxCount,
                                            const float* triangles,
                                            int triangleCount,
                                            const float* params,
                                            float* outHeight,
                                            float* outNormal) {
    if (outHeight == nullptr || !finiteFloat(x) || !finiteFloat(z) ||
        !finiteFloat(referenceY)) {
        return -1;
    }
    sdie::collision::Params clean{};
    if (!readParams(params, clean)) {
        return -4;
    }
    std::vector<sdie::collision::Aabb> boxList;
    std::vector<sdie::collision::Triangle> triangleList;
    if (!readShapes(boxes, boxCount, triangles, triangleCount, boxList,
                    triangleList)) {
        return -5;
    }
    float height = 0.0F;
    sdie::Vec3 normal{0.0F, 1.0F, 0.0F};
    const bool found = sdie::collision::groundHeightAt(
        x, z, referenceY, upTolerance, downTolerance, boxList, triangleList,
        clean, height, normal);
    if (!found) {
        return 0;
    }
    *outHeight = height;
    if (outNormal != nullptr) {
        outNormal[0] = normal.x;
        outNormal[1] = normal.y;
        outNormal[2] = normal.z;
    }
    return 1;
}

extern "C" int sdie_collision_slide(const float* movement, const float* normal,
                                    float* out) {
    if (movement == nullptr || normal == nullptr || out == nullptr) {
        return -1;
    }
    for (int i = 0; i < 3; ++i) {
        if (!finiteFloat(movement[i]) || !finiteFloat(normal[i])) {
            return -2;
        }
    }
    const sdie::Vec3 result = sdie::collision::slideMovement(
        {movement[0], movement[1], movement[2]},
        {normal[0], normal[1], normal[2]});
    out[0] = result.x;
    out[1] = result.y;
    out[2] = result.z;
    return 0;
}
