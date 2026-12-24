# Echte Kampagne: Intro-Sequenz + Original-HUD/Minimap (24.12.2026)

Nur Metadaten (Namen, Keys, Indizes, Positionen, Stream-IDs) —
keine Assets, keine proprietären Texte im Repo. Alles unten
wurde offline an Burhans eigenen Dateien in
`~/workspace/sd-gamefiles/dropdrive/` (DE Steam 2012) neu
gelesen, nicht aus älteren Docs abgeschrieben. Regel:
**keine erfundene Story** — was nicht belegt ist, steht als
PLATZHALTER/OFFEN da.

Code: `engine/core/include/sdie/CampaignIntro.hpp` +
`engine/core/src/CampaignIntro.cpp` (`sdie::intro`),
Tests: `tests/unit/CampaignIntroTests.cpp` (`sdie_intro_tests`).

## NO-FAKE-Status: strikt getrennt

Status sind Bitflags, keine Leiter. **FOUND** = in den echten
Dateien lokalisiert. **EXTRACTED** = Metadaten offline
ausgelesen. **CONVERTED** = als Engine-Daten/Code abgebildet.
**INTEGRATED** = gelinkt und aus App-Code erreichbar.
**FUNCTIONAL** = läuft in der App. **VERIFIED** = ausgeführter
Check bestanden (Host oder Gerät — wird gesagt, welcher).
**PLACEHOLDER** = erfunden/erschlossen, muss ersetzt werden.
**OPEN** = bekannte Lücke, nicht dekodiert.

| Subsystem | Status | Evidence | Gap / Fake-Anteil |
|---|---|---|---|
| Kampagnen-Reihenfolge M_STARTER→M_WTHK→M_GU→M_VE→M_NMC | FOUND+EXTRACTED+CONVERTED+VERIFIED (Host) | Global.big Entry 406, Dependency-Hauptgraph (666 Items) + Definition-XML | App startet **nicht** bei M_STARTER, sondern im Night-Market-Slice |
| Gameslice-Kinder, Restore-Marker, Force-Time/Weather | FOUND+EXTRACTED+CONVERTED+VERIFIED (Host) | Entry 406 Definition-XML der 5 Missionen (27 Slices) | Checkpoint-Flags nur für M_STARTER/M_GU verifiziert |
| Objectives WTHK (3) + GU (29) inkl. Blip/Corona | FOUND+EXTRACTED+CONVERTED+VERIFIED (Host) | Entry 406 Objectives-XML, XML-Reihenfolge | Caption-`$`-Key→u32-Loc-Key-Hash OPEN; Aktivierung/Timing = Skookum-Bytecode OPEN |
| Objectives VE (23) + NMC (10) | FOUND+EXTRACTED+CONVERTED+VERIFIED (Host) | `skookum::missionBindings()` | gleiche Hash-/Bytecode-Lücken |
| NIS-Szenen (20) Entry/Dauer/Marker | FOUND+EXTRACTED+CONVERTED+VERIFIED (Host) | AnimationNIS.big Clip-Scan + Entry 404 Marker; Skookum-NIS-Literale | Szene→Gameslice-Zuordnung erschlossen (PLACEHOLDER); Trigger-Timing, Spawn-Posen, Kamera/LightRig/Face nicht funktional |
| NIS-Dialog-Audio-Streams + Cue-Timing | FOUND+EXTRACTED+CONVERTED+VERIFIED (Host) | SFX.pck Stream-Index + RIFF-Cue/LIST-Labels (6ch/32 kHz) | wird in der App **nicht abgespielt**; Cue-Label→german_NIS-Key OPEN; UNDERCOVER_DOOR-Stream nicht gefunden |
| Dialog-Tabellen german_WTHK_*/GU_*/VE_*/NMC_* + german_NIS | FOUND+EXTRACTED+CONVERTED+VERIFIED (Host) | UI.big Chunk 0x90CE6B7A-Scan (Entry + String-Count) | App lädt nur german_NIS/GameplayAct1 u. a.; Tabellen-Reihenfolge ist Key-sortiert, nicht Dialog-Reihenfolge |
| Audio-Events Play_* je Mission (43) | FOUND+EXTRACTED+CONVERTED+VERIFIED (Host) | Skookum-Literale 937/149/372/220 + HIRC-Event-Existenz in SFX.pck | Auslöse-Timing/Bedingungen = Bytecode OPEN; Musik-State-Machine nicht modelliert |
| Original-HUD/Minimap-Texturen | FOUND+EXTRACTED+CONVERTED+INTEGRATED+FUNCTIONAL | UI.big Entry 526 u. a.; ContentView dekodiert Ring/Meter/Region/Icons + MMAP_CHIP-Tiles zur Laufzeit aus Burhans Dateien | SwiftUI-Layoutgrößen geraten (PLACEHOLDER); kein GFx-Renderer; Health/Face-Werte erfunden; kein GPS/Polizei-Blips; Nord fest; Spieler-Pfeil = SF Symbol |
| Minimap-Welt→Pixel-Transform | CONVERTED+INTEGRATED+FUNCTIONAL+PLACEHOLDER | Offline-Template-Match-Fit, Residuum < 0,01 px | gefittete Formel, nicht die Original-GFx-Formel (OPEN) |
| Spielbares Intro-Gameplay | **OPEN+PLACEHOLDER — nicht funktional** | — | FEHLT komplett: kein WTHK/GU-Gameplay, keine Objective-Aktivierung, kein Fail/Checkpoint/Save; `PlayableGameView.missionTargets` ist eine erfundene 4-Ziel-Kette |
| Untertitel-Timing NIS | **OPEN+PLACEHOLDER** | Cue-Sample-Positionen je Stream extrahiert | App zeigt 3 VE-Zeilen mit erfundenem Wechsel bei 35 s/70 s |

