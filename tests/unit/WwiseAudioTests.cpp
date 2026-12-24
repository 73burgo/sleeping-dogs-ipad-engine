// Unit tests for sdie/WwiseAudio.hpp. All fixtures are synthetic and
// constructed in this file; no game data is used. This file is not yet
// wired into CMake (the build files are owned by a separate change);
// build and run it directly with g++ -std=c++20, the engine/core/include
// include path, engine/core/src/WwiseAudio.cpp and this file.

#include "sdie/AudioPlayback.hpp"
#include "sdie/WwiseAudio.hpp"
#include "sdie/WwiseHirc.hpp"

#include <array>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

namespace {

int failures = 0;
int checks = 0;

void check(bool condition, std::string_view message) {
    ++checks;
    if (!condition) {
        ++failures;
        std::cerr << "FAILED: " << message << '\n';
    }
}

void appendU16(std::vector<std::uint8_t>& out, std::uint16_t value) {
    out.push_back(static_cast<std::uint8_t>(value & 0xFFU));
    out.push_back(static_cast<std::uint8_t>((value >> 8) & 0xFFU));
}

void appendU32(std::vector<std::uint8_t>& out, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) {
        out.push_back(static_cast<std::uint8_t>((value >> (i * 8)) & 0xFFU));
    }
}

void appendFourCc(std::vector<std::uint8_t>& out, const char* fourCc) {
    out.insert(out.end(), fourCc, fourCc + 4);
}

void appendChunk(std::vector<std::uint8_t>& out, const char* fourCc,
                 const std::vector<std::uint8_t>& payload) {
    appendFourCc(out, fourCc);
    appendU32(out, static_cast<std::uint32_t>(payload.size()));
    out.insert(out.end(), payload.begin(), payload.end());
    if ((payload.size() & 1U) != 0) {
        out.push_back(0);
    }
}

// LSB-first bit writer for building setup payloads bit by bit.
struct BitWriter {
    std::vector<std::uint8_t> bytes;
    std::size_t pos = 0;

    void write(std::uint32_t value, std::uint32_t bits) {
        for (std::uint32_t i = 0; i < bits; ++i) {
            if ((pos >> 3) >= bytes.size()) {
                bytes.push_back(0);
            }
            if (((value >> i) & 1U) != 0) {
                bytes[pos >> 3] = static_cast<std::uint8_t>(
                    bytes[pos >> 3] | static_cast<std::uint8_t>(1U << (pos & 7)));
            }
            ++pos;
        }
    }
};

// Smallest valid stripped setup payload: one codebook (id 7), one
// partition-less floor, one residue, one mapping, two modes.
std::vector<std::uint8_t> makeSetupPayload() {
    BitWriter writer;
    writer.write(0, 8);  // codebook count - 1
    writer.write(7, 10); // codebook id
    writer.write(0, 6);  // floor count - 1
    writer.write(0, 5);  // floor partitions
    writer.write(0, 2);  // floor multiplier - 1
    writer.write(4, 4);  // floor range bits
    writer.write(0, 6);  // residue count - 1
    writer.write(1, 2);  // residue type (stripped to 2 bits)
    writer.write(0, 24); // residue begin
    writer.write(128, 24); // residue end
    writer.write(31, 24);  // residue partition size - 1
    writer.write(0, 6);    // classifications - 1
    writer.write(0, 8);    // classbook
    writer.write(0, 3);    // cascade low bits
    writer.write(0, 1);    // cascade high-bits flag
    writer.write(0, 6);    // mapping count - 1
    writer.write(0, 1);    // has submaps
    writer.write(0, 1);    // square polar
    writer.write(0, 2);    // reserved
    writer.write(0, 8);    // submap time configuration
    writer.write(0, 8);    // submap floor
    writer.write(0, 8);    // submap residue
    writer.write(1, 6);    // mode count - 1
    writer.write(0, 1);    // mode 0: short block
    writer.write(0, 8);    // mode 0: mapping
    writer.write(1, 1);    // mode 1: long block
    writer.write(0, 8);    // mode 1: mapping
    return writer.bytes;
}

// One minimal standard Vorbis codebook as a bit stream.
std::vector<std::uint8_t> makeCodebookBits(std::size_t& bitCount) {
    BitWriter writer;
    writer.write(0x564342, 24); // sync
    writer.write(1, 16);        // dimensions
    writer.write(1, 24);        // entries
    writer.write(0, 1);         // ordered lengths
    writer.write(0, 1);         // sparse
    writer.write(0, 5);         // codeword length - 1
    writer.write(0, 4);         // lookup type
    bitCount = writer.pos;
    return writer.bytes;
}

