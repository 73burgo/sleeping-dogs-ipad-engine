# FINAL RESET — Vehicle / Traffic (Aufgabe A)

Stand 24.12.2026. Regeln: nur Übersetzer/Converter rein
(Originaldaten -> native Runtime), keine erfundenen Sachen,
STOP Random. Wo Originaldaten fehlen: System deaktiviert /
ehrlich OPEN statt Eigenbau-Ersatz. Gamefiles bleiben privat
(`~/workspace/sd-gamefiles/dropdrive`), nichts davon im Repo,
nicht gepusht.

## Status (ehrlich, FOUND..VERIFIED)

| System | Status | Beleg |
|---|---|---|
| RoadNetwork-Lanes/Topologie/Speed-Limits | FOUND+EXTRACTED+CONVERTED+INTEGRATED+HostTested | Echter Chunk Game#569 offline: 841 Segmente, 563 Kreuzungen, 4.893 Lanes, 454 Ped-Lanes, Topologie 4.893/4.893 |
| Vehicle-Property-Sets Global#421 | FOUND+EXTRACTED+CONVERTED+INTEGRATED+HostTested | Echter Payload offline: 4.821 Sets, 181 Vehicle-Properties (129 Auto/29 Bike/16 Boot/7 Schema), 105 AI-Varianten, alle 129 Auto-Sets konvertieren zu Handling |
| Vehicle-Spawnsets Global#421 | FOUND+EXTRACTED+CONVERTED+INTEGRATED+HostTested | 47 Sets (46 + Manifest), 316 Einträge + 26 Specials, alle Hashes lösen auf Physical-Vehicles auf |
| Physical-Vehicle-Referenzen | FOUND+EXTRACTED+CONVERTED | 342 Objekte, 164 mit AI-Properties-Ref, 191 mit Player-Properties-Ref, 339 mit Mesh-Namen-String |
| Traffic-Following/Obstacle-Bremsen | INTEGRATED+HostTested | Neuer C++-Traffic + Swift-Bridge; Real-Daten-Simulation 120 s Night Market: 6 Autos, max 13,89 m/s (= Segmentlimit), nie Ped-Lane |
| Spielerfahrzeug-Physik (Bicycle) | INTEGRATED+HostTested, Werte nicht VERIFIED | Handling-Semantik aus Größenordnung erschlossen, Formeln kalibriert (COMPAT) |
| Fahrzeugmodelle/Vielfalt/Fahrer | OPEN | 81 Modelle in Vehicles.big (1.118 Entries), gerendert nur LIMO01/CUNGSAU; Identität aus Spawnset != gerendertes Modell möglich |
| Spawnset-Zonen-/Zeit-Mapping, Dichte | OPEN | Namen kodieren Distrikt/Tag-Nacht, keine Zonen-Referenz in Entry 421/RoadNetwork gefunden; Swift wählt np_comm_* am Markt (namensbasiert), sonst Original-Default-Set |
| Ampeln/Stop (RoadNetwork-Restsektionen) | OPEN | Nicht dekodiert, nicht benutzt |
| Damage/Deformation | OPEN/deaktiviert | Kein dekodiertes Damage-Feld; nur Impact-Speed/Shake gemessen, keine erfundenen HP/Schwellen |
| Boost/Turbo | DEAKTIVIERT | Kein dekodiertes Feld; erfundenes +18 % entfernt (BUG-014) |
| Alles Swift-seitige | nicht VERIFIED | Host hat kein swiftc/Xcode; VERIFIED erst auf Burhans iPad |

## Inventar (mein Bereich: Vehicle/Traffic)

