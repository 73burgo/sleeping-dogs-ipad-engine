# Milestone 4: BIX Directory Diagnostics

## 4.3 update: robust import fallbacks (version 0.5.3, build 8)

Version 0.5.2 still did not deliver a folder selection on Burhan's iPad:
tapping **Open** in the picker did nothing. Version 0.5.3 therefore does not
retry the same presentation path. It provides three independent import
routes, each with visible status/error messages:

1. **Select PC folder** — `UIDocumentPickerViewController`
   (`forOpeningContentTypes: [.folder]`, `asCopy: false`) is presented
   imperatively from the topmost view controller of the active
   `UIWindowScene`, not nested in a SwiftUI `.sheet`. The model retains the
   delegate and picker strongly until exactly one terminal callback
   (selection, cancellation or swipe-dismiss) arrives, verifies after
   presentation that UIKit really put the picker on screen, and feeds the
   existing scan/bookmark path.
2. **Select HKShip.exe** — a file picker (`.data`/`.item`, because `.exe`
   has no registered UTType on iPadOS) accepts `HKShip.exe`; its parent
   folder becomes the scan root while the file's security-scoped access is
   kept open for the whole scan. The parent is probed first: if iPadOS
   granted access to the file only, the panel says so explicitly and points
   to the app-folder route instead of scanning nothing. No parent bookmark
   is saved on this route, because the grant may cover only the file.
3. **Scan app folder** — `UIFileSharingEnabled` and
   `LSSupportsOpeningDocumentsInPlace` in `Info.plist` expose the app's
   Documents folder as the **SD Engine** folder in the Files app. Burhan can
   copy or move `SleepingDogs` into it there; the button then scans
   `Documents/SleepingDogs`, or the game files directly if they were copied
   into `Documents` itself. If neither is found, the panel explains exactly
   what to copy where. This route needs no picker and no security scope.


## 4.2 update: UIKit folder picker fix (version 0.5.2, build 7)

On Burhan's iPad, SwiftUI's `.fileImporter` folder picker opened and could be
navigated into `SleepingDogs`, but tapping **Open** did not deliver a folder
selection; long-pressing the folder from its parent also did not start the
scan. Version 0.5.2 therefore replaces `.fileImporter` with a UIKit
`UIDocumentPickerViewController` wrapped in `UIViewControllerRepresentable`,
configured with `forOpeningContentTypes: [.folder]`, `asCopy: false` and
`allowsMultipleSelection = false`. Delegate callbacks handle selection,
explicit cancellation and swipe-to-dismiss, clear the presentation state once,
and feed the existing `handleImporterResult` scan/bookmark path. The panel now
shows selection/cancellation status and disables Select/Rescan while the
picker or a scan is active.

## 4.1 update: German Steam original profile (version 0.5.1, build 6)

Burhan confirmed that his copy is the German Steam version of the 2012
original, not the Definitive Edition. The inventory therefore detects the
original from `HKShip.exe`/`SeekFreeBoot`, does not require Definitive-only
`GameHD2`, treats `AnimationNIS` as an original archive, records
`GameHD`/`CharactersHD` as optional High Resolution Texture Pack archives,
and reports `SeekFreeBoot`/`PrefabData` only as optional/heuristic for this
edition. Language packages under `Data/Audio/HK` are listed explicitly;
the exact German `.pck` filename still has to be verified from Burhan's
diagnostic report.

Milestone 4 continues the real Sleeping Dogs PC-data route. It does not add a
replacement city or claim that the game is playable yet. The goal is to read
and diagnose the directory inside Burhan's own `.bix` index files safely, so
the next steps can be based on verified real-file metadata.

## Implemented

- C++20 read-only BIX directory parser for byte samples starting at offset 0
- Robust handling of truncated samples, directory prefixes, trailing bytes,
  duplicate hashes, zero lengths and payload ranges outside the paired BIG
- Six raw little-endian 32-bit words preserved for every parsed entry
- Documented field labels: hash, payload offset words, compressed length 1,
  compressed length 2, unknown, decompressed length
- Derived payload offset (`offsetWords * 4`) and compressed length
  (`compressedLength1 + compressedLength2`) using 64-bit arithmetic
  — **superseded by Milestone 5**: Gibbed.SleepingDogs field semantics
  (`loadOffset`, `compressedSize`, `compressedExtra`, `uncompressedSize`)
  replaced this reading; see `docs/MILESTONE-5.md`
- Swift import panel shows, for each BIX:
  - declared and parsed entry counts
  - archive name, directory size and trailing bytes
  - paired BIG path/size and outside-BIG count
  - duplicate-hash and zero-length diagnostics
  - first eight entries with raw words and derived values
  - warnings and errors
- Only the verified 144-byte header and a capped directory sample are read. BIG payload
  bytes are not read, copied, extracted or uploaded.
- Shareable diagnostic report as text or JSON containing only file names,
  sizes, inventory data and BIX directory metadata. It contains no asset
  contents and can be sent to Muse for analysis.
- Version 0.5.3, build 8

## Input plan

Touch is the preferred input method for the eventual iPad game. The existing
touch camera remains the primary test input, and future gameplay controls
should be designed touch-first for the 11-inch landscape display. Burhan's
Bluetooth controller is optional support, not a requirement.

## Acceptance test on iPad

1. Install version 0.5.3, build 8 through Feather.
2. Open **Game Data** and try the routes in order until one starts the scan:
   - **Select PC folder**: select the `SleepingDogs` folder itself and tap
     **Open**. Status should change to “Folder selected … Starting scan…”.
   - **Select HKShip.exe**: select `HKShip.exe` inside `SleepingDogs`.
     Status should show the file check and then scan its folder, or clearly
     report that only the file is accessible.
   - **Scan app folder**: first copy/move `SleepingDogs` into the
     **SD Engine** folder in the Files app, then tap the button. Status
     should report the found folder and start the scan, or explain that it
     was not found yet.
   Cancelling either picker must show a cancellation status instead of
   leaving the panel unchanged.
3. Confirm the detected edition is the 2012 original, then check total size, language packages, optional files and the missing-file list. `GameHD2` must not appear as missing.
4. Check each BIX result: declared entries, parsed entries, paired BIG,
   outside-BIG count, warnings and first raw entries.
5. Share the text or JSON diagnostic report with Muse.
6. Report any crash, wrong edition, missing archive or BIX error exactly as
   shown.

## Known limits

- The field meanings come from one public format specification and still need
  verification against Burhan's real BIX/BIG pairs.
- The fifth 32-bit word remains `unknown`; no meaning is invented for it.
- Hash values are not resolved to filenames yet.
- QCMP1 decompression is not implemented because no sufficiently reliable
  public algorithm specification was found.
- No BIG payload, model, texture, animation, audio, script or mission data is
  decoded in this milestone.
- A valid directory does not prove that the paired BIG payload is intact or
  that the Windows executable can run on iPadOS.

## Real files needed for verification

The diagnostic report may be enough for the first verification pass. If field
meanings remain ambiguous, the most useful real files are one small complete
pair, preferably `UI.bix` plus the exact size of `UI.big`, followed by
`Global.bix`/`Global.big`. The BIX files themselves should only be shared
privately if requested; they must not be committed to the public repository.
