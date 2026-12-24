# Physics + Collision Foundation

Stand 24.12.2026. Regel: **nur Übersetzer rein, eigene Sachen
nicht rein.** Fehlende Originaldaten = deaktiviert/OPEN statt
Eigenbau. Inhalt kommt aus Burhans Dateien; Technik (Solver,
Grid, Fixed-Step) ist eigene Übersetzungsschicht. Keine
proprietären Assets im Repo, nicht gepusht.

## Root Causes (nicht Einzelpatches)

1. **Zwei parallele Collision-Systeme:** Die host-getestete
   C++-3D-Kapsel (`Collision.cpp`) war nie in Swift verdrahtet.
   Live lief ein Swift-2D-Kreis-Resolver mit eigenen Konstanten
   (Radius 0,38/0,45, Step 0,5, Kopf 1,7, Slope 0,55) plus drei
   Spatial Grids + Ground-Cache.
2. **Jeder Akteur anders:** Spieler horizontal/Gravity/Ground in
   drei Pässen (kein Ceiling-Check, Histogramm-Fallback-Boden,
   erfundene Stage-Boxen kollidierten auch in der echten Stadt,
   Kapsel-Resolver lief zusätzlich ums fahrende Auto); Gegner
   teleportierte y auf die Ground-Query (4,5 m Drop instant,
   0,45 m/Frame Climb); Crowd-NPCs hatten keine Weltkollision
   (Lane-Anker + Steering durch Stände) und Render querte den
   Boden erneut (Mesh/Physik-Desync); Auto = drei sequenziell
   resolvte Kreise (Reihenfolge konnte Zentrum zurück in Wand
   drücken, kein Yaw-Sweep, Höhe ignoriert, Ground nur
   Zentrumspunkt); Traffic ohne Ground-Snap, dafür erfundener
   Player-Push; Kamera 0,35-m-Sampling nur gegen AABBs.
3. **Keine Rollen im C++-Modell:** Alle Shapes waren zugleich
   Wand und Boden — naives Verdrahten hätte Markisen/Baumkronen
   wieder zu Boden/Wand gemacht (der alte Ratchet-Bug).
4. **Variable Update-Frequenz:** Ein Schritt pro Render-Frame
   mit dt-Clamp 0,05 — Gravity/Easing/Collision frame-raten-
   abhängig, Hitch = ein großer Schritt.
5. **Tunneling-Deckel still:** C++-Substeps Cap 32, Swift Cap
   128 — darüber passierte die Bewegung einfach durch Geometrie.
6. **Deep-Inside-Teleport / versteckter Spawn:** Least-Overlap
   eines hohen Gebäudes ist die Kapselhöhe (Exit nach unten
   durch den Boden) — Spawn-Checks sahen tiefe Penetration
   nicht, Mover teleportierte ggf. Meter.

## Fix: eine Welt, ein Schritt, gleiche Körper

- `collision::World` (Collision.hpp/cpp): persistente Shape-
  Menge mit expliziten Rollen (`ShapeSolid`/`ShapeGround`),
  4-m-XZ-Grid-Broadphase + Overflow für Merge-Geo-Shells.
  Upload bei jedem Streaming-Rebuild aus der Original-
  Platzierung: Instanz-AABBs (48-B-Boxes), platzierte
  Geometrie-Dreiecke, originale `BLOCKING`/`COLLISION`-Proxies
  (solid, Treppen auch ground, nie gerendert). Rollenlose
  Shapes (Decal/Canopy-Klassifikation) fallen raus.
- Mover-Fixes: Wall-/Ground-Shapes getrennt; Step-up nur
  grounded; Grounded wird jeden Substep neu bewiesen (Ledge
  mit dy=0 blieb vorher grounded); Ceiling-Depetration auch
  bei Horizontalbewegung; Substeps ≤0,15 m, Budget 512,
  darüber `truncated` statt Tunneling; Deep-Inside (>2 m)
  teleportiert nie, Spawn-Check sieht es trotzdem
  (Horizontal-Exit, kein Exit durch den Boden); Dreieck-
  Crossing-Tiefe = Radius − Abstand statt konstant Radius.
- `physics::FixedStepper`: 60 Hz fest, Akkumulator, Hitch
  >0,1 s wird verworfen (Slow-Motion statt Riesenschritt).
  Swift `draw()` läuft 0..n `update(1/60)`; Input-Edges werden
  im ersten Substep konsumiert. Render = letzter Physik-State
  (60-Hz-Präsentation, kein Interpolations-Judder; Alpha für
  künftiges 120 Hz vorhanden, `interpolate()` host-getestet).
- `physics::stepCharacter`: Spieler/NPC/Gegner gleicher Körper
  (Wish-Velocity + Jump + Gravity + Kapsel in einem Schritt,
  Terminal-Velocity, kein Double-Jump, Landung/Ceiling-Flags).
  **Kein Fallback-Boden:** ohne residente Original-Ground-
  Shapes fällt Wei, die Streaming-Lücke bleibt sichtbar/OPEN.