Maschinenlesbar: `sdie::intro::subsystemStatuses()`; der Test
erzwingt, dass „playable intro gameplay" nicht FUNCTIONAL
claimt und dass FUNCTIONAL nie ohne INTEGRATED steht.

## Belegte Reihenfolge (Dependency-Graph, Entry 406)

```
M_STARTER ($SGTITLE_WELCOME_TO_HONG_KONG, STARTER_1,
           saveoverride WTHK_1_Intro)
 -> M_WTHK (Entry 937, 7 Klassen, 23:30 heavyrain)
     WTHK_1_Intro, WTHK_2_Movement_Tutorial, WTHK_3_First_Action,
     WTHK_4_After_Crash, WTHK_5_Final_Attempt
 -> M_GU   (Entry 149, 7 Klassen, 11:43 sunny, saveoverride VE1)
     GU0 Intro NIS, GU1 Walk with Jackie, GU2 Fight in Lobby (12:00),
     GU3 Restaurant NIS, GU4 Counter Tutorial (18:45)
 -> M_VE   (Entry 372, 13 Klassen, Slices 20:00 sunny)
     VE1, VE2, VE2a, VE2c, VE2d, VE2f, VE2g, VE3, VE3_Fight,
     VE_4_GoToKitchen
 -> M_NMC  (Entry 220, 8 Klassen, Slices 20:00 sunny,
            saveoverride OutToOpenWorld_1)
     NMC_1_Intro, NMC_1a_FindMing, NMC_2_Chase, NMC_2a_Chase,
     NMC_2b_Chase, NMC_3_Fight
 -> E_OutToOpenWorld
```

## Objectives (neu: WTHK + GU)

WTHK hat nur 3 Objectives in der XML (`WTHK`,
`M_WTHK_Follow_Naz` mit `mission_objective`-Blip auf
`WTHKMission-Naz:spawn`, `M_WTHK_Keep_Running`). GU hat 29
(`M_GU_001`…`M_GU_PERFORM_BUTTERFLY`, inkl. Tutorial-Performs
Grapple/Light/Heavy/Combo/Sweep/Knee/Roundhouse/Butterfly und
den Apothecary-/Tea-Objectives mit `social`-Blip). Volle
Liste mit Caption-Keys und Indicator-Namen:
`sdie::intro::introObjectives()`. VE/NMC-Listen stehen
bereits vollständig in `skookum::missionBindings()`.

Ehrlich: XML-Reihenfolge ist nicht zwingend Aktivierungs-
reihenfolge (GU: 021 vor 020 vor 019 in der XML), und ohne
Loc-Key-Hash lassen sich die `$MISSION_*`-Captions noch nicht
direkt in deutsche HUD-Texte auflösen.

## NIS + Dialog-Audio (neu verknüpft)

20 Szenen mit AnimationNIS-Entry, LightRig-/Face-Entry,
Dauer/Frames, Marker-Zentrum/Cuts und — neu — dem echten
NIS-Dialog-Stream aus SFX.pck (6ch/32 kHz Wwise Vorbis,
Cue-Labels `NIS_<SZENE>_<SPRECHER>_<n>` mit
Sample-Positionen = Dialog-Timing-Evidence):

