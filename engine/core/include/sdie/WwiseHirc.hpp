#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace sdie {

// Clean-room Wwise HIRC (hierarchy) parsing for Sleeping Dogs.
//
// Written from structural analysis of the user's own game files (bank
// version 65 in SFX.pck / English(US).pck / F3ABACA0.pck): object
// framing, field offsets and the event-name hash were derived and then
// verified against those files (see the 2.4 report). No code or tables
// from any Wwise tool were used and no game data is embedded.
//
// What this provides: the missing link between a game event and the
// media WwiseAudio/AudioPlayback can decode.
//   Event (4) -> Action (3, type 4 = Play) -> target object
//     Sound (2)                -> embedded / streamed / prefetch media
//     Random/Sequence (5)      -> one child (seeded choice)
//     Switch (6)               -> one child (seeded choice; the switch
//                                 value mapping is not evaluated yet)
//     Actor-Mixer (7), Blend (9) -> all children (layered)
//     Music Segment (10)       -> its Music Tracks (11) -> media
//     Music Switch (12), Music Random/Sequence (13) -> one child
// Children are recovered from the parent id every node stores in its
// node-base parameters, preferring objects from the same bank: the
// same object id can exist in several banks with different bodies
// (bank-specific variants), so resolution is bank-local first and only
// falls back to other banks when an id is absent locally.
//
// Honest limits: switch/blend curves, RTPC/state/attenuation data,
// dialogue events (15) and synth-plugin sounds (no media file) are
// parsed for structure/counts but do not produce media. Non-Play
// actions (Stop, SetState, ...) are reported, not executed, except
// that callers can use them to stop playback.

// HIRC object types present in the analysed banks (version 65).
enum class HircObjectType : std::uint8_t {
    Unknown = 0,
    State = 1,
    Sound = 2,
    Action = 3,
    Event = 4,
    RandomSequenceContainer = 5,
    SwitchContainer = 6,
    ActorMixer = 7,
    AudioBus = 8,
    BlendContainer = 9,
    MusicSegment = 10,
    MusicTrack = 11,
    MusicSwitchContainer = 12,
    MusicRandomSequenceContainer = 13,
    Attenuation = 14,
    DialogueEvent = 15,
    MotionBus = 16,
    MotionFx = 17,
    Effect = 18,
    AuxBus = 19,
};

// Source plugin ids whose media is a WEM file AudioPlayback can decode.
inline constexpr std::uint32_t hircPluginVorbis = 0x00040001U;
inline constexpr std::uint32_t hircPluginPcm = 0x00010001U;

// Stream types stored in a sound/track source.
inline constexpr std::uint32_t hircStreamEmbedded = 0; // in a bank DATA
inline constexpr std::uint32_t hircStreamStreamed = 1; // .pck stream
inline constexpr std::uint32_t hircStreamPrefetch = 2; // stream + head

struct HircSource {
    std::uint32_t pluginId = 0;
    std::uint32_t streamType = 0;
    // WEM media id; 0 for synth-plugin sources without a media file.
    std::uint32_t mediaId = 0;
    // Embedded only: bank holding the media, byte offset of the WEM
    // inside that bank, and its size. For prefetch sources mediaSize
    // is the embedded head size and playback should use the stream.
    std::uint32_t bankId = 0;
    std::uint32_t offsetInBank = 0;
    std::uint32_t mediaSize = 0;

    [[nodiscard]] bool hasMedia() const noexcept {
        return mediaId != 0 &&
               (pluginId == hircPluginVorbis || pluginId == hircPluginPcm);
    }
};

