// Host tests for FULL REPAIR Teil C: Localization, GfxMovie,
// audio settings/3D/downmix/long-form catalog, WEM dialogue
// cues. Synthetic inputs only; real-file evidence is in the
// Teil C report (UI.big/SFX.pck probes, 24.12.2026).

#include "sdie/AudioPlayback.hpp"
#include "sdie/CampaignIntro.hpp"
#include "sdie/DynamicResolution.hpp"
#include "sdie/FrameStats.hpp"
#include "sdie/GfxMovie.hpp"
#include "sdie/Localization.hpp"
#include "sdie/StoryMissions.hpp"
#include "sdie/WwiseAudio.hpp"

#include <cmath>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>
#include <zlib.h>

namespace {
bool check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        return false;
    }
    return true;
}
bool nearly(float a, float b, float eps = 0.01F) {
    return std::abs(a - b) <= eps;
}

// Builds a german_* chunk: 88-byte header, count at +80,
// 12-byte records, aligned NUL strings.
std::vector<std::uint8_t> makeLocChunk(
    const std::vector<std::pair<std::uint32_t, std::string>>& rows) {
    std::vector<std::uint8_t> chunk(88 + rows.size() * 12, 0);
    const std::uint32_t count = static_cast<std::uint32_t>(rows.size());
    std::memcpy(chunk.data() + 80, &count, 4);
    for (std::size_t i = 0; i < rows.size(); ++i) {
        std::memcpy(chunk.data() + 88 + i * 12, &rows[i].first, 4);
    }
    for (const auto& row : rows) {
        chunk.insert(chunk.end(), row.second.begin(), row.second.end());
        chunk.push_back(0);
        while (chunk.size() % 4 != 0) chunk.push_back(0);
    }
    return chunk;
}

void put16(std::vector<std::uint8_t>& out, std::uint16_t value) {
    out.push_back(static_cast<std::uint8_t>(value));
    out.push_back(static_cast<std::uint8_t>(value >> 8));
}
void put32(std::vector<std::uint8_t>& out, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) {
        out.push_back(static_cast<std::uint8_t>(value >> (i * 8)));
    }
}
void putTag(std::vector<std::uint8_t>& out, std::uint16_t type,
            const std::vector<std::uint8_t>& body) {
    if (body.size() < 0x3F) {
        put16(out, static_cast<std::uint16_t>(
                       (type << 6) | body.size()));
    } else {
        put16(out, static_cast<std::uint16_t>((type << 6) | 0x3F));
        put32(out, static_cast<std::uint32_t>(body.size()));
    }
    out.insert(out.end(), body.begin(), body.end());
}
} // namespace

