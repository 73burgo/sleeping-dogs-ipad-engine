# Milestone 7: Playable test zone with real extracted textures

Version 0.8.0, build 13.

After the auto-scan the app opens directly into a playable third-person
test street instead of a diagnostic demo:

- QCMP entries are opened with the corrected layout: variable prefix
  before the QCMP magic inside the nominal `compressed + extra` stored
  region, then `compressed + extra` bytes read from the magic, bounded
  by the BIG size.
- Up to 12 real textures are extracted, prioritized Game, Characters,
  Vehicles, CharactersHD, then UI last, at most 4 per archive (2 for
  UI), at least 128x128, bounded attempts/read bytes. They are uploaded
  as Metal textures (RGBA or native BC7) and applied to ground, road,
  sidewalks, buildings, signs, awnings, crates and lamps. Fallback
  colors are used only when no texture was found.
- Decompressed payloads are chunk-analyzed: nested chunk parsing,
  type-ID statistics, and vertex/index model-candidate heuristics with
  scores in the diagnostic report. No original model is claimed or
  rendered unless extraction is certain; the player is a stylized
  capsule/block figure.
- Gameplay: walk/run, turning, jumping with gravity, AABB collision
  with buildings/props/door and world bounds, third-person camera with
  touch orbit and pinch zoom, left touch joystick, Run/Interact/Jump
  buttons, optional game controller (left stick move, right stick
  camera, A jump, B interact, left shoulder run).
- Interact opens/closes the door near the right sidewalk and shows
  asset/position info otherwise.
- HUD: FPS, dynamic render scale (0.6-1.0, 60 FPS target), position,
  real texture count, QCMP successes, model candidates.
- The Game Data diagnostic panel remains available via its button;
  the game view is the main view after scanning.

Acceptance test:

1. Install 0.8.0 build 13 with Feather; game files already in the
   SD Engine folder are auto-scanned.
2. The test street appears with real textures on surfaces.
3. Move with the left joystick, drag to orbit, pinch to zoom, use
   Run/Jump, walk to the door on the right and tap Interact.
4. Send a screenshot and, if anything looks wrong, the Share report.
