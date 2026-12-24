# Milestone 19 — Riesen-Update (2.0.0, build 27)

Bundles the seamless-city work (1.9.0, never shipped separately)
with the fixes from Burhan's 1.8.0 device test. Cache v27.

## What changed

- **Real collision.** The old filter (`extent < 14 m`,
  `player.y < 1.2`) excluded every large building, so Wei walked
  through walls. Now every solid instance near the player
  (buildings included) contributes an AABB, and steep/flat
  triangles from the placed scene geometry itself (spatial
  hashed, capped) stop the capsule at counters, railings and
  stairs. Movement is swept in 0.15 m substeps (no tunnelling),
  push-out gives wall sliding, tops within 0.5 m are step-up.
- **Ground from geometry.** Floor height is the highest walkable
  scene triangle / ground AABB top under Wei (barycentric raycast
  in XZ), with slope/stair sticking. The histogram street level
  is only a fallback where no geometry is resident.
- **Soft shadow.** The black box under Wei/NPCs/cars is gone;
  a radial-alpha elliptical disc is drawn last, blended, depth
  tested without depth write.
- **Original camera.** Locked behind Wei at shoulder height
  (4.3 m walk / 5.4 m sprint / 7.6 m driving, pitch ~0.16,
  vertical FOV 0.98 rad, shoulder offset, damped follow).
  Dragging only adds a temporary look offset that decays back;
  no free camera, no pinch zoom.
- **Original combat.** No punching while sprinting or driving —
  sprint brakes into the fighting stance first. Punch roots Wei,
  locks onto the nearest NPC and chains the real clips
  `STR_LCombo01..05` + `STR_HCombo01_SideKick_Mid` with
  `STR_Idle_Ready` between hits. New Block (`DEF_Block_HI_Center`)
  and Dodge (`DEF_Evade_Dodge`) buttons/states, German labels
  (Schlag/Block/Ausweichen/Laufen/Einsteigen/Springen).
- **NPCs.** Real AM bodies/heads with varied PED clips (two walk
  cycles, hands-in-pockets idle, arms-crossed idle), standing on
  the real ground.
- **Vehicles.** Drivable real vehicle everywhere with swept
  collision and ground snap; ambient traffic (real meshes,
  ground-snapped) outside the pedestrian Night Market.
- **Textures — the grey-city root cause.** Material parameters
  are 32-byte records after an 8-word header; the old parser
  skipped the first two records, so diffuse (`0xDCE06689`) was
  missed and specular/normal maps were shown instead. Full
  census of all 37,380 Game.big materials: strict param-hash
  selection (diffuse > layers > self-illum > damage) resolves
  99.7% of submeshes; the five district entries go from
  4-25% real diffuse to 98.5-100% (scene triangles 99.6-100%).
  Hash pairing `tempHash = permHash XOR 0xEF5D0004` stays
  (size pairing was wrong in 75% of Game pairs). Unmapped
  diffuse still falls back to a real material of the same
  family instead of flat grey.
- **HUD/Minimap.** Real MMAP_CHIP tiles + ring/north icon from
  UI.big (1.9.0), German mission/info texts.

## Honest limits

- Not the full game: no story missions/NIS playback, no Wwise
  audio, no enemy combat AI (NPCs flee), collision is
  AABB+triangle approximation of the original MOPP, ambient
  traffic follows the street axis rather than RoadNetwork lanes,
  first scan rebuilds the catalog (cache v27).
- Swift is not compilable on the dev VM; first compile check is
  GitHub Actions, then Burhan's device test (walls, floor,
  camera, combat while sprinting, shadow).
- **App icon.** Burhan's Sleeping Dogs cover is the permanent
  app icon, cropped square (Wei + logo centred). The artwork is
  proprietary, so it is not committed to the public repo:
  `tools/inject_app_icon.py` injects all 15 iOS sizes into the
  unsigned IPA locally after the GitHub build and patches
  Info.plist; Feather then signs it. Verified on the 1.8.0 IPA
  (15 icon files, CFBundleIcons present).
