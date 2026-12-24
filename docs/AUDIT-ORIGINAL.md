# Audit: Wie viel echtes Sleeping Dogs ist schon drin? (24.12.2026)

Nur Bericht, keine Codeänderung. Geprüft: Engine-Code in diesem Repo
(`apps/ipad/*.swift`, `engine/core/`), Burhans echte Dateien
(`~/workspace/sd-gamefiles/dropdrive/`, deutsche Steam-Version 2012,
242 Spieldateien, 6,4 GB) und die Offline-Reports in
`~/workspace/proactivity/sd-pipeline/` (`ALL-FILES-REPORT.md`,
`CELL-REPORT.md`, `ROAD-REPORT.md`, `NIS-LOC-REPORT.md`,
`ANIM-REPORT.md`, `AUDIO-REPORT.md`) plus `docs/STORY-MISSIONS.md`,
`docs/SKOOKUM-GAMESLICES.md`, `docs/CITY-DENSITY-2.3.md`,
`docs/REFERENCE-2.3.md`. Host-Tests beim Audit: 5/5 CTest-Suiten grün.
Geräte-verifiziert ist nur 2.2.0 (Burhans Test: Stadt fast leer, nur
Striche, Kamera nur im Stand frei); alles danach (2.3–2.7) ist
offline/host-geprüft, aber **nicht** auf dem iPad bestätigt.

Regel für diesen Bericht (Burhans Vorgabe): Inhalt muss 100 % Original
sein, Technik darf umgeschrieben werden. Jede Zeile unten ist ehrlich
eins von:

- **REUSE** — echte Originaldaten werden zur Laufzeit aus Burhans
  Dateien gelesen und verwendet (Mesh, Textur, Animation, Text, Audio).
- **COMPAT** — eigenes Clean-Room-System, das Originaldaten/-formate
  korrekt interpretiert (Parser, Streaming, Renderer, Physik-Näherung).
  Verhalten/Werte sind nur so original wie die dekodierten Daten.
- **REPLACE** — Platzhalter/Ersatz: erfundenes Verhalten, erfundene
  Werte oder prozedurale Grafik, wo das Original (noch) nicht
  ausgewertet wird. Muss ersetzt werden, darf nicht als Original
  verkauft werden.
- **FEHLT** — im Original vorhanden, in der App gar nicht vorhanden.

## Kurzfazit

Die **Datenlage ist fast vollständig verstanden**, die **Spiellogik ist
es nicht**. Alle 9 BIG/BIX-Archive (15.480 Einträge) dekodieren mit
0 Fehlern; Weltplatzierung (970 Scenes, 346.882 Instanzen),
RoadNetwork (841 Segmente, 563 Kreuzungen, 4.893 Lanes), deutsche
Lokalisierung (419 Tabellen, 18.615 Strings), Havok-Animationen
(9.024 Clips + 1.540 NIS-Clips), Missionskatalog (82 Definitionen,
Dependency-Graph, Objective-Listen) und Wwise-Audio-Index sind aus den
echten Dateien belegt. Was der Spieler davon **sieht**, ist aber noch
ein Slice: eine gestreamte Stadtumgebung um den Night Market, eine
erfundene 4-Ziel-Kette statt der echten ersten Mission, 3 immer
spawnende Schläger, Crowd ohne Originalverhalten und ein nativ
nachgebautes HUD. Der größte ehrliche Satz: **Die Engine liest echtes
Sleeping Dogs; sie spielt es noch nicht.**

| System | REUSE | COMPAT | REPLACE / FEHLT |
|---|---|---|---|
| Story/Missionen | Katalog, Reihenfolge, Objective-Keys, NIS-Clips, DE-Texte als Daten | StoryMissions/Skookum-Katalog in C++ | **Spielbare Kette erfunden** (4 Ziele, Radien, Rewards); 12 Missionen nicht verdrahtet; kein Save |
| Scripts (Skookum) | 711 Binaries, 49.537 String-Literale | Literal-Parser, Missionsbindung | **Kein Bytecode-Interpreter**; Opcodes, Entry 97, Symbol-Hash offen |
| Welt | Platzierung, Meshes, Texturen, Minimap-Tiles, RoadNetwork | Streaming, Instancing, AABB-Kollision | Prozeduraler Boden/Stage-Fallback, erfundene Beleuchtung, Caps statt voller Dichte; MOPP/NavMesh/Parkour/Lightprobes ungenutzt |
| HUD | UI-Texturen, DE-Strings | SwiftUI-Nachbau des Layouts | Kein GFx-Renderer; Face/Health-Werte erfunden; Waffe/Heat/XP fehlen |
| Minimap | MMAP_CHIP-Tiles, Ring/Meter-Texturen, gefittete Transform | Stitching, Objective-Blip | Kein GPS-Routing, keine Blips (Polizei/POI), Nord fest, Spieler-Pfeil = SF Symbol |
| NPC AI | Körper/Köpfe (119 Sets), PED-/THG-Clips | Crowd-Logik, Combat-State-Machine (clean-room) | Verhalten, Dichte, Timings, Schaden erfunden; keine Polizei, keine Vendoren/Dialoge, Traffic ohne Fahrer |
| Audio | Wwise-PCK/WEM, Event→Media via HIRC | Clean-Room-Vorbis-Rekonstruktion + stb_vorbis | Cue-Auswahl/-Timing Engine-Design; NIS-Dialog nicht synchron; Musik-/Ambient-System fehlt |
| Video (BIK) | 49 Dateien inventarisiert | — | **FEHLT komplett** (kein Decoder), Menü-Loops durch Standbilder ersetzt |

## 1. Story / Missionen

### REUSE (belegt aus den echten Dateien)

- **Missionskatalog komplett**: Metagame-XML in `Global.big` Entry 406
  (283 Chunks): 107 Mission-Definitionen, 99 Objective-Listen,
  Dependency-Hauptgraph (666 Items). Alle **82 `<mission>`-Definitionen**
  stehen als Daten in `engine/core/src/SkookumGameslice.cpp`
  (`missionDefinitions()`), inkl. Kind-Gameslices in Spielreihenfolge
  und Prerequisites. Die Kette M_STARTER → M_WTHK → M_GU → M_VE → … →
  M_BSL ist damit belegt, nicht erschlossen.
- **Zwölf Story-Missionen** (Vendor Extortion bis Meet the New Boss) in
  `engine/core/src/StoryMissions.cpp` mit korrigierter Reihenfolge
  (Amanda nach Popstar 2, Mrs. Chu/New Boss erst nach der Hochzeit),
  echten Objective-Keys gegen die DE-Strings verifiziert (mehrere
  falsche Keys im Audit vom 24.12. korrigiert), 48 NIS-Szenen mit
  Entry/Dauer/Clipnamen gegen `AnimationNIS.big` geprüft.
- **Objective-Listen vollständig** in den Bindings
  (`missionBindings()`): z. B. M_VE 23, C_PS 56, C_R 39 Objectives in
  XML-Reihenfolge mit `$MISSION_*`-Caption-Keys.
- **NIS-Animationen echt**: Havok-Spline-Decoder (multi-block,
  256 Frames/Block) spielt `NIS_VENDOR_EXTORTION_INTRO_WEI` (110 s) und
  den Winston-Clip auf echten Körpern; deutsche Untertitel kommen per
  Key aus `UI.big`.
- **Spawn-Sets**: 13 `SP_M_*`-Gameplay-Chunks (Entry 4180) mit Namen +
  Welt-BBox als Daten (`missionSpawnSets()`).

### REPLACE (Platzhalter — ehrlich)