| Szene | Entry | Dauer | Stream-ID | Cues | Audio |
|---|---:|---:|---:|---:|---:|
| GAME_INTRO_OPENING | 163 | 111,0 s | 197672513 | 39 | 111,21 s |
| GAME_INTRO_NAZ_ARRESTED | 274 | 6,03 s | 797709822 | 4 | 6,11 s |
| GAME_INTRO_ARREST | 320 | 24,73 s | 793212374 | 10 | 24,76 s |
| GAME_INTRO2 | 151 | 133,77 s | 167505596 | 35 | 133,77 s |
| GAME_INTRO3 | 59 | 143,0 s | 1028641348 | 33 | 143,04 s |
| UNDERCOVER_INTRO | 128 | 23,17 s | 481645306 | 5 | 25,69 s |
| UNDERCOVER_DOOR | 263 | 1,90 s | — nicht gefunden | 0 | — |
| UNDERCOVER_TROUBLE | 126 | 27,0 s | 979103555 | 11 | 26,96 s |
| UNDERCOVER_DOOR_KICK | 359 | 7,53 s | 77508540 | 4 | 7,31 s |
| UNDERCOVER_POST_TROUBLE | 405 | 19,5 s | 145556318 | 6 | 19,62 s |
| RESTAURANT_ESTABLISH | 376 | 6,0 s | 348115137 | 1 | 6,07 s |
| UNDERCOVER_MID | 103 | 121,47 s | 633712789 | 22 | 122,76 s |
| UNDERCOVER_FIGHT | 378 | 14,93 s | 783772265 | 3 | 14,98 s |
| VENDOR_EXTORTION_INTRO | 13 | 110,0 s | 440435669 | 21 | 110,08 s |
| VENDOR_EXTORTION_BULLY | 238 | 6,4 s | 203222675 | 2 | 6,44 s |
| VENDOR_EXTORTION_OUTRO | 312 | 48,4 s | 81067402 | 8 | 48,42 s |
| CHASE_INTRO | 188 | 50,67 s | 479964357 | 10 | 50,68 s |
| CHASE_INTRO2 | 131 | 10,47 s | 364433565 | 5 | 10,51 s |
| CHASE_MID | 121 | kein Wei-Clip | 717130224 | 2 | 4,54 s |
| CHASE_OUTRO | 372 | 26,93 s | 632055855 | 8 | 27,06 s |

Korrekturen/Ehrlichkeit:
- `ARRESTED_INTRO` gehört **nicht** ins Intro: sein
  `\Global\NIS\ARRESTED_INTRO`-Literal steht im M_NMC-Binary
  (Entry 220), also nach der Night Market Chase.
- `HKIntroDocks_Fall` ist ein GameMoment-Marker (Entry 404,
  Zentrum ≈ (-1610, -1540, 4,4)) ohne gefundenen Clip-Entry;
  nicht als Szene gezählt.
- Audio-Dauer ≈ Anim-Dauer bestätigt die Stream↔Szene-
  Zuordnung; UNDERCOVER_INTRO-Audio läuft 2,5 s länger.
- Szenen-Reihenfolge/Slice-Zuordnung ist aus Literalen +
  Slice-Titeln erschlossen (PLACEHOLDER), nicht
  Bytecode-bewiesen. Literal-Reihenfolge im Binary ist
  Layout-, nicht Spielreihenfolge.

Dialog-Tabellen (UI.big): german_WTHK_2 (830/6),
WTHK_3 (606/5), WTHK_4 (1870/9), WTHK_5 (20/10),
GU_1 (1951/24), GU_2 (432/8), GU_3 (1035/2), GU_4 (1115/32),
VE_* (8 Tabellen), NMC_* (5 Tabellen), german_NIS (2063/1858),
german_GameplayAct1 (1325/691), german_Gameplay (1402/2960).

Audio-Events: 43 Play_*-Namen aus den vier Skookum-Binaries,
jeder per FNV-1-Hash als HIRC-Event in SFX.pck verifiziert
(656 Banken, 35.155 Objekte, 2.750 Events), z. B. WTHK
`Play_siren_approaching`, `Play_cops_helicopter_01/02`,
`Play_police_spotlight_on`, `Play_mus_score_c`; GU
`Play_amb_dog_eyes_car_music_roll_up`, `Play_dogeye_horn`;
VE `Play_mus_score_b`, `Play_ui_objective_success`; NMC
`Play_mus_score_e`, `Play_combat`. FAIL/WARN/TUTORIAL-Keys
(34) stehen in `introScriptKeys()`.

