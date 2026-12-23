#include "sdie/ChunkTree.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <utility>

namespace sdie {
namespace {

constexpr std::array<std::uint32_t, 7> knownTypeIds = {
    0x90CE6B7AU, 0x8ACF9964U, 0x1418DD74U, 0xCDBFA090U,
    0x5E73CDD7U, 0xE7F23AEEU, 0xAEDF1081U,
};

std::uint32_t readLe32(const std::uint8_t* data) noexcept {
    return static_cast<std::uint32_t>(data[0]) |
           (static_cast<std::uint32_t>(data[1]) << 8) |
           (static_cast<std::uint32_t>(data[2]) << 16) |
           (static_cast<std::uint32_t>(data[3]) << 24);
}

std::uint16_t readLe16(const std::uint8_t* data) noexcept {
    return static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(data[0]) |
        static_cast<std::uint16_t>(static_cast<std::uint16_t>(data[1]) << 8));
}

float readLeFloat(const std::uint8_t* data) noexcept {
    const std::uint32_t bits = readLe32(data);
    float value = 0.0F;
    static_assert(sizeof(value) == sizeof(bits));
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

struct Header {
    std::uint32_t typeId = 0;
    std::uint32_t declaredSize1 = 0;
    std::uint32_t declaredSize2 = 0;
    std::uint32_t fourthWord = 0;
};

// Strict structural check shared by top-level and nested headers. The
// header must lie fully inside [offset, limit) and its declared payload
// must fit as well; size1 must equal size2 (as in every observed example).
std::optional<Header> readPlausibleHeader(const std::uint8_t* data,
                                          std::size_t offset,
                                          std::size_t limit) noexcept {
    if (data == nullptr || offset > limit || limit - offset < chunkHeaderSize) {
        return std::nullopt;
    }
    Header header;
    header.typeId = readLe32(data + offset);
    header.declaredSize1 = readLe32(data + offset + 4);
    header.declaredSize2 = readLe32(data + offset + 8);
    header.fourthWord = readLe32(data + offset + 12);
    if (header.typeId == 0 || header.typeId == 0xFFFFFFFFU) {
        return std::nullopt;
    }
    if (header.declaredSize1 != header.declaredSize2) {
        return std::nullopt;
    }
    const std::size_t availablePayload = limit - offset - chunkHeaderSize;
    if (static_cast<std::size_t>(header.declaredSize1) > availablePayload) {
        return std::nullopt;
    }
    return header;
}

struct Parser {
    const std::uint8_t* data = nullptr;
    std::size_t dataSize = 0;
    ChunkParseOptions options;
    std::size_t acceptedChunks = 0;
    bool chunkCapReached = false;
    bool depthCapReached = false;

    ChunkNode makeNode(const Header& header, std::size_t offset,
                       std::size_t depth) const {
        ChunkNode node;
        node.typeId = header.typeId;
        node.declaredSize1 = header.declaredSize1;
        node.declaredSize2 = header.declaredSize2;
        node.fourthWord = header.fourthWord;
        node.offset = offset;
        node.payloadOffset = offset + chunkHeaderSize;
        node.payloadSize = static_cast<std::size_t>(header.declaredSize1);
        node.totalSize = chunkHeaderSize + node.payloadSize;
        node.depth = depth;
        node.knownTypeId = isKnownChunkTypeId(header.typeId);
        return node;
    }

    // Extra plausibility evidence for a nested candidate beyond the strict
    // structural check, so random payload bytes (vertices, texture data)
    // are not mistaken for chunk headers.
    int nestedScore(const Header& header, std::size_t offset,
                    std::size_t payloadStart, std::size_t payloadEnd) const {
        int score = 0;
        const std::size_t chunkEnd =
            offset + chunkHeaderSize + static_cast<std::size_t>(header.declaredSize1);
        if (isKnownChunkTypeId(header.typeId)) {
            score += 3;
        }
        if (offset == payloadStart) {
            score += 2;
        }
        if (chunkEnd == payloadEnd) {
            score += 2;
        } else if (readPlausibleHeader(data, chunkEnd, payloadEnd).has_value()) {
            // A plausible sibling directly after this chunk.
            score += 2;
        }
        if (header.declaredSize1 % 4U == 0U) {
            score += 1;
        }
        // fourthWord is 0 or small in the observed examples; a huge value
        // looks more like payload data than a header field.
        if (header.fourthWord <= 0x00100000U) {
            score += 1;
        }
        return score;
    }

    void parseChildren(ChunkNode& node) {
        if (!options.searchNested || node.payloadSize < chunkHeaderSize) {
            return;
        }
        if (node.depth >= options.maxDepth) {
            depthCapReached = true;
            return;
        }
        const std::size_t payloadStart = node.payloadOffset;
        const std::size_t payloadEnd = payloadStart + node.payloadSize;
        std::size_t offset = payloadStart;
        // Headers are searched at 4-byte alignment relative to the buffer.
        if (offset % 4 != 0) {
            offset += 4 - (offset % 4);
        }
        while (offset + chunkHeaderSize <= payloadEnd) {
            if (acceptedChunks >= options.maxChunks) {
                chunkCapReached = true;
                return;
            }
            const std::optional<Header> header =
                readPlausibleHeader(data, offset, payloadEnd);
            bool accept = false;
            if (header.has_value()) {
                // An empty nested chunk is only trusted for known type
                // IDs; zero-filled payload would otherwise match easily.
                const bool emptyOk = header->declaredSize1 > 0 ||
                                     isKnownChunkTypeId(header->typeId);
                accept = emptyOk &&
                         nestedScore(*header, offset, payloadStart, payloadEnd) >= 4;
            }
            if (!accept) {
                offset += 4;
                continue;
            }
            ChunkNode child = makeNode(*header, offset, node.depth + 1);
            ++acceptedChunks;
            parseChildren(child);
            offset += child.totalSize;
            if (offset % 4 != 0) {
                // Skip alignment padding after an unaligned payload; the
                // padding bytes themselves are not interpreted.
                offset += 4 - (offset % 4);
            }
            node.children.push_back(std::move(child));
        }
    }
};

void collectStats(const ChunkNode& node, ChunkTreeResult& result,
                  std::map<std::uint32_t, ChunkTypeFrequency>& frequencies) {
    ++result.chunkCount;
    result.maxDepth = std::max(result.maxDepth, node.depth);
    ChunkTypeFrequency& frequency = frequencies[node.typeId];
    frequency.typeId = node.typeId;
    ++frequency.count;
    frequency.totalPayloadBytes += static_cast<std::uint64_t>(node.payloadSize);
    frequency.knownTypeId = node.knownTypeId;
    for (const ChunkNode& child : node.children) {
        collectStats(child, result, frequencies);
    }
}

// --- Geometry candidate heuristics -------------------------------------
// These only ever produce scored candidates with a stated reason. A high
// score means "worth a closer look", never "this is a model".

bool plausibleCoordinate(float value) noexcept {
    if (!std::isfinite(value)) {
        return false;
    }
    const float magnitude = std::abs(value);
    // Zero is fine; tiny denormal-like values usually mean integer or
    // index data reinterpreted as float. Very large values are not
    // plausible model/world coordinates for this diagnostic.
    return magnitude == 0.0F || (magnitude >= 1.0e-6F && magnitude <= 10000.0F);
}

std::optional<GeometryCandidate> vertexCandidate(const std::uint8_t* data,
                                                 const ChunkNode& node) {
    static constexpr std::array<std::size_t, 11> strides = {
        12, 16, 20, 24, 28, 32, 36, 40, 48, 56, 64};
    const std::uint8_t* payload = data + node.payloadOffset;
    std::optional<GeometryCandidate> best;

    for (const std::size_t stride : strides) {
        if (node.payloadSize < stride * 3 || node.payloadSize % stride != 0) {
            continue;
        }
        const std::size_t vertexCount = node.payloadSize / stride;
        // Sample evenly, at most ~8192 vertices, always including the
        // first ones so small buffers are checked exhaustively.
        const std::size_t sampleTarget = std::min<std::size_t>(vertexCount, 8192);
        const std::size_t step = std::max<std::size_t>(1, vertexCount / sampleTarget);
        std::size_t sampled = 0;
        std::size_t plausible = 0;
        std::size_t nonZeroTriples = 0;
        float minX = std::numeric_limits<float>::max();
        float minY = std::numeric_limits<float>::max();
        float minZ = std::numeric_limits<float>::max();
        float maxX = std::numeric_limits<float>::lowest();
        float maxY = std::numeric_limits<float>::lowest();
        float maxZ = std::numeric_limits<float>::lowest();
        for (std::size_t index = 0; index < vertexCount; index += step) {
            const std::uint8_t* vertex = payload + index * stride;
            const float x = readLeFloat(vertex);
            const float y = readLeFloat(vertex + 4);
            const float z = readLeFloat(vertex + 8);
            ++sampled;
            if (plausibleCoordinate(x) && plausibleCoordinate(y) &&
                plausibleCoordinate(z)) {
                ++plausible;
                if (x != 0.0F || y != 0.0F || z != 0.0F) {
                    ++nonZeroTriples;
                }
                minX = std::min(minX, x);
                minY = std::min(minY, y);
                minZ = std::min(minZ, z);
                maxX = std::max(maxX, x);
                maxY = std::max(maxY, y);
                maxZ = std::max(maxZ, z);
            }
        }
        if (sampled == 0) {
            continue;
        }
        const double plausibleRatio =
            static_cast<double>(plausible) / static_cast<double>(sampled);
        const double nonZeroRatio =
            static_cast<double>(nonZeroTriples) / static_cast<double>(sampled);
        if (plausibleRatio < 0.95 || nonZeroRatio < 0.5) {
            continue;
        }
        const float extentX = maxX - minX;
        const float extentY = maxY - minY;
        const float extentZ = maxZ - minZ;
        const int extendedAxes = (extentX > 0.0F ? 1 : 0) +
                                 (extentY > 0.0F ? 1 : 0) +
                                 (extentZ > 0.0F ? 1 : 0);
        if (extendedAxes < 2) {
            continue;
        }
        int score = 40;
        score += static_cast<int>(plausibleRatio * 25.0);
        score += static_cast<int>(nonZeroRatio * 10.0);
        score += extendedAxes == 3 ? 10 : 5;
        if (stride == 12 || stride == 16 || stride == 24 || stride == 32) {
            score += 10;
        } else {
            score += 5;
        }
        if (vertexCount >= 100) {
            score += 5;
        }
        score = std::min(score, 100);
        if (score < 60) {
            continue;
        }
        // Prefer the higher score; on a tie prefer the smaller stride
        // (more vertices), which is the more specific interpretation.
        if (best.has_value() && best->score >= score) {
            continue;
        }
        GeometryCandidate candidate;
        candidate.kind = GeometryCandidateKind::VertexBuffer;
        candidate.chunkTypeId = node.typeId;
        candidate.chunkOffset = node.offset;
        candidate.payloadOffset = node.payloadOffset;
        candidate.payloadSize = node.payloadSize;
        candidate.depth = node.depth;
        candidate.stride = stride;
        candidate.elementCount = vertexCount;
        candidate.extentX = extentX;
        candidate.extentY = extentY;
        candidate.extentZ = extentZ;
        candidate.score = score;
        candidate.reason =
            "payload size divisible by stride " + std::to_string(stride) +
            "; sampled float32 xyz triples are finite plausible coordinates";
        best = std::move(candidate);
    }
    return best;
}

std::optional<GeometryCandidate> indexCandidate(const std::uint8_t* data,
                                                const ChunkNode& node) {
    if (node.payloadSize < 6 || node.payloadSize % 2 != 0) {
        return std::nullopt;
    }
    const std::size_t indexCount = node.payloadSize / 2;
    if (indexCount < 3) {
        return std::nullopt;
    }
    const std::uint8_t* payload = data + node.payloadOffset;
    // Scan exhaustively up to 4M indices; sample beyond that.
    const std::size_t scanTarget = std::min<std::size_t>(indexCount, 4'000'000);
    const std::size_t step = std::max<std::size_t>(1, indexCount / scanTarget);
    std::uint32_t maxIndex = 0;
    std::size_t restartIndices = 0;
    std::set<std::uint16_t> distinct;
    for (std::size_t index = 0; index < indexCount; index += step) {
        const std::uint16_t value = readLe16(payload + index * 2);
        if (value == 0xFFFFU) {
            ++restartIndices;
            continue;
        }
        maxIndex = std::max(maxIndex, static_cast<std::uint32_t>(value));
        if (distinct.size() < 65536) {
            distinct.insert(value);
        }
    }
    const std::size_t scanned = (indexCount + step - 1) / step;
    if (maxIndex < 2) {
        return std::nullopt;
    }
    // Plausible max/count relation: an indexed mesh normally references
    // fewer vertices than it has indices. Allow some slack for large
    // buffers, but reject the huge values random/float data produces.
    const bool maxPlausible =
        static_cast<std::size_t>(maxIndex) < indexCount ||
        (indexCount >= 10000 &&
         static_cast<std::size_t>(maxIndex) < indexCount * 2);
    if (!maxPlausible) {
        return std::nullopt;
    }
    if (restartIndices * 20 > scanned) { // >5% restart markers
        return std::nullopt;
    }
    // Degenerate triangles (repeated index within a triple) should be rare
    // in a triangle list. Only meaningful for exhaustive scans.
    double degenerateRatio = 0.0;
    if (step == 1 && indexCount % 3 == 0) {
        std::size_t degenerate = 0;
        const std::size_t triangles = indexCount / 3;
        for (std::size_t triangle = 0; triangle < triangles; ++triangle) {
            const std::uint16_t a = readLe16(payload + triangle * 6);
            const std::uint16_t b = readLe16(payload + triangle * 6 + 2);
            const std::uint16_t c = readLe16(payload + triangle * 6 + 4);
            if (a == b || b == c || a == c) {
                ++degenerate;
            }
        }
        degenerateRatio = triangles == 0
                              ? 0.0
                              : static_cast<double>(degenerate) /
                                    static_cast<double>(triangles);
        if (degenerateRatio > 0.25) {
            return std::nullopt;
        }
    }
    int score = 35;
    if (indexCount % 3 == 0) {
        score += 20;
    }
    if (static_cast<std::size_t>(maxIndex) < indexCount) {
        score += 20;
    } else {
        score += 8;
    }
    // Utilisation: max index should use a good part of the index range,
    // otherwise the payload is probably small integers of another kind.
    const double utilisation =
        static_cast<double>(maxIndex + 1) / static_cast<double>(indexCount);
    if (utilisation >= 0.1) {
        score += 10;
    }
    if (distinct.size() >= 3 &&
        distinct.size() <= static_cast<std::size_t>(maxIndex) + 1) {
        score += 10;
    }
    if (degenerateRatio <= 0.05) {
        score += 5;
    }
    score = std::min(score, 100);
    if (score < 60) {
        return std::nullopt;
    }
    GeometryCandidate candidate;
    candidate.kind = GeometryCandidateKind::IndexBuffer;
    candidate.chunkTypeId = node.typeId;
    candidate.chunkOffset = node.offset;
    candidate.payloadOffset = node.payloadOffset;
    candidate.payloadSize = node.payloadSize;
    candidate.depth = node.depth;
    candidate.stride = 2;
    candidate.elementCount = indexCount;
    candidate.maxIndex = maxIndex;
    candidate.score = score;
    candidate.reason =
        "uint16 sequence, count " + std::to_string(indexCount) +
        (indexCount % 3 == 0 ? " divisible by 3" : " not divisible by 3") +
        ", max index " + std::to_string(maxIndex) +
        " plausible against count";
    return candidate;
}

struct SubtreeCandidates {
    std::size_t vertex = 0;
    std::size_t index = 0;
    int bestScore = 0;
    bool hasModelContainer = false;
};

// Collects leaf vertex/index candidates and adds a model-container
// candidate for the smallest chunk whose subtree contains both kinds.
SubtreeCandidates collectCandidates(const std::uint8_t* data,
                                    const ChunkNode& node,
                                    std::vector<GeometryCandidate>& out,
                                    std::size_t maxCandidates) {
    SubtreeCandidates total;
    if (node.children.empty()) {
        if (auto candidate = vertexCandidate(data, node)) {
            total.vertex = 1;
            total.bestScore = std::max(total.bestScore, candidate->score);
            if (out.size() < maxCandidates) {
                out.push_back(std::move(*candidate));
            }
        }
        if (auto candidate = indexCandidate(data, node)) {
            total.index = 1;
            total.bestScore = std::max(total.bestScore, candidate->score);
            if (out.size() < maxCandidates) {
                out.push_back(std::move(*candidate));
            }
        }
        return total;
    }
    bool childHasModel = false;
    for (const ChunkNode& child : node.children) {
        const SubtreeCandidates childResult =
            collectCandidates(data, child, out, maxCandidates);
        total.vertex += childResult.vertex;
        total.index += childResult.index;
        total.bestScore = std::max(total.bestScore, childResult.bestScore);
        childHasModel = childHasModel || childResult.hasModelContainer;
    }
    if (total.vertex > 0 && total.index > 0 && !childHasModel) {
        total.hasModelContainer = true;
        if (out.size() < maxCandidates) {
            GeometryCandidate candidate;
            candidate.kind = GeometryCandidateKind::ModelContainer;
            candidate.chunkTypeId = node.typeId;
            candidate.chunkOffset = node.offset;
            candidate.payloadOffset = node.payloadOffset;
            candidate.payloadSize = node.payloadSize;
            candidate.depth = node.depth;
            candidate.elementCount = total.vertex + total.index;
            candidate.score = std::min(total.bestScore, 90);
            candidate.reason =
                "subtree contains vertex and index candidates; container "
                "heuristic only, not a verified model";
            out.push_back(std::move(candidate));
        }
    } else {
        total.hasModelContainer = childHasModel;
    }
    return total;
}

std::string hexTypeId(std::uint32_t typeId) {
    static constexpr char digits[] = "0123456789ABCDEF";
    std::string text = "0x00000000";
    for (int position = 0; position < 8; ++position) {
        const int shift = (7 - position) * 4;
        text[static_cast<std::size_t>(2 + position)] =
            digits[(typeId >> shift) & 0xFU];
    }
    return text;
}

int clampToInt(std::size_t value) noexcept {
    const std::size_t limit =
        static_cast<std::size_t>(std::numeric_limits<int>::max());
    return static_cast<int>(std::min(value, limit));
}

} // namespace

bool isKnownChunkTypeId(std::uint32_t typeId) noexcept {
    return std::find(knownTypeIds.begin(), knownTypeIds.end(), typeId) !=
           knownTypeIds.end();
}

const char* geometryCandidateKindName(GeometryCandidateKind kind) noexcept {
    switch (kind) {
        case GeometryCandidateKind::VertexBuffer: return "vertex";
        case GeometryCandidateKind::IndexBuffer: return "index";
        case GeometryCandidateKind::ModelContainer: return "model";
    }
    return "unknown";
}

ChunkTreeResult parseChunkTree(const std::uint8_t* data, std::size_t dataSize,
                               const ChunkParseOptions& options) {
    ChunkTreeResult result;
    if (data == nullptr || dataSize == 0) {
        result.error = "no data";
        result.trailingBytes = dataSize;
        return result;
    }

    Parser parser;
    parser.data = data;
    parser.dataSize = dataSize;
    parser.options = options;
    parser.options.maxDepth = std::clamp<std::size_t>(options.maxDepth, 1, 64);
    parser.options.maxChunks =
        std::clamp<std::size_t>(options.maxChunks, 1, 1'000'000);
    parser.options.maxCandidates =
        std::clamp<std::size_t>(options.maxCandidates, 0, 100'000);

    std::size_t offset = 0;
    while (offset < dataSize) {
        // Skip zero padding (whole 4-byte words) between top-level chunks.
        if (dataSize - offset >= 4 && readLe32(data + offset) == 0) {
            // Only treat it as padding when a plausible chunk follows or
            // the rest is padding too; otherwise it is trailing garbage.
            std::size_t probe = offset;
            while (dataSize - probe >= 4 && readLe32(data + probe) == 0) {
                probe += 4;
            }
            if (probe >= dataSize ||
                readPlausibleHeader(data, probe, dataSize).has_value()) {
                result.paddingBytes += probe - offset;
                offset = probe;
                continue;
            }
        }
        if (parser.acceptedChunks >= parser.options.maxChunks) {
            parser.chunkCapReached = true;
            result.trailingBytes = dataSize - offset;
            break;
        }
        const std::optional<Header> header =
            readPlausibleHeader(data, offset, dataSize);
        if (!header.has_value()) {
            result.trailingBytes = dataSize - offset;
            break;
        }
        ChunkNode node = parser.makeNode(*header, offset, 1);
        ++parser.acceptedChunks;
        parser.parseChildren(node);
        offset += node.totalSize;
        result.roots.push_back(std::move(node));
    }

    result.topLevelCount = result.roots.size();
    result.success = !result.roots.empty();
    result.chunkCapReached = parser.chunkCapReached;
    result.depthCapReached = parser.depthCapReached;
    if (!result.success) {
        result.error = dataSize < chunkHeaderSize
                           ? "data smaller than one chunk header"
                           : "no plausible top-level chunk header "
                             "(type/size fields inconsistent or out of range)";
        return result;
    }
    if (result.trailingBytes > 0) {
        result.warnings.push_back(
            std::to_string(result.trailingBytes) +
            " trailing byte(s) after last top-level chunk not parsed");
    }
    if (result.chunkCapReached) {
        result.warnings.push_back("chunk count cap reached");
    }
    if (result.depthCapReached) {
        result.warnings.push_back("chunk depth cap reached");
    }

    std::map<std::uint32_t, ChunkTypeFrequency> frequencies;
    for (const ChunkNode& root : result.roots) {
        collectStats(root, result, frequencies);
    }
    result.typeFrequencies.reserve(frequencies.size());
    for (const auto& entry : frequencies) {
        result.typeFrequencies.push_back(entry.second);
    }
    std::sort(result.typeFrequencies.begin(), result.typeFrequencies.end(),
              [](const ChunkTypeFrequency& left,
                 const ChunkTypeFrequency& right) {
                  if (left.count != right.count) {
                      return left.count > right.count;
                  }
                  return left.typeId < right.typeId;
              });

    for (const ChunkNode& root : result.roots) {
        collectCandidates(data, root, result.candidates,
                          parser.options.maxCandidates);
    }
    std::sort(result.candidates.begin(), result.candidates.end(),
              [](const GeometryCandidate& left,
                 const GeometryCandidate& right) {
                  if (left.score != right.score) {
                      return left.score > right.score;
                  }
                  return left.chunkOffset < right.chunkOffset;
              });
    for (const GeometryCandidate& candidate : result.candidates) {
        switch (candidate.kind) {
            case GeometryCandidateKind::VertexBuffer:
                ++result.vertexCandidateCount;
                break;
            case GeometryCandidateKind::IndexBuffer:
                ++result.indexCandidateCount;
                break;
            case GeometryCandidateKind::ModelContainer:
                ++result.modelCandidateCount;
                break;
        }
    }
    return result;
}

std::string summarizeChunkTree(const ChunkTreeResult& result) {
    std::string summary = "chunks=" + std::to_string(result.chunkCount) +
                          " top=" + std::to_string(result.topLevelCount) +
                          " depth=" + std::to_string(result.maxDepth) +
                          " trailing=" + std::to_string(result.trailingBytes);
    if (!result.success && !result.error.empty()) {
        summary += " error=" + result.error;
    }
    if (!result.typeFrequencies.empty()) {
        summary += " types=";
        const std::size_t shown =
            std::min<std::size_t>(result.typeFrequencies.size(), 5);
        for (std::size_t index = 0; index < shown; ++index) {
            if (index > 0) {
                summary += ",";
            }
            summary += hexTypeId(result.typeFrequencies[index].typeId) + ":" +
                       std::to_string(result.typeFrequencies[index].count);
        }
        if (result.typeFrequencies.size() > shown) {
            summary += ",+" +
                       std::to_string(result.typeFrequencies.size() - shown) +
                       "more";
        }
    }
    summary += " candidates=" + std::to_string(result.candidates.size()) +
               " vertex=" + std::to_string(result.vertexCandidateCount) +
               " index=" + std::to_string(result.indexCandidateCount) +
               " model=" + std::to_string(result.modelCandidateCount);
    const std::size_t shownCandidates =
        std::min<std::size_t>(result.candidates.size(), 3);
    for (std::size_t index = 0; index < shownCandidates; ++index) {
        const GeometryCandidate& candidate = result.candidates[index];
        summary += index == 0 ? " best=" : " next=";
        summary += geometryCandidateKindName(candidate.kind);
        summary += "@" + std::to_string(candidate.chunkOffset) +
                   " type=" + hexTypeId(candidate.chunkTypeId) +
                   " score=" + std::to_string(candidate.score) +
                   " count=" + std::to_string(candidate.elementCount);
        if (candidate.stride > 0) {
            summary += " stride=" + std::to_string(candidate.stride);
        }
        if (candidate.kind == GeometryCandidateKind::IndexBuffer) {
            summary += " maxIndex=" + std::to_string(candidate.maxIndex);
        }
    }
    if (result.chunkCapReached) {
        summary += " chunkCap=1";
    }
    if (result.depthCapReached) {
        summary += " depthCap=1";
    }
    return summary;
}

} // namespace sdie

extern "C" {

int sdie_analyze_chunks(const std::uint8_t* data, std::size_t dataSize,
                        char* summaryBuffer, std::size_t summaryCapacity,
                        int* chunkCount, int* maxDepth, int* candidateCount) {
    const sdie::ChunkTreeResult result = sdie::parseChunkTree(data, dataSize);
    if (chunkCount != nullptr) {
        *chunkCount = sdie::clampToInt(result.chunkCount);
    }
    if (maxDepth != nullptr) {
        *maxDepth = sdie::clampToInt(result.maxDepth);
    }
    if (candidateCount != nullptr) {
        *candidateCount = sdie::clampToInt(result.candidates.size());
    }
    if (summaryBuffer != nullptr && summaryCapacity > 0) {
        const std::string summary = sdie::summarizeChunkTree(result);
        const std::size_t count =
            std::min(summary.size(), summaryCapacity - 1);
        std::memcpy(summaryBuffer, summary.data(), count);
        summaryBuffer[count] = '\0';
    }
    return result.success ? 1 : 0;
}

} // extern "C"
