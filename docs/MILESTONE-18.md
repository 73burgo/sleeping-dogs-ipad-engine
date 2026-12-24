# Milestone 18 — Seamless city, Wei outfit, NPC animation (1.9.0, build 26)

Whole-city traversal instead of district teleports, real Wei outfit,
animated NPCs, real HUD/minimap textures.

## Seamless city streaming

- Full catalog pass on first scan: every Game.big entry is decoded
  once and only metadata is kept (970 scene cells / 463 names /
  346,882 instances, global MeshInfo-id -> entry and texture-id ->
  entry indexes, BIX entry table). Cached (cache v26), so later
  starts are instant. QCMP magic search uses optimized substring
  search; the pass reports progress ("Stadt-Katalog: Eintrag …").
- C++ `CityCatalog` module: catalog chunk-walk parser (scene cells
  without instances, mesh/texture ids), blob bridge for Swift, and
  the entry streaming planner (host-tested): active cells from the
  1.8.0 scene planner, prefetch decode inside 340 m bbox distance,
  eviction beyond 520 m (hysteresis), residency cap 176 entries,
  max 28 loads per replan, nearest first.
- Renderer: catalog replans every 25 m of movement; entries decode
  on a serial background queue (perm + paired temp, wanted meshes +
  diffuse textures only), merge into residency (texture slot pool
  with reuse, cap 900), and evict when far. Walking/driving across
  the whole ~4.4 x 4.7 km city restreams continuously; the Stadt
  button remains as a teleport shortcut.
- Offline route simulation (Night Market -> Central -> Kennedy
  Town -> Aberdeen -> Ferry -> Night Market, 6.8 km): no coverage
  gaps, max 118 resident entries, ~1,043 entry loads over the route.
- Ground height follows the street: histogram of instance
  translation z within 60 m (mode = street level, verified at all
  district spawns), smoothed, with continuity guard against
  roof/bridge modes. Player/NPC/car/floor use it; city bounds are
  the full map extent instead of the old +-600 m box.

## Wei outfit + NPC animation

- Real Wei outfit instead of the 18K brawler body (offline-verified
  modular clothing, same authoring space): `T_TSHIRT` (Characters
  #1678, variant textures #2276), `P_JEANSBOOT` (#188 + #853),
  `S_WHITETOPS` (#3945 + #3216), plus `WEI_HEAD`. All skinned with
  the Havok locomotion/jab clips; 18K body remains the fallback.
  Helper bones missing from BasicMale are weight-renormalized.
- NPCs: real `AM_*` bodies + matching heads (AM_020 #27 + head
  #2863, AM_B_014 #131, AM_012 #165) skinned with real PED clips
  (`PED_Walk_CYC_2` Animation #716, `PED_Idle_HandsInPockets` #5;
  run clip when fleeing). Procedural NPCs remain the fallback.

## HUD / minimap

- Real minimap: `MMAP_CHIP_x_y_WORLDMAP` tiles (130 tiles,
  3328x2560 assembled map) decoded on demand from UI.big for the
  tile under the player, with `HUD_MINIMAP_OUTER_RING` and
  `ICON_NORTH` overlays. Mapping verified offline against the
  assembled map: px = x + 1664, py = 1280 - y, 1 px = 1 m (the
  Ferry Terminal north edge clamps to the top tile row). A UI
  catalog pass (texture name -> entry) makes tiles/HUD textures
  addressable by name; UI extraction cap raised to 24 with HUD
  core/icon priority entries.
- HUD title reflects the whole city once the catalog is complete;
  streaming label shows active/catalog cells and resident entries;
  district label follows the nearest active catalog cell.

## Honest limits

- First scan is longer (catalog pass over all 5,299 Game entries,
  ~2.7 GB decompressed; progress shown, cancel keeps the game
  playable). Cache v26 invalidates the old cache once.
- Swift not compilable on the dev VM; first real check is GitHub
  Actions, then device test (scan time, streaming FPS while
  walking between districts, ground height on slopes/bridges).
- Collision is still instance AABBs (no MOPP/NavMesh); merged geo
  without UVs is not rendered, so some ground stays the stage
  floor; NPCs are ambient walkers near the player, no traffic AI,
  missions/story/audio still open.
- Entry decode is serial; sprinting/driving fast can outrun
  prefetch briefly (instances pop in when their entry lands).
- Perm/temp pairing corrected: exact rule tempHash = permHash XOR
  0xEF5D0004 (572/572 UI pairs, Game 5298/5299 partner exists);
  size-only pairing was ambiguous for equal-size temps (minimap
  tiles) and could pick a wrong temp.
