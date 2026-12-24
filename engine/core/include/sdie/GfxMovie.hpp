#pragma once

// GfxMovie: clean-room parser for the Scaleform GFx movies in
// the user's UI.big (chunk type 0x442A39D9, 88 movies: Hud,
// MainMenu, PauseMenu, Loading, WorldMap, Options_Audio,
// SaveLoad, MinimapIcons, GfxFontLib, FontsEnglish, ...).
//
// FULL REPAIR Teil C / Original-UI: the app must not recreate
// the original UI from eyeballing. This module extracts what
// the movies actually contain so layout, fonts, icons and
// behaviour can be driven by the original data:
//  - CFX container: 80-byte UFG chunk header, "CFX" magic at
//    +88, zlib stream at +96 (verified on 10 movies incl. Hud
//    657, MainMenu 1932, PauseMenu 2053, Loading 909,
//    WorldMap 491, GfxFontLib 1986, FontsEnglish 135).
//  - Inflated payload is an SWF tag stream (stage RECT, 30 fps
//    frame rate, tags). Parsed: ExportAssets/SymbolClass
//    (symbol id -> name, e.g. player_arrow, mission_objective),
//    DefineFont3 (font name, glyph outlines, code table,
//    advances -- DINCondensedTT / Proxima Nova Lt Cyr /
//    Magistral Medium), DefineEditText (bounds, font, size,
//    initial HTML text), PlaceObject2 (depth, character,
//    matrix) and DefineSprite frame counts.
//  - NOT executed: ActionScript (DoAction/DoInitAction and the
//    GFx custom tags 1000/1009). Dynamic behaviour scripted in
//    the movies (list selection, tweens, Localizer) is therefore
//    still OPEN; this parser provides the static original data
//    and says so instead of faking a GFx renderer.
//
// No proprietary text/assets are embedded: everything returned
// comes from the caller's chunk bytes at runtime.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace sdie::gfx {

struct Export {
    std::uint16_t characterId = 0;
    std::string name;
};

struct GlyphEdge {
    enum class Kind { Move, Line, Curve };
    Kind kind = Kind::Move;
    float x = 0.0F;        // end point, font units
    float y = 0.0F;
    float controlX = 0.0F; // Curve only
    float controlY = 0.0F;
};

struct Glyph {
    std::uint16_t code = 0; // Unicode code point from code table
    std::int16_t advance = 0;
    std::vector<GlyphEdge> edges;
};

struct Font {
    std::uint16_t characterId = 0;
    std::string name; // e.g. "DINCondensedTT"
    bool bold = false;
    bool italic = false;
    std::int16_t ascent = 0;
    std::int16_t descent = 0;
    std::int16_t leading = 0;
    std::vector<Glyph> glyphs;
    // Glyph for a code point, nullptr when not in the font.
    [[nodiscard]] const Glyph* glyphFor(std::uint16_t code) const;
};

struct EditText {
    std::uint16_t characterId = 0;
    float bounds[4] = {0, 0, 0, 0}; // xmin, ymin, xmax, ymax (twips)
    std::uint16_t fontId = 0;
    std::uint16_t fontHeight = 0; // twips
    std::string variableName;
    std::string initialText; // HTML, may reference $TitleFont etc.
};

struct Placement {
    std::uint16_t depth = 0;
    std::uint16_t characterId = 0; // 0 = move existing only
    float translateX = 0.0F;       // twips
    float translateY = 0.0F;
    float scaleX = 1.0F;
    float scaleY = 1.0F;
    std::string name; // instance name, "" when none
    int frame = 0;    // frame the placement appears on
};

struct Movie {
    bool success = false;
    std::string error;
    float stageWidth = 0.0F;  // twips (20 per point)
    float stageHeight = 0.0F;
    float frameRate = 0.0F;
    std::uint16_t frameCount = 0;
    std::vector<Export> exports;
    std::vector<Font> fonts;
    std::vector<EditText> editTexts;
    std::vector<Placement> placements; // root timeline
    std::size_t spriteCount = 0;
    std::size_t actionScriptBytes = 0; // DoAction/DoInitAction payload
    // Export name for a character id, "" when not exported.
    [[nodiscard]] std::string exportName(std::uint16_t id) const;
};

// Parses one whole UFG GFx chunk (header included, as extracted
// from UI.big). Bounds-checked; malformed input yields
// success=false with an error, never a crash.
Movie parseGfxChunk(const std::uint8_t* chunk, std::size_t size);

// Inflates and parses a bare CFX payload (zlib stream at the
// start of `data`). Exposed for host tests with synthetic data.
Movie parseCfxPayload(const std::uint8_t* data, std::size_t size);

} // namespace sdie::gfx

extern "C" {
// Swift bridge summary (full data stays in C++ until the GFx
// chunk extraction is wired in GameDataImport): parses the
// chunk and writes [exports, fonts, glyphs, editTexts,
// placements, sprites] into out (6 ints). 1 on success.
int sdie_gfx_movie_summary(const std::uint8_t* chunk, std::size_t size,
                           int* out);
}
