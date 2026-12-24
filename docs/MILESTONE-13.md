# Milestone 13 — Version 1.4.0 Build 19

Maximal echtes Sleeping Dogs aus Burhans eigenen Archiven, offline
inventarisiert (Game 5.299 Einträge / 37.194 Texturen / 60.808 Meshes,
Characters mit WEI_HEAD/WEI_ARMS/WEI_HAIR, Vehicles 81 Modelle,
UI Minimap/HUD, Animation Havok).

- Gezielte Prioritäts-Einträge aus dem Offline-Inventar werden zuerst
  extrahiert (nur Prioritäts-Hinweis, Dekodierung/Validierung immer
  aus den Dateien des Nutzers): Characters 2907 (WEI_HEAD), 681
  (WEI_HAIR-Texturen), 70 (WEI_ARMS), 0/2/8/9 (Charaktere);
  Game 372 (Nightmarket-Straße), 3329 (Storefronts), 1164
  (Gebäudefront), 514/515/236; Vehicles 9/6/8/18; UI 526/463/54
  (Minimap/HUD); Global 343/352; SeekFreeBoot 15/28 (LIMO01).
- UI-Archiv ist jetzt Teil der Extraktion; Textur-Budget 96,
  Mesh-Cap 96, Cache v19, Scan weiterhin mit Fortschritt/Abbrechen
  und Report erreichbar.
- Wei Shen als Spieler: echtes WEI_HEAD-Mesh (2848 Vertices,
  WEI_HEAD_D-Diffuse) auf echtem Skin-Body, Name im HUD.
  NPCs sind andere echte Charaktergruppen.
- Echte Stadt-Meshes/Texturen (Gebäude, Schilder, Straße, Props)
  als Hauptbild, echtes Fahrzeug fahrbar, echte Minimap-Textur
  als Minimap-Hintergrund wenn geladen.
- Diffuse wird global per Resource-ID aufgelöst; HUD zeigt
  validated/diffuse.

Nicht enthalten / ehrlich: keine Original-Animationen (Havok),
keine Story/Missionen aus Skookum, kein Wwise-Audio, keine
echte Welt-Streaming-Kollision. Platzhalter bleibt nur die Bühne
(Boden/Licht/Neon) und die prozedurale Laufanimation.
