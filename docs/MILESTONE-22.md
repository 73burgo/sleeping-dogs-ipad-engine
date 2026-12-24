# Milestone 22 — 2.3.0 (Build 30, Cache v30)

Bundles 2.2.0 with real audio, shadows, normal mapping and the
story chain. Not pushed yet.

- Real Wwise audio in app: clean-room AKPK/WEM parsing and Vorbis
  reconstruction (codebooks regenerated from BSD libvorbis setups,
  tools/gen_codebooks.py), decoded by stb_vorbis (public domain),
  played via AVAudioEngine. Audio menu: real music / Wei voice /
  SFX by media id from the user's own PCK files. Offline proof with
  the shipped C++ bridge: music 2180253 = 5,358,140 frames stereo
  44.1 kHz, voice 100753 = 76,633 frames, SFX 129282 = 78,568
  frames. All 44,740 streams + 15,533 embedded media parse and
  match a codebook template. HIRC event mapping still open, so
  sounds are addressed by id, not yet by game event.
- Directional shadow map: 2048 depth, PCF, texel snapping,
  alpha-tested foliage, day/night strength.
- Normal mapping: slot 0xADBE1A5A verified as _N on real files
  (DXT1 plain RGB, DXT5nm packing), cotangent frame, _N textures
  now reach the renderer through GameDataImport.
- Story chain data: Vendor Extortion -> Amanda -> Popstar ->
  Night Market Chase -> Mrs Chu's Revenge, 5 missions, 17 NIS
  scenes (663 s), 34 German objective keys verified against
  UI.big; texts resolve at runtime from the user's files.

- Free camera while moving (Burhan feedback on 2.2.0: free look
  only worked standing still, rigid follow + heavy movement while
  running). Root cause: base yaw chased facing+pi at 2.4/s while
  movement was camera-relative, fighting every drag and spiralling
  Wei (779 degrees heading travel in 6 s, logic simulation). Now:
  drag orbits 360 degrees + pitch at any time (standing/running/
  driving); while touching or within 8 s after release the base
  yaw does not chase and there is no auto-return; after that the
  look eases back gently (0.35/s decay, 1.0/s follow, deadband)
  only while moving, never standing still. Desired base yaw
  subtracts the look offset (no double-counting). Light movement:
  velocity easing (accel/brake, curved turns), analog deadzone
  rescale, car throttle/steering easing. Camera wall pull-in
  against the real collision AABBs, eye clamped above ground at
  min pitch, gamepad right-stick deadzone + pitch sign fixed.
  Perf: minimap CGImages cached instead of rebuilt every frame;
  dynamic resolution / MSAA 2x / 60 fps target unchanged (2.2.0
  measured 59 fps at scale 100). Verified by
  tools/camera_logic_check.py (all checks pass).

Host tests: sdie_core_tests, sdie_story_tests, sdie_wwise_tests
all pass (clean rebuild). Swift compiles first on GitHub Actions;
audio, shadows, normal-Y orientation and the free camera while
running need Burhan's device test.

- Original UI (Loading/MainMenu/PauseMenu/Hud CFX, all 88 Scaleform
  movies in UI.big inventoried offline: CFX = 8-byte header + zlib
  SWF; symbol names verified, e.g. Loading uses
  Loading_Background_01 + Icon_Loading + tf_hintBody, PauseMenu
  has mc_money/mc_face/mc_police/mc_triad). Loading screen with
  the real 2048x1024 photo-collage background, SD_LOGO, spinning
  ICON_LOADING, orange progress and rotating verified German
  Front-End tips; main menu and pause menu with CCHAR_MAINMENU /
  CCHAR_PAUSED neon headers, BACKING_9SLICE_SLOT* slots and
  original German labels resolved by key from german_Front-End
  (WEITERSPIELEN/HAUPTMENÜ/PAUSE/KARTE/...). HUD: objective +
  distance top-left, money top-right, HUD_REGION_* plate flash on
  district change, debug HUD collapsed behind an info button.
  Minimap moved bottom-left like the original: circular ring,
  3x3 real MMAP_CHIP tiles stitched and centred on Wei (256 m
  window), brightened for readability, north icon, green mission
  marker clamped to the ring, red health arc left and yellow
  face arc right (HUD_METERFILL/STROKE/METERTATTOO); tap opens
  the KARTE big map (768 m). Pause freezes the coordinator
  update. UI textures decode on demand by name with a bounded
  cache; UI entries decode with a 256-texture cap (entry 1028
  packs 164) so HUD ring/markers survive ranking; SD_LOGO is
  taken from entry 265 (DXT5), not the format-0 noise in 157.
  Extraction cache v32 forces one rescan so the UI catalog
  records the new LOADING_/BACKING_/CCHAR_ names. Offline
  preview rendered from the real textures and visually checked
  (your_files/ui-2.3-preview.png). No proprietary asset in repo.