struct HircObject {
    std::uint32_t bankId = 0; // bank this occurrence was parsed from
    std::uint32_t id = 0;
    std::uint8_t type = 0;
    // Node-base parameters (sounds/containers/segments); 0 when absent
    // or not locatable (synth sounds, tracks, non-node objects).
    std::uint32_t parentId = 0;
    std::uint32_t busId = 0;
    // Sound (2): one source. Music Track (11): its sources.
    std::vector<HircSource> sources;
    // Action (3).
    std::uint8_t actionScope = 0;
    std::uint8_t actionType = 0; // 4 = Play
    std::uint32_t actionTargetId = 0;
    // Event (4): action object ids, in stored order.
    std::vector<std::uint32_t> eventActionIds;
    // Music Segment (10): music track object ids.
    std::vector<std::uint32_t> segmentTrackIds;
};

struct HircBank {
    bool success = false;
    std::string error;
    std::uint32_t version = 0; // BKHD version (65 in the game data)
    std::uint32_t bankId = 0;
    bool hasHirc = false;
    std::vector<HircObject> objects;
    std::array<std::size_t, 20> typeCounts{};
};

// Parses one sound bank's BKHD/HIRC chunks. Other chunks (DIDX, DATA,
// STMG, ENVS, ...) are skipped by size, so a buffer holding only the
// BKHD and HIRC chunks -- as extracted by the iPad loader without
// reading the embedded media -- is accepted. Object framing must fill
// the HIRC chunk exactly.
[[nodiscard]] HircBank parseHircBank(const std::uint8_t* data,
                                     std::size_t dataSize);

// Wwise name -> id hash: FNV-1 32-bit over the lower-cased name.
// Verified against the game data (hash("init") is the Init bank id,
// and event names found in the executable hash to HIRC event ids).
[[nodiscard]] std::uint32_t wwiseIdHash(std::string_view name) noexcept;

struct ResolvedHircSound {
    std::uint32_t mediaId = 0;
    std::uint32_t streamType = 0;
    // Embedded: bank/offset/size of the WEM inside that bank.
    // Streamed/prefetch: bankId/offsetInBank are 0, look mediaId up
    // in the .pck stream index instead.
    std::uint32_t bankId = 0;
    std::uint32_t offsetInBank = 0;
    std::uint32_t mediaSize = 0;
    std::uint32_t soundObjectId = 0; // Sound/Track object
    std::uint32_t viaObjectId = 0;   // Play action target
    std::uint32_t actionId = 0;
    std::uint32_t eventId = 0;
};

struct HircEventResolution {
    bool found = false; // an Event object with this id exists
    std::vector<ResolvedHircSound> sounds;
    // Action types of the event that are not Play (Stop, ...), in
    // stored order, from the occurrence that was used.
    std::vector<std::uint8_t> nonPlayActionTypes;
    // Play actions whose target produced no media (synth sound,
    // dialogue event, object missing from the loaded banks, ...).
    std::size_t unresolvedPlayActions = 0;
};

// All HIRC objects of every loaded bank, with bank-local-first lookup.
// Add banks in .pck order; the first occurrence of an id in a bank
// wins for that bank, and the first loaded occurrence wins globally.
class WwiseHircIndex {
public:
    // Parses and indexes one bank. Returns false (and sets `error`
    // when given) without changing the index on malformed input.
    bool addBank(const std::uint8_t* data, std::size_t dataSize,
                 std::string* error = nullptr);

    [[nodiscard]] std::size_t bankCount() const noexcept {
        return bankCount_;
    }
    [[nodiscard]] std::size_t objectCount() const noexcept {
        return objects_.size();
    }
    [[nodiscard]] std::size_t eventCount() const noexcept {
        return eventIds_.size();
    }
    [[nodiscard]] std::size_t countOfType(std::uint8_t type) const noexcept {
        return type < typeCounts_.size() ? typeCounts_[type] : 0;
    }

    // Resolves an event to the media its Play actions trigger. When
    // the event exists in several banks, the first occurrence (in
    // load order) that yields media is used. `seed` drives the
    // Random/Switch child choice; vary it per play for variation,
    // keep it fixed for reproducible results.
    [[nodiscard]] HircEventResolution resolveEvent(
        std::uint32_t eventId, std::uint32_t seed = 1) const;
    [[nodiscard]] HircEventResolution resolveEventNamed(
        std::string_view name, std::uint32_t seed = 1) const {
        return resolveEvent(wwiseIdHash(name), seed);
    }

