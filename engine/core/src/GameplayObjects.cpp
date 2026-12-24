// GameplayObjects parser. See GameplayObjects.hpp for the
// format evidence and the honest limits (unknown symbol hash,
// transform = first validated candidate, logic objects have
// none). No proprietary data is stored here.

#include "sdie/GameplayObjects.hpp"

#include <cmath>
#include <cstring>

namespace sdie::gameplay {
namespace {

std::uint32_t readU32(const std::uint8_t* data, std::size_t off) {
    std::uint32_t value = 0;
    std::memcpy(&value, data + off, sizeof(value));
    return value;
}

float readF32(const std::uint8_t* data, std::size_t off) {
    float value = 0.0F;
    std::memcpy(&value, data + off, sizeof(value));
    return value;
}

bool isNameChar(std::uint8_t c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9') || c == '_' || c == '-' ||
           c == '.';
}

bool isPrintable(std::uint8_t c) { return c >= 0x20 && c < 0x7F; }

// Plain record strings: [A-Za-z][A-Za-z0-9_.-]{2,40} NUL, not
// preceded by a printable byte (that would be the tail of a
// longer string or float bytes spelling text, e.g. the 0x41
// exponent byte before "walk_mission").
std::vector<std::string> recordStrings(const std::uint8_t* rec,
                                       std::size_t size) {
    std::vector<std::string> out;
    for (std::size_t i = 0; i < size; ++i) {
        const std::uint8_t c = rec[i];
        const bool alpha = (c >= 'A' && c <= 'Z') ||
                           (c >= 'a' && c <= 'z');
        if (!alpha) continue;
        if (i > 0 && isPrintable(rec[i - 1])) continue;
        std::size_t j = i;
        while (j < size && j - i <= 41 && isNameChar(rec[j])) ++j;
        if (j - i < 3 || j - i > 41 || j >= size || rec[j] != 0) {
            continue;
        }
        std::string text(reinterpret_cast<const char*>(rec + i),
                         j - i);
        bool seen = false;
        for (const std::string& existing : out) {
            if (existing == text) seen = true;
        }
        if (!seen && out.size() < 16) out.push_back(text);
        i = j;
    }
    return out;
}

// First validated transform candidate in the record: unit
// quaternion (xyzw) + finite position inside the set bbox with
// a 60 m margin (some spawn points sit just outside the tight
// bbox; the margin also rejects shifted false candidates whose
// "position" is really quaternion components, z far outside).
bool findTransform(const std::uint8_t* rec, std::size_t size,
                   const float bbox[6], float quat[4], float pos[3],
                   std::size_t& transformOffset) {
    if (size < 28) return false;
    for (std::size_t off = 0; off + 28 <= size; off += 4) {
        float q[4];
        float p[3];
        bool finite = true;
        for (int i = 0; i < 4; ++i) {
            q[i] = readF32(rec, off + static_cast<std::size_t>(i) * 4);
            if (!std::isfinite(q[i]) || std::abs(q[i]) > 1.0001F) {
                finite = false;
            }
        }
        if (!finite) continue;
        const float norm2 =
            q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3];
        if (std::abs(norm2 - 1.0F) > 0.01F) continue;
        for (int i = 0; i < 3; ++i) {
            p[i] = readF32(rec, off + 16 +
                                    static_cast<std::size_t>(i) * 4);
            if (!std::isfinite(p[i])) finite = false;
        }
        if (!finite) continue;
        constexpr float kMargin = 60.0F;
        if (p[0] < bbox[0] - kMargin || p[0] > bbox[3] + kMargin ||
            p[1] < bbox[1] - kMargin || p[1] > bbox[4] + kMargin ||
            p[2] < bbox[2] - kMargin || p[2] > bbox[5] + kMargin) {
            continue;
        }
        for (int i = 0; i < 4; ++i) quat[i] = q[i];
        for (int i = 0; i < 3; ++i) pos[i] = p[i];
        transformOffset = off;
        return true;
    }
    return false;
}

// Strings stored directly after the transform position
// (corona type + trigger/object name, 4-byte padded). These
// have no separator before them -- the byte before "WTHK" /
// "M_VE_START" is the exponent byte of the z float -- so the
// generic record-string scan misses them; parse them from the
// known transform end instead.
void appendTransformTailStrings(const std::uint8_t* rec,
                                std::size_t size,
                                std::size_t transformOffset,
                                std::vector<std::string>& out) {
    std::size_t off = transformOffset + 28;
    for (int n = 0; n < 3 && off < size; ++n) {
        while (off < size && rec[off] == 0 && off % 4 != 0) ++off;
        if (off >= size) return;
        std::size_t j = off;
        while (j < size && j - off <= 41 && isNameChar(rec[j])) {
            ++j;
        }
        if (j - off < 3 || j - off > 41 || j >= size ||
            rec[j] != 0) {
            return;
        }
        std::string text(reinterpret_cast<const char*>(rec + off),
                         j - off);
        bool seen = false;
        for (const std::string& existing : out) {
            if (existing == text) seen = true;
        }
        if (!seen && out.size() < 16) out.push_back(text);
        off = (j + 4) / 4 * 4;
    }
}

} // namespace

