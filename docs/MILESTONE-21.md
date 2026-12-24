# Milestone 21 — 2.2.0 (Build 29, Cache v29)

Bundles 2.1.0 (enemy combat AI, first story NIS, German
localization, RoadNetwork lane traffic, FPS/NPC/minimap fixes)
with Burhan's 15:40 device feedback fixes. Not delivered
separately.

- Free-look camera: full 360-degree touch orbit, pitch up/down,
  stays put; auto-return only while moving after 3 s idle.
  Movement is relative to the actual camera.
- Ground: 5-point foot sampling, reference clamped to last
  ground, grounded snap every frame; Wei cannot end a frame
  below the floor.
- Combat: directional blocks (HI/MID/LO x LFT/RIT/Center),
  light chain with alternate backhand/back-spin, heavy kick
  finishers, rotating counters, Tong grapple grab on interact.
  Clips extracted from Animation entries 819/962/727/78/320.
- Performance: decoded-vertex, NPC set, outfit and vehicle
  caches (no per-frame filtering/decoding), static budget
  480k indices, reach 210 m, far plane 300 m, faster dynamic
  resolution. 60 FPS is the target, not claimed pre-device-test.
- Graphics: specular from the original alpha mask, night rim
  light, ACES filmic tonemapping, saturation grade.

Honest limits: Swift compiles first on GitHub Actions; FPS,
NPC detail and ground behaviour need Burhan's device test.
No in-app audio yet.
