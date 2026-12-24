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

// Gameplay cue catalog (2.5.0, see AudioPlayback.hpp for how every
// name was verified against the real SFX.pck banks).
namespace {
struct CueEntry {
    const char* event;
    float minIntervalSeconds;
};
constexpr CueEntry kCues[] = {
    {"PLAY_FOOTSTEPS", 0.16F},          // Footstep
    {"play_cloth_snap", 0.08F},         // PunchSwing
    {"play_whoosh_knee", 0.08F},        // KickSwing
    {"play_punch_face", 0.05F},         // PunchHit
    {"play_punch_face_hard", 0.05F},    // PunchHitHard
    {"play_kick_body_hard", 0.05F},     // KickHit
    {"play_fight_bone_break", 0.25F},   // BoneBreak
    {"defense_audio_strike_a", 0.08F},  // Block (inferred use)
    {"play_punch_face", 0.08F},         // HitTaken
    {"play_punch_face_hard", 0.08F},    // HitTakenHard
    {"Play_sp_accept", 0.0F},           // UiAccept
    {"Play_sp_back", 0.0F},             // UiBack
    {"play_ui_click", 0.03F},           // UiClick
    {"play_car_door_open01", 0.0F},     // CarDoorOpen
    {"play_car_door_close01", 0.0F},    // CarDoorClose
    {"play_car_door_swing", 0.0F},      // CarDoorSwing
    {"play_success", 0.0F},             // MissionComplete
    {"play_ui_objective_success", 0.0F},// ObjectiveComplete
    {"play_ui_success", 0.0F},          // UiSuccess
};
static_assert(sizeof(kCues) / sizeof(kCues[0]) ==
                  static_cast<std::size_t>(GameAudioCue::Count),
              "cue catalog must match GameAudioCue");
} // namespace

const char* gameAudioCueEvent(GameAudioCue cue) noexcept {
    const int index = static_cast<int>(cue);
    if (index < 0 ||
        index >= static_cast<int>(sizeof(kCues) / sizeof(kCues[0]))) {
        return nullptr;
    }
    return kCues[index].event;
}

float gameAudioCueMinInterval(GameAudioCue cue) noexcept {
    const int index = static_cast<int>(cue);
    if (index < 0 ||
        index >= static_cast<int>(sizeof(kCues) / sizeof(kCues[0]))) {
        return 0.0F;
    }
    return kCues[index].minIntervalSeconds;
}

const char* vehicleEngineEvent(const char* vehicleClass) noexcept {
    // Verified play_<class>_engine blend loops in SFX.pck.
    if (vehicleClass != nullptr) {
        if (std::strcmp(vehicleClass, "suv2") == 0) {
            return "play_suv2_engine";
        }
        if (std::strcmp(vehicleClass, "suv3") == 0) {
            return "play_suv3_engine";
        }
        if (std::strcmp(vehicleClass, "van") == 0) {
            return "play_van_engine";
        }
        if (std::strcmp(vehicleClass, "truck") == 0) {
            return "play_truck_engine";
        }
        if (std::strcmp(vehicleClass, "bus") == 0) {
            return "play_bus_engine";
        }
        if (std::strcmp(vehicleClass, "sampan") == 0) {
            return "play_sampan_engine";
        }
    }
    return "play_suv_engine";
}

float footstepStrideMeters(float speedMetersPerSecond) noexcept {
    // Walk (3.4 m/s in the playable view) -> ~1.05 m stride, sprint
    // (7.6 m/s) -> ~1.9 m; clamped so slow shuffles still step.
    const float stride = 0.55F + 0.18F * speedMetersPerSecond;
    if (stride < 0.7F) {
        return 0.7F;
    }
    return stride > 2.0F ? 2.0F : stride;
}

int FootstepCadence::update(float distanceDeltaMeters,
                            float speedMetersPerSecond, bool grounded,
                            bool driving) noexcept {
    if (!grounded || driving || speedMetersPerSecond < 0.6F ||
        distanceDeltaMeters <= 0.0F) {
        // Standing/airborne/driving: forget the partial stride so
        // the next step starts cleanly instead of firing at once.
        if (!grounded || driving || speedMetersPerSecond < 0.6F) {
            accumulatedMeters = 0.0F;
        }
        return 0;
    }
    // A single frame never counts more than 4 m (teleport/hitch).
    accumulatedMeters +=
        distanceDeltaMeters > 4.0F ? 4.0F : distanceDeltaMeters;
    const float stride = footstepStrideMeters(speedMetersPerSecond);
    int steps = 0;
    while (accumulatedMeters >= stride && steps < 2) {
        accumulatedMeters -= stride;
        ++steps;
    }
    if (accumulatedMeters >= stride) {
        accumulatedMeters = 0.0F; // drop backlog after a hitch
    }
    return steps;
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
const char* sdie_audio_cue_event(int cue) {
    return sdie::gameAudioCueEvent(static_cast<sdie::GameAudioCue>(cue));
}
float sdie_audio_cue_min_interval(int cue) {
    return sdie::gameAudioCueMinInterval(
        static_cast<sdie::GameAudioCue>(cue));
}
const char* sdie_audio_engine_event(const char* vehicleClass) {
    return sdie::vehicleEngineEvent(vehicleClass);
}
int sdie_footstep_update(float* accumulated, float distanceDelta,
                         float speed, int grounded, int driving) {
    if (!accumulated) return 0;
    sdie::FootstepCadence cadence{*accumulated};
    const int steps = cadence.update(distanceDelta, speed, grounded != 0,
                                     driving != 0);
    *accumulated = cadence.accumulatedMeters;
    return steps;
}
}
