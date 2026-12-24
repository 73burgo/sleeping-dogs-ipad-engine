#include "sdie/GroundClassify.hpp"

#include <cmath>
#include <string>

namespace sdie::ground {
namespace {

std::string upper(const char* name) {
    std::string out;
    if (name == nullptr) return out;
    for (const char* p = name; *p != '\0'; ++p) {
        char c = *p;
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        out.push_back(c);
    }
    return out;
}

bool has(const std::string& s, const char* token) {
    return s.find(token) != std::string::npos;
}

template <typename... Tokens>
bool anyHas(const std::string& s, Tokens... tokens) {
    return (has(s, tokens) || ...);
}

bool finite(float v) { return std::isfinite(v); }

} // namespace

std::uint32_t classify(const Input& in) noexcept {
    if (!finite(in.extentX) || !finite(in.extentY) ||
        !finite(in.extentZ) || !finite(in.loZ) || !finite(in.hiZ) ||
        !finite(in.groundZ) || !finite(in.reach) ||
        !finite(in.distance) || !finite(in.diag)) {
        return FlagNone;
    }
    const std::string name = upper(in.name);
    const bool isGeo = in.w2 == 15U;
    const bool collisionProxy =
        has(name, "COLLISION") || has(name, "BLOCKING");
    const bool foliage = anyHas(name, "FOL_", "LEAV", "PALM", "TREE",
                                "TRUNK", "BRANCH", "BUSH", "IVY",
                                "GRASS", "FLOWER", "PLANT", "HEDGE");
    const bool isWater = anyHas(name, "SRF_WATER", "WATERSURFACE",
                                "WATERGROUND", "WATERLEVEL");
    const bool nonSolid =
        foliage || isWater ||
        anyHas(name, "SGN_", "SIGN", "LAMP", "LIGHT", "LANTERN",
               "DECAL", "BLOB", "WIRE", "CABLE", "BANNER", "FLAG",
               "AWNING", "CANOPY", "TARP");
    const bool groundName =
        anyHas(name, "ROAD", "GROUND", "GRND", "FLOOR", "STAIR",
               "RAMP", "SIDEWALK", "PAVER", "PAVEMENT", "PLAZA",
               "STREET", "ASPHALT", "MARKETFLOOR", "GEO", "CELL_",
               "TERRAIN", "LAWN");
    const bool groundSurface =
        !foliage && !isWater &&
        (collisionProxy
             ? has(name, "STAIR")
             : (isGeo || groundName ||
                (in.extentZ < 0.55F && in.loZ <= in.groundZ + 1.0F &&
                 !nonSolid)));

    std::uint32_t flags = FlagNone;
    if (foliage) flags |= FlagFoliage;
    if (nonSolid) flags |= FlagNonSolid;
    if (collisionProxy) flags |= FlagCollisionProxy;
    if (isGeo) flags |= FlagGeo;
    if (groundSurface) flags |= FlagGroundSurface;

    // Render-only LOD cull for merged cells near the player. This
    // must never remove ground (see header): FlagGroundTriangles
    // and FlagGroundBox below deliberately ignore it.
    const bool mergedRenderCull =
        !collisionProxy && isGeo && in.distance < 110.0F &&
        in.diag > 80.0F &&
        (name.rfind("CELL_", 0) == 0 || has(name, "NIGHTMARKET"));
    if (mergedRenderCull) flags |= FlagMergedRenderCull;

    if (groundSurface) {
        // Ground triangles: every ground-surface instance in
        // reach, render-culled or not. The caller applies the
        // per-triangle window and the nearest-first cap.
        if (in.reach < 95.0F) flags |= FlagGroundTriangles;
        // Ground box: flat street-level top, any footprint. Tall
        // geo shells are excluded (AABB top = roof); their
        // triangles above carry the real ground.
        const bool flatStreetTop =
            in.hiZ <= in.groundZ + 2.0F && in.extentZ < 3.0F;
        if (in.reach < 160.0F && flatStreetTop) {
            flags |= FlagGroundBox;
        }
    }
    return flags;
}

bool pickGroundLevel(const float* levels, std::size_t count,
                     float referenceZ, float down, float up,
                     float& outLevel) noexcept {
    if (levels == nullptr || !finite(referenceZ) || !finite(down) ||
        !finite(up) || down < 0.0F || up < 0.0F) {
        return false;
    }
    bool found = false;
    float best = 0.0F;
    for (std::size_t i = 0; i < count; ++i) {
        const float z = levels[i];
        if (!finite(z) || z < referenceZ - down ||
            z > referenceZ + up) {
            continue;
        }
        if (!found ||
            std::fabs(z - referenceZ) < std::fabs(best - referenceZ) ||
            (std::fabs(z - referenceZ) ==
                 std::fabs(best - referenceZ) &&
             z > best)) {
            found = true;
            best = z;
        }
    }
    if (found) outLevel = best;
    return found;
}

} // namespace sdie::ground

extern "C" std::uint32_t sdie_ground_classify(
    const char* name, std::uint32_t w2, float extentX, float extentY,
    float extentZ, float loZ, float hiZ, float groundZ, float reach,
    float distance, float diag) {
    sdie::ground::Input in;
    in.name = name;
    in.w2 = w2;
    in.extentX = extentX;
    in.extentY = extentY;
    in.extentZ = extentZ;
    in.loZ = loZ;
    in.hiZ = hiZ;
    in.groundZ = groundZ;
    in.reach = reach;
    in.distance = distance;
    in.diag = diag;
    return sdie::ground::classify(in);
}

extern "C" int sdie_ground_pick_level(const float* levels, int count,
                                      float referenceZ, float down,
                                      float up, float* outLevel) {
    if (outLevel == nullptr || count < 0) return 0;
    return sdie::ground::pickGroundLevel(
               levels, static_cast<std::size_t>(count), referenceZ,
               down, up, *outLevel)
               ? 1
               : 0;
}