std::size_t GameplaySet::transformCount() const {
    std::size_t count = 0;
    for (const GameplayObject& object : objects) {
        if (object.hasTransform) ++count;
    }
    return count;
}

GameplaySet parseGameplayChunk(const std::uint8_t* chunk,
                               std::size_t chunkSize) {
    GameplaySet set;
    if (chunk == nullptr || chunkSize < 144) {
        set.error = "chunk smaller than gameplay header";
        return set;
    }
    if (readU32(chunk, 0) != kGameplayChunkType) {
        set.error = "not a 0xE7F23AEE gameplay chunk";
        return set;
    }
    set.resourceId = readU32(chunk, 28);
    {
        const std::uint8_t* name = chunk + 44;
        std::size_t length = 0;
        while (length < 36 && name[length] != 0) ++length;
        set.setName.assign(reinterpret_cast<const char*>(name),
                           length);
    }
    const std::uint32_t count = readU32(chunk, 92);
    if (count > 100000) {
        set.error = "implausible object count";
        return set;
    }
    if (count == 0) {
        // 12 of the 571 sets in entry 4180 are empty
        // (e.g. TECMission, LayerTriggers); that is a valid
        // set with no objects, not a parse failure.
        for (int i = 0; i < 6; ++i) {
            set.bbox[i] = readF32(
                chunk, 120 + static_cast<std::size_t>(i) * 4);
        }
        set.valid = true;
        return set;
    }
    for (int i = 0; i < 6; ++i) {
        set.bbox[i] =
            readF32(chunk, 120 + static_cast<std::size_t>(i) * 4);
        if (!std::isfinite(set.bbox[i])) {
            set.error = "non-finite bbox";
            return set;
        }
    }
    // Self-relative offset table. Base is 240 in entry 4180
    // (Locations: 256); search instead of assuming, and require
    // every target to land on a 0x24 record in sorted order.
    std::vector<std::size_t> offsets;
    for (std::size_t base = 180; base < 420 && offsets.empty();
         base += 4) {
        std::vector<std::size_t> targets;
        bool ok = true;
        for (std::uint32_t i = 0; i < count; ++i) {
            const std::size_t tablePos = base + i * 4U;
            if (tablePos + 4 > chunkSize) {
                ok = false;
                break;
            }
            const std::size_t target =
                tablePos + readU32(chunk, tablePos);
            if (target + 12 > chunkSize ||
                readU32(chunk, target) != 0x24U) {
                ok = false;
                break;
            }
            if (!targets.empty() && target < targets.back()) {
                ok = false;
                break;
            }
            targets.push_back(target);
        }
        if (ok) offsets = targets;
    }
    if (offsets.size() != count) {
        set.error = "offset table not found";
        return set;
    }
    set.objects.reserve(count);
    for (std::size_t i = 0; i < offsets.size(); ++i) {
        const std::size_t begin = offsets[i];
        const std::size_t end =
            i + 1 < offsets.size() ? offsets[i + 1] : chunkSize;
        if (end <= begin) {
            set.error = "empty object record";
            set.objects.clear();
            return set;
        }
        GameplayObject object;
        object.index = i;
        object.recordOffset = begin;
        object.recordSize = end - begin;
        object.nameHash = readU32(chunk, begin + 8);
        std::size_t transformOffset = 0;
        object.hasTransform = findTransform(
            chunk + begin, end - begin, set.bbox, object.quat,
            object.pos, transformOffset);
        object.strings = recordStrings(chunk + begin, end - begin);
        if (object.hasTransform) {
            appendTransformTailStrings(chunk + begin, end - begin,
                                       transformOffset,
                                       object.strings);
        }
        set.objects.push_back(std::move(object));
    }
    set.valid = true;
    return set;
}

const GameplayObject* findObjectByString(const GameplaySet& set,
                                         const char* text) {
    if (text == nullptr) return nullptr;
    for (const GameplayObject& object : set.objects) {
        for (const std::string& candidate : object.strings) {
            if (candidate == text) return &object;
        }
    }
    return nullptr;
}

} // namespace sdie::gameplay

extern "C" {
int sdie_gameplay_object_count(const std::uint8_t* chunk,
                               std::size_t chunkSize) {
    const sdie::gameplay::GameplaySet set =
        sdie::gameplay::parseGameplayChunk(chunk, chunkSize);
    return set.valid ? static_cast<int>(set.objects.size()) : -1;
}
int sdie_gameplay_transform_count(const std::uint8_t* chunk,
                                  std::size_t chunkSize) {
    const sdie::gameplay::GameplaySet set =
        sdie::gameplay::parseGameplayChunk(chunk, chunkSize);
    return set.valid ? static_cast<int>(set.transformCount())
                     : -1;
}
}
