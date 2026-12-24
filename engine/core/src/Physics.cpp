#include "sdie/Physics.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace sdie::physics {
namespace {

constexpr float kEpsilon = 1.0e-6F;

float clampFloat(float v, float lo, float hi) noexcept {
    return std::max(lo, std::min(v, hi));
}
float finiteOr(float v, float fallback) noexcept {
    return std::isfinite(v) ? v : fallback;
}
bool finiteVec(Vec3 v) noexcept {
    return std::isfinite(v.x) && std::isfinite(v.y) &&
           std::isfinite(v.z);
}

collision::Params characterCollisionParams(
    const CharacterParams& params) noexcept {
    collision::Params out{};
    out.stepHeight = std::max(finiteOr(params.stepHeight, 0.45F), 0.0F);
    out.snapDistance =
        std::max(finiteOr(params.snapDistance, 0.5F), 0.0F);
    out.maxSlopeCos = finiteOr(params.maxSlopeCos, 0.643F);
    return out;
}

} // namespace

FixedStepper::Advance FixedStepper::advance(float frameDt) noexcept {
    Advance out{};
    if (!std::isfinite(frameDt) || frameDt <= 0.0F) {
        out.alpha = stepSeconds > 0.0F
                        ? clampFloat(accumulator / stepSeconds, 0.0F, 1.0F)
                        : 0.0F;
        return out;
    }
    const float step = clampFloat(finiteOr(stepSeconds, 1.0F / 60.0F),
                                  1.0F / 240.0F, 1.0F / 20.0F);
    const float maxFrame =
        clampFloat(finiteOr(maxFrameSeconds, 0.1F), step, 1.0F);
    float dt = frameDt;
    if (dt > maxFrame) {
        out.dropped = dt - maxFrame;
        dt = maxFrame;
    }
    accumulator = clampFloat(finiteOr(accumulator, 0.0F), 0.0F, maxFrame);
    accumulator += dt;
    out.steps = static_cast<int>(accumulator / step);
    accumulator -= static_cast<float>(out.steps) * step;
    if (accumulator < 0.0F) {
        accumulator = 0.0F;
    }
    out.alpha = clampFloat(accumulator / step, 0.0F, 1.0F);
    return out;
}

Vec3 interpolate(Vec3 previous, Vec3 current, float alpha) noexcept {
    const float t = clampFloat(finiteOr(alpha, 0.0F), 0.0F, 1.0F);
    return {previous.x + (current.x - previous.x) * t,
            previous.y + (current.y - previous.y) * t,
            previous.z + (current.z - previous.z) * t};
}

