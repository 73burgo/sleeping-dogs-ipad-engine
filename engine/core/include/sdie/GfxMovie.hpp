#pragma once

// GfxMovie: clean-room GFx -> native translator for the
// Scaleform movies in the user's UI.big (chunk type
// 0x442A39D9, 88 movies: Hud, MainMenu, PauseMenu, Loading,
// WorldMap, MinimapIcons, GfxFontLib, ...). Translator only:
// nothing here recreates the UI by eye; every value returned
// comes from the caller's chunk bytes at runtime.
//
// Container (verified on all 88 movies, 24.12.2026):
//  - "CFX" magic at chunk+88, zlib stream at +96; inflated
//    payload is an SWF tag stream, stage 25600x14400 twips
//    (1280x720 pt), 30 fps (RaceHud/CombatMeter 24).
//  - Tag census over all 88 movies (incl. sprite timelines):
//    29144 PlaceObject2, 1361 PlaceObject3, 1117 RemoveObject2,
//    3014 DefineSprite, 1301 DefineShape + 91 Shape2 + 99
//    Shape3 + 64 Shape4, 769 DefineEditText, 17 DefineFont3,
//    4730 ExportAssets, 940 FrameLabel, 145 ImportAssets2,
//    86 DefineScalingGrid, 3463 GFx tag 1009, 88x tag 1000,
//    2.75 MB ActionScript (counted, NOT executed).
//  - Tag 1009 is GFx DefineExternalImage (3463/3463 fit):
//    u32 character id, u16 format (0x000D in every sample),
//    u16 width, u16 height, u8 name length + name (e.g.
//    "Icon_Heat"), u8 file length + "<name>.tga" + NUL. These
//    are the original HUD/minimap/menu textures by name; the
//    pixels live in UI.big texture packs, not in the movie.
//  - ImportAssets2 pulls characters from other movies
//    (Hud imports RaceHud/CombatMeter/Buff/RadioStations/
//    GameplayHelp/FullscreenFX sprites and $TitleFont/
//    $BodyFont/$PoliceFont from gfxfontlib.swf), so a full
//    HUD display list needs those movies resolved by name.
//  - Tag 1000 (once per movie) is a GFx header/index block:
//    counted in gfxCustomTagBytes, not decoded further.
//
// Parsed into native structures: exports, fonts (glyph
// outlines/advances), edit texts, shapes (bounds, fill/line
// styles incl. bitmap-fill character + matrix and gradient
// stops, edge records with style indices), external images,
// imports, frame labels, scaling grids, background colour,
// sprite frame counts, and placements with full fidelity
// (matrix a/b/c/d, colour transform, ratio, clip depth,
// blend mode, filters counted, move flag). evaluateDisplayList
// then applies SWF timeline semantics (place/move/remove per
// depth up to a frame, sprite recursion, matrix/colour
// composition, mask clip depths) and returns the flattened
// paint-order node list a native renderer consumes.
//
// NOT done, honestly: ActionScript is not executed, so
// script-driven state (list selection, tweens, gotoAndStop
// label states, Localizer text) is not reproduced; sprite
// timelines evaluate at frame 0 unless Advance is requested.
// No proprietary text/assets are embedded in this module.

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

// SWF MATRIX: x' = a*x + c*y + tx, y' = b*x + d*y + ty.
// a/d are ScaleX/ScaleY, b/c RotateSkew0/RotateSkew1.
struct Matrix {
    float a = 1.0F;
    float b = 0.0F;
    float c = 0.0F;
    float d = 1.0F;
    float tx = 0.0F; // twips
    float ty = 0.0F;
};

// CXFORMWITHALPHA: out = in * mult + add, per channel.
// mult is 8.8 fixed point in the file (1.0 = identity),
// add is a signed byte-range offset.
struct ColorTransform {
    float mult[4] = {1.0F, 1.0F, 1.0F, 1.0F}; // R G B A
    float add[4] = {0.0F, 0.0F, 0.0F, 0.0F};
};

