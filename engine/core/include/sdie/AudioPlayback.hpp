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

// ------------------------------------------------------------------
// Gameplay audio hooks (2.5.0): cue -> Wwise event name catalog.
//
// Every event name below was verified offline (24.12.2026) against
// the user's real SFX.pck: the FNV-1 name hash (wwiseIdHash) exists
// as an Event object in the 656 banks (35,155 objects, 2,750
// events) and resolves through WwiseHircIndex to at least one
// embedded/streamed WEM. Names were recovered from HKShip.exe /
// Global.big strings and from the game's naming patterns
// (play_<attack>_<target>_<intensity>, play_<class>_engine, ...)
// confirmed by hash lookup; no game data is embedded here, only
// event names (metadata, same as the 2.4 UI/footstep names).
//
// Verified resolutions (seed variation = random container):
//   PLAY_FOOTSTEPS          1 sound, varies per seed
//   play_cloth_snap         1 (swing cloth; punch-swing layer)
//   play_whoosh_knee        1 (kick/heavy swing whoosh)
//   play_punch_face         1, varies per seed
//   play_punch_face_hard    1 (+1 unresolved layer), varies
//   play_kick_body_hard     1
//   play_fight_bone_break   1 (KO / finisher)
//   defense_audio_strike_a  1 (only defense-named event found;
//                           exact original use inferred, not proven)
//   Play_sp_accept/back     1 each (same media in the loaded bank
//                           occurrence; original differs by RTPC/pitch)
//   play_ui_click           1
//   play_car_door_open01    2 layered, play_car_door_close01 1,
//   play_car_door_swing     1
//   play_suv_engine etc.    blend container, 5-15 layered loops
//                           (RPM blend; play one layer, see Swift)
//   play_success / play_ui_objective_success  1 (same media)
//   play_ui_success         1 (shorter UI sting)
// Not found / not usable: a dedicated block event, engine
// start/stop events (engine is a per-class blend loop, started and
// stopped by the caller), play_combat (synth source, no media) and
// play_motion_* (MotionFx rumble containers, no audio media).
// Callers must treat a cue that does not resolve at runtime (other
// language pack, missing files) as a graceful no-op.
enum class GameAudioCue : int {
    Footstep = 0,
    PunchSwing,
    KickSwing,
    PunchHit,
    PunchHitHard,
    KickHit,
    BoneBreak,
    Block,
    HitTaken,
    HitTakenHard,
    UiAccept,
    UiBack,
    UiClick,
    CarDoorOpen,
    CarDoorClose,
    CarDoorSwing,
    MissionComplete,
    ObjectiveComplete,
    UiSuccess,
    Count,
};

// Wwise event name for a cue, nullptr for an out-of-range cue.
const char* gameAudioCueEvent(GameAudioCue cue) noexcept;
// Minimum seconds between two plays of the same cue (anti-spam for
// footsteps/combat); 0 = unthrottled.
float gameAudioCueMinInterval(GameAudioCue cue) noexcept;

// Engine blend-loop event for a vehicle class. Verified classes:
// suv, suv2, suv3, van, truck, bus, sampan (play_<class>_engine).
// Unknown/null classes fall back to the SUV loop. The returned
// pointer is to static storage.
const char* vehicleEngineEvent(const char* vehicleClass) noexcept;

// ------------------------------------------------------------------
// Audio settings / categories / 3D (FULL REPAIR Teil C).
//
// Original options (german_Front-End, verified in UI.big):
// MUSIK-LAUTSTAERKE, DIALOG-LAUTSTAERKE, SPEZIALEFFEKT-
// LAUTSTAERKE, RADIO-LAUTSTAERKE. There is no original master
// slider; Master here is an engine addition on top, the four
// category gains are the original ones. Values are linear
// 0..1 and clamped; gain = master * category.
enum class AudioCategory : int {
    Music = 0,   // score, menu/loading music, karaoke
    Dialogue,    // NIS dialogue streams, voice lines
    Sfx,         // footsteps, combat, UI, vehicle, ambient
    Radio,       // vehicle radio (station switch not decoded)
    Count,
};

struct AudioSettings {
    float master = 1.0F;
    float music = 1.0F;
    float dialogue = 1.0F;
    float sfx = 1.0F;
    float radio = 1.0F;
    void clamp() noexcept;
    [[nodiscard]] float gain(AudioCategory category) const noexcept;
};

// Category of a gameplay cue (UI/combat/footsteps/vehicle are
// SFX, mission/objective stings are SFX as in the original
// options split; music/dialogue/radio have their own paths).
AudioCategory gameAudioCueCategory(GameAudioCue cue) noexcept;

