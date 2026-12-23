#include "sdie/Qcmp.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <utility>

// Adapted from the QCMP format handling in Gibbed.SleepingDogs
// (QuickCompression.cs) by Rick ("gibbed"), zlib licence. The opcode
// semantics are his documented format work; the strict bounds checking,
// error reporting and C++ structure here are this project's own. Do not
// remove this attribution.

namespace sdie {
namespace {

bool isLittleEndianMagic(const std::uint8_t* data) noexcept {
    // Stored bytes "PMC Q" read as a little-endian 0x51434D50 ('QCMP').
    return data[0] == 'P' && data[1] == 'M' && data[2] == 'C' && data[3] == 'Q';
}

bool isBigEndianMagic(const std::uint8_t* data) noexcept {
    // Stored bytes "QCMP" read as a big-endian 0x51434D50.
    return data[0] == 'Q' && data[1] == 'C' && data[2] == 'M' && data[3] == 'P';
}

std::uint16_t readU16(const std::uint8_t* data, QcmpEndian endian) noexcept {
    if (endian == QcmpEndian::Little) {
        return static_cast<std::uint16_t>(
            static_cast<std::uint16_t>(data[0]) |
            static_cast<std::uint16_t>(static_cast<std::uint16_t>(data[1]) << 8));
    }
    return static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(static_cast<std::uint16_t>(data[0]) << 8) |
        static_cast<std::uint16_t>(data[1]));
}

std::uint32_t readU32(const std::uint8_t* data, QcmpEndian endian) noexcept {
    std::uint32_t value = 0;
    if (endian == QcmpEndian::Little) {
        for (int index = 3; index >= 0; --index) {
            value = (value << 8) | data[index];
        }
    } else {
        for (int index = 0; index < 4; ++index) {
            value = (value << 8) | data[index];
        }
    }
    return value;
}

std::uint64_t readU64(const std::uint8_t* data, QcmpEndian endian) noexcept {
    std::uint64_t value = 0;
    if (endian == QcmpEndian::Little) {
        for (int index = 7; index >= 0; --index) {
            value = (value << 8) | data[index];
        }
    } else {
        for (int index = 0; index < 8; ++index) {
            value = (value << 8) | data[index];
        }
    }
    return value;
}

std::int64_t readS64(const std::uint8_t* data, QcmpEndian endian) noexcept {
    const std::uint64_t bits = readU64(data, endian);
    std::int64_t value = 0;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

QcmpResult failure(QcmpResult result, std::string message) {
    result.success = false;
    result.data.clear();
    result.error = std::move(message);
    return result;
}

} // namespace

bool hasQcmpMagic(const std::uint8_t* data, std::size_t dataSize) noexcept {
    if (data == nullptr || dataSize < 4) {
        return false;
    }
    return isLittleEndianMagic(data) || isBigEndianMagic(data);
}

QcmpResult decompressQcmp(const std::uint8_t* input,
                          std::size_t inputSize,
                          std::uint64_t maxOutputBytes) {
    QcmpResult result;
    if (input == nullptr) {
        return failure(std::move(result), "QCMP input pointer is null.");
    }
    result.hasQcmpMagic = hasQcmpMagic(input, inputSize);
    if (!result.hasQcmpMagic) {
        return failure(std::move(result), "Missing QCMP magic.");
    }
    if (inputSize < qcmpHeaderSize) {
        return failure(std::move(result), "QCMP entry is smaller than the 64-byte header.");
    }

    QcmpHeader& header = result.header;
    header.endian = isLittleEndianMagic(input) ? QcmpEndian::Little : QcmpEndian::Big;
    header.type = readU16(input + 4, header.endian);
    header.version = readU16(input + 6, header.endian);
    header.dataOffset = readU32(input + 8, header.endian);
    header.extraSize = readU32(input + 12, header.endian);
    header.compressedSize = readS64(input + 16, header.endian);
    header.uncompressedSize = readS64(input + 24, header.endian);
    header.uncompressedHash = readU64(input + 32, header.endian);
    // Bytes 40..63 are reserved in the reference format description.

    if (header.type != 1 || header.version != 1) {
        return failure(std::move(result),
                       "Unsupported QCMP type/version " + std::to_string(header.type) +
                           "/" + std::to_string(header.version) + " (expected 1/1).");
    }
    if (header.dataOffset != qcmpHeaderSize) {
        return failure(std::move(result),
                       "Unsupported QCMP data offset " +
                           std::to_string(header.dataOffset) + " (expected 64).");
    }
    if (header.compressedSize < static_cast<std::int64_t>(qcmpHeaderSize)) {
        return failure(std::move(result), "QCMP compressed size is smaller than its header.");
    }
    if (static_cast<std::uint64_t>(header.compressedSize) > inputSize) {
        return failure(std::move(result),
                       "QCMP compressed size exceeds the bytes read from the archive.");
    }
    if (header.uncompressedSize < 0) {
        return failure(std::move(result), "QCMP uncompressed size is negative.");
    }
    if (static_cast<std::uint64_t>(header.uncompressedSize) > maxOutputBytes) {
        return failure(std::move(result),
                       "QCMP uncompressed size exceeds the safety cap of " +
                           std::to_string(maxOutputBytes) + " bytes.");
    }
    if (static_cast<std::uint64_t>(header.uncompressedSize) >
        static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max())) {
        return failure(std::move(result), "QCMP uncompressed size does not fit this platform.");
    }

