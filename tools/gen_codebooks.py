#!/usr/bin/env python3
"""Regenerate the Vorbis codebook tables embedded in WwiseAudio.cpp.

Clean-room background
---------------------
Wwise Vorbis setup packets do not contain codebook definitions; each
codebook is referenced by a 10-bit id into an external library that is
not present in the game files. Structural analysis of the user's own
Sleeping Dogs files found exactly ten distinct codebook id lists across
all streamed and embedded media, and each list corresponds to a standard
libvorbis encoder setup (channels / sample rate / quality). The floors,
residues and mappings in the stripped Wwise setup tails match those
encoder setups, and reconstructed streams decode error-free with the
codebooks regenerated here.

This script therefore does not extract anything from game data. For each
template it asks ffmpeg's libvorbis encoder (BSD-3-Clause, Xiph) to
encode silence, parses the resulting standard Vorbis setup packet,
splits out the concatenated codebook definitions, and emits them as C++
byte arrays. The id lists below are format metadata from the analysis;
they are only used to recognise which template a WEM needs.

Usage:
    python3 tools/gen_codebooks.py              # print C++ snippet
    python3 tools/gen_codebooks.py --check      # print names/hashes only
    python3 tools/gen_codebooks.py --output snippet.inc

The snippet is pasted between the GENERATED CODEBOOK TABLES markers in
engine/core/src/WwiseAudio.cpp. Requires ffmpeg with the libvorbis
encoder on PATH. No third-party Python packages.
"""

import argparse
import hashlib
import struct
import subprocess
import sys

# name, generator channels, generator sample rate, libvorbis quality,
# codebook ids in setup order (from analysis of the user's game files).
TEMPLATES = [
    ("Mono24k", 1, 24000, "4",
     [6, 7, 0, 1, 2, 3, 4, 5, 17, 18, 19, 8, 9, 10, 11, 12, 13, 14, 15, 16,
      122, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 108]),
    ("MonoQ2", 1, 32000, "2",
     [30, 31, 32, 33, 34, 35, 36, 37, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71,
      72, 73, 74, 75, 76, 200, 190, 191, 192, 193, 194, 195, 196, 197, 198,
      199, 189]),
    ("MonoQ3", 1, 44100, "3",
     [30, 31, 32, 33, 34, 35, 36, 37, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71,
      72, 73, 74, 75, 76, 212, 202, 203, 204, 205, 206, 207, 208, 209, 210,
      211, 201]),
    ("MonoQ4", 1, 44100, "4",
     [38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 62, 63, 64, 65, 66, 67,
      68, 69, 70, 71, 72, 73, 74, 75, 76, 224, 214, 215, 216, 217, 218, 219,
      220, 221, 222, 223, 213]),
    ("MonoQ6", 1, 48000, "6",
     [50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67,
      68, 69, 70, 71, 72, 73, 74, 75, 76, 254, 241, 242, 243, 244, 245, 246,
      247, 248, 249, 250, 251, 252, 253, 240]),
    ("MonoQ7", 1, 32000, "7",
     [50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67,
      68, 69, 70, 71, 72, 73, 74, 75, 76, 269, 256, 257, 258, 259, 260, 261,
      262, 263, 264, 265, 266, 267, 268, 255]),
    ("MonoQ8", 1, 48000, "8",
     [50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67,
      68, 69, 70, 71, 72, 73, 74, 75, 76, 271, 272, 273, 274, 275, 276, 277,
      278, 279, 280, 281, 282, 283, 284, 285, 286, 270]),
    ("Stereo24k", 2, 24000, "4",
     [6, 7, 0, 1, 2, 3, 4, 5, 17, 18, 19, 8, 9, 10, 11, 12, 13, 14, 15, 16,
      342, 330, 331, 332, 333, 334, 335, 336, 337, 338, 339, 340, 341, 329]),
    ("Stereo28kQ3", 2, 28000, "3",
     [30, 31, 32, 33, 34, 35, 36, 37, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71,
      72, 73, 74, 75, 76, 415, 402, 403, 404, 405, 406, 407, 408, 409, 410,
      411, 412, 413, 414, 401]),
    ("StereoQ4", 2, 44100, "4",
     [38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 62, 63, 64, 65, 66, 67,
      68, 69, 70, 71, 72, 73, 74, 75, 76, 430, 417, 418, 419, 420, 421, 422,
      423, 424, 425, 426, 427, 428, 429, 416]),
]


class BitReader:
    """LSB-first bit reader, as used by Vorbis."""

    def __init__(self, data):
        self.data = data
        self.pos = 0

    def read(self, count):
        value = 0
        for i in range(count):
            if self.pos >> 3 >= len(self.data):
                raise ValueError("bit reader overran setup packet")
            value |= ((self.data[self.pos >> 3] >> (self.pos & 7)) & 1) << i
            self.pos += 1
        return value


def ilog(value):
    result = 0
    while value > 0:
        result += 1
        value >>= 1
    return result


def codebook_bit_length(reader):
    """Advance reader past one standard Vorbis codebook (spec section 3.2.1)."""
    start = reader.pos
    if reader.read(24) != 0x564342:
        raise ValueError("codebook sync pattern missing")
    dimensions = reader.read(16)
    entries = reader.read(24)
    if reader.read(1):  # ordered codeword lengths
        current = 0
        reader.read(5)
        while current < entries:
            current += reader.read(ilog(entries - current))
            if current > entries:
                raise ValueError("ordered codebook lengths overrun entries")
    else:
        sparse = reader.read(1)
        for _ in range(entries):
            if sparse:
                if reader.read(1):
                    reader.read(5)
            else:
                reader.read(5)
    lookup_type = reader.read(4)
    if lookup_type in (1, 2):
        reader.read(32)  # minimum value
        reader.read(32)  # delta value
        value_bits = reader.read(4) + 1
        reader.read(1)  # sequence flag
        if lookup_type == 1:
            count = 0
            while (count + 1) ** dimensions <= entries:
                count += 1
        else:
            count = entries * dimensions
        for _ in range(count):
            reader.read(value_bits)
    elif lookup_type != 0:
        raise ValueError("invalid codebook lookup type %d" % lookup_type)
    return reader.pos - start


