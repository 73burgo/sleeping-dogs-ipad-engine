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
}
