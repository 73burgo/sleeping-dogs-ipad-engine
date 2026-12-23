# Milestone 8: Real perm/temp textures and meshes

Version 0.9.0, build 14.

Device evidence from 0.8.0: QCMP works (278 successes), the playable test
zone runs at 60 FPS, but no DDS/PNG/JPEG texture was found and 506 model
candidates were only heuristics. The decompressed chunk types match the
documented perm/temp resource system:

- `0xCDBFA090` texture descriptor (304-byte records)
- `0xF5F8516F` material, `0x7A971479` streams, `0x6DF963B3` mesh info,
  `0x982456DB` skeleton

## Perm/temp model

A decompressed BIG entry is one buffer: the first `loadOffset` bytes are
perm data, the rest is temp data. Perm contains 16-byte chunk headers
(type, size1, size2, fourth), a 7-word resource header (resource id in
word 3) and a 36-byte name before type-specific fields. The parser in
`engine/core/src/PermTemp.cpp` was implemented independently from publicly
documented format facts; no third-party code was copied.

- Texture descriptors: format word (1=DXT1, 2=DXT3, 3=DXT5), coded square
  dimension (65541..65547 = 64..4096), temp offset/length. Non-square
  candidates from neighbouring fields are accepted only when the temp byte
  length matches the BC base-mip or full mip-chain size. Decoded with the
  existing BC1/BC2/BC3 decoder and uploaded to Metal (up to 24 textures,
  Game/Characters/Vehicles first, UI last).
- Materials: diffuse slot type `0xDCE06689` maps material id to texture
  resource id.
- Streams: 32-word header, stride word 3, count word 4. Vertex streams
  with stride 16 are int16 positions scaled by 2^-14; stride >= 12 falls
  back to float32 positions. UV streams are half-float pairs, index
  streams uint16/uint32. All ranges are bounds-checked.
- MeshInfo: mesh count and offset list, per-mesh material/index/vertex/UV
  stream ids, index start and triangle count. Normals are computed,
  bounds reported. Extracted submeshes render on a pedestal in the test
  zone, normalized to a 6 m footprint, slowly rotating, with their real
  diffuse texture when material mapping succeeded.

## Playability

Larger zone with cross street, walking NPCs, a driving car with simple
collision, Punch button with arm swing, NPC knockback and hit feedback,
minimap (player/NPCs/car/target), target marker with HUD distance, and a
Day/Night toggle. Touch joystick/camera and controller support remain.

## Report

The diagnostic report now lists texture descriptors, loaded textures with
size/format/name, material/stream/meshInfo/skeleton chunk counts, real
meshes with vertices/indices/bounds, and per-entry perm/temp summaries
including the first error reason when extraction fails.

## Tests

Synthetic perm/temp fixture (material, vertex/UV/index streams, mesh info,
DXT1 texture descriptor + temp payload) plus truncated-temp rejection.
Host tests pass 1/1. Swift/Metal are statically checked only; the GitHub
iOS build and Burhan's device test decide whether real textures/meshes are
found in his archives.