// Verified long-form audio events (24.12.2026, resolved against
// the real SFX.pck HIRC index, 656 banks / 2,750 events):
//   menu music    PLAY_MUS_FE_LIC   (streamed, Stop_mus_fe_lic)
//   pause music   Play_mus_pause    (streamed)
//   loading loop  play_mus_loading_lp_01a/01b/02a (embedded)
//   score         Play_mus_score_a..e (streamed; f..h absent)
//   city ambient  PLAY_AMB_CITY_2  (2 layered sounds)
//   wind          play_wind
// NOT found as events: radio start/stop/station
// (mus_radio_station_%d in HKShip.exe is a switch/state name,
// no matching Event object in SFX/F3ABACA0/English pck),
// play_ambient (exists but resolves to no media), Play_combat
// (synth, no media). Radio therefore stays OPEN: the catalog
// returns nullptr instead of inventing an event name.
enum class LongFormAudio : int {
    MenuMusic = 0,
    PauseMusic,
    LoadingLoop,
    ScoreA,
    ScoreB,
    ScoreC,
    ScoreD,
    ScoreE,
    CityAmbient,
    Wind,
    Radio, // nullptr: no verified event (see above)
    Count,
};
const char* longFormAudioEvent(LongFormAudio kind) noexcept;
AudioCategory longFormAudioCategory(LongFormAudio kind) noexcept;
// Stop event for a long-form kind, nullptr when none verified.
const char* longFormAudioStopEvent(LongFormAudio kind) noexcept;

// 3D attenuation + pan (engine curve, NOT the original Wwise
// attenuation objects type 14 / RTPC curves, which are not
// decoded yet): gain 1 inside minDistance, inverse falloff to
// 0 at maxDistance, smoothstep-shaped so distant sources fade
// instead of cutting. Pan is equal-power from the signed angle
// between listener forward and source direction.
struct SpatialGain {
    float gain = 0.0F; // 0..1 distance gain
    float pan = 0.0F;  // -1 left .. +1 right
    float left = 0.0F; // gain * left pan coefficient
    float right = 0.0F;
};
SpatialGain spatialGain(float listenerPos[3], float listenerForward[3],
                        float sourcePos[3], float minDistance,
                        float maxDistance) noexcept;
float distanceGain(float distance, float minDistance,
                   float maxDistance) noexcept;

// Downmix interleaved PCM to stereo. NIS dialogue is 6ch/32kHz
// (5.1: L R C LFE Ls Rs); taking only the first two channels
// (the old Swift behaviour) drops the centre channel where the
// dialogue sits. Centre is folded in at -3 dB, surrounds at
// -6 dB, LFE dropped. 1ch duplicates, 2ch copies, other counts
// fold pairs. Returns frames written (0 on bad input).
std::size_t downmixToStereo(const float* interleaved,
                            std::size_t frames,
                            std::uint32_t channels,
                            float* outStereo) noexcept;

// Footstep cadence synced to locomotion distance: accumulate the
// ground distance travelled and emit a step every stride length.
// Stride grows with speed (walk ~0.85 m, sprint ~1.9 m) so steps
// stay matched to the walk/run cycles instead of a fixed timer.
struct FootstepCadence {
    float accumulatedMeters = 0.0F;
    // Returns how many steps to play this frame (0, 1, or rarely 2
    // after a hitch; capped so a teleport never machine-guns steps).
    // Resets while airborne, driving, or (nearly) standing still.
    int update(float distanceDeltaMeters, float speedMetersPerSecond,
               bool grounded, bool driving) noexcept;
    void reset() noexcept { accumulatedMeters = 0.0F; }
};
float footstepStrideMeters(float speedMetersPerSecond) noexcept;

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
// Gameplay cue bridge (2.5.0). cue matches sdie::GameAudioCue order.
const char* sdie_audio_cue_event(int cue);
float sdie_audio_cue_min_interval(int cue);
const char* sdie_audio_engine_event(const char* vehicleClass);
// Stateless footstep cadence: *accumulated carries the state.
int sdie_footstep_update(float* accumulated, float distanceDelta,
                         float speed, int grounded, int driving);
// Settings/category/3D bridge (Teil C). Category and long-form
// kind match the C++ enum order. sdie_audio_spatial writes
// [gain, pan, left, right] into out (4 floats).
int sdie_audio_cue_category(int cue);
const char* sdie_audio_longform_event(int kind);
const char* sdie_audio_longform_stop_event(int kind);
int sdie_audio_longform_category(int kind);
float sdie_audio_distance_gain(float distance, float minDistance,
                               float maxDistance);
// Dialogue cues of one WEM buffer (Teil C): writes up to maxOut
// cue start times in seconds and returns the total cue count
// (0 = no cues, -1 = bad WEM). Label of cue i (speaker line id,
// static thread-local storage, copy before next call) or nullptr.
int sdie_wem_cue_times(const std::uint8_t* wem, std::size_t size,
                       float* outSeconds, int maxOut);
const char* sdie_wem_cue_label(const std::uint8_t* wem,
                               std::size_t size, int cueIndex);
// Downmix interleaved PCM to stereo (outStereo: frames*2
// floats). Returns frames written.
std::size_t sdie_audio_downmix_stereo(const float* interleaved,
                                      std::size_t frames,
                                      std::uint32_t channels,
                                      float* outStereo);
void sdie_audio_spatial(const float* listenerPos,
                        const float* listenerForward,
                        const float* sourcePos, float minDistance,
                        float maxDistance, float* out);
}
