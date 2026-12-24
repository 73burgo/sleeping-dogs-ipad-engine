#include "sdie/WwiseHirc.hpp"

#include "sdie/WwiseAudio.hpp"

#include <algorithm>
#include <cstring>

namespace sdie {
namespace {

std::uint32_t readU32(const std::uint8_t* p) noexcept {
    return static_cast<std::uint32_t>(p[0]) |
           (static_cast<std::uint32_t>(p[1]) << 8U) |
           (static_cast<std::uint32_t>(p[2]) << 16U) |
           (static_cast<std::uint32_t>(p[3]) << 24U);
}

bool fourCcEquals(const std::uint8_t* p, const char* fourCc) noexcept {
    return std::memcmp(p, fourCc, 4) == 0;
}

std::uint64_t bankKey(std::uint32_t bankId, std::uint32_t objectId) noexcept {
    return (static_cast<std::uint64_t>(bankId) << 32U) | objectId;
}

// Node-base parameters at `offset` in an object body: override-parent-
// FX flag, FX count, one 8-byte entry per FX, then the override bus
// id and the direct parent id. Derived from and verified against the
// version-65 banks (bus ids resolve to AudioBus objects, parent ids
// to the containing container/mixer).
bool parseNodeBase(const std::uint8_t* body, std::size_t bodySize,
                   std::size_t offset, HircObject& object) noexcept {
    if (offset + 2 > bodySize) {
        return false;
    }
    const std::size_t fxCount = body[offset + 1];
    const std::size_t busOffset = offset + 2 + 8 * fxCount;
    if (busOffset + 8 > bodySize) {
        return false;
    }
    object.busId = readU32(body + busOffset);
    object.parentId = readU32(body + busOffset + 4);
    return true;
}

// One sound/track source at `offset`; returns its byte length, or 0
// when it does not fit. Layout (verified against DIDX/stream index):
//   u32 pluginId, u32 streamType, u32 mediaId, then per stream type
//   embedded: u32 bankId, u32 offsetInBank, u32 mediaSize, u8 zero
//   streamed: u32 mediaId again, u8 zero
//   prefetch: u32 mediaId again, u32 zero, u32 embeddedHeadSize, u8
// Synth plugins store generator parameters instead of a media file;
// their source length is not modelled, so 0-length/unknown sources
// only occur for them and the caller stops there.
std::size_t parseSource(const std::uint8_t* body, std::size_t bodySize,
                        std::size_t offset, HircSource& source) noexcept {
    if (offset + 12 > bodySize) {
        return 0;
    }
    source.pluginId = readU32(body + offset);
    source.streamType = readU32(body + offset + 4);
    const std::uint32_t mediaId = readU32(body + offset + 8);
    if (source.pluginId != hircPluginVorbis &&
        source.pluginId != hircPluginPcm) {
        source.mediaId = 0;
        return 0;
    }
    source.mediaId = mediaId;
    if (source.streamType == hircStreamStreamed) {
        return offset + 17 <= bodySize ? 17 : 0;
    }
    if (offset + 25 > bodySize) {
        return 0;
    }
    if (source.streamType == hircStreamEmbedded) {
        source.bankId = readU32(body + offset + 12);
        source.offsetInBank = readU32(body + offset + 16);
        source.mediaSize = readU32(body + offset + 20);
    } else if (source.streamType == hircStreamPrefetch) {
        source.mediaSize = readU32(body + offset + 20);
    } else {
        return 0;
    }
    return 25;
}

void parseObjectBody(HircObject& object, const std::uint8_t* body,
                     std::size_t bodySize) {
    switch (object.type) {
    case static_cast<std::uint8_t>(HircObjectType::Sound): {
        HircSource source;
        const std::size_t sourceBytes =
            parseSource(body, bodySize, 0, source);
        object.sources.push_back(source);
        // Node-base parameters follow the source. For synth sounds
        // the source length is unknown, so no parent is recovered.
        if (sourceBytes != 0) {
            parseNodeBase(body, bodySize, sourceBytes, object);
        }
        break;
    }
    case static_cast<std::uint8_t>(HircObjectType::Action):
        if (bodySize >= 6) {
            object.actionScope = body[0];
            object.actionType = body[1];
            object.actionTargetId = readU32(body + 2);
        }
        break;
    case static_cast<std::uint8_t>(HircObjectType::Event):
        if (bodySize >= 4) {
            const std::uint32_t count = readU32(body);
            if (4ULL + 4ULL * count == bodySize) {
                object.eventActionIds.reserve(count);
                for (std::uint32_t i = 0; i < count; ++i) {
                    object.eventActionIds.push_back(
                        readU32(body + 4 + 4ULL * i));
                }
            }
        }
        break;
    case static_cast<std::uint8_t>(HircObjectType::RandomSequenceContainer):
    case static_cast<std::uint8_t>(HircObjectType::SwitchContainer):
    case static_cast<std::uint8_t>(HircObjectType::ActorMixer):
    case static_cast<std::uint8_t>(HircObjectType::BlendContainer):
    case static_cast<std::uint8_t>(HircObjectType::MusicSwitchContainer):
    case static_cast<std::uint8_t>(
        HircObjectType::MusicRandomSequenceContainer):
        parseNodeBase(body, bodySize, 0, object);
        break;
    case static_cast<std::uint8_t>(HircObjectType::MusicSegment): {
        parseNodeBase(body, bodySize, 0, object);
        // Track list location, verified on all 2078 segments of
        // SFX.pck: after the node-base parameters and the property
        // bundle (count byte at 12 + 8*fxCount, then 5 bytes per
        // property: ids first, then values) plus 21 fixed bytes sits
        // u32 trackCount followed by that many track object ids.
        if (bodySize > 12) {
            const std::size_t fxCount = body[1];
            const std::size_t propsOffset = 12 + 8 * fxCount;
            if (propsOffset < bodySize) {
                const std::size_t listOffset =
                    34 + 8 * fxCount + 5ULL * body[propsOffset];
                if (listOffset + 4 <= bodySize) {
                    const std::uint32_t count = readU32(body + listOffset);
                    if (count >= 1 && count <= 64 &&
                        listOffset + 4 + 4ULL * count <= bodySize) {
                        object.segmentTrackIds.reserve(count);
                        for (std::uint32_t i = 0; i < count; ++i) {
                            object.segmentTrackIds.push_back(
                                readU32(body + listOffset + 4 + 4ULL * i));
                        }
                    }
                }
            }
        }
        break;
    }
    case static_cast<std::uint8_t>(HircObjectType::MusicTrack): {
        // u32 sourceCount, then that many sources back to back
        // (1 in every track of the analysed banks).
        if (bodySize >= 4) {
            const std::uint32_t count = readU32(body);
            std::size_t offset = 4;
            for (std::uint32_t i = 0; i < count && i < 16; ++i) {
                HircSource source;
                const std::size_t sourceBytes =
                    parseSource(body, bodySize, offset, source);
                object.sources.push_back(source);
                if (sourceBytes == 0) {
                    break;
                }
                offset += sourceBytes;
            }
        }
        break;
    }
    default:
        break;
    }
}

std::uint64_t splitMix64(std::uint64_t value) noexcept {
    value += 0x9E3779B97F4A7C15ULL;
    value = (value ^ (value >> 30U)) * 0xBF58476D1CE4E5B9ULL;
    value = (value ^ (value >> 27U)) * 0x94D049BB133111EBULL;
    return value ^ (value >> 31U);
}

} // namespace

HircBank parseHircBank(const std::uint8_t* data, std::size_t dataSize) {
    HircBank bank;
    if (data == nullptr || dataSize < 8 || !fourCcEquals(data, "BKHD")) {
        bank.error = "sound bank does not start with a BKHD chunk";
        return bank;
    }
    const std::uint8_t* hirc = nullptr;
    std::size_t hircSize = 0;
    std::size_t offset = 0;
    while (offset + 8 <= dataSize) {
        const std::uint8_t* chunk = data + offset;
        const std::uint32_t chunkSize = readU32(chunk + 4);
        if (offset + 8ULL + chunkSize > dataSize) {
            bank.error = "sound bank chunk overruns the bank";
            return bank;
        }
        const std::uint8_t* payload = chunk + 8;
        if (fourCcEquals(chunk, "BKHD")) {
            if (chunkSize < 8) {
                bank.error = "BKHD chunk is too small";
                return bank;
            }
            bank.version = readU32(payload);
            bank.bankId = readU32(payload + 4);
        } else if (fourCcEquals(chunk, "HIRC")) {
            hirc = payload;
            hircSize = chunkSize;
            bank.hasHirc = true;
        }
        offset += 8ULL + chunkSize;
    }
    if (offset != dataSize) {
        bank.error = "sound bank chunks do not fill the bank exactly";
        return bank;
    }
    if (hirc != nullptr) {
        if (hircSize < 4) {
            bank.error = "HIRC chunk is too small";
            return bank;
        }
        const std::uint32_t count = readU32(hirc);
        std::size_t pos = 4;
        bank.objects.reserve(count);
        for (std::uint32_t i = 0; i < count; ++i) {
            if (pos + 9 > hircSize) {
                bank.error = "HIRC object header overruns the chunk";
                return bank;
            }
            HircObject object;
            object.bankId = bank.bankId;
            object.type = hirc[pos];
            const std::uint32_t objectSize = readU32(hirc + pos + 1);
            object.id = readU32(hirc + pos + 5);
            if (objectSize < 4 || pos + 5ULL + objectSize > hircSize) {
                bank.error = "HIRC object overruns the chunk";
                return bank;
            }
            parseObjectBody(object, hirc + pos + 9, objectSize - 4);
            if (object.type < bank.typeCounts.size()) {
                bank.typeCounts[object.type] += 1;
            }
            bank.objects.push_back(std::move(object));
            pos += 5ULL + objectSize;
        }
        if (pos != hircSize) {
            bank.error = "HIRC objects do not fill the chunk exactly";
            return bank;
        }
    }
    bank.success = true;
    return bank;
}

std::uint32_t wwiseIdHash(std::string_view name) noexcept {
    std::uint32_t hash = 2166136261U;
    for (const char ch : name) {
        char lower = ch;
        if (lower >= 'A' && lower <= 'Z') {
            lower = static_cast<char>(lower - 'A' + 'a');
        }
        hash = (hash * 16777619U) ^
               static_cast<std::uint32_t>(
                   static_cast<unsigned char>(lower));
    }
    return hash;
}

bool WwiseHircIndex::addBank(const std::uint8_t* data, std::size_t dataSize,
                             std::string* error) {
    HircBank bank = parseHircBank(data, dataSize);
    if (!bank.success) {
        if (error != nullptr) {
            *error = bank.error;
        }
        return false;
    }
    bankCount_ += 1;
    for (std::size_t i = 0; i < typeCounts_.size(); ++i) {
        typeCounts_[i] += bank.typeCounts[i];
    }
    for (HircObject& object : bank.objects) {
        const std::size_t index = objects_.size();
        byBankAndId_.emplace(bankKey(object.bankId, object.id), index);
        byId_[object.id].push_back(index);
        if (object.parentId != 0) {
            childrenByBankAndParent_[bankKey(object.bankId,
                                             object.parentId)]
                .push_back(object.id);
            childrenByParent_[object.parentId].push_back(object.id);
        }
        if (object.type ==
            static_cast<std::uint8_t>(HircObjectType::Event)) {
            eventIds_[object.id] = true;
        }
        objects_.push_back(std::move(object));
    }
    return true;
}

const HircObject* WwiseHircIndex::findObject(
    std::uint32_t objectId, std::uint32_t preferredBankId) const {
    const auto local = byBankAndId_.find(bankKey(preferredBankId, objectId));
    if (local != byBankAndId_.end()) {
        return &objects_[local->second];
    }
    const auto any = byId_.find(objectId);
    if (any != byId_.end() && !any->second.empty()) {
        return &objects_[any->second.front()];
    }
    return nullptr;
}

void WwiseHircIndex::resolveRecursive(
    const HircObject& object, std::uint32_t seed, int depth,
    std::vector<std::uint32_t>& path,
    std::vector<ResolvedHircSound>& out) const {
    constexpr std::size_t maxSounds = 64;
    if (depth > 24 || out.size() >= maxSounds ||
        std::find(path.begin(), path.end(), object.id) != path.end()) {
        return;
    }
    path.push_back(object.id);
    const auto type = static_cast<HircObjectType>(object.type);
    if (type == HircObjectType::Sound ||
        type == HircObjectType::MusicTrack) {
        for (const HircSource& source : object.sources) {
            if (!source.hasMedia() || out.size() >= maxSounds) {
                continue;
            }
            ResolvedHircSound sound;
            sound.mediaId = source.mediaId;
            sound.streamType = source.streamType;
            sound.bankId = source.bankId;
            sound.offsetInBank = source.offsetInBank;
            sound.mediaSize = source.mediaSize;
            sound.soundObjectId = object.id;
            out.push_back(sound);
        }
    } else if (type == HircObjectType::MusicSegment) {
        for (const std::uint32_t trackId : object.segmentTrackIds) {
            const HircObject* track = findObject(trackId, object.bankId);
            if (track != nullptr) {
                resolveRecursive(*track, seed, depth + 1, path, out);
            }
        }
    } else if (type == HircObjectType::RandomSequenceContainer ||
               type == HircObjectType::SwitchContainer ||
               type == HircObjectType::ActorMixer ||
               type == HircObjectType::BlendContainer ||
               type == HircObjectType::MusicSwitchContainer ||
               type == HircObjectType::MusicRandomSequenceContainer) {
        // Children from the same bank first; the global list is the
        // fallback for containers whose children live in other banks.
        const std::vector<std::uint32_t>* children = nullptr;
        const auto local = childrenByBankAndParent_.find(
            bankKey(object.bankId, object.id));
        if (local != childrenByBankAndParent_.end() &&
            !local->second.empty()) {
            children = &local->second;
        } else {
            const auto any = childrenByParent_.find(object.id);
            if (any != childrenByParent_.end()) {
                children = &any->second;
            }
        }
        if (children != nullptr && !children->empty()) {
            // Deduplicate while preserving order (an id can occur in
            // several banks, and rarely twice in one bank).
            std::vector<std::uint32_t> unique;
            for (const std::uint32_t childId : *children) {
                if (std::find(unique.begin(), unique.end(), childId) ==
                    unique.end()) {
                    unique.push_back(childId);
                }
            }
            const bool layered = type == HircObjectType::ActorMixer ||
                                 type == HircObjectType::BlendContainer;
            if (layered) {
                const std::size_t limit =
                    std::min<std::size_t>(unique.size(), 32);
                for (std::size_t i = 0; i < limit; ++i) {
                    const HircObject* child =
                        findObject(unique[i], object.bankId);
                    if (child != nullptr) {
                        resolveRecursive(*child, seed, depth + 1, path, out);
                    }
                }
            } else {
                const std::uint64_t roll = splitMix64(
                    (static_cast<std::uint64_t>(seed) << 32U) ^ object.id ^
                    static_cast<std::uint64_t>(depth));
                const std::uint32_t childId =
                    unique[static_cast<std::size_t>(roll % unique.size())];
                const HircObject* child =
                    findObject(childId, object.bankId);
                if (child != nullptr) {
                    resolveRecursive(*child, seed, depth + 1, path, out);
                }
            }
        }
    }
    path.pop_back();
}

std::vector<ResolvedHircSound> WwiseHircIndex::resolveObject(
    std::uint32_t objectId, std::uint32_t preferredBankId,
    std::uint32_t seed) const {
    std::vector<ResolvedHircSound> out;
    const HircObject* object = findObject(objectId, preferredBankId);
    if (object != nullptr) {
        std::vector<std::uint32_t> path;
        resolveRecursive(*object, seed, 0, path, out);
        for (ResolvedHircSound& sound : out) {
            sound.viaObjectId = objectId;
        }
    }
    return out;
}

HircEventResolution WwiseHircIndex::resolveEvent(std::uint32_t eventId,
                                                 std::uint32_t seed) const {
    HircEventResolution result;
    const auto occurrences = byId_.find(eventId);
    if (occurrences == byId_.end()) {
        return result;
    }
    for (const std::size_t index : occurrences->second) {
        const HircObject& event = objects_[index];
        if (event.type !=
            static_cast<std::uint8_t>(HircObjectType::Event)) {
            continue;
        }
        HircEventResolution attempt;
        attempt.found = true;
        for (const std::uint32_t actionId : event.eventActionIds) {
            const HircObject* action = findObject(actionId, event.bankId);
            if (action == nullptr ||
                action->type !=
                    static_cast<std::uint8_t>(HircObjectType::Action)) {
                attempt.unresolvedPlayActions += 1;
                continue;
            }
            if (action->actionType != 4) { // not Play
                attempt.nonPlayActionTypes.push_back(action->actionType);
                continue;
            }
            std::vector<ResolvedHircSound> sounds = resolveObject(
                action->actionTargetId, action->bankId, seed);
            if (sounds.empty()) {
                attempt.unresolvedPlayActions += 1;
            }
            for (ResolvedHircSound& sound : sounds) {
                sound.actionId = actionId;
                sound.eventId = eventId;
                attempt.sounds.push_back(sound);
            }
        }
        if (!attempt.sounds.empty()) {
            return attempt;
        }
        if (!result.found) {
            result = std::move(attempt);
        }
    }
    return result;
}

} // namespace sdie

