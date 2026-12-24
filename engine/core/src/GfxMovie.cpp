// GfxMovie translator (see header). SWF tag formats are from
// the public SWF specification; CFX container offsets and the
// GFx tag-1009 external-image layout were verified against
// all 88 movies in the user's UI.big (24.12.2026 probes).

#include "sdie/GfxMovie.hpp"

#include <algorithm>
#include <cmath>
#include <map>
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
// byte-aligned afterwards. Advances pos past it. Full a/b/c/d
// are kept: dropping rotate/skew (the old parser did) loses
// every rotated minimap arrow / needle in the original HUD.
bool parseMatrix(const std::uint8_t* data, std::size_t size,
                 std::size_t& pos, Matrix& matrix) {
    if (pos >= size) return false;
    BitReader reader{data + pos, size - pos, 0, true};
    matrix = Matrix{};
    if (reader.bits(1) != 0) { // has scale
        const int scaleBits = static_cast<int>(reader.bits(5));
        matrix.a = static_cast<float>(reader.signedBits(scaleBits)) /
                   65536.0F;
        matrix.d = static_cast<float>(reader.signedBits(scaleBits)) /
                   65536.0F;
    }
    if (reader.bits(1) != 0) { // has rotate/skew
        const int rotateBits = static_cast<int>(reader.bits(5));
        matrix.b = static_cast<float>(reader.signedBits(rotateBits)) /
                   65536.0F;
        matrix.c = static_cast<float>(reader.signedBits(rotateBits)) /
                   65536.0F;
    }
    const int translateBits = static_cast<int>(reader.bits(5));
    matrix.tx = static_cast<float>(reader.signedBits(translateBits));
    matrix.ty = static_cast<float>(reader.signedBits(translateBits));
    if (!reader.ok) return false;
    pos += (reader.bitPos + 7) / 8;
    return pos <= size;
}

void syncPlacementMatrix(Placement& placement) {
    placement.translateX = placement.matrix.tx;
    placement.translateY = placement.matrix.ty;
    placement.scaleX = placement.matrix.a;
    placement.scaleY = placement.matrix.d;
}

// CXFORMWITHALPHA at data[pos..], byte-aligned afterwards.
// Alpha fades (MainMenu black-solid, HUD flashers) live here;
// skipping it made every fade a hard cut.
bool parseColorTransform(const std::uint8_t* data, std::size_t size,
                         std::size_t& pos,
                         ColorTransform& transform) {
    if (pos >= size) return false;
    BitReader reader{data + pos, size - pos, 0, true};
    const bool hasAdd = reader.bits(1) != 0;
    const bool hasMult = reader.bits(1) != 0;
    const int count = static_cast<int>(reader.bits(4));
    transform = ColorTransform{};
    if (hasMult) {
        for (float& mult : transform.mult) {
            mult = static_cast<float>(reader.signedBits(count)) /
                   256.0F;
        }
    }
    if (hasAdd) {
        for (float& add : transform.add) {
            add = static_cast<float>(reader.signedBits(count));
        }
    }
    if (!reader.ok) return false;
    pos += (reader.bitPos + 7) / 8;
    return pos <= size;
}

// FILTERLIST (PlaceObject3): count byte, then id + parameters
// per filter (SWF spec sizes). Parameters are skipped, not
// applied; the count is recorded so nothing is silently lost.
bool skipFilterList(const std::uint8_t* data, std::size_t size,
                    std::size_t& pos, std::uint8_t& count) {
    if (pos >= size) return false;
    count = data[pos++];
    for (int i = 0; i < count; ++i) {
        if (pos >= size) return false;
        const std::uint8_t id = data[pos++];
        std::size_t bytes = 0;
        switch (id) {
        case 0: bytes = 23; break; // drop shadow
        case 1: bytes = 9; break;  // blur
        case 2: bytes = 15; break; // glow
        case 3: bytes = 27; break; // bevel
        case 5: {                  // convolution
            if (pos + 2 > size) return false;
            bytes = 2U + static_cast<std::size_t>(data[pos]) *
                             data[pos + 1] * 4U + 13U;
            break;
        }
        case 6: bytes = 80; break; // colour matrix (20 floats)
        case 4:                    // gradient glow
        case 7: {                  // gradient bevel
            if (pos >= size) return false;
            bytes = 1U + static_cast<std::size_t>(data[pos]) * 5U + 11U;
            break;
        }
        default: return false;
        }
        pos += bytes;
        if (pos > size) return false;
    }
    return true;
}

