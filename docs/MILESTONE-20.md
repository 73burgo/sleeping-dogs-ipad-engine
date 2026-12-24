# Milestone 20 — 2.1.0 (Build 28, Cache v28)

Status: implemented locally, host tests pass, **not pushed, no IPA yet,
not device-verified**. First priority was fixing the 2.0.0 device test
(23 FPS at 60% scale, headless/bad NPCs, white minimap, floating grass
at Ferry Terminal); only then new systems.

## 2.0 device-test fixes

- Performance: the Havok bridge re-parsed skeleton + clip chunks on every
  sample call, several characters per frame. Parsed skeletons/clips are
  now cached (size + FNV-1a head/tail key). MSAA 4x -> 2x, static index
  budget 900k -> 620k, per-instance reach culling 320 m -> 250 m,
  dynamic render-scale floor 0.60 -> 0.75 (step 0.05),
  `characterMeshGroups()` cached by mesh key. 60 FPS is the target but
  is **not claimed** until the device test.
- NPC heads/outfits: palette bones missing from BasicMale (face/prop
  bones) mapped to -1 and collapsed heads. Unknown bones now fall back
  to `Bip01 Head` for `SKIN_HEAD`, else `Bip01 Pelvis`. NPC/enemy/
  Winston meshes are filtered to `SKIN_BODY_A_MT00` /
  `SKIN_HEAD_A_MT00` only (no broken MT01/MT02 or duplicate variants).
- Minimap: `uiImage` used premultiplied alpha with straight-alpha RGBA,
  so transparent white ring pixels covered the tile. Now straight alpha
  (`CGImageAlphaInfo.last`). Tile mapping `px = x + 1664`,
  `py = 1280 - y`, 256 m tiles; stylized-map calibration still open.
- Floating geometry: large flat `FOL_`/`GRASS`/`LEAVES` instances
  (diag > 14 m, or flat and diag > 7 m) are skipped in static batches.

## Enemy combat AI (real clips)

New `CombatAI` C++ state machine: Idle -> Approach -> Circle ->
Telegraph (counter window) -> Strike -> Recover, plus HitStun and
KnockedOut; one attacker at a time via an attack slot. Real thug clips
(`THG_STR_Punch_LFT_Hi_Light_Jab`, `THG_BRW_STR_LungePunch`,
`THG_STR_Kick_LFT_MID_Heavy_Round`, taunt), hit reactions
(`BCK_Reac_Light`), KO/getup (`GRD_KO_LieBack_PosX`), counter
(`DEF_Counter_High_Right_GIV`). Combo damage escalates, blocking during
the telegraph triggers the counter. Host tests cover aggro, circling,
counter window, strike/recover, hit-stun, KO, attack-slot limit and
combo escalation. Offline preview rendered from the real clips and
visually inspected. Player KO currently resets health (not the original
death flow).

## First story NIS + German localization

- `AnimationNIS.big` entry 13 `VENDOR_EXTORTION_INTRO` (110 s, 3,301
  frames, 13 blocks) extracted: Wei, Winston and camera clips. Decoder
  fixes verified on the real clip: duration cap 600 s, u8 scale spline
  control points at quantization `0x05`, NIS identity binding search.
  Story mode plays Wei + Winston with subtitles; original camera
  playback, exact spawn placement, face/light rigs and audio are still
  open, subtitle timing is approximate.
- German localization decoded from `UI.big` (`german_GameplayAct1`,
  `german_Gameplay`, `german_NIS`, `german_Global`, `german_Front-End`;
  18,615 DE strings total). New `Localization` parser + markup stripper;
  mission objectives, mission-complete text and story subtitles use the
  original German strings.

## RoadNetwork traffic

`Game.big` entry 569 `RoadNetwork` chunk parsed in C++ (841 segments,
563 intersections, 4,893 lanes, 268 km, left-hand traffic, segment
speed limits). Verified offline on the real chunk: all 4,893 lanes get
a geometric successor. Lane traffic (6 cars, speed limits, successor
lanes, respawn) replaces straight-line ambient traffic when the chunk
is present. Traffic lights, GPS routing and car-car collision are open.

## Wwise audio — research proven offline, not yet in the app

Clean-room feasibility is proven on the real PCKs: Wwise Vorbis
(`0xFFFF`) streams were reconstructed (stripped codebooks regenerated
from BSD-licensed libvorbis encoder setups; no ww2ogg/revorb code or
codebook binaries copied — no clear licence) and decoded error-free to
WAV offline, including a real English voice line and SFX. Only one PCM
WEM exists. Next step is one build iteration for "real sound by ID"
(PCK/WEM parser + setup/packet reconstruction + libvorbis/stb_vorbis +
AVAudioEngine). The real blocker for authentic game audio behaviour is
the HIRC event/mixing/3D/music interpreter, not the codec. No audio is
in 2.1.0 yet; do not claim otherwise.

## Honest limits

Not device-verified. Swift compiles first on GitHub Actions after push.
Collision is AABB + scene triangles (no MOPP/NavMesh), NPC/traffic AI
is basic, story is the first intro only, no Wwise audio in-app yet.
