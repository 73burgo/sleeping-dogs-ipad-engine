# Milestone 11 — Version 1.2.0 Build 17

## Problem (1.1.0 device screenshot)

The scan appeared frozen: HUD showed 0 textures / 0 meshes, the loading
overlay blocked the screen and no report could be sent. Root cause: the
texture transform search materialized hundreds of full-size hypotheses per
texture, up to 64 textures per entry, up to 320 entries per archive and
192 MiB read budget per archive, at `.userInitiated` priority.

## Scan: never blocks, hard budgets, cache

- Scan runs at `.utility` priority; progress % + stage are shown, with a
  Cancel button. Cancellation is checked per archive and per entry.
- Per-archive budgets: Characters 48 attempts / 40 MiB, Game 36 / 40 MiB,
  Vehicles/CharactersHD 20 / 24 MiB. Entries capped at 2 MiB stored /
  4 MiB decompressed; work list capped at 72 entries per archive.
- Extraction only from Characters, Game, Vehicles, CharactersHD; other
  archives are header diagnostics only. Characters archive goes first so
  the player character arrives earliest.
- C++ perm/temp caps: 16 textures / 24 meshes per entry, max dimension
  1024, at most 32 texture descriptors examined, at most 40 transform
  hypotheses, at most 6 full decodes, early exit at score >= 80, gallery
  variants downsampled to <= 128 px.
- Extraction cache (`Documents/sdie-extraction-cache-v17.json`): textures,
  meshes, stats and the diagnostic report are saved after a successful
  scan and loaded instantly on the next start. Rescan refreshes it.
- Target: full scan < 60 s on the iPad Air M4 (to verify on device).

## Real Sleeping Dogs scene, no knockoff city

- Until real meshes are loaded, a loading screen with progress + cancel
  is shown instead of a procedural substitute city. UI stays reactive.
- The street is built from real meshes: building fronts
  (LTC_BLDALLEY / LBC_STRFRNTS / LBA_...) line both sides, original props
  stand on the sidewalks, the CUNGSAU pickup is the drivable/traffic car,
  AF/AS character groups are the player and NPCs.
- Procedural geometry is only the stage: ground, road, sidewalks, lamps,
  neon signs, string lights, target marker.
- HUD shows the names of the real meshes in the image, the character mesh
  name, validated texture count and diffuse-mapped count.

## Character + gameplay

- Player = best real character group (WEI/SHEN/PLAYER/HERO names first,
  then AF/AS SKIN_BODY/SKIN_HEAD from Characters.big), 1.82 m, with
  procedural walk/run vertex animation (leg/arm swing, bob) and punch
  arm thrust. Detailed Wei Shen figure only until the mesh is extracted.
- NPCs use other real character groups, evade a sprinting/driving player
  and flee after being punched.
- Drivable car: Interact near the car to drive (stick throttle/steering,
  Run = turbo), Interact again to exit.
- Mission chain ("Erreiche den Marktstand" → shrine → lockbox → market)
  with marker, distance and HK$ reward. Minimap, punch, jump, run,
  day/night and controller support remain.

## Risks

- Swift/Metal cannot be compiled locally (no Xcode); GitHub build decides.
- Character mesh orientation/scale and diffuse mapping must be verified
  on device; the report + HUD names show which mesh was chosen.
- Scan duration on device must be confirmed (< 60 s target).
