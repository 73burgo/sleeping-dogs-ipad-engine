// GfxMovie parser (see header). SWF tag formats are from the
// public SWF specification; CFX container offsets were verified
// against the user's UI.big movies (Teil C probe).

#include "sdie/GfxMovie.hpp"

#include <algorithm>
#include <cstring>
#include <zlib.h>

namespace sdie::gfx {
namespace {

std::uint16_t u16(const std::uint8_t* p) {
    return static_cast<std::uint16_t>(p[0] | (p[1] << 8));
}
std::uint32_t u32(const std::uint8_t* p) {
    return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) |
           (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
}
std::int16_t i16(const std::uint8_t* p) {
    return static_cast<std::int16_t>(u16(p));
}

struct BitReader {
    const std::uint8_t* data;
    std::size_t size;
    std::size_t bitPos = 0;
    bool ok = true;

    std::uint32_t bits(int count) {
        std::uint32_t value = 0;
        for (int i = 0; i < count; ++i) {
            const std::size_t byte = bitPos / 8;
            if (byte >= size) {
                ok = false;
                return 0;
            }
            const int shift = 7 - static_cast<int>(bitPos % 8);
            value = (value << 1) |
                    static_cast<std::uint32_t>((data[byte] >> shift) & 1);
            ++bitPos;
        }
        return value;
    }
    std::int32_t signedBits(int count) {
        if (count == 0) return 0;
        const std::uint32_t raw = bits(count);
        const std::uint32_t sign = 1U << (count - 1);
        return static_cast<std::int32_t>(raw ^ sign) -
               static_cast<std::int32_t>(sign);
    }
    void align() { bitPos = (bitPos + 7) / 8 * 8; }
    [[nodiscard]] std::size_t bytePos() const { return bitPos / 8; }
};

// RECT: 5-bit field width, then xmin/xmax/ymin/ymax signed.
bool readRect(BitReader& reader, float out[4]) {
    const int width = static_cast<int>(reader.bits(5));
    if (width > 31) return false;
    const std::int32_t xmin = reader.signedBits(width);
    const std::int32_t xmax = reader.signedBits(width);
    const std::int32_t ymin = reader.signedBits(width);
    const std::int32_t ymax = reader.signedBits(width);
    reader.align();
    if (!reader.ok) return false;
    out[0] = static_cast<float>(xmin);
    out[1] = static_cast<float>(ymin);
    out[2] = static_cast<float>(xmax);
    out[3] = static_cast<float>(ymax);
    return true;
}

std::string readCString(const std::uint8_t* data, std::size_t size,
                        std::size_t& pos) {
    std::string out;
    while (pos < size && data[pos] != 0) {
        out += static_cast<char>(data[pos++]);
    }
    if (pos < size) ++pos; // skip NUL
    return out;
}

// Shape records (glyph outline): fill/line bit counts, then
// edge/style records until the end record. Coordinates are
// cumulative; Move/Line/Curve edges are emitted in font units.
void parseGlyphShape(const std::uint8_t* data, std::size_t size,
                     Glyph& glyph) {
    if (size < 1) return;
    BitReader reader{data, size, 0, true};
    const int fillBits = static_cast<int>(reader.bits(4));
    const int lineBits = static_cast<int>(reader.bits(4));
    float x = 0.0F;
    float y = 0.0F;
    // Hard cap so corrupt data cannot loop forever.
    for (int guard = 0; guard < 100000 && reader.ok; ++guard) {
        const std::uint32_t typeFlag = reader.bits(1);
        if (!reader.ok) break;
        if (typeFlag == 0) {
            const std::uint32_t flags = reader.bits(5);
            if (flags == 0) break; // end record
            if ((flags & 0x01U) != 0) { // move
                const int moveBits = static_cast<int>(reader.bits(5));
                x = static_cast<float>(reader.signedBits(moveBits));
                y = static_cast<float>(reader.signedBits(moveBits));
                glyph.edges.push_back(
                    {GlyphEdge::Kind::Move, x, y, 0.0F, 0.0F});
            }
            if ((flags & 0x02U) != 0) reader.bits(fillBits); // fill0
            if ((flags & 0x04U) != 0) reader.bits(fillBits); // fill1
            if ((flags & 0x08U) != 0) reader.bits(lineBits); // line
            if ((flags & 0x10U) != 0) {
                // New styles inside a glyph are not expected;
                // bail out rather than misparse.
                break;
            }
        } else {
            const std::uint32_t straight = reader.bits(1);
            const int numBits = static_cast<int>(reader.bits(4)) + 2;
            if (straight != 0) {
                const std::uint32_t general = reader.bits(1);
                float dx = 0.0F;
                float dy = 0.0F;
                if (general != 0) {
                    dx = static_cast<float>(reader.signedBits(numBits));
                    dy = static_cast<float>(reader.signedBits(numBits));
                } else if (reader.bits(1) != 0) { // vertical
                    dy = static_cast<float>(reader.signedBits(numBits));
                } else {
                    dx = static_cast<float>(reader.signedBits(numBits));
                }
                x += dx;
                y += dy;
                glyph.edges.push_back(
                    {GlyphEdge::Kind::Line, x, y, 0.0F, 0.0F});
            } else {
                const float cx = x + static_cast<float>(
                                         reader.signedBits(numBits));
                const float cy = y + static_cast<float>(
                                         reader.signedBits(numBits));
                x = cx + static_cast<float>(reader.signedBits(numBits));
                y = cy + static_cast<float>(reader.signedBits(numBits));
                glyph.edges.push_back(
                    {GlyphEdge::Kind::Curve, x, y, cx, cy});
            }
        }
    }
}

bool parseDefineFont3(const std::uint8_t* data, std::size_t size,
                      Font& font) {
    if (size < 6) return false;
    font.characterId = u16(data);
    const std::uint8_t flags = data[2];
    const bool hasLayout = (flags & 0x80U) != 0;
    const bool wideOffsets = (flags & 0x08U) != 0;
    const bool wideCodes = (flags & 0x04U) != 0;
    font.italic = (flags & 0x02U) != 0;
    font.bold = (flags & 0x01U) != 0;
    std::size_t pos = 4; // id, flags, language
    const std::size_t nameLength = data[pos++];
    if (pos + nameLength + 2 > size) return false;
    font.name.assign(reinterpret_cast<const char*>(data + pos),
                     nameLength);
    pos += nameLength;
    const std::uint16_t glyphCount = u16(data + pos);
    pos += 2;
    const std::size_t offsetSize = wideOffsets ? 4 : 2;
    if (glyphCount == 0 ||
        pos + (glyphCount + 1) * offsetSize > size) {
        return false;
    }
    const std::size_t offsetTable = pos;
    const auto readOffset = [&](std::size_t index) -> std::size_t {
        const std::uint8_t* at = data + offsetTable + index * offsetSize;
        return wideOffsets ? u32(at) : u16(at);
    };
    // Offsets are relative to the offset table start; the last
    // entry points at the code table.
    const std::size_t codeTableAt = offsetTable + readOffset(glyphCount);
    if (codeTableAt >= size) return false;
    font.glyphs.resize(glyphCount);
    for (std::uint16_t i = 0; i < glyphCount; ++i) {
        const std::size_t glyphAt = offsetTable + readOffset(i);
        const std::size_t glyphEnd =
            i + 1 < glyphCount
                ? offsetTable + readOffset(i + 1)
                : codeTableAt;
        if (glyphAt > glyphEnd || glyphEnd > size) return false;
        parseGlyphShape(data + glyphAt, glyphEnd - glyphAt,
                        font.glyphs[i]);
        const std::size_t codeAt =
            codeTableAt + i * (wideCodes ? 2 : 1);
        if (codeAt + (wideCodes ? 2 : 1) > size) return false;
        font.glyphs[i].code =
            wideCodes ? u16(data + codeAt) : data[codeAt];
    }
    if (hasLayout) {
        std::size_t at = codeTableAt + glyphCount * (wideCodes ? 2 : 1);
        if (at + 6 + glyphCount * 2 <= size) {
            font.ascent = i16(data + at);
            font.descent = i16(data + at + 2);
            font.leading = i16(data + at + 4);
            at += 6;
            for (std::uint16_t i = 0; i < glyphCount; ++i) {
                font.glyphs[i].advance = i16(data + at + i * 2);
            }
        }
    }
    return true;
}

bool parseEditText(const std::uint8_t* data, std::size_t size,
                   EditText& text) {
    if (size < 4) return false;
    text.characterId = u16(data);
    BitReader reader{data + 2, size - 2, 0, true};
    if (!readRect(reader, text.bounds)) return false;
    std::size_t pos = 2 + reader.bytePos();
    if (pos + 2 > size) return false;
    // Flag bits are a MSB-first bit field in the two bytes
    // (verified on Hud text 249: bytes ED 33 = hasText, wordWrap,
    // multiline, readOnly, hasTextColor, hasFont, hasLayout,
    // noSelect, html, useOutlines), NOT a little-endian u16.
    const std::uint16_t flags = static_cast<std::uint16_t>(
        (data[pos] << 8) | data[pos + 1]);
    pos += 2;
    // DefineEditText flag bits (SWF spec, MSB first):
    // hasText, wordWrap, multiline, password, readOnly,
    // hasTextColor, hasMaxLength, hasFont, hasFontClass,
    // autoSize, hasLayout, noSelect, border, wasStatic, html,
    // useOutlines.
    const bool hasText = (flags & 0x8000U) != 0;
    const bool hasTextColor = (flags & 0x0400U) != 0;
    const bool hasMaxLength = (flags & 0x0200U) != 0;
    const bool hasFont = (flags & 0x0100U) != 0;
    const bool hasFontClass = (flags & 0x0080U) != 0;
    const bool hasLayout = (flags & 0x0020U) != 0;
    if (hasFont) {
        if (pos + 4 > size) return false;
        text.fontId = u16(data + pos);
        text.fontHeight = u16(data + pos + 2);
        pos += 4;
    }
    if (hasFontClass) {
        (void)readCString(data, size, pos); // font class name
    }
    if (hasTextColor) pos += 4;
    if (hasMaxLength) pos += 2;
    if (hasLayout) pos += 1 + 2 + 2 + 2 + 2;
    if (pos > size) return false;
    text.variableName = readCString(data, size, pos);
    if (hasText) {
        text.initialText = readCString(data, size, pos);
    }
    return true;
}

// SWF MATRIX at data[pos..]: scale / rotate-skew / translate,
// byte-aligned afterwards. Advances pos past it.
bool parseMatrix(const std::uint8_t* data, std::size_t size,
                 std::size_t& pos, Placement& placement) {
    if (pos >= size) return false;
    BitReader reader{data + pos, size - pos, 0, true};
    if (reader.bits(1) != 0) { // has scale
        const int scaleBits = static_cast<int>(reader.bits(5));
        placement.scaleX = static_cast<float>(
            reader.signedBits(scaleBits)) / 65536.0F;
        placement.scaleY = static_cast<float>(
            reader.signedBits(scaleBits)) / 65536.0F;
    }
    if (reader.bits(1) != 0) { // has rotate/skew
        const int rotateBits = static_cast<int>(reader.bits(5));
        reader.signedBits(rotateBits);
        reader.signedBits(rotateBits);
    }
    const int translateBits = static_cast<int>(reader.bits(5));
    placement.translateX =
        static_cast<float>(reader.signedBits(translateBits));
    placement.translateY =
        static_cast<float>(reader.signedBits(translateBits));
    if (!reader.ok) return false;
    pos += (reader.bitPos + 7) / 8;
    return pos <= size;
}

// CXFORMWITHALPHA at data[pos..] (skipped, byte-aligned after).
bool skipColorTransform(const std::uint8_t* data, std::size_t size,
                        std::size_t& pos) {
    if (pos >= size) return false;
    BitReader reader{data + pos, size - pos, 0, true};
    const bool hasAdd = reader.bits(1) != 0;
    const bool hasMult = reader.bits(1) != 0;
    const int count = static_cast<int>(reader.bits(4));
    const int terms = (hasAdd ? 4 : 0) + (hasMult ? 4 : 0);
    for (int i = 0; i < terms; ++i) reader.signedBits(count);
    if (!reader.ok) return false;
    pos += (reader.bitPos + 7) / 8;
    return pos <= size;
}

bool parsePlaceObject2(const std::uint8_t* data, std::size_t size,
                       Placement& placement) {
    if (size < 3) return false;
    const std::uint8_t flags = data[0];
    placement.depth = u16(data + 1);
    std::size_t pos = 3;
    if ((flags & 0x02U) != 0) { // has character
        if (pos + 2 > size) return false;
        placement.characterId = u16(data + pos);
        pos += 2;
    }
    if ((flags & 0x04U) != 0 && // has matrix
        !parseMatrix(data, size, pos, placement)) {
        return false;
    }
    if ((flags & 0x08U) != 0 && // color transform with alpha
        !skipColorTransform(data, size, pos)) {
        return false;
    }
    if ((flags & 0x10U) != 0) pos += 2; // ratio
    if (pos > size) return false;
    if ((flags & 0x20U) != 0) { // instance name
        placement.name = readCString(data, size, pos);
    }
    return pos <= size;
}

// PlaceObject3 (tag 70; 1,361 in the real movies, 1,324 of
// them inside sprites). Two flag bytes, then depth, optional
// class name, character, matrix, color transform, ratio and
// instance name; clip depth / filters / blend mode / cache /
// visible / background / clip actions follow the name and are
// not needed for layout, so parsing stops there.
bool parsePlaceObject3(const std::uint8_t* data, std::size_t size,
                       Placement& placement) {
    if (size < 4) return false;
    const std::uint8_t flags = data[0];
    const std::uint8_t flags2 = data[1];
    placement.depth = u16(data + 2);
    placement.placeObject3 = true;
    std::size_t pos = 4;
    const bool hasCharacter = (flags & 0x02U) != 0;
    const bool hasClassName = (flags2 & 0x08U) != 0;
    const bool hasImage = (flags2 & 0x10U) != 0;
    if (hasClassName || (hasImage && hasCharacter)) {
        (void)readCString(data, size, pos); // class name
        if (pos > size) return false;
    }
    if (hasCharacter) {
        if (pos + 2 > size) return false;
        placement.characterId = u16(data + pos);
        pos += 2;
    }
    if ((flags & 0x04U) != 0 &&
        !parseMatrix(data, size, pos, placement)) {
        return false;
    }
    if ((flags & 0x08U) != 0 &&
        !skipColorTransform(data, size, pos)) {
        return false;
    }
    if ((flags & 0x10U) != 0) pos += 2; // ratio
    if (pos > size) return false;
    if ((flags & 0x20U) != 0) { // instance name
        placement.name = readCString(data, size, pos);
    }
    return pos <= size;
}

bool inflate(const std::uint8_t* data, std::size_t size,
             std::vector<std::uint8_t>& out) {
    z_stream stream{};
    stream.next_in = const_cast<Bytef*>(data);
    stream.avail_in = static_cast<uInt>(size);
    if (inflateInit(&stream) != Z_OK) return false;
    std::uint8_t buffer[65536];
    int result = Z_OK;
    while (result == Z_OK) {
        stream.next_out = buffer;
        stream.avail_out = sizeof(buffer);
        result = inflate(&stream, Z_NO_FLUSH);
        const std::size_t produced = sizeof(buffer) - stream.avail_out;
        out.insert(out.end(), buffer, buffer + produced);
        if (out.size() > 64U * 1024U * 1024U) {
            inflateEnd(&stream);
            return false;
        }
    }
    inflateEnd(&stream);
    return result == Z_STREAM_END;
}

// One timeline's tag stream. spriteId 0 = root; DefineSprite
// bodies recurse with their character id so nested placements
// (96% of the real layout) are kept with their parent.
// Returns false on a structural error (tag overrun / missing
// End); `error` then says why. Depth-capped: corrupt nesting
// must not blow the stack.
bool parseTags(const std::uint8_t* data, std::size_t size,
               std::size_t pos, std::uint16_t spriteId, int depth,
               Movie& movie, std::string& error) {
    if (depth > 16) {
        error = "sprite nesting too deep";
        return false;
    }
    int frame = 0;
    while (pos + 2 <= size) {
        const std::uint16_t header = u16(data + pos);
        pos += 2;
        const std::uint16_t type = header >> 6;
        std::size_t length = header & 0x3FU;
        if (length == 0x3FU) {
            if (pos + 4 > size) {
                error = "truncated tag length";
                return false;
            }
            length = u32(data + pos);
            pos += 4;
        }
        if (pos + length > size) {
            error = "tag overruns movie";
            return false;
        }
        const std::uint8_t* body = data + pos;
        switch (type) {
        case 0: // End
            return true;
        case 1: // ShowFrame
            ++frame;
            break;
        case 12: // DoAction
        case 59: // DoInitAction
            movie.actionScriptBytes += length;
            break;
        case 26:   // PlaceObject2
        case 70: { // PlaceObject3
            Placement placement;
            placement.frame = frame;
            placement.spriteId = spriteId;
            const bool ok = type == 26
                ? parsePlaceObject2(body, length, placement)
                : parsePlaceObject3(body, length, placement);
            if (ok) {
                if (spriteId == 0) ++movie.rootPlacementCount;
                movie.placements.push_back(std::move(placement));
            }
            break;
        }
        case 28: // RemoveObject2
            if (length >= 2) {
                movie.removals.push_back(
                    {u16(body), spriteId, frame});
            }
            break;
        case 37: { // DefineEditText
            EditText text;
            if (parseEditText(body, length, text)) {
                movie.editTexts.push_back(std::move(text));
            }
            break;
        }
        case 39: { // DefineSprite: id, frame count, tag stream
            ++movie.spriteCount;
            if (length >= 4) {
                const std::uint16_t spriteCharacterId = u16(body);
                if (!parseTags(body, length, 4, spriteCharacterId,
                               depth + 1, movie, error)) {
                    return false;
                }
            }
            break;
        }
        case 56:   // ExportAssets
        case 76: { // SymbolClass
            if (length >= 2) {
                const std::uint16_t count = u16(body);
                std::size_t at = 2;
                for (std::uint16_t i = 0; i < count && at + 2 <= length;
                     ++i) {
                    Export entry;
                    entry.characterId = u16(body + at);
                    at += 2;
                    entry.name = readCString(body, length, at);
                    // Unterminated last name (at ran past the
                    // body) is corrupt, not an export.
                    if (!entry.name.empty() && at <= length) {
                        movie.exports.push_back(std::move(entry));
                    }
                }
            }
            break;
        }
        case 75: { // DefineFont3
            Font font;
            if (parseDefineFont3(body, length, font)) {
                movie.fonts.push_back(std::move(font));
            }
            break;
        }
        case 1000: // GFx custom (counted, not executed)
        case 1009:
            movie.gfxCustomTagBytes += length;
            break;
        default:
            break; // shapes, bitmaps, ...
        }
        pos += length;
    }
    // All 88 real movies end with an End tag; a stream that
    // just runs out is truncated and must not report success
    // with a silently partial layout.
    error = "missing End tag (truncated movie)";
    return false;
}

Movie parseTagStream(const std::uint8_t* data, std::size_t size) {
    Movie movie;
    BitReader reader{data, size, 0, true};
    float stage[4] = {0, 0, 0, 0};
    if (!readRect(reader, stage)) {
        movie.error = "bad stage rect";
        return movie;
    }
    movie.stageWidth = stage[2] - stage[0];
    movie.stageHeight = stage[3] - stage[1];
    if (!(movie.stageWidth > 0.0F) || !(movie.stageHeight > 0.0F)) {
        movie.error = "empty stage rect";
        return movie;
    }
    std::size_t pos = reader.bytePos();
    if (pos + 4 > size) {
        movie.error = "truncated header";
        return movie;
    }
    movie.frameRate = static_cast<float>(u16(data + pos)) / 256.0F;
    movie.frameCount = u16(data + pos + 2);
    pos += 4;
    std::string error;
    if (!parseTags(data, size, pos, 0, 0, movie, error)) {
        movie.error = error;
        return movie;
    }
    movie.success = true;
    return movie;
}

} // namespace

const Glyph* Font::glyphFor(std::uint16_t code) const {
    for (const Glyph& glyph : glyphs) {
        if (glyph.code == code) return &glyph;
    }
    return nullptr;
}

std::string Movie::exportName(std::uint16_t id) const {
    for (const Export& entry : exports) {
        if (entry.characterId == id) return entry.name;
    }
    return {};
}

Movie parseCfxPayload(const std::uint8_t* data, std::size_t size) {
    Movie movie;
    if (data == nullptr || size < 2) {
        movie.error = "empty CFX payload";
        return movie;
    }
    std::vector<std::uint8_t> inflated;
    if (!inflate(data, size, inflated)) {
        movie.error = "CFX zlib inflate failed";
        return movie;
    }
    return parseTagStream(inflated.data(), inflated.size());
}

Movie parseGfxChunk(const std::uint8_t* chunk, std::size_t size) {
    Movie movie;
    if (chunk == nullptr || size < 96) {
        movie.error = "GFx chunk too small";
        return movie;
    }
    // Verified layout: "CFX" at +88, zlib stream at +96.
    if (std::memcmp(chunk + 88, "CFX", 3) == 0) {
        return parseCfxPayload(chunk + 96, size - 96);
    }
    // Fallback: scan the header area for a zlib stream start.
    const std::size_t scan = std::min<std::size_t>(size - 2, 512);
    for (std::size_t i = 0; i < scan; ++i) {
        if (chunk[i] == 0x78 &&
            (chunk[i + 1] == 0x01 || chunk[i + 1] == 0x9C ||
             chunk[i + 1] == 0xDA)) {
            Movie parsed = parseCfxPayload(chunk + i, size - i);
            if (parsed.success) return parsed;
        }
    }
    movie.error = "no CFX/zlib payload found in chunk";
    return movie;
}

} // namespace sdie::gfx

extern "C" int sdie_gfx_movie_summary(const std::uint8_t* chunk,
                                      std::size_t size, int* out) {
    if (out == nullptr) return 0;
    const sdie::gfx::Movie movie = sdie::gfx::parseGfxChunk(chunk, size);
    if (!movie.success) return 0;
    std::size_t glyphs = 0;
    for (const sdie::gfx::Font& font : movie.fonts) {
        glyphs += font.glyphs.size();
    }
    out[0] = static_cast<int>(movie.exports.size());
    out[1] = static_cast<int>(movie.fonts.size());
    out[2] = static_cast<int>(glyphs);
    out[3] = static_cast<int>(movie.editTexts.size());
    out[4] = static_cast<int>(movie.placements.size());
    out[5] = static_cast<int>(movie.spriteCount);
    return 1;
}
