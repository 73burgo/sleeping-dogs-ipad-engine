# Sleeping Dogs PC Game-Data Research

Research date: 23 December 2026.

This document records only publicly available documentation and file-list
metadata. No proprietary game files, executable code, assets, debug symbols or
third-party source code were copied into this repository. The import feature is
read-only and does not bypass DRM or platform protection.

## What is publicly established

### SDmodding and Quark

- SDmodding describes its work as modding for *Sleeping Dogs: Definitive
  Edition* and names `sdhdship.exe` as the compatible Steam executable.
- Its public tool list includes Big File Explorer, BIG Unpacker and Big File
  System (unpacker only), which confirms that `.big` archives are a central
  part of the PC data layout.
- The Theory Engine documentation focuses on the Definitive Edition and warns
  that information may not be fully accurate for the original game because the
  builds differ by several years.
- Quark is documented as the engine's core standard library, with many `q`
  prefixed classes. It is not itself the archive format.
- Public SDmodding development is paused. TheoryEngine has no conventional
  open-source license, so this project does not copy its code.

Sources:

- https://github.com/SDmodding
- https://github.com/orgs/SDmodding/repositories
- https://docs.sdmodding.win/
- https://docs.sdmodding.win/quark/

### Definitive Edition PC layout

SteamDB's public depot metadata for the Windows 64-bit Definitive Edition
content depot lists 247 files and 16.48 GiB on disk, including:

- 11 `.big` files, 12.82 GiB
- 11 `.bix` files, 632.39 KiB
- 2 `.pck` files, 2.94 GiB
- 37 `.bik` and 3 `.bk2` videos
- 17 `.dll` files and 3 `.exe` files
- 2 `.bin` files

A public GOGDB manifest listing gives the typical archive names and paths:

- Root archives: `Animation`, `AnimationNIS`, `Characters`, `CharactersHD`,
  `Game`, `GameHD`, `GameHD2`, `Global`, `PrefabData`, `UI` and `Vehicles`,
  each as a `.big`/`.bix` pair
- Audio: `data/Audio/SD2/SFX.pck` and a language package such as
  `data/Audio/SD2/English(US).pck`
- Videos under `data/Movies/`
- Main executable: `sdhdship.exe`

The exact language package and redistributable files vary by store, language
and installation. File sizes in public listings are approximate and are not
used as a hard validation rule.

Sources:

- https://SteamDB.info/depot/307691/
- https://www.gogdb.org/manifest/8805e65270bb94e9554d9cbacf2dced7

### Original 2012 PC layout, including the German Steam version

Burhan's target copy is the **German Steam version of the 2012 original**,
explicitly not the Definitive Edition. The inventory profile was therefore
adjusted so Definitive-only expectations are not applied to his install.

Publicly established points:

- SteamDB lists the original game as app `202170` and its Windows launch
  executable as `HKShip.exe`; the install directory is `SleepingDogs`.
- SteamDB lists a Windows depot named `SleepingDogsGerman` (depot `202184`).
  Its displayed 8 November 2012 manifest metadata totals 218 files and
  5.73 GiB, including 9 `.big`, 9 `.bix`, 2 `.pck`, 29 `.bik`, 6 `.dll`,
  3 `.exe`, 2 `.bin`, 3 `.dat`, 1 `.vdf` and 154 `.cab` files. The public
  page used here exposes counts/sizes, not a complete filename table, so
  exact archive stems are not treated as proven solely from this depot page.
- SteamDB also lists `SleepingDogsGermanExecutable` and a separate
  `SleepingDogsHiRes_DE` depot. The HiRes depot metadata contains 2 `.big`
  and 2 `.bix` files (4.07 GiB), consistent with an optional High Resolution
  Texture Pack rather than base-game Definitive content. The exact two stems
  still need confirmation from Burhan's report; `GameHD`/`CharactersHD` are
  therefore recorded as optional/heuristic for the original.
- PCGamingWiki states that the German version is a low-violence version,
  only supports German language support and does not support DLC. It also
  lists original config/save locations under `data\DisplaySettings.xml`,
  `data\HK Options` and `Data\HK*Slot*`. DLC absence is therefore not a
  missing-file error for Burhan's German original.
