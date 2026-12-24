# FINAL RESET — NPC / Crowd / Combat (Aufgabe B)

Stand 24.12.2026. Regeln (Burhan): Inhalt 100 % Original, nur
Übersetzer rein, eigene Sachen nicht rein. Fehlende
Originaldaten = deaktiviert/OPEN statt Eigenbau. Keine
Zufalls-Spawns, Zivilisten greifen nie an, Hostility nur per
Mission/Grund. Gamefiles privat, nichts davon im Repo.
Nicht gepusht.

## Inventar NPC-Bereich (alle Gamefiles)

Bestand gesamt: 244 Dateien (242 Spiel + `_manifest.json`/
`_errors.json`): 9 BIG + 9 BIX, 3 Wwise-PCK, 49 BIK, 154
DirectX-CABs (Installer, NPC-irrelevant), 4 EXE + 6 DLL,
3 DAT + 2 BIN + 2 VDF + 1 MDMP. Alle 9 Archive sind
eintragsweise dekodiert (15.480 Einträge, 0 Decode-Fehler,
Offline-Zensus 24.12.2026). Status-Taxonomie wie
`docs/BUG-DATABASE.md` §0 (VERIFIED = nur Burhans iPad;
letzter Geräte-Befund 2.2.0 Build 29, negativ).