CharacterResult stepCharacter(const collision::World& world,
                              CharacterState& state,
                              const CharacterInput& input,
                              const CharacterParams& params, float dt) {
    CharacterResult result{};
    result.groundHeight = state.feet.y;
    if (!finiteVec(state.feet) || !std::isfinite(dt) || dt <= 0.0F) {
        return result;
    }
    const float radius =
        clampFloat(finiteOr(params.radius, 0.38F), 0.05F, 2.0F);
    const float height =
        clampFloat(finiteOr(params.height, 1.8F), 2.0F * radius, 4.0F);
    const float gravity =
        clampFloat(finiteOr(params.gravity, 16.0F), 0.0F, 60.0F);
    const float jumpSpeed =
        clampFloat(finiteOr(params.jumpSpeed, 6.2F), 0.0F, 20.0F);
    const float terminal = clampFloat(
        finiteOr(params.terminalVelocity, 30.0F), 1.0F, 80.0F);
    const float maxWish =
        clampFloat(finiteOr(params.maxWishSpeed, 20.0F), 0.0F, 60.0F);
    Vec3 wish{finiteOr(input.wishVelocity.x, 0.0F), 0.0F,
              finiteOr(input.wishVelocity.z, 0.0F)};
    const float wishLength = std::hypot(wish.x, wish.z);
    if (wishLength > maxWish && wishLength > kEpsilon) {
        wish.x *= maxWish / wishLength;
        wish.z *= maxWish / wishLength;
    }
    state.velocityY = clampFloat(finiteOr(state.velocityY, 0.0F),
                                 -terminal, jumpSpeed + terminal);

    // Subdivide to at most 1/60 s slices: jump height and landing
    // must not depend on the caller's step rate.
    const int slices =
        std::max(1, std::min(16, static_cast<int>(std::ceil(
                                     dt / (1.0F / 60.0F)))));
    const float sliceDt = dt / static_cast<float>(slices);
    const collision::Params collisionParams =
        characterCollisionParams(params);
    bool jumpPending = input.jump;

    for (int i = 0; i < slices; ++i) {
        const bool wasGrounded = state.grounded;
        if (jumpPending && state.grounded) {
            state.velocityY = jumpSpeed;
            state.grounded = false;
        }
        jumpPending = false;
        if (state.grounded && state.velocityY < 0.0F) {
            state.velocityY = 0.0F;
        }
        state.velocityY =
            std::max(state.velocityY - gravity * sliceDt, -terminal);
        const Vec3 displacement{wish.x * sliceDt,
                                state.velocityY * sliceDt,
                                wish.z * sliceDt};
        const collision::Capsule capsule{state.feet, radius, height};
        const collision::MoveResult moved = world.moveCapsule(
            capsule, displacement, state.grounded, collisionParams);
        state.feet = moved.feet;
        state.grounded = moved.grounded;
        result.hitWall = result.hitWall || moved.hitWall;
        result.hitCeiling = result.hitCeiling || moved.hitCeiling;
        result.steppedUp = result.steppedUp || moved.steppedUp;
        result.truncated = result.truncated || moved.truncated;
        result.groundNormal = moved.groundNormal;
        result.groundHeight = moved.groundHeight;
        if (moved.hitCeiling && state.velocityY > 0.0F) {
            state.velocityY = 0.0F;
        }
        if (state.grounded && state.velocityY < 0.0F) {
            state.velocityY = 0.0F;
            if (!wasGrounded) {
                result.landed = true;
            }
        }
    }
    return result;
}

