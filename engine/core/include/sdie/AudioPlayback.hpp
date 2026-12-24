#pragma once
#include <cstddef>
#include <cstdint>
namespace sdie {
// Decode one WEM (Wwise Vorbis via clean-room reconstruction + stb_vorbis,
// or PCM16) to interleaved float PCM. Caller frees with freeDecodedAudio.
struct DecodedAudio {
    bool success = false;
    float* samples = nullptr; // interleaved
    std::size_t frames = 0;
    std::uint32_t channels = 0;
    std::uint32_t sampleRate = 0;
};
DecodedAudio decodeWemToPcm(const std::uint8_t* wem, std::size_t size);
void freeDecodedAudio(DecodedAudio& audio) noexcept;
} // namespace sdie
extern "C" {
// Find stream id in AKPK header bytes; returns 1 and offset/size.
int sdie_wwise_pck_find(const std::uint8_t* header, std::size_t size,
                        std::uint32_t streamId, std::uint32_t* outOffset,
                        std::uint32_t* outSize);
// Decode WEM to interleaved float PCM; free with sdie_audio_free.
int sdie_wwise_decode_wem(const std::uint8_t* wem, std::size_t size,
                          float** outSamples, std::size_t* outFrames,
                          std::uint32_t* outChannels,
                          std::uint32_t* outSampleRate);
void sdie_audio_free(float* samples);
}
