# Milestone 17 — City streaming (1.8.0, build 25)

Whole-city streaming instead of the single Night Market slice.
Havok animation (1.7.0) unchanged.

## What streams

- Scene catalog (offline, Burhan's Game.big): 970 scene chunks
  `0x7480E00B`, 463 names, 346,882 instances over ~4.4 x 4.7 km.
  Bboxes overlap heavily (median 489x435 m); sentinel bboxes
  (+-100000) exist and are excluded by the planner.
- Extraction now keeps every scene from the decoded entries and
  prioritises district anchors + their ref-target entries
  (offline-verified): Night Market 1496, North Point CELL_276
  1190, Central/Soho CELL_85 519, Kennedy Town CELL_25 4317,
  Aberdeen CELL_211 5176, Ferry CELL_394 63, Victoria Park
  CELL_15 514; shared targets 1388/1164/1471/1515/3667 carry most
  instances in every district. The priority entries contain
  31 scenes, so neighbouring cells stream in around each anchor.
- Planner (`engine/core/src/WorldStreaming.cpp`, C bridge
  `sdie_plan_scene_streaming`, host-tested): bbox-distance load
  < 220 m, unload > 300 m (hysteresis), LOD near < 110 m /
  medium < 200 m / far, caps 10 active scenes and 14,000 active
  instances, nearest wins, ties go to the larger scene.
- Renderer replans every 25 m of player movement; active cells
  contribute instances with per-instance culling (reach < 320 m)
  and LOD size filters (medium: extent > 2 m, far: > 6 m, geo
  always). Static budget 900k indices (Night Market measured
  250k tris at 60 fps on device). Collision AABBs rebuild around
  the player (< 70 m) on every replan.
- Stadt button cycles district spawns (Night Market, Central,
  Kennedy Town, Aberdeen, Ferry Terminal, Victoria Park);
  walking/driving across cells restreams continuously within the
  extracted set. Stage floor follows the player.
- Cache v25; caps raised (game textures 288, total 448, meshes
  3000) for the multi-district set. First scan is longer; the
  cache makes later starts instant.

## Honest limits

- Not the whole city resident: only the extracted anchor +
  neighbour cells (31 scenes) are in memory; cells between
  districts are not extracted yet, so cross-city travel uses the
  Stadt button, not a continuous walk. Next step is a full
  catalog index pass + on-demand entry decode.
- District spawns verified in offline previews
  (~/workspace/your_files/city-preview-*.png): Central
  (114.6, 651.1, 34.5) escalator level, Kennedy Town
  (-707.6, 568.9, 26.7), Aberdeen (-409.1, -206.1, 13.2),
  Ferry (9.0, 1547.9, 2.9); Victoria Park spawn is estimated.
  Merged geo
  without UVs is still not rendered, road diffuse ids that exist
  in no archive keep the asphalt fallback.
- No MOPP/NavMesh; collision is instance AABBs. NPCs/traffic/
  missions remain stage elements near the spawn.
- Swift not compilable on the dev VM; first real check is the
  GitHub Actions build, then device test (scan time, cache size,
  FPS per district).