    const std::size_t compressedEnd = static_cast<std::size_t>(header.compressedSize);
    const std::size_t outputSize = static_cast<std::size_t>(header.uncompressedSize);
    QcmpResult raw = decompressRawQcmp(
        input + qcmpHeaderSize, compressedEnd - qcmpHeaderSize,
        outputSize, maxOutputBytes);
    raw.hasQcmpMagic = true;
    raw.header = header;
    if (raw.success) {
        raw.consumedCompressedBytes += qcmpHeaderSize;
        raw.trailingCompressedBytes = compressedEnd - raw.consumedCompressedBytes;
    }
    return raw;
}

QcmpResult decompressRawQcmp(const std::uint8_t* input,
                             std::size_t inputSize,
                             std::uint64_t expectedOutputBytes,
                             std::uint64_t maxOutputBytes) {
    QcmpResult result;
    if (input == nullptr && inputSize != 0) {
        return failure(std::move(result), "Raw QCMP input pointer is null.");
    }
    if (expectedOutputBytes > maxOutputBytes) {
        return failure(std::move(result),
                       "Raw QCMP expected output exceeds the safety cap of " +
                           std::to_string(maxOutputBytes) + " bytes.");
    }
    if (expectedOutputBytes >
        static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max())) {
        return failure(std::move(result),
                       "Raw QCMP expected output does not fit this platform.");
    }
    const std::size_t outputSize = static_cast<std::size_t>(expectedOutputBytes);
    result.data.assign(outputSize, 0);

    // Ring buffer of the 32 most recently defined back-references, exactly
    // as in the reference format: mode-1 opcodes reuse an entry by index,
    // every newly defined reference overwrites the next ring slot.
    std::array<std::uint16_t, 32> ringLengths{};
    std::array<std::uint16_t, 32> ringOffsets{};
    std::size_t ringCursor = 0;

    std::size_t x = 0; // read position in compressed stream
    std::size_t y = 0; // write position in output

    while (y < outputSize) {
        if (x >= inputSize) {
            return failure(std::move(result),
                           "Raw QCMP stream ended before the exact expected output was produced.");
        }
        const std::uint8_t op = input[x++];

        if (op < 32) {
            const std::size_t length = static_cast<std::size_t>(op) + 1;
            if (length > outputSize - y) {
                return failure(std::move(result),
                               "Raw QCMP literal run overruns the exact expected output size.");
            }
            if (length > inputSize - x) {
                return failure(std::move(result),
                               "Raw QCMP literal run overruns the compressed stream.");
            }
            std::memcpy(result.data.data() + y, input + x, length);
            x += length;
            y += length;
            continue;
        }

        const std::size_t mode = (op >> 5) & 0x07;
        const std::size_t index = op & 0x1F;
        std::uint16_t length = 0;
        std::uint16_t offset = 0;

        if (mode == 1) {
            length = ringLengths[index];
            offset = ringOffsets[index];
            if (length == 0 || offset == 0) {
                return failure(std::move(result),
                               "Raw QCMP opcode reuses an undefined ring-buffer entry.");
            }
        } else {
            if (x >= inputSize) {
                return failure(std::move(result),
                               "Raw QCMP back-reference is missing its offset byte.");
            }
            offset = static_cast<std::uint16_t>(input[x++] | (index << 8));
            if (mode == 7) {
                if (x >= inputSize) {
                    return failure(std::move(result),
                                   "Raw QCMP back-reference is missing its length byte.");
                }
                length = static_cast<std::uint16_t>(input[x++] + 1);
            } else {
                length = static_cast<std::uint16_t>(mode + 1);
            }
            ringOffsets[ringCursor] = offset;
            ringLengths[ringCursor] = length;
            ringCursor = (ringCursor + 1) % ringOffsets.size();
        }

        if (offset == 0 || offset > y) {
            return failure(std::move(result),
                           "Raw QCMP back-reference offset points before the output start.");
        }
        if (length > outputSize - y) {
            return failure(std::move(result),
                           "Raw QCMP back-reference overruns the exact expected output size.");
        }
        std::size_t source = y - offset;
        for (std::size_t copied = 0; copied < length; ++copied) {
            result.data[y++] = result.data[source++];
        }
    }

    result.success = true;
    result.consumedCompressedBytes = x;
    result.trailingCompressedBytes = inputSize - x;
    return result;
}

} // namespace sdie

