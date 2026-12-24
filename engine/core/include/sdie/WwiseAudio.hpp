#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace sdie {

// Clean-room Wwise audio container handling for Sleeping Dogs.
//
// This code was written from the public Vorbis I specification and from
// structural analysis of the user's own game files (see the private audio
// report). It does not contain or use code or data tables from ww2ogg or
// any other Wwise tool, and it embeds no game audio. The only embedded
// data are Vorbis codebook bitstreams regenerated from BSD-licensed
// libvorbis encoder setups by tools/gen_codebooks.py; see the attribution
// note in WwiseAudio.cpp.
//
// What this provides, in pipeline order:
//   1. AKPK (.pck) index parsing: languages, sound banks, streamed media.
//   2. Sound-bank (.bnk inside a .pck) DIDX/DATA media index parsing.
//   3. WEM (RIFF/WAVE) header parsing, including the Wwise Vorbis
//      metadata block, loop points and cue labels.
//   4. Reconstruction of standard Vorbis packets from a Wwise Vorbis WEM:
//      the stripped setup packet is expanded back to a standard setup
//      packet (codebooks reinserted from the generated tables, omitted
//      fields restored) and each audio packet regains its packet-type
//      bit and, for long blocks, its previous/next window flags.
//   5. Optional Ogg muxing of the reconstructed packets, so the result
//      can be handed to any standard Vorbis decoder (libvorbis,
//      stb_vorbis, ffmpeg) without further container work.
//
// Decoding Vorbis to PCM and deciding which sound an event triggers
// (HIRC) are deliberately out of scope here.

// ---------------------------------------------------------------- AKPK --

struct WwisePckEntry {
    std::uint32_t id = 0;
    // Stored between id and size; 1 in every entry of the analysed files.
    std::uint32_t unknown1 = 0;
    std::uint32_t size = 0;
    // Stored between size and offset; 0 in every analysed entry.
    std::uint32_t unknown0 = 0;
    // Absolute byte offset inside the .pck file. Bank entries point at a
    // BKHD chunk, stream entries at a RIFF/WAVE (WEM) chunk.
    std::uint32_t offset = 0;
    std::uint32_t languageId = 0;
};

struct WwisePckLanguage {
    std::uint32_t id = 0;
    std::string name; // UTF-16LE in the file, converted to UTF-8 here.
};

struct WwisePckIndex {
    bool success = false;
    std::string error;
    std::uint32_t version = 0;
    // Byte offset where the header sections end (8 + stored header size).
    std::size_t headerBytes = 0;
    std::vector<WwisePckLanguage> languages;
    std::vector<WwisePckEntry> banks;
    std::vector<WwisePckEntry> streams;
};

// Parses an AKPK header. `data` may be the whole file or just its first
// bytes, as long as it covers the complete header (headerBytes in the
// result); entry offsets are absolute and are not validated against
// `dataSize`, so a header-only slice is accepted.
[[nodiscard]] WwisePckIndex parseWwisePckIndex(const std::uint8_t* data,
                                               std::size_t dataSize);

// First stream entry with this id, or nullptr. Ids can repeat across
// languages; use the language overload when that matters.
[[nodiscard]] const WwisePckEntry* findWwiseStream(const WwisePckIndex& index,
                                                   std::uint32_t id) noexcept;
[[nodiscard]] const WwisePckEntry* findWwiseStream(const WwisePckIndex& index,
                                                   std::uint32_t id,
                                                   std::uint32_t languageId) noexcept;
[[nodiscard]] const WwisePckEntry* findWwiseBank(const WwisePckIndex& index,
                                                 std::uint32_t id) noexcept;

// ---------------------------------------------------------------- bank --

struct WwiseBankMedia {
    std::uint32_t id = 0;
    // Byte offset of the embedded WEM relative to the start of the bank.
    std::size_t offsetInBank = 0;
    std::uint32_t size = 0;
};

struct WwiseBankIndex {
    bool success = false;
    std::string error;
    std::uint32_t version = 0; // BKHD version (65, add-on bank 62).
    std::uint32_t bankId = 0;
    bool hasHirc = false;
    std::vector<WwiseBankMedia> media; // DIDX entries, in file order.
};

// Parses the chunk directory of one sound bank (the bytes a bank entry of
// the AKPK index points at). Only BKHD/DIDX/DATA are interpreted; HIRC
// presence is reported but its objects are not decoded here.
[[nodiscard]] WwiseBankIndex parseWwiseBank(const std::uint8_t* data,
                                            std::size_t dataSize);

// ----------------------------------------------------------------- WEM --