int main() {
    bool passed = true;

    // ---- Localization: atomic parse, collisions, markup ----
    {
        using namespace sdie::loc;
        Table table;
        const auto chunk = makeLocChunk(
            {{0x11111111U, "Hallo <font color='#fff'>Wei</font>"},
             {0x22222222U, "Zeile<br>zwei &amp; drei"}});
        passed &= check(parseGermanChunk(chunk.data(), chunk.size(),
                                         table) &&
                            table.size() == 2,
                        "loc chunk parses");
        // Truncated chunk must not mutate the table.
        Table before = table;
        passed &= check(!parseGermanChunk(chunk.data(),
                                          chunk.size() - 3, table) &&
                            table == before,
                        "loc parse is atomic on truncation");
        // First-loaded-wins across tables (49 real collisions).
        const auto other = makeLocChunk(
            {{0x11111111U, "ANDERER TEXT"}, {0x33333333U, "Neu"}});
        passed &= check(parseGermanChunk(other.data(), other.size(),
                                         table) &&
                            table[0x11111111U].find("Hallo") == 0 &&
                            table.count(0x33333333U) == 1,
                        "loc collision keeps first text");
        passed &= check(stripMarkup("Hallo <font color='#fff'>Wei</font>") ==
                            "Hallo Wei",
                        "stripMarkup font");
        passed &= check(stripMarkup("a<br>b &amp; c") == "a\nb & c",
                        "stripMarkup br+entity");
        passed &= check(stripMarkup("<img src='BUTTON_A'> Kontern") ==
                            "Kontern",
                        "stripMarkup img tag");
        passed &= check(stripMarkup("1 < 2 und %s") == "1 < 2 und %s",
                        "stripMarkup keeps stray < and placeholder");
        passed &= check(stripMarkup("&#228;") == "\xC3\xA4",
                        "stripMarkup numeric entity");
        // Bridge: named tables + UTF-8-safe truncation.
        sdie_loc_clear();
        const auto named = makeLocChunk({{7U, "Gr\xC3\xBC\xC3\x9F e"}});
        passed &= check(sdie_loc_load_named("german_Test",
                                            named.data(),
                                            named.size()) == 1,
                        "named loc load");
        char buffer[64] = {};
        const int length =
            sdie_loc_lookup_named("german_Test", 7U, buffer,
                                  sizeof(buffer));
        passed &= check(length == 8 &&
                            std::string(buffer) == "Gr\xC3\xBC\xC3\x9F e",
                        "named loc lookup");
        char tiny[4] = {};
        const int needed =
            sdie_loc_lookup_named("german_Test", 7U, tiny, sizeof(tiny));
        passed &= check(needed == 8 && std::string(tiny) == "Gr",
                        "loc truncation is UTF-8 safe + reports need");
        passed &= check(sdie_loc_lookup_named("german_Test", 99U,
                                              buffer,
                                              sizeof(buffer)) == -1,
                        "loc unknown key -1");
        sdie_loc_clear();
    }

    // ---- Audio settings / categories / long-form ----
    {
        using namespace sdie;
        AudioSettings settings;
        settings.master = 0.5F;
        settings.music = 0.4F;
        settings.dialogue = 2.0F; // clamped
        settings.clamp();
        passed &= check(nearly(settings.gain(AudioCategory::Music),
                               0.2F),
                        "settings master*music");
        passed &= check(nearly(settings.gain(AudioCategory::Dialogue),
                               0.5F),
                        "settings dialogue clamped");
        passed &= check(gameAudioCueCategory(GameAudioCue::Footstep) ==
                            AudioCategory::Sfx,
                        "cue category sfx");
        passed &= check(std::string(longFormAudioEvent(
                            LongFormAudio::MenuMusic)) ==
                            "PLAY_MUS_FE_LIC",
                        "menu music event verified name");
        passed &= check(longFormAudioEvent(LongFormAudio::Radio) ==
                            nullptr,
                        "radio has no invented event");
        passed &= check(longFormAudioCategory(LongFormAudio::Radio) ==
                            AudioCategory::Radio,
                        "radio category exists for settings");
        // 3D: near = full, far = silent, monotonic between.
        passed &= check(nearly(distanceGain(1.0F, 2.0F, 60.0F), 1.0F),
                        "distance gain near");
        passed &= check(distanceGain(60.0F, 2.0F, 60.0F) == 0.0F &&
                            distanceGain(120.0F, 2.0F, 60.0F) == 0.0F,
                        "distance gain far silent");
        passed &= check(distanceGain(10.0F, 2.0F, 60.0F) >
                            distanceGain(30.0F, 2.0F, 60.0F),
                        "distance gain monotonic");
        float listener[3] = {0, 0, 0};
        float forward[3] = {0, 0, 1};
        float right[3] = {10, 0, 0};
        float left[3] = {-10, 0, 0};
        const SpatialGain gainRight =
            spatialGain(listener, forward, right, 2.0F, 60.0F);
        const SpatialGain gainLeft =
            spatialGain(listener, forward, left, 2.0F, 60.0F);
        passed &= check(gainRight.pan > 0.9F && gainLeft.pan < -0.9F &&
                            gainRight.right > gainRight.left,
                        "spatial pan left/right");
        // Downmix: centre dialogue must survive 5.1 -> stereo.
        const float sixChannel[6] = {0, 0, 1.0F, 0, 0, 0}; // centre only
        float stereo[2] = {0, 0};
        passed &= check(downmixToStereo(sixChannel, 1, 6, stereo) == 1 &&
                            stereo[0] > 0.6F && stereo[1] > 0.6F,
                        "downmix keeps centre dialogue");
        const float mono[1] = {0.25F};
        passed &= check(downmixToStereo(mono, 1, 1, stereo) == 1 &&
                            nearly(stereo[0], 0.25F) &&
                            nearly(stereo[1], 0.25F),
                        "downmix mono duplicates");
    }

    // ---- WEM dialogue cues (synthetic RIFF) ----
    {
        std::vector<std::uint8_t> wem;
        auto append = [&](const char* text) {
            wem.insert(wem.end(), text, text + std::strlen(text));
        };
        append("RIFF");
        put32(wem, 0); // patched below (parser tolerates)
        append("WAVE");
        append("fmt ");
        put32(wem, 16);
        put16(wem, 0xFFFE);
        put16(wem, 2);
        put32(wem, 32000);
        put32(wem, 128000);
        put16(wem, 4);
        put16(wem, 16);
        append("cue ");
        put32(wem, 4 + 24 * 2);
        put32(wem, 2);
        put32(wem, 1); put32(wem, 0); append("data");
        put32(wem, 0); put32(wem, 0); put32(wem, 32000); // 1.0 s
        put32(wem, 2); put32(wem, 0); append("data");
        put32(wem, 0); put32(wem, 0); put32(wem, 80000); // 2.5 s
        append("LIST");
        std::vector<std::uint8_t> list;
        list.insert(list.end(), {'a', 'd', 't', 'l'});
        auto labl = [&](std::uint32_t id, const char* label) {
            list.insert(list.end(), {'l', 'a', 'b', 'l'});
            const std::uint32_t size =
                4 + static_cast<std::uint32_t>(std::strlen(label)) + 1;
            for (int i = 0; i < 4; ++i)
                list.push_back(static_cast<std::uint8_t>(size >> (i * 8)));
            for (int i = 0; i < 4; ++i)
                list.push_back(static_cast<std::uint8_t>(id >> (i * 8)));
            list.insert(list.end(), label,
                        label + std::strlen(label) + 1);
            if (size % 2 != 0) list.push_back(0);
        };
        labl(2, "NIS_TEST_WEI_2");
        labl(1, "NIS_TEST_NAZ_1");
        put32(wem, static_cast<std::uint32_t>(list.size()));
        wem.insert(wem.end(), list.begin(), list.end());
        append("data");
        put32(wem, 4);
        put32(wem, 0);
        const auto info = sdie::parseWwiseWem(wem.data(), wem.size());
        passed &= check(info.success && info.cues.size() == 2 &&
                            info.cues[0].sampleOffset == 32000 &&
                            info.cues[0].label == "NIS_TEST_NAZ_1" &&
                            info.cues[1].label == "NIS_TEST_WEI_2",
                        "WEM cues parsed, joined, sorted");
        float times[4] = {};
        passed &= check(sdie_wem_cue_times(wem.data(), wem.size(),
                                           times, 4) == 2 &&
                            nearly(times[0], 1.0F) &&
                            nearly(times[1], 2.5F),
                        "cue times bridge seconds");
    }

    // ---- GfxMovie synthetic CFX ----
    {
        std::vector<std::uint8_t> swf;
        // Stage RECT: 15-bit fields, 0..16000 x 0..9000 twips.
        // Packed manually: nbits=15, then 4 signed values.
        std::vector<std::uint8_t> bits;
        std::uint32_t accumulator = 0;
        int accumulatorBits = 0;
        auto pushBits = [&](std::uint32_t value, int count) {
            accumulator = (accumulator << count) |
                          (value & ((1U << count) - 1U));
            accumulatorBits += count;
            while (accumulatorBits >= 8) {
                accumulatorBits -= 8;
                bits.push_back(static_cast<std::uint8_t>(
                    accumulator >> accumulatorBits));
            }
        };
        pushBits(15, 5);
        pushBits(0, 15);
        pushBits(16000, 15);
        pushBits(0, 15);
        pushBits(9000, 15);
        if (accumulatorBits > 0) {
            bits.push_back(static_cast<std::uint8_t>(
                accumulator << (8 - accumulatorBits)));
        }
        swf.insert(swf.end(), bits.begin(), bits.end());
        put16(swf, 30 * 256); // frame rate
        put16(swf, 1);        // frame count
        // ExportAssets: id 62 -> player_arrow
        std::vector<std::uint8_t> exports;
        put16(exports, 1);
        put16(exports, 62);
        const char* name = "player_arrow";
        exports.insert(exports.end(), name, name + std::strlen(name) + 1);
        putTag(swf, 56, exports);
        // PlaceObject2: depth 1, character 62, translate (100,200)
        std::vector<std::uint8_t> place;
        place.push_back(0x06); // hasCharacter | hasMatrix
        put16(place, 1);
        put16(place, 62);
        // Matrix: no scale, no rotate, 9-bit translate 100/200.
        std::vector<std::uint8_t> matrixBits;
        accumulator = 0;
        accumulatorBits = 0;
        auto pushMatrix = [&](std::uint32_t value, int count) {
            accumulator = (accumulator << count) |
                          (value & ((1U << count) - 1U));
            accumulatorBits += count;
            while (accumulatorBits >= 8) {
                accumulatorBits -= 8;
                matrixBits.push_back(static_cast<std::uint8_t>(
                    accumulator >> accumulatorBits));
            }
        };
        pushMatrix(0, 1);
        pushMatrix(0, 1);
        pushMatrix(9, 5);
        pushMatrix(100, 9);
        pushMatrix(200, 9);
        if (accumulatorBits > 0) {
            matrixBits.push_back(static_cast<std::uint8_t>(
                accumulator << (8 - accumulatorBits)));
        }
        place.insert(place.end(), matrixBits.begin(), matrixBits.end());
        putTag(swf, 26, place);
        putTag(swf, 1, {}); // ShowFrame
        putTag(swf, 0, {}); // End
        // zlib-compress into a CFX chunk with the verified layout.
        std::vector<std::uint8_t> compressed(
            compressBound(static_cast<uLong>(swf.size())));
        uLongf compressedSize = compressed.size();
        passed &= check(compress(compressed.data(), &compressedSize,
                                 swf.data(),
                                 static_cast<uLong>(swf.size())) == Z_OK,
                        "synthetic CFX compresses");
        compressed.resize(compressedSize);
        std::vector<std::uint8_t> chunk(96, 0);
        std::memcpy(chunk.data() + 88, "CFX", 3);
        chunk.insert(chunk.end(), compressed.begin(), compressed.end());
        const auto movie =
            sdie::gfx::parseGfxChunk(chunk.data(), chunk.size());
        passed &= check(movie.success && nearly(movie.stageWidth, 16000) &&
                            nearly(movie.frameRate, 30.0F) &&
                            movie.exports.size() == 1 &&
                            movie.exportName(62) == "player_arrow" &&
                            movie.placements.size() == 1 &&
                            nearly(movie.placements[0].translateX, 100) &&
                            nearly(movie.placements[0].translateY, 200),
                        "GfxMovie parses exports + placement");
        int summary[6] = {};
        passed &= check(sdie_gfx_movie_summary(chunk.data(), chunk.size(),
                                               summary) == 1 &&
                            summary[0] == 1 && summary[4] == 1,
                        "GfxMovie summary bridge");
        passed &= check(!sdie::gfx::parseGfxChunk(chunk.data(), 10)
                             .success,
                        "GfxMovie rejects tiny chunk");
    }

    // ---- GfxMovie FINAL RESET: sprite timelines, PO3, removal ----
    {
        // MATRIX bytes: no scale/rotate, 10-bit translate.
        auto matrixBytes = [](int tx, int ty) {
            std::vector<std::uint8_t> out;
            std::uint32_t acc = 0;
            int accBits = 0;
            auto push = [&](std::uint32_t value, int count) {
                acc = (acc << count) |
                      (value & ((1U << count) - 1U));
                accBits += count;
                while (accBits >= 8) {
                    accBits -= 8;
                    out.push_back(static_cast<std::uint8_t>(
                        acc >> accBits));
                }
            };
            push(0, 1);
            push(0, 1);
            push(10, 5);
            push(static_cast<std::uint32_t>(tx), 10);
            push(static_cast<std::uint32_t>(ty), 10);
            if (accBits > 0) {
                out.push_back(static_cast<std::uint8_t>(
                    acc << (8 - accBits)));
            }
            return out;
        };
        auto place2 = [&](std::uint16_t depth, std::uint16_t character,
                          int tx, int ty) {
            std::vector<std::uint8_t> body;
            body.push_back(0x06); // hasCharacter | hasMatrix
            put16(body, depth);
            put16(body, character);
            const auto matrix = matrixBytes(tx, ty);
            body.insert(body.end(), matrix.begin(), matrix.end());
            return body;
        };
        // Sprite 100: one placement + removal + ShowFrame + End.
        std::vector<std::uint8_t> sprite;
        put16(sprite, 100);
        put16(sprite, 1);
        putTag(sprite, 26, place2(1, 62, 10, 20));
        std::vector<std::uint8_t> removal;
        put16(removal, 1);
        putTag(sprite, 28, removal);
        putTag(sprite, 1, {});
        putTag(sprite, 0, {});
        // Root: stage RECT (reuse 15-bit packing), rate, count,
        // sprite definition, PlaceObject3 with name, End.
        std::vector<std::uint8_t> swf;
        {
            std::uint32_t acc = 0;
            int accBits = 0;
            auto push = [&](std::uint32_t value, int count) {
                acc = (acc << count) |
                      (value & ((1U << count) - 1U));
                accBits += count;
                while (accBits >= 8) {
                    accBits -= 8;
                    swf.push_back(static_cast<std::uint8_t>(
                        acc >> accBits));
                }
            };
            push(16, 5);
            push(0, 16);
            push(25600, 16);
            push(0, 16);
            push(14400, 16);
            if (accBits > 0) {
                swf.push_back(static_cast<std::uint8_t>(
                    acc << (8 - accBits)));
            }
        }
        put16(swf, 30 * 256);
        put16(swf, 1);
        putTag(swf, 39, sprite);
        std::vector<std::uint8_t> place3;
        place3.push_back(0x26); // character | matrix | name
        place3.push_back(0x00);
        put16(place3, 3);   // depth
        put16(place3, 100); // character = the sprite
        const auto matrix = matrixBytes(-50, 60);
        place3.insert(place3.end(), matrix.begin(), matrix.end());
        const char* instance = "mc_hud";
        place3.insert(place3.end(), instance,
                      instance + std::strlen(instance) + 1);
        putTag(swf, 70, place3);
        const std::size_t withoutEnd = swf.size();
        putTag(swf, 0, {});
        auto makeChunk = [](const std::vector<std::uint8_t>& payload) {
            std::vector<std::uint8_t> compressed(
                compressBound(static_cast<uLong>(payload.size())));
            uLongf compressedSize = compressed.size();
            compress(compressed.data(), &compressedSize,
                     payload.data(),
                     static_cast<uLong>(payload.size()));
            compressed.resize(compressedSize);
            std::vector<std::uint8_t> chunk(96, 0);
            std::memcpy(chunk.data() + 88, "CFX", 3);
            chunk.insert(chunk.end(), compressed.begin(),
                         compressed.end());
            return chunk;
        };
        const auto chunk = makeChunk(swf);
        const auto movie =
            sdie::gfx::parseGfxChunk(chunk.data(), chunk.size());
        passed &= check(movie.success && movie.spriteCount == 1 &&
                            movie.placements.size() == 2 &&
                            movie.rootPlacementCount == 1 &&
                            movie.removals.size() == 1 &&
                            movie.removals[0].spriteId == 100 &&
                            movie.removals[0].depth == 1,
                        "GfxMovie recurses into sprite timelines");
        passed &= check(movie.placements.size() == 2,
                        "GfxMovie placement count for detail checks");
        if (movie.placements.size() == 2) {
        const auto& nested = movie.placements[0];
        const auto& root = movie.placements[1];
        passed &= check(nested.spriteId == 100 &&
                            nested.characterId == 62 &&
                            nearly(nested.translateX, 10) &&
                            nearly(nested.translateY, 20) &&
                            root.spriteId == 0 && root.placeObject3 &&
                            root.characterId == 100 &&
                            root.name == "mc_hud" &&
                            nearly(root.translateX, -50) &&
                            nearly(root.translateY, 60),
                        "GfxMovie nested + PlaceObject3 placement");
        }
        // Truncated movie (no End tag) must not report success.
        const std::vector<std::uint8_t> truncated(
            swf.begin(),
            swf.begin() + static_cast<std::ptrdiff_t>(withoutEnd));
        const auto truncatedChunk = makeChunk(truncated);
        passed &= check(!sdie::gfx::parseGfxChunk(
                             truncatedChunk.data(),
                             truncatedChunk.size())
                             .success,
                        "GfxMovie rejects missing End tag");
    }

    // ---- GfxMovie translator: shapes, external images,
    // imports, move-merge, masks, display-list evaluation ----
    {
        // MSB-first bit writer for RECT/MATRIX/shape records.
        struct BitWriter {
            std::vector<std::uint8_t> bytes;
            std::uint32_t acc = 0;
            int accBits = 0;
            void push(std::uint32_t value, int count) {
                acc = (acc << count) |
                      (value & ((1U << count) - 1U));
                accBits += count;
                while (accBits >= 8) {
                    accBits -= 8;
                    bytes.push_back(
                        static_cast<std::uint8_t>(acc >> accBits));
                }
            }
            void pushSigned(int value, int count) {
                push(static_cast<std::uint32_t>(value), count);
            }
            std::vector<std::uint8_t> finish() {
                if (accBits > 0) {
                    bytes.push_back(static_cast<std::uint8_t>(
                        acc << (8 - accBits)));
                    accBits = 0;
                }
                return bytes;
            }
        };
        auto rectBytes = [](int xmin, int ymin, int xmax, int ymax,
                            int width) {
            BitWriter writer;
            writer.push(static_cast<std::uint32_t>(width), 5);
            writer.pushSigned(xmin, width);
            writer.pushSigned(xmax, width);
            writer.pushSigned(ymin, width);
            writer.pushSigned(ymax, width);
            return writer.finish();
        };
        auto matrixBytes = [](int tx, int ty) {
            BitWriter writer;
            writer.push(0, 1); // no scale
            writer.push(0, 1); // no rotate
            writer.push(13, 5);
            writer.pushSigned(tx, 13);
            writer.pushSigned(ty, 13);
            return writer.finish();
        };
        auto cstring = [](std::vector<std::uint8_t>& out,
                          const char* text) {
            out.insert(out.end(), text, text + std::strlen(text) + 1);
        };

        std::vector<std::uint8_t> swf;
        const auto stage = rectBytes(0, 0, 25600, 14400, 16);
        swf.insert(swf.end(), stage.begin(), stage.end());
        put16(swf, 30 * 256);
        put16(swf, 2); // root frame count
        putTag(swf, 9, {0x33, 0x33, 0x33}); // background
        // GFx external image id 5 (Icon_Heat 64x64).
        {
            std::vector<std::uint8_t> body;
            put32(body, 5);
            put16(body, 0x000D);
            put16(body, 64);
            put16(body, 64);
            body.push_back(9);
            const char* name = "Icon_Heat";
            body.insert(body.end(), name, name + 9);
            body.push_back(13);
            const char* file = "Icon_Heat.tga";
            body.insert(body.end(), file, file + 13);
            body.push_back(0);
            putTag(swf, 1009, body);
        }
        // ImportAssets2: RaceHud sprite id 50 (GFx variant:
        // reserved u16, count u16, id, name).
        {
            std::vector<std::uint8_t> body;
            cstring(body, "RaceHud.swf");
            put16(body, 1);
            put16(body, 1);
            put16(body, 50);
            cstring(body, "RaceHud");
            putTag(swf, 71, body);
        }
        // DefineShape2 id 6: 64x64pt quad, bitmap fill -> id 5.
        {
            std::vector<std::uint8_t> body;
            put16(body, 6);
            const auto bounds = rectBytes(0, 0, 1280, 1280, 12);
            body.insert(body.end(), bounds.begin(), bounds.end());
            body.push_back(1);    // one fill style
            body.push_back(0x40); // bitmap fill
            put16(body, 5);
            const auto fillMatrix = matrixBytes(0, 0);
            body.insert(body.end(), fillMatrix.begin(),
                        fillMatrix.end());
            body.push_back(0);    // no line styles
            body.push_back(0x10); // numFillBits=1, numLineBits=0
            BitWriter records;
            records.push(0, 1);     // style change
            records.push(0x05, 5);  // move + fillStyle1
            records.push(1, 5);     // moveBits
            records.pushSigned(0, 1);
            records.pushSigned(0, 1);
            records.push(1, 1); // fillStyle1 = 1
            auto line = [&](bool vertical, int delta) {
                records.push(1, 1);  // edge
                records.push(1, 1);  // straight
                records.push(9, 4);  // numBits = 11
                records.push(0, 1);  // not general
                records.push(vertical ? 1U : 0U, 1);
                records.pushSigned(delta, 11);
            };
            line(false, 1280);
            line(true, 1280);
            line(false, -1280);
            line(true, -1280);
            records.push(0, 1); // end record
            records.push(0, 5);
            const auto recordBytes = records.finish();
            body.insert(body.end(), recordBytes.begin(),
                        recordBytes.end());
            putTag(swf, 22, body);
        }
        // DefineScalingGrid for shape 6.
        {
            std::vector<std::uint8_t> body;
            put16(body, 6);
            const auto splitter =
                rectBytes(100, 100, 1180, 1180, 12);
            body.insert(body.end(), splitter.begin(),
                        splitter.end());
            putTag(swf, 78, body);
        }
        // Sprite 100 (2 frames): label, icon placement, then a
        // move-only alpha fade on frame 1.
        {
            std::vector<std::uint8_t> sprite;
            put16(sprite, 100);
            put16(sprite, 2);
            std::vector<std::uint8_t> label;
            cstring(label, "INTRO");
            putTag(sprite, 43, label);
            std::vector<std::uint8_t> place;
            place.push_back(0x26); // character|matrix|name
            put16(place, 1);
            put16(place, 6);
            const auto matrix = matrixBytes(200, 300);
            place.insert(place.end(), matrix.begin(), matrix.end());
            cstring(place, "icon");
            putTag(sprite, 26, place);
            putTag(sprite, 1, {}); // ShowFrame -> frame 1
            std::vector<std::uint8_t> move;
            move.push_back(0x09); // move | colour transform
            put16(move, 1);
            BitWriter cxform;
            cxform.push(0, 1); // no add
            cxform.push(1, 1); // has mult
            cxform.push(9, 4); // 9-bit terms
            cxform.pushSigned(256, 9);
            cxform.pushSigned(256, 9);
            cxform.pushSigned(256, 9);
            cxform.pushSigned(128, 9); // alpha 0.5
            const auto cxBytes = cxform.finish();
            move.insert(move.end(), cxBytes.begin(), cxBytes.end());
            putTag(sprite, 26, move);
            putTag(sprite, 1, {});
            putTag(sprite, 0, {});
            putTag(swf, 39, sprite);
        }
        // Root: sprite, imported sprite (PO3 + filter + blend),
        // mask + clipped shape.
        {
            std::vector<std::uint8_t> place;
            place.push_back(0x26);
            put16(place, 3);
            put16(place, 100);
            const auto matrix = matrixBytes(1000, 2000);
            place.insert(place.end(), matrix.begin(), matrix.end());
            cstring(place, "mc_hud");
            putTag(swf, 26, place);
        }
        {
            std::vector<std::uint8_t> place;
            place.push_back(0x26); // character|matrix|name
            place.push_back(0x03); // filter list | blend mode
            put16(place, 4);
            put16(place, 50);
            const auto matrix = matrixBytes(4000, 500);
            place.insert(place.end(), matrix.begin(), matrix.end());
            cstring(place, "mc_race");
            place.push_back(1); // one filter
            place.push_back(1); // blur
            place.insert(place.end(), 9, 0);
            place.push_back(3); // blend mode
            putTag(swf, 70, place);
        }
        {
            std::vector<std::uint8_t> mask;
            mask.push_back(0x66); // char|matrix|name|clipDepth
            put16(mask, 5);
            put16(mask, 6);
            const auto matrix = matrixBytes(0, 0);
            mask.insert(mask.end(), matrix.begin(), matrix.end());
            cstring(mask, "mask");
            put16(mask, 6); // clips depths <= 6
            putTag(swf, 26, mask);
            std::vector<std::uint8_t> clipped;
            clipped.push_back(0x26);
            put16(clipped, 6);
            put16(clipped, 6);
            const auto matrix2 = matrixBytes(100, 100);
            clipped.insert(clipped.end(), matrix2.begin(),
                           matrix2.end());
            cstring(clipped, "clipped");
            putTag(swf, 26, clipped);
        }
        putTag(swf, 1, {});
        putTag(swf, 1, {});
        putTag(swf, 0, {});

        std::vector<std::uint8_t> compressed(
            compressBound(static_cast<uLong>(swf.size())));
        uLongf compressedSize = compressed.size();
        compress(compressed.data(), &compressedSize, swf.data(),
                 static_cast<uLong>(swf.size()));
        compressed.resize(compressedSize);
        std::vector<std::uint8_t> chunk(96, 0);
        std::memcpy(chunk.data() + 88, "CFX", 3);
        chunk.insert(chunk.end(), compressed.begin(),
                     compressed.end());
        const auto movie =
            sdie::gfx::parseGfxChunk(chunk.data(), chunk.size());
        passed &= check(
            movie.success && movie.hasBackgroundColor &&
                movie.backgroundColor[0] == 0x33 &&
                movie.externalImages.size() == 1 &&
                movie.externalImages[0].name == "Icon_Heat" &&
                movie.externalImages[0].width == 64 &&
                movie.imports.size() == 1 &&
                movie.imports[0].url == "RaceHud.swf" &&
                movie.imports[0].characterId == 50 &&
                movie.frameLabels.size() == 1 &&
                movie.frameLabels[0].name == "INTRO" &&
                movie.frameLabels[0].spriteId == 100 &&
                movie.scalingGrids.size() == 1 &&
                movie.shapeParseFailures == 0,
            "GfxMovie translator parses image/import/label/grid");
        const sdie::gfx::Shape* shape = movie.shape(6);
        passed &= check(
            shape != nullptr && shape->fillStyles.size() == 1 &&
                shape->fillStyles[0].type == 0x40 &&
                shape->fillStyles[0].bitmapId == 5 &&
                shape->edges.size() == 5 &&
                nearly(shape->bounds[2], 1280),
            "GfxMovie shape bitmap fill + edges");
        // Display list at frame 0.
        const auto list = sdie::gfx::evaluateDisplayList(movie, 0);
        const auto* hud = sdie::gfx::findNode(list, "mc_hud");
        const auto* icon = sdie::gfx::findNode(list, "icon");
        const auto* race = sdie::gfx::findNode(list, "mc_race");
        const auto* mask = sdie::gfx::findNode(list, "mask");
        const auto* clipped = sdie::gfx::findNode(list, "clipped");
        passed &= check(
            list.success && list.orphanMoves == 0 && hud != nullptr &&
                icon != nullptr && icon->path == "mc_hud/icon" &&
                nearly(icon->worldMatrix.tx, 1200) &&
                nearly(icon->worldMatrix.ty, 2300) &&
                icon->hasSubtreeBounds &&
                nearly(icon->subtreeBounds[2], 2480) &&
                nearly(icon->subtreeBounds[3], 3580) &&
                hud->hasSubtreeBounds &&
                nearly(hud->subtreeBounds[0], 1200),
            "GfxMovie display list composes sprite transforms");
        passed &= check(
            race != nullptr &&
                race->kind == sdie::gfx::CharacterKind::Import &&
                race->blendMode == 3 && mask != nullptr &&
                mask->isMask && clipped != nullptr &&
                clipped->clippedByPath == "mask",
            "GfxMovie import node, blend mode, mask clipping");
        // Move-merge: Advance reaches the sprite's frame-1
        // alpha fade; FirstFrame keeps the authored state.
        const auto advanced = sdie::gfx::evaluateDisplayList(
            movie, 1, sdie::gfx::SpriteFrameMode::Advance);
        const auto* faded = sdie::gfx::findNode(advanced, "icon");
        const auto firstFrame =
            sdie::gfx::evaluateDisplayList(movie, 1);
        const auto* unfaded =
            sdie::gfx::findNode(firstFrame, "icon");
        passed &= check(
            faded != nullptr && nearly(faded->alpha, 0.5F) &&
                nearly(faded->worldMatrix.tx, 1200) &&
                unfaded != nullptr && nearly(unfaded->alpha, 1.0F),
            "GfxMovie move placement merges alpha, keeps matrix");
        // Anchor bridge in stage points.
        float anchor[8] = {};
        passed &= check(
            sdie_gfx_anchor(chunk.data(), chunk.size(), "mc_hud",
                            anchor) == 1 &&
                nearly(anchor[0], 50.0F) &&
                nearly(anchor[1], 100.0F) &&
                nearly(anchor[2], 60.0F) &&
                nearly(anchor[7], 1.0F) &&
                sdie_gfx_anchor(chunk.data(), chunk.size(),
                                "no_such_instance", anchor) == 0,
            "GfxMovie anchor bridge stage points");
    }

    // ---- Story/intro Teil C regressions ----
    {
        using namespace sdie::story;
        SaveState save;
        // Vendor Extortion locked until intro chain done.
        passed &= check(!isAvailable(save, 0),
                        "VE locked before intro chain");
        save.introCompletedMask = kIntroAllDone;
        passed &= check(isAvailable(save, 0),
                        "VE available after intro chain");
        MissionProgress progress;
        passed &= check(startMission(save, 0, progress) &&
                            save.activeMission == 0 &&
                            missionState(save, 0) ==
                                MissionState::Active,
                        "startMission records active in save");
        // Defeat far from marker must not advance (step 0 is Reach;
        // use a fabricated progress on the Defeat step 8).
        progress.stepIndex = 8;
        save.activeStep = 8;
        ObjectiveEvent far;
        far.kind = ObjectiveKind::Defeat;
        far.amount = 99;
        far.playerPos[0] = 0;
        far.playerPos[1] = 0;
        passed &= check(advanceObjective(save, progress, far) ==
                                AdvanceResult::Ignored &&
                            progress.counter == 0,
                        "defeat far from marker ignored");
        ObjectiveEvent nearEvent = far;
        nearEvent.playerPos[0] = 1136.2F;
        nearEvent.playerPos[1] = -244.1F;
        passed &= check(advanceObjective(save, progress, nearEvent) ==
                            AdvanceResult::StepAdvanced,
                        "defeat inside marker advances");
        // Save v2 roundtrip + corrupt active step rejected.
        std::uint8_t blob[kSaveStateBytes] = {};
        passed &= check(serializeSave(save, blob, sizeof(blob)),
                        "save v2 serializes");
        SaveState loaded;
        passed &= check(deserializeSave(blob, sizeof(blob), loaded) &&
                            loaded.introCompletedMask == kIntroAllDone &&
                            loaded.activeMission == 0,
                        "save v2 roundtrip keeps intro mask");
        SaveState corrupt = save;
        corrupt.activeStep = 63;
        passed &= check(!serializeSave(corrupt, blob, sizeof(blob)),
                        "save with step past end rejected");
        // Intro sequencer order + mask boundaries.
        using namespace sdie::intro;
        IntroProgress intro;
        passed &= check(currentSlice(intro) != nullptr &&
                            std::strcmp(currentSlice(intro)->mission,
                                        "M_STARTER") == 0 &&
                            introMaskFor(intro) == 0,
                        "intro starts at M_STARTER");
        while (currentSlice(intro) != nullptr &&
               std::strcmp(currentSlice(intro)->mission, "M_VE") != 0) {
            advanceSlice(intro);
        }
        passed &= check(introMaskFor(intro) == kIntroAllDone,
                        "intro mask complete before M_VE");
        // Minimap math shared formula.
        float px = 0;
        float py = 0;
        worldToMapPixel(1039.0F, -240.0F, px, py);
        int chipX = 0;
        int chipY = 0;
        chipOriginForPixel(px, py, chipX, chipY);
        passed &= check(px > 2200 && px < 2300 && chipX % 256 == 0 &&
                            chipY % 256 == 0,
                        "minimap pixel + chip origin");
        float outDx = 0;
        float outDy = 0;
        passed &= check(clampBlipOffset(300, 400, 100, outDx, outDy) &&
                            nearly(std::sqrt(outDx * outDx +
                                             outDy * outDy),
                                   100.0F),
                        "blip clamps to ring");
    }

    // ---- FINAL RESET: honest frame times + NaN guards ----
    {
        sdie::FrameStats stats;
        // 95 frames at 16 ms, 5 hitches at 50 ms: average FPS
        // looks fine (~56), p95/worst/over-budget expose it.
        for (int i = 0; i < 95; ++i) stats.addFrame(16.0);
        for (int i = 0; i < 5; ++i) stats.addFrame(50.0);
        passed &= check(stats.sampleCount() == 100 &&
                            nearly(static_cast<float>(
                                       stats.percentileFrameTimeMilliseconds(0.95)),
                                   16.0F) &&
                            nearly(static_cast<float>(
                                       stats.percentileFrameTimeMilliseconds(1.0)),
                                   50.0F) &&
                            nearly(static_cast<float>(
                                       stats.worstFrameTimeMilliseconds()),
                                   50.0F) &&
                            stats.framesOverBudget() == 5 &&
                            stats.onePercentLowFramesPerSecond() < 25.0,
                        "frame stats expose hitches behind average");
        stats.addFrame(std::nan(""));
        stats.addFrame(-1.0);
        passed &= check(stats.sampleCount() == 100,
                        "frame stats reject NaN/negative");
        sdie::FrameStats empty;
        passed &= check(empty.percentileFrameTimeMilliseconds(0.95) == 0 &&
                            empty.framesOverBudget() == 0,
                        "frame stats empty is zero, not NaN");

        // NaN frame time must not poison the governor forever.
        sdie::DynamicResolutionController governor;
        passed &= check(!governor.addFrameTime(std::nan("")) &&
                            std::isfinite(
                                governor.smoothedFrameTimeMilliseconds()),
                        "dynamic resolution rejects NaN frame");
        bool changed = false;
        for (int i = 0; i < 90; ++i) {
            changed = governor.addFrameTime(33.0F) || changed;
        }
        passed &= check(changed && governor.scale() < 1.0F,
                        "dynamic resolution still reacts after NaN");
        sdie::DynamicResolutionController broken(
            std::nan(""), std::nan(""), std::nan(""));
        passed &= check(std::isfinite(broken.scale()) &&
                            broken.scale() > 0.0F &&
                            broken.scale() <= 1.0F,
                        "dynamic resolution sanitises NaN parameters");

        // Audio guards: min >= max, NaN cadence/stride.
        passed &= check(sdie::distanceGain(80.0F, 100.0F, 60.0F) == 0.0F &&
                            sdie::distanceGain(10.0F, 100.0F, 60.0F) > 0.0F &&
                            sdie::distanceGain(10.0F, 100.0F, 60.0F) <= 1.0F,
                        "distance gain with min >= max stays sane");
        sdie::FootstepCadence cadence;
        passed &= check(cadence.update(std::nan(""), 3.0F, true,
                                       false) == 0 &&
                            cadence.accumulatedMeters == 0.0F &&
                            cadence.update(1.2F, 3.4F, true, false) >= 1,
                        "footstep cadence recovers from NaN delta");
        passed &= check(std::isfinite(
                            sdie::footstepStrideMeters(std::nan(""))),
                        "footstep stride finite for NaN speed");
    }

    if (!passed) return 1;
    std::cout << "UiAudioTests: all checks passed\n";
    return 0;
}