extern "C" {

void* sdie_hirc_create() {
    return new sdie::WwiseHircIndex();
}

void sdie_hirc_destroy(void* index) {
    delete static_cast<sdie::WwiseHircIndex*>(index);
}

int sdie_hirc_add_bank(void* index, const std::uint8_t* bank,
                       std::size_t size) {
    if (index == nullptr || bank == nullptr) {
        return 0;
    }
    return static_cast<sdie::WwiseHircIndex*>(index)->addBank(bank, size)
               ? 1
               : 0;
}

int sdie_hirc_pck_banks(const std::uint8_t* header, std::size_t size,
                        std::uint32_t* outBankIds,
                        std::uint32_t* outOffsets, std::uint32_t* outSizes,
                        int maxOut) {
    if (header == nullptr || maxOut < 0) {
        return -1;
    }
    const sdie::WwisePckIndex pck = sdie::parseWwisePckIndex(header, size);
    if (!pck.success) {
        return -1;
    }
    const int total = static_cast<int>(pck.banks.size());
    const int write = std::min(total, maxOut);
    for (int i = 0; i < write; ++i) {
        const sdie::WwisePckEntry& entry =
            pck.banks[static_cast<std::size_t>(i)];
        if (outBankIds != nullptr) {
            outBankIds[i] = entry.id;
        }
        if (outOffsets != nullptr) {
            outOffsets[i] = entry.offset;
        }
        if (outSizes != nullptr) {
            outSizes[i] = entry.size;
        }
    }
    return total;
}

namespace {

int writeResolution(const sdie::HircEventResolution& resolution,
                    std::uint32_t* outMediaIds,
                    std::uint32_t* outStreamTypes,
                    std::uint32_t* outBankIds,
                    std::uint32_t* outOffsetsInBank,
                    std::uint32_t* outMediaSizes, int maxOut) {
    const int count = std::min(
        static_cast<int>(resolution.sounds.size()), maxOut);
    for (int i = 0; i < count; ++i) {
        const sdie::ResolvedHircSound& sound =
            resolution.sounds[static_cast<std::size_t>(i)];
        if (outMediaIds != nullptr) {
            outMediaIds[i] = sound.mediaId;
        }
        if (outStreamTypes != nullptr) {
            outStreamTypes[i] = sound.streamType;
        }
        if (outBankIds != nullptr) {
            outBankIds[i] = sound.bankId;
        }
        if (outOffsetsInBank != nullptr) {
            outOffsetsInBank[i] = sound.offsetInBank;
        }
        if (outMediaSizes != nullptr) {
            outMediaSizes[i] = sound.mediaSize;
        }
    }
    return count;
}

} // namespace

int sdie_hirc_resolve_event(void* index, std::uint32_t eventId,
                            std::uint32_t seed, std::uint32_t* outMediaIds,
                            std::uint32_t* outStreamTypes,
                            std::uint32_t* outBankIds,
                            std::uint32_t* outOffsetsInBank,
                            std::uint32_t* outMediaSizes, int maxOut) {
    if (index == nullptr || maxOut < 0) {
        return -1;
    }
    return writeResolution(
        static_cast<sdie::WwiseHircIndex*>(index)->resolveEvent(eventId,
                                                                 seed),
        outMediaIds, outStreamTypes, outBankIds, outOffsetsInBank,
        outMediaSizes, maxOut);
}

int sdie_hirc_resolve_event_name(void* index, const char* name,
                                 std::uint32_t seed,
                                 std::uint32_t* outMediaIds,
                                 std::uint32_t* outStreamTypes,
                                 std::uint32_t* outBankIds,
                                 std::uint32_t* outOffsetsInBank,
                                 std::uint32_t* outMediaSizes, int maxOut) {
    if (index == nullptr || name == nullptr || maxOut < 0) {
        return -1;
    }
    return writeResolution(
        static_cast<sdie::WwiseHircIndex*>(index)->resolveEventNamed(name,
                                                                      seed),
        outMediaIds, outStreamTypes, outBankIds, outOffsetsInBank,
        outMediaSizes, maxOut);
}

void sdie_hirc_stats(void* index, std::uint32_t* outBanks,
                     std::uint32_t* outObjects, std::uint32_t* outEvents) {
    if (index == nullptr) {
        return;
    }
    const auto* hirc = static_cast<sdie::WwiseHircIndex*>(index);
    if (outBanks != nullptr) {
        *outBanks = static_cast<std::uint32_t>(hirc->bankCount());
    }
    if (outObjects != nullptr) {
        *outObjects = static_cast<std::uint32_t>(hirc->objectCount());
    }
    if (outEvents != nullptr) {
        *outEvents = static_cast<std::uint32_t>(hirc->eventCount());
    }
}

std::uint32_t sdie_wwise_id_hash(const char* name) {
    return name == nullptr ? 0 : sdie::wwiseIdHash(name);
}

int sdie_hirc_event_action_types(void* index, const char* name,
                                 std::uint8_t* outTypes, int maxOut) {
    if (index == nullptr || name == nullptr || maxOut < 0) {
        return -1;
    }
    const auto* hirc = static_cast<sdie::WwiseHircIndex*>(index);
    const sdie::HircEventResolution resolution =
        hirc->resolveEventNamed(name, 1);
    if (!resolution.found) {
        return 0;
    }
    if (outTypes != nullptr && maxOut > 0) {
        const std::size_t writeCount = std::min<std::size_t>(
            resolution.nonPlayActionTypes.size(),
            static_cast<std::size_t>(maxOut));
        for (std::size_t i = 0; i < writeCount; ++i) {
            outTypes[i] = resolution.nonPlayActionTypes[i];
        }
    }
    return static_cast<int>(resolution.nonPlayActionTypes.size());
}

} // extern "C"