- `physics::moveVehicle`: orientiertes Footprint (SAT in XZ),
  Rotations-Sweep (Eckenweg ≤0,1 m/Substep), Höhenintervall
  (Kerb ≤ Step, Barriere blockt, Rampe = Ground), Vier-Rad-
  Ground-Sampling mit Pitch/Roll. Footprint-Maße werden in
  Swift aus den Original-Mesh-Bounds gemessen; solange kein
  echtes Fahrzeug-Mesh resident ist, ist Fahrzeug-Collision
  OPEN/deaktiviert statt erfundenem Kasten.
- `physics::resolveCirclePair`: Akteur-gegen-Akteur einheitlich
  (Höhenintervall, Share, deterministisch bei Koinzidenz) —
  bereit für übersetzte Original-Reaktionen, selbst keine.
- Kamera: exakter Raycast (Slab + Möller-Trumbore) gegen
  Solid|Ground-Shapes statt Sampling.
- Traffic: Ground aus Original-Geometrie statt nur Lane-z.
  Erfundener Traffic→Player-Push entfernt (Reaktion OPEN).
- Alter Swift-Resolver/Grids/Ground-Cache gelöscht (~450
  Zeilen); Stage (vor Daten-Load) ist OPEN-Platzhalter-Domäne
  und kollidiert nicht mehr in der echten Stadt.

Koordinaten einheitlich Render-Space (+Y oben, Meter):
`render = (game.x−origin.x, game.z−origin.z, −(game.y−origin.y))`,
einmal beim Shape-Upload konvertiert; Crowd bleibt Game-Space
im C++-Sim und wird nach der Konvertierung depenetriert +
ground-gesnappt wie alle anderen.

## Inventar: alle Gamefiles, Physics/Collision

Gesamtbestand `~/workspace/sd-gamefiles/dropdrive`: 244 Dateien
(242 Spieldateien + `_manifest.json`/`_errors.json`), davon
9 BIG + 9 BIX, 3 PCK, 49 BIK, 154 CAB, 4 EXE + 6 DLL,
3 DAT + 2 BIN + 2 VDF + 1 MDMP. Alle 18.480 BIG-Einträge
dekodieren mit 0 Fehlern (Pipeline-Zensus 24.12.2026).
Statusbegriffe wie BUG-DATABASE §0 (FOUND/EXTRACTED/CONVERTED/
INTEGRATED/FUNCTIONAL/VERIFIED; VERIFIED = nur Burhans iPad,
letzter Befund 2.2.0 negativ — nichts hier ist VERIFIED).

| Quelle | Total | Inspected | Extracted | Converted | Integrated | Unsupported/OPEN |
|---|---:|---:|---:|---:|---:|---|
| Game.big Scenes/Instanzen (970 / 346.882, Instanz-Box 48 B) | 346.882 | alle (Zensus) | Platzierung+Boxen | AABB-Shapes mit Rollen | ja, Upload pro Rebuild | Rotierte Props = AABB-Näherung; Instanzen >90 m ohne AABB (Dreiecke <55 m decken nah) |
| Game.big platzierte Geo-/Prop-Dreiecke | 65.504 Meshes valide | Stichproben+Runtime | ja | Dreieck-Shapes <55 m, Cap 90k | ja | Cap-verdrängte Menge nicht gezählt; Rollen per Namens-Heuristik (OPEN, s.u.) |
| `BLOCKING`/`COLLISION`-Proxies | 428 Instanzen | ja | Dreiecke | solid (+Stair ground) | ja, nie gerendert | Nur wo platziert; kein Ersatz für MOPP |
| Havok MOPP `0xA0B2CC13` (`*_MergeMopp`, Destructables) | 102 Chunks / 34 Einträge | gezählt | **nein** | nein | nein | **OPEN:** Interna nicht dekodiert, nur Spezialgebiete, normale Cells haben kein MOPP |
| Parkour `0xC31501A5` | 82 / 33 Einträge | gezählt, 112-B-Records mit Weltpos. | nein | nein | nein | **OPEN:** kein Vault/Parkour-Verhalten |
| NavMesh `0xDD3C7B19` | 3 | gezählt | nein | nein | nein | **OPEN:** NPC-Navigation = RoadNetwork-Ped-Lanes |
| RoadNetwork `0x94132761` (Entry 569) | 841 Segm. / 4.893 Lanes | ja | Topologie 4.893/4.893 | Traffic/Crowd-Lanes | ja | Dichte/Ampeln (sec4/sec5) OPEN |
| Gameplay-Objekte `0xE7F23AEE` | 4.763 | BBox valide | nur BBox/Name | 13 Spawn-Sets (Daten) | nein (Physik) | Trigger-Volumen-Innenleben OPEN |
| Prop-Defs `0xE9F7EE09` | 1.477 / 33 | gezählt | nein | nein | nein | OPEN (Masse/Destructable-Semantik unbekannt) |
| Trigger/Regionen `0x3E50F7D5`/`0x43FF83A9` u.a. | je 1 | gezählt | nein | nein | nein | OPEN |
| Global.big Entry 421 Vehicle-Properties | 165 Sets | ja | Werte (Semantik aus Größenordnung) | 10 Klassen-Handling | ja (Bicycle-Modell) | 155 Sets ungenutzt; Feldnamen/Hash OPEN; Boost erfunden (BUG-014) |
| Vehicles.big Meshes | 81 Modelle / 1.223 Meshes | ja | Bounds | Footprint-Maße + Render | ja (1 fahrbares Modell) | MT01-Topologie OPEN; keine Original-Collision-Hulls gefunden |
| Characters/CharactersHD Skeletons | 2.827 Skeleton-Chunks | 61 Rigs im Detail | FK/Skinning | Wei/NPC-Körper | ja | Kein Ragdoll-/Physics-Asset dekodiert; Kapselmaße COMPAT/OPEN |
| Animation/AnimationNIS Havok-Clips | 9.024 + 1.540 | ja | Spline-Decoder | Loco/Combat/PED-Teilmenge | ja | Anim-Physik (Root-Motion/Kontakt) nicht als Physik übersetzt |
| HKShip.exe (Havok Physics/Anim/AI statisch gelinkt) | 1 | Metadaten/Imports | nein | nein | nein | Spezifikations-Orakel; kein Code übernommen, CEG |
| UI.big, SeekFreeBoot.big | 2.103 + 30 Einträge | ja | UI/Boot | — | — | Keine Physikdaten |
| 3 PCK (Wwise), 49 BIK, 154 CAB, DLLs, DAT/BIN/VDF/MDMP | 218 Dateien | inventarisiert | Audio/Video-Index | — | — | Keine Physikdaten; CAB/Redist wertlos für iPad |

