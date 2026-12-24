#pragma once

// Localization 2.1.0: original German string tables from UI.big
// (chunk 0x90CE6B7A "german_*", format verified offline on all 838
// EN/DE chunks: u32 count at body+80, count x 12-byte records
// (u32 key hash, ...), then NUL-terminated UTF-8 strings in record
// order, 4-byte aligned, ending exactly at chunk end).

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>

namespace sdie::loc {

using Table = std::unordered_map<std::uint32_t, std::string>;

// chunk = whole UFG chunk as extracted (header included).
bool parseGermanChunk(const std::uint8_t* chunk, std::size_t size,
                      Table& out);

// Strip Scaleform markup (<font ...>, </font>, <br>) for HUD use.
std::string stripMarkup(const std::string& text);

} // namespace sdie::loc

extern "C" {
// Stateful bridge: load several german_* chunks, look up by key.
// Returns total string count after load, -1 on parse failure.
int sdie_loc_load(const std::uint8_t* chunk, std::size_t size);
// Writes markup-stripped UTF-8 into buffer; returns length or -1.
int sdie_loc_lookup(std::uint32_t key, char* buffer, int capacity);
}