inline constexpr std::uint16_t wwiseFormatVorbis = 0xFFFF;
inline constexpr std::uint16_t wwiseFormatPcmExtensible = 0xFFFE;

struct WwiseWemInfo {
    bool success = false;
    std::string error;

    std::uint16_t formatTag = 0;
    std::uint16_t channels = 0;
    std::uint32_t sampleRate = 0;
    std::uint32_t avgBytesPerSecond = 0;
    std::uint16_t bitsPerSample = 0;

    // Location of the RIFF `data` payload inside the WEM buffer.
    std::size_t dataOffset = 0;
    std::size_t dataSize = 0;
    // True when the buffer ends before the declared RIFF/data sizes
    // (prefetch heads embedded in banks). Header fields are still
    // parsed, but the packet chain is incomplete.
    bool truncated = false;

    // Wwise Vorbis metadata (formatTag == wwiseFormatVorbis only).
    std::uint32_t channelMask = 0;
    std::uint64_t sampleCount = 0;
    std::uint32_t endTrim = 0; // Packet samples beyond sampleCount.
    std::uint16_t maxPacketSize = 0;
    std::uint32_t blockSizeShort = 0;
    std::uint32_t blockSizeLong = 0;
    // Inside the `data` payload: an optional seek table, then the setup
    // packet (u16 size prefix + payload), then the audio packet chain
    // (each packet u16 size + payload) up to the end of `data`.
    std::size_t setupOffsetInData = 0;
    std::size_t setupSize = 0; // Including the 2-byte size prefix.
    std::size_t firstAudioOffsetInData = 0;
    bool hasSeekTable = false;
    // External codebook-library ids referenced by the stripped setup
    // packet, in setup order. Empty for non-Vorbis WEMs.
    std::vector<std::uint16_t> codebookIds;

    // First `smpl` loop, when present.
    bool hasLoop = false;
    std::uint32_t loopStart = 0;
    std::uint32_t loopEnd = 0;

    // Text labels from LIST/adtl `labl`/`note` subchunks, in file order.
    std::vector<std::string> labels;

    // Dialogue cue points (Teil C): RIFF `cue ` chunk entries
    // joined with their LIST/adtl labels by cue id. NIS dialogue
    // streams carry one cue per spoken line
    // (NIS_<SCENE>_<SPEAKER>_<n>) with the exact sample position
    // -- this is the real subtitle/dialogue sync data. Before
    // Teil C only label texts were kept and cue positions/ids
    // were discarded, so subtitle timing had to be invented.
    struct Cue {
        std::uint32_t id = 0;
        std::uint32_t sampleOffset = 0; // in sample frames
        std::string label;              // "" when unlabelled
    };
    std::vector<Cue> cues; // sorted by sampleOffset

    [[nodiscard]] bool isVorbis() const noexcept {
        return formatTag == wwiseFormatVorbis;
    }
    // True for the single plain-PCM flavour found in the game data:
    // WAVE_FORMAT_EXTENSIBLE with 16-bit samples in `data`.
    [[nodiscard]] bool isPcm16() const noexcept {
        return formatTag == wwiseFormatPcmExtensible && bitsPerSample == 16;
    }
};

// Parses one complete WEM buffer (stream entry bytes or embedded bank
// media bytes). For Vorbis WEMs this also reads the codebook id list out
// of the stripped setup packet. It does not walk the audio packet chain;
// use walkWwiseAudioPackets for that.
[[nodiscard]] WwiseWemInfo parseWwiseWem(const std::uint8_t* data,
                                         std::size_t dataSize);

// ------------------------------------------------------- setup packets --

struct WwiseSetupInfo {
    bool success = false;
    std::string error;
    std::vector<std::uint16_t> codebookIds;
    std::uint32_t floorCount = 0;
    std::uint32_t residueCount = 0;
    std::vector<std::uint32_t> residueTypes;
    std::uint32_t mappingCount = 0;
    std::uint32_t modeCount = 0;
    std::vector<bool> modeLongBlock; // Per mode: long (true) or short.
    // Bits consumed by the stripped payload; the remainder of the final
    // byte must be zero padding.
    std::size_t bitLength = 0;
};

// Parses and fully validates a stripped Wwise setup payload (the bytes
// after the u16 size prefix). `channels` is the WEM channel count; the
// mapping section depends on it. Validation walks every floor, residue,
// mapping and mode field and requires the payload to end within the
// final byte.
[[nodiscard]] WwiseSetupInfo parseWwiseSetupPayload(const std::uint8_t* payload,
                                                    std::size_t payloadSize,
                                                    std::uint16_t channels);

