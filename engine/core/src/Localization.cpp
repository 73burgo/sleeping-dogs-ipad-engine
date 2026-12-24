#include "sdie/Localization.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <mutex>

namespace sdie::loc {
namespace {
std::uint32_t u32(const std::uint8_t* p) {
    return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) |
           (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
}

bool startsWithNoCase(const std::string& text, std::size_t pos,
                      const char* word) {
    const std::size_t length = std::strlen(word);
    if (pos + length > text.size()) return false;
    for (std::size_t i = 0; i < length; ++i) {
        if (std::tolower(static_cast<unsigned char>(text[pos + i])) !=
            std::tolower(static_cast<unsigned char>(word[i]))) {
            return false;
        }
    }
    return true;
}

// Decodes one HTML entity at text[pos] == '&'. Returns bytes
// consumed, 0 when it is not a known entity (kept verbatim).
std::size_t decodeEntity(const std::string& text, std::size_t pos,
                         std::string& out) {
    struct Entity {
        const char* name;
        const char* utf8;
    };
    static const Entity kEntities[] = {
        {"&amp;", "&"},   {"&lt;", "<"},    {"&gt;", ">"},
        {"&quot;", "\""}, {"&apos;", "'"},  {"&nbsp;", " "},
        {"&#39;", "'"},   {"&#34;", "\""},
    };
    for (const Entity& entity : kEntities) {
        const std::size_t length = std::strlen(entity.name);
        if (text.compare(pos, length, entity.name) == 0) {
            out += entity.utf8;
            return length;
        }
    }
    // Numeric character reference &#123; / &#x1F600;
    if (pos + 2 < text.size() && text[pos + 1] == '#') {
        std::size_t i = pos + 2;
        int base = 10;
        if (i < text.size() && (text[i] == 'x' || text[i] == 'X')) {
            base = 16;
            ++i;
        }
        std::uint32_t value = 0;
        bool any = false;
        while (i < text.size() && text[i] != ';') {
            const char c = text[i];
            int digit = -1;
            if (c >= '0' && c <= '9') digit = c - '0';
            if (base == 16 && c >= 'a' && c <= 'f') digit = c - 'a' + 10;
            if (base == 16 && c >= 'A' && c <= 'F') digit = c - 'A' + 10;
            if (digit < 0 || digit >= base) return 0;
            value = value * static_cast<std::uint32_t>(base) +
                    static_cast<std::uint32_t>(digit);
            if (value > 0x10FFFFU) return 0;
            any = true;
            ++i;
        }
        if (!any || i >= text.size()) return 0;
        if (value < 0x80U) {
            out += static_cast<char>(value);
        } else if (value < 0x800U) {
            out += static_cast<char>(0xC0U | (value >> 6));
            out += static_cast<char>(0x80U | (value & 0x3FU));
        } else if (value < 0x10000U) {
            out += static_cast<char>(0xE0U | (value >> 12));
            out += static_cast<char>(0x80U | ((value >> 6) & 0x3FU));
            out += static_cast<char>(0x80U | (value & 0x3FU));
        } else {
            out += static_cast<char>(0xF0U | (value >> 18));
            out += static_cast<char>(0x80U | ((value >> 12) & 0x3FU));
            out += static_cast<char>(0x80U | ((value >> 6) & 0x3FU));
            out += static_cast<char>(0x80U | (value & 0x3FU));
        }
        return i - pos + 1;
    }
    return 0;
}
} // namespace

bool parseGermanChunk(const std::uint8_t* chunk, std::size_t size,
                      Table& out) {
    if (chunk == nullptr || size < 88) return false;
    const std::uint32_t count = u32(chunk + 80);
    if (count == 0 || count > 100000) return false;
    const std::size_t records = 88;
    std::size_t pos = records + static_cast<std::size_t>(count) * 12;
    if (pos > size) return false;
    // Parse into a temporary first: a truncated/corrupt chunk
    // must not leave a half-loaded table behind (Teil C).
    Table parsed;
    parsed.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::uint32_t key = u32(chunk + records + i * 12);
        std::size_t end = pos;
        while (end < size && chunk[end] != 0) ++end;
        if (end >= size) return false;
        // First text wins for a repeated key inside one chunk.
        parsed.emplace(key, std::string(
                                reinterpret_cast<const char*>(chunk + pos),
                                end - pos));
        pos = (end + 1 + 3) & ~std::size_t(3);
        if (pos > size && i + 1 < count) return false;
    }
    if (pos > size) return false;
    // Commit: merge first-loaded-wins so an earlier table's line
    // is never silently replaced by a later table (49 real
    // cross-table key collisions carry different texts).
    for (auto& entry : parsed) {
        out.emplace(entry.first, std::move(entry.second));
    }
    return true;
}