// --- Vehicle footprint (SAT in XZ) -------------------------------
namespace {

struct Vec2 {
    float x = 0.0F;
    float z = 0.0F;
};

Vec2 add2(Vec2 a, Vec2 b) noexcept { return {a.x + b.x, a.z + b.z}; }
Vec2 sub2(Vec2 a, Vec2 b) noexcept { return {a.x - b.x, a.z - b.z}; }
Vec2 scale2(Vec2 a, float s) noexcept { return {a.x * s, a.z * s}; }
float dot2(Vec2 a, Vec2 b) noexcept { return a.x * b.x + a.z * b.z; }
float length2(Vec2 a) noexcept { return std::hypot(a.x, a.z); }

struct Obb {
    Vec2 centre{};
    Vec2 forward{}; // unit
    Vec2 right{};   // unit
    float halfLength = 0.0F;
    float halfWidth = 0.0F;
};

Obb makeObb(const VehiclePose& pose,
            const VehicleFootprint& footprint) noexcept {
    Obb obb{};
    obb.centre = {pose.position.x, pose.position.z};
    obb.forward = {std::sin(pose.yaw), std::cos(pose.yaw)};
    obb.right = {std::cos(pose.yaw), -std::sin(pose.yaw)};
    obb.halfLength = footprint.halfLength;
    obb.halfWidth = footprint.halfWidth;
    return obb;
}

float obbRadiusOnAxis(const Obb& obb, Vec2 axis) noexcept {
    return obb.halfLength * std::fabs(dot2(obb.forward, axis)) +
           obb.halfWidth * std::fabs(dot2(obb.right, axis));
}

// SAT penetration of the OBB against a convex XZ polygon
// (AABB rect or triangle). On overlap returns the minimum
// translation axis/depth pushing the OBB out.
bool obbVsPolygon(const Obb& obb, const Vec2* points, int count,
                  Vec2& outNormal, float& outDepth) noexcept {
    Vec2 polyCentre{};
    for (int i = 0; i < count; ++i) {
        polyCentre = add2(polyCentre, points[i]);
    }
    polyCentre = scale2(polyCentre, 1.0F / static_cast<float>(count));

    // Candidate axes: OBB axes + polygon edge normals.
    Vec2 axes[5] = {obb.forward, obb.right, {}, {}, {}};
    int axisCount = 2;
    for (int i = 0; i < count && axisCount < 5; ++i) {
        const Vec2 edge = sub2(points[(i + 1) % count], points[i]);
        const float len = length2(edge);
        if (len <= kEpsilon) {
            continue;
        }
        axes[axisCount++] = {-edge.z / len, edge.x / len};
    }
    float bestDepth = 1.0e9F;
    Vec2 bestAxis{};
    for (int a = 0; a < axisCount; ++a) {
        const Vec2 axis = axes[a];
        const float obbCentre = dot2(obb.centre, axis);
        const float obbRadius = obbRadiusOnAxis(obb, axis);
        float polyMin = 1.0e9F;
        float polyMax = -1.0e9F;
        for (int i = 0; i < count; ++i) {
            const float projected = dot2(points[i], axis);
            polyMin = std::min(polyMin, projected);
            polyMax = std::max(polyMax, projected);
        }
        const float overlap =
            std::min(obbCentre + obbRadius, polyMax) -
            std::max(obbCentre - obbRadius, polyMin);
        if (overlap <= 0.0F) {
            return false; // separating axis
        }
        if (overlap < bestDepth) {
            bestDepth = overlap;
            bestAxis = axis;
            // Orient away from the polygon centre.
            if (dot2(sub2(obb.centre, polyCentre), bestAxis) < 0.0F) {
                bestAxis = scale2(bestAxis, -1.0F);
            }
        }
    }
    outNormal = bestAxis;
    outDepth = bestDepth;
    return true;
}

bool heightBlocks(float shapeBottom, float shapeTop, float poseY,
                  const VehicleFootprint& footprint) noexcept {
    // Kerbs/low props at or below step height are driven over;
    // anything whose bottom is above the roof is driven under.
    return shapeTop > poseY + footprint.stepHeight &&
           shapeBottom < poseY + footprint.height;
}

} // namespace

bool vehicleGround(const collision::World& world,
                   const VehiclePose& pose,
                   const VehicleFootprint& footprint, float& outY,
                   float& outPitch, float& outRoll) {
    const Vec2 forward{std::sin(pose.yaw), std::cos(pose.yaw)};
    const Vec2 right{std::cos(pose.yaw), -std::sin(pose.yaw)};
    const float wheelForward = footprint.halfLength * 0.62F;
    const float wheelRight = footprint.halfWidth * 0.8F;
    const collision::Params params{};
    float heights[4] = {};
    bool found[4] = {};
    int foundCount = 0;
    const float offsets[4][2] = {{wheelForward, wheelRight},
                                 {wheelForward, -wheelRight},
                                 {-wheelForward, wheelRight},
                                 {-wheelForward, -wheelRight}};
    for (int i = 0; i < 4; ++i) {
        const Vec2 point =
            add2({pose.position.x, pose.position.z},
                 add2(scale2(forward, offsets[i][0]),
                      scale2(right, offsets[i][1])));
        Vec3 normal{};
        found[i] = world.groundHeightAt(point.x, point.z,
                                        pose.position.y, 0.6F, 2.0F,
                                        params, heights[i], normal);
        if (found[i]) {
            ++foundCount;
        }
    }
    if (foundCount < 2) {
        return false;
    }
    float sum = 0.0F;
    for (int i = 0; i < 4; ++i) {
        if (found[i]) {
            sum += heights[i];
        }
    }
    outY = sum / static_cast<float>(foundCount);
    const auto average = [&](int a, int b) {
        if (found[a] && found[b]) return (heights[a] + heights[b]) * 0.5F;
        if (found[a]) return heights[a];
        if (found[b]) return heights[b];
        return outY;
    };
    const float front = average(0, 1);
    const float rear = average(2, 3);
    const float rightSide = average(0, 2);
    const float leftSide = average(1, 3);
    outPitch = std::atan2(front - rear, 2.0F * wheelForward);
    outRoll = std::atan2(rightSide - leftSide, 2.0F * wheelRight);
    return true;
}

