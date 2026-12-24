# Milestone 23 — 2.4.0 (Build 31)

Bundles 2.3.0 with HIRC event audio, crowd logic, extended mission
scripting, SSAO/bloom and real driving feel. Not pushed yet.

- HIRC event audio: clean-room Wwise bank parser (version 65, all
  object types 1-19), event -> action -> sound/container -> media
  resolver, bank-local IDs, random/switch variation, layered
  blend/actor-mixer, music segment->track. Verified on the user's
  files: SFX.pck 656 banks, 35,155 objects, 2,750 events,
  2,049 resolve to media, 0 parse errors, 0 media without a
  DIDX/stream entry; event names via FNV-1 hash (137 names from
  HKShip.exe strings match real event ids); end-to-end decode of
  footstep/gunshot/UI events is non-silent. Swift playEvent(named:)
  with layered node pool. Switch values, RTPC/state/attenuation,
  volume/3D/loops not yet evaluated.
- Crowd: 28 verified NPC sets, walk-segment simulation, spawn
  annulus 16-55 m, density by segment type, separation, dodge,
  combat/gunshot/vehicle/bump reactions, hard cap 96 peds.
  Swift rendering integration still open.
- Missions: chain 5 -> 9 (Club Bam Bam, Meet the New Boss,
  Uncle Po, Hotshot police lead), NIS scenes/markers and German
  objective keys verified against AnimationNIS/UI.big, scripting
  runtime (objectives, markers, rewards, unlock rules) and a
  64-byte checksummed save state. Objective order/radii/rewards
  are engine design values, marked in code.
- Graphics: half-res SSAO (16-sample kernel, bilateral blur,
  auto-off below 42 fps), bloom (bright pass, two blur levels,
  neon night glow), HDR MSAA scene target with full fallback to
  the 2.3 path if post pipelines fail on device.
- Driving: C++ bicycle model, speed-sensitive steering, grip /
  slip angle, handbrake drift, brake-then-reverse, collision
  reaction with bounce/scrub/shake, FOV kick and speed camera
  distance. Handling params are sedan defaults until a handling
  table is decoded from the files.

Host tests: core/story/vehicle/wwise all pass. Swift compiles
first on GitHub Actions; SSAO/bloom, event audio and driving
need Burhan's device test.
