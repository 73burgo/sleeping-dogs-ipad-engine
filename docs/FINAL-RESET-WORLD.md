# FINAL RESET — Welt / Streaming / Collision / NPC-Navigation / Traffic (Worker C)

Stand 24.12.2026. Regel: Inhalt 100 % Original, Technik darf
umgeschrieben werden. Keine Sandbox-Zufalls-NPCs, kein Fake-Traffic,
keine erfundene Weltgeometrie als Hauptbild. Was keine Originaldaten
hat, ist ehrlich inert/blockiert statt zufällig. Gamefiles bleiben
privat (`~/workspace/sd-gamefiles/dropdrive`), nichts davon im Repo.

## Verifikation (ehrlich getrennt)

- **An echten Dateien geprüft (offline, privat):** RoadNetwork-Chunk
  aus `Game.big` Entry 569 durch den neuen C++-Parser gejagt
  (Host-Probe, Chunk nur in `/tmp`): 4.893 Lanes, 841 Segmente,
  563 Kreuzungen, **Topologie 4.893/4.893 aufgelöst**, 1.132 Lanes
  mit mehreren Successors (Abbiegewahl), 140 Fußgänger-Segmentlanes,
  454 Fußgängerlanes inkl. Kreuzungs-Connectoren, Traffic-Successor
  landet **nie** auf einer Fußgängerlane, keine befahrbare
  Kreuzungslane ohne abgeleitete Geschwindigkeit.
- **Spawn-Audit an echten Instanzen** (970 Scenes, SceneChunk-
  Platzierung, AABBs wie im Renderer klassifiziert): Night-Market-
  Spawn (1039,-240) steht **in** der AABB von
  `LOS_MarketStallClothes001_A` (1038,4..1043,3 / -242,8..-238,0);
  Ferry-Terminal-Spawn steht in Bank-/Palmen-/Busch-AABBs. Die
  übrigen vier District-Spawns sind kapsel-frei ggü. soliden Props.
- **Host-Tests:** neue Suite `sdie_world_tests` (16 Checks) +
  alle bestehenden Suiten grün (CTest 10/10 beim Schreiben).
- **Nicht geräteverifiziert:** Alles Swift-seitige ist auf dem Host
  nicht kompilierbar (kein swiftc/Xcode hier) und auf dem iPad
  ungetestet. Sichtbare Folgen (Crowd nur am Night Market, kein
  Safety-Floor) muss Burhan auf dem Gerät bestätigen.

## Was fake war und jetzt raus/inert ist

| Vorher (REPLACE) | Jetzt |
|---|---|
| Traffic-Fallback: 3 Autos auf erfundenen Geraden neben Wei, wenn RoadNetwork fehlt | Kein Chunk = kein Traffic (inert) |
| Crowd-Segmente: erfundene Marktlinien (x -1,8/0/1,8), Kerb-Linien 4,3 m neben Traffic-Lanes, Legacy-Korridor um Wei | Nur originale Fußgängerlanes (Speed-0-Segmente + Connectoren), als gerichtete Stücke |
| 4 Legacy-Loop-NPCs auf erfundenen Pfaden (Render, Lock-on, Knockback, Minimap) | Komplett entfernt; keine Crowd = keine Ambient-NPCs |
| Successor per Geometrie (nächster Lane-Start < 8 m): verlor jede Abbiegewahl, konnte auf Fußgänger-Kreuzungslanes routen (242 solcher Topologie-Kanten existieren) | Originale gerichtete Topologie sec0 w16 -> sec2 w7.. (1-4 Successors), klassen-gefiltert |
| Kreuzungslane-Speed konstant 8,33 m/s erfunden; Traffic-Speed-Floor `max(limit,4)` fuhr notfalls durch den Markt | Speed aus erstem befahrbaren Successor-Segment abgeleitet; Speed-0-Lane = Despawn |
| `nearestLane` per Lane-Mittelpunkt: verpasste lange Lanes, wählte in Central/Victoria Park 2-3x fernere Lanes; Spawn bei `dist=i*17` am Lane-Start (Pop-in/fern) | Echte Spline-Distanz + Arc-Position des nächsten Punkts, Spawn-Offset entlang der Lane, keine Doppel-Lanes, Headway ggü. Vorderauto |
| 220-m-Safety-Floor (Asphaltplatte) unter Wei verdeckte Streaming-Löcher | Entfernt; Boden ist nur originale Geo-Platzierung |
| Seed-Fill-Crowd spawnte ab 6 m (Pop-in neben Wei) | Spawn nur im 16-55-m-Ring |