- **Die spielbare Mission ist erfunden.** `PlayableGameView.swift`
  (`missionTargets`, ca. Zeile 3809) verdrahtet die C++-Storydaten
  **gar nicht**: vier hartcodierte Ziele an erfundenen
  Render-Koordinaten, zwei echte DE-Zeilen („Gehen Sie zum ersten
  Händler“, „Schutzgeld des Metzgers eintreiben“) plus zwei erfundene
  Texte („Hol die Lockbox“, „Zurück zum Marktstand“ — Lockbox gehört
  nicht zu Vendor Extortion), Radius 2,4 m, Rewards HK$ 500/300/800/1000
  und Face +0,2 pro Ziel — alles erfunden. Danach: „Freies Hong Kong“.
  Die zwölf Missionen, ihre Objectives, Prerequisites und NIS-Szenen
  sind im Spiel **nicht erreichbar**.
- **Script-Steps in StoryMissions** sind als Platzhalter markiert
  (`kRewardsArePlaceholders = true`): Radien, Defeat-Zielanzahlen,
  Marker-Positionen (NIS-Marker-Zentren wiederverwendet, keine echten
  Trigger), Rewards (Cash/Triad/Cop/Face-XP). Echte Werte stehen
  vermutlich in den PropertySets (`Global.big` Entry 421) und den
  Gameplay-Objekten (`0xE7F23AEE`, 4.763 Chunks) — Schema/Innenleben
  nicht dekodiert.
- **Objectives im Code sind eine Teilmenge** (3–10 statt 10–56 pro
  Mission), Reihenfolge folgt Spiel-Logik der Teilmenge, nicht immer
  der XML.
- **NIS-Wiedergabe ist ein Ausschnitt**: nur Wei + Winston, an
  erfundener Position neben dem Spieler (`player + (1.6, 0, -1.2)`),
  keine Kamera (Kamera-Clip wird extrahiert, aber nicht abgespielt),
  keine weiteren Akteure (Jackie, Dogeyes, Conroy, Vincent, Duke,
  Thugs stehen im Entry), keine Props, kein LightRig
  (`0x1418DD74` undekodiert), keine Face-/Float-Tracks, kein
  synchroner Dialog-Audio, Untertitel-Timing erfunden (Wechsel bei
  35 s/70 s, nur 3 Zeilen). Start per Story-Button statt aus dem
  Missionsfluss; kein Intro-Cluster (GAME_INTRO_OPENING → ARRESTED →
  INTRO2/3) davor.
- **Kein Save/Checkpoint/Fail-State**: Fortschritt, Geld, Face und
  Gesundheit leben nur im RAM (`PlayableInputModel`); App-Neustart =
  Anfang. Kein Missions-Fail, kein Neustart am Checkpoint, keine
  Replay-/Complete-Screens mit echten Rewards.

### FEHLT

- Alle Missionen außerhalb der zwölf (M_GU, M_SU, M_MB, M_CK1–3, M_SS,
  M_TG, Hospital Shootout, Finale M_BSL …) als spielbare Inhalte;
  Popstar/Hotshot als verschachtelte Leads mit Teil-Abschlüssen.
- Nebeninhalte komplett: Favors, Races, Fight Clubs, Karaoke,
  Minigames, Lockboxen, Health Shrines, Jade-Statuen, Kamera-Hacking,
  Vendoren/Shops/Wardrobe, Upgrades (Pause-Menü zeigt nur den echten
  Erklärungstext), Social Hub, DLC-Inhalte.

## 2. Scripts (Skookum)

### REUSE / COMPAT

- Container-Format verifiziert: **711 demand-geladene Skookum-Binaries**
  in `Global.big` (4,31 MB, 1.425 Klassen), String-Literal-Format
  `0x04 <u16> 0x04 <u32 Länge> <Bytes>`; 49.537 Literale gescannt
  (299 `$MISSION_*`-Keys, 218 NIS-Pfade, Spawn-Namen, FAIL/WARN-Keys).
- `parseGamesliceBinary()` (bounds-geprüft) + Zuordnung Mission →
  Binary für **41 von 82** Definitionen über Literal-Treffer.
- Fail-Bedingungen existieren nachweislich in den Skripten
  (FAIL/WARN-Keys referenziert) — ihre Trigger-Semantik ist offen.

### REPLACE / FEHLT

- **Es gibt keinen Interpreter.** Expression-Tree-Opcodes
  (Invocation/Branch/Wait/Spawn), Routinen-Header und
  Symbol-Hashes sind nicht dekodiert; die Hash-Funktion ist trotz
  CRC32/FNV/DJB/Jenkins/Murmur/xxHash-Versuchen unbekannt. Entry 97
  (1,08 MB, Haupt-Klassenhierarchie/`Classes.skoo-bin`-Äquivalent)
  ist unparst. Konsequenz: Objective-Aktivierung, NIS-Timing,
  Spawn-Posen, Fail-Timer und Rewards können heute **nicht** aus den
  Skripten kommen — jede Missionslogik in der App ist notwendigerweise
  Engine-Erfindung, bis das gelöst ist. Das ist die größte offene
  Baustelle für „ganzes Spiel“.
- `HKShip.exe` ist Steam-CEG-instrumentiert; Static Recompilation ist
  keine Abkürzung (`docs/STATIC-RECOMPILATION.md`). Die EXE bleibt
  Spezifikations-Orakel. SDmodding/TheoryEngine/SDK: nur
  Architektur-Referenz, kein Code kopiert (keine Lizenz, DE/64-bit
  statt 2012/32-bit) — korrekt so, siehe `docs/REFERENCE-2.3.md`.

## 3. Welt

### REUSE

- **Echte Platzierung**: Scene-Chunks `0x7480E00B`, 970 Scenes /
  463 Namen / **346.882 Instanzen** mit echten Matrizen (323.198 mit
  echter Rotation/Skalierung), Modell-Refs lösen über globalen
  ID→Entry-Index auf (nur 317/54.014 ungelöst). Koordinaten, BBoxen
  und der Night-Market-Spawn (1039, −240, Boden z≈16,1) sind an den
  Daten verifiziert.
- **Echte Meshes/Texturen**: Perm/Temp-Paarung, DXT-Diffuse
  (`0xDCE06689`) + Normal (`0xADBE1A5A`, DXT5nm), CELL-Geo
  (Stride-8-Position ×1/64 m), Wei/NPC-/Fahrzeug-Meshes aus
  Characters/Vehicles. Offline-Simulation der 2.3-Policy:
  6.700–8.000 Instanzen, ~1,7 Mio. Tris, >99,9 % texturiert pro
  Stadtteil-Ring (Night Market/Central/Ferry Terminal/Aberdeen).
- **Echtes Straßennetz**: RoadNetwork (Entry 569) vollständig
  traversierbar — Lanes als kubische Bezier-Splines, Linksverkehr,
  Speed-Limits (30–80 km/h), gerichtete Lane-Topologie
  (sec0 w13/w16), Dichte-Felder, Ampel-Kandidaten (sec4/sec5,
  271er-Traffic-Subset). Traffic fährt diese Lanes.
- **Sechs District-Spawns** + Streaming der ganzen Stadt über den
  Katalog (28 Scenes / 70k Instanzen aktiv, Prefetch 470 m, 280
  residente Entries) — die Stadt ist prinzipiell komplett
  durchquerbar, nicht nur der Night Market.

### COMPAT (eigene Technik, ehrliche Näherung)

- Renderer (Metal, Instancing, Sektor-Culling, Distanz-Ringe,
  Schatten, Normal-Mapping, ACES-Tonemapping, Fog) ist eigene
  Technik — das ist erlaubt, aber der **Look ist nicht der
  Original-Look**: 371 DXBC-Shader in `Global.big` werden nicht
  ausgewertet, Material-Slots jenseits Diffuse/Normal (Specular,
  Emissive, Env, Alpha-Modi) sind nicht inventarisiert, Tageslicht/
  Ambient kommen nicht aus den Cell-Umgebungs-Chunks
  (`0x7480E00F`/`0x89A7BDF7`, 656×) oder Lichtprobes
  (`0xAEDF1081`, 224.986 Records) — beides liegt ungenutzt in den
  Daten. Neon/Stage-Licht ist gesetzt, nicht original.
