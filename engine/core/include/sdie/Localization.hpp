#pragma once

// Localization: original German string tables from UI.big
// (chunk 0x90CE6B7A "german_*", format verified offline on all 838
// EN/DE chunks: u32 count at body+80, count x 12-byte records
// (u32 key hash, ...), then NUL-terminated UTF-8 strings in record
// order, 4-byte aligned, ending exactly at chunk end).
//
// FULL REPAIR Teil C (24.12.2026), root causes fixed here:
//  - Key collisions are real: across the 419 german_* tables
//    17,936 keys occur, 679 keys repeat and 49 repeat with a
//    DIFFERENT text (e.g. a dialogue line vs. a "GER::..." holding
//    placeholder). One flat table silently overwrote lines
//    depending on load order. Tables are therefore kept by name
//    (sdie_loc_load_named / sdie_loc_lookup_named); the flat
//    lookup is first-loaded-wins and never overwrites.
//  - parseGermanChunk used to mutate `out` while parsing, so a
//    truncated chunk left a half-loaded table behind. It now
//    parses into a temporary and only commits on success.
//  - The global table had no synchronisation while the render
//    coordinator loads chunks and SwiftUI reads them; all bridge
//    entry points are mutex-guarded now.
//  - stripMarkup left "&amp;" entities and <img src='BUTTON_..'>
//    tags as raw text in the HUD and treated a stray '<' with a
//    later '>' as markup. Entities are decoded, image tags become
//    a single space (the icon itself is a UI.big texture the HUD
//    layer may draw), and '<' only starts markup when followed by
//    a letter or '/'.
//  - sdie_loc_lookup truncated mid-UTF-8-sequence and reported
//    the truncated length, so callers could not tell. It now
//    truncates on a code-point boundary and returns the full
//    length needed (excluding NUL); -1 means "key not found".

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>

namespace sdie::loc {

using Table = std::unordered_map<std::uint32_t, std::string>;

// chunk = whole UFG chunk as extracted (header included).
// Atomic: on failure `out` is left unchanged. Duplicate keys
// inside one chunk keep the first text.
bool parseGermanChunk(const std::uint8_t* chunk, std::size_t size,
                      Table& out);

// Strip Scaleform markup (<font ...>, </font>, <br>, <img ...>)
// and decode HTML entities for HUD use. Placeholders such as
// "%s" / "%d" are preserved verbatim for the caller to fill.
std::string stripMarkup(const std::string& text);

} // namespace sdie::loc

extern "C" {
// Stateful bridge: load several german_* chunks, look up by key.
// Returns total string count after load, -1 on parse failure.
// Flat table is first-loaded-wins per key (see header comment);
// prefer the named variants for dialogue tables.
int sdie_loc_load(const std::uint8_t* chunk, std::size_t size);
// Writes markup-stripped UTF-8 into buffer (NUL-terminated,
// truncated on a code-point boundary when capacity is small).
// Returns the full length needed excluding NUL, or -1 when the
// key is unknown / arguments are bad. An empty original string
// returns 0 and writes an empty buffer.
int sdie_loc_lookup(std::uint32_t key, char* buffer, int capacity);
// Named tables: one german_* table per name, e.g.
// "german_VE_2_Extort". Loading the same name again replaces it.
// Returns the table's string count, -1 on parse failure.
int sdie_loc_load_named(const char* name, const std::uint8_t* chunk,
                        std::size_t size);
int sdie_loc_lookup_named(const char* name, std::uint32_t key,
                          char* buffer, int capacity);
// Drops every loaded table (new game folder / language switch).
void sdie_loc_clear();
// Number of strings in the flat table / named tables loaded.
int sdie_loc_count();
int sdie_loc_named_table_count();
}
