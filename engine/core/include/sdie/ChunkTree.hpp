#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace sdie {

// Chunk system observed in decompressed Sleeping Dogs BIG entries
// (perm/temp data). Every chunk starts with a 16-byte little-endian header:
//
//   offset 0:  uint32 typeId
//   offset 4:  uint32 declaredSize1
//   offset 8:  uint32 declaredSize2
//   offset 12: uint32 fourthWord (semantics unknown, preserved as-is)
//
// In the observed examples declaredSize1 == declaredSize2 and the total
// chunk size is declaredSize + 16, i.e. the declared size counts the
// payload bytes after the header. The exact engine semantics of the type
// IDs and of fourthWord are not claimed; this module only parses the
// structure defensively and reports statistics plus geometry *candidates*
// (heuristics with a score and a reason, never verified models).

inline constexpr std::size_t chunkHeaderSize = 16;
inline constexpr std::size_t chunkDefaultMaxDepth = 12;
inline constexpr std::size_t chunkDefaultMaxChunks = 65536;
inline constexpr std::size_t chunkDefaultMaxCandidates = 256;

// Type IDs seen in real diagnostic reports so far. Membership only raises
// the plausibility score of a nested header; unknown IDs are still parsed.
[[nodiscard]] bool isKnownChunkTypeId(std::uint32_t typeId) noexcept;

struct ChunkParseOptions {
    // Top-level chunks have depth 1. Headers deeper than maxDepth are not
    // descended into. Values are clamped to sane ranges internally.
    std::size_t maxDepth = chunkDefaultMaxDepth;
    // Hard cap on the total number of accepted chunks (all depths).
    std::size_t maxChunks = chunkDefaultMaxChunks;
    // Hard cap on reported geometry candidates.
    std::size_t maxCandidates = chunkDefaultMaxCandidates;
    // When false, only the sequential top-level chunks are parsed.
    bool searchNested = true;
};

struct ChunkNode {
    std::uint32_t typeId = 0;
    std::uint32_t declaredSize1 = 0;
    std::uint32_t declaredSize2 = 0;
    std::uint32_t fourthWord = 0;
    // Byte offset of the header within the analysed buffer.
    std::size_t offset = 0;
    // Byte offset of the payload (offset + chunkHeaderSize).
    std::size_t payloadOffset = 0;
    // Payload bytes after the header (== declaredSize1 == declaredSize2
    // for every accepted chunk).
    std::size_t payloadSize = 0;
    // chunkHeaderSize + payloadSize.
    std::size_t totalSize = 0;
    // 1 for top-level chunks.
    std::size_t depth = 0;
    bool knownTypeId = false;
    std::vector<ChunkNode> children;
};

struct ChunkTypeFrequency {
    std::uint32_t typeId = 0;
    std::size_t count = 0;
    std::uint64_t totalPayloadBytes = 0;
    bool knownTypeId = false;
};

enum class GeometryCandidateKind : std::uint8_t {
    VertexBuffer = 0,
    IndexBuffer,
    // A chunk whose subtree contains both a vertex and an index candidate.
    // This is only a container heuristic, not a verified model.
    ModelContainer,
};

[[nodiscard]] const char* geometryCandidateKindName(GeometryCandidateKind kind) noexcept;

struct GeometryCandidate {
    GeometryCandidateKind kind = GeometryCandidateKind::VertexBuffer;
    std::uint32_t chunkTypeId = 0;
    std::size_t chunkOffset = 0;
    std::size_t payloadOffset = 0;
    std::size_t payloadSize = 0;
    std::size_t depth = 0;
    // Vertex candidates: bytes per vertex. Index candidates: 2.
    // Model containers: 0.
    std::size_t stride = 0;
    // Vertex candidates: vertex count. Index candidates: index count.
    // Model containers: vertex+index candidates in the subtree.
    std::size_t elementCount = 0;
    // Index candidates only; 0 otherwise.
    std::uint32_t maxIndex = 0;
    // Vertex candidates only: bounding-box extent of sampled positions.
    float extentX = 0.0F;
    float extentY = 0.0F;
    float extentZ = 0.0F;
    // 0..100 heuristic confidence. Not a proof of the payload's meaning.
    int score = 0;
    std::string reason;
};

struct ChunkTreeResult {
    // True when at least one top-level chunk was accepted. A broken or
    // truncated tail after valid chunks still succeeds and is reported via
    // trailingBytes/warnings instead of failing the whole analysis.
    bool success = false;
    std::string error;
    std::vector<ChunkNode> roots;
    std::size_t chunkCount = 0;
    std::size_t topLevelCount = 0;
    // 0 when no chunk was accepted, otherwise the deepest accepted depth
    // (top-level chunks are depth 1).
    std::size_t maxDepth = 0;
    // Bytes after the last accepted top-level chunk that could not be
    // parsed as a chunk (excluding zero padding between chunks).
    std::size_t trailingBytes = 0;
    std::size_t paddingBytes = 0;
    bool chunkCapReached = false;
    bool depthCapReached = false;
    // Sorted by count descending, then typeId ascending.
    std::vector<ChunkTypeFrequency> typeFrequencies;
    // Sorted by score descending.
    std::vector<GeometryCandidate> candidates;
    std::size_t vertexCandidateCount = 0;
    std::size_t indexCandidateCount = 0;
    std::size_t modelCandidateCount = 0;
    std::vector<std::string> warnings;
};

// Parses top-level chunks sequentially from offset 0, then searches each
// accepted chunk's payload for plausible nested chunks (4-byte aligned
// headers, declared sizes equal and fully inside the parent payload,
// depth/count caps). Every read is bounds-checked; corrupt sizes never
// cause out-of-bounds access, they only stop or skip parsing.
[[nodiscard]] ChunkTreeResult parseChunkTree(
    const std::uint8_t* data,
    std::size_t dataSize,
    const ChunkParseOptions& options = {});

// Compact single-line summary, e.g.
// "chunks=3 top=1 depth=2 trailing=0 types=0x90CE6B7A:1,... "
// "candidates=2 vertex=1 index=1 model=0 best=vertex@32 score=85 ...".
// Contains no newline characters.
[[nodiscard]] std::string summarizeChunkTree(const ChunkTreeResult& result);

} // namespace sdie

extern "C" {

// Narrow C bridge for Swift. Analyses `data` as a chunk tree and writes a
// compact single-line, NUL-terminated summary into `summaryBuffer`
// (truncated safely when the capacity is small; the buffer may be null
// when summaryCapacity is 0). The out-parameters are optional and receive
// the total chunk count, the maximum depth (top-level = 1) and the
// geometry-candidate count. Returns 1 on success (at least one top-level
// chunk accepted) and 0 otherwise; counts and summary are still written
// on failure when possible. Nothing is allocated across the boundary.
int sdie_analyze_chunks(const std::uint8_t* data, std::size_t dataSize,
                        char* summaryBuffer, std::size_t summaryCapacity,
                        int* chunkCount, int* maxDepth, int* candidateCount);

} // extern "C"