extern "C" {

int sdie_qcmp_has_magic(const std::uint8_t* input, std::size_t inputSize) {
    return sdie::hasQcmpMagic(input, inputSize) ? 1 : 0;
}

int sdie_qcmp_decompress(const std::uint8_t* input,
                         std::size_t inputSize,
                         std::uint8_t* output,
                         std::size_t outputCapacity,
                         std::size_t* outputSize,
                         std::uint64_t* uncompressedHash,
                         std::int64_t* headerCompressedSize,
                         std::int64_t* headerUncompressedSize,
                         int* isBigEndian,
                         std::size_t* consumedInputBytes,
                         char* errorBuffer,
                         std::size_t errorBufferCapacity) {
    auto writeError = [&](const std::string& message) {
        if (errorBuffer != nullptr && errorBufferCapacity > 0) {
            const std::size_t count =
                std::min(message.size(), errorBufferCapacity - 1);
            std::memcpy(errorBuffer, message.data(), count);
            errorBuffer[count] = '\0';
        }
    };

    const sdie::QcmpResult result =
        sdie::decompressQcmp(input, inputSize, outputCapacity);
    if (uncompressedHash != nullptr) {
        *uncompressedHash = result.header.uncompressedHash;
    }
    if (headerCompressedSize != nullptr) {
        *headerCompressedSize = result.header.compressedSize;
    }
    if (headerUncompressedSize != nullptr) {
        *headerUncompressedSize = result.header.uncompressedSize;
    }
    if (isBigEndian != nullptr) {
        *isBigEndian = result.header.endian == sdie::QcmpEndian::Big ? 1 : 0;
    }
    if (consumedInputBytes != nullptr) {
        *consumedInputBytes = result.consumedCompressedBytes;
    }
    if (!result.success) {
        writeError(result.error);
        return 0;
    }
    if (output == nullptr && !result.data.empty()) {
        writeError("QCMP output buffer is null.");
        return 0;
    }
    if (!result.data.empty()) {
        std::memcpy(output, result.data.data(), result.data.size());
    }
    if (outputSize != nullptr) {
        *outputSize = result.data.size();
    }
    writeError("");
    return 1;
}

int sdie_qcmp_decompress_raw(const std::uint8_t* input,
                             std::size_t inputSize,
                             std::uint8_t* output,
                             std::size_t outputSize,
                             std::size_t* consumedInputBytes,
                             char* errorBuffer,
                             std::size_t errorBufferCapacity) {
    auto writeError = [&](const std::string& message) {
        if (errorBuffer != nullptr && errorBufferCapacity > 0) {
            const std::size_t count =
                std::min(message.size(), errorBufferCapacity - 1);
            std::memcpy(errorBuffer, message.data(), count);
            errorBuffer[count] = '\0';
        }
    };
    if (output == nullptr && outputSize != 0) {
        writeError("Raw QCMP output buffer is null.");
        return 0;
    }
    const sdie::QcmpResult result =
        sdie::decompressRawQcmp(input, inputSize, outputSize, outputSize);
    if (consumedInputBytes != nullptr) {
        *consumedInputBytes = result.consumedCompressedBytes;
    }
    if (!result.success) {
        writeError(result.error);
        return 0;
    }
    if (!result.data.empty()) {
        std::memcpy(output, result.data.data(), result.data.size());
    }
    writeError("");
    return 1;
}

} // extern "C"