// Shared PlaceObject2/3 tail after flags+depth(+className):
// character, matrix, colour transform, ratio, name, then for
// PO2 clip depth; PO3 adds filters/blend/cache/visible/
// background. Clip actions (flag 0x80) are ActionScript and
// stay unexecuted; their presence does not block layout.
bool parsePlacementTail(const std::uint8_t* data, std::size_t size,
                        std::size_t& pos, std::uint8_t flags,
                        std::uint8_t flags2, bool isPlaceObject3,
                        Placement& placement) {
    placement.move = (flags & 0x01U) != 0;
    placement.hasCharacter = (flags & 0x02U) != 0;
    if (placement.hasCharacter) {
        if (pos + 2 > size) return false;
        placement.characterId = u16(data + pos);
        pos += 2;
    }
    placement.hasMatrix = (flags & 0x04U) != 0;
    if (placement.hasMatrix) {
        if (!parseMatrix(data, size, pos, placement.matrix)) {
            return false;
        }
        syncPlacementMatrix(placement);
    }
    placement.hasColorTransform = (flags & 0x08U) != 0;
    if (placement.hasColorTransform &&
        !parseColorTransform(data, size, pos,
                             placement.colorTransform)) {
        return false;
    }
    placement.hasRatio = (flags & 0x10U) != 0;
    if (placement.hasRatio) {
        if (pos + 2 > size) return false;
        placement.ratio = u16(data + pos);
        pos += 2;
    }
    placement.hasName = (flags & 0x20U) != 0;
    if (placement.hasName) {
        placement.name = readCString(data, size, pos);
        if (pos > size) return false;
    }
    placement.hasClipDepth = (flags & 0x40U) != 0;
    if (placement.hasClipDepth) {
        if (pos + 2 > size) return false;
        placement.clipDepth = u16(data + pos);
        pos += 2;
    }
    if (isPlaceObject3) {
        if ((flags2 & 0x01U) != 0 &&
            !skipFilterList(data, size, pos,
                            placement.filterCount)) {
            return false;
        }
        placement.hasBlendMode = (flags2 & 0x02U) != 0;
        if (placement.hasBlendMode) {
            if (pos >= size) return false;
            placement.blendMode = data[pos++];
        }
        placement.hasCacheAsBitmap = (flags2 & 0x04U) != 0;
        if (placement.hasCacheAsBitmap) {
            if (pos >= size) return false;
            placement.cacheAsBitmap = data[pos++] != 0;
        }
        placement.hasVisible = (flags2 & 0x20U) != 0;
        if (placement.hasVisible) {
            if (pos >= size) return false;
            placement.visible = data[pos++] != 0;
        }
        if ((flags2 & 0x40U) != 0) pos += 4; // background RGBA
        if (pos > size) return false;
    }
    return pos <= size;
}

bool parsePlaceObject2(const std::uint8_t* data, std::size_t size,
                       Placement& placement) {
    if (size < 3) return false;
    placement.depth = u16(data + 1);
    std::size_t pos = 3;
    return parsePlacementTail(data, size, pos, data[0], 0, false,
                              placement);
}

// PlaceObject3 (tag 70; 1,361 in the real movies, 935 of them
// carrying a filter list, 421 a blend mode). Two flag bytes,
// then depth, optional class name, then the shared tail.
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
        placement.className = readCString(data, size, pos);
        if (pos > size) return false;
    }
    return parsePlacementTail(data, size, pos, flags, flags2, true,
                              placement);
}

// ---- Shapes (DefineShape/2/3/4) ----
// Fill/line style arrays + edge records. Bitmap fills carry
// the external-image character id, which is how a shape quad
// in Hud resolves to e.g. Icon_Heat in UI.big.

bool readColor(const std::uint8_t* data, std::size_t size,
               std::size_t& pos, bool rgba, std::uint8_t out[4]) {
    const std::size_t bytes = rgba ? 4 : 3;
    if (pos + bytes > size) return false;
    out[0] = data[pos];
    out[1] = data[pos + 1];
    out[2] = data[pos + 2];
    out[3] = rgba ? data[pos + 3] : 255;
    pos += bytes;
    return true;
}

bool parseFillStyle(const std::uint8_t* data, std::size_t size,
                    std::size_t& pos, bool rgba, FillStyle& fill) {
    if (pos >= size) return false;
    fill.type = data[pos++];
    if (fill.type == 0x00) { // solid
        return readColor(data, size, pos, rgba, fill.rgba);
    }
    if (fill.type == 0x10 || fill.type == 0x12 ||
        fill.type == 0x13) { // gradients
        if (!parseMatrix(data, size, pos, fill.bitmapMatrix)) {
            return false;
        }
        if (pos >= size) return false;
        const int stops = data[pos++] & 0x0F;
        for (int i = 0; i < stops; ++i) {
            if (pos >= size) return false;
            FillStyle::GradientStop stop;
            stop.ratio = data[pos++];
            if (!readColor(data, size, pos, rgba, stop.rgba)) {
                return false;
            }
            fill.gradientStops.push_back(stop);
        }
        if (fill.type == 0x13) { // focal point, 8.8 fixed
            if (pos + 2 > size) return false;
            fill.focalPoint =
                static_cast<float>(i16(data + pos)) / 256.0F;
            pos += 2;
        }
        return true;
    }
    if (fill.type >= 0x40 && fill.type <= 0x43) { // bitmap
        if (pos + 2 > size) return false;
        fill.bitmapId = u16(data + pos);
        pos += 2;
        return parseMatrix(data, size, pos, fill.bitmapMatrix);
    }
    return false;
}

