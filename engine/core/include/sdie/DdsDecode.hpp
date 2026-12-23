#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
namespace sdie {
struct DecodedDdsTexture {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::string format;
    std::vector<std::uint8_t> rgba; // tightly packed RGBA8, top row first
    // For BC7 the compressed base mip is passed through for native Metal
    // upload instead of CPU decoding. rgba is empty in that case.
    bool isBc7 = false;
    std::vector<std::uint8_t> bc7Blocks;
};
struct DdsDecodeResult {
    bool success = false;
    DecodedDdsTexture texture;
    std::string error;
};
[[nodiscard]] DdsDecodeResult decodeDdsTexture(const std::uint8_t* data, std::size_t dataSize,
                                               std::uint32_t maxDimension = 8192);
// Decodes a headerless BC block payload (mode 1=BC1/DXT1, 2=BC2/DXT3,
// 3=BC3/DXT5, 4=ATI1/BC4, 5=ATI2/BC5), as stored in Sleeping Dogs temp data.
[[nodiscard]] DdsDecodeResult decodeBcTexture(const std::uint8_t* data, std::size_t dataSize,
                                              std::uint32_t width, std::uint32_t height,
                                              int mode, bool swapEndpointBytes = false);
// 0..100 plausibility: smooth photographic/game textures score high,
// random-noise decodes (wrong offset/format/dimensions) score low.
[[nodiscard]] int imageSmoothnessScore(const std::uint8_t* rgba,
                                       std::uint32_t width, std::uint32_t height);
} // namespace sdie
extern "C" {
// Returns 1 on success. output must hold width*height*4 bytes for CPU formats,
// or the BC7 block bytes when *isBc7 is set. Call with output=nullptr to query sizes.
int sdie_decode_dds(const std::uint8_t* data, std::size_t dataSize,
                    std::uint8_t* output, std::size_t outputCapacity,
                    std::size_t* outputSize, std::uint32_t* width, std::uint32_t* height,
                    std::int32_t* isBc7, char* formatBuffer, std::size_t formatCapacity,
                    char* errorBuffer, std::size_t errorCapacity);
}
