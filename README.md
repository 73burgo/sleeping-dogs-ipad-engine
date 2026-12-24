# Sleeping Dogs iPadOS Engine

Native iPadOS engine research project for iPad Air M4.

Current version: **1.1.0, build 38** (ground-fix bundle after the
1.0.0/build 37 restart; not the finished game and not yet verified
on the iPad — see `docs/BUILD-PHASE3.md`). The milestone notes
below are historical and do not describe the current version.

Milestone 13 (version 1.4.0, build 19) provided:

- Wei Shen as player (real WEI_HEAD mesh + diffuse on a real skin
  body, name in HUD), real NPC character groups, real city
  meshes/textures from Game.big, drivable real vehicle and real
  minimap texture; targeted priority entries from the offline
  inventory of the user's exact archives are extracted first,
  UI archive included, texture budget 96, mesh cap 96, cache v19
- See docs/MILESTONE-13.md

Milestone 12 (version 1.3.0, build 18) provided:

- **Perm/temp breakthrough**, verified on the real Global/SeekFreeBoot
  archives: perm and temp are separate BIX entries (no loadOffset
  split), paired by `max(vn[12]+vn[13]) == temp decompressed size`;
  texture dimensions from `vn[3]`, direct BC decode, no transform
  search (377 textures decoded from Global, 9 from SeekFreeBoot,
  LIMO01 mesh and 1.80 m ULTRALOWPED character recognized)
- Real textures on real meshes via material diffuse slots resolved
  globally by resource ID; ULTRALOWPED character as player, NPCs,
  building fronts, LIMO01/CUNGSAU drivable car
- Fast bounded scan with temp-entry cache and extraction cache v18;
  gallery shows real named textures, HUD shows validated/diffuse

Milestone 11 (version 1.2.0, build 17) provided:

- Non-blocking scan with progress %, cancel button, hard per-archive
  budgets (Characters first) and an extraction cache in Documents, so the
  second start is instant; loading screen instead of a knockoff city
  until real meshes are loaded
- Street built from real Sleeping Dogs meshes (building fronts, props,
  CUNGSAU pickup, AF/AS character groups as player + NPCs); procedural
  geometry is only the stage (ground, road, lamps, neon)
- Procedural walk/run/punch animation on the real character mesh,
  fleeing NPCs, drivable car and a mission chain with HK$ rewards

Milestone 10 (version 1.1.0, build 16) provided:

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
  Burhan's 0.7.2 report resolved the entry layout: raw QCMP at
  `entryOffset + loadOffset` fails, but searching the nominal stored
  region (`compressed + extra` bytes at the entry offset) finds QCMP
  magic at variable offsets (UI 1504, Animation 2640/608, Characters
  3288/592, Vehicles 1528/1840), and the header there declares exactly
  the BIX compressed/decompressed sizes. 0.8.0 therefore treats the
  bytes before the magic as the variable perm/chunk prefix, reads
  `compressed + extra` bytes starting at the magic (bounded by the BIG
  size, so entries near EOF report a precise short read instead of
  aborting), accepts total or temp (`decompressed - loadOffset`) output
  sizes, and searches prefix and decompressed output for embedded
  DDS/PNG/JPEG signatures. `loadOffset` is only the logical perm/temp
  split, never a stored prefix length. See `docs/MILESTONE-6.md`
- A playable third-person test zone as the main view after auto-scan:
  walk/run/jump with a stylized capsule player (not an original model),
  touch joystick, Run/Interact/Jump buttons, touch camera orbit and
  pinch zoom, optional game controller, AABB collision, an interactable
  door, dynamic resolution, and ground/buildings/signs/props textured
  with real textures extracted from Game/Characters/Vehicles/UI archives
  (bounded, environment archives first, UI last). HUD shows FPS,
  position, real texture count, QCMP successes and model candidates.
  The diagnostic panel stays available via the Game Data button.
- Chunk-tree analysis of decompressed payloads: nested chunk parsing
  with type-ID statistics and vertex/index model-candidate heuristics
  in the diagnostic report
- Perm/temp extraction (Milestone 8): decompressed entries split at
  `loadOffset` into perm (chunk/resource headers) and temp (texture
  payload). Texture descriptors (`0xCDBFA090`, DXT1/3/5) decode from temp
  into Metal textures; material (`0xF5F8516F`), stream (`0x7A971479`) and
  mesh-info (`0x6DF963B3`) chunks yield real submeshes with UVs and
  diffuse-texture mapping. Milestone 9 makes the result visible: texture
  candidates are ranked by material diffuse need and visible city/prop
  names (specular/normal/minimap/FX sink), up to 48 textures are loaded,
  diffuse ids resolve globally across entries/archives, and original
  character/vehicle/prop meshes are axis-corrected, scaled to real-world
  height and placed in a neon Hong Kong night street with fog, market
  stalls, red lanterns, a texture gallery wall and named shrine/lockbox/
  bodybag props. See `docs/MILESTONE-9.md`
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
