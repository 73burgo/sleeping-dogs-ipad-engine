# Collision 2.0.0 — Spieler-Kapsel vs. AABB + Dreiecke

Stand: 24.12.2026, Basis 1.9.0. Neue Dateien, nichts Bestehendes
geändert, nicht gepusht:

- `engine/core/include/sdie/Collision.hpp`
- `engine/core/src/Collision.cpp`
- `docs/COLLISION-2.0.md` (diese Datei)

Eigener C++20-Code, keine proprietären Daten, kein Havok/MOPP-Code.
MOPP wird nicht geparst (siehe „Warum AABB + Dreiecke").

## Was das Modul kann

Koordinaten: Engine-/Render-Space, +Y oben, Meter. Spieldaten sind
x/y-Bodenebene mit z oben; der Aufrufer konvertiert einmal beim
Befüllen der Arrays: `render = (x, z, -y)` relativ zum Scene-Origin
(wie `gameToRender` in `PlayableGameView.swift`). Die Kapsel ist
vertikal: `feet` = Fußpunkt (Bodenmitte), `radius` (Default 0,45 m
wie der bisherige Swift-Kreis), `height` (Default 1,8 m).

- **Kapsel vs. AABB / Dreieck** (`capsuleVsAabb`, `capsuleVsTriangle`):
  Penetrationskontakt mit Normale (zeigt von der Oberfläche zur
  Kapsel), Tiefe, Kontaktpunkt und Oberkante der Form
  (`surfaceTopY`). Verfahren: Closest-Point-Kandidaten (Segment-
  Endpunkte, Segment gegen Kanten) plus alternierende Projektion
  zwischen Segment und konvexer Form — deckt auch den Fall
  „Segment parallel zur Fläche" ab. Segment schneidet die Form:
  AABB → kleinste Überlappungsachse, Dreieck → Flächennormale.
  Exaktes Berühren (Tiefe 0) ist kein Kontakt, damit Stehen auf dem
  Boden nicht jittert.
- **Ground-Snap** (`groundHeightAt`): höchste begehbare Fläche unter
  (x, z) im Toleranzfenster `[refY - downTol, refY + upTol]`.
  Dreiecke per baryzentrischer Interpolation in der XZ-Ebene,
  begehbar wenn `|normal.y| >= maxSlopeCos` (Default cos 50° ≈ 0,643,
  beide Windungen, weil die Merged-Geo-Windung nicht garantiert ist;
  das Toleranzfenster verhindert, dass eine Brückenunterseite als
  Boden zählt). AABBs liefern ihre Oberseite, wenn der Punkt in der
  Fußfläche liegt. Kein Treffer → `false`, Aufrufer behält seinen
  Fallback (z. B. das bisherige Histogramm-`groundY`).
- **Wand-Slide** (`slideMovement`): Bewegung wird auf die Wandebene
  projiziert; Bewegung von der Wand weg bleibt unverändert (kein
  Kleben).
- **Bewegen** (`moveCapsule`): ein Frame Wunschbewegung (Schwerkraft
  rechnet der Aufrufer ein) wird in Substeps ≤ Radius/2 zerlegt
  (Anti-Tunneling, Cap 32 → sichere Geschwindigkeit 7,2 m/Frame beim
  Default-Radius, weit über Lauf-/Sprungraten). Pro Substep:
  1. Horizontal bewegen, iterativ depenetrieren (max. 4×), Rest-
     bewegung jeweils auf die Wandebene projizieren (Slide).
  2. **Step-up**: wenn blockiert und Kopffreiheit besteht, Versuch
     um `stepHeight` (Default 0,45 m) angehoben; akzeptiert, wenn
     mehr Fortschritt erzielt wird und eine Landefläche ≤
     `feetY + stepHeight` existiert. Die Landeabfrage erweitert
     AABB-Fußflächen um den Kapselradius, weil das Zentrum beim
     Ansetzen noch neben der Kante steht.
  3. Vertikal bewegen; Deckenkontakte stoppen Aufwärtsbewegung.
  4. Ground-Snap: fallend oder vorher grounded → Füße kleben an der
     höchsten Fläche in Toleranz (bergab/Stufen bis `snapDistance`
     0,5 m; bergauf bis `stepHeight` bei grounded, nur 0,05 m beim
     Fallen, damit keine Kante neben den Füßen angesnappt wird).
     AABB-Oberseiten im Radius stützen die Füße an Kanten, aber nur
     auf/unter Fußhöhe — parallel neben einem Bordstein laufen snappt
     nicht hoch. Abgrund > Snap-Distanz → `grounded = false`.
  5. Finale Wand-Depetration (vertikale Bewegung kann in eine Wand
     drücken, die der horizontale Pass noch freigegeben hat).

Ergebnis (`MoveResult`): neue Fußposition, `grounded`, `hitWall`,
`hitCeiling`, `steppedUp`, Bodennormale und -höhe.

## C-Bridge für Swift (flache Arrays)

```c
int sdie_collision_move(const float* capsule,      // feet xyz, radius, height
                        const float* displacement, // xyz
                        int wasGrounded,
                        const float* boxes, int boxCount,        // 6 Floats/Box: min xyz, max xyz
                        const float* triangles, int triangleCount, // 9 Floats/Dreieck
                        const float* params,  // stepHeight, snapDistance, maxSlopeCos oder NULL
                        float* out);          // 11 Floats: feet xyz, grounded, hitWall,
                                              // hitCeiling, steppedUp, groundNormal xyz, groundHeight
int sdie_collision_ground_height(float x, float z, float referenceY,
                                 float upTolerance, float downTolerance,
                                 const float* boxes, int boxCount,
                                 const float* triangles, int triangleCount,
                                 const float* params,  // oder NULL
                                 float* outHeight, float* outNormal /*3 Floats oder NULL*/);
int sdie_collision_slide(const float* movement, const float* normal, float* out);
```

Rückgabe `move`/`slide`: 0 ok, negativ bei ungültigen Argumenten
(dann wird nichts geschrieben). `ground_height`: 1 gefunden,
0 keine Fläche in Toleranz, negativ ungültig. Counts sind
Element-Counts, keine Float-Counts; NULL nur mit Count 0.
Vertauschte Box-min/max werden normalisiert. Die Bridge kopiert die
Arrays pro Aufruf in Vektoren — bei den unten gemessenen Mengen
(~166 Boxen, ~1,5k Dreiecke im 30-m-Umkreis) ist das pro Frame
trivial; der Aufrufer sollte wie bisher auf die Umgebung cullen
(Linearscan mit AABB-Early-out, kein Spatial Grid in 2.0.0).

## Warum AABB + Dreiecke (kein MOPP)

Aus `CELL-REPORT.md` (Pipeline, 24.12.2026): Collision-Chunks
`0xA0B2CC13` (`*_MergeMopp`, Havok MOPP) existieren nur in
Spezialgebieten (102 Chunks in 34 Einträgen), nicht pro Cell. Für
normale Cells muss Kollision aus den Instanz-Boxes (48 B, für jede
Instanz vorhanden) plus gemergter CELL-Geometrie (Dreiecke) gebaut
werden. Genau das ist dieses Modul. MOPP/Parkour/NavMesh bleiben
spätere Zusatzdaten für Spezialgebiete; ein `NPBlocking_*`-Footprint-
Mesh existiert z. B. in NP_NightMarket_01 (Eintrag 3577) und könnte
später als zusätzliche Dreiecksquelle dienen.

## Offline-Verifikation an Burhans echten Dateien

Methode: `~/workspace/sd-gamefiles/dropdrive/Game.big/.bix` über die
bestehende Pipeline (`~/workspace/proactivity/sd-pipeline/`,
`big_inventory.py` + `out/cell_scan.json`). Nur Zahlen, keine Assets
im Repo. Spawn Night Market laut `PlayableGameView.swift`:
Game-Koordinaten (1039, −240, 16,1), z oben.

**Wand-AABBs existieren.** Scene `NP_NIGHTMARKET_04` (Eintrag 1496):
344 Refs, 2.508 Instanzen (2.122 Props `w2=0`, 319 Geo `w2=15`),
Welt-BBox (958,9, −341,6, 10,0)..(1169,5, −126,7, 147,3). Instanz-
Boxes per Matrix in Welt-AABBs transformiert, Swift-Kollisionsfilter
aus 1.9.0 (kein Geo, Ausdehnung <14×14 m, Höhe 0,4–8 m, auf
Spielerhöhe, Reach <70 m):

| Reach zum Spawn | Wand-AABBs |
|---|---|
| <5 m | 2 |
| <10 m | 6 |
| <30 m | 28 |
| <70 m | 166 |

Spawn liegt in keiner Wand-Box. Nächste Wände (XZ-Abstand):
`LBC_StoreFrontFood001_A` 4,92 m (z 16,2–20,2),
`LBC_StoreFrontSunglasses001_A` 5,02 m,
`LBC_StoreFrontFood005_A` 5,23 m,
`LOS_MarketStallTent002_A` 7,43 m (z 16,1–20,3). Wandoberkanten
<30 m: min 16,8 / Median 19,9 / max 21,9 m; Basen bei z≈16,1–16,2
bestätigen das Straßenniveau. 166 Boxen im 70-m-Radius sind für den
Linearscan unkritisch.

**Dreiecke existieren.** Entry 1496: 114 MeshInfos, 174 Submeshes,
12.524 Dreiecke, 0 übersprungen. Merged Geo Entry 2033
(`NP_NightMarket_04`): 4.445 Dreiecke. Platziert (Instanz-Matrix)
mit Zentroid <30 m um den Spawn: 1.189 Dreiecke aus 1496 (830 Geo),
plus 361 aus der Merged Geo 2033; davon 1.057/1.550 wandartig
(`|n_z| < 0,5` in Game-Achsen).

**Ground-Höhe plausibel.** Ehrlicher Zwischenbefund: Nur mit
1496+2033 liegt unter dem exakten Spawnpunkt **kein** Bodendreieck —
die Straße östlich von x≈1037 gehört zur Nachbar-Cell. Mit der
Merged Geo `NP_NightMarket_02__Night` (Eintrag 2666, 1.420 Dreiecke,
292 nahe Spawn) ergibt die Ground-Abfrage (höchstes begehbares
Dreieck unter dem Punkt, |n_z|>0,7, z ≤ Spawn+2):

- Bodenhöhe am Spawn: **z = 16,24 m** (Spawn 16,1 liegt 0,14 m
  darunter — der Snap hebt die Füße um 14 cm, kein Fallen).
- Raster 11×11 (±10 m, 2-m-Schritt): 105/121 Punkte mit Boden,
  z = 16,20–16,26 m, Median 16,23 m. Flache Marktstraße, konsistent
  mit Stall-/Storefront-Basen (16,1–16,2) und dem bisherigen
  Histogramm-`groundY`.

Konsequenz für die Integration: Dreiecke müssen aus **allen aktiven
Scenes** kommen (wie beim Rendering/Streaming), nicht nur aus der
Spawn-Cell, sonst hat der Ground-Snap Löcher an Cell-Grenzen. Der
Fallback auf das Histogramm-`groundY` bei `ground_height == 0`
bleibt nötig.

## Tests

Standalone kompiliert (keine Math.cpp-Abhängigkeit, nur Vec3-Layout):

```
g++ -std=c++20 -Wall -Wextra -I engine/core/include \
    -c engine/core/src/Collision.cpp        # sauber, keine Warnungen
```

Synthetische Tests (Harness nur lokal in /tmp, nicht im Repo),
20/20 bestanden: Wand-Slide (x stoppt bei Wand−Radius, z gleitet
weiter), Step-up 0,3-m-Bordstein, 1,0-m-Wand blockiert, Snap-down
0,4-m-Absatz bleibt grounded, Fallen+Landung auf Dreieck, Decke,
Kapsel-Dreieck-Penetration (Tiefe 0,25 m exakt), Ground-Höhe auf
Rampe (0,5 m exakt) + Toleranz-Miss, Slide-Projektion inkl.
Wegbewegung, C-Bridge (Move/Ground/NULL-Ablehnung), Ruhekontakt ohne
Wandtreffer, parallel neben Bordstein kein Hoch-Snap, Rampe hochlaufen
(14°), schnelles Bewegen gegen dünne Wand kein Tunneling, Ecke
(zwei Wände), Klippe → airborne + Fall.

Zwei echte Bugs wurden dabei gefunden und gefixt: Landeabfrage beim
Step-up braucht radius-erweiterte Fußflächen, und die Snap-Referenz-
höhe muss die Höhe nach dem Step-up sein, sonst zieht der Snap die
Füße zurück auf die Straße.

## Integration (noch NICHT gemacht, nächster Schritt)

1. `Collision.cpp` in `CMakeLists.txt` zu `sdie_core` hinzufügen und
   `Collision.hpp` in den Swift-Bridging-Header / das Modul aufnehmen
   (wie `WorldStreaming`/`CityCatalog` in 1.8.0/1.9.0).
2. In `rebuildStaticBatches` neben `collisionBoxes` (bisher 2D)
   zusätzlich 3D-AABBs (Render-Space, min/max xyz) und Dreiecke der
   aktiven Scenes im Umkreis sammeln (Geo + Props; Decal/Blocking-
   Namensfilter wie bisher prüfen — Blocking-Meshes wären als
   Dreiecke eher erwünscht, Decals nicht).
3. Spielerbewegung: Wunsch-Displacement inkl. Schwerkraft an
   `sdie_collision_move` geben, Ergebnis in `player`/`grounded`
   übernehmen, `velocityY` bei `grounded`/`hitCeiling` nullen.
   Bisherige 2D-Kreis-vs-AABB-Schleife und Histogramm-`groundY`
   nur noch als Fallback, wenn keine Dreiecke resident sind.
4. Auf dem iPad testen (Burhan): Marktstraße entlanglaufen, gegen
   Stände/Storefronts sliden, Bordsteine/Stall-Basen steppen,
   Cell-Grenze Richtung NP_NightMarket_02 überqueren (Ground-Loch?).

## Grenzen / ehrlich offen

- Nicht in die App verdrahtet, nicht auf dem iPad getestet. Alle
  Aussagen oben sind Offline-/Synthetik-Tests.
- AABB-Kollision ist grob: rotierte Props werden zu achsenparallelen
  Boxen (zu groß an Ecken). Dreiecke der Props könnten das verfeinern,
  kosten aber Dreiecksbudget; 2.0.0 nimmt Boxen für Props und
  Dreiecke primär für Geo/Boden.
- Ground-Abfrage ist ein Zentrumspunkt-Test (plus Radius-Erweiterung
  nur für AABB-Oberseiten im Mover). An schmalen Kanten kann die
  Kapsel optisch überhängen, bevor sie fällt.
- Kein Spatial Grid: Kosten linear in übergebenen Shapes. Mit
  70-m-Culling (~166 Boxen, ~1,5k Dreiecke am Night Market) ok;
  ungefilterte Stadt-Arrays wären es nicht.
- Bewegte Objekte (NPCs, Autos), Parkour, NavMesh, MOPP-
  Spezialgebiete: nicht Teil von 2.0.0.
- Step-up akzeptiert auch „über ein schmales Hindernis steigen und
  dahinter landen" (Step-over). Gewollt, aber im Spielgefühl zu
  prüfen.
