# Milestone 6.3: QCMP header after variable entry prefix

Version 0.7.3, build 13.

The picker is no longer the main path. On launch the app automatically
checks `Documents/SleepingDogs`, then game files directly in `Documents`,
then a previously saved folder bookmark. If nothing is found, the app shows
that clearly and explains that `SleepingDogs` must be copied into the
SD Engine folder in Files.

During the scan, archives are searched in UI-first order for a real
decodable texture. The bounded search reads actual BIG entries (including
raw entries whose compressed size is zero), decompresses QCMP payloads, and
classifies the result. Caps: 128 attempts / 64 MiB stored data for UI,
32 attempts / 16 MiB for other archives, each entry at most 4 MiB stored
and 16 MiB decompressed. A texture must be at least 64×64.

DDS decoding is implemented in C++ (`DdsDecode.hpp/.cpp`) with synthetic
tests: uncompressed 24/32-bit via channel masks (including BGRA/RGBA),
BC1/DXT1, BC2/DXT3, BC3/DXT5, and BC7 passthrough for native Metal upload
(`bc7_rgbaUnorm`). PNG/JPEG resources are decoded to RGBA and shown through
the same Metal preview. The overlay displays archive, entry index, hash,
dimensions and format. If no suitable texture is found, the app says so;
it does not claim success.

No proprietary assets are stored in this repository. The chosen texture is
read from the user's own game files on the iPad at runtime and is not
included in diagnostic reports.

Acceptance test:

1. Copy `SleepingDogs` into the SD Engine folder in Files.
2. Install 0.7.3 build 13 with Feather and open the app.
3. Without tapping a picker, the auto-scan should start.
4. A real texture should appear in the Metal overlay with hash/size/format,
   or a clear no-texture status should be shown.


## 0.7.1 correction from Burhan's real report

The 0.7.0 scan on Burhan's iPad found 248 files / 7,223,676,758 bytes, no
missing core files and no warnings. All BIX directories were valid (UI 2103,
Animation 1019, AnimationNIS 433, Characters 3969, CharactersHD 332, Game
5299, Global 1177, SeekFreeBoot 30, Vehicles 1118 entries), but compressed
samples started with zero bytes and no QCMP magic. Example: UI entry 0 at
offset 66,879,488 with loadOffset 26,080, compressed 105,014, extra 6 and
decompressed 131,088.

0.7.1 therefore treats a compressed stored entry as `loadOffset` bytes of
uncompressed prefix/perm data followed by QCMP data of
`compressed + extra` bytes at `entryOffset + loadOffset`. Prefix and
decompressed regions are classified separately, embedded DDS/PNG/JPEG
signatures are searched at any offset in both regions, DDS candidates are
validated before display, and uncompressed chunk headers report type ID and
declared size fields without inventing further semantics. Identical BIG/BIX
archives present both in Documents root and in `SleepingDogs` are listed as
duplicates and excluded from totals/search; files are not deleted.


## 0.7.2 correction from Burhan's clean-folder report

The 0.7.1 report from the clean `SleepingDogs` folder (245 files,
6,818,670,198 bytes, 9 BIG/BIX pairs, no missing core files) showed that
compressed entries still have no QCMP magic at `entryOffset + loadOffset`;
the bytes there look like a compressed stream. Example UI entry 0:
loadOffset 26,080, compressed 105,014, extra 6, decompressed 131,088, so
`decompressed - loadOffset = 105,008`, almost exactly the compressed size.

Hypothesis: the BIG stores the QCMP LZ bitstream without its 64-byte
header. `loadOffset` is the perm size / offset of the temp part inside the
decompressed buffer, and the temp part decompresses to
`decompressed - loadOffset` bytes.

0.7.2 adds a bounds-checked headerless raw QCMP decompressor in C++
(`decompressRawQcmp`, C bridge `sdie_qcmp_decompress_raw`) that must
produce exactly the expected output size. The sampler first probes for a
QCMP header at `entryOffset + loadOffset`; without one it tries raw QCMP
there with length `compressed + extra` and target
`decompressed - loadOffset`. Reports show the mode
(`header-at-loadOffset`, `raw-at-loadOffset`, `header-at-entry+<offset>`,
`raw-at-entryOffset` or `failed`), expected temp size, consumed input
bytes and the first decompressed bytes. Embedded DDS/PNG/JPEG signatures
are searched in the prefix and the raw result and a found texture is shown
in Metal. If raw decompression fails, the bounded stored entry region
(`compressed + extra` bytes at the payload offset) is searched for QCMP
magic and its offset reported; a header or raw stream at the entry offset
is then tried as a fallback.

Outside-BIG diagnostics now use the stored footprint
`compressed + extra` at the payload offset. Counting `loadOffset` as
additional stored bytes produced false warnings (UI 3, AnimationNIS 2,
SeekFreeBoot 2, others 1); genuine overruns are still reported.


## 0.7.3 correction from Burhan's 0.7.2 report

Raw QCMP at `entryOffset + loadOffset` failed on every compressed
sample. Searching the nominal stored region (`compressed + extra` bytes
at the entry offset) instead found QCMP magic at variable offsets:
UI 1504, Animation 2640/608, AnimationNIS 2728/80, Characters 3288/592,
CharactersHD 2792, SeekFreeBoot 3056, Vehicles 1528/1840. The header at
the magic declares `compressedSize`/`uncompressedSize` exactly equal to
the BIX compressed/decompressed sizes; decompression only failed
because just the remainder of the nominal region after the magic was
passed in. A SeekFreeBoot entry also short-read when
`loadOffset + compressed` bytes were requested, proving `loadOffset` is
not a stored prefix.

Corrected model: the nominal stored region is `compressed + extra`
bytes at the entry offset and contains a variable perm/chunk prefix
followed by the QCMP header. The QCMP object needs `compressed + extra`
bytes starting at the magic (header sizes preferred when sane), so the
read extends past the nominal region and is bounded by the BIG size;
entries near EOF report the exact short read. Output may be the total
decompressed size or the temp size `decompressed - loadOffset`; both
are accepted and the actual output length is reported. Prefix/chunk
diagnostics describe the bytes before the magic, and embedded
DDS/PNG/JPEG signatures are searched in that prefix and in the
decompressed output. Reports show magic offset, prefix length, header
sizes, QCMP read length, consumed bytes and mode
(`header-at-entry+<offset>`).
