# Milestone 24 — 2.5.0 (Build 32)

Crowd rendering, audio gameplay hooks, 12 missions, decoded
handling table, neon night. Not pushed yet.

- Crowd Swift integration: segments from Night Market lanes and
  RoadNetwork sidewalk offsets, TrueCrowd density at the market,
  verified NPC sets, state clips, ground snap, distance tiers
  with FPS-adaptive caps, combat/vehicle/bump threats.
- Audio hooks: 24 event names verified against real SFX banks;
  footsteps (distance cadence), punch/kick swing+hit, block,
  KO, UI, car door, per-class engine loop, mission sting.
- Missions 9 -> 12: Bride to Be, The Wedding, Not Ping lead;
  NIS scenes and German objective keys verified against
  AnimationNIS/UI.big.
- Handling: real table decoded from Global.big entry 421
  (165 vehicle property sets); 10 classes with decoded mass,
  top speed, power, steering, brake, friction; sedan fallback.
  Field semantics inferred by magnitude/pattern, documented.
- Neon night: emissive split pre/post tonemap so signs feed
  HDR bloom, wet-street neon sheen, night bloom retuned;
  day unchanged.

Host tests: core/story/vehicle/wwise 4/4 pass. Swift compiles
first on GitHub Actions; crowd density, audio hooks and neon
need Burhan's device test.