## P0-Fixes (beweisbar)

1. **Spawn nicht in Baum/Gebäude/Stand:** `validateSpawnClearance()`
   prüft nach jedem Collision-Rebuild, ob Weis Kapsel frei ist und
   auf echter Geometrie steht; sonst deterministische Spiral-Suche
   (0,5-12 m) zum nächsten freien Punkt mit Boden auf Straßenhöhe.
   Revalidierung, solange Wei am Spawn-Anker steht und der Stand/das
   Gebäude erst nachstreamt. District-Teleport + Erstaktivierung
   setzen die Prüfung zurück.
2. **Collision unabhängig von Mesh-Residency/Render-LOD:**
   Collision-/Ground-Boxen entstehen jetzt aus der SceneChunk-
   Platzierung für jede Instanz < 95 m, auch wenn ihr Mesh noch
   nicht gestreamt oder ring-gecullt ist. Vorher lief Wei durch
   jede nicht-residente Instanz und konnte in ihr spawnen.
3. **Geo-Gebäude blockieren:** Breite steile Geo-Fassaden-Dreiecke
   wurden per Span-Filter (>2,5 m) verworfen — Geo-Instanzen haben
   aber keine Wall-AABB (Box = ganzer Block), also lief Wei durch
   Geo-Wände. Filter entfernt; Inside-Exit bleibt auf 2 m gedeckelt
   (kein Teleport durch Gebäude).
4. **Originale Collision-Proxies genutzt:** 428 `BLOCKING`/
   `COLLISION`-Instanzen (Storefront-Collision, Gebäude-Footprints,
   Treppenhäuser) wurden komplett verworfen. Jetzt Collision-only:
   Dreiecke speisen Collision (Treppen auch Boden), gerendert wird
   nie. Das ist die authentischste Wand-Datenlage der Platzierung.
5. **Boden:** Ground-Cache-Reference-Bucket 0,5 m -> 0,05 m (gecachtes
   Step-up-Fenster passte nicht zur Query = Kerb-Pop/Sinken an
   Bucket-Grenzen). Bodenhöhe weiterhin nur aus Ground-Rollen-
   Dreiecken/AABB-Tops, Step-up 0,45 m, kein Hochratcheten in Bäume.
6. **Streaming/LOD:** (a) Fehlgeschlagene Entry-Decodes retryen
   jetzt auch bei stationärem Spieler (periodischer Replan, vorher
   nur bei 25 m Bewegung/Queue-Drain = permanentes Loch).
   (b) Catalog-LOD-Sync defaultet unbekannte Scenes auf Culled statt
   Near (Doppelplatzierung über der gestreamten Zelle).
   (c) Planner unverändert ehrlich: Zelle unter Wei aktiviert auch
   über Instanz-Budget (Host-Test), Varianten `__NIGHT/__FESTIVAL`
   bleiben geparkt, Hysterese 340/440 m, Prefetch 470/Evict 660.
   Planner-LOD (Near/Medium/Far) ist Residency, keine Render-LOD;
   Render-LOD ist der Distanz-Ring im Rebuild (kleine Props fallen
   ringweise, Geo/Gebäude bleiben, Reach 340 m).
