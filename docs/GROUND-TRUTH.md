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

## Phase 3 Teil A (24.12.2026): Westsegment + Walk-Simulation

Phase-2-Zahlen exakt reproduziert (4.106/4.977 Truth, 871 ohne
Truth-Dreieck, Walk 2.022/3.147). Werkzeug erweitert
(`tools/ground_truth.cpp`, gleicher Aufruf): jedes der 871
Samples mit Kategorie + Beleg (CSV + Kategorie-Karte +
Längs-/Querschnitt privat in `sd-private/ground-truth/phase3/`).
Status: **5 Laufzeit-fähig (Host)**, **nicht 6 iPad-verifiziert**.

### Befund Westsegment: Lane-z ist eine grobe Ebene, Geo ist der Boden

- Lane-z ist exakt konstant 16,00 auf allen Markt-Lanes
  (alle Kontrollpunkte 16,00). Ost-Geo-Boden liegt bei
  16,11/16,23 (dz +0,11..+0,25), das Westsegment ist ein
  erhöhtes Deck bei 18,10 (RD-Geo) / 18,21 (Markt-Geo),
  dz Mittel +2,108, Spanne [+2,019, +2,901], 583
  Fußgänger-Samples (dz ∈ [2,3); Phase-2-Bucket 581 zählte
  Helper-Dreiecke mit), x 962,6..997,1, y −303,0..−149,6,
  16 Lanes. Querschnitt: Deck flach über ±25 m, an der Lane
  und ±2 m seitlich keine Fläche auf Lane-Niveau
  (577/583 beide Seiten über dem Fenster, 430/583 keine
  Truth-Fläche innerhalb 10 m seitlich). Kein Bordstein,
  keine seitlich versetzte Gehwegfläche.
- Kein Boden unter der Lane: 0/871 Samples haben eine flache
  Fläche unter dem Fenster, 0 nur-steil. Kein Tunnel mit
  Render-Boden; die Lane läuft unter der Deck-Ebene, weil
  ihr z die Ost-Ebene fortschreibt.
- Anschlüsse sind Kanten mit Zwischenstufen, keine Rampen
  entlang der Lane-Mittellinie: Lane 989/990 bei
  (996, −149) Stufe 1,90 m auf 0,25 m (Zwischenstufen
  16,45/16,53/16,62 daneben), Südende Lane 985/986 bei
  y ≈ −304 Stufen über 17,38/17,43/17,85 (Treppen-Proxy-
  AABB enthält 29/583 West-Samples). Spieler-Step-up
  (0,45 m) kommt dort nur über die echte Treppen-Geometrie,
  nicht über die Lane-Mittellinie.
- Hypothesen widerlegt: __NIGHT-Varianten sind zu ~99 %
  dieselben Platzierungen (Key-Overlap z. B. 2.461/2.467),
  __FESTIVAL ist Delta-Props; Varianten-Geometrie füllt
  14/871 nur mit Trash/Grime-Props, 0 der 111 ohne Dreieck.
  Nachbarzellen (Gebiet +120 m statt +30 m) füllen 0/871.
  RD-Transform ist orthonormal (Spaltennormen 1,000,
  det 1,000; zwei Instanzen gleicher AABB 16,18..18,20,
  26 vs. 725 Dreiecke). Blocking-Footprint-Proxy enthält
  583/583 West-Samples, seine Oberkante 18,213 = Deck.

### Kategorie-Tabelle der 871 (jede Lücke zugeordnet)

| Kat | Ursache | n | Fußg. | fahrbar |
|---|---|---:|---:|---:|
| 1 | nur Helper (DECAL/BLOB) im Fenster, Deck +1,38..+2,10 darüber, Süd-Übergang | 6 | 6 | 0 |
| 2 | kein Dreieck am Punkt, Nordloop (x 1052..1071, y −60..−30, Lane-z 14,10), keine Varianten-/Nachbar-Füllung | 111 | 111 | 0 |
| 4 | flache Geo nur über dem Fenster, dz +1,25..+2,90: Westdeck (574 RD), Markteingang-Terrasse 17,42 (53), Ost-Road-Geo (4) u. a. | 637 | 589 | 48 |
| 5 | flache Geo nur weit darüber, dz +4,62..+40,04: Nordloop Dach/Awning (59), West-Eingang Awning über Deck-Kante (58) | 117 | 116 | 1 |