| Quelle | total | inspected | extracted | converted | integrated | unsupported/OPEN |
|---|---:|---:|---:|---:|---:|---|
| Game.big RoadNetwork-Chunk (#569) | 4.893 Lanes | 4.893 | 4.893 | 4.893 (Spline, Speed, Topologie, Ped-Klasse) | Traffic + Crowd | Restsektionen (Ampel/Stop-Kandidaten), Segment-Dichtefelder +60/+64 (Werte 0/10/20/200/300/650/850, Semantik unbewiesen) |
| Global.big Entry 421 | 4.821 Sets | 4.821 (Chunk-Walk exakt bis Payload-Ende) | 181 Vehicle-Props, 47 Spawnsets, 342 Physical | 129/129 Auto-Handling, 316+26 Spawn-Einträge, 164 AI-/191 Player-Refs | Traffic-Komposition + AI-Handling | 232 Audio-Sets (Audio-Domäne), 9 ActionHijackProfile, Boot-Handling (16 Sets, kein Boot-System), Bike-Handling (29 Sets, kein Lean-Modell), Specials-Semantik (Float 5,0/90,0) |
| Vehicles.big | 1.118 Entries, 81 Modelle | Stichproben (Teil A) | 10 Priority-Entries in der App | LIMO01/CUNGSAU + Räder | 1 fahrbares + Traffic-Modell | ~79 Modelle, Fahrer, Interiors, Damage-Visuals, geparkte Vielfalt |
| Global.big gesamt | 1.177 Entries | Entry 421 komplett | 421 | s. o. | Traffic | Rest andere Domänen |
| Game.big gesamt | 5.299 Entries | #569 komplett | #569 | Lanes | Traffic/Crowd | Gameplay-Objekte/Trigger für Parken/Spawns undekodiert |

Korrektur zur alten Zählung: „165 Handling-Sets" war falsch —
das 36-Byte-Namensfeld trunkiert lange Namen bei 35 Zeichen
(z. B. `Vehicles-AI_Thug_RidgeSportProperti`), die
`Properties`-Suche verpasste 16 Sets. Echt: 181.

## Root Causes (alt) -> Fix

| Vorher | Jetzt |
|---|---|
| Swift-Traffic: Spawn per Seed unter 6 nächsten Lanes, Offset 45–90 m blind entlang Lane (Pop-in neben Wei auf Loop-Lanes möglich), Respawn sofort sichtbar | C++-Traffic: deterministischer Ring-Spawn 85–170 m (außerhalb Render-Cap 80 m), euklidisch geprüft, ein Auto/Lane, Headway, Sektor-Spread |
| Speed-Exponentialglättung ohne Accel/Brake-Limits, Start mit 0,7×Limit, Kurven mit Segmentlimit | Accel/Brake aus konvertiertem AI-Handling begrenzt, Target = min(Segmentlimit, AI-Top-Speed, Kurvenspeed aus Reifenreibung μ·g) |
| Headway nur gleiche Lane, alte Positionen, Junction-Queue unsichtbar -> Mergen/Überlappen | Snapshot-Following inkl. Successor-Lane (Queue über Kreuzung), harte Gap-Clamp, Overshoot in Successor übernommen statt `dist=0` |
| Traffic schob Wei zur Seite, fuhr durch Spielerauto/NPCs | Obstacle-Bremsen (Wei, NPCs, Spielerauto als Kapsel) bis Stillstand vor dem Hindernis; Spielerauto-Kapsel vs. Traffic/NPCs, NPCs werden nie geschoben/überfahren |
| 1 Modell + Sedan-Fallback-Handling für alles, Komposition erfunden | Komposition deterministisch aus Original-Spawnset-Gewichten (kein Random), Identität + AI-Handling pro Auto konvertiert; Modellvielfalt weiter OPEN |
| Stage-Auto `carZ` auf erfundener Geraden + Push-Kollision ohne Scene | Entfernt; ohne RoadNetwork oder Entry 421 ist Traffic inert |
| Boost +18 % erfunden | Deaktiviert, bis ein Original-Feld identifiziert ist |
| `sampleLane` Arc-Länge != `closestOnLane`-Skala; Heading `atan2(0,0)=0` bei Duplikat-Punkten; Successor konnte Speed-0-Intersection betreten; NaN-Speed-Lanes nicht verworfen | Arc auf Chunk-Längenfeld reskaliert, Heading aus nächster nicht-degenerierter Sehne, Traffic-Successor verlangt Speed > 0, NaN/negative Speed verworfen |

## Converter-Details (Entry 421, offline verifiziert)

- Chunk: Typ `0x5B9BF81E`, Name +44 (36 Byte, max. 35 Zeichen),
  Hash +28 eindeutig, Walk deckt 3.829.360 Byte exakt.
- Vehicle-Properties: Typ-Wort +144 (4 Auto/2 Bike/0 Boot),
  Array-Größe +148 (528/604/224), Floats +152. Feld-Semantik
  ([0] Masse, [3] Top-Speed km/h, [15] Power, [20] Torque,
  [58]+[59] Radstand, [66] Steering-Sensitivity, [68] max.
  Lenkwinkel, [105]/[106] Bremsmoment, [111] Reifenreibung)
  weiter per Größenordnung/Muster erschlossen, nicht per Name
  (Property-Namen stehen nicht im Archiv).
- Spawnset: Descriptor-Länge +88, Array-Header-Muster
  `[22,4,1,count]`, Vehicle-Hashes bei Descriptor-Ende+48,
  Integer-Gewichte danach (16-Byte-aligned); optionale
  Specials: Header `[40,26,4,1,count]`, 80-Byte-Blöcke,
  Hash +120, Float +128. 46/46 Sets parsen, 0 unaufgelöste
  Hashes.
- Physical-Vehicle: AI-/Player-Properties als Hash-Worte im
  Chunk, Mesh-Name als String. Das ist die Original-Kette
  Spawnset -> Fahrzeug -> Handling/Mesh.

## Ehrlich offen / Blocker

- **Swift nicht kompiliert/geprüft auf dem Host** (kein
  swiftc/Xcode), iPad-Test steht aus: Traffic sichtbar,
  Bremsen vor Wei, kein Pop-in, FPS mit 6 Autos.
- **Modellvielfalt:** Spawnset-Identität (z. B. Movit, CanZi)
  wird konvertiert und trägt Handling, gerendert wird weiter
  LIMO01/CUNGSAU-Footprint (7,14×2,08 m). Per-Fahrzeug-Mesh-
  Streaming aus Vehicles.big + Fahrer sind der nächste
  Converter-Schritt, nicht erfunden ersetzt.
- **Spawnset-Mapping/Dichte/Headway/Fahrer-Verhalten:**
  Original-Regeln undekodiert. Config-Werte (6 Autos,
  Ring 85–170 m, Min-Gap 2,2 m, Headway 0,9 s) sind
  technische Runtime-Parameter, ausdrücklich keine
  Originaldaten. Segment-Dichtefelder werden nicht benutzt.
- **Parken/Einsteigen:** Fahrbares Auto steht weiter an
  erfundener Position; originale Park-/Spawn-Objekte
  (Gameplay-Objekte) undekodiert.
- **Damage:** deaktiviert/OPEN, s. o. Polizei/Verfolgung,
  Ampeln, Hupen, Overtaking: OPEN.
- Cache steigt auf v34 (Global#421-Payload), ein Rescan nötig.

## Dateien

- Neu: `engine/core/include/sdie/VehicleData.hpp`,
  `engine/core/src/VehicleData.cpp` (Converter),
  `engine/core/include/sdie/Traffic.hpp`,
  `engine/core/src/Traffic.cpp` (Traffic-System),
  `tests/unit/TrafficTests.cpp` (27 Checks),
  diese Datei.
- Geändert: `VehiclePhysics.hpp/.cpp` (`paramsForHandling`,
  Boost deaktiviert), `RoadNetwork.hpp/.cpp` (Arc-Rescale,
  Heading, Successor-Speed, `laneClosest`, `loadedNetwork`),
  `CMakeLists.txt` (`sdie_traffic_tests`),
  `apps/ipad/GameDataImport.swift` (Global#421, Cache v34),
  `apps/ipad/ContentView.swift`, `apps/ipad/PlayableGameView.swift`
  (Traffic-Bridge, Obstacles, Actor-Kollision, Stage-Auto raus),
  `tests/unit/VehiclePhysicsTests.cpp`,
  `tests/unit/GameplayRepairTests.cpp` (Boost-Tests angepasst).
- Host-Tests: CTest 12/12 grün (inkl. neuem Traffic-Test).
  **Nicht gepusht, keine Gamefiles kopiert.**
