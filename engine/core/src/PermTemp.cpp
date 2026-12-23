#include "sdie/PermTemp.hpp"
#include "sdie/DdsDecode.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <map>
#include <set>
#include <sstream>
#include <utility>

namespace sdie {
namespace {
constexpr std::uint32_t kTextureType = 0xCDBFA090u;
constexpr std::uint32_t kMaterialType = 0xF5F8516Fu;
constexpr std::uint32_t kMeshInfoType = 0x6DF963B3u;
constexpr std::uint32_t kStreamsType = 0x7A971479u;
constexpr std::uint32_t kSkeletonType = 0x982456DBu;
constexpr std::uint32_t kDiffuseSlotType = 0xDCE06689u;

std::uint32_t u32(const std::uint8_t* p) {
    return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) |
           (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
}
std::int32_t i32(const std::uint8_t* p) {
    return static_cast<std::int32_t>(u32(p));
}
std::uint16_t u16(const std::uint8_t* p) {
    return static_cast<std::uint16_t>(p[0] | (p[1] << 8));
}
float f32(const std::uint8_t* p) {
    const std::uint32_t bits = u32(p);
    float value = 0;
    std::memcpy(&value, &bits, 4);
    return value;
}
float halfFloat(std::uint16_t h) {
    const std::uint32_t sign = (h >> 15) & 1;
    const std::uint32_t exp = (h >> 10) & 0x1F;
    const std::uint32_t frac = h & 0x3FF;
    float value;
    if (exp == 0) value = std::ldexp(static_cast<float>(frac) / 1024.0f, -14);
    else if (exp == 31) value = frac ? std::numeric_limits<float>::quiet_NaN()
                                     : std::numeric_limits<float>::infinity();
    else value = std::ldexp(1.0f + static_cast<float>(frac) / 1024.0f,
                            static_cast<int>(exp) - 15);
    return sign ? -value : value;
}
bool rangeOk(std::size_t offset, std::size_t length, std::size_t total) {
    return offset <= total && length <= total - offset;
}
std::string hex32(std::uint32_t v) {
    std::ostringstream out;
    out << "0x" << std::hex << std::uppercase << v;
    return out.str();
}
std::size_t bcBytes(std::uint32_t w, std::uint32_t h, int mode) {
    return std::size_t((w + 3) / 4) * ((h + 3) / 4) * (mode == 1 ? 8 : 16);
}
std::size_t bcMipBytes(std::uint32_t w, std::uint32_t h, int mode) {
    std::size_t total = 0;
    for (;;) {
        total += bcBytes(w, h, mode);
        if (w == 1 && h == 1) break;
        w = std::max(1u, w / 2);
        h = std::max(1u, h / 2);
    }
    return total;
}
bool plausibleDimension(std::int64_t v, std::uint32_t maxDim) {
    return v >= 4 && v <= maxDim && (v & (v - 1)) == 0;
}
// Dimension code seen in texture descriptors: 65541..65547 encodes
// 64..4096 square (low word = log2(size)-1, high word = 1).
std::uint32_t codedDimension(std::int32_t code, std::uint32_t maxDim) {
    const std::uint32_t raw = static_cast<std::uint32_t>(code);
    const std::uint32_t low = raw & 0xFFFFu;
    const std::uint32_t high = raw >> 16;
    if (high != 1 || low < 4 || low > 12) return 0;
    const std::uint32_t dim = 1u << (low + 1);
    return dim <= maxDim ? dim : 0;
}

struct StreamInfo {
    std::size_t dataOffset = 0; // absolute in perm buffer
    std::int32_t stride = 0;
    std::int32_t count = 0;
    std::array<std::int32_t, 32> fields{};
};
struct ChunkInfo {
    std::uint32_t type = 0;
    std::size_t offset = 0;
    std::size_t totalSize = 0;
    std::uint32_t resourceId = 0;
    std::size_t dataOffset = 0; // type-specific fields
    std::string name;
};
} // namespace

PermTempResult parsePermTemp(const std::uint8_t* data, std::size_t dataSize,
                             std::size_t permSize, const PermTempLimits& limits) {
    PermTempResult result;
    if (!data || dataSize == 0) {
        result.errors.push_back("empty payload");
        result.summary = "permTemp empty";
        return result;
    }
    if (permSize == 0 || permSize > dataSize) permSize = dataSize;
    result.permSize = permSize;
    result.tempSize = dataSize - permSize;
    const std::uint8_t* perm = data;
    const std::uint8_t* temp = data + permSize;
    const std::size_t tempSize = result.tempSize;

    std::vector<ChunkInfo> chunks;
    std::map<std::uint32_t, StreamInfo> streams;
    std::map<std::uint32_t, std::uint32_t> materialDiffuse; // material -> texture id
    std::set<std::uint32_t> loadedTextureIds;

    std::size_t offset = 0;
    while (offset + 16 <= permSize) {
        const std::uint32_t type = u32(perm + offset);
        const std::uint32_t size1 = u32(perm + offset + 4);
        const std::uint32_t fourth = u32(perm + offset + 12);
        const std::size_t total = 16 + std::size_t(size1);
        if (size1 < 64 || !rangeOk(offset, total, permSize)) {
            // Zero padding / unknown tail: stop cleanly, keep what we have.
            if (type != 0) {
                result.errors.push_back("chunk " + hex32(type) + " at " +
                    std::to_string(offset) + " size " + std::to_string(size1) +
                    " outside perm " + std::to_string(permSize));
            }
            break;
        }
        ChunkInfo chunk;
        chunk.type = type;
        chunk.offset = offset;
        chunk.totalSize = total;
        // Resource header: 7 words + 36-byte name after the chunk header,
        // shifted by the fourth header word when it is a sane in-chunk value.
        std::size_t resourceBase = offset + 16;
        if (fourth > 0 && fourth + 64 <= size1) resourceBase += fourth;
        if (rangeOk(resourceBase, 64, offset + total)) {
            chunk.resourceId = u32(perm + resourceBase + 12); // vc[3]
            const char* namePtr =
                reinterpret_cast<const char*>(perm + resourceBase + 28);
            std::size_t nameLen = 0;
            while (nameLen < 36 && namePtr[nameLen] != '\0') ++nameLen;
            chunk.name.assign(namePtr, nameLen);
            chunk.dataOffset = resourceBase + 64;
        } else {
            chunk.dataOffset = offset + total;
        }
        chunks.push_back(chunk);
        offset += total;
    }
    result.chunkCount = chunks.size();

    auto fields = [&](const ChunkInfo& chunk, std::size_t count)
        -> std::vector<std::int32_t> {
        std::vector<std::int32_t> out;
        if (!rangeOk(chunk.dataOffset, count * 4, chunk.offset + chunk.totalSize))
            return out;
        out.reserve(count);
        for (std::size_t i = 0; i < count; ++i)
            out.push_back(i32(perm + chunk.dataOffset + i * 4));
        return out;
    };

    // Pass 1: streams and materials (mesh/texture passes need them).
    for (const auto& chunk : chunks) {
        if (chunk.type == kStreamsType) {
            ++result.streamChunks;
            const auto v = fields(chunk, 32);
            if (v.size() < 32) {
                result.errors.push_back("stream chunk truncated");
                continue;
            }
            StreamInfo stream;
            std::copy(v.begin(), v.end(), stream.fields.begin());
            stream.stride = v[3];
            stream.count = v[4];
            stream.dataOffset = chunk.dataOffset + 32 * 4;
            const std::size_t chunkEnd = chunk.offset + chunk.totalSize;
            if (stream.stride <= 0 || stream.stride > 256 || stream.count < 0 ||
                stream.count > 2000000 ||
                !rangeOk(stream.dataOffset,
                         std::size_t(stream.stride) * std::size_t(stream.count),
                         chunkEnd)) {
                result.errors.push_back(
                    "stream id " + std::to_string(chunk.resourceId) +
                    " stride " + std::to_string(stream.stride) + " count " +
                    std::to_string(stream.count) + " outside chunk");
                continue;
            }
            streams[chunk.resourceId] = stream;
        } else if (chunk.type == kMaterialType) {
            ++result.materialChunks;
            const auto vn = fields(chunk, 8);
            if (vn.size() < 8) continue;
            const std::int32_t slotCount = vn[4];
            if (slotCount < 0 || slotCount > 64) {
                result.errors.push_back("material slot count " +
                                        std::to_string(slotCount));
                continue;
            }
            std::size_t cursor = chunk.dataOffset + 8 * 4;
            for (std::int32_t i = 0; i < slotCount; ++i) {
                if (!rangeOk(cursor, 12 * 4, chunk.offset + chunk.totalSize))
                    break;
                const std::uint32_t slotType = u32(perm + cursor);
                const std::uint32_t textureId = u32(perm + cursor + 6 * 4);
                if (slotType == kDiffuseSlotType)
                    materialDiffuse[chunk.resourceId] = textureId;
                cursor += 12 * 4;
            }
        } else if (chunk.type == kSkeletonType) {
            ++result.skeletonChunks;
        } else if (chunk.type == kMeshInfoType) {
            ++result.meshInfoChunks;
        } else if (chunk.type == kTextureType) {
            ++result.textureDescriptors;
        }
    }

    // Pass 2: textures from perm descriptors + temp payload.
    for (const auto& chunk : chunks) {
        if (chunk.type != kTextureType) continue;
        if (result.textures.size() >= limits.maxTextures) break;
        if (loadedTextureIds.count(chunk.resourceId)) continue;
        const auto vn = fields(chunk, 55);
        if (vn.size() < 14) {
            result.errors.push_back("texture descriptor truncated");
            continue;
        }
        const int mode = vn[1];
        const std::int64_t tempOffset = vn[12];
        const std::int64_t tempLength = vn[13];
        if (mode < 1 || mode > 3) {
            result.errors.push_back("texture format code " + std::to_string(mode));
            continue;
        }
        if (tempSize == 0) {
            result.errors.push_back("texture descriptor without temp data");
            continue;
        }
        if (tempOffset < 0 || tempLength <= 0 ||
            !rangeOk(static_cast<std::size_t>(tempOffset),
                     static_cast<std::size_t>(tempLength), tempSize)) {
            result.errors.push_back(
                "texture temp range " + std::to_string(tempOffset) + "+" +
                std::to_string(tempLength) + " outside temp " +
                std::to_string(tempSize));
            continue;
        }
        // Dimension candidates, best first: coded square from vn[4], coded
        // pairs from neighbouring fields, explicit power-of-two field pairs.
        std::vector<std::pair<std::uint32_t, std::uint32_t>> candidates;
        auto addCandidate = [&](std::uint32_t w, std::uint32_t h) {
            if (w && h && std::find(candidates.begin(), candidates.end(),
                                    std::make_pair(w, h)) == candidates.end())
                candidates.emplace_back(w, h);
        };
        const std::uint32_t coded = codedDimension(vn[4], limits.maxTextureDimension);
        addCandidate(coded, coded);
        for (std::size_t i = 2; i + 1 < vn.size() && i < 12; ++i) {
            addCandidate(codedDimension(vn[i], limits.maxTextureDimension),
                         codedDimension(vn[i + 1], limits.maxTextureDimension));
        }
        for (std::size_t i = 0; i + 1 < vn.size() && i < 16; ++i) {
            if (plausibleDimension(vn[i], limits.maxTextureDimension) &&
                plausibleDimension(vn[i + 1], limits.maxTextureDimension))
                addCandidate(static_cast<std::uint32_t>(vn[i]),
                             static_cast<std::uint32_t>(vn[i + 1]));
        }
        std::pair<std::uint32_t, std::uint32_t> chosen{0, 0};
        for (const auto& candidate : candidates) {
            const std::size_t base = bcBytes(candidate.first, candidate.second, mode);
            const std::size_t mips = bcMipBytes(candidate.first, candidate.second, mode);
            if (static_cast<std::size_t>(tempLength) == base ||
                static_cast<std::size_t>(tempLength) == mips) {
                chosen = candidate;
                break;
            }
        }
        if (chosen.first == 0) {
            // Fall back to the coded square when the payload at least holds
            // the base mip; otherwise infer a square from the byte length.
            if (coded && bcBytes(coded, coded, mode) <=
                             static_cast<std::size_t>(tempLength)) {
                chosen = {coded, coded};
            } else {
                for (std::uint32_t dim = 4096; dim >= 16; dim /= 2) {
                    if (dim > limits.maxTextureDimension) continue;
                    if (bcBytes(dim, dim, mode) ==
                            static_cast<std::size_t>(tempLength) ||
                        bcMipBytes(dim, dim, mode) ==
                            static_cast<std::size_t>(tempLength)) {
                        chosen = {dim, dim};
                        break;
                    }
                }
            }
        }
        if (chosen.first == 0) {
            result.errors.push_back(
                "texture dimensions unresolved code " + std::to_string(vn[4]) +
                " format " + std::to_string(mode) + " tempLength " +
                std::to_string(tempLength));
            continue;
        }
        auto decoded = decodeBcTexture(
            temp + tempOffset, static_cast<std::size_t>(tempLength),
            chosen.first, chosen.second, mode);
        if (!decoded.success) {
            result.errors.push_back("texture decode failed: " + decoded.error);
            continue;
        }
        PermTexture texture;
        texture.resourceId = chunk.resourceId;
        texture.width = chosen.first;
        texture.height = chosen.second;
        texture.formatCode = mode;
        texture.name = chunk.name;
        texture.rgba = std::move(decoded.texture.rgba);
        loadedTextureIds.insert(chunk.resourceId);
        result.textures.push_back(std::move(texture));
    }

    std::map<std::uint32_t, std::int32_t> textureIndexById;
    for (std::size_t i = 0; i < result.textures.size(); ++i)
        textureIndexById[result.textures[i].resourceId] =
            static_cast<std::int32_t>(i);

    // Pass 3: meshes from MeshInfo + streams.
    std::size_t totalVertices = 0;
    std::size_t totalIndices = 0;
    for (const auto& chunk : chunks) {
        if (chunk.type != kMeshInfoType) continue;
        const std::size_t chunkEnd = chunk.offset + chunk.totalSize;
        if (!rangeOk(chunk.dataOffset, (15 + 17) * 4, chunkEnd)) {
            result.errors.push_back("meshinfo header truncated");
            continue;
        }
        const std::int32_t meshCount =
            i32(perm + chunk.dataOffset + (15 + 1) * 4); // second header vn[1]
        const std::size_t listBase = chunk.dataOffset + (15 + 17) * 4;
        if (meshCount <= 0 || meshCount > 4096 ||
            !rangeOk(listBase, std::size_t(meshCount) * 4, chunkEnd)) {
            result.errors.push_back("meshinfo count " +
                                    std::to_string(meshCount));
            continue;
        }
        for (std::int32_t m = 0; m < meshCount; ++m) {
            if (result.meshes.size() >= limits.maxMeshes ||
                totalVertices >= limits.maxVertices ||
                totalIndices >= limits.maxIndices)
                break;
            const std::int64_t rel = i32(perm + listBase + std::size_t(m) * 4);
            const std::int64_t entryPos =
                static_cast<std::int64_t>(listBase) + m * 4 + rel;
            if (entryPos < 0 ||
                !rangeOk(static_cast<std::size_t>(entryPos), 36 * 4, chunkEnd)) {
                result.errors.push_back("mesh entry " + std::to_string(m) +
                                        " offset outside chunk");
                continue;
            }
            const std::uint8_t* va = perm + entryPos;
            auto field = [&](int index) { return i32(va + index * 4); };
            const std::uint32_t materialId = static_cast<std::uint32_t>(field(3));
            const std::uint32_t indexStreamId = static_cast<std::uint32_t>(field(11));
            const std::uint32_t vertexStreamId = static_cast<std::uint32_t>(field(15));
            const std::uint32_t uvStreamId = static_cast<std::uint32_t>(field(23));
            const std::int64_t indexStart = field(29);
            const std::int64_t triangleCount = field(30);
            const auto vertexIt = streams.find(vertexStreamId);
            const auto indexIt = streams.find(indexStreamId);
            if (vertexIt == streams.end() || indexIt == streams.end()) {
                result.errors.push_back(
                    "mesh streams missing vertex " +
                    std::to_string(vertexStreamId) + " index " +
                    std::to_string(indexStreamId));
                continue;
            }
            const StreamInfo& vertexStream = vertexIt->second;
            const StreamInfo& indexStream = indexIt->second;
            if (triangleCount <= 0 || triangleCount > 200000 || indexStart < 0 ||
                indexStart + triangleCount * 3 > indexStream.count ||
                indexStream.stride < 2) {
                result.errors.push_back(
                    "mesh index range start " + std::to_string(indexStart) +
                    " tris " + std::to_string(triangleCount) + " stream count " +
                    std::to_string(indexStream.count));
                continue;
            }
            const std::size_t vertexCount =
                static_cast<std::size_t>(vertexStream.count);
            const std::size_t indexCount =
                static_cast<std::size_t>(triangleCount * 3);
            if (vertexCount == 0 || vertexCount > limits.maxVertices ||
                totalVertices + vertexCount > limits.maxVertices ||
                totalIndices + indexCount > limits.maxIndices) {
                result.errors.push_back("mesh vertex/index budget exceeded");
                continue;
            }
            PermMesh mesh;
            mesh.materialId = materialId;
            const auto diffuseIt = materialDiffuse.find(materialId);
            if (diffuseIt != materialDiffuse.end()) {
                mesh.diffuseTextureId = diffuseIt->second;
                const auto texIt = textureIndexById.find(diffuseIt->second);
                if (texIt != textureIndexById.end())
                    mesh.textureIndex = texIt->second;
            }
            mesh.vertices.resize(vertexCount);
            bool finite = true;
            for (std::size_t i = 0; i < vertexCount; ++i) {
                const std::uint8_t* p = perm + vertexStream.dataOffset +
                                        i * std::size_t(vertexStream.stride);
                auto& vertex = mesh.vertices[i];
                if (vertexStream.stride == 16) {
                    // int16 positions scaled by 2^-14 (documented format).
                    vertex.position = {
                        static_cast<float>(static_cast<std::int16_t>(u16(p))) *
                            0.00006103515625f,
                        static_cast<float>(static_cast<std::int16_t>(u16(p + 2))) *
                            0.00006103515625f,
                        static_cast<float>(static_cast<std::int16_t>(u16(p + 4))) *
                            0.00006103515625f};
                } else if (vertexStream.stride >= 12) {
                    vertex.position = {f32(p), f32(p + 4), f32(p + 8)};
                } else {
                    finite = false;
                    break;
                }
                for (float component : vertex.position)
                    if (!std::isfinite(component) || std::abs(component) > 10000)
                        finite = false;
                if (!finite) break;
            }
            if (!finite) {
                result.errors.push_back("mesh vertex stream stride " +
                                        std::to_string(vertexStream.stride) +
                                        " non-finite positions");
                continue;
            }
            const auto uvIt = streams.find(uvStreamId);
            if (uvIt != streams.end() && uvIt->second.stride >= 4 &&
                uvIt->second.count > 0) {
                const StreamInfo& uvStream = uvIt->second;
                const std::size_t uvCount =
                    std::min(vertexCount, static_cast<std::size_t>(uvStream.count));
                for (std::size_t i = 0; i < uvCount; ++i) {
                    const std::uint8_t* p = perm + uvStream.dataOffset +
                                            i * std::size_t(uvStream.stride);
                    float u = halfFloat(u16(p));
                    float v = halfFloat(u16(p + 2));
                    if (!std::isfinite(u)) u = 0;
                    if (!std::isfinite(v)) v = 0;
                    mesh.vertices[i].uv = {u, v};
                }
            }
            mesh.indices.reserve(indexCount);
            bool indicesOk = true;
            for (std::size_t i = 0; i < indexCount; ++i) {
                const std::size_t streamIndex =
                    static_cast<std::size_t>(indexStart) + i;
                const std::uint8_t* p = perm + indexStream.dataOffset +
                                        streamIndex *
                                            std::size_t(indexStream.stride);
                const std::uint32_t index =
                    indexStream.stride >= 4 ? u32(p) : u16(p);
                if (index >= vertexCount) {
                    indicesOk = false;
                    break;
                }
                mesh.indices.push_back(index);
            }
            if (!indicesOk) {
                result.errors.push_back("mesh index out of vertex range");
                continue;
            }
            // Bounds + smooth-ish normals from triangles.
            mesh.boundsMin = mesh.vertices[0].position;
            mesh.boundsMax = mesh.vertices[0].position;
            for (const auto& vertex : mesh.vertices) {
                for (int axis = 0; axis < 3; ++axis) {
                    mesh.boundsMin[axis] =
                        std::min(mesh.boundsMin[axis], vertex.position[axis]);
                    mesh.boundsMax[axis] =
                        std::max(mesh.boundsMax[axis], vertex.position[axis]);
                }
            }
            for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
                auto& a = mesh.vertices[mesh.indices[i]];
                auto& b = mesh.vertices[mesh.indices[i + 1]];
                auto& c = mesh.vertices[mesh.indices[i + 2]];
                const float ux = b.position[0] - a.position[0];
                const float uy = b.position[1] - a.position[1];
                const float uz = b.position[2] - a.position[2];
                const float vx = c.position[0] - a.position[0];
                const float vy = c.position[1] - a.position[1];
                const float vz = c.position[2] - a.position[2];
                const float nx = uy * vz - uz * vy;
                const float ny = uz * vx - ux * vz;
                const float nz = ux * vy - uy * vx;
                for (auto* vertex : {&a, &b, &c}) {
                    vertex->normal[0] += nx;
                    vertex->normal[1] += ny;
                    vertex->normal[2] += nz;
                }
            }
            for (auto& vertex : mesh.vertices) {
                const float length = std::sqrt(vertex.normal[0] * vertex.normal[0] +
                                               vertex.normal[1] * vertex.normal[1] +
                                               vertex.normal[2] * vertex.normal[2]);
                if (length > 1e-9f) {
                    vertex.normal[0] /= length;
                    vertex.normal[1] /= length;
                    vertex.normal[2] /= length;
                } else {
                    vertex.normal = {0, 1, 0};
                }
            }
            totalVertices += vertexCount;
            totalIndices += indexCount;
            result.meshes.push_back(std::move(mesh));
        }
    }