VehicleMoveResult moveVehicle(const collision::World& world,
                              const VehiclePose& pose, Vec3 deltaXZ,
                              float yawDelta,
                              const VehicleFootprint& rawFootprint) {
    VehicleMoveResult result{};
    result.pose = pose;
    result.groundY = pose.position.y;
    if (!finiteVec(pose.position) || !std::isfinite(pose.yaw) ||
        !finiteVec(deltaXZ) || !std::isfinite(yawDelta)) {
        return result;
    }
    VehicleFootprint footprint = rawFootprint;
    footprint.halfLength =
        clampFloat(finiteOr(footprint.halfLength, 2.2F), 0.3F, 6.0F);
    footprint.halfWidth =
        clampFloat(finiteOr(footprint.halfWidth, 0.95F), 0.2F, 3.0F);
    footprint.height =
        clampFloat(finiteOr(footprint.height, 1.5F), 0.3F, 4.0F);
    footprint.stepHeight =
        clampFloat(finiteOr(footprint.stepHeight, 0.25F), 0.0F, 1.0F);

    // Substeps bound corner travel (translation + rotation arc)
    // to 0.1 m; longer requests truncate instead of tunnelling.
    const float cornerRadius =
        std::hypot(footprint.halfLength, footprint.halfWidth);
    const float travel = std::hypot(deltaXZ.x, deltaXZ.z) +
                         std::fabs(yawDelta) * cornerRadius;
    constexpr int kMaxSubsteps = 256;
    float scale = 1.0F;
    if (travel > 0.1F * static_cast<float>(kMaxSubsteps)) {
        scale = 0.1F * static_cast<float>(kMaxSubsteps) / travel;
        result.truncated = true;
    }
    const int substeps =
        std::max(1, std::min(kMaxSubsteps, static_cast<int>(std::ceil(
                                               travel * scale / 0.1F))));
    const Vec2 stepDelta{deltaXZ.x * scale /
                             static_cast<float>(substeps),
                         deltaXZ.z * scale /
                             static_cast<float>(substeps)};
    const float stepYaw = yawDelta * scale /
                          static_cast<float>(substeps);

    // Broadphase once for the whole swept path: iterating every
    // resident triangle per substep (up to 90k) would dwarf the
    // frame budget the grid exists to protect.
    std::vector<collision::BoxShape> nearBoxes;
    std::vector<collision::TriangleShape> nearTriangles;
    {
        const float reach = cornerRadius + 0.5F;
        const float endX = pose.position.x + deltaXZ.x * scale;
        const float endZ = pose.position.z + deltaXZ.z * scale;
        world.gatherShapes(
            std::min(pose.position.x, endX) - reach,
            std::min(pose.position.z, endZ) - reach,
            std::max(pose.position.x, endX) + reach,
            std::max(pose.position.z, endZ) + reach, nearBoxes,
            nearTriangles);
    }
    VehiclePose current = pose;
    for (int i = 0; i < substeps; ++i) {
        current.position.x += stepDelta.x;
        current.position.z += stepDelta.z;
        current.yaw += stepYaw;
        // Depenetrate iteratively (corner between two walls).
        for (int iteration = 0; iteration < 4; ++iteration) {
            const Obb obb = makeObb(current, footprint);
            const float reach = cornerRadius + 0.5F;
            bool anyHit = false;
            Vec2 deepestNormal{};
            float deepestDepth = 0.0F;
            for (const collision::BoxShape& shape : nearBoxes) {
                if ((shape.flags & collision::ShapeSolid) == 0) {
                    continue;
                }
                const collision::Aabb& box = shape.box;
                if (box.max.x < current.position.x - reach ||
                    box.min.x > current.position.x + reach ||
                    box.max.z < current.position.z - reach ||
                    box.min.z > current.position.z + reach ||
                    !heightBlocks(box.min.y, box.max.y,
                                  current.position.y, footprint)) {
                    continue;
                }
                const Vec2 rect[4] = {{box.min.x, box.min.z},
                                      {box.max.x, box.min.z},
                                      {box.max.x, box.max.z},
                                      {box.min.x, box.max.z}};
                Vec2 normal{};
                float depth = 0.0F;
                if (obbVsPolygon(obb, rect, 4, normal, depth) &&
                    depth > deepestDepth) {
                    // Deep-inside (streamed building over the
                    // car): never teleport out, matching the
                    // capsule mover.
                    if (depth > 2.0F) {
                        continue;
                    }
                    deepestDepth = depth;
                    deepestNormal = normal;
                    anyHit = true;
                }
            }
            for (const collision::TriangleShape& shape :
                 nearTriangles) {
                if ((shape.flags & collision::ShapeSolid) == 0) {
                    continue;
                }
                const collision::Triangle& tri = shape.triangle;
                const float loX = std::min({tri.a.x, tri.b.x, tri.c.x});
                const float hiX = std::max({tri.a.x, tri.b.x, tri.c.x});
                const float loZ = std::min({tri.a.z, tri.b.z, tri.c.z});
                const float hiZ = std::max({tri.a.z, tri.b.z, tri.c.z});
                const float loY = std::min({tri.a.y, tri.b.y, tri.c.y});
                const float hiY = std::max({tri.a.y, tri.b.y, tri.c.y});
                if (hiX < current.position.x - reach ||
                    loX > current.position.x + reach ||
                    hiZ < current.position.z - reach ||
                    loZ > current.position.z + reach ||
                    !heightBlocks(loY, hiY, current.position.y,
                                  footprint)) {
                    continue;
                }
                // Walkable-slope triangles are ramps/ground, not
                // walls, even when also flagged solid.
                const Vec3 e1{tri.b.x - tri.a.x, tri.b.y - tri.a.y,
                              tri.b.z - tri.a.z};
                const Vec3 e2{tri.c.x - tri.a.x, tri.c.y - tri.a.y,
                              tri.c.z - tri.a.z};
                const Vec3 n{e1.y * e2.z - e1.z * e2.y,
                             e1.z * e2.x - e1.x * e2.z,
                             e1.x * e2.y - e1.y * e2.x};
                const float nLength =
                    std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
                if (nLength > kEpsilon &&
                    std::fabs(n.y) / nLength >= 0.643F) {
                    continue;
                }
                const Vec2 points[3] = {{tri.a.x, tri.a.z},
                                        {tri.b.x, tri.b.z},
                                        {tri.c.x, tri.c.z}};
                Vec2 normal{};
                float depth = 0.0F;
                if (obbVsPolygon(obb, points, 3, normal, depth) &&
                    depth > deepestDepth && depth <= 2.0F) {
                    deepestDepth = depth;
                    deepestNormal = normal;
                    anyHit = true;
                }
            }
            if (!anyHit) {
                break;
            }
            current.position.x += deepestNormal.x * deepestDepth;
            current.position.z += deepestNormal.z * deepestDepth;
            result.hit = true;
            if (deepestDepth > result.penetration) {
                result.penetration = deepestDepth;
                result.normal = {deepestNormal.x, 0.0F,
                                 deepestNormal.z};
            }
        }
    }
    result.pose = current;
    float groundY = current.position.y;
    float pitch = 0.0F;
    float roll = 0.0F;
    if (vehicleGround(world, current, footprint, groundY, pitch,
                      roll)) {
        result.grounded = true;
        result.groundY = groundY;
        result.pitch = pitch;
        result.roll = roll;
        result.pose.position.y = groundY;
    }
    return result;
}

