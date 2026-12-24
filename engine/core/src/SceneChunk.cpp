#include "sdie/SceneChunk.hpp"

#include <cmath>
#include <cstring>

namespace sdie {
namespace {
constexpr std::uint32_t kSceneType = 0x7480E00Bu;

std::uint32_t u32(const std::uint8_t* p) {
    return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) |
           (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
}
std::int32_t i32(const std::uint8_t* p) {
    return static_cast<std::int32_t>(u32(p));
}
float f32(const std::uint8_t* p) {
    const std::uint32_t bits = u32(p);
    float value = 0;
    std::memcpy(&value, &bits, 4);
    return value;
}
bool rangeOk(std::size_t offset, std::size_t length, std::size_t limit) {
    return offset <= limit && length <= limit - offset;
}
std::string fixedName(const std::uint8_t* p, std::size_t capacity) {
    std::size_t length = 0;
    while (length < capacity && p[length] != 0) ++length;
    return std::string(reinterpret_cast<const char*>(p), length);
}

bool parseScene(const std::uint8_t* chunk, std::size_t total,
                SceneData& out) {
    if (total < 192) return false;
    const std::uint32_t w0 = u32(chunk + 80);
    const std::uint32_t w1 = u32(chunk + 84);
    const std::size_t refCount = w0 & 0xFFFFu;
    const std::size_t instanceCount = w0 >> 16;
    const std::size_t extraCount = w1 & 0xFFFFu;
    const std::size_t paletteCount = w1 >> 16;
    if (refCount > 8192 || instanceCount > 65536) return false;
    const std::size_t refsStart = std::size_t(u32(chunk + 88)) + 104;
    const std::size_t instancesStart = std::size_t(u32(chunk + 92)) + 92;
    const std::size_t boxesStart = std::size_t(u32(chunk + 96)) + 96;
    if (!rangeOk(refsStart, refCount * 112, total) ||
        !rangeOk(instancesStart, instanceCount * 80, total) ||
        !rangeOk(boxesStart, instanceCount * 48, total))
        return false;
    for (int axis = 0; axis < 6; ++axis)
        out.worldBBox[std::size_t(axis)] = f32(chunk + 112 + axis * 4);
    const std::size_t formula = 192 + 32 * (paletteCount > 0 ? paletteCount - 1 : 0) +
                                112 * refCount - 16 + 80 * instanceCount +
                                48 * instanceCount + 112 * extraCount;
    out.sizeFormulaOk = formula == total;
    out.refs.reserve(refCount);
    for (std::size_t i = 0; i < refCount; ++i) {
        const std::uint8_t* ref = chunk + refsStart + i * 112;
        SceneRef entry;
        entry.modelId = u32(ref + 12);
        entry.name = fixedName(ref + 32, 36);
        out.refs.push_back(std::move(entry));
    }
    out.instances.reserve(instanceCount);
    for (std::size_t i = 0; i < instanceCount; ++i) {
        const std::size_t offset = instancesStart + i * 80;
        const std::uint8_t* instance = chunk + offset;
        SceneInstance entry;
        entry.id = u32(instance);
        entry.w1 = u32(instance + 4);
        entry.w2 = u32(instance + 8);
        const std::int64_t w3 = i32(instance + 12);
        if (i > 0) {
            const std::int64_t numerator =
                static_cast<std::int64_t>(offset) + w3 -
                static_cast<std::int64_t>(refsStart) + 28;
            if (numerator >= 0 && numerator % 112 == 0) {
                const std::int64_t refIndex = numerator / 112;
                if (refIndex < static_cast<std::int64_t>(refCount))
                    entry.refIndex = static_cast<std::int32_t>(refIndex);
            }
        }
        bool finite = true;
        for (int j = 0; j < 16; ++j) {
            entry.matrix[std::size_t(j)] = f32(instance + 16 + j * 4);
            if (!std::isfinite(entry.matrix[std::size_t(j)])) finite = false;
        }
        if (!finite) continue;
        const std::uint8_t* box = chunk + boxesStart + i * 48;
        entry.box = {f32(box),      f32(box + 4),  f32(box + 8),
                     f32(box + 16), f32(box + 20), f32(box + 24)};
        // A non-finite local box poisoned every downstream
        // consumer: NaN centre/extent passed the reach filters
        // (all comparisons false) and crashed the renderer's
        // sector computation on Int(NaN).
        bool boxFinite = true;
        for (float value : entry.box) {
            if (!std::isfinite(value)) boxFinite = false;
        }
        if (!boxFinite) continue;
        out.instances.push_back(entry);
    }
    return true;
}
} // namespace

std::vector<SceneData> parseSceneChunks(const std::uint8_t* perm,
                                        std::size_t permSize) {
    std::vector<SceneData> scenes;
    if (!perm) return scenes;
    std::size_t offset = 0;
    while (offset + 16 <= permSize) {
        const std::uint32_t type = u32(perm + offset);
        const std::uint32_t size1 = u32(perm + offset + 4);
        const std::uint32_t fourth = u32(perm + offset + 12);
        const std::size_t total = 16 + std::size_t(size1);
        if (size1 < 64 || !rangeOk(offset, total, permSize)) break;
        if (type == kSceneType) {
            SceneData scene;
            std::size_t resourceBase = offset + 16;
            if (fourth > 0 && fourth + 64 <= size1) resourceBase += fourth;
            if (rangeOk(resourceBase, 64, offset + total)) {
                scene.resourceId = u32(perm + resourceBase + 12);
                scene.name = fixedName(perm + resourceBase + 28, 36);
            }
            if (parseScene(perm + offset, total, scene))
                scenes.push_back(std::move(scene));
        }
        offset += total;
    }
    return scenes;
}
} // namespace sdie
