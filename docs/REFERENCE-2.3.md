# Reference research 2.3 — SDmodding / TheoryEngine / DE vs 2012

Date: 24 December 2026. Scope: use the public internet and the
SDmodding TheoryEngine/SDK ecosystem actively as *reference*, verify
every claim against Burhan's real files (private, not in this repo),
copy no code where the licence is unclear, push nothing, and put no
proprietary assets in the repo. This document is the deliverable; no
engine code was changed by this research pass, because parallel 2.3
work was editing the Swift sources at the same time and an untested
code edit would have risked the build.

## 1. Licence verdict (the hard rule)

| Source | Licence found | Verdict for this project |
|---|---|---|
| SDmodding/TheoryEngine | **None.** Archived/read-only; the authors state parts may be identical or close to the original engine code, and ask that derivative work stay open source with credit. Header-only, guided by the shipped debug symbols, original class/file names. | **Reference only. Copy no code, no headers, no struct layouts verbatim.** Learn system names, file-format facts and architecture, then reimplement independently and verify on the 2012 files. |
| SDmodding/SDK + SDK-Playground | No licence listed in the org repository index; a Windows dev-kit plugin for the Definitive Edition (`sdhdship.exe`). Public development paused/archived. | **Reference only**, same rule. Also technically inapplicable: it hooks the 64-bit DE executable; Burhan's `HKShip.exe` is 32-bit (verified below). |
| SDmodding/ModelScriber | GPL-3.0 | Do not copy into this repo (would relicence the project); reading for format understanding is fine. |
| SDmodding/PermTool | MIT | Usable with attribution if ever needed; not needed so far — our perm/temp parser is already verified on the real files. |
| Gibbed.SleepingDogs (Rick/"gibbed") | zlib | Usable with attribution; already the basis for BIX entry semantics and QCMP (see `GAME-DATA-RESEARCH.md`). |
| docs.sdmodding.win (TheoryEngine.Docs) | Documentation, no licence stated | Factual reference (names, hashes, system lists). Do not bulk-copy tables (e.g. the FX hash list) into the repo; look up individual facts and verify them on the real files. |
| Debug symbols (PDB), `sdhdship.exe`, debug/fast-boot exe downloads linked from the SDmodding org page | Proprietary Square Enix/United Front material | **Rejected.** Not downloaded, not used. Also the wrong edition (DE 64-bit). Our oracle stays Burhan's own `HKShip.exe` + archives. |
| Triad Wars TextureScriber (closed source, used by SD-UltimateTexTool) | Closed/proprietary | **Rejected.** Our texture path is already clean-room. |

Additional context from the org page (checked 24 Dec 2026): public
SDK/TheoryEngine development is paused, existing repos stay available
for reference, future work is private, and the maintainer explicitly
asks for understanding/contribution/credit rather than consumption
without attribution. Practical consequence: cite SDmodding as a
reference in docs (as here), never vendor their code, and do not
expect upstream fixes or new public releases.

Sources:
- https://github.com/SDmodding
- https://github.com/orgs/SDmodding/repositories
- https://recompsoftware.com/p/theoryengine/
- https://docs.sdmodding.win/sd/fx_list/
- https://github.com/VertofChest/Gibbed.SleepingDogs.release

## 2. Definitive Edition vs 2012 original — what transfers, what does not

SDmodding targets the **Definitive Edition** (`sdhdship.exe`, 64-bit,
2014). Burhan owns the **German Steam 2012 original** (`HKShip.exe`,
32-bit). The DE is not just a repackage; United Front spent about a
year reworking it on top of the original + high-res texture pack:

DE-only changes (do **not** treat as 2012 ground truth):
- New fog/mist/smog, volumetric fog, "completely redone" higher-
  contrast lighting, re-lit cutscenes, bloom halos on lamplights,
  broader lamp draw distance.
- Animated neon signs (the original PC version did not have them) and
  extra neon signs; some original neon/billboard art was removed or
  redesigned, so DE screenshots are a *wrong* colour/art reference
  for the 2012 city at night.
- Denser world: extra buildings in the skyline, more physics props,
  more parked cars, higher traffic and pedestrian density (pedestrian
  count was prototyped at +200%, shipped more modestly), better LOD
  streaming/pop-in.
