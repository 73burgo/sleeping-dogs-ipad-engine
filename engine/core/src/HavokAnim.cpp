#include "sdie/HavokAnim.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <unordered_map>

namespace sdie {
namespace {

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
bool rangeOk(std::size_t offset, std::size_t length, std::size_t total) {
    return offset <= total && length <= total - offset;
}

// UFG chunk: 16-byte header + 64-byte resource header, then the
// Havok packfile. Returns packfile pointer/size, or nullptr.
const std::uint8_t* packfile(const std::uint8_t* chunk, std::size_t chunkSize,
                             std::size_t& packSize) {
    if (!chunk || chunkSize < 80 + 512) return nullptr;
    const std::size_t total = 16 + std::size_t(u32(chunk + 4));
    if (total > chunkSize || total < 80 + 512) return nullptr;
    packSize = total - 80;
    return chunk + 80;
}

AnimQuat quatMul(const AnimQuat& a, const AnimQuat& b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
            a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
AnimVec3 quatRotate(const AnimQuat& q, const AnimVec3& v) {
    const float cx = q.y * v.z - q.z * v.y + q.w * v.x;
    const float cy = q.z * v.x - q.x * v.z + q.w * v.y;
    const float cz = q.x * v.y - q.y * v.x + q.w * v.z;
    return {v.x + 2.0F * (q.y * cz - q.z * cy),
            v.y + 2.0F * (q.z * cx - q.x * cz),
            v.z + 2.0F * (q.x * cy - q.y * cx)};
}
AnimQuat quatNormalized(AnimQuat q) {
    const float length =
        std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (length <= 0.000001F) return {0, 0, 0, 1};
    q.x /= length; q.y /= length; q.z /= length; q.w /= length;
    return q;
}
AnimQuat quatSlerp(AnimQuat a, AnimQuat b, float t) {
    float dot = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    if (dot < 0) {
        b = {-b.x, -b.y, -b.z, -b.w};
        dot = -dot;
    }
    if (dot > 0.9995F) {
        return quatNormalized({a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t,
                               a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t});
    }
    const float theta = std::acos(std::min(1.0F, dot));
    const float sinTheta = std::sin(theta);
    const float wa = std::sin((1.0F - t) * theta) / sinTheta;
    const float wb = std::sin(t * theta) / sinTheta;
    return {a.x * wa + b.x * wb, a.y * wa + b.y * wb,
            a.z * wa + b.z * wb, a.w * wa + b.w * wb};
}

// THREECOMP40 rotation, layout verified on the real clips:
// 3x12-bit components from bit 0, largest-component index at bits
// 36-37, sign of the largest component at bit 38.
AnimQuat threeComp40(const std::uint8_t* p) {
    std::uint64_t v = 0;
    for (int i = 0; i < 5; ++i) v |= std::uint64_t(p[i]) << (8 * i);
    const int largest = static_cast<int>((v >> 36) & 3U);
    const float sign = ((v >> 38) & 1U) ? -1.0F : 1.0F;
    const float range = 1.0F / std::sqrt(2.0F);
    float comps[3];
    float sumSquares = 0;
    for (int i = 0; i < 3; ++i) {
        const std::uint32_t q =
            static_cast<std::uint32_t>((v >> (12 * i)) & 0xFFFU);
        comps[i] = (static_cast<float>(q) / 4095.0F) * 2.0F * range - range;
        sumSquares += comps[i] * comps[i];
    }
    const float rest = std::sqrt(std::max(0.0F, 1.0F - sumSquares));
    float out[4];
    int j = 0;
    for (int i = 0; i < 4; ++i)
        out[i] = (i == largest) ? sign * rest : comps[j++];
    return quatNormalized({out[0], out[1], out[2], out[3]});
}

struct Reader {
    const std::uint8_t* data;
    std::size_t size;
    std::size_t pos;
    bool ok = true;
    std::uint8_t u8() {
        if (!rangeOk(pos, 1, size)) { ok = false; return 0; }
        return data[pos++];
    }
    std::uint16_t u16() {
        if (!rangeOk(pos, 2, size)) { ok = false; return 0; }
        const std::uint16_t v =
            static_cast<std::uint16_t>(data[pos] | (data[pos + 1] << 8));
        pos += 2;
        return v;
    }
    float f32() {
        if (!rangeOk(pos, 4, size)) { ok = false; return 0; }
        const float v = sdie::f32(data + pos);
        pos += 4;
        return v;
    }
    const std::uint8_t* bytes(std::size_t count) {
        if (!rangeOk(pos, count, size)) { ok = false; return data; }
        const std::uint8_t* p = data + pos;
        pos += count;
        return p;
    }
    void align4() { pos = (pos + 3) & ~std::size_t(3); }
};

bool parseScalarSpline(Reader& r, int compCount, AnimSpline& out,
                       int cpBytes = 2) {
    const int count = r.u16();
    const int degree = r.u8();
    if (!r.ok || count <= 0 || count > 4096 || degree < 1 || degree > 3)
        return false;
    const std::uint8_t* knots = r.bytes(
        static_cast<std::size_t>(count + degree + 2));
    if (!r.ok) return false;
    r.align4();
    float ranges[3][2];
    for (int c = 0; c < compCount; ++c) {
        ranges[c][0] = r.f32();
        ranges[c][1] = r.f32();
    }
    out.degree = degree;
    out.compCount = compCount;
    out.knots.assign(knots, knots + count + degree + 2);
    out.controlPoints.reserve(static_cast<std::size_t>(count + 1) * compCount);
    for (int i = 0; i < count + 1; ++i) {
        for (int c = 0; c < compCount; ++c) {
            // Scale splines use u8 control points when the mask
            // quantization byte is 0x05 (NIS clips), u16 at 0x45.
            const float q = cpBytes == 1
                                ? static_cast<float>(r.u8()) / 255.0F
                                : static_cast<float>(r.u16()) / 65535.0F;
            out.controlPoints.push_back(ranges[c][0] +
                                        q * (ranges[c][1] - ranges[c][0]));
        }
    }
    return r.ok;
}

bool parseRotationSpline(Reader& r, AnimSpline& out) {
    const int count = r.u16();
    const int degree = r.u8();
    if (!r.ok || count <= 0 || count > 4096 || degree < 1 || degree > 3)
        return false;
    const std::uint8_t* knots = r.bytes(
        static_cast<std::size_t>(count + degree + 2));
    if (!r.ok) return false;
    out.degree = degree;
    out.compCount = 4;
    out.knots.assign(knots, knots + count + degree + 2);
    out.controlPoints.reserve(static_cast<std::size_t>(count + 1) * 4);
    for (int i = 0; i < count + 1; ++i) {
        const AnimQuat q = threeComp40(r.bytes(5));
        out.controlPoints.insert(out.controlPoints.end(),
                                 {q.x, q.y, q.z, q.w});
    }
    return r.ok;
}

// de Boor evaluation; x is a frame number within the block.
void evalSpline(const AnimSpline& spline, float x, float* out) {
    const int comp = spline.compCount;
    const int pointCount =
        static_cast<int>(spline.controlPoints.size()) / comp;
    const int degree = spline.degree;
    if (pointCount <= 0 || degree < 1 ||
        static_cast<int>(spline.knots.size()) < pointCount + degree + 1) {
        for (int c = 0; c < comp; ++c) out[c] = 0;
        return;
    }
    const int n = pointCount - 1;
    x = std::min(std::max(x, spline.knots[degree]),
                 spline.knots[n + 1] - 0.000001F);
    int k = degree;
    while (k < n && x >= spline.knots[k + 1]) ++k;
    float d[4][4];
    for (int j = 0; j <= degree; ++j)
        for (int c = 0; c < comp; ++c)
            d[j][c] = spline.controlPoints[
                static_cast<std::size_t>(k - degree + j) * comp + c];
    for (int r = 1; r <= degree; ++r) {
        for (int j = degree; j >= r; --j) {
            const int i = k - degree + j;
            const float denom = spline.knots[i + degree - r + 1] -
                                spline.knots[i];
            const float alpha =
                denom == 0 ? 0.0F : (x - spline.knots[i]) / denom;
            for (int c = 0; c < comp; ++c)
                d[j][c] = (1.0F - alpha) * d[j - 1][c] + alpha * d[j][c];
        }
    }
    for (int c = 0; c < comp; ++c) out[c] = d[degree][c];
}

struct LocalTransform {
    AnimVec3 pos;
    AnimQuat quat;
};

std::vector<LocalTransform> sampleLocal(const Skeleton& skeleton,
                                        const AnimClip* clip, float time,
                                        bool loop) {
    std::vector<LocalTransform> local(skeleton.boneCount());
    for (std::size_t i = 0; i < skeleton.boneCount(); ++i)
        local[i] = {skeleton.refPos[i], skeleton.refQuat[i]};
    if (!clip || clip->frames <= 0 || clip->blocks.empty()) return local;
    float frame = time / clip->frameDuration;
    const float lastFrame = static_cast<float>(clip->frames - 1);
    if (loop && lastFrame > 0) {
        frame = std::fmod(frame, lastFrame);
        if (frame < 0) frame += lastFrame;
    } else {
        frame = std::min(std::max(frame, 0.0F), lastFrame);
    }
    const int blockIndex = std::min(
        static_cast<int>(frame) / std::max(1, clip->maxFramesPerBlock),
        static_cast<int>(clip->blocks.size()) - 1);
    const float blockFrame =
        frame - static_cast<float>(blockIndex * clip->maxFramesPerBlock);
    const auto& tracks = clip->blocks[static_cast<std::size_t>(blockIndex)];
    for (std::size_t ti = 0; ti < tracks.size() &&
                            ti < clip->boneIndices.size(); ++ti) {
        const int bone = clip->boneIndices[ti];
        if (bone < 0 || bone >= static_cast<int>(local.size())) continue;
        const AnimTrack& track = tracks[ti];
        LocalTransform& out = local[static_cast<std::size_t>(bone)];
        if (!track.posSpline.empty()) {
            float values[3] = {0, 0, 0};
            evalSpline(track.posSpline, blockFrame, values);
            float* comps[3] = {&out.pos.x, &out.pos.y, &out.pos.z};
            for (int c = 0; c < track.posDynCount; ++c)
                *comps[track.posDyn[c]] = values[c];
        }
        float* comps[3] = {&out.pos.x, &out.pos.y, &out.pos.z};
        for (int c = 0; c < 3; ++c)
            if (track.posHasStatic[c]) *comps[c] = track.posStatic[c];
        if (!track.rotSpline.empty()) {
            float values[4] = {0, 0, 0, 1};
            evalSpline(track.rotSpline, blockFrame, values);
            out.quat = quatNormalized(
                {values[0], values[1], values[2], values[3]});
        } else if (track.hasRotStatic) {
            out.quat = track.rotStatic;
        }
    }
    return local;
}

bool runFk(const Skeleton& skeleton,
           const std::vector<LocalTransform>& local, AnimPose& out) {
    const std::size_t count = skeleton.boneCount();
    if (local.size() != count || count == 0) return false;
    out.worldPos.assign(count, {});
    out.worldQuat.assign(count, {});
    for (std::size_t i = 0; i < count; ++i) {
        const int parent = skeleton.parents[i];
        if (parent < 0 || parent >= static_cast<int>(i)) {
            out.worldPos[i] = local[i].pos;
            out.worldQuat[i] = local[i].quat;
        } else {
            const AnimVec3 rotated =
                quatRotate(out.worldQuat[parent], local[i].pos);
            out.worldPos[i] = {out.worldPos[parent].x + rotated.x,
                               out.worldPos[parent].y + rotated.y,
                               out.worldPos[parent].z + rotated.z};
            out.worldQuat[i] =
                quatNormalized(quatMul(out.worldQuat[parent], local[i].quat));
        }
    }
    out.rootPos = out.worldPos[0];
    return true;
}

}  // namespace

int Skeleton::boneIndex(const std::string& name) const {
    for (std::size_t i = 0; i < boneNames.size(); ++i)
        if (boneNames[i] == name) return static_cast<int>(i);
    return -1;
}

bool parseSkeletonChunk(const std::uint8_t* chunk, std::size_t chunkSize,
                        Skeleton& out, std::string* error) {
    std::size_t packSize = 0;
    const std::uint8_t* data = packfile(chunk, chunkSize, packSize);
    auto fail = [&](const char* message) {
        if (error) *error = message;
        return false;
    };
    if (!data) return fail("skeleton chunk too small");
    if (!rangeOk(416, 4, packSize)) return fail("skeleton header truncated");
    const int boneCount = i32(data + 416);
    if (boneCount <= 0 || boneCount > 512) return fail("bone count implausible");
    if (!rangeOk(512, static_cast<std::size_t>(boneCount) * 2, packSize))
        return fail("parent array truncated");
    out = Skeleton{};
    out.parents.resize(static_cast<std::size_t>(boneCount));
    for (int i = 0; i < boneCount; ++i) {
        const std::uint16_t raw = static_cast<std::uint16_t>(
            data[512 + i * 2] | (data[512 + i * 2 + 1] << 8));
        out.parents[static_cast<std::size_t>(i)] =
            static_cast<std::int16_t>(raw);
    }
    // Bone names: printable strings after the rig name (the string
    // following "hkaSkeleton"), in bone order.
    std::vector<std::string> strings;
    for (std::size_t i = 0; i < packSize;) {
        if (data[i] >= 0x20 && data[i] < 0x7F) {
            std::size_t j = i;
            while (j < packSize && data[j] >= 0x20 && data[j] < 0x7F) ++j;
            if (j - i >= 3)
                strings.emplace_back(reinterpret_cast<const char*>(data + i),
                                     j - i);
            i = j;
        } else {
            ++i;
        }
    }
    std::size_t rigNameIndex = strings.size();
    for (std::size_t i = 0; i + 1 < strings.size(); ++i) {
        if (strings[i] == "hkaSkeleton") {
            rigNameIndex = i + 1;
            break;
        }
    }
    if (rigNameIndex + static_cast<std::size_t>(boneCount) >= strings.size())
        return fail("bone names not found");
    out.boneNames.assign(
        strings.begin() + static_cast<std::ptrdiff_t>(rigNameIndex) + 1,
        strings.begin() + static_cast<std::ptrdiff_t>(rigNameIndex) + 1 +
            boneCount);
    // Reference pose: run of hkQsTransforms (pos xyz + pad, quat xyzw,
    // scale xyz + pad = 48 bytes). Search for the run where every
    // quaternion is unit and every scale is 1.
    std::size_t poseStart = 0;
    int bestOk = 0;
    const std::size_t poseBytes = static_cast<std::size_t>(boneCount) * 48;
    for (std::size_t start = 400; start + poseBytes <= packSize; start += 4) {
        int ok = 0;
        for (int i = 0; i < boneCount; ++i) {
            const std::uint8_t* t = data + start + i * 48;
            const float qx = f32(t + 16), qy = f32(t + 20);
            const float qz = f32(t + 24), qw = f32(t + 28);
            const float norm = qx * qx + qy * qy + qz * qz + qw * qw;
            if (std::abs(norm - 1.0F) < 0.01F &&
                std::abs(f32(t + 32) - 1.0F) < 0.01F &&
                std::abs(f32(t + 36) - 1.0F) < 0.01F &&
                std::abs(f32(t + 40) - 1.0F) < 0.01F &&
                std::abs(f32(t)) < 3.0F && std::abs(f32(t + 4)) < 3.0F &&
                std::abs(f32(t + 8)) < 3.0F)
                ++ok;
        }
        if (ok > bestOk) {
            bestOk = ok;
            poseStart = start;
            if (ok == boneCount) break;
        }
    }
    if (bestOk != boneCount) return fail("reference pose not found");
    out.refPos.resize(static_cast<std::size_t>(boneCount));
    out.refQuat.resize(static_cast<std::size_t>(boneCount));
    for (int i = 0; i < boneCount; ++i) {
        const std::uint8_t* t = data + poseStart + i * 48;
        out.refPos[static_cast<std::size_t>(i)] = {f32(t), f32(t + 4),
                                                   f32(t + 8)};
        out.refQuat[static_cast<std::size_t>(i)] = quatNormalized(
            {f32(t + 16), f32(t + 20), f32(t + 24), f32(t + 28)});
    }
    return true;
}

bool parseAnimationChunk(const std::uint8_t* chunk, std::size_t chunkSize,
                         AnimClip& out, std::string* error) {
    std::size_t packSize = 0;
    const std::uint8_t* data = packfile(chunk, chunkSize, packSize);
    auto fail = [&](const char* message) {
        if (error) *error = message;
        return false;
    };
    if (!data) return fail("animation chunk too small");
    // hkaSplineCompressedAnimation object: type word 3, then duration
    // and track count. Observed at packfile offset 400; scan to be safe.
    std::size_t off = 0;
    bool found = false;
    for (std::size_t candidate = 384; candidate + 120 <= packSize &&
                                      candidate < 1400; candidate += 4) {
        if (u32(data + candidate) != 3) continue;
        const float duration = f32(data + candidate + 4);
        const std::uint32_t tracks = u32(data + candidate + 8);
        if (duration > 0.05F && duration < 600.0F && tracks >= 1 &&
            tracks <= 300) {
            off = candidate;
            found = true;
            break;
        }
    }
    if (!found) return fail("animation object not found");
    out = AnimClip{};
    out.duration = f32(data + off + 4);
    const int trackCount = static_cast<int>(u32(data + off + 8));
    const int floatTracks = static_cast<int>(u32(data + off + 12));
    out.frames = static_cast<int>(u32(data + off + 32));
    const int blockCount = static_cast<int>(u32(data + off + 36));
    out.maxFramesPerBlock = static_cast<int>(u32(data + off + 40));
    out.frameDuration = f32(data + off + 56);
    if (out.frames <= 0 || out.frames > 100000 || blockCount <= 0 ||
        blockCount > 1024 || out.maxFramesPerBlock <= 0 ||
        out.frameDuration <= 0.0F || out.frameDuration > 1.0F)
        return fail("animation header implausible");
    // Five hkArrays after frameDuration: blockOffsets,
    // floatBlockOffsets, transformOffsets, floatOffsets, data.
    std::size_t arraySizes[5];
    for (int i = 0; i < 5; ++i)
        arraySizes[i] = u32(data + off + 60 + i * 12 + 4);
    std::size_t content = off + 120;
    const std::size_t blockOffsetsStart = content;
    for (int i = 0; i < 4; ++i)
        content += (arraySizes[i] * 4 + 3) & ~std::size_t(3);
    // An extracted-motion object (40 bytes) precedes the data blob.
    const std::size_t dataStart = content + 40;
    const std::size_t dataSize = arraySizes[4];
    if (!rangeOk(dataStart, dataSize, packSize))
        return fail("animation data blob outside chunk");
    // Binding: transformTrackToBoneIndices i16 array. Locomotion
    // clips put it at 448; NIS clips (float tracks, testSkeleton
    // string) at 464 with identity indices. Search for the identity
    // sequence first, fall back to 448.
    std::size_t bindingStart = 448;
    for (std::size_t cand = 400; cand + 16 <= off; cand += 2) {
        bool identity = true;
        for (int i = 0; i < 8; ++i) {
            const std::uint16_t raw = static_cast<std::uint16_t>(
                data[cand + i * 2] | (data[cand + i * 2 + 1] << 8));
            if (raw != static_cast<std::uint16_t>(i)) {
                identity = false;
                break;
            }
        }
        if (identity) { bindingStart = cand; break; }
    }
    if (!rangeOk(bindingStart,
                 static_cast<std::size_t>(trackCount) * 2, packSize))
        return fail("binding indices truncated");
    out.boneIndices.resize(static_cast<std::size_t>(trackCount));
    for (int i = 0; i < trackCount; ++i) {
        const std::uint16_t raw = static_cast<std::uint16_t>(
            data[bindingStart + i * 2] |
            (data[bindingStart + i * 2 + 1] << 8));
        out.boneIndices[static_cast<std::size_t>(i)] =
            static_cast<std::int16_t>(raw);
    }
    out.blocks.resize(static_cast<std::size_t>(blockCount));
    for (int block = 0; block < blockCount; ++block) {
        std::size_t blockOffset = 0;
        if (blockCount > 1) {
            if (!rangeOk(blockOffsetsStart + block * 4, 4, packSize))
                return fail("block offsets truncated");
            blockOffset = u32(data + blockOffsetsStart + block * 4);
        }
        const std::size_t masksStart = dataStart + blockOffset;
        if (!rangeOk(masksStart, static_cast<std::size_t>(trackCount) * 4,
                     dataStart + dataSize))
            return fail("block masks outside data blob");
        Reader reader{data, dataStart + dataSize,
                      masksStart + static_cast<std::size_t>(trackCount) * 4 +
                          static_cast<std::size_t>(std::max(0, floatTracks)),
                      true};
        auto& tracks = out.blocks[static_cast<std::size_t>(block)];
        tracks.resize(static_cast<std::size_t>(trackCount));
        for (int ti = 0; ti < trackCount; ++ti) {
            const std::uint8_t* mask = data + masksStart + ti * 4;
            AnimTrack& track = tracks[static_cast<std::size_t>(ti)];
            // Channels in order position, rotation, scale; dynamic
            // spline before static values, 4-byte aligned per channel.
            // A mixed static+dynamical slot is not a plain float in
            // these clips; the reference pose fills that component
            // (verified offline: poses stay correct).
            for (int channel = 0; channel < 3; ++channel) {
                const std::uint8_t m = mask[1 + channel];
                int staticComps[3], dynComps[3];
                int staticCount = 0, dynCount = 0;
                for (int c = 0; c < 3; ++c) {
                    if (m & (1 << c)) staticComps[staticCount++] = c;
                    if (m & (1 << (4 + c))) dynComps[dynCount++] = c;
                }
                if (channel == 1) {  // rotation
                    if (m & 0xF0) {
                        if (!parseRotationSpline(reader, track.rotSpline))
                            return fail("rotation spline truncated");
                    } else if (m & 0x0F) {
                        track.rotStatic = threeComp40(reader.bytes(5));
                        track.hasRotStatic = reader.ok;
                        if (!reader.ok) return fail("static rotation truncated");
                    }
                } else {
                    AnimSpline& spline =
                        channel == 0 ? track.posSpline : track.scaleSpline;
                    if (dynCount > 0) {
                        const int cpBytes =
                            (channel == 2 && mask[0] == 0x05) ? 1 : 2;
                        if (!parseScalarSpline(reader, dynCount, spline,
                                               cpBytes))
                            return fail("scalar spline truncated");
                        auto& dyn = channel == 0 ? track.posDyn
                                                 : track.scaleDyn;
                        for (int c = 0; c < dynCount; ++c) dyn[c] = dynComps[c];
                        if (channel == 0) track.posDynCount = dynCount;
                        else track.scaleDynCount = dynCount;
                    }
                    if (staticCount > 0) {
                        float values[3];
                        for (int c = 0; c < staticCount; ++c)
                            values[c] = reader.f32();
                        if (!reader.ok) return fail("static channel truncated");
                        if (channel == 0 && dynCount == 0) {
                            for (int c = 0; c < staticCount; ++c) {
                                track.posStatic[staticComps[c]] = values[c];
                                track.posHasStatic[staticComps[c]] = true;
                            }
                        }
                    }
                }
                reader.align4();
                if (!reader.ok) return fail("track data truncated");
            }
        }
    }
    return true;
}

bool samplePose(const Skeleton& skeleton, const AnimClip& clip,
                float timeSeconds, bool loop, AnimPose& out) {
    return runFk(skeleton, sampleLocal(skeleton, &clip, timeSeconds, loop),
                 out);
}

bool samplePoseBlend(const Skeleton& skeleton,
                     const AnimClip* clipA, float timeA, bool loopA,
                     const AnimClip* clipB, float timeB, bool loopB,
                     float weightB, AnimPose& out) {
    std::vector<LocalTransform> local =
        sampleLocal(skeleton, clipA, timeA, loopA);
    if (clipB && weightB > 0.001F) {
        const std::vector<LocalTransform> other =
            sampleLocal(skeleton, clipB, timeB, loopB);
        const float w = std::min(1.0F, weightB);
        for (std::size_t i = 0; i < local.size(); ++i) {
            local[i].pos = {
                local[i].pos.x + (other[i].pos.x - local[i].pos.x) * w,
                local[i].pos.y + (other[i].pos.y - local[i].pos.y) * w,
                local[i].pos.z + (other[i].pos.z - local[i].pos.z) * w};
            local[i].quat = quatSlerp(local[i].quat, other[i].quat, w);
        }
    }
    return runFk(skeleton, local, out);
}

std::vector<std::array<float, 12>> skinMatrices(const Skeleton& skeleton,
                                                const AnimPose& pose) {
    const std::size_t count = skeleton.boneCount();
    std::vector<std::array<float, 12>> matrices(count);
    if (pose.worldPos.size() != count) return matrices;
    // Reference-pose world transforms.
    AnimPose refPose;
    std::vector<LocalTransform> refLocal(count);
    for (std::size_t i = 0; i < count; ++i)
        refLocal[i] = {skeleton.refPos[i], skeleton.refQuat[i]};
    if (!runFk(skeleton, refLocal, refPose)) return matrices;
    for (std::size_t i = 0; i < count; ++i) {
        // M = WorldAnim * inverse(WorldRef): rotation Ra * Rr^-1,
        // translation pa - R * pr.
        const AnimQuat invRef = {-refPose.worldQuat[i].x,
                                 -refPose.worldQuat[i].y,
                                 -refPose.worldQuat[i].z,
                                 refPose.worldQuat[i].w};
        const AnimQuat r = quatNormalized(quatMul(pose.worldQuat[i], invRef));
        const float x = r.x, y = r.y, z = r.z, w = r.w;
        float m[9] = {1 - 2 * (y * y + z * z), 2 * (x * y - z * w),
                      2 * (x * z + y * w),
                      2 * (x * y + z * w), 1 - 2 * (x * x + z * z),
                      2 * (y * z - x * w),
                      2 * (x * z - y * w), 2 * (y * z + x * w),
                      1 - 2 * (x * x + y * y)};
        const AnimVec3& pr = refPose.worldPos[i];
        const AnimVec3& pa = pose.worldPos[i];
        matrices[i] = {m[0], m[1], m[2],
                       pa.x - (m[0] * pr.x + m[1] * pr.y + m[2] * pr.z),
                       m[3], m[4], m[5],
                       pa.y - (m[3] * pr.x + m[4] * pr.y + m[5] * pr.z),
                       m[6], m[7], m[8],
                       pa.z - (m[6] * pr.x + m[7] * pr.y + m[8] * pr.z)};
    }
    return matrices;
}

}  // namespace sdie

extern "C" {

int sdie_skeleton_bone_names(const std::uint8_t* chunk, std::size_t chunkSize,
                             char* buffer, std::size_t bufferCapacity) {
    sdie::Skeleton skeleton;
    if (!sdie::parseSkeletonChunk(chunk, chunkSize, skeleton)) return -1;
    if (buffer && bufferCapacity > 0) {
        std::size_t pos = 0;
        for (const std::string& name : skeleton.boneNames) {
            if (pos + name.size() + 1 >= bufferCapacity) break;
            std::memcpy(buffer + pos, name.data(), name.size());
            pos += name.size();
            buffer[pos++] = '\n';
        }
        buffer[pos] = '\0';
    }
    return static_cast<int>(skeleton.boneCount());
}

namespace {
// Parsed skeleton/clip cache (2.1.0 perf): the bridge used to
// re-parse the skeleton and clip chunks on every call - several
// characters per frame made that the dominant CPU cost (23 fps).
// Keyed by size + FNV-1a over head/tail, so identical chunks hit.
std::uint64_t chunkKey(const std::uint8_t* data, std::size_t size) {
    std::uint64_t hash = 1469598103934665603ULL ^ size;
    const std::size_t head = std::min<std::size_t>(size, 4096);
    for (std::size_t i = 0; i < head; ++i) {
        hash = (hash ^ data[i]) * 1099511628211ULL;
    }
    if (size > 4096) {
        for (std::size_t i = size - 4096; i < size; ++i) {
            hash = (hash ^ data[i]) * 1099511628211ULL;
        }
    }
    return hash;
}
std::unordered_map<std::uint64_t, std::shared_ptr<sdie::Skeleton>>
    gSkeletons;
std::unordered_map<std::uint64_t, std::shared_ptr<sdie::AnimClip>> gClips;
std::shared_ptr<sdie::Skeleton> cachedSkeleton(const std::uint8_t* chunk,
                                               std::size_t size) {
    if (!chunk || size == 0) return nullptr;
    const auto key = chunkKey(chunk, size);
    const auto it = gSkeletons.find(key);
    if (it != gSkeletons.end()) return it->second;
    auto skeleton = std::make_shared<sdie::Skeleton>();
    if (!sdie::parseSkeletonChunk(chunk, size, *skeleton)) return nullptr;
    if (gSkeletons.size() > 8) gSkeletons.clear();
    gSkeletons[key] = skeleton;
    return skeleton;
}
std::shared_ptr<sdie::AnimClip> cachedClip(const std::uint8_t* chunk,
                                           std::size_t size) {
    if (!chunk || size == 0) return nullptr;
    const auto key = chunkKey(chunk, size);
    const auto it = gClips.find(key);
    if (it != gClips.end()) return it->second;
    auto clip = std::make_shared<sdie::AnimClip>();
    if (!sdie::parseAnimationChunk(chunk, size, *clip)) return nullptr;
    if (gClips.size() > 64) gClips.clear();
    gClips[key] = clip;
    return clip;
}
} // namespace

int sdie_sample_skin_matrices(const std::uint8_t* skeletonChunk,
                              std::size_t skeletonChunkSize,
                              const std::uint8_t* clipA, std::size_t clipASize,
                              float timeA, int loopA,
                              const std::uint8_t* clipB, std::size_t clipBSize,
                              float timeB, int loopB, float weightB,
                              float* outMatrices, int maxBones,
                              float* outRootDuration) {
    const auto skeletonPtr = cachedSkeleton(skeletonChunk, skeletonChunkSize);
    if (!skeletonPtr) return -1;
    const sdie::Skeleton& skeleton = *skeletonPtr;
    const auto clipPtrA = cachedClip(clipA, clipASize);
    const auto clipPtrB = weightB > 0.001F
                              ? cachedClip(clipB, clipBSize)
                              : nullptr;
    const sdie::AnimClip* a = clipPtrA.get();
    const sdie::AnimClip* b = clipPtrB.get();
    if (clipA && clipASize > 0 && !a) return -1;
    sdie::AnimPose pose;
    if (!sdie::samplePoseBlend(skeleton, a, timeA, loopA != 0, b, timeB,
                               loopB != 0, weightB, pose))
        return -1;
    const auto matrices = sdie::skinMatrices(skeleton, pose);
    const int count = std::min(static_cast<int>(matrices.size()), maxBones);
    if (outMatrices && count > 0)
        std::memcpy(outMatrices, matrices.data(),
                    static_cast<std::size_t>(count) * 12 * sizeof(float));
    if (outRootDuration) {
        outRootDuration[0] = pose.rootPos.x;
        outRootDuration[1] = pose.rootPos.y;
        outRootDuration[2] = pose.rootPos.z;
        outRootDuration[3] = a ? a->duration : 0.0F;
    }
    return count;
}

}  // extern "C"