- A public original-install file listing names `HKShip.exe` plus root
  archives including `Animation`, `AnimationNIS`, `Characters`,
  `CharactersHD`, `Game` and `GameHD`, and audio under
  `Data/Audio/HK/SFX.pck` plus a language package such as
  `Data/Audio/HK/English(US).pck`. This proves `AnimationNIS` exists in the
  original and must not be used as a Definitive Edition marker. It does not
  prove the exact German language-package filename.
- `SeekFreeBoot.big` is publicly listed in original-era file listings, and
  `SeekFreeBoot.bix` appears in an original update file list. Because those
  listings are weaker than SteamDB metadata and the complete German manifest
  filenames were not publicly exposed in the sources checked, the app treats
  the pair as expected/heuristic: absence produces a warning, not a hard
  missing-core claim.
- `PrefabData.big/.bix` is publicly listed for the Definitive Edition. No
  equally reliable source checked here proved it as a required archive in
  the German 2012 original, so it is not required for Burhan's edition; if
  present it is recorded as optional/heuristic.
- `GameHD2.big/.bix` remains a Definitive Edition expectation/marker in this
  project and must never be reported missing for the 2012 original.

Detection/validation rules now used:

- Original 2012: `HKShip.exe` or `SeekFreeBoot.big`.
- Definitive Edition: `sdhdship.exe` or `GameHD2.big`.
- `AnimationNIS`, `GameHD` and `CharactersHD` do not flip an original
  install to Definitive/mixed.
- Original core expectation: `HKShip.exe`, `Animation`, `AnimationNIS`,
  `Characters`, `Game`, `Global`, `UI`, `Vehicles` as BIG/BIX pairs,
  `SFX.pck`, and one non-SFX language `.pck`. The exact German package name
  and path still need verification from Burhan's diagnostic report.
- German-version likelihood is only a heuristic from names/paths containing
  markers such as `german`, `deutsch`, `de-de`, `_de.` or `/de/`; it is not
  proof of store, region or authenticity.

Sources:

- https://steamdb.info/app/202170/config/
- https://steamdb.info:443/depot/202184/
- https://Steamdb.info/app/202170/depots/
- https://steamdb.info/depot/216960/
- https://www.pcgamingwiki.com/wiki/Sleeping_Dogs
- https://www.advanceduninstaller.com/SLEEPING-DOGS-9de5804c5e52f0d2e4eb813d00842d95-application.htm
- https://steamcommunity.com/app/202170/discussions/0/517142892061333536/

### BIG and BIX

The publicly documented Watto/Game Extractor specification for this archive
family states that `.big` contains the payload data, `.bix` contains the
details directory/index, data is little-endian, and compression is
identified as QCMP1. Its BIX header offsets, however, turned out to be
shifted/wrong for Burhan's real German-2012 file.

Verified against Burhan's real `UI.bix` (50,616 bytes; no game data is
stored in this repository):

- The BIX header starts with bytes `168, 64, 92, 44`.
- Two little-endian fields at offsets 4 and 8 store BIX file length - 16
  (50,600 in the verified file).
- A null-terminated debug/archive name starts at offset 44.
- The number of entries is a little-endian 32-bit value at offset 88
  (2,103 in the verified file).
- The entries-offset field at offset 92 stores 52, relative to the field
  position: entries begin at 92 + 52 = 144.
- A 32-byte null-terminated archive-name field starts at offset 112.
- The header totals 144 bytes; 144 + 2,103 * 24 = 50,616 exactly.
- Each directory entry is 24 bytes (six little-endian 32-bit words).

The parser accepts only this verified entries-offset layout and rejects
other values instead of guessing a directory position.

Entry field semantics were corrected in Milestone 5 using
Gibbed.SleepingDogs (`BigFileIndex.Entry` / `BigFileSize`, zlib licence,
Rick/"gibbed"), read as text reference only:

1. `id` (hash)
2. `offsetRaw` — payload offset in the BIG is `offsetRaw << 2`
3. `loadOffset`
4. `compressedSize` — the exact byte count stored in the BIG
5. `compressedExtra`
6. `uncompressedSize`