bool parseFillStyleArray(const std::uint8_t* data, std::size_t size,
                         std::size_t& pos, bool rgba,
                         bool extended,
                         std::vector<FillStyle>& fills) {
    if (pos >= size) return false;
    std::size_t count = data[pos++];
    if (count == 0xFF && extended) {
        if (pos + 2 > size) return false;
        count = u16(data + pos);
        pos += 2;
    }
    fills.clear();
    for (std::size_t i = 0; i < count; ++i) {
        FillStyle fill;
        if (!parseFillStyle(data, size, pos, rgba, fill)) {
            return false;
        }
        fills.push_back(std::move(fill));
    }
    return true;
}

bool parseLineStyleArray(const std::uint8_t* data, std::size_t size,
                         std::size_t& pos, int tagType,
                         std::vector<LineStyle>& lines) {
    if (pos >= size) return false;
    std::size_t count = data[pos++];
    if (count == 0xFF && tagType != 2) {
        if (pos + 2 > size) return false;
        count = u16(data + pos);
        pos += 2;
    }
    const bool rgba = tagType == 32 || tagType == 83;
    lines.clear();
    for (std::size_t i = 0; i < count; ++i) {
        if (pos + 2 > size) return false;
        LineStyle line;
        line.width = u16(data + pos);
        pos += 2;
        if (tagType == 83) { // LineStyle2
            if (pos + 2 > size) return false;
            const std::uint16_t flags = static_cast<std::uint16_t>(
                (data[pos] << 8) | data[pos + 1]);
            pos += 2;
            // MSB-first bit field: startCap[15:14],
            // join[13:12], hasFill[11], noHScale, noVScale,
            // pixelHinting, reserved, noClose, endCap.
            const int join = (flags >> 12) & 0x03;
            if (join == 2) pos += 2; // miter limit
            line.hasFill = (flags & 0x0800U) != 0;
            if (line.hasFill) {
                if (!parseFillStyle(data, size, pos, true,
                                    line.fill)) {
                    return false;
                }
            } else if (!readColor(data, size, pos, true,
                                  line.rgba)) {
                return false;
            }
        } else if (!readColor(data, size, pos, rgba, line.rgba)) {
            return false;
        }
        lines.push_back(std::move(line));
    }
    return true;
}