bool resolveCirclePair(CircleBody& a, CircleBody& b,
                       float shareA) noexcept {
    if (!finiteVec(a.position) || !finiteVec(b.position)) {
        return false;
    }
    const float radiusA = clampFloat(finiteOr(a.radius, 0.38F), 0.0F, 5.0F);
    const float radiusB = clampFloat(finiteOr(b.radius, 0.38F), 0.0F, 5.0F);
    const float heightA = clampFloat(finiteOr(a.height, 1.8F), 0.0F, 5.0F);
    const float heightB = clampFloat(finiteOr(b.height, 1.8F), 0.0F, 5.0F);
    if (a.position.y >= b.position.y + heightB ||
        b.position.y >= a.position.y + heightA) {
        return false; // different storeys / jumping over
    }
    Vec2 delta{a.position.x - b.position.x,
               a.position.z - b.position.z};
    const float minDistance = radiusA + radiusB;
    float distance = length2(delta);
    if (distance >= minDistance) {
        return false;
    }
    if (distance <= kEpsilon) {
        delta = {1.0F, 0.0F}; // deterministic, never NaN
        distance = 0.0F;
    } else {
        delta = scale2(delta, 1.0F / distance);
    }
    const float overlap = minDistance - distance;
    const float share = clampFloat(finiteOr(shareA, 0.5F), 0.0F, 1.0F);
    a.position.x += delta.x * overlap * share;
    a.position.z += delta.z * overlap * share;
    b.position.x -= delta.x * overlap * (1.0F - share);
    b.position.z -= delta.z * overlap * (1.0F - share);
    return true;
}

} // namespace sdie::physics