std::string stripMarkup(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    for (std::size_t i = 0; i < text.size();) {
        const char c = text[i];
        if (c == '&') {
            const std::size_t consumed = decodeEntity(text, i, out);
            if (consumed > 0) {
                i += consumed;
                continue;
            }
            out += c;
            ++i;
            continue;
        }
        if (c == '<' && i + 1 < text.size() &&
            (std::isalpha(static_cast<unsigned char>(text[i + 1])) ||
             text[i + 1] == '/')) {
            const std::size_t close = text.find('>', i);
            if (close != std::string::npos) {
                if (startsWithNoCase(text, i + 1, "br")) {
                    out += '\n';
                } else if (startsWithNoCase(text, i + 1, "img")) {
                    // Button/icon image: one space keeps the
                    // surrounding words apart; the HUD layer can
                    // draw the named UI.big texture itself.
                    if (!out.empty() && out.back() != ' ' &&
                        out.back() != '\n') {
                        out += ' ';
                    }
                }
                i = close + 1;
                continue;
            }
        }
        out += c;
        ++i;
    }
    // Collapse the double spaces an <img> between words can add,
    // and trim ends (Scaleform strings often pad with spaces).
    std::string cleaned;
    cleaned.reserve(out.size());
    bool lastWasSpace = true; // also trims the front
    for (const char c : out) {
        if (c == ' ') {
            if (lastWasSpace) continue;
            lastWasSpace = true;
        } else {
            lastWasSpace = c == '\n';
        }
        cleaned += c;
    }
    while (!cleaned.empty() &&
           (cleaned.back() == ' ' || cleaned.back() == '\n')) {
        cleaned.pop_back();
    }
    return cleaned;
}

} // namespace sdie::loc

namespace {
std::mutex gMutex;
sdie::loc::Table gTable;
std::unordered_map<std::string, sdie::loc::Table> gNamedTables;

// Caller holds gMutex. Returns full length needed or -1.
int lookupIn(const sdie::loc::Table& table, std::uint32_t key,
             char* buffer, int capacity) {
    const auto it = table.find(key);
    if (it == table.end() || buffer == nullptr || capacity <= 0) {
        return -1;
    }
    const std::string text = sdie::loc::stripMarkup(it->second);
    std::size_t length = std::min(text.size(),
                                  static_cast<std::size_t>(capacity - 1));
    // Never split a UTF-8 sequence at the truncation point.
    while (length > 0 && length < text.size() &&
           (static_cast<unsigned char>(text[length]) & 0xC0U) == 0x80U) {
        --length;
    }
    std::memcpy(buffer, text.data(), length);
    buffer[length] = '\0';
    return static_cast<int>(text.size());
}
} // namespace

extern "C" int sdie_loc_load(const std::uint8_t* chunk, std::size_t size) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (!sdie::loc::parseGermanChunk(chunk, size, gTable)) return -1;
    return static_cast<int>(gTable.size());
}

extern "C" int sdie_loc_lookup(std::uint32_t key, char* buffer,
                               int capacity) {
    std::lock_guard<std::mutex> lock(gMutex);
    return lookupIn(gTable, key, buffer, capacity);
}

extern "C" int sdie_loc_load_named(const char* name,
                                   const std::uint8_t* chunk,
                                   std::size_t size) {
    if (name == nullptr || name[0] == '\0') return -1;
    sdie::loc::Table parsed;
    if (!sdie::loc::parseGermanChunk(chunk, size, parsed)) return -1;
    std::lock_guard<std::mutex> lock(gMutex);
    const int count = static_cast<int>(parsed.size());
    gNamedTables[name] = std::move(parsed);
    return count;
}

extern "C" int sdie_loc_lookup_named(const char* name, std::uint32_t key,
                                     char* buffer, int capacity) {
    if (name == nullptr) return -1;
    std::lock_guard<std::mutex> lock(gMutex);
    const auto it = gNamedTables.find(name);
    if (it == gNamedTables.end()) return -1;
    return lookupIn(it->second, key, buffer, capacity);
}

extern "C" void sdie_loc_clear() {
    std::lock_guard<std::mutex> lock(gMutex);
    gTable.clear();
    gNamedTables.clear();
}

extern "C" int sdie_loc_count() {
    std::lock_guard<std::mutex> lock(gMutex);
    return static_cast<int>(gTable.size());
}

extern "C" int sdie_loc_named_table_count() {
    std::lock_guard<std::mutex> lock(gMutex);
    return static_cast<int>(gNamedTables.size());
}
