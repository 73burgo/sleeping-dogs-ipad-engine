# Milestone 6: Auto-scan and first real texture in Metal

Version 0.7.0, build 10.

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
2. Install 0.7.0 build 10 with Feather and open the app.
3. Without tapping a picker, the auto-scan should start.
4. A real texture should appear in the Metal overlay with hash/size/format,
   or a clear no-texture status should be shown.