    result.success = !result.textures.empty() || !result.meshes.empty();
    std::ostringstream summary;
    summary << "permTemp perm=" << result.permSize << " temp=" << result.tempSize
            << " chunks=" << result.chunkCount
            << " texDesc=" << result.textureDescriptors
            << " textures=" << result.textures.size()
            << " materials=" << result.materialChunks
            << " streams=" << result.streamChunks
            << " meshInfo=" << result.meshInfoChunks
            << " skeletons=" << result.skeletonChunks
            << " meshes=" << result.meshes.size()
            << " vertices=" << totalVertices << " indices=" << totalIndices;
    if (!result.errors.empty()) {
        summary << " errors=" << result.errors.size() << " first=\""
                << result.errors.front() << "\"";
    }
    result.summary = summary.str();
    return result;
}

// Blob layout (little-endian):
//   char[4] "SDPT", u32 version=1
//   u32 textureCount, u32 meshCount
//   u32 textureDescriptors, u32 materialChunks, u32 streamChunks,
//   u32 meshInfoChunks, u32 skeletonChunks, u32 chunkCount
//   u32 summaryLength, summary bytes
//   per texture: u32 resourceId, u32 width, u32 height, i32 formatCode,
//                u32 nameLength, name bytes, u32 rgbaLength, rgba bytes
//   per mesh: u32 materialId, u32 diffuseTextureId, i32 textureIndex,
//             u32 vertexCount, u32 indexCount,
//             f32 boundsMin[3], f32 boundsMax[3],
//             vertices (pos3, uv2, normal3 = 8 f32), indices u32
std::vector<std::uint8_t> serializePermTemp(const PermTempResult& result) {
    std::vector<std::uint8_t> out;
    auto put32 = [&](std::uint32_t v) {
        out.push_back(std::uint8_t(v));
        out.push_back(std::uint8_t(v >> 8));
        out.push_back(std::uint8_t(v >> 16));
        out.push_back(std::uint8_t(v >> 24));
    };
    auto putFloat = [&](float f) {
        std::uint32_t bits = 0;
        std::memcpy(&bits, &f, 4);
        put32(bits);
    };
    auto putBytes = [&](const void* p, std::size_t n) {
        const auto* bytes = static_cast<const std::uint8_t*>(p);
        out.insert(out.end(), bytes, bytes + n);
    };
    putBytes("SDPT", 4);
    put32(1);
    put32(static_cast<std::uint32_t>(result.textures.size()));
    put32(static_cast<std::uint32_t>(result.meshes.size()));
    put32(static_cast<std::uint32_t>(result.textureDescriptors));
    put32(static_cast<std::uint32_t>(result.materialChunks));
    put32(static_cast<std::uint32_t>(result.streamChunks));
    put32(static_cast<std::uint32_t>(result.meshInfoChunks));
    put32(static_cast<std::uint32_t>(result.skeletonChunks));
    put32(static_cast<std::uint32_t>(result.chunkCount));
    put32(static_cast<std::uint32_t>(result.summary.size()));
    putBytes(result.summary.data(), result.summary.size());
    for (const auto& texture : result.textures) {
        put32(texture.resourceId);
        put32(texture.width);
        put32(texture.height);
        put32(static_cast<std::uint32_t>(texture.formatCode));
        put32(static_cast<std::uint32_t>(texture.name.size()));
        putBytes(texture.name.data(), texture.name.size());
        put32(static_cast<std::uint32_t>(texture.rgba.size()));
        putBytes(texture.rgba.data(), texture.rgba.size());
    }
    for (const auto& mesh : result.meshes) {
        put32(mesh.materialId);
        put32(mesh.diffuseTextureId);
        put32(static_cast<std::uint32_t>(mesh.textureIndex));
        put32(static_cast<std::uint32_t>(mesh.vertices.size()));
        put32(static_cast<std::uint32_t>(mesh.indices.size()));
        for (float v : mesh.boundsMin) putFloat(v);
        for (float v : mesh.boundsMax) putFloat(v);
        for (const auto& vertex : mesh.vertices) {
            for (float v : vertex.position) putFloat(v);
            for (float v : vertex.uv) putFloat(v);
            for (float v : vertex.normal) putFloat(v);
        }
        for (std::uint32_t index : mesh.indices) put32(index);
    }
    return out;
}
} // namespace sdie

extern "C" int sdie_parse_perm_temp(const std::uint8_t* data, std::size_t dataSize,
                                    std::size_t permSize,
                                    std::uint8_t* output,
                                    std::size_t outputCapacity,
                                    std::size_t* outputSize,
                                    char* summaryBuffer,
                                    std::size_t summaryCapacity) {
    const auto result = sdie::parsePermTemp(data, dataSize, permSize);
    const auto blob = sdie::serializePermTemp(result);
    if (outputSize) *outputSize = blob.size();
    if (summaryBuffer && summaryCapacity) {
        const std::size_t n =
            std::min(result.summary.size(), summaryCapacity - 1);
        std::memcpy(summaryBuffer, result.summary.data(), n);
        summaryBuffer[n] = '\0';
    }
    if (output) {
        if (outputCapacity < blob.size()) return 0;
        std::memcpy(output, blob.data(), blob.size());
    }
    return 1;
}
