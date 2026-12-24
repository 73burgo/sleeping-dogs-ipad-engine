#include "sdie/PermTemp.hpp"
#include "sdie/DdsDecode.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <map>
#include <set>
#include <cctype>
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
// Descriptor temp length is a prefix sum of the mip chain: the
// stored mip count varies (512x512 DXT1 stores 174768 bytes = levels
// down to 2x2, 256x128 DXT5 stores 43680 = down to 8x4). Verified
// on all 207 textures extracted offline from the real archives.
bool bcMipPrefixMatch(std::uint32_t w, std::uint32_t h, int mode,
                      std::size_t tempLength) {
    std::size_t total = 0;
    for (;;) {
        total += bcBytes(w, h, mode);
        if (total == tempLength) return true;
        if (total > tempLength) return false;
        if (w == 1 && h == 1) return false;
        w = std::max(1u, w / 2);
        h = std::max(1u, h / 2);
    }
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

int textureNameScore(const std::string& name) {
    std::string upper = name;
    for (char& c : upper) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    int score = 0;
    auto has = [&](const char* token) { return upper.find(token) != std::string::npos; };
    if (has("_D") || has("DIFFUSE") || has("COLOR")) score += 60;
    for (const char* token : {"BUILDING","ROAD","STREET","WALL","SIGN","SHOP","CONCRETE","ASPHALT","BRICK","PAVER","SIDEWALK","FACADE","STORE","NEON","LANTERN","SHRINE","LOCKBOX","BODYBAG","OBJ_","PROP","VEHICLE","CAR_","CHAR","SKIN","CLOTH","WEI","SHEN","PLAYER","HERO","HEAD","HAIR","FACE"})
        if (has(token)) score += 45;
    for (const char* token : {"_S","SPEC","_N","NORMAL","MINIMAP","FX_","ALPHA","MASK","SHADOW","LIGHTMAP","OCCLUSION","REFLECT","ENV"})
        if (has(token)) score -= 70;
    if (upper.empty()) score -= 20;
    return score;
}

bool isTempPayload(const std::uint8_t* data, std::size_t dataSize) {
    return data && dataSize >= 16 && u32(data) == 0x5E73CDD7u;
}

std::size_t permTempRequiredSize(const std::uint8_t* perm, std::size_t permSize) {
    if (!perm || permSize < 16) return 0;
    std::size_t required = 0;
    std::size_t offset = 0;
    while (offset + 16 <= permSize) {
        const std::uint32_t type = u32(perm + offset);
        const std::uint32_t size1 = u32(perm + offset + 4);
        const std::uint32_t fourth = u32(perm + offset + 12);
        const std::size_t total = 16 + std::size_t(size1);
        if (size1 < 64 || !rangeOk(offset, total, permSize)) break;
        if (type == kTextureType) {
            std::size_t resourceBase = offset + 16;
            if (fourth > 0 && fourth + 64 <= size1) resourceBase += fourth;
            const std::size_t dataOffset = resourceBase + 64;
            if (rangeOk(dataOffset, 14 * 4, offset + total)) {
                const std::int64_t tempOffset = i32(perm + dataOffset + 12 * 4);
                const std::int64_t tempLength = i32(perm + dataOffset + 13 * 4);
                if (tempOffset >= 0 && tempLength > 0)
                    required = std::max(required, static_cast<std::size_t>(
                                                      tempOffset + tempLength));
            }
        }
        offset += total;
    }
    return required;
}

PermTempResult parsePermTempPair(const std::uint8_t* perm, std::size_t permSize,
                                 const std::uint8_t* temp, std::size_t tempSize,
                                 const PermTempLimits& limits) {
    PermTempResult result;
    if (!perm || permSize == 0) {
        result.errors.push_back("empty perm payload");
        result.summary = "permTemp empty";
        return result;
    }
    if (!temp) tempSize = 0;
    result.permSize = permSize;
    result.tempSize = tempSize;
    result.tempRequiredSize = permTempRequiredSize(perm, permSize);
    result.tempPaired = tempSize > 0 && result.tempRequiredSize > 0 &&
                        tempSize >= result.tempRequiredSize;

    std::vector<ChunkInfo> chunks;
    std::map<std::uint32_t, StreamInfo> streams;
    std::map<std::uint32_t, std::uint32_t> materialDiffuse; // material -> texture id
    std::map<std::uint32_t, std::vector<MaterialSlotInfo>> slotsByMaterial;
    std::map<std::string, std::vector<std::string>> palettes;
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
            // Material layout verified on the real archives: 8-word
            // header, one 16-word template slot (0x5C19C934), then
            // 8-word slots with the texture id at +6 words, plus a
            // 4-word trailer. The old 12-word stride read every
            // second slot wrong and missed the diffuse slot
            // (0xDCE06689) in most world materials, which left most
            // of the city untextured.
            std::size_t cursor = chunk.dataOffset + 24 * 4;
            for (std::int32_t i = 0; i < slotCount; ++i) {
                if (!rangeOk(cursor, 8 * 4, chunk.offset + chunk.totalSize))
                    break;
                const std::uint32_t slotType = u32(perm + cursor);
                const std::uint32_t textureId = u32(perm + cursor + 6 * 4);
                MaterialSlotInfo slot{slotType, textureId, chunk.resourceId};
                result.materialSlots.push_back(slot);
                slotsByMaterial[chunk.resourceId].push_back(slot);
                cursor += 8 * 4;
            }
        } else if (chunk.type == kSkeletonType) {
            ++result.skeletonChunks;
            // BonePalette: fields [1, boneCount, 184, ...], bone
            // names in 64-byte slots at dataOffset+192 (verified on
            // WEI_HEAD / 18K_BRAWLERA01_SKIN_BODY palettes).
            const auto v = fields(chunk, 2);
            if (v.size() >= 2 && v[1] > 0 && v[1] <= 256) {
                std::vector<std::string> names;
                bool ok = true;
                for (std::int32_t i = 0; i < v[1]; ++i) {
                    const std::size_t slot =
                        chunk.dataOffset + 192 + std::size_t(i) * 64;
                    if (!rangeOk(slot, 64, chunk.offset + chunk.totalSize)) {
                        ok = false;
                        break;
                    }
                    const char* ptr =
                        reinterpret_cast<const char*>(perm + slot);
                    std::size_t len = 0;
                    while (len < 64 && ptr[len] != '\0') ++len;
                    names.emplace_back(ptr, len);
                }
                if (ok) palettes[chunk.name] = std::move(names);
            }
        } else if (chunk.type == kMeshInfoType) {
            ++result.meshInfoChunks;
        } else if (chunk.type == kTextureType) {
            ++result.textureDescriptors;
        }
    }

    // Diffuse slot selection (1.1.0): the most frequent slot type in
    // Burhan's Game.big#3329 is 0x5C19C934 (411x, always the same texture
    // id) - a shader/template slot, not diffuse. The known diffuse type
    // 0xDCE06689 appears only 78x and most selected meshes had diffuse=0.
    // Score every slot by how well its texture id matches an actual
    // texture descriptor in this entry (and a diffuse-looking name);
    // penalize template types (many uses, almost no distinct ids).
    std::map<std::uint32_t, std::string> descriptorNameById;
    for (const auto& chunk : chunks)
        if (chunk.type == kTextureType)
            descriptorNameById[chunk.resourceId] = chunk.name;
    struct SlotTypeStats {
        std::size_t count = 0;
        std::set<std::uint32_t> textureIds;
        std::size_t descriptorMatches = 0;
    };
    std::map<std::uint32_t, SlotTypeStats> slotTypeStats;
    for (const auto& slot : result.materialSlots) {
        auto& stats = slotTypeStats[slot.slotType];
        ++stats.count;
        if (slot.textureId != 0 && slot.textureId != 0xFFFFFFFFu)
            stats.textureIds.insert(slot.textureId);
        if (descriptorNameById.count(slot.textureId))
            ++stats.descriptorMatches;
    }
    std::map<std::uint32_t, std::size_t> diffuseSlotChoiceCounts;
    for (const auto& [materialId, slots] : slotsByMaterial) {
        int bestScore = -1000000;
        std::uint32_t bestTexture = 0;
        std::uint32_t bestType = 0;
        for (const auto& slot : slots) {
            if (slot.textureId == 0 || slot.textureId == 0xFFFFFFFFu) continue;
            const auto& stats = slotTypeStats[slot.slotType];
            const bool isTemplate = stats.count >= 8 &&
                stats.textureIds.size() <= 2;
            // Slot semantics verified offline on the real archives
            // (descriptor-name suffix per slot type): 0xCB460EC7 is
            // specular (_S), 0xADBE1A5A / 0xA348DC23 / 0xECADC789 are
            // normal (_N), 0xED7FCA06 is specular. Selecting them as
            // diffuse produced magenta/alpha-packed surfaces and hid
            // the real diffuse slot, so they are never diffuse.
            if (slot.slotType == 0xCB460EC7u ||
                slot.slotType == 0xADBE1A5Au ||
                slot.slotType == 0xED7FCA06u ||
                slot.slotType == 0xA348DC23u ||
                slot.slotType == 0xECADC789u)
                continue;
            int score = 0;
            if (slot.slotType == kDiffuseSlotType) score += 60;
            // 0xBEFFB144 is emissive/sign (_SI): usable only when a
            // material has no real diffuse slot.
            if (slot.slotType == 0xBEFFB144u) score -= 30;
            if (slot.slotType == 0x5C19C934u) score -= 80; // template slot
            if (isTemplate) score -= 60;
            const auto nameIt = descriptorNameById.find(slot.textureId);
            if (nameIt != descriptorNameById.end()) {
                // _S/_N are alpha-packed (magenta as diffuse): never
                // select them when the descriptor name is known.
                std::string upper = nameIt->second;
                for (char& ch : upper)
                    ch = static_cast<char>(std::toupper(
                        static_cast<unsigned char>(ch)));
                auto endsWith = [&](const char* suffix) {
                    const std::size_t n = std::strlen(suffix);
                    return upper.size() >= n &&
                           upper.compare(upper.size() - n, n, suffix) == 0;
                };
                if (endsWith("_S") || endsWith("_N") ||
                    upper.find("_S_") != std::string::npos ||
                    upper.find("_N_") != std::string::npos)
                    continue;
                score += 120;
                score += textureNameScore(nameIt->second) / 2;
            }
            if (stats.count > 0)
                score += static_cast<int>(50 * stats.descriptorMatches /
                                          stats.count);
            if (score > bestScore) {
                bestScore = score;
                bestTexture = slot.textureId;
                bestType = slot.slotType;
            }
        }
        if (bestTexture != 0 && bestScore > -40) {
            materialDiffuse[materialId] = bestTexture;
            ++diffuseSlotChoiceCounts[bestType];
        }
    }
    std::set<std::uint32_t> diffuseNeeded;
    for (const auto& [materialId, textureId] : materialDiffuse) diffuseNeeded.insert(textureId);

    // Pass 2: textures from perm descriptors + temp payload. Candidates are
    // ranked before decoding: textures actually referenced as diffuse by a
    // material in this entry first, then visible city/prop diffuse names,
    // then larger textures. Specular/normal/minimap/FX names sink.
    std::vector<const ChunkInfo*> textureChunks;
    for (const auto& chunk : chunks)
        if (chunk.type == kTextureType) textureChunks.push_back(&chunk);
    std::sort(textureChunks.begin(), textureChunks.end(),
              [&](const ChunkInfo* a, const ChunkInfo* b) {
                  auto rank = [&](const ChunkInfo* chunk) {
                      int score = textureNameScore(chunk->name);
                      // _S/_N maps are never shown as diffuse; do not
                      // let them consume the texture cap.
                      std::string upper = chunk->name;
                      for (char& c : upper)
                          c = static_cast<char>(std::toupper(
                              static_cast<unsigned char>(c)));
                      auto endsWith = [&](const char* suffix) {
                          const std::size_t n = std::strlen(suffix);
                          return upper.size() >= n &&
                                 upper.compare(upper.size() - n, n, suffix) == 0;
                      };
                      if (endsWith("_S") || endsWith("_N") ||
                          upper.find("_S_") != std::string::npos ||
                          upper.find("_N_") != std::string::npos)
                          score -= 10000;
                      if (diffuseNeeded.count(chunk->resourceId)) score += 10000;
                      const auto vn = fields(*chunk, 14);
                      if (vn.size() >= 14 && vn[13] > 0)
                          score += static_cast<int>(std::min<std::int64_t>(vn[13] / 16384, 200));
                      return score;
                  };
                  const int ra = rank(a), rb = rank(b);
                  return ra != rb ? ra > rb : a->offset < b->offset;
              });
    std::size_t examinedTextures = 0;
    for (const ChunkInfo* chunkPtr : textureChunks) {
        if (++examinedTextures > 512) break;
        const auto& chunk = *chunkPtr;
        if (result.textures.size() >= limits.maxTextures) break;
        if (loadedTextureIds.count(chunk.resourceId)) continue;
        const auto vn = fields(chunk, 55);
        if (vn.size() < 14) {
            result.errors.push_back("texture descriptor truncated");
            continue;
        }
        const int mode = vn[1]; // 0=RGBA32, 1=DXT1, 2=DXT3, 3=DXT5
        const std::int64_t tempOffset = vn[12];
        const std::int64_t tempLength = vn[13];
        if (mode < 0 || mode > 3) {
            result.errors.push_back("texture format code " + std::to_string(mode));
            continue;
        }
        if (tempSize == 0) {
            result.errors.push_back("texture descriptor without paired temp entry");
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
        // Verified layout (real Global/SeekFreeBoot): vn[3] packs the
        // dimensions (width low 16 bits, height high 16 bits), vn[12] is
        // the absolute offset inside the separate temp entry (after its
        // 16-byte header, which the offset already accounts for) and
        // vn[13] the payload length including the mip chain. The base
        // mip decodes directly as BC - no transform search.
        std::uint32_t width = static_cast<std::uint32_t>(vn[3]) & 0xFFFFu;
        std::uint32_t height = static_cast<std::uint32_t>(vn[3]) >> 16;
        if (width == 0 || height == 0) {
            const std::uint32_t coded =
                codedDimension(vn[4], limits.maxTextureDimension);
            width = coded;
            height = coded;
        }
        if (width < 4 || height < 4 ||
            width > limits.maxTextureDimension ||
            height > limits.maxTextureDimension) {
            result.errors.push_back(
                "texture dimensions " + std::to_string(width) + "x" +
                std::to_string(height) + " implausible");
            continue;
        }
        const std::size_t baseBytes = mode == 0
            ? std::size_t(width) * height * 4
            : bcBytes(width, height, mode);
        if (baseBytes > static_cast<std::size_t>(tempLength)) {
            result.errors.push_back(
                "texture base mip " + std::to_string(baseBytes) +
                " larger than descriptor length " +
                std::to_string(tempLength));
            continue;
        }
        std::vector<std::uint8_t> rgba;
        if (mode == 0) {
            rgba.assign(temp + tempOffset, temp + tempOffset + baseBytes);
        } else {
            auto decoded = decodeBcTexture(temp + tempOffset, baseBytes,
                                           width, height, mode);
            if (!decoded.success) {
                result.errors.push_back("texture BC decode failed: " +
                                        decoded.error);
                continue;
            }
            rgba = std::move(decoded.texture.rgba);
        }
        PermTexture texture;
        texture.resourceId = chunk.resourceId;
        texture.width = width;
        texture.height = height;
        texture.formatCode = mode;
        texture.name = chunk.name;
        const int smoothness =
            imageSmoothnessScore(rgba.data(), width, height);
        // Without the mip-prefix rule no texture counted as exact
        // and legit diffuse maps with a low smoothness score
        // (streetworker/Tiffany score 0) were rejected by the
        // renderer as invalid.
        const bool exactLength =
            static_cast<std::size_t>(tempLength) == baseBytes ||
            (mode != 0 && bcMipPrefixMatch(
                              width, height, mode,
                              static_cast<std::size_t>(tempLength)));
        // Exact descriptor length + direct decode = validated real
        // texture; smoothness is only a sanity signal now.
        texture.validationScore =
            exactLength ? std::max(90, smoothness) : smoothness;
        texture.interpretation =
            "perm/temp-pair " +
            std::string(mode == 0 ? "RGBA32" : "DXT" + std::to_string(mode)) +
            " " + std::to_string(width) + "x" + std::to_string(height);
        texture.rgba = std::move(rgba);
        {
            PermTextureVariant variant;
            variant.score = texture.validationScore;
            variant.interpretation = texture.interpretation;
            const std::uint32_t step = std::max(
                1u, std::max(width, height) / 128u);
            variant.width = std::max(1u, width / step);
            variant.height = std::max(1u, height / step);
            variant.rgba.resize(
                std::size_t(variant.width) * variant.height * 4);
            for (std::uint32_t y = 0; y < variant.height; ++y)
                for (std::uint32_t x = 0; x < variant.width; ++x) {
                    const std::size_t src =
                        (std::size_t(y * step) * width + x * step) * 4;
                    const std::size_t dst =
                        (std::size_t(y) * variant.width + x) * 4;
                    if (src + 3 < texture.rgba.size())
                        std::memcpy(variant.rgba.data() + dst,
                                    texture.rgba.data() + src, 4);
                }
            texture.variants.push_back(std::move(variant));
        }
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
            // UV stream: skinned characters carry it in field 23
            // (field 19 is bone indices/weights there), world and
            // vehicle meshes carry UV+packed normal in field 19 and
            // have no field-23 stream. Reading only field 23 left
            // every city mesh with UV (0,0) - one solid texel.
            const std::uint32_t uvStreamId23 =
                static_cast<std::uint32_t>(field(23));
            const std::uint32_t uvStreamId19 =
                static_cast<std::uint32_t>(field(19));
            std::uint32_t uvStreamId =
                streams.count(uvStreamId23) ? uvStreamId23 : uvStreamId19;
            // Merged geo (entry 2033) points field 19 at its own
            // quantized vertex stream: no UVs exist, position bytes
            // reinterpreted as half UVs produced atlas slabs.
            if (uvStreamId == vertexStreamId) uvStreamId = 0;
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
            mesh.name = chunk.name;
            mesh.resourceId = chunk.resourceId;
            mesh.materialId = materialId;
            const auto diffuseIt = materialDiffuse.find(materialId);
            if (diffuseIt != materialDiffuse.end()) {
                mesh.diffuseTextureId = diffuseIt->second;
                const auto texIt = textureIndexById.find(diffuseIt->second);
                if (texIt != textureIndexById.end()) {
                    mesh.textureIndex = texIt->second;
                    ++result.diffuseMappedMeshes;
                }
            }
            mesh.vertices.resize(vertexCount);
            bool finite = true;
            for (std::size_t i = 0; i < vertexCount; ++i) {
                const std::uint8_t* p = perm + vertexStream.dataOffset +
                                        i * std::size_t(vertexStream.stride);
                auto& vertex = mesh.vertices[i];
                if (vertexStream.stride == 8) {
                    // Quantized merged-geo positions: 4x i16, 1/64 m.
                    vertex.position = {
                        static_cast<float>(static_cast<std::int16_t>(u16(p))) *
                            0.015625f,
                        static_cast<float>(static_cast<std::int16_t>(u16(p + 2))) *
                            0.015625f,
                        static_cast<float>(static_cast<std::int16_t>(u16(p + 4))) *
                            0.015625f};
                } else if (vertexStream.stride == 16) {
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
            if (uvIt != streams.end() &&
                uvIt->second.stride >= 4 &&
                uvIt->second.count > 0) {
                const StreamInfo& uvStream = uvIt->second;
                const std::size_t uvCount =
                    std::min(vertexCount, static_cast<std::size_t>(uvStream.count));
                for (std::size_t i = 0; i < uvCount; ++i) {
                    const std::uint8_t* p = perm + uvStream.dataOffset +
                                            i * std::size_t(uvStream.stride);
                    float u = halfFloat(u16(p));
                    float v = halfFloat(u16(p + 2));
                    // A few unused vertices carry garbage UVs
                    // (streetworker: u=1349); tiling UVs stay
                    // within roughly +-16 (merged geo v -10..3).
                    if (!std::isfinite(u) || std::abs(u) > 64.0f) u = 0;
                    if (!std::isfinite(v) || std::abs(v) > 64.0f) v = 0;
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
            // Skinning: skinned meshes carry UVs in field 23 and the
            // bone stream in field 19 (stride 8: 4 u8 palette bone
            // indices + 4 u8 weights summing to 255).
            if (streams.count(uvStreamId23)) {
                const auto boneIt = streams.find(uvStreamId19);
                if (boneIt != streams.end() && boneIt->second.stride == 8 &&
                    boneIt->second.count == vertexStream.count) {
                    const auto paletteIt =
                        palettes.find(chunk.name + ".BonePalette");
                    const std::vector<std::string>* palette = nullptr;
                    if (paletteIt != palettes.end()) {
                        palette = &paletteIt->second;
                    } else if (palettes.size() == 1) {
                        palette = &palettes.begin()->second;
                    }
                    if (palette) {
                        const std::uint8_t* src =
                            perm + boneIt->second.dataOffset;
                        bool skinOk = true;
                        for (std::size_t i = 0; i < vertexCount && skinOk;
                             ++i) {
                            int weightSum = 0;
                            for (int c = 0; c < 4; ++c) {
                                if (src[i * 8 + c] >= palette->size())
                                    skinOk = false;
                                weightSum += src[i * 8 + 4 + c];
                            }
                            if (weightSum < 200 || weightSum > 255)
                                skinOk = false;
                        }
                        if (skinOk) {
                            mesh.paletteBoneNames = *palette;
                            mesh.skinData.assign(src, src + vertexCount * 8);
                        }
                    }
                }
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

    result.scenes = parseSceneChunks(perm, permSize);
    result.success = !result.textures.empty() || !result.meshes.empty() ||
                     !result.scenes.empty();
    std::ostringstream summary;
    summary << "permTemp perm=" << result.permSize << " temp=" << result.tempSize
            << " tempRequired=" << result.tempRequiredSize
            << " paired=" << (result.tempPaired ? 1 : 0)
            << " chunks=" << result.chunkCount
            << " texDesc=" << result.textureDescriptors
            << " textures=" << result.textures.size()
            << " materials=" << result.materialChunks
            << " streams=" << result.streamChunks
            << " meshInfo=" << result.meshInfoChunks
            << " skeletons=" << result.skeletonChunks
            << " meshes=" << result.meshes.size()
            << " vertices=" << totalVertices << " indices=" << totalIndices;
    {
        std::map<std::uint32_t, std::size_t> slotCounts;
        for (const auto& slot : result.materialSlots) ++slotCounts[slot.slotType];
        summary << " diffuseMapped=" << result.diffuseMappedMeshes << " slots=";
        bool first = true;
        for (const auto& [type, count] : slotCounts) {
            if (!first) summary << ",";
            first = false;
            summary << hex32(type) << ":" << count;
        }
        if (slotCounts.empty()) summary << "none";
        summary << " diffuseSlots=";
        bool firstChoice = true;
        for (const auto& [type, count] : diffuseSlotChoiceCounts) {
            if (!firstChoice) summary << ",";
            firstChoice = false;
            summary << hex32(type) << ":" << count;
        }
        if (diffuseSlotChoiceCounts.empty()) summary << "none";
        std::size_t validated = 0;
        for (const auto& texture : result.textures)
            if (texture.validationScore >= 60) ++validated;
        summary << " validated=" << validated << "/"
                << result.textures.size() << " firstTexture=";
        bool firstTransform = true;
        for (const auto& texture : result.textures) {
            if (firstTransform) summary << texture.name << ":"
                << texture.validationScore << ":" << texture.interpretation;
            firstTransform = false;
            if (!firstTransform) break;
        }
        if (result.textures.empty()) summary << "none";
    }
    if (!result.errors.empty()) {
        summary << " errors=" << result.errors.size() << " first=\""
                << result.errors.front() << "\"";
    }
    result.summary = summary.str();
    return result;
}

// Blob layout (little-endian):
//   char[4] "SDPT", u32 version=7 (v6 scenes, v7 skinning tail)
//   u32 textureCount, u32 meshCount
//   u32 textureDescriptors, u32 materialChunks, u32 streamChunks,
//   u32 meshInfoChunks, u32 skeletonChunks, u32 chunkCount
//   u32 summaryLength, summary bytes
//   u32 materialSlotCount, per slot: u32 slotType, u32 textureId, u32 materialId
//   per texture: u32 resourceId, u32 width, u32 height, i32 formatCode,
//                u32 nameLength, name bytes, u32 rgbaLength, rgba bytes
//   per mesh: u32 nameLength, name bytes, u32 materialId,
//             u32 diffuseTextureId, i32 textureIndex,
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
    put32(7);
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
    put32(static_cast<std::uint32_t>(result.materialSlots.size()));
    for (const auto& slot : result.materialSlots) {
        put32(slot.slotType);
        put32(slot.textureId);
        put32(slot.materialId);
    }
    for (const auto& texture : result.textures) {
        put32(texture.resourceId);
        put32(texture.width);
        put32(texture.height);
        put32(static_cast<std::uint32_t>(texture.formatCode));
        put32(static_cast<std::uint32_t>(texture.name.size()));
        putBytes(texture.name.data(), texture.name.size());
        put32(static_cast<std::uint32_t>(texture.validationScore));
        put32(static_cast<std::uint32_t>(texture.interpretation.size()));
        putBytes(texture.interpretation.data(), texture.interpretation.size());
        put32(static_cast<std::uint32_t>(texture.rgba.size()));
        putBytes(texture.rgba.data(), texture.rgba.size());
        put32(static_cast<std::uint32_t>(texture.variants.size()));
        for (const auto& variant : texture.variants) {
            put32(static_cast<std::uint32_t>(variant.score));
            put32(variant.width);
            put32(variant.height);
            put32(static_cast<std::uint32_t>(variant.interpretation.size()));
            putBytes(variant.interpretation.data(),
                     variant.interpretation.size());
            put32(static_cast<std::uint32_t>(variant.rgba.size()));
            putBytes(variant.rgba.data(), variant.rgba.size());
        }
    }
    for (const auto& mesh : result.meshes) {
        put32(static_cast<std::uint32_t>(mesh.name.size()));
        putBytes(mesh.name.data(), mesh.name.size());
        put32(mesh.resourceId);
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
    // v6: scene placement chunks.
    put32(static_cast<std::uint32_t>(result.scenes.size()));
    for (const auto& scene : result.scenes) {
        put32(static_cast<std::uint32_t>(scene.name.size()));
        putBytes(scene.name.data(), scene.name.size());
        put32(scene.resourceId);
        for (float v : scene.worldBBox) putFloat(v);
        put32(scene.sizeFormulaOk ? 1u : 0u);
        put32(static_cast<std::uint32_t>(scene.refs.size()));
        for (const auto& ref : scene.refs) {
            put32(ref.modelId);
            put32(static_cast<std::uint32_t>(ref.name.size()));
            putBytes(ref.name.data(), ref.name.size());
        }
        put32(static_cast<std::uint32_t>(scene.instances.size()));
        for (const auto& instance : scene.instances) {
            put32(instance.id);
            put32(instance.w1);
            put32(instance.w2);
            put32(static_cast<std::uint32_t>(instance.refIndex));
            for (float v : instance.matrix) putFloat(v);
            for (float v : instance.box) putFloat(v);
        }
    }
    // v7: skinning tail, one record per mesh in mesh order:
    // u32 paletteCount, per name u32 length + bytes,
    // u32 skinByteCount, skin bytes (8 per vertex when present).
    for (const auto& mesh : result.meshes) {
        put32(static_cast<std::uint32_t>(mesh.paletteBoneNames.size()));
        for (const auto& name : mesh.paletteBoneNames) {
            put32(static_cast<std::uint32_t>(name.size()));
            putBytes(name.data(), name.size());
        }
        put32(static_cast<std::uint32_t>(mesh.skinData.size()));
        putBytes(mesh.skinData.data(), mesh.skinData.size());
    }
    return out;
}
} // namespace sdie

extern "C" std::size_t sdie_perm_temp_required_size(const std::uint8_t* perm,
                                                    std::size_t permSize) {
    return sdie::permTempRequiredSize(perm, permSize);
}

extern "C" int sdie_parse_perm_temp_limits(
    const std::uint8_t* perm, std::size_t permSize,
    const std::uint8_t* temp, std::size_t tempSize,
    std::size_t maxTextures, std::size_t maxMeshes,
    std::size_t maxVertices, std::size_t maxIndices,
    std::uint8_t* output, std::size_t outputCapacity,
    std::size_t* outputSize, char* summaryBuffer,
    std::size_t summaryCapacity) {
    sdie::PermTempLimits limits;
    if (maxTextures) limits.maxTextures = maxTextures;
    if (maxMeshes) limits.maxMeshes = maxMeshes;
    if (maxVertices) limits.maxVertices = maxVertices;
    if (maxIndices) limits.maxIndices = maxIndices;
    const auto result =
        sdie::parsePermTempPair(perm, permSize, temp, tempSize, limits);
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

extern "C" int sdie_parse_perm_temp(const std::uint8_t* perm, std::size_t permSize,
                                    const std::uint8_t* temp, std::size_t tempSize,
                                    std::uint8_t* output,
                                    std::size_t outputCapacity,
                                    std::size_t* outputSize,
                                    char* summaryBuffer,
                                    std::size_t summaryCapacity) {
    return sdie_parse_perm_temp_limits(perm, permSize, temp, tempSize,
                                       0, 0, 0, 0, output, outputCapacity,
                                       outputSize, summaryBuffer,
                                       summaryCapacity);
}
