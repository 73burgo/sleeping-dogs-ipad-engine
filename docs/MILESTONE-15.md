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

## 1.6.1 quality gate (24.12.2026, offline, not pushed/device-tested)

Offline replication of the app extraction path (Characters + Game)
against the real archives, software-rendered previews inspected
visually. Bugs found and fixed locally:

- Material slot layout: 8-word header + 16-word template slot +
  8-word slots (texture id at +6). The old 12-word stride missed the
  diffuse slot in most world materials (diffuse=0 for 613 meshes).
- UV stream: world meshes carry UV in field 19, characters in
  field 23; reading only 23 left the whole city at UV (0,0).
- Texture validation: descriptor length is a mip-chain prefix sum;
  the old exact-length check never matched, so legit diffuse maps
  with low smoothness were rejected by the renderer.
- Slot semantics: specular/normal slot types are never diffuse;
  emissive only as fallback. `_S`/`_N` textures no longer consume
  the texture cap.
- Early break stopped Game extraction after entry 389; priority /
  ref-target entries now always complete. Game texture cap 256,
  total budget 384 (renderer/cache consistent).
- Entry 2033 merged geo has no UV stream (field 19 = its own vertex
  stream): collision geo, no longer rendered (pink atlas slabs).
- Spawn moved into the market street (1039, -240, z 16.1), camera
  looks south-west down the stalls; old spawn was empty space 1.9 m
  above ground facing a wall.
- Alpha discard only for foliage/hair/eyelash/chain-link textures;
  DXT5 alpha is specular-packed (47% of the 18K body below the
  threshold). Failed texture uploads keep index alignment.
- Character A/B/C LOD variants render once, not stacked; no stage
  cars in the pedestrian market; NPC/mission positions near spawn;
  road fallback is dark asphalt, other fallback neutral concrete.

Measured offline after fixes: 336/344 scene refs resolve, 988
instances / 249,993 tris rendered after culling+budget, 95.6% of
rendered triangles use a real mapped diffuse texture (was 10.5%),
no magenta in sampled used textures, 116 AABB collision boxes.
Wei composite (18K body + WEI_HEAD/eyelash) renders solid and male;
head is small and the body is not a Wei outfit. Remaining wrong:
grey washed palette (no emissive/lighting model), flat fallback
ground (road diffuse ids exist in no archive), T-pose (no Havok
animation yet), east side of the street empty in this slice,
~177 MB JSON cache estimate, no device FPS measured yet.
Host tests pass. Version 1.6.1 build 23, cache v23.
