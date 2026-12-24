# Welt-/NPC-Fix 2.7.0 Build 34 — NO-FAKE-Status (nicht gepusht)

Stand: 24.12.2026, 19:15 Uhr CET. Kein Push, keine IPA, kein
Gerätetest in diesem Schritt. Swift/Metal kompiliert erst in
CI/auf dem iPad (kein swiftc auf dem Host).

## Status-Trennung (strikt)

| Subsystem | FOUND | EXTRACTED | CONVERTED | INTEGRATED | FUNCTIONAL | VERIFIED |
|---|---|---|---|---|---|---|
| Zivilisten/Kampf-Aggro | Auto-Spawn + Distanz-Aggro im Code gefunden | echte AM-Körper/Klips waren schon extrahiert | C++-State-Machine: Aggro nur explizit | Swift: kein Auto-Spawn, `aggro=false` | Host-Test: Nähe = Idle, kein Schaden | ctest 6/6 (Host). iPad-Runtime: **nicht verifiziert** |
| Streaming-Planer (C++) | Containing-Cell-Cap + Active-Entry-Eviction gefunden | Katalog aus Burhans Game.big (frühere Meilensteine) | Planer-Priorität Active > Prefetch | Swift-Queue nutzt Plan + Resident-Reload | Host-Tests neu, vorher rot | ctest 6/6 (Host). iPad: **nicht verifiziert** |
| Boden/Geo/Kollision (Swift) | Ground-Ratchet +0,9 m/Frame über beliebige flache Dreiecke; Baumkrone als Boden/Wand | echte Szenen-Instanzen/Dreiecke aus Game.big | Rollen Ground/Solid/Foliage pro Instanz | Ground nur Ground-Rolle, Step 0,45 m, Mitte-Sample | nur Code-Audit, kein Host-Test für Swift | **nicht verifiziert** (Gerät nötig) |
| Roter NPC | Index-only Texture-Slot + HANDS-Fallback über ganzen Körper + Ganzkörper-Rot-Tint | echte Diffuse-IDs aus Characters.big | Slot-Identität per Resource-ID | `diffuseSlot(for:)` in Skin/City/Car | nur Code-Audit | **nicht verifiziert** (Gerät nötig) |
| Debug-Overlay | Diagnose in normalen Optionen + Debug-HUD im Spiel-HUD | — | — | nur Dev-Menü (5× Version-Tap im Hauptmenü) | Grep-Audit: kein `showDebug` mehr | **nicht verifiziert** (Gerät nötig) |
| 60 FPS | Rebuild pro gestreamtem Entry im Draw; O(n)-Scans pro Merge; Ground-Query pro Ped/Frame | — | Coalescing, Caches, Ein-Pass-Wanted | Throttle 0,35/0,15 s, Ground-Cache 1 m | keine FPS-Messung möglich (Host) | **nicht verifiziert**; 60 FPS wird **nicht behauptet** |

## Ein Subsystem komplett echt: Zivilisten greifen nicht mehr an

- FOUND: `PlayableGameView` spawnte unbedingt 3 AM-Körper bei Wei,
  Swift übergab `aggro = dist < 11`, C++ `Idle` aggrote zusätzlich
  per `distance < kAggroDistance`. Das waren die „random
  angreifenden Zivilisten".
- EXTRACTED/CONVERTED: keine neuen Inhalte erfunden. Kampf bleibt
  die vorhandene C++-State-Machine mit echten THG-/STR-Klips;
  sie startet jetzt nur mit explizitem Mission-/Story-Aggro.
- INTEGRATED: Auto-Spawn entfernt, `Enemy.aggro` (Default false)
  wird an `sdie_combat_step` übergeben. Crowd-Zivilisten fliehen
  weiterhin vor Weis Schlägen (Threat-Kind Combat).
- Evidence vorher: neuer Host-Test
  „combat civilian does not attack on proximity" (1,2 m, kein
  Aggro) plus Streaming-Tests liefen gegen den alten Code rot:
  `FAILED: containing cell activates over instance cap`,
  `FAILED: active entries survive residency cap` (Exit 1).
- Evidence nachher: `ctest` 6/6 bestanden, inkl.
  „containing cell activates over instance cap",
  „active entries survive residency cap",
  „combat civilian does not attack on proximity".