namespace {

sdie::collision::World& bridgeWorld() {
    static sdie::collision::World world;
    return world;
}

bool finiteFloat(float v) { return std::isfinite(v); }

} // namespace

extern "C" int sdie_physics_world_set(const float* boxes,
                                      const float* boxFlags,
                                      int boxCount,
                                      const float* triangles,
                                      const float* triangleFlags,
                                      int triangleCount) {
    if (boxCount < 0 || triangleCount < 0 || boxCount > 1000000 ||
        triangleCount > 4000000) {
        return -1;
    }
    if ((boxCount > 0 && (boxes == nullptr || boxFlags == nullptr)) ||
        (triangleCount > 0 &&
         (triangles == nullptr || triangleFlags == nullptr))) {
        return -2;
    }
    std::vector<sdie::collision::BoxShape> boxShapes;
    boxShapes.reserve(static_cast<std::size_t>(boxCount));
    for (int i = 0; i < boxCount; ++i) {
        const float* b = boxes + static_cast<std::size_t>(i) * 6;
        for (int k = 0; k < 6; ++k) {
            if (!finiteFloat(b[k])) return -3;
        }
        sdie::collision::BoxShape shape{};
        shape.box = {{b[0], b[1], b[2]}, {b[3], b[4], b[5]}};
        shape.flags = static_cast<std::uint32_t>(
            std::max(0.0F, std::min(boxFlags[i], 3.0F)));
        boxShapes.push_back(shape);
    }
    std::vector<sdie::collision::TriangleShape> triangleShapes;
    triangleShapes.reserve(static_cast<std::size_t>(triangleCount));
    for (int i = 0; i < triangleCount; ++i) {
        const float* t = triangles + static_cast<std::size_t>(i) * 9;
        for (int k = 0; k < 9; ++k) {
            if (!finiteFloat(t[k])) return -3;
        }
        sdie::collision::TriangleShape shape{};
        shape.triangle = {{t[0], t[1], t[2]},
                          {t[3], t[4], t[5]},
                          {t[6], t[7], t[8]}};
        shape.flags = static_cast<std::uint32_t>(
            std::max(0.0F, std::min(triangleFlags[i], 3.0F)));
        triangleShapes.push_back(shape);
    }
    bridgeWorld().setShapes(boxShapes, triangleShapes);
    return 0;
}