## Original-Minimap/HUD

Textur-Katalog (Name, UI.big-Perm-Entry, Maße) in
`sdie::intro::hudTextures()`: HUD_MINIMAP_OUTER_RING (526,
256×256), ICON_NORTH (526, 20×20), HUD_METERFILL/STROKE/
TATTOO/GLOW (526), HUD_REGION_NP/CT/KT/AB (526, 256×128),
ICON_HUD_OBJECTIVEARROW (526, 64×64),
ICON_HUD_TRIAD/COPOBJECTIVEOUTLINE, Minimap-Blips
MISSIONMARKER/CASEMARKER/ENEMY/SOCIALMARKER/SECONDARYMARKER/
SAFEHOUSE (32×32), ICON_GLOBAL_MONEY. Die App dekodiert
diese + `MMAP_CHIP_<x>_<y>_WORLDMAP`-Tiles (256 px, Canvas
3328×2560) bereits zur Laufzeit aus Burhans UI.big
(ContentView) — das ist FUNCTIONAL, aber das Layout ist ein
SwiftUI-Nachbau mit geratenen Größen, kein GFx-Renderer.
Objective-Blip-Typen aus der Objectives-XML (`mission_start`,
`mission_objective`, `enemy`, `social`, `face_objective`,
`event_objective`, `store_clothing_objective`) sind jetzt als
Daten da; die App zeigt bisher nur einen generischen
Mission-Marker.

## Gap: Claims vs. Runtime (ehrlich)

- Runtime startet im Night Market, nicht am Dock-Intro
  (Marker GAME_INTRO_OPENING ≈ (-1804, -1637) — weit weg vom
  aktuellen Spawn). WTHK/GU sind **nicht spielbar**.
- Spielbare Kette ist erfunden: 4 Ziele, Texte „Hol die
  Lockbox"/„Zurück zum Marktstand" (nicht VE-Original),
  Radius 2,4 m, Rewards HK$ 500/300/800/1000, Face +0,2.
- Einzige NIS-Wiedergabe: VE-Intro Wei+Winston an erfundener
  Position, ohne Kamera/weitere Akteure/LightRig/Face,
  Untertitel-Timing erfunden (35 s/70 s, 3 Zeilen), kein
  synchroner Dialog-Audio-Stream.
- Kein Save/Checkpoint/Fail; Fortschritt nur im RAM.
- Diese Änderung macht den Katalog INTEGRATED (in
  `sdie_core` gelinkt, Swift-Bridge `sdie_intro_*`, Diagnose-
  Zeile in ContentView mit ehrlichem „noch nicht spielbar"),
  aber **nicht** FUNCTIONAL als Kampagne.

## Build-Integrität

- Host-Build frisch in `/tmp/sdie-build` (CMake Release,
  g++): `sdie_core` inkl. CampaignIntro.cpp gebaut,
  Bridge-Symbole `sdie_intro_*` in `libsdie_core.a` (nm).
- CTest: **6/6 Suiten grün** (core, story, skookum, vehicle,
  intro, wwise). Keine neuen Warnungen aus CampaignIntro
  (eine `-Wconversion` behoben; Rest-Warnungen sind
  vorbestehend in RoadNetwork/SkookumGameslice).
- Swift-Änderung (Bridge-Deklaration + Diagnose-Zeile) ist
  **nicht kompiliert** — kein swiftc/Xcode auf dieser VM;
  iPad-Build bleibt CI-/Geräte-Check. Nicht gepusht.

## Nächste echte Schritte (Reihenfolge)

1. Skookum-Expression-Opcodes dekodieren → Objective-
   Aktivierung, NIS-Trigger, Fail-Bedingungen, Spawn-Posen.
2. Loc-Key-Hash identifizieren → `$MISSION_*`-Captions und
   Cue-Labels direkt auf DE-Texte abbilden.
3. NIS-Player: alle Akteure + Kamera-Clip + Dialog-Stream
   (Cue-Timing) + german_NIS-Untertitel synchron.
4. WTHK/GU-Gameplay an Objectives/Blips hängen und die
   erfundene 4-Ziel-Kette entfernen.
