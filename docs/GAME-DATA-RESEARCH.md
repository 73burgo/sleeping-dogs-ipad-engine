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

### Original 2012 PC layout

Public SteamDB metadata for a German original-game depot lists 9 `.big`,
9 `.bix`, 2 `.pck`, 29 `.bik`, DLLs and configuration/data files. Public file
listings identify `HKShip.exe` as the original executable and show many of the
same archive stems as the Definitive Edition, plus `SeekFreeBoot.big`.

The original edition is therefore detected from `HKShip.exe` or
`SeekFreeBoot.big`, while the Definitive Edition is detected from
`sdhdship.exe`, `GameHD2.big` or `AnimationNIS.big`. These are heuristics, not
proof of authenticity or completeness.

Sources:

- https://steamdb.info/depot/202184/manifests/
- https://learn.microsoft.com/en-us/answers/questions/2709829/hkship-exe-has-stopped-working-with-sleeping-dogs

### BIG and BIX

The publicly documented Watto/Game Extractor specification for this archive
family states:

- `.big` contains the payload data.
- `.bix` contains the details directory/index.
- Data is little-endian.
- Compression is identified as QCMP1.
- The BIX header starts with bytes `168, 64, 92, 44`.
- Two little-endian fields at offsets 4 and 8 store BIX file length + 16.
- A 36-byte null-terminated archive-name field starts at offset 68.
- The number of files is a little-endian 32-bit value at offset 112.
- The documented header layout totals 192 bytes.
- Each directory entry is 24 bytes and contains a hash, an offset multiplier,
  compressed-length fields, an unknown field and a decompressed length.

Milestone 3 implemented conservative BIX header validation from those
documented fields. Milestone 4 adds a read-only directory parser that keeps
all six raw 32-bit words per entry and exposes the two derivations stated by
the specification: payload offset is the offset word multiplied by four, and
compressed length is compressed length 1 plus compressed length 2. The fifth
word remains unknown. These labels and derivations are treated as documented
hypotheses until they are verified against Burhan's real BIX/BIG pairs.

The parser does not decompress QCMP1 data, extract assets, resolve hashes to
filenames or claim that a valid directory proves the payload is intact. A
search on 23 December 2026 found the QCMP1 name and the directory layout in
the Watto/Game Extractor specification, but no sufficiently reliable public
QCMP1 bitstream/algorithm specification or clearly licensed reference
implementation suitable for copying. QCMP1 decompression therefore remains
unimplemented rather than guessed.

Licence note: the Watto page is used only as a factual format specification
reference. No Watto/Game Extractor code was copied. SDmodding/TheoryEngine
code was likewise not copied because no conventional open-source licence was
established for it.

No equally clear public specification for a standalone BIG header was found.
The app therefore reads only the first bytes of a `.big` file for display and
does not invent a BIG header parser.

Source:

- https://mg.watto.org/specs.html?specs=Archive_BIG_5

### Wwise PCK

Public Wwise format documentation identifies `.pck` packages by the `AKPK`
signature and little-endian layout. Sleeping Dogs uses two large packages in
the Definitive Edition depot, publicly listed as `SFX.pck` and a language
package.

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