- Hand-modelled character upgrades, secondary animation (chains,
  necklaces), extra animation frames, unique skins for minor story
  characters.
- Gameplay tweaks: vehicle handling/drift lightened, **counterattack
  timing window increased**, difficulty spikes smoothed, DLC items
  re-integrated as purchases/rewards, all DLC included.
- Single texture set (the "enable high-res textures" option vanished),
  64-bit executable, `GameHD2`/`PrefabData` archives.

2012-original PC features that **are** legitimate targets for us
(they shipped in Burhan's edition): high-resolution texture pack,
increased small-object detail/draw distance, high-resolution shadows
with high-quality (contact-hardening) shadow filtering, SSAO/HD-AO,
soft particles, high-quality motion blur, super-sample AA, world
density up to Extreme, DX11 compute effects.

Sources:
- https://www.digitalfoundry.net/articles/digitalfoundry-2014-sleeping-dogs-definitive-edition-face-off
- https://www.polygon.com/2014/10/14/6978781/sleeping-dogs-definitive-edition-preview-ps4-xbox-one-pc
- https://kotaku.com/should-you-get-sleeping-dogs-definitive-edition-depe-1645773296
- https://steamcommunity.com/app/307690/discussions/0/1496741765140251086/
- https://primagames.com/featured/sleeping-dogs-definitive-edition-pc-impressions
- https://www.gamereactor.eu/sleeping-dogs-pc-details/
- https://www.destructoid.com/pc-specific-features-for-sleeping-dogs-detailed/

### Adopted / rejected, with reasons

Adopted as design targets (verified or verifiable on 2012 data):
- SSAO, contact-hardening-style shadow filtering, soft particles,
  motion blur, small-object detail distance, world-density scaling —
  all 2012 PC features, currently missing or approximated (see §4).
- TrueCrowd-style pedestrian system concept (density per m²,
  pedestrian gates/choke points, target counts) — SDmodding's
  TCDatabaseConv proves a True Crowd database exists in the data;
  the *concept* transfers, the DE database contents do not. Ours
  must be parsed from Burhan's `Game.big`/`Global.big`.
- ECS-style component thinking (health/combat/audio components on
  characters) as architecture reference only.
- HUD semantics from the official manual (identical in 2012 and DE):
  minimap bottom-left, health arc left, face arc right, blip colours
  (green story, blue cases, orange races, yellow favors), GPS route
  on the minimap, weapon/ammo top-right, objective distance marker.
- Combat/vehicle design facts that are edition-independent:
  counter from any direction, grapple-drag to red-glowing
  environmental props, face meter → regen/damage buffs, triad/cop/
  face XP scoring, ram/shunt, action hijack, tire-shot slow motion,
  vault slow motion, police heat with detection circles.

Rejected / deliberately not adopted:
- DE volumetric fog, animated neon, DE re-lighting and DE sign art
  as authenticity targets — they would make the port *less* like
  Burhan's 2012 game. (A subtle height-fog approximation is fine;
  selling DE fog as "the original look" is not.)
- DE counter-window and drift tuning as defaults — the 2012 window
  is shorter and handling heavier; if we widen the window for touch
  controls, label it as a touch adaptation, not original behaviour.
- DE density numbers as a promise — the extra props/pedestrians are
  DE data we do not have. Density must come from *complete* use of
  the 2012 placement data, not from DE counts.
- Any TheoryEngine/SDK code, struct layouts, PDB symbols, DE exe,
  Triad Wars tools — licence/proprietary, see §1.
- Bulk FX/hash/name lists from the docs site — look up single facts,
  verify on real files, record only what we use.

## 3. Verified against Burhan's real files (24 Dec 2026)

Read-only inventory of the private dropdrive copy (metadata only,
nothing copied into the repo):

- 9 BIG/BIX pairs, 15,480 BIX entries total:
  `Animation` 1,019 · `AnimationNIS` 433 · `Characters` 3,969 ·
  `CharactersHD` 332 · `Game` 5,299 · `Global` 1,177 ·
  `SeekFreeBoot` 30 · `UI` 2,103 · `Vehicles` 1,118.
  BIX header layout matches the verified parser (entry count at
  offset 88, entries at 144, 24-byte entries) on all nine.
