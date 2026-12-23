#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace sdie {

// QCMP ("Quick Compression") payloads used inside Sleeping Dogs BIG
// archives. The format description and LZ opcode semantics implemented here
// were adapted from Gibbed.SleepingDogs by Rick ("gibbed"), distributed
// under the zlib licence. This is an independent, bounds-checked C++
// reimplementation; it is not original work by this project and the
// attribution must be retained. See docs/GAME-DATA-RESEARCH.md.

inline constexpr std::size_t qcmpHeaderSize = 64;
inline constexpr std::uint64_t qcmpDefaultMaxOutputBytes = 64ULL * 1024ULL * 1024ULL;

enum class QcmpEndian : std::uint8_t {
    Little,
    Big,
};

struct QcmpHeader {
    QcmpEndian endian = QcmpEndian::Little;
    std::uint16_t type = 0;
    std::uint16_t version = 0;
    std::uint32_t dataOffset = 0;
    std::uint32_t extraSize = 0;
    std::int64_t compressedSize = 0;
    std::int64_t uncompressedSize = 0;
    std::uint64_t uncompressedHash = 0;
};

struct QcmpResult {
    bool success = false;
    bool hasQcmpMagic = false;
    QcmpHeader header;
    std::vector<std::uint8_t> data;
    std::size_t consumedCompressedBytes = 0;
    std::size_t trailingCompressedBytes = 0;
    std::string error;
};

[[nodiscard]] bool hasQcmpMagic(const std::uint8_t* data, std::size_t dataSize) noexcept;

// Decompresses one complete QCMP entry. `input` may contain trailing bytes
// after the header-declared compressed size (for example archive padding);
// only the declared range is read. Every opcode, literal, back-reference,
// ring-buffer entry and size field is bounds-checked before use. Output is
// refused when the header declares more than `maxOutputBytes`.
[[nodiscard]] QcmpResult decompressQcmp(
    const std::uint8_t* input,
    std::size_t inputSize,
    std::uint64_t maxOutputBytes = qcmpDefaultMaxOutputBytes);

// Decompresses a headerless QCMP LZ stream. The caller supplies the exact
// expected output size (for BIG temp data: decompressedLength - loadOffset);
// the stream must produce precisely that many bytes. Input may contain a
// few trailing padding bytes, reported via trailingCompressedBytes.
[[nodiscard]] QcmpResult decompressRawQcmp(
    const std::uint8_t* input,
    std::size_t inputSize,
    std::uint64_t expectedOutputBytes,
    std::uint64_t maxOutputBytes = qcmpDefaultMaxOutputBytes);

} // namespace sdie

extern "C" {

// Narrow C bridge for Swift. Returns 1 on success and 0 on failure.
// On failure `errorBuffer` (when provided) receives a NUL-terminated,
// human-readable message. `outputSize`, `uncompressedHash`,
// `headerCompressedSize`, `headerUncompressedSize` and `isBigEndian` are
// optional out-parameters. The caller owns both buffers; nothing is
// allocated across the boundary.
int sdie_qcmp_decompress(
    const std::uint8_t* input,
    std::size_t inputSize,
    std::uint8_t* output,
    std::size_t outputCapacity,
    std::size_t* outputSize,
    std::uint64_t* uncompressedHash,
    std::int64_t* headerCompressedSize,
    std::int64_t* headerUncompressedSize,
    int* isBigEndian,
    char* errorBuffer,
    std::size_t errorBufferCapacity);

int sdie_qcmp_has_magic(const std::uint8_t* input, std::size_t inputSize);

// Headerless variant: `outputSize` is the exact expected output size on
// entry and the produced size on success. `consumedInputBytes` is optional.
int sdie_qcmp_decompress_raw(
    const std::uint8_t* input,
    std::size_t inputSize,
    std::uint8_t* output,
    std::size_t outputSize,
    std::size_t* consumedInputBytes,
    char* errorBuffer,
    std::size_t errorBufferCapacity);

} // extern "C"