Ehrlich: **MOPP/NavMesh/Parkour sind nur FOUND, nicht
dekodiert.** Collision ist eine Übersetzung aus Platzierung +
Geometrie + Proxies (COMPAT-Näherung an das Original), keine
Original-Physikdatenbank.

## OPEN / deaktiviert statt Eigenbau

- MOPP-Spezialgebiete, Parkour/Vault, NavMesh, Destructables,
  Ragdoll, Trigger-Volumen: deaktiviert/OPEN.
- Fahrzeug-/Ped-Reaktion, Crash-Schaden, Reifen-Physik jenseits
  des Bicycle-Modells: OPEN (kein Push, kein erfundener Schaden).
- Charakter-Parameter (Radius 0,38, Höhe 1,8, Gravity 16,
  Jump 6,2, Step 0,45, Slope cos 50°) und Fahrzeug-Step 0,25
  sind technische COMPAT-Werte, **keine dekodierten
  Originalwerte** — Feel, kein Inhalt. Original-Controller-
  Werte zu dekodieren ist OPEN.
- Rollen-Klassifikation per Name (Foliage/Sign/Lamp = nicht
  solid, Ground-Namen, Geo) ist Heuristik, nicht Original-
  Semantik: OPEN, kann einzelne Props falsch klassifizieren.
  `BLOCKING`/`COLLISION`-Namen selbst sind Originaldaten.
- Crowd-Dichte/-Verhalten, Traffic-Dichte/-Modellwahl:
  COMPAT/Frame-Budget (FINAL-RESET-WORLD), keine Originaldaten.
- Stage vor Daten-Load (Straße/Auto/Tür/Mission): OPEN-
  Platzhalter anderer Domänen, hier nur vermerkt.
- Pitch/Roll des Autos wird berechnet, aber noch nicht ins
  Render-Transform übernommen (nur Ground-Y wirkt) — OPEN.
- Kein Spatial-Grid-Update inkrementell: Welt wird bei jedem
  Streaming-Rebuild komplett neu hochgeladen (Kosten =
  Rebuild, nicht pro Frame).

## Verifikation

- Host: neue Suite `sdie_physics_tests` (32 Szenario-Checks:
  Fixed-Step-Ratenunabhängigkeit/Hitch, Rollen/Canopy, Jump/
  Ceiling/Ledge/Step-up, Tunneling dünn + 500 m truncated,
  Deep-Inside-Spawn, Rampe, Fahrzeug-OBB-Wand/Rotation/Kerb/
  Barriere/Vier-Rad-Ground, Akteur-Paare, Kamera-Raycast,
  C-Bridge). Alle Suiten + ASan/UBSan: siehe Bericht.
- Swift ist auf dem Host nicht kompilierbar (kein swiftc/
  Xcode): Verdrahtung ist Code-Audit, **nicht geräteverifiziert**.
  Burhan-Test nötig: Marktstraße laufen/sprinten, Stände/
  Storefronts sliden, Bordstein steppen, unter Markise
  springen (Ceiling), von Kante fallen, Auto gegen Wand/
  rotieren/Kerb, NPCs durch Stände?, Kamera in Wand orbiten,
  30-Hz-Drosselung/Hitch ohne Tunneling.