struct WwiseCodebookTemplateInfo {
    const char* name = "";
    std::size_t codebookCount = 0;
    std::size_t codebookBitCount = 0;
    // libvorbis encoder setup the codebooks were regenerated from.
    std::uint16_t generatorChannels = 0;
    std::uint32_t generatorSampleRate = 0;
    const char* generatorQuality = "";
};

// Number of embedded codebook templates and access to their metadata.
// Together they cover every codebook id list found in the analysed
// streamed and embedded media.
[[nodiscard]] std::size_t wwiseCodebookTemplateCount() noexcept;
[[nodiscard]] WwiseCodebookTemplateInfo wwiseCodebookTemplateInfo(std::size_t index) noexcept;

// Name of the template whose codebook id list matches exactly, or
// nullptr when the list is unknown (reconstruction then needs explicit
// codebook bits, see below).
[[nodiscard]] const char* findWwiseCodebookTemplate(
    const std::uint16_t* codebookIds, std::size_t codebookCount) noexcept;

struct WwisePacketResult {
    bool success = false;
    std::string error;
    std::vector<std::uint8_t> packet;
};

// Rebuilds the standard Vorbis setup packet (0x05 "vorbis" ...) for a
// Vorbis WEM, using the embedded codebook template that matches its
// codebook id list.
[[nodiscard]] WwisePacketResult reconstructWwiseSetupPacket(
    const std::uint8_t* wemData, std::size_t wemSize);

// Same, with caller-supplied codebook bits: the concatenated standard
// Vorbis codebook definitions for the WEM's id list, as a LSB-first bit
// stream of `codebookBitCount` bits starting at bit 0 of `codebookBits`.
// This is the entry point for id lists the embedded tables do not cover.
[[nodiscard]] WwisePacketResult reconstructWwiseSetupPacketWithCodebooks(
    const std::uint8_t* wemData, std::size_t wemSize,
    const std::uint8_t* codebookBits, std::size_t codebookBitCount);

// ------------------------------------------------------- audio packets --

struct WwiseAudioPacket {
    std::size_t index = 0;
    // Payload location inside the WEM `data` chunk (after its u16 size).
    std::size_t offsetInData = 0;
    std::size_t size = 0;
    bool longBlock = false;
    // Cumulative decoded samples up to and including this packet, before
    // end trimming. The first packet contributes 0 (Vorbis priming);
    // each later packet contributes (previousBlock + thisBlock) / 4.
    std::uint64_t granulePosition = 0;
};

struct WwisePacketChainInfo {
    bool success = false;
    std::string error;
    std::size_t packetCount = 0;
    std::size_t longBlockCount = 0;
    // Sum of (previousBlock + thisBlock) / 4 over packets 2..n. For a
    // complete WEM this equals sampleCount + endTrim, except for some
    // looped embedded WEMs whose stored counts describe the loop.
    std::uint64_t totalPacketSamples = 0;
    bool endsExactlyAtDataEnd = false;
};

// Walks the audio packet chain of a Vorbis WEM, validating that it ends
// exactly at the end of the `data` chunk. When `packets` is non-null it
// receives one entry per packet.
[[nodiscard]] WwisePacketChainInfo walkWwiseAudioPackets(
    const std::uint8_t* wemData, std::size_t wemSize,
    std::vector<WwiseAudioPacket>* packets);

// Rebuilds one standard Vorbis audio packet from a Wwise packet payload:
// inserts the packet-type bit (0) before the mode bit and, for long
// blocks, the previous/next window flags (1 when the neighbouring block
// is long; stream boundaries count as long). The remaining payload bits
// are copied verbatim. `modeCount` is the setup mode count (2 in the
// analysed game data, so the mode number is the single first bit).
[[nodiscard]] WwisePacketResult reconstructWwiseAudioPacket(
    const std::uint8_t* payload, std::size_t payloadSize,
    bool longBlock, bool previousLongBlock, bool nextLongBlock,
    std::uint32_t modeCount = 2);

// ------------------------------------------------------------ Ogg mux --

struct WwiseOggResult {
    bool success = false;
    std::string error;
    std::vector<std::uint8_t> bytes;
    std::uint64_t sampleCount = 0;
    std::size_t audioPacketCount = 0;
};

// Convenience: reconstructs a complete Ogg Vorbis stream (identification,
// comment and setup headers, then all audio packets with granule
// positions; the final page carries the trimmed sample count and the
// end-of-stream flag). Suitable for libvorbis/stb_vorbis memory decoding
// and for offline verification with ffmpeg.
[[nodiscard]] WwiseOggResult buildWwiseOggStream(const std::uint8_t* wemData,
                                                 std::size_t wemSize,
                                                 std::uint32_t serialNumber = 1);

} // namespace sdie
