# Milestone 3: Real PC Game-Data Import

Milestone 3 adds the foundation for using Burhan's own Sleeping Dogs PC files.
It is an import and validation milestone, not a playable port yet.

## Implemented

- SwiftUI folder picker for the Sleeping Dogs PC installation folder
- Security-scoped, read-only access to the selected folder
- Persistent bookmark so the folder can be restored and rescanned on launch
- Recursive inventory with relative paths and file sizes
- Categories for EXE/DLL, BIG, BIX, Wwise PCK, video, config/data and other
- Original 2012 versus Definitive Edition heuristic detection
- Missing expected core archive/package report
- BIG/BIX pairing and zero-byte core-file warnings
- Largest-file list and scrollable full file list
- Small header probes only: up to 192 bytes per selected archive/index
- Conservative validation of the publicly documented BIX header
- C++20 inventory classification, edition detection, missing-file validation
  and BIX header parsing with synthetic unit tests
- Version 0.4.0, build 4

## Acceptance test on iPad

1. Install version 0.4.0, build 4 through Feather.
2. Tap **Select PC folder** in the Game Data panel.
3. Select the folder containing `sdhdship.exe` or `HKShip.exe`.
4. Confirm the detected edition, file count and total size.
5. Check missing core files, warnings, largest files and BIX header results.
6. Close and reopen the app; confirm the saved folder is restored and rescanned.

## Privacy and legal boundaries

- Game files are read in place.
- Nothing is copied into the app bundle, public repository or IPA.
- Nothing is uploaded, modified, extracted or redistributed.
- No DRM or platform-protection bypass is implemented.
- Import/validation does not execute the Windows game.

## Next technical step

After Burhan's actual inventory is known, the next step is a read-only BIX
directory reader and a single-resource proof of concept, followed by research
into QCMP1 decompression and the first real resource type that can be decoded
lawfully with original code.