def ogg_packets(data):
    packets = []
    current = bytearray()
    offset = 0
    while offset < len(data):
        if data[offset:offset + 4] != b"OggS":
            raise ValueError("ffmpeg output is not Ogg")
        segment_count = data[offset + 26]
        segments = data[offset + 27:offset + 27 + segment_count]
        body_start = offset + 27 + segment_count
        pos = body_start
        for size in segments:
            current += data[pos:pos + size]
            pos += size
            if size < 255:
                packets.append(bytes(current))
                current = bytearray()
        offset = pos
    return packets


def generate_codebook_bits(channels, sample_rate, quality, expected_count):
    layout = "mono" if channels == 1 else "stereo"
    command = [
        "ffmpeg", "-v", "error",
        "-f", "lavfi", "-i", "anullsrc=r=%d:cl=%s" % (sample_rate, layout),
        "-t", "1", "-c:a", "libvorbis", "-q:a", quality,
        "-f", "ogg", "pipe:1",
    ]
    result = subprocess.run(command, capture_output=True)
    if result.returncode != 0:
        raise RuntimeError("ffmpeg failed: %s" % result.stderr.decode("utf-8", "replace"))
    packets = ogg_packets(result.stdout)
    setup = None
    for packet in packets:
        if packet[:7] == b"\x05vorbis":
            setup = packet
            break
    if setup is None:
        raise RuntimeError("no Vorbis setup packet in ffmpeg output")
    body = setup[7:]
    reader = BitReader(body)
    count = reader.read(8) + 1
    if count != expected_count:
        raise RuntimeError(
            "libvorbis setup has %d codebooks, expected %d "
            "(channels=%d rate=%d quality=%s); encoder setup tables may "
            "have changed" % (count, expected_count, channels, sample_rate, quality))
    start = reader.pos
    for _ in range(count):
        codebook_bit_length(reader)
    bit_count = reader.pos - start
    # Repack the codebook bitstream byte-aligned, LSB-first.
    packed = bytearray((bit_count + 7) // 8)
    for i in range(bit_count):
        source = start + i
        if (body[source >> 3] >> (source & 7)) & 1:
            packed[i >> 3] |= 1 << (i & 7)
    return bytes(packed), bit_count


def emit_cpp(templates):
    lines = []
    lines.append("// BEGIN GENERATED CODEBOOK TABLES (tools/gen_codebooks.py)")
    lines.append("// Codebook bitstreams regenerated from BSD-licensed libvorbis")
    lines.append("// encoder setups; see the attribution note above. Do not edit")
    lines.append("// by hand; rerun the generator instead.")
    for name, channels, rate, quality, ids, bits, bit_count in templates:
        lines.append("")
        lines.append("// %s: libvorbis %s %d Hz quality %s, %d codebooks, %d bits,"
                     % (name, "mono" if channels == 1 else "stereo",
                        rate, quality, len(ids), bit_count))
        lines.append("// sha256(bits) = %s" % hashlib.sha256(bits).hexdigest())
        lines.append("constexpr std::uint16_t kCodebookIds%s[] = {" % name)
        for i in range(0, len(ids), 12):
            lines.append("    " + ", ".join(str(v) for v in ids[i:i + 12]) + ",")
        lines.append("};")
        lines.append("constexpr std::uint8_t kCodebookBits%s[] = {" % name)
        for i in range(0, len(bits), 16):
            lines.append("    " + ", ".join("0x%02X" % b for b in bits[i:i + 16]) + ",")
        lines.append("};")
    lines.append("")
    lines.append("constexpr CodebookTemplate kCodebookTemplates[] = {")
    for name, channels, rate, quality, ids, bits, bit_count in templates:
        lines.append(
            '    {"%s", kCodebookIds%s, %d, kCodebookBits%s, %d, %d, %d, "%s"},'
            % (name, name, len(ids), name, bit_count, channels, rate, quality))
    lines.append("};")
    lines.append("// END GENERATED CODEBOOK TABLES")
    return "\n".join(lines) + "\n"


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--check", action="store_true",
                        help="only print template names, sizes and hashes")
    parser.add_argument("--output", metavar="PATH",
                        help="write the C++ snippet to PATH instead of stdout")
    args = parser.parse_args(argv)

    templates = []
    for name, channels, rate, quality, ids in TEMPLATES:
        bits, bit_count = generate_codebook_bits(channels, rate, quality, len(ids))
        templates.append((name, channels, rate, quality, ids, bits, bit_count))
        if args.check:
            print("%-12s codebooks=%d bits=%d bytes=%d sha256=%s"
                  % (name, len(ids), bit_count, len(bits),
                     hashlib.sha256(bits).hexdigest()))
    if args.check:
        return 0
    snippet = emit_cpp(templates)
    if args.output:
        with open(args.output, "w", encoding="utf-8") as handle:
            handle.write(snippet)
    else:
        sys.stdout.write(snippet)
    return 0


if __name__ == "__main__":
    sys.exit(main())