    // Resolves any single object (container, sound, segment, ...)
    // to media, preferring objects from `preferredBankId`.
    [[nodiscard]] std::vector<ResolvedHircSound> resolveObject(
        std::uint32_t objectId, std::uint32_t preferredBankId,
        std::uint32_t seed = 1) const;

private:
    [[nodiscard]] const HircObject* findObject(
        std::uint32_t objectId, std::uint32_t preferredBankId) const;
    void resolveRecursive(const HircObject& object, std::uint32_t seed,
                          int depth, std::vector<std::uint32_t>& path,
                          std::vector<ResolvedHircSound>& out) const;

    std::vector<HircObject> objects_;
    std::size_t bankCount_ = 0;
    std::array<std::size_t, 20> typeCounts_{};
    // (bankId, objectId) -> index into objects_ (first occurrence).
    std::unordered_map<std::uint64_t, std::size_t> byBankAndId_;
    // objectId -> indices into objects_, in load order.
    std::unordered_map<std::uint32_t, std::vector<std::size_t>> byId_;
    // (bankId, parentId) -> child object ids in that bank;
    // parentId -> child object ids across all banks (fallback).
    std::unordered_map<std::uint64_t, std::vector<std::uint32_t>>
        childrenByBankAndParent_;
    std::unordered_map<std::uint32_t, std::vector<std::uint32_t>>
        childrenByParent_;
    std::unordered_map<std::uint32_t, bool> eventIds_;
};

} // namespace sdie

extern "C" {
// Opaque WwiseHircIndex handle for Swift.
void* sdie_hirc_create();
void sdie_hirc_destroy(void* index);
// 1 when the bank parsed and was indexed, 0 otherwise.
int sdie_hirc_add_bank(void* index, const std::uint8_t* bank,
                       std::size_t size);
// Lists the banks of an AKPK header: writes up to maxOut entries and
// returns the total bank count, or -1 on a malformed header. Swift
// uses offsets/sizes to extract each bank's BKHD+HIRC chunks by
// seeking, without reading the embedded media.
int sdie_hirc_pck_banks(const std::uint8_t* header, std::size_t size,
                        std::uint32_t* outBankIds,
                        std::uint32_t* outOffsets,
                        std::uint32_t* outSizes, int maxOut);
// Resolves an event; writes up to maxOut sounds (any out array may be
// null) and returns how many were written. 0 = no media (unknown
// event or no Play action resolves), -1 = bad arguments.
int sdie_hirc_resolve_event(void* index, std::uint32_t eventId,
                            std::uint32_t seed,
                            std::uint32_t* outMediaIds,
                            std::uint32_t* outStreamTypes,
                            std::uint32_t* outBankIds,
                            std::uint32_t* outOffsetsInBank,
                            std::uint32_t* outMediaSizes, int maxOut);
int sdie_hirc_resolve_event_name(void* index, const char* name,
                                 std::uint32_t seed,
                                 std::uint32_t* outMediaIds,
                                 std::uint32_t* outStreamTypes,
                                 std::uint32_t* outBankIds,
                                 std::uint32_t* outOffsetsInBank,
                                 std::uint32_t* outMediaSizes, int maxOut);
// Writes bank/object/event counts; any out pointer may be null.
void sdie_hirc_stats(void* index, std::uint32_t* outBanks,
                     std::uint32_t* outObjects, std::uint32_t* outEvents);
std::uint32_t sdie_wwise_id_hash(const char* name);
// Non-Play action types of an event by name (1 = Stop, ...),
// written into outTypes up to maxOut; returns total count,
// 0 = event unknown or only Play actions, -1 = bad arguments.
// Teil C: Swift used to ignore Stop events entirely, so
// stop_mus_score / Stop_mus_fe_lic did nothing.
int sdie_hirc_event_action_types(void* index, const char* name,
                                 std::uint8_t* outTypes, int maxOut);
}
