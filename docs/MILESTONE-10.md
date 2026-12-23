# Milestone 10 — Modern night city, texture transform search

Version 1.1.0, build 16. Nothing pushed by this change set.

## Why

Burhan's 1.0.0 device screenshot still showed horizontal colour noise over
the whole city (26 real textures, only 3 validated, diffuse mapped 0) and
he called the look PS1-like. Every update must look visibly better and
improve invisible systems at the same time.

## Texture decoding (invisible + visible)

Public format facts only (old PC importer / SDmodding tooling references;
no unlicensed code copied): texture chunk `0xCDBFA090`, `vn[1]` DXT
format, `vn[4]` coded square dimension, `vn[12]` temp offset, `vn[13]`
temp length. That alone decodes to noise for Burhan's build, so each
texture now searches the hypothesis space systematically:

- Byte swaps 2/4/8/16 and endpoints-swapped
- BC block column-major, Morton, Morton-inverse, tile8/tile16 transpose,
  XOR swizzle
- Mip order (base mip at end, mip1 first, temp-end aligned)
- Temp-offset brute force in 16-byte steps around the descriptor range
- DXT1/DXT3/DXT5 plus ATI1/BC4 and ATI2/BC5 (new decoders)
- Uncompressed BGRA/RGBA/RGB565 when the payload size matches exactly
- Same-area dimension factor pairs (e.g. 256x256 vs 512x128) and
  descriptor field-pair reinterpretation

Candidates are pre-ranked by BC endpoint smoothness, then fully decoded
and scored by image smoothness. The best three transformations per texture
are kept (blob format v4) and shown in the Textures gallery with score and
interpretation label, so the correct decoding can be recognised visually.
Target: `SRF_BRICKWALLOLD001_D` must come out brick-like/smooth.

## Diffuse mapping

Slot `0x5C19C934` (411x in Game#3329, always the same texture id) is
treated as a shader/template slot, not diffuse. Diffuse selection scores
every material slot by descriptor-id match, diffuse-looking texture name,
slot-type match rate and template penalty; `0xDCE06689` keeps a prior.
Referenced diffuse textures survive the per-archive cap (replacing the
weakest unreferenced texture), scanning continues while diffuse ids are
unresolved, and meshes are prioritised diffuse-mapped first. The report
lists slot frequencies, chosen diffuse slot types, validated count, best
transformations and diffuse mapped count compactly at the top.

## Graphics quality (visible)

- MSAA 4x, mipmaps on all textures, anisotropic filtering (8x)
- Neon glow: emissive colours above 1.0 bloom in the fragment shader
- Wet street: fresnel sheen on upward faces plus neon reflection streaks
  under every sign
- Fog depth layering, ground ambient occlusion, colour grading, vignette
- Dense scene: lit window grid, AC units, pipes, vertical neon signs,
  awnings, market stalls, bins, crates, parked scooter, lanterns
- No noise textures on the city: only validated real textures (score
  >= 65) cover buildings/road/meshes; otherwise high-quality procedural
  night-city materials (wet asphalt, concrete, brick, plaster, window
  facade, neon signs, shutter, wood, tile, car paint) are used and are
  replaced by name as soon as a real texture validates
- Real building meshes (`LTC_BLDALLEY`, `LBC_STRFRNTS`, ...) line the
  street as fronts at building scale, pickup mesh is the car, character
  meshes stand at NPC positions
- Closer/lower third-person camera, brighter player/NPC materials
- Dynamic resolution is only a fallback below 45 FPS; target stays 60

## Tests

Host C++ tests pass (1/1), including new ATI2 decode, swap4 transform
recovery with top-3 variants, and temp-offset brute-force recovery.
Swift/Metal could not be compiled locally (no Xcode); the GitHub iOS
build and Burhan's device test decide. Check on device: start screenshot,
Textures gallery (best 3 per texture), validated count, diffuse mapped,
slot frequencies in the share report, FPS/render scale.