struct WemOptions {
    std::uint16_t channels = 1;
    std::uint32_t sampleRate = 44100;
    std::uint32_t sampleCount = 2100;
    std::uint16_t endTrim = 76;
    std::size_t seekTableBytes = 0;
    bool withLabel = false;
    bool withLoop = false;
};

// Builds a synthetic Vorbis WEM. Audio packets are 4 bytes each; the
// first bit of each packet is its mode (short/long).
std::vector<std::uint8_t> makeWem(const std::vector<int>& modes,
                                  const WemOptions& options = {}) {
    const std::vector<std::uint8_t> setupPayload = makeSetupPayload();
    std::vector<std::uint8_t> data;
    data.insert(data.end(), options.seekTableBytes, 0xAB);
    const std::size_t setupOffset = data.size();
    appendU16(data, static_cast<std::uint16_t>(setupPayload.size()));
    data.insert(data.end(), setupPayload.begin(), setupPayload.end());
    const std::size_t firstAudio = data.size();
    std::uint16_t maxPacket = 0;
    for (int mode : modes) {
        std::vector<std::uint8_t> packet(4, 0x55);
        packet[0] = static_cast<std::uint8_t>((packet[0] & 0xFEU) |
                                              static_cast<std::uint8_t>(mode));
        appendU16(data, static_cast<std::uint16_t>(packet.size()));
        data.insert(data.end(), packet.begin(), packet.end());
        maxPacket = 4;
    }

    std::vector<std::uint8_t> fmt(66, 0);
    const auto put16 = [&](std::size_t at, std::uint16_t value) {
        fmt[at] = static_cast<std::uint8_t>(value & 0xFFU);
        fmt[at + 1] = static_cast<std::uint8_t>((value >> 8) & 0xFFU);
    };
    const auto put32 = [&](std::size_t at, std::uint32_t value) {
        for (int i = 0; i < 4; ++i) {
            fmt[at + static_cast<std::size_t>(i)] =
                static_cast<std::uint8_t>((value >> (i * 8)) & 0xFFU);
        }
    };
    put16(0, 0xFFFF);
    put16(2, options.channels);
    put32(4, options.sampleRate);
    put32(8, 9470);
    put16(16, 48);
    put16(18, 16);
    put32(20, 0x4);
    put32(24, options.sampleCount);
    put32(28, static_cast<std::uint32_t>(2 + setupPayload.size()));
    put32(32, static_cast<std::uint32_t>(data.size() - setupOffset));
    put16(38, options.endTrim);
    put32(40, static_cast<std::uint32_t>(setupOffset));
    put32(44, static_cast<std::uint32_t>(firstAudio));
    put16(48, maxPacket);
    put16(50, options.endTrim);
    fmt[64] = 8;  // 256
    fmt[65] = 11; // 2048

    std::vector<std::uint8_t> body;
    appendFourCc(body, "WAVE");
    appendChunk(body, "fmt ", fmt);
    if (options.withLabel) {
        std::vector<std::uint8_t> list;
        appendFourCc(list, "adtl");
        std::vector<std::uint8_t> labl;
        appendU32(labl, 1);
        const char text[] = "Synthetic.Label.001";
        labl.insert(labl.end(), text, text + sizeof(text));
        appendChunk(list, "labl", labl);
        appendChunk(body, "LIST", list);
    }
    if (options.withLoop) {
        std::vector<std::uint8_t> smpl(36 + 24, 0);
        const auto smpl32 = [&](std::size_t at, std::uint32_t value) {
            for (int i = 0; i < 4; ++i) {
                smpl[at + static_cast<std::size_t>(i)] =
                    static_cast<std::uint8_t>((value >> (i * 8)) & 0xFFU);
            }
        };
        smpl32(28, 1);   // loop count
        smpl32(44, 100); // loop start
        smpl32(48, 2000); // loop end
        appendChunk(body, "smpl", smpl);
    }
    appendChunk(body, "data", data);

    std::vector<std::uint8_t> wem;
    appendFourCc(wem, "RIFF");
    appendU32(wem, static_cast<std::uint32_t>(body.size()));
    wem.insert(wem.end(), body.begin(), body.end());
    return wem;
}

