# Milestone 9: Hong Kong night street with real assets

Version 1.0.0, build 15.

Burhan's 0.9.0 report proved extraction worked (765 QCMP successes, 413
texture descriptors, 10 loaded textures, 24 real meshes) but showed no
visible progress: every mesh had `textureIndex=-1`, the loaded textures
were mostly minimap/specular/FX, and character mesh bounds were ~0.36 m
tall in Z. Causes: only the first 8 texture descriptors per entry were
decoded, only 8 textures per archive / 24 total were kept, scanning
stopped early, and diffuse ids were only resolved inside one entry.

## Fixes

- C++ perm/temp parser records every material slot (type, texture id,
  material id). Materials without the known diffuse slot
  (`0xDCE06689`) but with exactly one non-zero slot use it as diffuse.
  Slot-type counts and diffuse-mapped mesh count are in every summary.
- Texture candidates are ranked before decoding: textures referenced as
  diffuse by a material in the entry first, then visible diffuse names
  (`_D`, BUILDING, ROAD, STREET, WALL, SIGN, SHOP, CONCRETE, ASPHALT,
  BRICK, LANTERN, SHRINE, ...), then larger payloads. Specular, normal,
  minimap and FX names sink. Up to 64 textures per entry.
- Swift scan: up to 48 textures total (Game 24, Characters/Vehicles/HD
  14, Global 10, UI 4), larger entries (8 MiB stored / 32 MiB
  decompressed), 320 attempts and 192 MiB read budget per non-UI
  archive, and scanning continues until 24 meshes are found.
- Diffuse texture ids resolve globally across all entries and archives
  after the scan; the report header starts with a compact visual summary
  (texture names, meshes, diffuse mapped count, material slots, notes).

## Visible scene

- Night by default: dark blue fog in the shader, emissive neon signs,
  red lanterns (`OBJ_LANTERNRED*_D`), market stalls, wet-look road
  markings and contact shadows.
- Real textures applied by name: asphalt/road, pavers/concrete
  sidewalks, building/wall facades, sign/shop boards, shrine, lockbox
  and bodybag props near spawn, plus a gallery wall showing up to 16
  loaded textures large on the left facade.
- Original meshes in the street instead of only a pedestal: character
  meshes walk with the NPCs, a vehicle mesh drives on the road, and
  game/global props line both sidewalks. The tallest bounds axis becomes
  up (character data is Z-up), and each mesh is scaled to a plausible
  height (character 1.8 m, vehicle 1.6 m, props up to 2.6 m, footprint
  capped at 6 m). Nearby original meshes are named in the HUD.
- HUD: Real textures X · Real meshes Y · Diffuse mapped Z.

## Limits

Swift/Metal are statically checked only in the Linux environment; the
GitHub iOS build and Burhan's device test decide. If diffuse ids still
do not resolve, the report now lists every material slot type/id so the
next fix can target the exact slot layout.

## Texture validation (0.9.0 screenshot: confetti noise)

The 0.9.0 screenshot showed fully coloured noise on road/buildings/player,
so the canonical descriptor interpretation (vn[12]=temp offset,
vn[13]=temp length, vn[4]=coded dimension, vn[1]=DXT format) is wrong or
incomplete for this build, even though names decode correctly.

- BC1/BC2/BC3 block decoding was re-checked (RGB565 endpoints little
  endian, index order, alpha tables) and is standard-correct.
- The extractor now tries alternative interpretations per texture:
  vn12, vn12+16, vn12+32, vn12-16, vn12 absolute in the decompressed
  buffer, base mip at end of the temp range, temp-end alignment,
  swapped dimensions, swapped endpoint bytes, other DXT formats when the
  length matches, and any other descriptor field pair whose length
  matches the BC size. Each candidate is decoded and scored with an
  image-smoothness plausibility score (0..100); the best wins and the
  chosen interpretation is reported.
- Textures scoring < 50 are treated as noise: they are shown in the
  texture gallery with a red border and score, but are never used as
  city/mesh covering textures. Only validated textures cover the street.
- New **Textures** button opens a gallery with every loaded texture,
  its name, dimensions, validation score and chosen interpretation, so
  MINIMAP/LANTERN/SHRINE correctness is immediately visible.
- HUD shows validated texture count; report lists score + interpretation
  per texture.
- Start view: night street by default, closer/lower camera, brighter
  night ambient, neon signs, lanterns, market stalls, texture gallery
  wall (invalid textures tinted dark red), original meshes placed in the
  street with axis/scale correction.
- Invisible improvements: global diffuse resolution, diffuse-first
  texture ranking, material-slot reporting, mesh axis correction,
  bounded scan budgets with early exit once caps are reached, candidate
  decode early exit at score >= 92.