struct Placement {
    std::uint16_t depth = 0;
    std::uint16_t characterId = 0; // 0 = move existing only
    float translateX = 0.0F;       // twips (== matrix.tx)
    float translateY = 0.0F;
    float scaleX = 1.0F; // == matrix.a
    float scaleY = 1.0F; // == matrix.d
    std::string name;    // instance name, "" when none
    int frame = 0;       // frame within its timeline
    // Timeline the placement belongs to: 0 = root, otherwise
    // the DefineSprite character id. Layout reconstruction must
    // compose root -> sprite -> ... matrices; a flat list of
    // root placements alone is NOT the original layout.
    std::uint16_t spriteId = 0;
    bool placeObject3 = false; // tag 70 instead of 26
    // Full-fidelity fields. The has* flags matter: a move
    // placement (10,309 of them) only changes the fields it
    // carries; everything else stays from the placed state.
    bool move = false;        // PlaceFlagMove
    bool hasCharacter = false;
    bool hasMatrix = false;
    Matrix matrix;
    bool hasColorTransform = false;
    ColorTransform colorTransform;
    bool hasRatio = false;
    std::uint16_t ratio = 0; // morph ratio, 0..65535
    bool hasName = false;
    bool hasClipDepth = false;
    std::uint16_t clipDepth = 0; // mask: clips depths <= this
    std::string className;       // PlaceObject3 only
    bool hasBlendMode = false;
    std::uint8_t blendMode = 0; // SWF blend mode enum
    bool hasCacheAsBitmap = false;
    bool cacheAsBitmap = false;
    bool hasVisible = false;
    bool visible = true;
    // Global parse order across placements+removals, so the
    // evaluator replays same-frame place/remove in file order.
    std::size_t sequence = 0;
    // PlaceObject3 filter list: parsed for size so following
    // fields stay aligned; filter parameters are not applied
    // by the evaluator (counted here, never faked).
    std::uint8_t filterCount = 0;
};

// RemoveObject2: character at `depth` leaves the timeline on
// `frame` (spriteId 0 = root). Needed to evaluate a timeline
// at a given frame instead of stacking every placement ever.
struct Removal {
    std::uint16_t depth = 0;
    std::uint16_t spriteId = 0;
    int frame = 0;
    std::size_t sequence = 0; // see Placement::sequence
};

enum class CharacterKind : std::uint8_t {
    Unknown = 0,
    Shape,         // DefineShape/2/3/4
    Sprite,        // DefineSprite
    EditText,      // DefineEditText
    Text,          // DefineText/2 (static glyph runs)
    Font,          // DefineFont3
    ExternalImage, // GFx tag 1009
    Import,        // ImportAssets2 (other movie)
};

struct FillStyle {
    // SWF fill type: 0x00 solid, 0x10 linear gradient,
    // 0x12 radial, 0x13 focal radial, 0x40..0x43 bitmap.
    std::uint8_t type = 0;
    std::uint8_t rgba[4] = {0, 0, 0, 255}; // solid fill colour
    std::uint16_t bitmapId = 0;            // bitmap fills
    Matrix bitmapMatrix;                   // bitmap/gradient matrix
    struct GradientStop {
        std::uint8_t ratio = 0;
        std::uint8_t rgba[4] = {0, 0, 0, 255};
    };
    std::vector<GradientStop> gradientStops;
    float focalPoint = 0.0F; // focal radial only
};

struct LineStyle {
    std::uint16_t width = 0; // twips
    std::uint8_t rgba[4] = {0, 0, 0, 255};
    bool hasFill = false; // Shape4 LineStyle2 fill instead of colour
    FillStyle fill;
};