7. **NPC-Navigation:** Gerichtete Segmente in C++ (`Segment.directed`):
   Spawn/Rejoin/Junction nur in Lane-Richtung, Sackgasse = Despawn
   statt Rückwärtslaufen. Crowd-Stücke nur <= 75 m um Wei (Cap wird
   nah ausgegeben, nicht auf fernen Lane-Enden). Leere Segmentmenge
   löscht Alt-Peds statt sie in der Straße stehen zu lassen, und
   triggert keinen Rebuild pro Frame mehr.
8. **Traffic-Verhalten:** Headway (kein Überlappen/Mergen),
   Successor-Wahl deterministisch pro Auto/Lap aus Original-Kanten,
   Lane-Autos schieben Wei zur Seite statt durch ihn zu fahren.

## Ehrlich offen / blockiert

- **Crowd nur, wo Fußgängerlanes existieren:** Am Night Market
  22 Ped-Lanes < 105 m; Central/Kennedy Town/Aberdeen/Ferry/
  Victoria Park haben **keine** Ped-Lane < 120 m (offline gemessen)
  -> dort jetzt keine Ambient-NPCs. Das ist die ehrliche Folge von
  NO FAKE, bis die echte TrueCrowd-Datenbank (Pedestrian-Gates/
  Dichte in `Game.big`/`Global.big`) dekodiert ist. Dichte (11-13/
  100 m), Walk-Speed, Panik-Radien, Set-Wahl bleiben COMPAT-Werte,
  keine Originalwerte. Segment-Dichtefelder (+60/+64) sind im Parser
  exponiert, Semantik unbewiesen -> nicht zum Spawnen benutzt.
- **Traffic-Dichte/Modellwahl/Fahrer/Ampeln:** Autoanzahl (6) ist
  Frame-Budget, ein Modell für alle, keine Fahrer, sec4/sec5
  (Stop/Ampel-Kandidaten) ungenutzt. Spawn-Offset 45-90 m entlang
  der Lane kann auf gerader Straße sichtbar poppen (Render-Cap 80 m).
- **NavMesh/MOPP/Parkour:** 3 / 102 / 82 Chunks nur FOUND, Interna
  nicht dekodiert. Collision bleibt AABB + Geo-/Proxy-Dreiecke
  (COMPAT-Näherung): rotierte Props kollidieren als Boxen, Instanzen
  > 90 m Ausdehnung haben keine AABB (Dreiecke < 55 m decken nah),
  keine Destructables, kein Vault/Parkour.
- **Stage-Straße** bei nicht aktiver Scene (vor Daten-Load) und
  erfunden platziertes fahrbares Auto bleiben — UI/Vehicle-Domäne,
  hier nur vermerkt. Prozedurale Texturen/Licht: Grafik-Domäne.
- **District-Spawns** sind Debug-Teleportpunkte, keine originalen
  Story-Spawns; Clearance macht sie nur kollisionsfrei.

## Dateien

- `engine/core/include/sdie/RoadNetwork.hpp`,
  `engine/core/src/RoadNetwork.cpp` — Topologie, Ped-Klasse,
  Spline-Nearest, Successor-Wahl, Bridges
  (`sdie_road_nearest_ex/pick_successor/lanes_near/lane_info`).
- `engine/core/include/sdie/Crowd.hpp`, `engine/core/src/Crowd.cpp`
  — gerichtete Segmente + Bridge.
- `apps/ipad/PlayableGameView.swift` — Crowd nur Ped-Lanes, Traffic
  ohne Fallback, Legacy-NPCs raus, Spawn-Clearance, Collision-
  Residency, Proxy-Collision, Geo-Fassaden, Safety-Floor raus,
  Streaming-Retry, LOD-Sync, Ground-Cache.
- `tests/unit/WorldFoundationTests.cpp`, `CMakeLists.txt` —
  `sdie_world_tests`.
- Diese Datei. **Nicht gepusht.**