- Gap: Es gibt noch **keinen** integrierten Mission-Kampf-Trigger;
  freie Erkundung ist friedlich. Das ist ehrlich offen, kein
  erfundener Encounter. Runtime auf dem iPad ungetestet.

## Weitere Fixes (Code, nicht geräteverifiziert)

- Welt/Boden/Geo: Safety-Floor-Oberkante `groundY-0,06` statt
  `-0,35` (Löcher lesen sich als Straße, nicht als Grube);
  Ground-Boxen nur noch für Ground-Rolle (keine Markisenplatte
  als Boden); Baum/Foliage (offline Inventar aus Burhans Dateien:
  830 TREE-Mesh-Zeilen, 172 FOL_-Mesh-Zeilen) ist nie Boden und
  nie Wand-AABB, Stamm-Dreiecke unter Kopfhöhe blocken weiter;
  kein Teleport aus riesiger Gebäude-AABB (Exit > 2 m = kein Push).
- Streaming: leeres `wanted` heißt jetzt „nur Szenen-Platzierung",
  `nil` heißt „alle" (nur UI-Decoder). Vorher dekodierte jeder
  Prefetch-Entry alle Meshes/Texturen und starvte den Pool.
  Resident-Entries laden nach, wenn eine Nachbarzelle mehr ihrer
  Meshes braucht oder Texturen gewischt wurden
  (`attemptedWantedByEntry`); `setMeshes`/`setScenes`/`setTextures`
  löschen gestreamte Stadt nicht mehr still. Decode-Fehler
  blockieren den Drain nicht mehr (30 s Backoff).
- Roter NPC: Texture-Slot muss die Diffuse-Resource-ID des Meshes
  tragen (Index allein zeigte nach Pool-Churn auf Procedural-
  Brick/Fremdtextur); kein HANDS_MW_B/WEI_ARMS-Fallback über
  ganze NPC-Körper mehr (283 SKIN_BODY-Submeshes im Inventar,
  HANDS_MW_B ist die echte Hände-Diffuse, keine Körpertextur);
  Telegraph ist kein Ganzkörper-Rot mehr (1,35/0,85/0,80 +
  HUD-Konter-Prompt).
- Debug: Diagnose-Button aus Optionen entfernt, Debug-HUD aus
  dem Spiel-HUD entfernt, Interact-Debugtext (Position/Texturen)
  entfernt. Debug/Texturen/Game-Data nur im Dev-Menü.
- 60-FPS-Budget (Maßnahmen, keine Messung): Static-Rebuild
  coalesced statt pro Entry; Wanted-Map ein Pass statt
  44× Vollkatalog-Scan; Merge/Eviction ohne O(n)-Mesh-Scans;
  Ground-Height-Cache; Decoded-Floats/Palette-Cache-Keys mit
  Resource-ID (Submesh-Verwechslung).

## Build-Integrität

- Version: 2.7.0, Build 34 (`CMakeLists.txt` VERSION +
  SDIE_BUILD_NUMBER, `EngineInfo.cpp`; Test-Assert angepasst).
- Zeit: 24.12.2026, 19:15 Uhr CET.
- Changed: `engine/core/src/CombatAI.cpp`,
  `engine/core/include/sdie/CombatAI.hpp`,
  `engine/core/src/WorldStreaming.cpp`,
  `engine/core/src/CityCatalog.cpp`,
  `engine/core/src/EngineInfo.cpp`, `CMakeLists.txt`,
  `tests/unit/EngineCoreTests.cpp`,
  `apps/ipad/PlayableGameView.swift`,
  `apps/ipad/ContentView.swift`, `apps/ipad/GameDataImport.swift`,
  diese Datei. (Parallel entstand `CampaignIntro` durch andere
  Arbeit im selben Tree; nicht Teil dieses Fixes.)
- Verified: Host-Build + `ctest` 6/6 (core/story/skookum/
  vehicle/intro/wwise). Vorher-Baseline 5/5, neue Tests vorher
  rot (s. o.), nachher grün.
- Bugs offen: Swift/Metal nicht kompiliert (kein swiftc);
  iPad-Runtime, FPS, Baum-Kollision, NPC-Farbe und Dev-Menü
  brauchen den Gerätetest. Kein Push erfolgt.