Kat 2 + Nordloop-Anteil Kat 5: Dort existiert in der
Original-Render-Geo kein begehbarer Boden am Lane-Punkt
(seitlich erst 3–10 m entfernt, Kat 2: 0/111 innerhalb
2 m bis auf 3). Datenwiderspruch bzw. nur Kollision
(MOPP weiterhin Stufe 1 Gefunden) — kein Ersatz-Boden,
Runtime darf dort nichts erfinden. Leeres dz-Band
(+2,90, +4,62) über Lane-z: kein Fußgänger-Sample hat dort
seine nächste flache Fläche.

### Walk-Simulation vorher/nachher (Fußgänger, /3.147)

| Variante | bedeckt | verloren | ungesät |
|---|---:|---:|---:|
| Phase 2: nächste Fläche [Füße−1, Füße+0,55], Seed Lane-z | 2.022 | 362 | 763 |
| Runtime-Fenster höchste [Füße−4,5, Füße+0,45] + weiter Seed, 0,1 m | 2.573 | 55 | 519 |
| Geo-Seed höchste Ebene ≤ Lane-z+3,5, Runtime-Fenster, 0,1 m | 2.906 | 84 | 157 |
| **Crowd-Snap: nächste Ebene zu Füßen [Füße−4,5, Füße+3,5], Geo-Seed nächste Ebene zu Lane-z, 0,1 m** | **2.907** | **83** | **157** |

Rest 240 = Kat 2: 111 + Kat 5: 116 (kein Geo-Boden im Band)
+ Kat 0: 11 + Kat 4: 2. Westdeck ist damit per
Füße-relativem Snap lückenlos begehbar (Trace Lane
985/989/990: 16,12 → 17,85 → 18,10 bzw. über 16,45 zurück).
Graph-Carry über Successor-Lanes ohne Fallback vergiftet
den Seed (1.285), mit Fallback kein Gewinn (2.755 vs.
2.750). Reacquire nur 3 Ereignisse, nicht als kontinuierlich
gezählt. Schritt-Deltas Truth-zu-Truth pro 0,5 m: p99
±0,33 m, max +2,08 (Deck-Kante).

### Regeländerung (datenbelegt, umgesetzt)

Bisherige Crowd-Abfrage (`up: 1.0`, höchste Fläche) verfehlt
das Deck (+2,21) komplett — NPCs versanken 2,1 m unter der
West-Geo. Fenster einfach auf +3,5 öffnen und höchste Fläche
nehmen landet an 128/2.325 Truth-Samples auf Stall-Props;
nächste Ebene zur Referenz nur an 2/2.325 (mittlerer
|Fehler| 0,114 m), Geo-Seed existiert dann an 2.920/3.147.
Umgesetzt: `pickGroundLevel` + Band-Konstanten
(`kLaneLevelDown/Up` = 6,0/3,5, leeres Band +2,90..+4,62)
in `GroundClassify`, Nearest-Level-Query in `Collision`
(`groundHeightNearestAt`, Spieler-Pfad unverändert
höchste-Fläche), C-Bridge `sdie_physics_ground_height_nearest`,
Swift-Crowd-Snap nutzt sie mit [−4,5, +3,5]. Boden bleibt
echte Geo-Höhe, Lane-z nur Referenz. Tests:
`GroundClassifyTests` (gemessene West-/Ost-Ebenen, Dach-only
erfindet keinen Boden) + `PhysicsFoundationTests`
(Nearest vs. Highest, altes up=1,0-Fenster verfehlt Deck);
ctest 13/13 grün inkl. Echt-Fixture (`SDIE_GAME_DIR`).
Swift-Compile/Metal/iPad weiterhin nicht verifiziert.

Nächster Schritt: gebündelter Build mit GroundClassify +
Crowd-Snap, Burhan-Test Night Market Westsegment (NPCs auf
Deck, Wei über Treppe), Nordloop-Lanes ohne Geo-Boden
bleiben ehrlich offen (MOPP Stufe 1).
