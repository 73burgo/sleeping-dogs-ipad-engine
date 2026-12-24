# Milestone 16 — Havok animation (1.7.0, build 24)

Status: implemented locally, host-tested, offline preview rendered
from Burhan's real files and visually inspected. **Not pushed, not
built as IPA, not device-tested yet.** Swift compile is only verified
by the GitHub Actions build after push (no local Swift toolchain).

## What changed

Wei Shen no longer stands in T-pose. The player body
(18K_BRAWLERA01_SKIN_BODY) and WEI_HEAD are skinned with the
original Havok animation from Burhan's own `Animation.big`:

- Idle `LOC_Stand_Idle`, Walk `LOC_Walk_FRT_CYC`, Jog `LOC_Jog_CYC`,
  Run `LOC_Run_CYC` (Animation#664), Jab `STR_LCombo01_L_Jab_Hi`
  (Animation#819), selected by ground speed / punch, with 0.22 s
  crossfades between clips.
- Skeleton `BasicMale` (85 bones) from Characters#876.
- Procedural swing/punch deformation and the punch arm box are gone
  for the player when animation data is present; they remain as
  fallback if extraction finds no skeleton/clips. NPCs still use the
  procedural path.

## Format work (verified on the real archives, 24.12.2026)

- Own C++ decoder (`engine/core/src/HavokAnim.cpp`): UFG chunk +
  hk_2011.2.0-r1 packfile, `hkaSplineCompressedAnimation` (30 fps,
  ≤256-frame blocks, TransformMask channels, u16-quantized scalar
  B-splines, THREECOMP40 rotations), `hkaAnimationBinding` bone
  indices, `hkaSkeleton` parents/names/reference pose, FK, pose
  blending, skinning matrices `WorldAnim * inverse(WorldRef)`.
- Skinning vertex format decoded: field-19 stream stride 8 =
  4×u8 palette bone indices + 4×u8 weights (sum 255); BonePalette
  chunk 0x982456DB lists palette bone names in 64-byte slots.
  Mesh authoring space is skeleton reference space / 4 (foot and
  finger centroids match bone positions at ×4).
- Root motion: the locomotion cycles are in-place (root stays at
  the origin in all five clips, measured offline), so playback
  rate is matched to ground speed (walk 1.7, jog 3.6, run 6.5 m/s
  nominal) instead of root displacement. Player movement speeds
  (4.2 / 8.5 m/s) are unchanged, so walk uses the jog clip and
  run plays at ~1.3× rate.

## Verification

- C++ decoder output compared against the independent Python
  decoder on the real chunks: idle/walk/jog/run/jab head and hand
  positions match (e.g. jab L hand (0.393, −0.185, 1.191)).
- Offline preview `wei-anim-body-preview.png` rendered through the
  C++ skinning path with real body/head meshes and diffuse
  textures: idle arms down, walk stride, jog/run lean and leg
  lift, jab guard stance; head attached, feet at z≈0, height
  1.85 m idle. Visually inspected.
- Host tests: synthetic skeleton/clip fixtures cover parsing,
  spline evaluation, FK, identity skin matrices at reference pose,
  the C bridge, and truncated-input rejection. All pass.
- Extraction cache bumped to v24 (skin data + skeleton/clip chunks
  are cached; skin data is kept only for WEI_HEAD/SKIN_BODY meshes
  to bound cache size). Diagnostic report lists skeleton size,
  clip names and skinned-mesh count.

## Open / honest limits

- Body outfit is still the 18K brawler body, not Wei's own outfit.
- No jump/fall clip yet (player rises in idle/locomotion pose),
  no NPC animation, no facial animation, no combat beyond the jab.
- Per-frame C++ parse of skeleton+clip in the bridge; measured
  offline as small (≤15 KB chunks), but device FPS is unproven
  until Burhan tests build 24.
- First scan after update re-extracts (cache v24) and additionally
  decodes Characters#876 and Animation#664/#819.