struct ShapeEdge {
    enum class Kind { Move, Line, Curve };
    Kind kind = Kind::Move;
    float x = 0.0F; // end point, twips, shape-local
    float y = 0.0F;
    float controlX = 0.0F; // Curve only
    float controlY = 0.0F;
    // Style indices active for this edge (0 = none). Move
    // records carry the newly selected styles.
    std::uint16_t fillStyle0 = 0;
    std::uint16_t fillStyle1 = 0;
    std::uint16_t lineStyle = 0;
};

struct Shape {
    std::uint16_t characterId = 0;
    int tagType = 0; // 2, 22, 32 or 83
    float bounds[4] = {0, 0, 0, 0}; // twips
    std::vector<FillStyle> fillStyles;
    std::vector<LineStyle> lineStyles;
    std::vector<ShapeEdge> edges;
};

struct ExternalImage {
    std::uint16_t characterId = 0;
    std::uint16_t format = 0; // 0x000D in all 3,463 samples
    std::uint16_t width = 0;
    std::uint16_t height = 0;
    std::string name; // e.g. "Icon_Heat" (UI.big texture name)
    std::string file; // e.g. "Icon_Heat.tga"
};

struct Import {
    std::uint16_t characterId = 0;
    std::string url;  // e.g. "gfxfontlib.swf", "RaceHud.swf"
    std::string name; // e.g. "$TitleFont", "RaceHud"
};

struct FrameLabel {
    std::uint16_t spriteId = 0; // 0 = root timeline
    int frame = 0;
    std::string name; // e.g. "NORMAL", "HIGHLIGHT", "INTRO"
    bool anchor = false;
};

struct ScalingGrid {
    std::uint16_t characterId = 0;
    float splitter[4] = {0, 0, 0, 0}; // RECT, twips (9-slice)
};

struct SpriteInfo {
    std::uint16_t characterId = 0;
    std::uint16_t frameCount = 0;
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
    std::vector<Shape> shapes;
    std::vector<ExternalImage> externalImages;
    std::vector<Import> imports;
    std::vector<FrameLabel> frameLabels;
    std::vector<ScalingGrid> scalingGrids;
    std::vector<SpriteInfo> sprites;
    bool hasBackgroundColor = false;
    std::uint8_t backgroundColor[3] = {0, 0, 0};
    // Root + every DefineSprite timeline (see Placement::spriteId).
    std::vector<Placement> placements;
    std::vector<Removal> removals;
    std::size_t spriteCount = 0;
    std::size_t rootPlacementCount = 0;
    std::size_t actionScriptBytes = 0; // DoAction/DoInitAction payload
    // GFx tag 1000 payload bytes (header/index, not decoded).
    // Tag 1009 is decoded into externalImages, not counted here.
    std::size_t gfxCustomTagBytes = 0;
    // Shapes whose style/edge stream could not be fully parsed
    // (bounds still recorded). Must stay 0 on the real movies.
    std::size_t shapeParseFailures = 0;
    // Export name for a character id, "" when not exported.
    [[nodiscard]] std::string exportName(std::uint16_t id) const;
    [[nodiscard]] CharacterKind characterKind(
        std::uint16_t id) const;
    [[nodiscard]] const Shape* shape(std::uint16_t id) const;
    [[nodiscard]] const EditText* editText(std::uint16_t id) const;
    [[nodiscard]] const ExternalImage* externalImage(
        std::uint16_t id) const;
    [[nodiscard]] const Import* import(std::uint16_t id) const;
    [[nodiscard]] const SpriteInfo* sprite(std::uint16_t id) const;
};

// Parses one whole UFG GFx chunk (header included, as extracted
// from UI.big). Bounds-checked; malformed input yields
// success=false with an error, never a crash.
Movie parseGfxChunk(const std::uint8_t* chunk, std::size_t size);

// Inflates and parses a bare CFX payload (zlib stream at the
// start of `data`). Exposed for host tests with synthetic data.
Movie parseCfxPayload(const std::uint8_t* data, std::size_t size);