| NPC-Teilbereich | Total (FOUND) | Inspected/Extracted | Converted | Integrated (Runtime) | Unsupported/OPEN |
|---|---|---|---|---|---|
| Charakter-Körper/Köpfe `Characters.big` | 3.969 Einträge; 119 AM_/AF_/AS_-Bodies, 2.827 Skeleton-Chunks, 61 Rigs (Entry 876) | alle Einträge dekodiert; Sets/Köpfe verifiziert | Katalog 28 Sets (Namen+Entry-Indizes) in `Crowd.cpp` | Körper/Kopf-Meshes + Skinning in Swift, sobald Crowd bevölkert (s. Dichte-OPEN) | 91 der 119 Sets nicht im Katalog; Kopf-Paarung Heuristik; `CharactersHD.big` (332 Einträge, HD-Köpfe/Texturen) nicht integriert |
| Animation `Animation.big` | 1.019 Einträge, 9.024 Havok-Clips (8.713 Namen) | Spline-Decoder exakt an Stichproben; PED_/THG_/STR_/LOC_-Clips identifiziert | HavokAnim + Clip-Namen je State | PED-Walk/Idle, LOC_Run (Flee), THG/STR/GRD (Combat) in Swift | Genutzte Clip-Menge nicht gezählt; Face-/Float-Tracks offen; Walk-Speed nicht aus Clip-Root ableitbar (In-Place-Cycles) = OPEN |
| NIS `AnimationNIS.big` | 433 Einträge, 1.540 Clips, 282 Marker, 156 LightRigs | Decoder exakt | 48 Szenen/12 Missionen als Daten | nur Wei+Winston-Ausschnitt | Kamera/Props/LightRig/weitere Akteure/Dialog-Sync offen (Story-Domäne) |
| Ped-Lanes `Game.big` Entry 569 RoadNetwork | 841 Segmente, 563 Kreuzungen, 4.893 Lanes; 70 Speed-0-Segmente = 140 Ped-Lanes (8,1 km) + Connectoren = 454 Ped-Lanes | Chunk offline an Burhans Dateien geparst (Probe unten) | RoadNetwork-Parser + gerichtete Crowd-Segmente | Nur originale Ped-Lanes, gerichtet; keine Lanes = keine NPCs | Successor-Topologie geht beim 12-m-Chopping verloren (Junction = Geometrie); Tail-Pathfinding-Graphen undekodiert |
| Crowd-Dichte/Verhalten (TrueCrowd) | **nicht gefunden**: kein Crowd-/Pedestrian-Datensatz in Namensinventaren; Segment-Felder +60/+64 beweisen keine Ped-Dichte (Probe unten) | +60/+64 an allen 841 Segmenten gemessen | — | **deaktiviert (Dichte 0)** statt erfunden | **OPEN**: echte Gates/Dichte/Verhalten in `Game.big`/`Global.big` suchen/dekodieren |
| Gameplay-Objekte `0xE7F23AEE` | 4.763 Chunks (Spawn/POI/Vendor/Audio) | nur BBox/Name; 13 `SP_M_*`-Spawn-Sets als Daten | Spawn-Set-Katalog | nicht verdrahtet | Innenleben (Trigger/Spawn-Posen) OPEN |
| Skookum `Global.big` | 711 Binaries, 1.425 Klassen, 49.537 Literale | Literal-Parser, 41/82 Missionen zugeordnet | Katalog/Bindings | 0 ausgeführt | Kein Interpreter; Mission-Spawn/Hostility-Grund kann noch nicht aus Skripten kommen = OPEN |
| PropertySets `Global.big` Entry 421 | vorhanden | nicht dekodiert | — | — | Waffen-/Kampf-/Reward-Werte OPEN; keine erfundenen Werte in Runtime |
| NavMesh/MOPP/Parkour | 3 / 102 / 82 Chunks | nur FOUND | AABB+Geo-Dreieck-Kollision (Technik) | Wei/Enemy-Kapsel; Crowd-Render jetzt auch push-out | Interna OPEN; NPC-Routing nur Lane-Netz |
| Lokalisierung Ambient `UI.big` | 419 Tabellen, 18.615 DE-Strings, 786 Ambient-Zeilen | exakt geparst | Key→String | HUD/Menü-Teilmenge | Ambient-NPC-Dialoge nicht verdrahtet |
| Audio NPC `SFX.pck`/`English(US).pck`/`F3ABACA0.pck` | 44.740 Streams, 1.376 Banks | Event→Media aufgelöst, 24 Event-Namen verifiziert | Wwise-Vorbis-Rekonstruktion | Cue-Teilmenge (Kampf/UI) | NPC-Voice/Ambient-System/3D OPEN |
| Traffic-Fahrer `Vehicles.big` | 1.118 Einträge, 81 Modelle | Handling-Tabelle dekodiert | Lane-Following | Autos ohne Fahrer | Fahrer/Ampeln (sec4/sec5) OPEN |
| Polizei/Vendoren/Dialoge | Icons/Texte vorhanden | — | — | — | komplett OPEN, nichts erfunden |
| BIK/EXE/CAB/DAT | 49 BIK, HKShip.exe (CEG), 154 CABs | inventarisiert | — | — | für NPC unsupported/irrelevant; EXE nur Spezifikations-Orakel |

## Konzentration/Dichte — Root Cause (an Originaldaten gemessen)

Probe an Burhans `Game.big` Entry 569 (nur Metadaten, Chunk
blieb lokal in `/tmp`):

- Night-Market-Spawn (1039,-240): im 55-m-Spawn-Ring liegt
  **ein** Ped-Korridor, Segment 431, zwei gegenläufige Lanes
  (247,5 m + 249,7 m, Abstand 1,5 m), davon **192 m**
  Lane-Länge im Ring. Nächste Ped-Lanes erst ab 62 m.
- Alte Runtime: Dichte 13/100 m × Market-Boost 3,8, und
  **jedes** Segment wurde als „Market" etikettiert →
  effektiv ~49 Peds/100 m → Ziel ~95, gedeckelt auf Cap 64,
  alle auf diesem einen Korridor (1 Ped pro 1,5 m Korridor),
  Render-Caps 20+12. Das ist die Konzentration.
- Segment-Felder +60/+64 sind **kein** Dichte-Beweis:
  Ped-Segmente +60 ∈ {0 (25×), 10 (25×), 30 (18×), 450 (2×)},
  +64 immer 0; Night Market liest 10/0. Eine Marktdichte
  wäre dort hoch, nicht minimal. Nicht zum Spawnen benutzt.