The earlier Watto-derived reading (compressed length = word 2 + word 3,
fifth word unknown) was wrong and would have read the wrong number of
bytes from the BIG; it has been replaced in code, UI and reports. Raw
words are still preserved in diagnostics. The BIX header layout is now
verified against Burhan's real `UI.bix`; entry payload semantics still
need confirmation against the paired `UI.big`, which could not be shared
through chat because of its size.

### QCMP decompression

Milestone 5 implements QCMP decompression in C++20
(`engine/core/include/sdie/Qcmp.hpp`). The format description and LZ
opcode semantics were adapted from Gibbed.SleepingDogs
(`QuickCompression.cs`) by Rick ("gibbed"), distributed under the zlib
licence. This project does not claim the algorithm as its own original
work; attribution is kept in code and documentation, as the licence
requires. The implementation itself is an independent, strictly
bounds-checked reimplementation with explicit error reporting:

- 64-byte header; magic `QCMP` (big-endian fields) or byte-reversed
  `PMCQ` (little-endian fields) are both recognized
- `type` and `version` must be 1, `dataOffset` must be 64
- Header carries `extraSize`, compressed size, uncompressed size and an
  uncompressed-data hash (preserved, not verified — the hash algorithm is
  not documented in the reference)
- Opcodes below 32 are literal runs of `opcode + 1` bytes
- Opcodes from 32 are back-references: mode 1 reuses one of 32 ring-buffer
  entries, other modes read a new offset (and, for mode 7, an explicit
  length byte) and store it in the next ring slot
- Every size, literal, offset, ring entry and output bound is checked
  before use; malformed streams fail with a message instead of reading
  out of bounds, and output is refused above a caller-set safety cap

Decompressed payloads are classified by magic bytes only (DDS, PNG, JPEG,
XML/JSON/plain text, Bink, RIFF/WAVE, Wwise BKHD/AKPK, otherwise
unknown). A DDS match additionally parses header metadata (dimensions,
mipmaps, FourCC, DX10/DXGI format). Classification does not prove a
payload is complete or renderable, and no asset is rendered yet.

Licence note: Gibbed.SleepingDogs is zlib-licensed; the Watto page is used
only as a factual format specification reference. SDmodding/TheoryEngine
code was not copied because no conventional open-source licence was
established for it.

No equally clear public specification for a standalone BIG header was found.
The app therefore reads only the first bytes of a `.big` file for display and
does not invent a BIG header parser.

Sources:

- https://mg.watto.org/specs.html?specs=Archive_BIG_5
- Gibbed.SleepingDogs by Rick ("gibbed"), zlib licence (format reference)

### Wwise PCK

Public Wwise format documentation identifies `.pck` packages by the `AKPK`
signature and little-endian layout. Sleeping Dogs uses two large packages in
the Definitive Edition depot, publicly listed as `SFX.pck` and a language
package under `data/Audio/SD2`. Original-install listings instead place
`SFX.pck` and the language package under `Data/Audio/HK`; the German
original depot metadata also lists two `.pck` files, but the exact German
language filename remains to be verified.

Milestone 3 classifies and inventories `.pck` files but does not parse or
decode Wwise banks/streams. That requires a separate, carefully licensed
audio-runtime design; Audiokinetic middleware cannot simply be redistributed.

Sources:

- https://wiki.xentax.spektr.name/index.php/Wwise_Audio_PCK
- https://SteamDB.info/depot/307691/

## Uncertainties and limits

- Public file lists do not prove that every store/language build has identical
  names or sizes.
- BIX directory entries use hashes; a complete filename table is not assumed.
- The BIX field labels and derived offset/length formulas need verification
  against real BIX/BIG pairs, ideally starting with the diagnostic report and
  then one small pair such as `UI.bix`/`UI.big` if ambiguity remains.
- QCMP1 decompression and the internal resource formats inside BIG archives
  remain separate research tasks.
- A valid inventory does not mean the Windows executable can run on iPadOS.
  Executing the real game still requires reimplementing or lawfully replacing
  the engine, rendering, physics, audio, UI, scripting and platform layers.
- The user's files must stay private and must not be committed to the public
  repository or redistributed in an IPA.