// SHAPEWITHSTYLE body shared by all shape tags and by
// new-style records inside the edge stream.
bool parseShapeRecords(const std::uint8_t* data, std::size_t size,
                       std::size_t pos, int tagType, Shape& shape) {
    const bool rgba = tagType == 32 || tagType == 83;
    if (!parseFillStyleArray(data, size, pos, rgba, tagType != 2,
                             shape.fillStyles) ||
        !parseLineStyleArray(data, size, pos, tagType,
                             shape.lineStyles)) {
        return false;
    }
    if (pos >= size) return false;
    BitReader reader{data + pos, size - pos, 0, true};
    int fillBits = static_cast<int>(reader.bits(4));
    int lineBits = static_cast<int>(reader.bits(4));
    float x = 0.0F;
    float y = 0.0F;
    std::uint16_t fill0 = 0;
    std::uint16_t fill1 = 0;
    std::uint16_t line = 0;
    for (int guard = 0; guard < 200000 && reader.ok; ++guard) {
        if (reader.bits(1) == 0) { // non-edge record
            const std::uint32_t flags = reader.bits(5);
            if (flags == 0) return reader.ok; // end record
            if ((flags & 0x01U) != 0) {       // move
                const int moveBits =
                    static_cast<int>(reader.bits(5));
                x = static_cast<float>(reader.signedBits(moveBits));
                y = static_cast<float>(reader.signedBits(moveBits));
                ShapeEdge edge;
                edge.kind = ShapeEdge::Kind::Move;
                edge.x = x;
                edge.y = y;
                edge.fillStyle0 = fill0;
                edge.fillStyle1 = fill1;
                edge.lineStyle = line;
                shape.edges.push_back(edge);
            }
            if ((flags & 0x02U) != 0) {
                fill0 = static_cast<std::uint16_t>(
                    reader.bits(fillBits));
            }
            if ((flags & 0x04U) != 0) {
                fill1 = static_cast<std::uint16_t>(
                    reader.bits(fillBits));
            }
            if ((flags & 0x08U) != 0) {
                line = static_cast<std::uint16_t>(
                    reader.bits(lineBits));
            }
            if ((flags & 0x10U) != 0) { // new styles
                if (tagType == 2) return false;
                reader.align();
                std::size_t at = pos + reader.bytePos();
                std::vector<FillStyle> fills;
                std::vector<LineStyle> lines;
                if (!parseFillStyleArray(data, size, at, rgba, true,
                                         fills) ||
                    !parseLineStyleArray(data, size, at, tagType,
                                         lines) ||
                    at >= size) {
                    return false;
                }
                // Style indices after a new-styles record are
                // offset past the previous styles (SWF spec).
                shape.fillStyles.insert(shape.fillStyles.end(),
                                        fills.begin(), fills.end());
                shape.lineStyles.insert(shape.lineStyles.end(),
                                        lines.begin(), lines.end());
                reader = BitReader{data + at, size - at, 0, true};
                pos = at;
                fillBits = static_cast<int>(reader.bits(4));
                lineBits = static_cast<int>(reader.bits(4));
            }
            // Reflect style selection on the move just emitted.
            if ((flags & 0x01U) != 0 && !shape.edges.empty()) {
                shape.edges.back().fillStyle0 = fill0;
                shape.edges.back().fillStyle1 = fill1;
                shape.edges.back().lineStyle = line;
            }
        } else { // edge record
            const bool straight = reader.bits(1) != 0;
            const int numBits =
                static_cast<int>(reader.bits(4)) + 2;
            ShapeEdge edge;
            edge.fillStyle0 = fill0;
            edge.fillStyle1 = fill1;
            edge.lineStyle = line;
            if (straight) {
                float dx = 0.0F;
                float dy = 0.0F;
                if (reader.bits(1) != 0) { // general line
                    dx = static_cast<float>(
                        reader.signedBits(numBits));
                    dy = static_cast<float>(
                        reader.signedBits(numBits));
                } else if (reader.bits(1) != 0) { // vertical
                    dy = static_cast<float>(
                        reader.signedBits(numBits));
                } else { // horizontal
                    dx = static_cast<float>(
                        reader.signedBits(numBits));
                }
                x += dx;
                y += dy;
                edge.kind = ShapeEdge::Kind::Line;
                edge.x = x;
                edge.y = y;
            } else { // quadratic curve
                const float cx =
                    x + static_cast<float>(
                            reader.signedBits(numBits));
                const float cy =
                    y + static_cast<float>(
                            reader.signedBits(numBits));
                x = cx + static_cast<float>(
                             reader.signedBits(numBits));
                y = cy + static_cast<float>(
                             reader.signedBits(numBits));
                edge.kind = ShapeEdge::Kind::Curve;
                edge.x = x;
                edge.y = y;
                edge.controlX = cx;
                edge.controlY = cy;
            }
            shape.edges.push_back(edge);
        }
    }
    return false; // guard hit or bit overrun: not a clean shape
}

bool parseShape(const std::uint8_t* data, std::size_t size,
                int tagType, Shape& shape) {
    if (size < 2) return false;
    shape.characterId = u16(data);
    shape.tagType = tagType;
    BitReader reader{data + 2, size - 2, 0, true};
    if (!readRect(reader, shape.bounds)) return false;
    std::size_t pos = 2 + reader.bytePos();
    if (tagType == 83) { // edge bounds + flags byte
        float edgeBounds[4] = {0, 0, 0, 0};
        BitReader edgeReader{data + pos, size - pos, 0, true};
        if (!readRect(edgeReader, edgeBounds)) return false;
        pos += edgeReader.bytePos() + 1; // + flags
        if (pos > size) return false;
    }
    return parseShapeRecords(data, size, pos, tagType, shape);
}

// GFx tag 1009 DefineExternalImage (verified 3463/3463).
bool parseExternalImage(const std::uint8_t* data, std::size_t size,
                        ExternalImage& image) {
    if (size < 12) return false;
    image.characterId = static_cast<std::uint16_t>(u32(data));
    image.format = u16(data + 4);
    image.width = u16(data + 6);
    image.height = u16(data + 8);
    std::size_t pos = 10;
    const std::size_t nameLength = data[pos++];
    if (pos + nameLength + 1 > size) return false;
    image.name.assign(reinterpret_cast<const char*>(data + pos),
                      nameLength);
    pos += nameLength;
    const std::size_t fileLength = data[pos++];
    if (pos + fileLength > size) return false;
    image.file.assign(reinterpret_cast<const char*>(data + pos),
                      fileLength);
    // 5 of 3,463 real tags carry an empty name with the file
    // name present; keep them, the file is the identity.
    return !image.name.empty() || !image.file.empty();
}

