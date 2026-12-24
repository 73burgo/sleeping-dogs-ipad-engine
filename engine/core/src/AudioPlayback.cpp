#include "sdie/AudioPlayback.hpp"
#include "sdie/WwiseAudio.hpp"
#include <cstdlib>
#include <cstring>
// stb_vorbis: public domain / MIT, Sean Barrett. See third_party file.
#define STB_VORBIS_NO_PUSHDATA_API
#include "../../third_party/stb_vorbis.c"

namespace sdie {
DecodedAudio decodeWemToPcm(const std::uint8_t* wem, std::size_t size) {
    DecodedAudio out;
    if (!wem || size == 0) return out;
    const WwiseWemInfo info = parseWwiseWem(wem, size);
    if (!info.success || info.channels == 0 || info.sampleRate == 0) return out;
    if (info.isPcm16()) {
        const std::size_t frames = info.dataSize / (2u * info.channels);
        auto* samples = static_cast<float*>(
            std::malloc(frames * info.channels * sizeof(float)));
        if (!samples) return out;
        const std::uint8_t* p = wem + info.dataOffset;
        for (std::size_t i = 0; i < frames * info.channels; ++i) {
            const auto v = static_cast<std::int16_t>(
                static_cast<std::uint16_t>(p[2 * i]) |
                (static_cast<std::uint16_t>(p[2 * i + 1]) << 8));
            samples[i] = static_cast<float>(v) / 32768.0f;
        }
        out = {true, samples, frames, info.channels, info.sampleRate};
        return out;
    }
    if (!info.isVorbis() || info.truncated) return out;
    const WwiseOggResult ogg = buildWwiseOggStream(wem, size);
    if (!ogg.success) return out;
    int channels = 0, rate = 0;
    short* pcm = nullptr;
    const int frames = stb_vorbis_decode_memory(
        ogg.bytes.data(), static_cast<int>(ogg.bytes.size()), &channels,
        &rate, &pcm);
    if (frames <= 0 || !pcm || channels <= 0) {
        std::free(pcm);
        return out;
    }
    auto* samples = static_cast<float*>(std::malloc(
        static_cast<std::size_t>(frames) * channels * sizeof(float)));
    if (!samples) { std::free(pcm); return out; }
    for (std::size_t i = 0;
         i < static_cast<std::size_t>(frames) * channels; ++i)
        samples[i] = static_cast<float>(pcm[i]) / 32768.0f;
    std::free(pcm);
    out = {true, samples, static_cast<std::size_t>(frames),
           static_cast<std::uint32_t>(channels),
           static_cast<std::uint32_t>(rate)};
    return out;
}
void freeDecodedAudio(DecodedAudio& audio) noexcept {
    std::free(audio.samples);
    audio = {};
}
} // namespace sdie

extern "C" {
int sdie_wwise_pck_find(const std::uint8_t* header, std::size_t size,
                        std::uint32_t streamId, std::uint32_t* outOffset,
                        std::uint32_t* outSize) {
    if (!header || !outOffset || !outSize) return 0;
    const sdie::WwisePckIndex index = sdie::parseWwisePckIndex(header, size);
    if (!index.success) return 0;
    const sdie::WwisePckEntry* entry = sdie::findWwiseStream(index, streamId);
    if (!entry) return 0;
    *outOffset = entry->offset;
    *outSize = entry->size;
    return 1;
}
int sdie_wwise_decode_wem(const std::uint8_t* wem, std::size_t size,
                          float** outSamples, std::size_t* outFrames,
                          std::uint32_t* outChannels,
                          std::uint32_t* outSampleRate) {
    if (!outSamples || !outFrames || !outChannels || !outSampleRate) return 0;
    sdie::DecodedAudio audio = sdie::decodeWemToPcm(wem, size);
    if (!audio.success) return 0;
    *outSamples = audio.samples;
    *outFrames = audio.frames;
    *outChannels = audio.channels;
    *outSampleRate = audio.sampleRate;
    return 1;
}
void sdie_audio_free(float* samples) { std::free(samples); }
}
