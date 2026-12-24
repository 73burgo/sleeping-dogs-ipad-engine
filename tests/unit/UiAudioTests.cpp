// Host tests for FULL REPAIR Teil C: Localization, GfxMovie,
// audio settings/3D/downmix/long-form catalog, WEM dialogue
// cues. Synthetic inputs only; real-file evidence is in the
// Teil C report (UI.big/SFX.pck probes, 24.12.2026).

#include "sdie/AudioPlayback.hpp"
#include "sdie/CampaignIntro.hpp"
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

    if (!passed) return 1;
    std::cout << "UiAudioTests: all checks passed\n";
    return 0;
}