extern "C" void sdie_physics_world_clear(void) {
    bridgeWorld().clear();
}

extern "C" int sdie_physics_world_counts(int* outBoxes,
                                         int* outTriangles) {
    if (outBoxes == nullptr || outTriangles == nullptr) {
        return -1;
    }
    *outBoxes = static_cast<int>(bridgeWorld().boxCount());
    *outTriangles = static_cast<int>(bridgeWorld().triangleCount());
    return 0;
}

extern "C" int sdie_physics_fixed_advance(float* accumulator,
                                          float frameDt,
                                          float* outAlpha) {
    if (accumulator == nullptr || outAlpha == nullptr) {
        return -1;
    }
    sdie::physics::FixedStepper stepper{};
    stepper.accumulator = *accumulator;
    const auto advance = stepper.advance(frameDt);
    *accumulator = stepper.accumulator;
    *outAlpha = advance.alpha;
    return advance.steps;
}

extern "C" int sdie_physics_character_step(float* state,
                                           const float* wish, int jump,
                                           float dt, float* out) {
    if (state == nullptr || wish == nullptr || out == nullptr) {
        return -1;
    }
    for (int i = 0; i < 5; ++i) {
        if (!finiteFloat(state[i])) return -2;
    }
    sdie::physics::CharacterState character{};
    character.feet = {state[0], state[1], state[2]};
    character.velocityY = state[3];
    character.grounded = state[4] != 0.0F;
    sdie::physics::CharacterInput input{};
    input.wishVelocity = {wish[0], wish[1], wish[2]};
    input.jump = jump != 0;
    const auto result = sdie::physics::stepCharacter(
        bridgeWorld(), character, input,
        sdie::physics::CharacterParams{}, dt);
    state[0] = character.feet.x;
    state[1] = character.feet.y;
    state[2] = character.feet.z;
    state[3] = character.velocityY;
    state[4] = character.grounded ? 1.0F : 0.0F;
    out[0] = result.hitWall ? 1.0F : 0.0F;
    out[1] = result.hitCeiling ? 1.0F : 0.0F;
    out[2] = result.steppedUp ? 1.0F : 0.0F;
    out[3] = result.landed ? 1.0F : 0.0F;
    out[4] = result.groundHeight;
    return 0;
}

extern "C" int sdie_physics_move_capsule(const float* capsule,
                                         const float* displacement,
                                         int wasGrounded, float* out) {
    if (capsule == nullptr || displacement == nullptr ||
        out == nullptr) {
        return -1;
    }
    for (int i = 0; i < 5; ++i) {
        if (!finiteFloat(capsule[i])) return -2;
    }
    for (int i = 0; i < 3; ++i) {
        if (!finiteFloat(displacement[i])) return -2;
    }
    if (capsule[3] <= 0.0F || capsule[4] <= 0.0F) {
        return -3;
    }
    const sdie::collision::Capsule body{
        {capsule[0], capsule[1], capsule[2]}, capsule[3], capsule[4]};
    const auto result = bridgeWorld().moveCapsule(
        body, {displacement[0], displacement[1], displacement[2]},
        wasGrounded != 0, sdie::collision::Params{});
    out[0] = result.feet.x;
    out[1] = result.feet.y;
    out[2] = result.feet.z;
    out[3] = result.grounded ? 1.0F : 0.0F;
    out[4] = result.hitWall ? 1.0F : 0.0F;
    out[5] = result.hitCeiling ? 1.0F : 0.0F;
    out[6] = result.steppedUp ? 1.0F : 0.0F;
    return 0;
}