std::vector<std::uint8_t> makePck() {
    // Language section: "sfx" (id 0), "english(us)" (id 1), UTF-16LE.
    std::vector<std::uint8_t> languages;
    appendU32(languages, 2);
    const std::size_t entriesAt = languages.size();
    languages.insert(languages.end(), 16, 0);
    const auto appendUtf16 = [&](const char* text) {
        const std::size_t at = languages.size();
        for (const char* p = text; *p != '\0'; ++p) {
            appendU16(languages, static_cast<std::uint16_t>(*p));
        }
        appendU16(languages, 0);
        return at;
    };
    const std::size_t sfxAt = appendUtf16("sfx");
    const std::size_t englishAt = appendUtf16("english(us)");
    const auto setEntry = [&](std::size_t index, std::size_t stringAt,
                              std::uint32_t id) {
        const std::size_t at = entriesAt + index * 8;
        for (int i = 0; i < 4; ++i) {
            languages[at + static_cast<std::size_t>(i)] =
                static_cast<std::uint8_t>((stringAt >> (i * 8)) & 0xFFU);
            languages[at + 4 + static_cast<std::size_t>(i)] =
                static_cast<std::uint8_t>((id >> (i * 8)) & 0xFFU);
        }
    };
    setEntry(0, englishAt, 1);
    setEntry(1, sfxAt, 0);

    const auto entrySection = [](const std::vector<std::array<std::uint32_t, 6>>& entries) {
        std::vector<std::uint8_t> section;
        appendU32(section, static_cast<std::uint32_t>(entries.size()));
        for (const auto& entry : entries) {
            for (std::uint32_t field : entry) {
                appendU32(section, field);
            }
        }
        return section;
    };
    const std::vector<std::uint8_t> banks =
        entrySection({{3176271, 1, 112763, 0, 100000, 0}});
    const std::vector<std::uint8_t> streams = entrySection(
        {{100753, 1, 16641, 0, 200000, 1}, {129282, 1, 9270, 0, 300000, 0}});

    std::vector<std::uint8_t> pck;
    appendFourCc(pck, "AKPK");
    appendU32(pck, static_cast<std::uint32_t>(16 + languages.size() +
                                              banks.size() + streams.size()));
    appendU32(pck, 1);
    appendU32(pck, static_cast<std::uint32_t>(languages.size()));
    appendU32(pck, static_cast<std::uint32_t>(banks.size()));
    appendU32(pck, static_cast<std::uint32_t>(streams.size()));
    pck.insert(pck.end(), languages.begin(), languages.end());
    pck.insert(pck.end(), banks.begin(), banks.end());
    pck.insert(pck.end(), streams.begin(), streams.end());
    return pck;
}

void testPckIndex() {
    const std::vector<std::uint8_t> pck = makePck();
    const sdie::WwisePckIndex index =
        sdie::parseWwisePckIndex(pck.data(), pck.size());
    check(index.success, "synthetic AKPK parses");
    check(index.version == 1, "AKPK version");
    check(index.headerBytes == pck.size(), "AKPK header size");
    check(index.languages.size() == 2, "AKPK language count");
    check(index.languages[0].id == 1 &&
              index.languages[0].name == "english(us)",
          "AKPK first language");
    check(index.languages[1].id == 0 && index.languages[1].name == "sfx",
          "AKPK second language");
    check(index.banks.size() == 1 && index.streams.size() == 2,
          "AKPK entry counts");
    const sdie::WwisePckEntry* voice = sdie::findWwiseStream(index, 100753);
    check(voice != nullptr && voice->offset == 200000 &&
              voice->size == 16641 && voice->languageId == 1,
          "find stream by id");
    check(sdie::findWwiseStream(index, 100753, 0) == nullptr,
          "find stream by id and wrong language");
    check(sdie::findWwiseBank(index, 3176271) != nullptr, "find bank by id");
    check(sdie::findWwiseStream(index, 42) == nullptr, "missing stream");

    check(!sdie::parseWwisePckIndex(pck.data(), 10).success,
          "truncated AKPK rejected");
    std::vector<std::uint8_t> broken = pck;
    broken[0] = 'X';
    check(!sdie::parseWwisePckIndex(broken.data(), broken.size()).success,
          "bad AKPK magic rejected");
}