// ImportAssets2 (tag 71): URL, two reserved u16, count, then
// (character id, name) pairs. Hud alone imports 6 sprites and
// 3 fonts this way; without them the HUD has holes.
void parseImports(const std::uint8_t* data, std::size_t size,
                  Movie& movie) {
    std::size_t pos = 0;
    const std::string url = readCString(data, size, pos);
    // GFx variant of ImportAssets2 (verified on all 145 real
    // tags): one reserved u16 (=1), then the count u16. The
    // second reserved u16 from the SWF spec is not present;
    // reading it shifted every character id by one field and
    // left Hud's RaceHud/CombatMeter imports unresolved.
    if (pos + 4 > size) return;
    pos += 2; // reserved
    const std::uint16_t count = u16(data + pos);
    pos += 2;
    for (std::uint16_t i = 0; i < count && pos + 2 <= size; ++i) {
        Import import;
        import.url = url;
        import.characterId = u16(data + pos);
        pos += 2;
        import.name = readCString(data, size, pos);
        if (!import.name.empty() && pos <= size) {
            movie.imports.push_back(std::move(import));
        }
    }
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
                placement.sequence =
                    movie.placements.size() + movie.removals.size();
                if (spriteId == 0) ++movie.rootPlacementCount;
                movie.placements.push_back(std::move(placement));
            }
            break;
        }
        case 28: // RemoveObject2
            if (length >= 2) {
                Removal removal;
                removal.depth = u16(body);
                removal.spriteId = spriteId;
                removal.frame = frame;
                removal.sequence =
                    movie.placements.size() + movie.removals.size();
                movie.removals.push_back(removal);
            }
            break;
        case 2:   // DefineShape
        case 22:  // DefineShape2
        case 32:  // DefineShape3
        case 83: { // DefineShape4
            Shape shape;
            if (parseShape(body, length, type, shape)) {
                movie.shapes.push_back(std::move(shape));
            } else if (length >= 2) {
                // Keep bounds/id so the character still resolves;
                // count the failure instead of hiding it.
                shape.characterId = u16(body);
                shape.tagType = type;
                ++movie.shapeParseFailures;
                movie.shapes.push_back(std::move(shape));
            }
            break;
        }
        case 9: // SetBackgroundColor
            if (length >= 3) {
                movie.hasBackgroundColor = true;
                movie.backgroundColor[0] = body[0];
                movie.backgroundColor[1] = body[1];
                movie.backgroundColor[2] = body[2];
            }
            break;
        case 11:  // DefineText
        case 33: { // DefineText2 (3 in all movies): id + bounds
                   // kept as a bounds-only Shape with tagType
                   // 11/33 (characterKind reports Text); glyph
                   // runs are not decoded yet.
            Shape text;
            if (length >= 2) {
                text.characterId = u16(body);
                text.tagType = type;
                BitReader boundsReader{body + 2, length - 2, 0,
                                       true};
                (void)readRect(boundsReader, text.bounds);
                movie.shapes.push_back(std::move(text));
            }
            break;
        }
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
                movie.sprites.push_back(
                    {spriteCharacterId, u16(body + 2)});
                if (!parseTags(body, length, 4, spriteCharacterId,
                               depth + 1, movie, error)) {
                    return false;
                }
            }
            break;
        }
        case 43: { // FrameLabel
            std::size_t at = 0;
            FrameLabel label;
            label.spriteId = spriteId;
            label.frame = frame;
            label.name = readCString(body, length, at);
            label.anchor = at < length && body[at] != 0;
            if (!label.name.empty()) {
                movie.frameLabels.push_back(std::move(label));
            }
            break;
        }
        case 71: // ImportAssets2
            parseImports(body, length, movie);
            break;
        case 78: { // DefineScalingGrid (9-slice)
            if (length >= 2) {
                ScalingGrid grid;
                grid.characterId = u16(body);
                BitReader gridReader{body + 2, length - 2, 0, true};
                if (readRect(gridReader, grid.splitter)) {
                    movie.scalingGrids.push_back(grid);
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
        case 1000: // GFx header/index (counted, not decoded)
            movie.gfxCustomTagBytes += length;
            break;
        case 1009: { // GFx DefineExternalImage
            ExternalImage image;
            if (parseExternalImage(body, length, image)) {
                movie.externalImages.push_back(std::move(image));
            }
            break;
        }
        default:
            break; // FileAttributes, CSMTextSettings, metadata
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

// ---- Character lookups ----

const Shape* Movie::shape(std::uint16_t id) const {
    for (const Shape& shape : shapes) {
        if (shape.characterId == id) return &shape;
    }
    return nullptr;
}
const EditText* Movie::editText(std::uint16_t id) const {
    for (const EditText& text : editTexts) {
        if (text.characterId == id) return &text;
    }
    return nullptr;
}
const ExternalImage* Movie::externalImage(std::uint16_t id) const {
    for (const ExternalImage& image : externalImages) {
        if (image.characterId == id) return &image;
    }
    return nullptr;
}
const Import* Movie::import(std::uint16_t id) const {
    for (const Import& import : imports) {
        if (import.characterId == id) return &import;
    }
    return nullptr;
}
const SpriteInfo* Movie::sprite(std::uint16_t id) const {
    for (const SpriteInfo& sprite : sprites) {
        if (sprite.characterId == id) return &sprite;
    }
    return nullptr;
}
CharacterKind Movie::characterKind(std::uint16_t id) const {
    if (const Shape* shape = this->shape(id)) {
        return (shape->tagType == 11 || shape->tagType == 33)
                   ? CharacterKind::Text
                   : CharacterKind::Shape;
    }
    if (sprite(id) != nullptr) return CharacterKind::Sprite;
    if (editText(id) != nullptr) return CharacterKind::EditText;
    if (externalImage(id) != nullptr) {
        return CharacterKind::ExternalImage;
    }
    if (import(id) != nullptr) return CharacterKind::Import;
    for (const Font& font : fonts) {
        if (font.characterId == id) return CharacterKind::Font;
    }
    return CharacterKind::Unknown;
}

// ---- Display-list evaluation ----

namespace {

Matrix composeMatrix(const Matrix& parent, const Matrix& local) {
    Matrix out;
    out.a = parent.a * local.a + parent.c * local.b;
    out.b = parent.b * local.a + parent.d * local.b;
    out.c = parent.a * local.c + parent.c * local.d;
    out.d = parent.b * local.c + parent.d * local.d;
    out.tx = parent.a * local.tx + parent.c * local.ty + parent.tx;
    out.ty = parent.b * local.tx + parent.d * local.ty + parent.ty;
    return out;
}

ColorTransform composeColor(const ColorTransform& parent,
                            const ColorTransform& local) {
    ColorTransform out;
    for (int i = 0; i < 4; ++i) {
        out.mult[i] = parent.mult[i] * local.mult[i];
        out.add[i] = local.add[i] * parent.mult[i] + parent.add[i];
    }
    return out;
}

void unionBounds(float bounds[4], bool& has, const float other[4]) {
    if (!has) {
        for (int i = 0; i < 4; ++i) bounds[i] = other[i];
        has = true;
        return;
    }
    bounds[0] = std::min(bounds[0], other[0]);
    bounds[1] = std::min(bounds[1], other[1]);
    bounds[2] = std::max(bounds[2], other[2]);
    bounds[3] = std::max(bounds[3], other[3]);
}

void transformedBounds(const Matrix& matrix, const float local[4],
                       float out[4]) {
    const float xs[4] = {local[0], local[2], local[0], local[2]};
    const float ys[4] = {local[1], local[1], local[3], local[3]};
    for (int i = 0; i < 4; ++i) {
        const float x = matrix.a * xs[i] + matrix.c * ys[i] +
                        matrix.tx;
        const float y = matrix.b * xs[i] + matrix.d * ys[i] +
                        matrix.ty;
        if (i == 0) {
            out[0] = out[2] = x;
            out[1] = out[3] = y;
        } else {
            out[0] = std::min(out[0], x);
            out[1] = std::min(out[1], y);
            out[2] = std::max(out[2], x);
            out[3] = std::max(out[3], y);
        }
    }
}

struct TimelineState {
    Placement placed; // merged state at this depth
    int placedFrame = 0;
};

// Replays one timeline's place/move/remove events up to
// `frame`. Returns depth -> state in depth (paint) order.
std::map<std::uint16_t, TimelineState> timelineAt(
    const Movie& movie, std::uint16_t spriteId, int frame,
    std::size_t& orphanMoves) {
    struct Event {
        std::size_t sequence;
        const Placement* placement; // nullptr = removal
        std::uint16_t depth;
    };
    std::vector<Event> events;
    for (const Placement& placement : movie.placements) {
        if (placement.spriteId == spriteId &&
            placement.frame <= frame) {
            events.push_back(
                {placement.sequence, &placement, placement.depth});
        }
    }
    for (const Removal& removal : movie.removals) {
        if (removal.spriteId == spriteId && removal.frame <= frame) {
            events.push_back({removal.sequence, nullptr,
                              removal.depth});
        }
    }
    std::sort(events.begin(), events.end(),
              [](const Event& left, const Event& right) {
                  return left.sequence < right.sequence;
              });
    std::map<std::uint16_t, TimelineState> state;
    for (const Event& event : events) {
        if (event.placement == nullptr) {
            state.erase(event.depth);
            continue;
        }
        const Placement& placement = *event.placement;
        auto existing = state.find(event.depth);
        if (placement.hasCharacter &&
            !(placement.move && existing != state.end())) {
            TimelineState fresh;
            fresh.placed = placement;
            fresh.placedFrame = placement.frame;
            state[event.depth] = std::move(fresh);
            continue;
        }
        if (existing == state.end()) {
            // Move with nothing placed: script-created instance
            // or authoring artefact. Counted, not invented.
            ++orphanMoves;
            continue;
        }
        // Move (or move+replace): merge only carried fields.
        Placement& merged = existing->second.placed;
        if (placement.hasCharacter) {
            merged.characterId = placement.characterId;
            existing->second.placedFrame = placement.frame;
        }
        if (placement.hasMatrix) {
            merged.matrix = placement.matrix;
            merged.hasMatrix = true;
            syncPlacementMatrix(merged);
        }
        if (placement.hasColorTransform) {
            merged.colorTransform = placement.colorTransform;
            merged.hasColorTransform = true;
        }
        if (placement.hasRatio) {
            merged.ratio = placement.ratio;
            merged.hasRatio = true;
        }
        if (placement.hasName) {
            merged.name = placement.name;
            merged.hasName = true;
        }
        if (placement.hasClipDepth) {
            merged.clipDepth = placement.clipDepth;
            merged.hasClipDepth = true;
        }
        if (placement.hasBlendMode) {
            merged.blendMode = placement.blendMode;
            merged.hasBlendMode = true;
        }
        if (placement.hasVisible) {
            merged.visible = placement.visible;
            merged.hasVisible = true;
        }
        if (placement.filterCount != 0) {
            merged.filterCount = placement.filterCount;
        }
    }
    return state;
}

struct EvalContext {
    const Movie& movie;
    SpriteFrameMode mode;
    DisplayList& list;
    std::vector<std::uint16_t> spriteStack;
    // Timelines whose orphan moves were already counted, so a
    // sprite instanced 30 times does not inflate the count.
    std::vector<std::uint16_t> countedTimelines;
    static constexpr std::size_t kMaxNodes = 20000;
};

void evaluateTimeline(EvalContext& context, std::uint16_t spriteId,
                      int frame, const Matrix& parentMatrix,
                      const ColorTransform& parentColor,
                      const std::string& parentPath, int treeDepth,
                      const std::string& inheritedMask) {
    if (treeDepth > 16 || context.list.nodes.size() >=
                              EvalContext::kMaxNodes) {
        context.list.truncated = true;
        return;
    }
    std::size_t orphans = 0;
    const auto state =
        timelineAt(context.movie, spriteId, frame, orphans);
    if (std::find(context.countedTimelines.begin(),
                  context.countedTimelines.end(),
                  spriteId) == context.countedTimelines.end()) {
        context.countedTimelines.push_back(spriteId);
        context.list.orphanMoves += orphans;
    }
    std::string activeMask = inheritedMask;
    int maskUntilDepth = -1;
    for (const auto& [depth, entry] : state) {
        if (context.list.nodes.size() >= EvalContext::kMaxNodes) {
            context.list.truncated = true;
            return;
        }
        const Placement& placed = entry.placed;
        DisplayNode node;
        node.characterId = placed.characterId;
        node.kind = context.movie.characterKind(placed.characterId);
        node.instanceName = placed.name;
        node.exportName =
            context.movie.exportName(placed.characterId);
        node.depth = depth;
        node.treeDepth = treeDepth;
        node.paintOrder =
            static_cast<int>(context.list.nodes.size());
        const std::string segment =
            placed.name.empty()
                ? "#" + std::to_string(depth)
                : placed.name;
        node.path = parentPath.empty() ? segment
                                       : parentPath + "/" + segment;
        node.worldMatrix =
            composeMatrix(parentMatrix, placed.matrix);
        node.worldColor =
            composeColor(parentColor, placed.colorTransform);
        node.alpha = std::clamp(node.worldColor.mult[3], 0.0F, 1.0F);
        node.visible = placed.visible;
        node.blendMode = placed.blendMode;
        node.ratio = placed.ratio;
        if (placed.hasClipDepth) {
            node.isMask = true;
            activeMask = node.path;
            maskUntilDepth = placed.clipDepth;
        } else if (maskUntilDepth >= depth) {
            node.clippedByPath = activeMask;
        } else if (!inheritedMask.empty()) {
            node.clippedByPath = inheritedMask;
        }
        // Local geometry bounds by character kind.
        if (node.kind == CharacterKind::Shape ||
            node.kind == CharacterKind::Text) {
            if (const Shape* shape =
                    context.movie.shape(placed.characterId)) {
                for (int i = 0; i < 4; ++i) {
                    node.localBounds[i] = shape->bounds[i];
                }
                node.hasLocalBounds = true;
            }
        } else if (node.kind == CharacterKind::EditText) {
            if (const EditText* text =
                    context.movie.editText(placed.characterId)) {
                for (int i = 0; i < 4; ++i) {
                    node.localBounds[i] = text->bounds[i];
                }
                node.hasLocalBounds = true;
            }
        } else if (node.kind == CharacterKind::ExternalImage) {
            if (const ExternalImage* image = context.movie
                    .externalImage(placed.characterId)) {
                // Bitmap characters are pixel-sized; stage
                // space is twips (20 per point/pixel at 1x).
                node.localBounds[2] =
                    static_cast<float>(image->width) * 20.0F;
                node.localBounds[3] =
                    static_cast<float>(image->height) * 20.0F;
                node.hasLocalBounds = true;
            }
        }
        if (node.hasLocalBounds) {
            float world[4] = {0, 0, 0, 0};
            transformedBounds(node.worldMatrix, node.localBounds,
                              world);
            unionBounds(node.subtreeBounds,
                        node.hasSubtreeBounds, world);
        }
        const std::size_t nodeIndex = context.list.nodes.size();
        context.list.nodes.push_back(node);
        // Recurse into sprites (cycle-guarded).
        if (node.kind == CharacterKind::Sprite &&
            std::find(context.spriteStack.begin(),
                      context.spriteStack.end(),
                      placed.characterId) ==
                context.spriteStack.end()) {
            int localFrame = 0;
            if (context.mode == SpriteFrameMode::Advance) {
                const SpriteInfo* info =
                    context.movie.sprite(placed.characterId);
                const int frameCount =
                    info != nullptr && info->frameCount > 0
                        ? info->frameCount
                        : 1;
                localFrame = (frame - entry.placedFrame) %
                             frameCount;
                if (localFrame < 0) localFrame += frameCount;
            }
            context.spriteStack.push_back(placed.characterId);
            const std::size_t childBegin =
                context.list.nodes.size();
            evaluateTimeline(context, placed.characterId,
                             localFrame, node.worldMatrix,
                             node.worldColor, node.path,
                             treeDepth + 1, node.clippedByPath);
            context.spriteStack.pop_back();
            // Subtree bounds = own + descendants'.
            DisplayNode& self = context.list.nodes[nodeIndex];
            for (std::size_t i = childBegin;
                 i < context.list.nodes.size(); ++i) {
                const DisplayNode& child = context.list.nodes[i];
                if (child.treeDepth == treeDepth + 1 &&
                    child.hasSubtreeBounds) {
                    unionBounds(self.subtreeBounds,
                                self.hasSubtreeBounds,
                                child.subtreeBounds);
                }
            }
        }
    }
}

} // namespace

DisplayList evaluateDisplayList(const Movie& movie, int frame,
                                SpriteFrameMode mode) {
    DisplayList list;
    if (!movie.success) {
        list.error = movie.error.empty() ? "movie did not parse"
                                         : movie.error;
        return list;
    }
    int clamped = std::max(frame, 0);
    if (movie.frameCount > 0) {
        clamped = std::min(clamped,
                           static_cast<int>(movie.frameCount) - 1);
    }
    list.frame = clamped;
    EvalContext context{movie, mode, list, {}, {}};
    evaluateTimeline(context, 0, clamped, Matrix{},
                     ColorTransform{}, "", 0, "");
    list.success = true;
    return list;
}

const DisplayNode* findNode(const DisplayList& list,
                            const std::string& instanceName) {
    for (const DisplayNode& node : list.nodes) {
        if (node.instanceName == instanceName) return &node;
    }
    return nullptr;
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

extern "C" int sdie_gfx_anchor(const std::uint8_t* chunk,
                               std::size_t size,
                               const char* instanceName, float* out) {
    if (instanceName == nullptr || out == nullptr) return 0;
    const sdie::gfx::Movie movie =
        sdie::gfx::parseGfxChunk(chunk, size);
    if (!movie.success) return 0;
    const sdie::gfx::DisplayList list =
        sdie::gfx::evaluateDisplayList(movie, 0);
    const sdie::gfx::DisplayNode* node =
        sdie::gfx::findNode(list, instanceName);
    if (node == nullptr) return 0;
    constexpr float kTwipsPerPoint = 20.0F;
    out[0] = node->worldMatrix.tx / kTwipsPerPoint;
    out[1] = node->worldMatrix.ty / kTwipsPerPoint;
    for (int i = 0; i < 4; ++i) {
        out[2 + i] = node->subtreeBounds[i] / kTwipsPerPoint;
    }
    out[6] = node->alpha;
    out[7] = node->hasSubtreeBounds ? 1.0F : 0.0F;
    return 1;
}