- Weitere Verstärker im Code: Ziel zählte Lane-Länge im
  vollen Kreis inkl. 16-m-No-Spawn-Zone (Inflation, Spawn
  konzentriert im Restring); Spawn-Gewicht ohne
  Belegungsstrafe; Junction-Score × Market-Boost (Funnel);
  Separation-Push wurde vom Anchor-Recompute jeden Frame
  gelöscht (Überlappung blieb); Segment-Fensterwechsel
  schickte die ganze Crowd in Rejoin (Konvergenz-Klumpen);
  doppelte Segmentstücke zählten Länge doppelt.

## Was jetzt im Code ist (Technik, kein erfundenes Verhalten)

- `Crowd`: Default-Dichte **0 = deaktiviert/OPEN** (Swift
  konfiguriert ebenfalls 0/Boost 1); Segment-Kind aus
  originaler Lane-Klasse (Sidewalk/Crossing statt Market);
  Breite 1,5 m = gemessener Gegenlane-Abstand am Night
  Market. Mechanik-Fixes, host-getestet mit expliziter
  Test-Dichte: Annulus-Zählung, Duplikat-Reject,
  Occupancy-Spread, Junction ohne Density-Funnel und ohne
  U-Turn, persistentes Separation-Offset + Follow-Speed,
  Separation in allen States, Segment-Remap statt
  Mass-Rejoin, Rejoin nicht ans Lane-Ende.
- `CombatAI`: Hostility-Gate `mayAggro` — nur
  missions-designierter Hostile **mit** Grund
  (Script/Objective) darf aggro werden; Zivilisten nie,
  auch nicht nach Treffer. Swift-`Enemy` trägt
  `designatedHostile`/`aggroReason` (Default aus), Aggro
  nur über die Bridge. Kein Mission-Spawn integriert →
  Kampf ehrlich unerreichbar (OPEN), keine Zufallsgegner.
- Swift-Verdrahtung: Traffic-Threats nächste 6 schnelle
  Autos statt beliebige 3; Crowd-Render-Kapsel wird aus
  Original-Geometrie gepusht (Collision wie Wei/Enemy);
  Enemy-Separation; Flee-Anim-Rate aus echter
  Bodengeschwindigkeit.

## Ehrlich offen / Blocker

1. **Crowd-Population deaktiviert**, bis originale
   TrueCrowd-Dichte/Gates dekodiert sind. Sichtbare Folge:
   keine Ambient-NPCs im nächsten Build. Das ist die
   Translator-Regel, keine Regression — Burhan/Integrator
   entscheidet, ob das so geliefert wird.
2. Verhalten (Panic-Radien, Walk-Speed, Pausen, Set-Wahl)
   bleibt unbewiesene Alt-Logik im Code, durch Dichte 0
   inert; vor Reaktivierung durch Originaldaten ersetzen
   oder streichen.
3. Junction-Routing nutzt Geometrie statt originaler
   Successor-Topologie (Lane-Identität geht beim Chopping
   verloren) — nächster Übersetzer-Schritt.
4. Kampf-Trigger/Spawn-Posen/Rewards brauchen Skookum-
   Interpreter oder Gameplay-Objekt-Innenleben.
5. Swift/Metal auf dem Host nicht kompilierbar; nichts hier
   ist geräte-verifiziert (VERIFIED bleibt 2.2.0 negativ).

## Dateien / Tests

- `engine/core/include/sdie/Crowd.hpp`, `src/Crowd.cpp`
- `engine/core/include/sdie/CombatAI.hpp`, `src/CombatAI.cpp`
- `apps/ipad/PlayableGameView.swift` (Crowd-/Enemy-Verdrahtung)
- `tests/unit/GameplayRepairTests.cpp` (neue NPC-Regressionen),
  `tests/unit/EngineCoreTests.cpp` (explizite Test-Dichte)
- Diese Datei. Nicht gepusht.