- `HKShip.exe` is a 32-bit PE (machine `0x14c`, optional-header magic
  `0x10b`) — confirms 2012 original; the DE SDK/TheoryEngine target
  (`sdhdship.exe`, 64-bit) cannot be binary-compatible with it.
- **No `GameHD.big`, no `GameHD2.big`, no `PrefabData.big`, no
  `sdhdship.exe`.** Important correction to a DE-derived assumption:
  Burhan has `CharactersHD` (HD character textures) but *not* the HD
  city texture archive. City diffuse resolution is therefore capped
  by `Game.big` itself; do not rank/wait for a `GameHD` that will
  never appear, and do not blame "missing HD pack" for soft city
  textures. Character close-ups can legitimately be sharper than
  buildings in this install.
- Audio: `SFX.pck` (~1.88 GB), `English(US).pck` (~0.93 GB) and
  `F3ABACA0.pck` (~0.20 GB), all `AKPK`. English voice + German text
  (18,615 DE strings already decoded from `UI.big`) is the correct
  combination for this install; do not search for a German voice PCK.
- 29 `.bik` videos present (incl. DLC title cards despite the German
  version's DLC limits) — Bink playback is a real future gap for
  intro/menu loops (`fe_main_menu_loop.bik` etc.), currently replaced
  by stills.

## 4. Concrete gaps in the current engine, by system

State references: 2.2.0 device-tested; 2.3.0 local (audio by media
id, shadow map, normal mapping, story chain data, original UI/HUD,
free camera while moving) — see `MILESTONE-22.md`.

### City / streaming
- Static budget ~480k indices, reach ~210 m, far plane 300 m vs
  `Game.big`'s 5,299 entries: the "empty streets / lines" complaint
  is a *completeness* problem, not a data problem. Next: measure
  placed-instance coverage per district against the catalog, raise
  small-object detail distance (a 2012 PC feature) before raising
  far plane, and instance repeated props instead of unique batches.
- No LOD cross-fade/dither; DE improved pop-in, 2012 popped — but
  Burhan judges by density, so pop-in masking (fog + dither) is
  worth more than strict 2012 fidelity here. Label it as such.
- No `PrefabData` in 2012: do not design streaming around DE prefab
  archives; placement comes from `Game.big` scene chunks only.

### Materials
- Renderer uses diffuse (`0xDCE06689`) + normal (`0xADBE1A5A`, DXT5nm)
  + diffuse-alpha as specular mask. Missing: an inventory of *all*
  material slot types present in the real perm files (emissive,
  specular `_S`, environment/reflection, alpha-blend vs alpha-test,
  two-sided foliage) with counts, then shader support in that order.
  Until that inventory exists, every "wrong material" bug is guesswork.
- No environment reflections on vehicle paint/windows; no decals
  (blood, skid, posters as decals); wet-street sheen is a fresnel
  hack, not reflection. Vehicle/window env-map is the cheapest big
  visual win after density.

### Light
- No SSAO (2012 PC had it; current ground AO is a normal-based
  fake), no bloom post pass (emissive >1 hack only), no soft
  particles, no motion blur, three fake point lights, exponential
  fog only. Order for iPad M4: bloom → SSAO (half-res) → soft
  particles; motion blur last (touch-camera smearing risk).
- Neon: keep 2012 static signs; add bloom halos via the bloom pass
  rather than DE animated-sign data we do not have.

### NPC / crowd
- Only 4 ambient NPCs on scripted loops + 3 combat thugs. The real
  game is a crowd simulation: target pedestrian count, density per
  m², pedestrian gates funneling flow through choke points, drivers
  reacting to crowds, ambulances after injuries. Next: locate and
  parse the TrueCrowd database in the 2012 archives (concept proven
  by SDmodding's converter; format must be reverse-verified on our
  files), then spawn by density around Wei with gate-aware paths.
- NPC variety limited to `SKIN_BODY_A/HEAD_A_MT00`; MT01/MT02
  variants and palette-bone fallbacks still break heads/outfits.
  Ambient Cantonese barks (recorded on location; a pillar of the
  original soundscape) are absent — they live in the PCKs and need
  the HIRC event layer (below).

### Camera
- Free orbit while moving is fixed in 2.3 code but not device-
  verified. Still missing: combat framing (keep attacker + Wei in
  frame, slight FOV/distance change), vehicle chase camera that
  does not snap rigidly behind the car (a known original weakness —
  do not faithfully reproduce the worst part), NIS camera playback
  for story scenes, shoulder/aim camera for shooting.
- Wall pull-in uses AABBs only; thin props/stalls will still clip.

### Combat
- Counter window, attack-slot (one attacker at a time) and combo
  escalation exist. Missing: environmental kills (grapple-drag to
  red-glowing props — a signature system), enemy archetypes
  (grappler, weapon carrier, martial artist with uncounterable
  moves), weapons (baton/knife/cleaver, durability), face-meter
  activation effects (health regen, damage up), triad/cop/face XP
  scoring per fight/mission with HUD popups, player death flow
  (currently health reset), German-version low-violence differences
  (check before implementing gore-heavy finishers — Burhan's edition
  is the low-violence German cut).
- Touch adaptation note: a slightly wider counter window than 2012
  is defensible for touch, but record it as adaptation (DE widened
  it too, for controllers).

### Vehicles
- One drivable car + 6 lane-traffic cars. Missing signature systems:
  ram/shunt (sideways nudge), action hijack (leap to target car,
  grey→green arrow), tire-shot slow motion, vehicle damage/
  deformation and fire, motorcycles/boats, police heat + pursuit,
  traffic lights, GPS routing, car–car collision, engine audio by
  category (original used real recordings in 15 vehicle categories).
- Handling: arcade, glued-to-road, fast acceleration is the 2012
  feel; DE drift is lighter — tune to 2012, not DE videos.

### HUD / UI
- 2.3 adds original loading/menu/pause and minimap with health/face
  arcs. Still missing vs the manual: blip colour system + GPS route
  line on the minimap, heat level + police detection circles,
  weapon/ammo top-right, triad (red) / cop (blue) XP popups,
  objective marker with distance in world space, face/triad/cop
  level-up screens. Scaleform movies are inventoried (88 in
  `UI.big`); rendering them natively remains approximated by hand.

### Story
- Chain data for 5 missions / 17 NIS scenes exists; playback lacks
  original camera, exact placement, face/light rigs, NIS audio and
  precise subtitle timing. Mission scripting (triggers, fail states,
  cop/triad scoring, checkpoints, save slots) is the real blocker
  for "the whole story", not cutscene decoding. Bink videos (29)
  are unplayed.

### Sound
- Codec solved (clean-room Wwise Vorbis, stb_vorbis); **HIRC event/
  mixing/3D/music interpretation is the blocker** — sounds are
  addressed by media id, not game events. Priorities: combat hit/
  whoosh events, footsteps by surface, ambient city bed + Cantonese
  barks, vehicle engine loops with RPM pitch, radio stations while
  driving (licensed music already in Burhan's PCKs), dynamic score
  stems for combat/chase. Audio direction pillars from the original
  team: sound design, dynamic music, dialogue — budget work in that
  order. Sources:
  https://blogs.napier.ac.uk/sounddesign/2025/02/10/mastering-game-audio-direction/
  https://www.gamespot.com/postmortem-making-kung-fu-right-in-sleeping-dogs/1100-6391774/

## 5. Recommended next bundles (in order)

1. **Density + materials inventory**: placed-instance coverage
   report per district, full material-slot census on real perm
   files, env reflections for vehicles/windows, bloom pass.
   Acceptance: Night Market screenshot with no empty street segment
   in view; slot census table in docs.
2. **Crowd + traffic life**: TrueCrowd data located/parsed from
   2012 archives (or a documented negative result), density-based
   pedestrian spawning with gates, traffic lights + car–car
   avoidance, police heat basics. Acceptance: ≥30 pedestrians in
   Night Market at 60 fps target, no NPCs inside stalls.
3. **Signature gameplay**: environmental kills, face-meter buffs,
   triad/cop scoring + HUD popups/blips/GPS, ram + action hijack,
   HIRC event mapping for combat/ambient/engine/radio.
   Acceptance: one full mission loop (objective → fight → score
   screen) with original German text and event-driven sound.

Explicitly not next: DE fog/neon replication, TheoryEngine code
ports, PDB/DE-exe work, Bink playback before mission scripting.