- **Kollision ist eine Näherung**: Kapsel gegen transformierte
  Instanz-AABBs + Bodenhöhe aus Geo-Dreiecken. Das Original nutzt
  Havok-MOPP (`0xA0B2CC13`, nur 102 Spezial-Chunks), Parkour-Records
  (`0xC31501A5`, 82) und NavMesh (`0xDD3C7B19`, nur 3) — nichts davon
  wird gelesen. Folge: Wände/Props kollidieren als Boxen, kein
  echtes Vault/Parkour-Verhalten, keine Destructables.
- Fahrzeugphysik: eigenes Bicycle-Modell; Handling-Tabelle pro Klasse
  aus `Global.big` dekodiert (2.5), aber Fahrgefühl, Drift, Ram/Shunt,
  Action-Hijack sind Engine-Design, keine Originalwerte.

### REPLACE (Platzhalter)

- **Prozedurale Texturen** (`makeProceduralTexture`: Asphalt, Brick,
  Plaster, Concrete, Tile, Wood, Paint …) füllen jede Oberfläche ohne
  gemapptes Diffuse; **prozeduraler Sicherheitsboden** (220×220 m
  Asphalt-Platte unter Wei) verdeckt Streaming-Löcher. Beides ist
  genau die „leere Fläche“, die Burhan in 2.2 kritisiert hat — jetzt
  besser getarnt, aber nicht Original.
- **Stage-Fallback ohne Scene**: Ist keine Scene aktiv, steht eine
  komplett erfundene Straße (Boxen-Gebäude, Neonpfähle, Lichterketten,
  Tür, Zielsäule) mit echten Texturen auf erfundener Geometrie.
  Darf nie das Hauptbild sein.
- **Caps statt Dichte**: 384 Texturen/Entry, Instanz-/Tri-Budgets und
  Distanz-Ringe bedeuten: Die Stadt ist eine Auswahl aus den
  346.882 Instanzen, nicht die volle Originaldichte. `__NIGHT`/
  `__FESTIVAL`-Varianten werden verworfen statt wie im Original
  zeit-/eventabhängig getauscht; Tag/Nacht ist ein Schalter, kein
  Original-Tageszyklus mit Cell-Lichtdaten.
- Innenräume (Safehouse, Club Bam Bam, Tempel, Krankenhaus …) sind
  nicht als betretbare Original-Interiors verdrahtet; die
  „interaktive Tür“ ist Stage-Geometrie.
- Wetter, Wasser/Hafen-Verhalten, zerstörbare Props, geparkte Autos
  aus der Platzierung: fehlen bzw. sind nicht ausgewertet.

## 4. HUD / Menüs

### REUSE

- Echte UI-Texturen aus `UI.big` (2.458 Texturen): `SD_LOGO`,
  `LOADING_BACKGROUND_01`, `BACKING_9SLICE_*`, `HUD_METER*`,
  `HUD_REGION_*`, `ICON_PAUSE_*`, `ICON_GLOBAL_MONEY`,
  `ICON_HUD_OBJECTIVEARROW`, Region-Plates. Menü-/HUD-Texte per Key
  aus den DE-Tabellen (`german_Front-End` u. a.), Fallbacks sind die
  exakten Originalstrings.
- Layout-Semantik wie im Original: Objective oben links, Geld oben
  rechts, Minimap unten links mit Health-Bogen links / Face-Bogen
  rechts.

### COMPAT / REPLACE

- **Kein GFx/Scaleform-Renderer**: Die 88 GFx-Movies (`0x442A39D9`,
  Hud/MainMenu/PauseMenu/WorldMap/Upgrades/Wardrobe/Minigames …)
  werden nicht ausgeführt; Loading/Main/Pause/HUD sind SwiftUI-
  Nachbauten mit echten Texturen. Positionen, Größen, Animationen
  (9-Slice-Slots, Übergänge) sind Augenmaß, nicht aus den Movies
  gelesen. Fonts (Proxima Nova, DINCondensed) werden nicht verwendet
  — Systemschrift statt Originalschrift.
- **Werte sind erfunden**: Face startet bei 0,25 und füllt sich um
  erfundene Beträge (KO +0,25, Ziel +0,2); Geld aus erfundenen
  Rewards; Health 100 mit Engine-Schaden. Keine Triad-/Cop-XP,
  keine Level, keine Face-Buffs (Regen/Damage), kein Heat/Polizei-
  Meter, keine Waffe/Munition oben rechts, kein Objective-
  Distanzmarker in der 3D-Welt wie im Original (stattdessen
  Meter-Text + Minimap-Blip).
- Erfundene HUD-Texte: „JETZT BLOCK = KONTER!“, Gegner-HP-Zeile
  („… HP“), Info-/Subtitle-Boxen als SwiftUI-Karten, Debug-HUD.
  Adaptive Touch-HUD (2.7) ist eine Touch-Anpassung — legitim, aber
  kein Original; FIRE/Ziel-Layouts sind eigenes Design.
- Pause-Menü: Upgrades-Panel zeigt nur Erklärungstext; Karte,
  Statistiken, Optionen sind Nachbau ohne Originaldaten (keine
  echten Stats, keine Einstellungen mit Wirkung aufs Spiel).

## 5. Minimap / Karte

### REUSE

- Echte `MMAP_CHIP_*_WORLDMAP`-Tiles, Transform offline per
  Template-Matching gefittet (px = 0,66252·x + 1536,11,
  py = 1503,41 − 0,66267·y; 1 Map-Px = 1,509 m, Residuum < 0,01 px),
  3×3-Stitching um Wei, Original-Ring- und Meter-Texturen,
  Objective-Marker-Icon, Nord-Icon. Die 633 `UIMinimapTile`-Chunks
  (`0x9F34FF46`) mit exakten Weltpunkten sind bekannt, werden aber
  nur indirekt (Fit) genutzt.

### REPLACE / FEHLT

- Tiles werden aufgehellt (Brightness +0,28, Contrast 1,15) — lesbar,
  aber nicht Originalfarbe. Fenster 386 m, Nord fest oben, Karte
  rotiert nicht mit; Spieler-Pfeil ist ein SF Symbol
  (`location.north.fill`), kein Original-Icon.
- **Nur ein Blip** (Objective, an den Ring geklemmt). Fehlen: GPS-
  Route auf der Minimap (RoadNetwork-Tail-Graphen mit Kosten sind
  identifiziert, nicht dekodiert), Farb-Blips (grün Story, blau
  Cases, orange Races, gelb Favors), Polizei-Erkennungskreise/Heat,
  POI-/Vendor-/Safehouse-Marker, Gegner-Blips im Kampf.
- Große Karte („KARTE“) ist ein erfundenes 1,16-km-Fenster ohne
  Legende, Marker, Wegpunkt-Setzen oder Schnellreise — das Original
  hat eine WorldMap-GFx mit all dem.

## 6. NPC AI / Crowd / Kampf / Traffic

### REUSE

- **Aussehen echt**: 119 AM_/AF_/AS_-Körper-Sets + Kopf-Pool aus
  `Characters.big` katalogisiert (Namen + Entry-Indizes), PED-Havok-
  Clips für Laufen/Idle/Fliehen, THG-/STR-/GRD-Clips für Kampf,
  rotes Telegraph-Aufblitzen als Konter-Signal wie im Original.
- Traffic fährt echte Lanes mit echten Speed-Limits und
  Linksverkehr; Fahrzeug-Meshes sind echt (81 Modelle in
  `Vehicles.big`, MT01-Topologie teilweise offen).

### COMPAT / REPLACE (Verhalten ist erfunden)

- **Crowd ist Clean-Room-Erfindung** (`Crowd.cpp`, „TrueCrowd-Style“):
  Segmente werden aus Markt-Loop + Straßenrändern abgeleitet (keine
  Original-Pedestrian-Gates/-Datenbank aus `Game.big`/`Global.big`
  gelesen), Dichte 11–13/100 m, Cap 64 Peds, Spawn-Ring, Panik-Radien,
  Rechtsverkehr-Offset auf Gehwegen, Pausen/Seitwärtsschritte — alles
  plausibles Engine-Design, keine Originalwerte. Rendering-Caps
  (nah ≤ 30 m voll, FPS-abhängig 9/0) dünnen die Menge weiter aus.
  Legacy-Fallback: 4 NPCs auf erfundener Schleife.
