#include "sdie/AudioPlayback.hpp"
#include "sdie/WwiseAudio.hpp"
#include <cstdlib>
#include <algorithm>
#include <cmath>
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
    // NaN speed must not yield a NaN stride (cadence would
    // accumulate NaN and never step again).
    if (!std::isfinite(speedMetersPerSecond)) return 0.7F;
    const float stride = 0.55F + 0.18F * speedMetersPerSecond;
    if (stride < 0.7F) {
        return 0.7F;
    }
    return stride > 2.0F ? 2.0F : stride;
}

int FootstepCadence::update(float distanceDeltaMeters,
                            float speedMetersPerSecond, bool grounded,
                            bool driving) noexcept {
    // NaN comparisons are all false: without this guard a NaN
    // delta poisons accumulatedMeters permanently.
    if (!std::isfinite(distanceDeltaMeters) ||
        !std::isfinite(speedMetersPerSecond) ||
        !std::isfinite(accumulatedMeters)) {
        accumulatedMeters = 0.0F;
        return 0;
    }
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

// ------------------------------------------------------------------
// Audio settings / categories / 3D / downmix (Teil C, see header).
namespace {
float clamp01(float value) noexcept {
    if (!(value > 0.0F)) return 0.0F; // also catches NaN
    return value > 1.0F ? 1.0F : value;
}
} // namespace

void AudioSettings::clamp() noexcept {
    master = clamp01(master);
    music = clamp01(music);
    dialogue = clamp01(dialogue);
    sfx = clamp01(sfx);
    radio = clamp01(radio);
}

float AudioSettings::gain(AudioCategory category) const noexcept {
    float categoryGain = 1.0F;
    switch (category) {
    case AudioCategory::Music: categoryGain = music; break;
    case AudioCategory::Dialogue: categoryGain = dialogue; break;
    case AudioCategory::Sfx: categoryGain = sfx; break;
    case AudioCategory::Radio: categoryGain = radio; break;
    case AudioCategory::Count: categoryGain = 0.0F; break;
    }
    return clamp01(master) * clamp01(categoryGain);
}

AudioCategory gameAudioCueCategory(GameAudioCue cue) noexcept {
    (void)cue; // every gameplay/UI/vehicle cue is SFX category
    return AudioCategory::Sfx;
}

namespace {
struct LongFormEntry {
    const char* event;
    const char* stopEvent;
    AudioCategory category;
};
constexpr LongFormEntry kLongForm[] = {
    {"PLAY_MUS_FE_LIC", "Stop_mus_fe_lic", AudioCategory::Music},
    {"Play_mus_pause", "stop_mus_pause", AudioCategory::Music},
    {"play_mus_loading_lp_01a", nullptr, AudioCategory::Music},
    {"Play_mus_score_a", "stop_mus_score", AudioCategory::Music},
    {"Play_mus_score_b", "stop_mus_score", AudioCategory::Music},
    {"Play_mus_score_c", "stop_mus_score", AudioCategory::Music},
    {"Play_mus_score_d", "stop_mus_score", AudioCategory::Music},
    {"Play_mus_score_e", "stop_mus_score", AudioCategory::Music},
    {"PLAY_AMB_CITY_2", nullptr, AudioCategory::Sfx},
    {"play_wind", nullptr, AudioCategory::Sfx},
    {nullptr, nullptr, AudioCategory::Radio}, // radio: OPEN
};
static_assert(sizeof(kLongForm) / sizeof(kLongForm[0]) ==
                  static_cast<std::size_t>(LongFormAudio::Count),
              "long-form catalog must match LongFormAudio");
const LongFormEntry* longFormEntry(LongFormAudio kind) noexcept {
    const int index = static_cast<int>(kind);
    if (index < 0 ||
        index >= static_cast<int>(sizeof(kLongForm) /
                                  sizeof(kLongForm[0]))) {
        return nullptr;
    }
    return &kLongForm[index];
}
} // namespace

const char* longFormAudioEvent(LongFormAudio kind) noexcept {
    const LongFormEntry* entry = longFormEntry(kind);
    return entry != nullptr ? entry->event : nullptr;
}
const char* longFormAudioStopEvent(LongFormAudio kind) noexcept {
    const LongFormEntry* entry = longFormEntry(kind);
    return entry != nullptr ? entry->stopEvent : nullptr;
}
AudioCategory longFormAudioCategory(LongFormAudio kind) noexcept {
    const LongFormEntry* entry = longFormEntry(kind);
    return entry != nullptr ? entry->category : AudioCategory::Sfx;
}

float distanceGain(float distance, float minDistance,
                   float maxDistance) noexcept {
    if (!(distance >= 0.0F) || !(maxDistance > 0.0F)) return 0.0F;
    if (distance >= maxDistance) return 0.0F;
    // Near must stay below max: with min >= max the old order
    // returned full gain beyond maxDistance and divided by
    // (1 - near/max) <= 0 in the falloff.
    const float nearDistance = std::min(
        minDistance > 0.0F ? minDistance : 1.0F, maxDistance * 0.5F);
    if (distance <= nearDistance) return 1.0F;
    // Inverse falloff shaped to reach exactly 0 at maxDistance:
    // g = (near/d - near/max) / (1 - near/max), smoothstepped.
    const float inverse =
        (nearDistance / distance - nearDistance / maxDistance) /
        (1.0F - nearDistance / maxDistance);
    const float t = clamp01(inverse);
    return t * t * (3.0F - 2.0F * t);
}

SpatialGain spatialGain(float listenerPos[3], float listenerForward[3],
                        float sourcePos[3], float minDistance,
                        float maxDistance) noexcept {
    SpatialGain out;
    if (listenerPos == nullptr || listenerForward == nullptr ||
        sourcePos == nullptr) {
        return out;
    }
    const float dx = sourcePos[0] - listenerPos[0];
    const float dy = sourcePos[1] - listenerPos[1];
    const float dz = sourcePos[2] - listenerPos[2];
    const float distance = std::sqrt(dx * dx + dy * dy + dz * dz);
    out.gain = distanceGain(distance, minDistance, maxDistance);
    if (out.gain <= 0.0F || !(distance > 0.0F)) {
        out.left = out.right = out.gain;
        return out;
    }
    // Ground-plane pan: right = forward x up (game space z up,
    // render space y up -- using the horizontal components of
    // both vectors keeps this correct in either convention as
    // long as caller passes consistent axes; we use x/z when the
    // forward vector has no y, x/y otherwise).
    float fx = listenerForward[0];
    float fz = listenerForward[2];
    float sx = dx;
    float sz = dz;
    if (std::abs(listenerForward[1]) > std::abs(listenerForward[2])) {
        fz = listenerForward[1];
        sz = dy;
    }
    const float forwardLength = std::sqrt(fx * fx + fz * fz);
    const float sourceLength = std::sqrt(sx * sx + sz * sz);
    if (forwardLength > 0.0F && sourceLength > 0.0F) {
        // Pan = dot(source direction, right direction), where
        // right is clockwise from forward seen from above in
        // game space (x east, north axis = y or z per caller):
        // facing north, east is right; facing east, south is.
        const float rightX = fz / forwardLength;
        const float rightZ = -fx / forwardLength;
        const float dot = (sx * rightX + sz * rightZ) / sourceLength;
        out.pan = dot < -1.0F ? -1.0F : dot > 1.0F ? 1.0F : dot;
    }
    // Equal-power pan law.
    const float angle = (out.pan + 1.0F) * 0.78539816339F; // pi/4
    out.left = out.gain * std::cos(angle);
    out.right = out.gain * std::sin(angle);
    return out;
}

std::size_t downmixToStereo(const float* interleaved,
                            std::size_t frames,
                            std::uint32_t channels,
                            float* outStereo) noexcept {
    if (interleaved == nullptr || outStereo == nullptr ||
        channels == 0) {
        return 0;
    }
    constexpr float kCentre = 0.70710678F;  // -3 dB
    constexpr float kSurround = 0.5F;       // -6 dB
    for (std::size_t frame = 0; frame < frames; ++frame) {
        const float* in = interleaved + frame * channels;
        float left = 0.0F;
        float right = 0.0F;
        if (channels == 1) {
            left = right = in[0];
        } else if (channels == 2) {
            left = in[0];
            right = in[1];
        } else if (channels >= 6) {
            // 5.1: L R C LFE Ls Rs (extra channels ignored).
            left = in[0] + kCentre * in[2] + kSurround * in[4];
            right = in[1] + kCentre * in[2] + kSurround * in[5];
        } else {
            // 3-5 channels: L R C [Ls Rs] fold.
            left = in[0] + kCentre * in[2];
            right = in[1] + kCentre * in[2];
            if (channels >= 5) {
                left += kSurround * in[3];
                right += kSurround * in[4];
            }
        }
        // Soft clamp: dialogue peaks must not hard-clip.
        const auto softClip = [](float value) {
            if (value > 1.0F) return 1.0F;
            if (value < -1.0F) return -1.0F;
            return value;
        };
        outStereo[frame * 2] = softClip(left);
        outStereo[frame * 2 + 1] = softClip(right);
    }
    return frames;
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

int sdie_audio_cue_category(int cue) {
    return static_cast<int>(sdie::gameAudioCueCategory(
        static_cast<sdie::GameAudioCue>(cue)));
}
const char* sdie_audio_longform_event(int kind) {
    return sdie::longFormAudioEvent(
        static_cast<sdie::LongFormAudio>(kind));
}
const char* sdie_audio_longform_stop_event(int kind) {
    return sdie::longFormAudioStopEvent(
        static_cast<sdie::LongFormAudio>(kind));
}
int sdie_audio_longform_category(int kind) {
    return static_cast<int>(sdie::longFormAudioCategory(
        static_cast<sdie::LongFormAudio>(kind)));
}
float sdie_audio_distance_gain(float distance, float minDistance,
                               float maxDistance) {
    return sdie::distanceGain(distance, minDistance, maxDistance);
}
void sdie_audio_spatial(const float* listenerPos,
                        const float* listenerForward,
                        const float* sourcePos, float minDistance,
                        float maxDistance, float* out) {
    if (out == nullptr) return;
    float listener[3] = {0.0F, 0.0F, 0.0F};
    float forward[3] = {0.0F, 0.0F, 1.0F};
    float source[3] = {0.0F, 0.0F, 0.0F};
    if (listenerPos != nullptr) {
        listener[0] = listenerPos[0];
        listener[1] = listenerPos[1];
        listener[2] = listenerPos[2];
    }
    if (listenerForward != nullptr) {
        forward[0] = listenerForward[0];
        forward[1] = listenerForward[1];
        forward[2] = listenerForward[2];
    }
    if (sourcePos != nullptr) {
        source[0] = sourcePos[0];
        source[1] = sourcePos[1];
        source[2] = sourcePos[2];
    }
    const sdie::SpatialGain gain = sdie::spatialGain(
        listener, forward, source, minDistance, maxDistance);
    out[0] = gain.gain;
    out[1] = gain.pan;
    out[2] = gain.left;
    out[3] = gain.right;
}

int sdie_wem_cue_times(const std::uint8_t* wem, std::size_t size,
                       float* outSeconds, int maxOut) {
    if (wem == nullptr || size == 0) return -1;
    const sdie::WwiseWemInfo info = sdie::parseWwiseWem(wem, size);
    if (!info.success || info.sampleRate == 0) return -1;
    if (outSeconds != nullptr && maxOut > 0) {
        const std::size_t writeCount = std::min<std::size_t>(
            info.cues.size(), static_cast<std::size_t>(maxOut));
        for (std::size_t i = 0; i < writeCount; ++i) {
            outSeconds[i] =
                static_cast<float>(info.cues[i].sampleOffset) /
                static_cast<float>(info.sampleRate);
        }
    }
    return static_cast<int>(info.cues.size());
}
const char* sdie_wem_cue_label(const std::uint8_t* wem,
                               std::size_t size, int cueIndex) {
    if (wem == nullptr || size == 0 || cueIndex < 0) return nullptr;
    const sdie::WwiseWemInfo info = sdie::parseWwiseWem(wem, size);
    if (!info.success ||
        static_cast<std::size_t>(cueIndex) >= info.cues.size() ||
        info.cues[cueIndex].label.empty()) {
        return nullptr;
    }
    thread_local std::string label;
    label = info.cues[cueIndex].label;
    return label.c_str();
}

std::size_t sdie_audio_downmix_stereo(const float* interleaved,
                                      std::size_t frames,
                                      std::uint32_t channels,
                                      float* outStereo) {
    return sdie::downmixToStereo(interleaved, frames, channels,
                                 outStereo);
}
}