void testBankIndex() {
    std::vector<std::uint8_t> bank;
    std::vector<std::uint8_t> bkhd;
    appendU32(bkhd, 65);
    appendU32(bkhd, 3176271);
    appendU32(bkhd, 0);
    appendU32(bkhd, 1);
    appendChunk(bank, "BKHD", bkhd);

    const std::vector<std::uint8_t> wem = makeWem({0, 1});
    std::vector<std::uint8_t> didx;
    appendU32(didx, 360524940);
    appendU32(didx, 0);
    appendU32(didx, static_cast<std::uint32_t>(wem.size()));
    appendU32(didx, 98090005);
    appendU32(didx, static_cast<std::uint32_t>(wem.size()));
    appendU32(didx, static_cast<std::uint32_t>(wem.size()));
    appendChunk(bank, "DIDX", didx);

    std::vector<std::uint8_t> data = wem;
    data.insert(data.end(), wem.begin(), wem.end());
    appendChunk(bank, "DATA", data);
    appendChunk(bank, "HIRC", {1, 0, 0, 0});

    const sdie::WwiseBankIndex index =
        sdie::parseWwiseBank(bank.data(), bank.size());
    check(index.success, "synthetic bank parses");
    check(index.version == 65 && index.bankId == 3176271, "bank header");
    check(index.hasHirc, "bank HIRC reported");
    check(index.media.size() == 2, "bank media count");
    check(index.media[0].id == 360524940 &&
              std::memcmp(bank.data() + index.media[0].offsetInBank, "RIFF",
                          4) == 0,
          "first embedded media points at RIFF");
    check(index.media[1].offsetInBank ==
              index.media[0].offsetInBank + wem.size(),
          "second embedded media offset");
    check(!sdie::parseWwiseBank(bank.data(), bank.size() - 1).success,
          "truncated bank rejected");
}

void testWemAndSetup() {
    WemOptions options;
    options.withLabel = true;
    options.withLoop = true;
    options.seekTableBytes = 16;
    const std::vector<std::uint8_t> wem = makeWem({0, 1, 1, 0}, options);
    const sdie::WwiseWemInfo info = sdie::parseWwiseWem(wem.data(), wem.size());
    check(info.success, "synthetic WEM parses");
    check(info.isVorbis() && info.channels == 1 && info.sampleRate == 44100,
          "WEM format fields");
    check(info.sampleCount == 2100 && info.endTrim == 76, "WEM sample count");
    check(info.blockSizeShort == 256 && info.blockSizeLong == 2048,
          "WEM block sizes");
    check(info.hasSeekTable && info.setupOffsetInData == 16, "WEM seek table");
    check(info.codebookIds.size() == 1 && info.codebookIds[0] == 7,
          "WEM codebook ids");
    check(info.labels.size() == 1 && info.labels[0] == "Synthetic.Label.001",
          "WEM cue label");
    check(info.hasLoop && info.loopStart == 100 && info.loopEnd == 2000,
          "WEM loop points");
    check(!info.truncated, "WEM not truncated");

    const std::vector<std::uint8_t> payload = makeSetupPayload();
    const sdie::WwiseSetupInfo setup =
        sdie::parseWwiseSetupPayload(payload.data(), payload.size(), 1);
    check(setup.success, "synthetic setup payload parses");
    check(setup.floorCount == 1 && setup.residueCount == 1 &&
              setup.mappingCount == 1 && setup.modeCount == 2,
          "setup section counts");
    check(setup.residueTypes.size() == 1 && setup.residueTypes[0] == 1,
          "setup residue type");
    check(setup.modeLongBlock.size() == 2 && !setup.modeLongBlock[0] &&
              setup.modeLongBlock[1],
          "setup modes");

    std::vector<std::uint8_t> trailing = payload;
    trailing.push_back(0);
    check(!sdie::parseWwiseSetupPayload(trailing.data(), trailing.size(), 1)
               .success,
          "setup payload with trailing byte rejected");
}

void testSetupReconstruction() {
    const std::vector<std::uint8_t> wem = makeWem({0, 1});
    std::size_t codebookBitCount = 0;
    const std::vector<std::uint8_t> codebookBits =
        makeCodebookBits(codebookBitCount);
    const sdie::WwisePacketResult setup =
        sdie::reconstructWwiseSetupPacketWithCodebooks(
            wem.data(), wem.size(), codebookBits.data(), codebookBitCount);
    check(setup.success, "setup reconstruction succeeds");
    check(setup.packet.size() > 7 &&
              std::memcmp(setup.packet.data(), "\x05vorbis", 7) == 0,
          "reconstructed setup header");
    check(setup.packet[7] == 0, "reconstructed codebook count");

    // The unknown id list [7] must not match an embedded template.
    check(!sdie::reconstructWwiseSetupPacket(wem.data(), wem.size()).success,
          "unknown codebook template rejected");
}