- **Kampf-AI ist eine erfundene State-Machine** (`CombatAI.cpp`:
  Approach/Circle/Telegraph/Strike/Recover/HitStun/KO) mit erfundenen
  Timings und Schaden (Combo-Werte, Konter 22, Gegner-Treffer 9,
  Aggro 11 m, ~1 Angreifer gleichzeitig als Näherung ans Original).
  **Spawn ist erfunden**: Sobald eine Scene aktiv ist, stehen immer
  3 Schläger an festen Offsets um Wei — keine Missions-Spawns
  (`SP_M_*` ungenutzt), keine Wellen, keine Waffen/Grapple-Umgebung,
  kein Face-/Triad-Scoring. Sieg gibt erfundene HK$ 1000.
- **Keine Polizei**: kein Heat-System, keine Verfolgung, keine
  Festnahme — obwohl Icons/Texte dafür in `UI.big` liegen und
  Missionen („escape the cops“) es verlangen.
- **Keine Interaktion**: Vendoren verkaufen nichts, NPCs sprechen
  nicht (786 Ambient-Zeilen in `german_AudioAmbient` ungenutzt),
  keine Favors, kein Anrempel-/Dialog-System, Traffic-Autos haben
  keine Fahrer und kein Ausweich-/Hup-/Ampelverhalten (sec4/sec5
  ungenutzt), keine geparkten Autos zum Stehlen außer dem einen
  fahrbaren Wagen.

## 7. Audio / Video (kurz, weil Roadmap-relevant)

- **Audio REUSE/COMPAT**: PCK-Index (SFX 656 Banks + 1.676 Streams,
  English(US) 40.510 Voice-Streams, F3ABACA0 Add-on), HIRC-Event →
  Container → Media in C++ aufgelöst, Wwise-Vorbis clean-room
  rekonstruiert und per stb_vorbis dekodiert, Cue-Katalog mit echten
  Event-Namen, Motor-Loop pro Fahrzeugklasse. **REPLACE**: Welche
  Cues wann spielen (Schritte, Schläge, UI) ist Engine-Auswahl;
  kein Musik-/Radio-/Ambient-System des Originals, keine
  NIS-Dialog-Synchronisation, keine 3D-Positionierung/RTPC wie im
  Original, feste Media-ID-Sounds als Demo-Fallback.
- **Video FEHLT**: 49 BIK-Dateien (Menü-Loops, NIS-Titelkarten,
  Torture, Photocamera, Intro) ohne Decoder; kein offener
  iOS-Bink-Decoder ohne Lizenz. Niedrige Priorität, aber
  `fe_main_menu_loop`/`sleepingdogstitle` fehlen sichtbar im Menü.

## 8. Reuse / Compat / Replace — die eine Tabelle

| Bereich | REUSE (Originaldaten) | COMPAT (eigene Technik) | REPLACE (Platzhalter, muss weg) |
|---|---|---|---|
| Archive | BIG/BIX, QCMP, Perm/Temp | Parser, Katalog, Streaming | — |
| Welt | Scene-Platzierung, Meshes, Diffuse/Normal, RoadNetwork | Metal-Renderer, Instancing, AABB-Kollision | Prozedural-Texturen, Sicherheitsboden, Stage-Straße, erfundenes Licht/Fog |
| Charaktere | Wei/NPC/Fahrzeug-Meshes, Skeletons, Havok-Clips | Skinning, Clip-Blending | Prozedurales Walk/Punch als Fallback, Kopf-/Set-Paarung per Heuristik |
| Story | 82 Definitionen, Graph, Objectives, NIS-Clips, DE-Texte | Katalog/Bindings als Daten | 4-Ziel-Kette, Radien, Rewards, Untertitel-Timing, NIS-Ausschnitt |
| Scripts | 711 Binaries, Literale, FAIL-Keys | Literal-Parser | Kein Interpreter — Logik erfunden |
| HUD/Menü | UI-Texturen, DE-Strings | SwiftUI-Nachbau | GFx nicht ausgeführt, Werte/Texte erfunden, Systemschrift |
| Minimap | MMAP-Tiles, Transform, Ring/Meter | Stitching, Blip-Clamp | Aufhellung, SF-Symbol-Pfeil, kein GPS/Blips |
| NPC/Kampf | Körper/Köpfe, PED/THG-Clips | Crowd-/Combat-Logik | Dichte, Segmente, Timings, Schaden, 3-Schläger-Spawn |
| Traffic | Lanes, Speed-Limits, Linksverkehr, Auto-Meshes | Lane-Following, Bicycle-Physik | Spawn-Logik, ein Modell für alle, keine Fahrer/Ampeln |
| Audio | PCK/WEM, HIRC-Events | Vorbis-Rekonstruktion, Cue-Katalog | Cue-Timing, kein Musik/Ambient/3D |
| Video/Save | BIK inventarisiert | — | Kein BIK-Decoder, kein Savegame |

## 9. Roadmap (Reihenfolge = sichtbarer Fortschritt zuerst)

### Phase A — Ehrlich spielbare erste Mission (größter Sprung)

1. **StoryMissions in Swift verdrahten**: 4-Ziel-Kette löschen,
   Vendor Extortion aus den echten Daten spielen (Objectives in
   XML-Reihenfolge, DE-Captions per Key, Marker aus `SP_M_VE_1/2`-
   BBoxen statt erfundener Koordinaten). Rewards bleiben markierte
   Platzhalter, bis Entry 421 dekodiert ist — aber sichtbar als
   solche, nicht als Original.
2. **NIS vollständig**: alle Akteure des Vendor-Intro-Entries,
   Kamera-Clip als Kamera, Spawn-Transform aus Marker/Szene,
   Untertitel aus `german_NIS` mit Cue-Positionen der Voice-WEMs
   (cue/LIST-Labels) statt 35/70-s-Raten; Dialog-Audio aus
   English(US).pck synchron dazu.
3. **Intro-Kette davor**: GAME_INTRO_OPENING → NAZ_ARRESTED → ARREST
   → ARRESTED_INTRO → INTRO2/3 als abspielbare Sequenz (Clips und
   Marker sind inventarisiert), überspringbar.
4. **Savegame v1**: Missionsfortschritt (Mask-Bits existieren im
   Design), Geld, Position, Face/Health persistent; Checkpoint =
   Missionsstart. Ohne Save ist jede weitere Mission sinnlos.

### Phase B — Welt ohne Platzhalter-Boden

5. **Geräte-Verifikation 2.3–2.7** (dichte Stadt, Kamera beim
   Laufen, Crowd, HUD) — erst dann Caps ehrlich bewerten; Ziel:
   prozeduraler Boden und Stage-Straße nur noch als Notfall-Log,
   nie sichtbar. Diffuse-Abdeckung messen (globaler ID-Index +
   Lazy-Decode), Material-Slot-Inventar (Emissive/Specular/Alpha)
   und Shader in dieser Reihenfolge.
6. **Original-Licht**: Cell-Umgebung (`0x7480E00F`/`0x89A7BDF7`) für
   Sonne/Tageszeit, Lichtprobes (`0xAEDF1081`) für Ambient;
   `__NIGHT`-Varianten zeitabhängig tauschen statt verwerfen.
7. **Kollision/Parkour**: MOPP-Spezialgebiete und Parkour-Records
   auswerten, wo vorhanden; AABB bleibt Fallback, wird aber als
   solcher geloggt.

### Phase C — Systeme, die Missionen brauchen

8. **Gameplay-Objekte `0xE7F23AEE` dekodieren** (Trigger-Volumen,
   POI/Vendor/Audio, Spawn-Punkt-Records): ersetzt erfundene Radien
   und Marker durch echte; Vendoren/Shops werden interaktiv.
