# Milestone 5: QCMP decompression and real asset sampling

Version 0.6.0, build 9.

Goal: stop producing engine demos and start reading authentic Sleeping
Dogs data. This milestone builds the exact missing component between the
BIX directory and a rendered asset: decompressing real archive entries and
identifying what they are.

## What is implemented

- **C++20 QCMP/QCMP1 decompressor** (`engine/core/include/sdie/Qcmp.hpp`,
  `engine/core/src/Qcmp.cpp`): 64-byte header, `QCMP`/`PMCQ` magic with
  big-/little-endian field detection, type/version 1, data offset 64,
  compressed/uncompressed sizes and hash, literal opcodes below 32 and
  back-references with the 32-entry ring buffer. Strict bounds checking
  on every field, literal, offset, ring entry and output size; clear
  error strings; caller-set output safety cap. Exposed to Swift through a
  narrow C bridge (`sdie_qcmp_decompress`, `sdie_qcmp_has_magic`).
- **Resource signature classifier**
  (`engine/core/include/sdie/ResourceSignature.hpp`): DDS, PNG, JPEG,
  XML/text, JSON, plain text, Bink, RIFF/WAVE, Wwise BKHD/AKPK, unknown.
  DDS matches parse header metadata (width, height, mipmaps, FourCC,
  DX10/DXGI format). A signature match is identification only — nothing
  is rendered and completeness is not claimed.
- **Corrected BIX header layout** verified against Burhan's real
  `UI.bix`: 144-byte header, entry count at 88, entries-offset value 52
  at 92 (entries at 144), archive name at 112 with debug-name fallback
  at 44, length fields store file size - 16. The earlier Watto-derived
  192-byte layout was shifted/wrong for this file.
- **Corrected BIX entry semantics** after Gibbed.SleepingDogs
  (`id`, `offsetRaw << 2`, `loadOffset`, `compressedSize`,
  `compressedExtra`, `uncompressedSize`), replacing the earlier
  Watto-derived compressed-length sum in C++, Swift, UI and reports.
- **Bounded real-entry sampling in the existing scan**: for every
  BIX/BIG pair (UI archive first) the app reads the first eligible
  entries plus the smallest meaningful ones from the BIG — at most
  8 samples for UI, 4 elsewhere, each at most 1 MiB compressed and
  4 MiB decompressed, at most 4 MiB read per archive. QCMP entries are
  decompressed and classified; raw entries are classified as stored.
  Panel, text report and JSON show archive, entry index, hash, offset,
  compressed/decompressed sizes, QCMP yes/no and endianness, header
  sizes, success/error, recognized type, DDS metadata and at most
  16 payload bytes as hex. No asset contents are exported.
- **Unit tests** with self-generated QCMP fixtures (literal, back-
  reference, ring reuse, ring wraparound, overlapping mode-7 reference,
  both endiannesses, corrupt headers/offsets/ring entries, output cap)
  and signature/DDS tests. Host tests pass (1/1).

## Attribution

QCMP format handling and BIX entry field semantics were adapted from
Gibbed.SleepingDogs by Rick ("gibbed"), distributed under the zlib
licence. The algorithm is not this project's original work; attribution
is retained in code and documentation as the licence requires. The
reference was read as text only; nothing from it was executed, built or
copied into this repository. SDmodding/TheoryEngine code remains unused
(no established open-source licence).

## Honest status / limits

- **No real asset payload has been read yet.** Burhan shared his real
  `UI.bix`, which verified the header layout above; `UI.big` could not be
  shared through chat (25 MB limit), so QCMP sampling still needs the
  on-device scan report.
- The next build's scan report will show whether BIX offsets/sizes and
  QCMP headers match his German 2012 original, and which resource types
  actually appear (especially in `UI.big`).
- Hash-to-filename resolution, model/texture decoding beyond DDS header
  metadata, rendering original assets, animation, audio and gameplay are
  not implemented yet. The first rendered authentic asset (likely a DDS
  texture from the UI archive) is the next step once samples confirm the
  pipeline on real data.

## Acceptance test on Burhan's iPad

1. Install version 0.6.0, build 9 through Feather.
2. Open the app, run the game-data scan via any of the three import
   routes from Milestone 4.3.
3. Check the archive probes: UI first, with asset samples showing QCMP
   status and recognized types.
4. Send **Share report** or **Share JSON** back for analysis.