// ---- Display-list evaluation (the translator output) ----

enum class SpriteFrameMode {
    // Every sprite at its frame 0: the authored static layout.
    // Correct default while ActionScript (gotoAndStop label
    // states) is not executed; playing label-state sprites
    // would show a state the script never selected.
    FirstFrame,
    // Sprites advance with the root frame and loop, as SWF
    // playback without script control would.
    Advance,
};

struct DisplayNode {
    std::uint16_t characterId = 0;
    CharacterKind kind = CharacterKind::Unknown;
    std::string instanceName; // "" when unnamed
    std::string exportName;   // "" when not exported
    // Instance-name path from the root, '/'-joined, with
    // "#<depth>" for unnamed nodes. Stable address for the
    // native side (e.g. "mcOuterRing", "mc_Money/mc_text").
    std::string path;
    int depth = 0;       // depth within its parent timeline
    int paintOrder = 0;  // flattened order, back to front
    int treeDepth = 0;   // 0 = root timeline node
    Matrix worldMatrix;  // stage twips
    ColorTransform worldColor;
    float alpha = 1.0F;  // worldColor.mult[3] clamped 0..1
    bool visible = true;
    bool isMask = false; // has clipDepth: masks following nodes
    // For masked nodes: path of the mask node clipping this
    // node, "" when unclipped.
    std::string clippedByPath;
    std::uint8_t blendMode = 0;
    std::uint16_t ratio = 0;
    // Local bounds (twips) for Shape/EditText/Text characters;
    // zero for sprites/images (use subtreeBounds instead).
    float localBounds[4] = {0, 0, 0, 0};
    bool hasLocalBounds = false;
    // Union of this node's and all descendants' transformed
    // bounds in stage twips. hasSubtreeBounds=false when the
    // subtree has no shape/text geometry (e.g. pure import).
    float subtreeBounds[4] = {0, 0, 0, 0};
    bool hasSubtreeBounds = false;
};

struct DisplayList {
    bool success = false;
    std::string error;
    int frame = 0; // root frame evaluated
    std::vector<DisplayNode> nodes; // paint order
    // Move placements whose depth held nothing (authoring
    // artefacts / script-created instances). Counted, never
    // materialised as invented nodes.
    std::size_t orphanMoves = 0;
    bool truncated = false; // node cap hit
};

// Evaluates the root timeline at `frame` (clamped to the
// movie's frame count) with SWF place/move/remove semantics
// and recurses into sprites. Import characters appear as
// kind=Import leaf nodes: resolving them needs the imported
// movie, which the caller supplies by name (see imports).
DisplayList evaluateDisplayList(
    const Movie& movie, int frame = 0,
    SpriteFrameMode mode = SpriteFrameMode::FirstFrame);

// First node (paint order) whose instance name matches, or
// nullptr. The anchor lookup the HUD/menu integration uses
// instead of guessed SwiftUI offsets.
const DisplayNode* findNode(const DisplayList& list,
                            const std::string& instanceName);

} // namespace sdie::gfx

extern "C" {
// Swift bridge summary: parses the chunk and writes [exports,
// fonts, glyphs, editTexts, placements, sprites] into out
// (6 ints). 1 on success.
int sdie_gfx_movie_summary(const std::uint8_t* chunk, std::size_t size,
                           int* out);

// Anchor bridge for Swift: evaluates the movie's display list
// at frame 0 and looks up an instance name (e.g. "mcOuterRing"
// in Hud, "mc_Money"). On success writes 8 floats:
// [tx, ty, subtreeXmin, subtreeYmin, subtreeXmax,
//  subtreeYmax, alpha, hasSubtreeBounds] in stage points
// (twips/20; stage is 1280x720 pt). 1 on success, 0 when the
// chunk does not parse or the instance is not placed.
int sdie_gfx_anchor(const std::uint8_t* chunk, std::size_t size,
                    const char* instanceName, float* out);
}