9. **Polizei/Heat** als System (Erkennungskreise auf Minimap,
   Verfolgung über RoadNetwork, Festnahme/Fail) — Voraussetzung für
   NMC, New Boss und freies Spiel.
10. **Rewards-PropertySets (Entry 421)** + Triad/Cop/Face-XP und
    Upgrades mit echten Werten; HUD zeigt echte Level statt
    erfundener Prozentwerte.
11. **Minimap komplett**: GPS-Route (Tail-Graphen dekodieren),
    Farb-Blips, POI-Marker, WorldMap mit Wegpunkt; Aufhellung durch
    Original-Look ersetzen, sobald Tiles korrekt gerendert werden.

### Phase D — Der lange Weg zum ganzen Spiel

12. **Skookum-Interpreter**: Opcodes + Symbol-Hash + Entry 97. Das
    ist der Engpass für alle 82 Missionen; bis dahin jede Mission
    einzeln aus XML/Objectives/NIS/Spawns nachbauen und ehrlich als
    Nachbau markieren. Reihenfolge nach Dependency-Graph:
    M_GU/M_SU/M_MB ergänzen, dann Akt 1 komplett, Popstar/Hotshot als
    verschachtelte Leads, Akt 2/3 bis M_BSL.
13. **Nebeninhalte** in Original-Reihenfolge der Freischaltung:
    Favors, Races (RoadNetwork-Routen), Fight Clubs, Karaoke/
    Minigames (GFx-Screens nativ nachbauen), Lockboxen/Shrines/
    Statuen aus Gameplay-Objekten, Wardrobe/Shops, Safehouse.
14. **GFx-Entscheidung**: Entweder eigener CFX-Renderer für die
    88 Movies (Layout/Animation dann echt) oder SwiftUI-Nachbau
    systematisch gegen Movie-Symbolnamen vermessen — aber nicht
    weiter Augenmaß als Original verkaufen. Fonts aus `UI.big`
    laden.
15. **Audio komplett**: Musik/Radio/Ambient-Zonen aus HIRC/RTPC,
    3D-Positionierung, NIS-Dialog für alle Szenen; **BIK** zuletzt
    (Clean-Room-Decoder oder bewusster Verzicht mit Standbild).
16. **Crowd/Traffic originalnäher**: Pedestrian-Daten aus
    `Game.big`/`Global.big` suchen statt Segmente erfinden;
    Ampeln (sec4/sec5), Fahrer in Traffic-Autos, Fahrzeugvielfalt
    (MT01-Topologie lösen), geparkte Autos aus Platzierung.

## 10. Was nicht behauptet werden darf

- Nicht „die Story ist drin“ — drin ist der **Katalog**; spielbar ist
  eine erfundene Kette mit zwei echten Zeilen.
- Nicht „die ganze Stadt“ — gestreamt wird eine budgetierte Auswahl
  der echten Platzierung, mit prozeduralem Boden als Netz.
- Nicht „Original-HUD/Minimap“ — echte Texturen und Tiles in einem
  SwiftUI-Nachbau mit erfundenen Werten.
- Nicht „NPCs wie im Original“ — echte Körper und Clips, erfundenes
  Verhalten.
- Erst Burhans iPad-Test macht aus Offline-Zahlen einen sichtbaren
  Fortschritt; 2.2 hat gezeigt, dass Simulation und Gerät
  auseinanderfallen können.

## 11. NO-FAKE-Inventar (Ergänzung 24.12.2026, ca. 19:11 Uhr Europe/Berlin)

Nur Bericht, keine Codeänderung, **nicht gepusht**. Geprüft wurden der
vorliegende Bericht, `docs/MILESTONE-24/25/26.md`,
`docs/SKOOKUM-GAMESLICES.md`, `docs/TEXTURES-VEHICLE-TEIL-A.md`,
`docs/GRAPHICS-2.5-C.md`, die Offline-Reports in
`~/workspace/proactivity/sd-pipeline/`, der lokale Code-Stand
(letzte Quelldateien 24.12.2026 18:41 Uhr Europe/Berlin), ein frischer
Host-Testlauf und die lokale IPA
`SleepingDogsIPadEngine-2.7.0-unsigned.ipa` (siehe §14).

### 11.1 Status-Definitionen (strikt, nicht verhandelbar)

Jede Kategorie bekommt genau den höchsten Status, der **belegt** ist.
Ein Status gilt nie für eine ganze Kategorie, wenn nur eine Teilmenge
erreicht ist; die Teilmenge steht dann in der Tabelle.

- **FOUND** — in Burhans Originaldateien gezählt/identifiziert.
  Kein Parser, keine Nutzung. Beispiel: 49 BIK-Dateien.
- **EXTRACTED** — Format dekodiert und Inhalt offline oder per Parser
  lesbar (Zensus, Dump, Stichprobe mit exaktem Verbrauchs-Check).
  Noch nicht in der App.
- **CONVERTED** — in ein engine-nutzbares Format überführt
  (Katalogdaten im Code, Spline-Evaluation, BC-Upload-Pfad,
  Vorbis-Rekonstruktion). Noch nicht im Spielablauf erreichbar.
- **INTEGRATED** — im Runtime-Pfad der App verdrahtet und für den
  Spieler erreichbar (nicht nur C++-Daten, Test oder toter Code).
- **FUNCTIONAL** — INTEGRATED und zusätzlich Ende-zu-Ende belegt:
  Host-Test, Offline-Simulation an echten Daten oder Software-Render.
  **Nicht** gleichbedeutend mit „auf dem iPad gesehen“.
- **VERIFIED** — von Burhan auf dem iPad in genau diesem Build
  bestätigt (Screenshot/Testbericht). Host-Tests, Simulationen und
  Code-Kommentare sind **niemals** VERIFIED. Negativ-Befunde zählen
  auch: 2.2.0 ist VERIFIED als „Stadt fast leer, nur Striche, Kamera
  nur im Stand frei“ — das ist der letzte Geräte-Befund überhaupt.
  Alles aus 2.3–2.7 ist höchstens FUNCTIONAL, nichts davon VERIFIED.

Spalten: **Total** = Bestand im Original. **Inspected** = gezählt/
gescannt. **Extracted / Converted / Integrated** wie oben.
**Unsupported** = Total minus Integrated, wo diese Subtraktion
sinnvoll ist; sonst die bekannte nicht unterstützte Teilmenge.
**n. g.** = nicht gezählt / kein Beleg vorhanden — das ist ehrlich
„unbekannt“, nicht 0 und nicht „alles“. Wo eine Zahl nur aus einem
Offline-Report stammt und nicht gegen den Runtime-Code geprüft wurde,
steht das dabei.

### 11.2 Inventar pro Kategorie

