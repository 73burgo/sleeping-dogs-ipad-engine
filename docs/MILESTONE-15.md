# Milestone 15 — Night Market slice (1.6.0, build 22)

Original world placement from scene chunk `0x7480E00B`
(NP_NIGHTMARKET_04, Game.big entries 1496 + geo 2033):

- C++ scene parser (`SceneChunk.hpp/.cpp`): refs, instances with
  row-vector 4x4 matrices, local boxes, world bbox, size-formula check.
  Host-tested with a synthetic chunk; offline-verified on the real
  entries (344 refs / 2508 instances, formula ok).
- MeshInfo resource ids on extracted meshes; scene refs resolve
  through a global id -> entry index built during the scan. Ref-target
  entries (1388, 1164, 389, 448, ...) decode lazily with raised limits;
  only scene-placed meshes are kept. Offline: 329/344 refs resolve in
  the first six entries.
- Stride-8 quantized geo positions (i16 * 1/64 m) for merged geometry.
- Renderer: static batches from instance matrices (AABB-distance
  culled, vertex-capped), spawn at game ~(1065, -235), AABB collision
  from instance boxes, Wei Shen stays the player.
- Fixes from the 1.5.0 screenshot: Wei body is 18K_BRAWLERA01 or a
  streetworker (never AS_026/AF_/Tiffany); `_S`/`_N` textures are never
  diffuse/fallback/ground (magenta alpha-packed), only `_D`; red/purple
  fallback tints and neon wireframe boxes removed.
- Cache v22. Not yet device-tested.
