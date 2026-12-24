#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace sdie {

// Havok spline animation + skeleton decoding for Sleeping Dogs (2012).
// Own implementation from the format layout verified offline against
// Burhan's real Animation.big / Characters.big (24.12.2026, see
// ANIM-REPORT): UFG chunk (16-byte header + 64-byte resource header)
// wrapping a hk_2011.2.0-r1 packfile. Animation chunks carry an
// hkaAnimationBinding (transformTrackToBoneIndices, i16 array at
// packfile offset 448) and an hkaSplineCompressedAnimation (30 fps,
// blocks of <=256 frames; per track a 4-byte TransformMask, then
// position/rotation/scale channels, dynamic spline before static,
// 4-byte aligned; scalar splines are u16-quantized B-splines,
// rotations are THREECOMP40). Skeleton chunks (Characters#876) carry
// an hkaSkeleton: bone count at packfile offset 416, parent i16 array
// at 512, bone-name strings after the rig name, and a reference pose
// of hkQsTransforms (48 bytes per bone).
//
// Skinning (verified on WEI_HEAD / 18K_BRAWLERA01_SKIN_BODY): the
// field-19 vertex stream is stride 8 = 4 u8 palette bone indices +
// 4 u8 weights (sum 255); the BonePalette chunk (0x982456DB) lists
// palette bone names in 64-byte slots. Mesh authoring space is the
// skeleton reference-pose world space scaled by exactly 1/4
// (foot/finger centroids match bone positions at x4), so a skinned
// point is sum(w * WorldAnim * inverse(WorldRef) * (4 * authoring)).
// Animated world axes: x forward, y left, z up.

struct AnimVec3 {
    float x = 0, y = 0, z = 0;
};
struct AnimQuat {
    float x = 0, y = 0, z = 0, w = 1;
};

struct Skeleton {
    std::vector<std::string> boneNames;
    std::vector<int> parents;
    std::vector<AnimVec3> refPos;   // local reference pose
    std::vector<AnimQuat> refQuat;  // local reference pose
    std::size_t boneCount() const { return boneNames.size(); }
    int boneIndex(const std::string& name) const;
};

// chunk = whole UFG chunk (header included), as stored in the entry.
bool parseSkeletonChunk(const std::uint8_t* chunk, std::size_t chunkSize,
                        Skeleton& out, std::string* error = nullptr);

struct AnimSpline {
    int degree = 0;
    std::vector<float> knots;
    // Control points, components per point = compCount (scalar
    // channels) or 4 (rotation quaternions xyzw).
    int compCount = 0;
    std::vector<float> controlPoints;
    bool empty() const { return controlPoints.empty(); }
};

struct AnimTrack {
    // Position / scale: dynamic components (subset of xyz) + static.
    AnimSpline posSpline;
    std::array<int, 3> posDyn{{-1, -1, -1}};
    int posDynCount = 0;
    std::array<float, 3> posStatic{{0, 0, 0}};
    std::array<bool, 3> posHasStatic{{false, false, false}};
    AnimSpline rotSpline;
    bool hasRotStatic = false;
    AnimQuat rotStatic{};
    AnimSpline scaleSpline;
    std::array<int, 3> scaleDyn{{-1, -1, -1}};
    int scaleDynCount = 0;
};

struct AnimClip {
    float duration = 0;
    int frames = 0;
    float frameDuration = 1.0F / 30.0F;
    int maxFramesPerBlock = 256;
    std::vector<int> boneIndices;  // per transform track
    // tracks[block][track]
    std::vector<std::vector<AnimTrack>> blocks;
};

bool parseAnimationChunk(const std::uint8_t* chunk, std::size_t chunkSize,
                         AnimClip& out, std::string* error = nullptr);

struct AnimPose {
    std::vector<AnimVec3> worldPos;
    std::vector<AnimQuat> worldQuat;
    AnimVec3 rootPos{};  // world position of bone 0 (in-place cycles: ~0)
};

// Samples a clip (looping when loop=true) and runs FK on the skeleton.
// Bones without a track keep their reference-pose local transform.
bool samplePose(const Skeleton& skeleton, const AnimClip& clip,
                float timeSeconds, bool loop, AnimPose& out);

// Cross-faded pose: local transforms of clip A blended toward clip B
// by weightB (0..1), then FK. Either clip may be null.
bool samplePoseBlend(const Skeleton& skeleton,
                     const AnimClip* clipA, float timeA, bool loopA,
                     const AnimClip* clipB, float timeB, bool loopB,
                     float weightB, AnimPose& out);

// Per-bone skinning matrices (row-major 3x4: R|t) mapping a point in
// skeleton meters (authoring * 4) to animated world space.
std::vector<std::array<float, 12>> skinMatrices(const Skeleton& skeleton,
                                                const AnimPose& pose);

}  // namespace sdie

extern "C" {
// Writes skeleton bone names, newline separated, into buffer.
// Returns bone count, or -1 on parse failure.
int sdie_skeleton_bone_names(const std::uint8_t* chunk, std::size_t chunkSize,
                             char* buffer, std::size_t bufferCapacity);
// Samples clip A (and optionally blends clip B by weightB) on the
// skeleton and writes per-bone skinning matrices (12 floats each,
// row-major 3x4) into outMatrices (capacity maxBones*12 floats).
// outRootDuration[0..2] = root position, [3] = clip A duration.
// Returns bone count, or -1 on failure. clipB may be null.
int sdie_sample_skin_matrices(const std::uint8_t* skeletonChunk,
                              std::size_t skeletonChunkSize,
                              const std::uint8_t* clipA, std::size_t clipASize,
                              float timeA, int loopA,
                              const std::uint8_t* clipB, std::size_t clipBSize,
                              float timeB, int loopB, float weightB,
                              float* outMatrices, int maxBones,
                              float* outRootDuration);
}