| Kategorie | Total | Inspected | Extracted | Converted | Integrated | Unsupported | Höchster Status (Teilmenge) |
|---|---:|---:|---:|---:|---:|---:|---|
| Spieldateien gesamt | 242 | 242 | n. g. | n. g. | 12 Dateien als Runtime-Quelle (9 BIG + 3 PCK) | 49 BIK + 154 CAB + 10 EXE/DLL + 8 Kleindateien + 9 BIX nur als Index | FUNCTIONAL (BIG/PCK-Pfad); BIK nur FOUND |
| BIG/BIX-Archive | 9 + 9 | 18 | 9 BIG dekodierbar | Parser + Streaming | 9 | 0 Archive, aber Inhalte s. u. | FUNCTIONAL |
| BIG-Einträge | 15.480 | 15.480 (0 Decode-Fehler) | 15.480 | n. g. | Teilmenge unter Caps (s. Welt/Texturen) | n. g. (Cap-verdrängt, nicht gezählt) | FUNCTIONAL (Teilmenge) |
| Texturen (valide, alle Archive) | 46.291 | 46.291 | Stichproben + Runtime-Decode | BC1/2/3-Upload + RGBA-Fallback (2.7-Teil A) | Teilmenge: Game-Cap 384/Entry, Pool-Cap 1.600 LRU | Rest cap-verdrängt, n. g. | FUNCTIONAL (Teilmenge), BC auf M4 nicht VERIFIED |
| Meshes (valide, alle Archive) | 65.504 | 65.504 | Stichproben + Runtime-Decode | Instancing/Skinning-Pfad | Teilmenge: Mesh-Caps 2.800 Game / 340 Characters / 160 sonst | Rest cap-verdrängt, n. g. | FUNCTIONAL (Teilmenge) |
| Welt-Scenes | 970 (463 Namen) | 970 | 965/970 Größenformel exakt, 5 INTRO-Ausnahmen | Scene-Parser + Streaming-Plan | ca. 28 Scenes aktiv (Offline-Simulation) | ca. 942 nicht gleichzeitig aktiv | FUNCTIONAL (Simulation), nicht VERIFIED |
| Welt-Instanzen | 346.882 | 346.882 | 343.123 mit Ref-Name; 3.759 ohne aufgelöste Ref | Instanz-Matrizen + AABB | ca. 70.000 aktiv / 6.700–8.000 gezeichnet pro Ring (Simulation) | ca. 276.882 nicht aktiv | FUNCTIONAL (Simulation) |
| Modell-Refs | 54.014 | 54.014 | 53.697 aufgelöst (20.101 same-entry, 33.596 other-entry) | Globaler ID→Entry-Index | Teilmenge über Streaming | 317 ungelöst | FUNCTIONAL (Teilmenge) |
| Gameplay-Objekte `0xE7F23AEE` | 4.763 | 4.763 (BBox valide) | nur BBox/Name, Innenleben offen | 13 `SP_M_*`-Spawn-Sets als Daten | 0 im Spielablauf | 4.763 | EXTRACTED (BBox), Spawn-Sets CONVERTED |
| RoadNetwork-Segmente / Kreuzungen | 841 / 563 | 841 / 563 | vollständig traversierbar | Lane-Splines + Topologie | Lane-Following für Traffic-Teilmenge | Ampeln sec4/sec5, GPS-Tail-Graphen | FUNCTIONAL (Traffic-Teilmenge) |
| RoadNetwork-Lanes | 4.893 (268 km) | 4.893 | 4.893 | Bezier-Evaluation | Teilmenge um Spieler | Rest nicht befahren/gespawned, n. g. | FUNCTIONAL (Teilmenge) |
| Charakter-Sets (AM_/AF_/AS_) | 119 katalogisiert | 119 | Namen + Entry-Indizes | Katalog im Code | Wei + Crowd-Cap 64 + 3 Schläger | Rest nicht gleichzeitig/korrekt gepaart, n. g. | FUNCTIONAL (Teilmenge) |
| Skeletons | 2.827 Chunks (Characters), davon 61 Rigs in Entry 876 | 61 Rigs im Detail | BasicMale/Wei_Head_HD u. a. | FK/Skinning | Wei/NPC-Teilmenge | Face-Bones/Float-Tracks offen | FUNCTIONAL (Teilmenge) |
| Fahrzeugmodelle | 81 | 81 | Meshes valide, MT01-Topologie teilweise offen | 1 fahrbares Modell + Räder (LIMO01 verifiziert) | 1 fahrbar, Traffic 1 Modell für alle | 80 nicht fahrbar/keine Vielfalt | FUNCTIONAL (1 Modell) |
| Fahrzeug-Handling (Entry 421) | 165 Property-Sets | 165 | 10 Klassen dekodiert (Semantik aus Größenordnung erschlossen) | Handling-Tabelle im Code | Per-Klasse-Parameter, Sedan-Fallback | 155 Sets nicht als Klassen genutzt; Boost +18 % erfunden | FUNCTIONAL, Werte nicht VERIFIED |
| Animationen (Animation.big) | 9.024 Clips | 9.024 (8.713 Namen) | Decoder an Stichproben exakt (60 Loco-Clips) | Spline-Evaluation + Blending | Loco/Combat/PED/THG-Teilmenge, n. g. | Rest n. g.; Float-/Face-Tracks offen | FUNCTIONAL (Teilmenge) |
| NIS-Animationen | 1.540 Clips, 282 Szenen-Marker, 156 LightRigs | 1.540 / 282 / 156 | Multi-Block-Decoder exakt an Intro-Clustern | 48 Szenen der 12 Missionen als Daten | 1 Szene teilweise (Wei + Winston, ohne Kamera/Props/Dialog-Sync) | 281 Szenen nicht abgespielt; 156 LightRigs undekodiert | FUNCTIONAL (1 Ausschnitt) |
| Missionen (Metagame-XML) | 107 Definitionen, davon 82 `<mission>` | 107 / 82 | 82 Definitionen + Dependency-Graph (666 Items) | 82 als Katalog, 12 als Bindings mit Objectives | **0 original spielbar**; 1 erfundene 4-Ziel-Kette | 82 als Original-Spielinhalt | CONVERTED (Katalog), Runtime-Kette REPLACE |
| Objectives | 99 Listen | 99 | Vollständige Listen der 12 Bindings (z. B. M_VE 23, C_PS 56) | Als Daten im Code | 2 echte DE-Zeilen in erfundener Kette | Rest nicht verdrahtet | CONVERTED |
| Skookum-Binaries | 711 (1.425 Klassen) | 711 | 49.537 String-Literale; 41/82 Missionen zugeordnet | Literal-Parser | 0 ausgeführt (kein Interpreter) | 711 Ausführung; Entry 97 (1,08 MB) unparst | EXTRACTED (Literale) |
| Lokalisierung DE | 419 Tabellen, 18.615 Strings | 419 / 18.615 (alle exakt geparst) | 18.615 | Key→String-Map | Teilmenge per Key im HUD/Menü, n. g. | Rest ungenutzt (u. a. 786 Ambient-Zeilen); Markup/Hash-Namen offen | FUNCTIONAL (Teilmenge) |
| Lokalisierung EN+DE | 838 Chunks | 838 | 838 | — | nur DE-Teilmenge | EN ungenutzt | EXTRACTED |
| UI-Texturen | 2.458 | 2.458 | Stichproben + Runtime-Decode | SwiftUI-HUD/Menü mit echten Texturen | Teilmenge (Logo, Meter, Icons, Plates), n. g. | Rest n. g.; Fonts nicht geladen | FUNCTIONAL (Teilmenge) |
| GFx-Movies | 88 in UI.big (+ 6 Boot-Screens in SeekFreeBoot) | 94 | 88 inflatieren fehlerfrei (2,32→5,32 MB) | 0 (kein GFx-Renderer) | 0 | 94 | EXTRACTED (Container) |
| Minimap-Tiles | 633 `UIMinimapTile`-Chunks | 633 | Weltpunkte bekannt, Transform gefittet (Residuum < 0,01 px) | 3×3-Stitching | Minimap mit 1 Objective-Blip | GPS-Route, Farb-/POI-/Polizei-Blips, Rotation | FUNCTIONAL (Basis) |
| Audio-Streams (PCK) | 44.740 (SFX 1.676 + English(US) 40.510 + F3ABACA0 2.554) | 44.740 (Paket-Ketten exakt) | Vorbis-Rekonstruktion an 8 Stichproben dekodiert | Clean-Room-Rekonstruktion + stb_vorbis | Cue-Teilmenge (24 Event-Namen verifiziert), n. g. Streams | Musik/Radio/Ambient-System, NIS-Dialog-Sync, 3D/RTPC; Rest n. g. | FUNCTIONAL (Cue-Teilmenge) |
| Audio-Banks / HIRC | 1.376 Banks, 74.605 HIRC-Objekte, 6.281 unique Embedded-WEMs | 1.376 / 74.605 | Event→Container→Media aufgelöst | Cue-Katalog | Teilmenge | Rest n. g. | FUNCTIONAL (Teilmenge) |
| Video (BIK) | 49 | 49 (ca. 1.036 s) | 0 (kein Decoder) | 0 | 0 | 49 | FOUND |
| DXBC-Shader | 371 | 371 | 0 ausgewertet | 0 (eigene Metal-Shader) | 0 | 371 | FOUND |
| Material-Slots jenseits Diffuse/Normal | n. g. | n. g. (nicht inventarisiert) | Specular aus Diffuse-Alpha genutzt | Teilweise | Teilweise | Emissive/Env/Alpha-Modi n. g. | FUNCTIONAL (Specular-Teilmenge) |
| Kollision MOPP / Parkour / NavMesh | 102 / 82 / 3 Chunks | 102 / 82 / 3 | 0 Interna dekodiert | 0 (AABB-Näherung stattdessen) | 0 Originaldaten | 187 Chunks | FOUND |
| Lichtprobes / Cell-Umgebung | 224.986 Records (657 Einträge) / je 656 Chunks | 224.986 / 1.312 | Größenformel exakt, Werte ungenutzt | 0 | 0 (erfundenes Licht) | alles | EXTRACTED (Struktur) |
| Savegame / Checkpoint | Original hat Save-System (Anzahl Slots n. g.) | — | 0 | 0 | 0 (nur RAM) | komplett | FEHLT |
| Polizei / Heat | Im Original vorhanden (Icons/Texte FOUND) | Icons/Texte gezählt, System n. g. | 0 | 0 | 0 | komplett | FOUND (Assets), System FEHLT |