extern "C" int sdie_physics_depenetrate(float* capsule) {
    if (capsule == nullptr) {
        return -1;
    }
    for (int i = 0; i < 5; ++i) {
        if (!finiteFloat(capsule[i])) return -2;
    }
    if (capsule[3] <= 0.0F || capsule[4] <= 0.0F) {
        return -3;
    }
    sdie::collision::Capsule body{
        {capsule[0], capsule[1], capsule[2]}, capsule[3], capsule[4]};
    const bool moved = bridgeWorld().depenetrate(
        body, sdie::collision::Params{});
    capsule[0] = body.feet.x;
    capsule[1] = body.feet.y;
    capsule[2] = body.feet.z;
    return moved ? 1 : 0;
}

extern "C" int sdie_physics_ground_height(float x, float z,
                                          float referenceY,
                                          float upTolerance,
                                          float downTolerance,
                                          float* outHeight) {
    if (outHeight == nullptr || !finiteFloat(x) || !finiteFloat(z) ||
        !finiteFloat(referenceY)) {
        return -1;
    }
    sdie::Vec3 normal{};
    const bool found = bridgeWorld().groundHeightAt(
        x, z, referenceY, upTolerance, downTolerance,
        sdie::collision::Params{}, *outHeight, normal);
    return found ? 1 : 0;
}

extern "C" int sdie_physics_ground_height_nearest(
    float x, float z, float referenceY, float upTolerance,
    float downTolerance, float* outHeight) {
    if (outHeight == nullptr || !finiteFloat(x) || !finiteFloat(z) ||
        !finiteFloat(referenceY)) {
        return -1;
    }
    sdie::Vec3 normal{};
    const bool found = bridgeWorld().groundHeightNearestAt(
        x, z, referenceY, upTolerance, downTolerance,
        sdie::collision::Params{}, *outHeight, normal);
    return found ? 1 : 0;
}

extern "C" int sdie_physics_vehicle_move(float* pose,
                                         const float* delta,
                                         float yawDelta,
                                         const float* footprint,
                                         float* out) {
    if (pose == nullptr || delta == nullptr || footprint == nullptr ||
        out == nullptr) {
        return -1;
    }
    for (int i = 0; i < 4; ++i) {
        if (!finiteFloat(pose[i]) || !finiteFloat(footprint[i])) {
            return -2;
        }
    }
    for (int i = 0; i < 3; ++i) {
        if (!finiteFloat(delta[i])) return -2;
    }
    if (!finiteFloat(yawDelta)) {
        return -2;
    }
    sdie::physics::VehiclePose vehiclePose{};
    vehiclePose.position = {pose[0], pose[1], pose[2]};
    vehiclePose.yaw = pose[3];
    sdie::physics::VehicleFootprint vehicleFootprint{};
    vehicleFootprint.halfLength = footprint[0];
    vehicleFootprint.halfWidth = footprint[1];
    vehicleFootprint.height = footprint[2];
    vehicleFootprint.stepHeight = footprint[3];
    const auto result = sdie::physics::moveVehicle(
        bridgeWorld(), vehiclePose, {delta[0], delta[1], delta[2]},
        yawDelta, vehicleFootprint);
    pose[0] = result.pose.position.x;
    pose[1] = result.pose.position.y;
    pose[2] = result.pose.position.z;
    pose[3] = result.pose.yaw;
    out[0] = result.hit ? 1.0F : 0.0F;
    out[1] = result.normal.x;
    out[2] = result.normal.z;
    out[3] = result.penetration;
    out[4] = result.grounded ? 1.0F : 0.0F;
    out[5] = result.groundY;
    out[6] = result.pitch;
    out[7] = result.roll;
    return 0;
}

extern "C" float sdie_physics_raycast(const float* origin,
                                      const float* direction,
                                      float maxDistance) {
    if (origin == nullptr || direction == nullptr) {
        return -1.0F;
    }
    return bridgeWorld().raycast(
        {origin[0], origin[1], origin[2]},
        {direction[0], direction[1], direction[2]}, maxDistance,
        sdie::collision::ShapeSolid | sdie::collision::ShapeGround);
}