void testPacketChainAndReconstruction() {
    const std::vector<std::uint8_t> wem = makeWem({0, 1, 1, 0});
    std::vector<sdie::WwiseAudioPacket> packets;
    const sdie::WwisePacketChainInfo chain =
        sdie::walkWwiseAudioPackets(wem.data(), wem.size(), &packets);
    check(chain.success, "packet chain walks");
    check(chain.packetCount == 4 && chain.longBlockCount == 2,
          "packet chain counts");
    // (256+2048)/4 + (2048+2048)/4 + (2048+256)/4 = 2176 = 2100 + 76.
    check(chain.totalPacketSamples == 2176, "packet chain sample total");
    check(packets.size() == 4 && packets[0].granulePosition == 0 &&
              packets[1].granulePosition == 576 &&
              packets[3].granulePosition == 2176,
          "packet granule positions");
    check(chain.endsExactlyAtDataEnd, "packet chain ends at data end");

    // Long packet, previous short, next long: bits become
    // type0, mode1, prev0, next1, then the original payload from bit 1.
    const std::uint8_t payload[2] = {0x01, 0x00};
    const sdie::WwisePacketResult audio =
        sdie::reconstructWwiseAudioPacket(payload, sizeof(payload), true,
                                          false, true);
    check(audio.success, "audio packet reconstruction succeeds");
    check(audio.packet.size() == 3 && audio.packet[0] == 0b00001010 &&
              audio.packet[1] == 0 && audio.packet[2] == 0,
          "audio packet window flags inserted");

    std::vector<std::uint8_t> broken = wem;
    broken.pop_back();
    check(!sdie::walkWwiseAudioPackets(broken.data(), broken.size(), nullptr)
               .success,
          "truncated packet chain rejected");
}

void testCodebookTemplates() {
    check(sdie::wwiseCodebookTemplateCount() == 10, "template count");
    for (std::size_t i = 0; i < sdie::wwiseCodebookTemplateCount(); ++i) {
        const sdie::WwiseCodebookTemplateInfo info =
            sdie::wwiseCodebookTemplateInfo(i);
        check(info.codebookCount >= 34 && info.codebookCount <= 44 &&
                  info.codebookBitCount > 20000,
              "template metadata plausible");
    }
    const std::uint16_t monoQ4[] = {
        38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 62, 63, 64, 65,
        66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 224, 214, 215, 216,
        217, 218, 219, 220, 221, 222, 223, 213};
    const char* name = sdie::findWwiseCodebookTemplate(
        monoQ4, sizeof(monoQ4) / sizeof(monoQ4[0]));
    check(name != nullptr && std::string(name) == "MonoQ4",
          "MonoQ4 template lookup");
    const std::uint16_t unknown[] = {1, 2, 3};
    check(sdie::findWwiseCodebookTemplate(unknown, 3) == nullptr,
          "unknown template lookup");
}

void testPcmWem() {
    std::vector<std::uint8_t> fmt(40, 0);
    fmt[0] = 0xFE;
    fmt[1] = 0xFF; // WAVE_FORMAT_EXTENSIBLE
    fmt[2] = 1;    // mono
    const std::uint32_t rate = 44100;
    for (int i = 0; i < 4; ++i) {
        fmt[4 + static_cast<std::size_t>(i)] =
            static_cast<std::uint8_t>((rate >> (i * 8)) & 0xFFU);
    }
    fmt[14] = 16; // bits per sample
    std::vector<std::uint8_t> body;
    appendFourCc(body, "WAVE");
    appendChunk(body, "fmt ", fmt);
    appendChunk(body, "data", std::vector<std::uint8_t>(100, 0));
    std::vector<std::uint8_t> wem;
    appendFourCc(wem, "RIFF");
    appendU32(wem, static_cast<std::uint32_t>(body.size()));
    wem.insert(wem.end(), body.begin(), body.end());

    const sdie::WwiseWemInfo info = sdie::parseWwiseWem(wem.data(), wem.size());
    check(info.success && info.isPcm16() && !info.isVorbis(), "PCM WEM");
    check(info.sampleCount == 50, "PCM WEM sample count");
    check(!sdie::buildWwiseOggStream(wem.data(), wem.size()).success,
          "PCM WEM has no Ogg reconstruction");
}


