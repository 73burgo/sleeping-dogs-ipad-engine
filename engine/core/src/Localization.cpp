#include "sdie/Localization.hpp"

#include <cstring>

namespace sdie::loc {
namespace {
std::uint32_t u32(const std::uint8_t* p) {
    return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) |
           (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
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
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::uint32_t key = u32(chunk + records + i * 12);
        std::size_t end = pos;
        while (end < size && chunk[end] != 0) ++end;
        if (end >= size) return false;
        out[key] = std::string(
            reinterpret_cast<const char*>(chunk + pos), end - pos);
        pos = (end + 1 + 3) & ~std::size_t(3);
    }
    return pos <= size;
}

std::string stripMarkup(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    for (std::size_t i = 0; i < text.size();) {
        if (text[i] == '<') {
            const std::size_t close = text.find('>', i);
            if (close != std::string::npos) {
                if (text.compare(i, 3, "<br") == 0) out += '\n';
                i = close + 1;
                continue;
            }
        }
        out += text[i++];
    }
    return out;
}

} // namespace sdie::loc

namespace {
sdie::loc::Table gTable;
}

extern "C" int sdie_loc_load(const std::uint8_t* chunk, std::size_t size) {
    if (!sdie::loc::parseGermanChunk(chunk, size, gTable)) return -1;
    return static_cast<int>(gTable.size());
}

extern "C" int sdie_loc_lookup(std::uint32_t key, char* buffer,
                               int capacity) {
    const auto it = gTable.find(key);
    if (it == gTable.end() || buffer == nullptr || capacity <= 0) {
        return -1;
    }
    const std::string text = sdie::loc::stripMarkup(it->second);
    const int length = static_cast<int>(
        std::min(text.size(), static_cast<std::size_t>(capacity - 1)));
    std::memcpy(buffer, text.data(), static_cast<std::size_t>(length));
    buffer[length] = '\0';
    return length;
}
