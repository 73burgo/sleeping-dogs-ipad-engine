# Sleeping Dogs iPadOS Engine

Native iPadOS engine research project for iPad Air M4.

Milestone 6.2 (version 0.7.2, build 12) provides:

- A C++20 engine core with math, frame statistics, dynamic resolution,
  world-streaming cell/LOD logic and game-data inventory validation
- A SwiftUI iPad app shell
- A native Metal renderer with directional shadows and materials
- A streamed original city district with near/medium/far levels of detail,
  an enterable cafe interior, day/night cycle and weather states
- Read-only import of the user's own Sleeping Dogs PC folder with three
  independent routes, after both SwiftUI `.fileImporter` and a SwiftUI-sheet
  UIKit picker failed to deliver a selection on Burhan's iPad:
  1. **Select PC folder** presents `UIDocumentPickerViewController`
     (`[.folder]`, `asCopy: false`) imperatively from the topmost view
     controller of the active window scene, with the delegate retained
     strongly by the model until selection/cancellation
  2. **Select HKShip.exe** accepts an arbitrary file (`.data`/`.item`),
     scans its parent folder while keeping the file's security scope open,
     and reports clearly if iPadOS granted access to the file only
  3. **Scan app folder** scans `Documents/SleepingDogs` (or game files
     directly in `Documents`); `UIFileSharingEnabled` and
     `LSSupportsOpeningDocumentsInPlace` expose the SD Engine folder in the
     Files app so the game folder can be copied/moved there
  Every route shows visible status/error messages; the folder route keeps a
  persistent security-scoped bookmark
- Recursive file inventory, edition detection, missing-core-file checks,
  BIG/BIX pairing warnings and conservative BIX header validation
- A specific profile for Burhan's German Steam original (2012): `HKShip.exe`
  detection, no Definitive-only `GameHD2` requirement, `AnimationNIS` treated
  as an original archive, optional HD texture archives, heuristic
  `SeekFreeBoot` handling and German language-package reporting
- Read-only BIX directory diagnostics with raw entry words, derived payload
  ranges, duplicate/outside-BIG checks and shareable text/JSON reports
  containing metadata only, never asset contents
- Real asset sampling: for every BIX/BIG pair the scan reads a bounded
  selection of actual entries from the BIG (UI archive first, at most
  8 samples there and 4 elsewhere, each at most 1 MiB compressed /
  4 MiB decompressed, at most 4 MiB read per archive), decompresses QCMP
  payloads with a bounds-checked C++20 implementation and classifies the
  result by signature (DDS/PNG/JPEG/XML/JSON/text/Bink/RIFF-WAVE/Wwise).
  Recognized DDS payloads report header metadata (dimensions, mipmaps,
  FourCC, DXGI format). Reports contain sample metadata and at most
  16 payload bytes as hex per sample, never asset contents
- Auto-scan on launch of `Documents/SleepingDogs` and `Documents`, with a
  bounded UI-first search through real BIG entries for the first decodable
  DDS/PNG/JPEG texture. DDS BC1/BC2/BC3 and uncompressed formats are
  CPU-decoded in C++; BC7 is uploaded natively to Metal. The texture is
  shown in a Metal overlay with archive, entry, hash, size and format.
  Burhan's real diagnostic report (248 files, 7,223,676,758 bytes, all
  BIX directories valid) showed compressed entries begin with zero bytes at
  the entry offset. The clean-folder 0.7.1 report (245 files,
  6,818,670,198 bytes, 9 BIG/BIX) showed no QCMP magic at
  `entryOffset + loadOffset` either, but compressed-looking data there and
  `decompressed - loadOffset` almost equal to `compressed`. 0.7.2 therefore
  probes for a QCMP header first and otherwise decompresses a headerless
  raw QCMP stream of `compressed + extra` bytes to exactly
  `decompressed - loadOffset` bytes, reports mode/consumed bytes/first
  decompressed bytes, searches prefix and raw result for embedded
  DDS/PNG/JPEG signatures, and on failure searches the bounded stored
  entry region for QCMP magic. The stored footprint used for outside-BIG
  diagnostics is `compressed + extra` at the payload offset; counting
  `loadOffset` as stored bytes produced false warnings. See
  `docs/MILESTONE-6.md`
- Touch-first input direction for the eventual game; Bluetooth controller
  support is optional
- CMake/Xcode project generation
- GitHub Actions workflow for an unsigned device IPA and simulator app

The game-data import inventories, validates and samples files in place. It
does not copy, extract to disk, upload or execute proprietary game data.

QCMP format handling was adapted from Gibbed.SleepingDogs by Rick
("gibbed"), distributed under the zlib licence; see
`docs/GAME-DATA-RESEARCH.md` for attribution.

This repository contains no proprietary Sleeping Dogs code or assets. It is an independent engine project and does not claim to be a complete port of the commercial game.

## Local core test

The platform-independent C++ core can be tested on Linux, macOS or Windows:

```bash
cmake -S . -B build/host -DSDIE_BUILD_IPAD_APP=OFF -DSDIE_BUILD_TESTS=ON
cmake --build build/host
ctest --test-dir build/host --output-on-failure
```

## iPad simulator build on macOS

Generate the app icon first:

```bash
python3 tools/generate_app_icon.py
```

Then configure and build:

```bash
cmake -S . -B build/ios-simulator -G Xcode \
  -DCMAKE_SYSTEM_NAME=iOS \
  -DCMAKE_OSX_SYSROOT=iphonesimulator \
  -DCMAKE_OSX_ARCHITECTURES=arm64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=26.0 \
  -DSDIE_BUILD_IPAD_APP=ON

cmake --build build/ios-simulator --config Debug -- \
  -sdk iphonesimulator CODE_SIGNING_ALLOWED=NO
```

## Unsigned IPA

The `iOS Build` workflow builds an unsigned ARM64 device app and uploads
`SleepingDogsIPadEngine-unsigned.ipa` as a GitHub Actions artifact. The IPA is
intended to be signed and installed by the device owner with a tool such as
Feather. No Apple Developer Program membership or signing secrets are stored in
this repository.