Korrekturen an älteren Zahlen, die in diesem Bericht **nicht** mehr
verwendet werden dürfen:

- „18.480 BIG-Einträge“ (ALL-FILES-REPORT) ist falsch; die Summe der
  Archiv-Tabelle ist **15.480**. Die 18.480 war ein Zahlendreher.
- „48.545 Lokalisierungs-Strings“ (ALL-FILES-REPORT) ist falsch;
  belegt sind **18.615 DE-Strings** in 419 Tabellen (NIS-LOC-REPORT).
- „1.540 NIS-Clips“ und „1.685 NIS_-Story-Clips“ (ANIM-REPORT) meinen
  Verschiedenes: 1.540 = Animations-Chunks `0x8ACF9964` in
  AnimationNIS.big; die 1.685 zählen Namens-Treffer inkl. Varianten.
  Für das Inventar gilt 1.540.
- „Host-Tests 4/4“ in MILESTONE-24/25/26 und Teil A/C ist veraltet;
  seit dem Skookum-Modul sind es **5 Suiten** (siehe §14).

## 12. Gap: Claims vs. Runtime

| Claim (wo er steht) | Runtime-Realität | Urteil |
|---|---|---|
| „12 Missionen“ (MILESTONE-24, StoryMissions) | 12 Missionen existieren als C++-Daten/Bindings. `PlayableGameView.swift` Zeile 3809 verdrahtet sie nicht; spielbar ist eine hartcodierte 4-Ziel-Kette mit 2 echten + 2 erfundenen Texten, erfundenen Radien/Rewards. | Claim irreführend: CONVERTED, nicht INTEGRATED |
| „Story-Kette / echte Reihenfolge“ (MILESTONE-25/26) | Reihenfolge/Objective-Keys/NIS-Daten sind echt und korrigiert, aber im Spiel nicht erreichbar; Start ist eine erfundene Kette, danach „Freies Hong Kong“. | Daten echt, Spielfluss erfunden |
| „Ganze Stadt / Streaming der ganzen Stadt“ (§3, CITY-DENSITY-2.3) | Streaming-Plan kennt die Stadt, aktiv sind ca. 28 Scenes/70k Instanzen, gezeichnet 6.700–8.000 Instanzen pro Ring (Simulation). Caps, prozeduraler Sicherheitsboden und Stage-Fallback existieren weiter. Auf dem Gerät zuletzt (2.2.0) fast leer. | „Durchquerbar geplant“ ≠ „volle Stadt sichtbar“; nicht VERIFIED |
| „Dichte Stadt / TrueCrowd-Dichte“ (MILESTONE-24, Crowd 2.5) | Crowd-Cap 64, Rendering-Caps (nah ≤ 30 m voll, FPS-abhängig 9/0), Segmente aus Markt-Loop + Straßenrändern abgeleitet, keine Original-Pedestrian-Daten. | Verhalten/Dichte erfunden, Körper/Clips echt |
| „60 FPS“ (GRAPHICS-2.5-C, MILESTONE-26) | Nur Budget/Governor-Design + Offline-Simulation. Letzter Geräte-Wert: 59 FPS in 2.2.0 bei fast leerer Stadt. Für 2.3–2.7 existiert kein FPS-Wert vom iPad. | Nicht VERIFIED, nicht als Fakt verkaufen |
| „Inhalt 100 % Original“ (MILESTONE-25) | Gilt für gelesene Assets/Texte, nicht für Spiellogik: Missionskette, Rewards, Face-Werte, Kampf-Timings/Schaden, Crowd-Verhalten, Licht, HUD-Werte und 2 Missions-Texte sind erfunden (§1–§6). | Nur mit der REUSE/COMPAT/REPLACE-Trennung ehrlich |
| „Audio-Hooks / echte Wwise-Events“ (MILESTONE-24) | 24 Event-Namen gegen SFX-Banks verifiziert, Cues verdrahtet. Welche Cues wann spielen, ist Engine-Auswahl; kein Musik-/Radio-/Ambient-System, kein NIS-Dialog-Sync. Geräte-Test steht aus. | FUNCTIONAL (Teilmenge), nicht VERIFIED |
| „Adaptive HUD, Multitouch“ (MILESTONE-26) | Code existiert (`AdaptiveTouchHUD.swift`, 20.650 B), FIRE = gehaltene Combo-Kette, kein Waffensystem (Reload/Waffe ehrlich weggelassen). Swift/Metal lokal nicht kompiliert; Multitouch nur auf Gerät prüfbar. | INTEGRATED im Code, nicht FUNCTIONAL/VERIFIED |
| „BC nativ, LRU-Pool, echte Räder“ (TEXTURES-VEHICLE-TEIL-A) | Offline an echten Dateien verifiziert (Software-Render LIMO01), Host-Tests grün. BC-Support auf M4 angenommen (apple7-Gate + Fallback), Radkasten nur für LIMO01, Lenk-Vorzeichen offen. | FUNCTIONAL offline, Geräte-Verhalten offen |
| „Version 2.7.0“ (IPA-Dateiname) | IPA-Inhalt meldet 2.6.0 Build 33 (Info.plist, CMake, EngineInfo). Siehe §14. | **Falsch etikettiert** |
| „Nicht gepusht“ (MILESTONE-24/25/26, Teil A/C) | Lokal liegt kein Git-Repository vor (`git status`: „not a git repository“), daher ist weder Push-Stand noch Commit-Zuordnung lokal prüfbar. | Unverifizierbar aus diesem Arbeitsstand |
| „Host-Tests 4/4“ (mehrere Milestones) | Aktuell 5/5 Suiten, frisch gelaufen (§14). Die 4/4-Angaben sind veraltet, nicht falsch für ihren Zeitpunkt. | Veraltet |
| „Wei mit echtem Outfit, deutsche Mission aktiv“ (2.2.0-Test) | Von Burhan auf dem Gerät gesehen, aber gleichzeitig: Stadt fast leer, nur Striche, Kamera nur im Stand frei. | VERIFIED inkl. Negativ-Befund |

## 13. Offene Bugs / bekannte Defekte (Stand 24.12.2026, 19:11 Uhr)

Geräte-belegt (2.2.0, VERIFIED negativ):

1. Stadt fast leer, nur Striche statt dichter Bebauung.
2. Freie Kamera nur im Stand, nicht beim Laufen. (Fix im Code seit
   2.3, aber nicht geräte-verifiziert.)

Im Code/Offline-Audit belegt, Geräte-Status offen:

3. Streaming-Drain: Plan lud max. 44 von 203–280 Entries und replante
   erst nach 25 m — im Stand nie fertig (Löcher/flacher Boden).
   Fix in 2.7 beschrieben, nicht VERIFIED.
4. Stale `textureIndex` nach Pool-Churn zeigte Fremdtexturen
   (beige Platten). Fix: −1 statt Fremdtextur; nicht VERIFIED.
5. Stride-16-Skala falsch (2^-14 statt 2^-12): Auto-Teile BBox/4,
   Mini-Auto unter dunkler Hülle („blaue Box“). Fix in 2.7,
   nicht VERIFIED.
6. Alpha auf 255 gezwungen, obwohl Original-Alpha die
   Specular-Maske ist (Glanz 3,3× zu stark). Fix in 2.7.
7. Textur-Pool first-come (Cap 1.100): neue Stream-Texturen wurden
   still verworfen → graue/beige Böden für immer. LRU-Cap 1.600
   in Teil A, nicht VERIFIED.
8. Fahrzeug-Texturen (Paint/Glas/Engine) lagen in nicht
   priorisierten Entries → blauer Block; Räder wurden nie
   gerendert. Fix in Teil A, nur LIMO01 verifiziert.
9. Minimap-Tile-Offset-Fehler (−size/2) und Menü-Layout-Sprengung
   durch 2:1-Artwork: Fixes in 2.6 beschrieben, nicht VERIFIED.
10. Spielbare Mission ist erfunden (§1); StoryMissions-Daten sind
    nicht verdrahtet. Kein Save/Checkpoint/Fail-State.
11. Immer 3 Schläger an festen Offsets, sobald eine Scene aktiv
    ist; keine Missions-Spawns, keine Polizei, keine Vendoren.
12. Prozeduraler Sicherheitsboden + Stage-Straße als Fallback
    existieren weiter und können sichtbar werden, wenn Streaming
    Lücken lässt — genau Burhans 2.2-Kritik.
13. Versions-Etikett falsch: „2.7.0“-IPA enthält 2.6.0 Build 33
    (§14). Burhan kann am Gerät nicht erkennen, welchen Stand er
    testet.
14. `EngineInfo` meldet weiter „Milestone 23“ und Version 2.6.0,
    obwohl der Code Stand 2.7 (Adaptive HUD, Teil-A-Fixes) hat.

## 14. Build-Integrität

### Version / Zeit

| Artefakt | Dateiname sagt | Inhalt sagt | Größe | SHA-256 (gekürzt) | Zeit (Europe/Berlin) |
|---|---|---|---:|---|---|
| `SleepingDogsIPadEngine-2.4.0-unsigned.ipa` | 2.4.0 | 2.4.0 Build 31 | 3.180.107 B | `3dbc5a539a5f237d…` | 24.12.2026 17:08 Uhr |
| `SleepingDogsIPadEngine-2.6.0-unsigned.ipa` | 2.6.0 | 2.6.0 Build 33 | 3.302.562 B | `ea5676f787fbeacb…` | 24.12.2026 18:28 Uhr |
| `SleepingDogsIPadEngine-2.7.0-unsigned.ipa` | **2.7.0** | **2.6.0 Build 33** | 3.319.720 B | `bee09fef03714d45…` | 24.12.2026 19:02 Uhr |

- Die „2.7.0“-IPA ist ein neuer Build (Executable 3.907.816 B,
  Hash `b104242b23ce4157…`, ≠ 2.6.0-Executable) und enthält den
  Adaptive-HUD-Code (String `STEUERUNG`/`AdaptiveTouchHUD` im
  Binary), meldet sich aber überall als 2.6.0: `Info.plist`
  (`CFBundleShortVersionString` 2.6.0, `CFBundleVersion` 33),
  `CMakeLists.txt` (`VERSION 2.6.0`, `SDIE_BUILD_NUMBER "33"`) und
  `engine/core/src/EngineInfo.cpp` (`engineVersion()` = „2.6.0“,
  Milestone-Name noch „Milestone 23“). Kein „2.7.0“-String im
  Binary. **Vor der nächsten Lieferung müssen CMake-Version,
  Build-Nummer und EngineInfo auf 2.7.0/34 angehoben werden**,
  sonst ist Burhans Testbericht keinem Stand zuordenbar.
- IPA-Inhalt: nur App-Binary, `default.metallib`, `Assets.car`,
  Icons (Cover-Artwork als AppIcon), `Info.plist`, `PkgInfo`.
  Keine Spieldateien in der IPA — korrekt, Burhans Dateien werden
  zur Laufzeit gelesen und liegen nicht im Repo/IPA.
  `MinimumOSVersion` 26.0, Bundle-ID
  `com.burhan.sleepingdogsengine`, unsigniert (Feather-Signierung
  durch Burhan vorgesehen).
- Letzte Quelldateien: 24.12.2026 18:41 Uhr Europe/Berlin
  (`PlayableGameView.swift`, `SkookumGameslice.cpp`,
  `PermTemp.cpp`, `GameDataImport.swift` 18:39 Uhr,
  `AdaptiveTouchHUD.swift` 18:30 Uhr). Die IPA von 19:02 Uhr ist
  jünger als alle Quellen — sie kann den aktuellen Stand
  enthalten, beweist es aber nicht (kein Build-Log, kein Commit).
- Kein lokales Git-Repository: `git status` in
  `~/workspace/sleeping-dogs-ipad-engine` schlägt fehl
  („not a git repository“). Damit sind „nicht gepusht“,
  Changed-Files-Listen und Commit-Zuordnung aus diesem
  Arbeitsstand **nicht prüfbar**. Geändert seit 2.6 laut
  Milestone-Docs: Adaptive Touch HUD (neu), Stride-16-Skala,
  Texture-Index-/Alpha-/Licht-Fixes, Streaming-Drain,
  BC-Upload + LRU-Pool, Fahrzeug-Texturen/Räder, Skookum-Modul
  (82 Definitionen, 12 Bindings, 13 Spawn-Sets), Story-Key-
  Korrekturen. Eine dateigenaue Changed-Liste mit Hashes existiert
  nicht — das ist eine Integritätslücke, kein Detail.

### Tests

- Frischer Host-Lauf am 24.12.2026, 19:11 Uhr Europe/Berlin:
  `ctest` in `build/host` → **5/5 Suiten bestanden**
  (`sdie_core_tests`, `sdie_story_tests`, `sdie_skookum_tests`,
  `sdie_vehicle_tests`, `sdie_wwise_tests`), 0 Fehler, 0,07 s.
  Test-Binaries von 18:41 Uhr Europe/Berlin, also zum aktuellen
  C++-Stand gebaut.
- Das beweist nur die plattformunabhängige C++-Logik auf dem Host.
  Swift/Metal wird lokal nicht kompiliert (kein `swiftc`); die IPA
  muss über CI/Gerät gebaut worden sein, ein Build-Log liegt hier
  nicht vor. Multitouch, BC-Upload auf M4, 60 FPS, dichte Stadt,
  Kamera beim Laufen, Crowd, Audio-Hooks und Adaptive HUD sind
  damit **nicht** verifiziert.
- Geräte-verifiziert ist weiterhin nur 2.2.0 (Build 29) mit dem
  Negativ-Befund aus §13. Für 2.4.0, 2.6.0 und die falsch
  etikettierte „2.7.0“ liegt kein iPad-Testbericht vor.

### Integritäts-Urteil

Der Build ist inhaltlich neu, aber falsch etikettiert (2.6.0/33
statt 2.7.0/34), ohne Commit-/Changed-Liste und ohne Geräte-Beweis.
Er darf nicht als „2.7.0 getestet“ oder „60 FPS“ oder „12 Missionen
spielbar“ verkauft werden. Ehrlich ist nur: **Code-Stand 2.7 als
IPA gebaut (19:02 Uhr), Host-Tests 5/5 grün, alles Sichtbare seit
2.2.0 unverifiziert.**
