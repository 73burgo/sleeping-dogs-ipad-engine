# Ground Truth Night Market — Bodenabdeckung an Originaldaten

Stand: 24.12.2026, Phase 2 nach Burhans Direktive 22:30 Uhr.
Kein App-Build, keine IPA. Grundlage: Burhans eigene deutsche
Steam-Version (Original 2012) lokal in `sd-gamefiles/dropdrive/`,
nie im Repo. Werkzeug: `tools/ground_truth.cpp`
(`-DSDIE_BUILD_GROUND_TRUTH=ON`, Aufruf
`sdie_ground_truth <game-files-dir> <output-dir>`).
Bilder/Report sind aus proprietären Platzierungsdaten abgeleitet
und bleiben privat lokal (`~/workspace/sd-private/ground-truth/`:
`classification.png`, `lane-height-truth.png`, `report.txt`);
hier stehen nur eigene Messzahlen.

Status-Einstufung (Burhans Taxonomie): Welt-Geometrie/Platzierung
**5 Laufzeit-fähig (Host, Teilmenge)**, Bodenabdeckung Night
Market **5 (Host nachgewiesen)**, **nicht 6 iPad-verifiziert**.
Original-Kollision (MOPP/Parkour/NavMesh) weiterhin **1 Gefunden**.

## Methode

- Katalog aus allen Game.big-Einträgen selbst dekodiert:
  5.299 BIX-Einträge, 3.378 Perm-Einträge dekodiert, 0 Decode-
  Fehler, 970 Szenen, 15.664 Mesh-IDs.
- Alle Basis-Zellen, die das Night-Market-Gebiet
  (x 958,9..1187,9, y −341,6..−34,7) + 30 m schneiden — nicht nur
  NIGHTMARKET-benannte, die Straße liegt in Nachbarzellen
  (CELL_268/274/275/276/286/287/291/295 u. a.).
- 75.047 deduplizierte Instanzen, 2.552/2.589 Modelle zu Meshes
  aufgelöst, 26.919.741 Welt-Dreiecke.