// Gameplay audio hooks (2.5.0): cue catalog + footstep cadence.
// Event names were verified offline against the real SFX.pck
// (hash exists as an Event and resolves to media); here we only
// pin the catalog, hashing and cadence logic.
void testGameplayAudioCues() {
    using namespace sdie;
    const int cueCount = static_cast<int>(GameAudioCue::Count);
    check(cueCount == 19, "gameplay cue count");
    for (int i = 0; i < cueCount; ++i) {
        const char* event =
            gameAudioCueEvent(static_cast<GameAudioCue>(i));
        check(event != nullptr && event[0] != '\0', "cue has event");
        check(wwiseIdHash(event) != 0, "cue event hashes");
        check(gameAudioCueMinInterval(static_cast<GameAudioCue>(i)) >=
                  0.0F,
              "cue interval sane");
    }
    check(gameAudioCueEvent(GameAudioCue::Footstep) != nullptr &&
              std::string(gameAudioCueEvent(GameAudioCue::Footstep)) ==
                  "PLAY_FOOTSTEPS",
          "footstep event");
    check(std::string(gameAudioCueEvent(GameAudioCue::PunchHit)) ==
              "play_punch_face",
          "punch hit event");
    check(std::string(gameAudioCueEvent(GameAudioCue::MissionComplete)) ==
              "play_success",
          "mission complete sting event");
    check(gameAudioCueEvent(static_cast<GameAudioCue>(99)) == nullptr,
          "bad cue rejected");
    check(std::string(vehicleEngineEvent("suv")) == "play_suv_engine",
          "suv engine event");
    check(std::string(vehicleEngineEvent("truck")) ==
              "play_truck_engine",
          "truck engine event");
    check(std::string(vehicleEngineEvent("unknown")) ==
              "play_suv_engine",
          "engine fallback");
    check(std::string(vehicleEngineEvent(nullptr)) ==
              "play_suv_engine",
          "engine null fallback");

    // Cadence: walking 3.4 m/s for 3 s covers ~10.2 m at ~1.16 m
    // stride -> 8 steps (first step after one full stride).
    FootstepCadence cadence;
    int steps = 0;
    for (int frame = 0; frame < 180; ++frame) {
        steps += cadence.update(3.4F / 60.0F, 3.4F, true, false);
    }
    check(steps >= 7 && steps <= 9, "walk cadence steps");
    // Sprint stride is longer: fewer steps per metre.
    check(footstepStrideMeters(7.6F) > footstepStrideMeters(3.4F),
          "sprint stride longer");
    check(footstepStrideMeters(0.0F) >= 0.7F &&
              footstepStrideMeters(30.0F) <= 2.0F,
          "stride clamped");
    // No steps standing, airborne, or driving; state resets.
    FootstepCadence idle;
    check(idle.update(1.0F, 0.0F, true, false) == 0, "no idle step");
    check(idle.update(1.0F, 3.4F, false, false) == 0, "no air step");
    check(idle.update(1.0F, 3.4F, true, true) == 0, "no driving step");
    check(idle.accumulatedMeters == 0.0F, "cadence reset");
    // Teleport/hitch is capped, never a burst.
    FootstepCadence hitch;
    check(hitch.update(100.0F, 3.4F, true, false) <= 2,
          "hitch step cap");
    // C bridge mirrors the C++ cadence.
    float accumulated = 0.0F;
    int bridgeSteps = 0;
    for (int frame = 0; frame < 180; ++frame) {
        bridgeSteps += sdie_footstep_update(&accumulated, 3.4F / 60.0F,
                                            3.4F, 1, 0);
    }
    check(bridgeSteps == steps, "footstep bridge matches");
    check(sdie_audio_cue_event(0) != nullptr &&
              sdie_audio_cue_event(99) == nullptr,
          "cue bridge bounds");
}

} // namespace

int main() {
    testPckIndex();
    testBankIndex();
    testWemAndSetup();
    testSetupReconstruction();
    testPacketChainAndReconstruction();
    testCodebookTemplates();
    testPcmWem();
    testGameplayAudioCues();
    if (failures != 0) {
        std::cerr << failures << " of " << checks << " checks failed\n";
        return 1;
    }
    std::cout << "All " << checks << " WwiseAudio checks passed\n";
    return 0;
}