- Original-Lanes aus RoadNetwork (Game.big #569): 4.893 Lanes,
  davon 454 Fußgänger. 4.977 Samples alle 0,5 m im Gebiet
  (3.147 Fußgänger, 1.830 fahrbar).
- „Truth" pro Sample: höchstes aufwärts zeigendes Original-
  Dreieck (|normal.z| ≥ cos 50°) am Punkt, Höhe in
  [laneZ−6, laneZ+1,2]. Alte Regel exakt wie der bisherige
  Swift-Code (Namenslisten, w2==15, extent<90, reach<95,
  AABB-Tops, Dreiecke nur von Ground-Instanzen in 55 m).

## Ergebnis alte Regel vs. Truth

| Samples | Truth-Dreieck | alte AABB-Box | alte Dreiecke | Lücke alte Regel | kein Truth |
|---|---:|---:|---:|---:|---:|
| alle 4.977 | 4.106 | 1.735 | 4.106 | **0** | 871 |
| Fußgänger 3.147 | 2.325 | 485 | 2.325 | **0** | 822 |
| fahrbar 1.830 | 1.781 | 1.250 | 1.781 | **0** | 49 |

- Namens-/w2-Gate verfehlt nichts, wo ein begehbares Dreieck im
  Höhenfenster existiert. Es bringt aber auch nichts: Slope +
  Höhenfenster entscheiden, nicht der Instanzname.
- AABB-Top ≠ Lauffläche: mittlerer |Fehler| 0,50 m (Fußgänger
  1,06 m), max 3,14 m, 622 Samples liegen > 0,55 m über der
  echten Fläche (Snap-/Schwebe-Gefahr). Der Markt-Boden ist
  merged Geo (NP_NIGHTMARKET_01..04, CELL_*), AABBs bis
  201×214 m Grundfläche und 155 m hoch; 464 Ground-Instanzen
  fielen durch die extent<90-Kappe, 36 Instanzen haben
  kaputte Extents > 1.000 m.
- Truth-Höhe vs. Lane-z: Mittel +0,19 m, 3.417/4.106 Samples in
  [0, +0,25) — Lane-z ist eine ehrliche Referenz, Fenster
  [−6, +1,2] ist datenbegründet, nicht geraten.
- Spawn (1039, −240): echte Fläche z = 16,402 (Marktstand-
  Geometrie), App-Referenz groundZ = 16,1.

## Belegte Durchfall-Ursachen (drei, gemessen)

1. **90k-Dreieck-Cap ohne Reihenfolge.** Ground-Dreiecke in
   55 m um den Night-Market-Spawn: **188.807** (gesamt 558.912).
   Die Cap bindet immer (157/157 geprüfte Fußgänger-Positionen
   > 90k). Ohne Distanz-Tiebreak füllte ferner Boden die Cap
   (Swift-Sort ist instabil) und der Boden unter Wei wurde
   verworfen. Fix: Ground zuerst, dann nearest-first
   (PlayableGameView `triOrder`).
2. **Ground an Render-Cull gekoppelt** (paralleler Phase-A-Fix,
   `GroundClassify.cpp`): merged Geo-Zellen wurden nahe am
   Spieler aus den Render-Batches gecullt und ihre Ground-
   Dreiecke fielen mit weg; extent<90 schloss zusätzlich die
   großen Straßen-Geo-Boxen aus. Fix: Ground-Eligibility
   unabhängig vom Render-Cull, flache Straßen-Boxen ohne
   Footprint-Cap, hohe Geo-Shells nur über ihre Dreiecke.
3. **AABB-Tops als Boden** (s. o., bis 3,14 m Fehler) plus
   Snap 0,5 m / Recovery erst −4 m: wo Dreiecke fehlten, war
   die Box entweder gar nicht da (extent-Cap) oder falsch hoch.

## Korrigierte Regel

Single Source of Truth: `engine/core/include/sdie/GroundClassify.hpp`
+ `GroundClassify.cpp`, von Swift über `sdie_ground_classify`
genutzt, host-getestet (`tests/unit/GroundClassifyTests.cpp`,
Fixture-Werte aus echten Night-Market-Instanzen, optionales
Real-Fixture-Gate per `SDIE_GAME_DIR`, Skip ohne Dateien —
schließt die Fixture-Lücke für diesen Bereich).

- Ground-Dreiecke: jede Ground-Surface-Instanz in Reichweite,
  unabhängig von Render-LOD/Ring-Cull; pro Dreieck Slope +
  Höhenfenster. Cap nur nearest-first.
- Ground-Box: nur flache Straßenoberkante
  (hiZ ≤ groundZ+2, extentZ < 3), kein Footprint-Cap; hohe
  Geo-Shells bekommen keine Box (Top = Dach).
- Kein Ersatz-Boden: Loch bleibt Loch (Streaming-Bug), keine
  erfundene Platte. `sceneBoxes()`-Fake-Stage und
  `MetalTestView` (Zufallsstadt) sind entfernt.

Nachweis korrigierte Regel am Host: Abdeckung = Truth-Satz
(4.106/4.977 Samples; Rest s. offene Lücken), Dreiecke pro
Abfrage im 4-m-Hash im Mittel 1.149, max 20.787 — räumliches
Hashing statt globaler Cap ist der nächste Schritt, falls die
90k-Cap auf dem Gerät bindet.

## Offene Lücken (ehrlich, zugeordnet)

- **871 Samples ohne Truth-Dreieck**, davon 754 mit flachem
  Dreieck über dem Fenster: 581 Fußgänger-Samples am
  Westsegment der Markt-Schleife, nächste Fläche
  RD_NP_NIGHTMARKET_01 bei dz ∈ [+2, +3) m über Lane-z.
  Lane-z und Geo-Höhe widersprechen sich dort um ~2,5 m
  (Eingangs-/Rampenbereich) — Ursache offen, nicht geraten.
  Walk-Simulation (Füße-Fenster, nächste Fläche statt höchste):
  2.022/3.147 Fußgänger-Samples abgedeckt, 362 nach Start
  verloren, überwiegend dieses Segment.
- 111 Samples ohne irgendein Dreieck am Punkt (Gebietsrand /
  nicht gestreamte Nachbarzelle), 49 fahrbare Samples ohne
  Truth.
- 37/2.589 Modelle ohne Mesh-Auflösung; 31 Ground-Instanzen
  ohne Dreiecke.
- Alles nur Host: Swift-Compile, Metal, FPS, Touch und das
  tatsächliche Stehen auf dem Markt sind **nicht**
  iPad-verifiziert (Stufe 6 offen).

## Nächster konkreter Schritt

Westsegment-Höhenwiderspruch klären (Lane-z vs. RD-Geo,
ggf. __NIGHT-Varianten-Geometrie), dann gebündelter Build mit
GroundClassify + Cap-Reihenfolge und Burhan-Test am Night
Market (stehen/laufen ohne Durchfall als Abnahme).
