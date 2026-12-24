# Skookum-Gameslices + Missionskatalog (24.12.2026)

Nur Metadaten (Namen, Keys, Indizes, Positionen) — keine Assets,
keine proprietären Texte im Repo. Geprüft offline an Burhans
eigenen Dateien (`Global.big`, `Game.big`, 2012 DE) mit eigenen
Skripten auf Basis von `big_inventory.py`. Regel: **keine
erfundene Story** — Reihenfolgen und Zuordnungen unten stehen so
in den Dateien; was nicht dekodiert ist, ist als offen markiert.
SDmodding wurde nicht verwendet (nur Referenz, keine Lizenz);
Internet-Recherche bestätigte nur das Demand-Loading-Konzept
(SkookumScript-Doku: Klassen werden als separate Binaries
geladen/entladen), alle Formatfakten sind an den Dateien geprüft.

## Container-Format (verifiziert)

- `Global.big`: 1177 Einträge, 0 Decode-Fehler. Davon sind
  **711 demand-geladene Skookum-Binaries** (4.305.410 Bytes):
  u32 Klassenanzahl (1–15, Summe **1425 Klassen** = Container +
  Kind-Gameslices + Helfer), danach der 32-bit-Symbol-Hash der
  ersten Klasse. Klassenanzahl = Kind-Gameslices + 2 bei fast
  allen Missionen (z. B. M_NMC: 6 Kinder, 8 Klassen; M_VE:
  10 Kinder, 13 Klassen).
- Entry 97 (1.076.815 B) ist die Haupt-Klassenhierarchie
  (`Classes.skoo-bin`-Äquivalent, anderes Header-Format, nicht
  geparst). 371 Einträge sind DXBC-Shader, 83 Chunk-Einträge
  (u. a. 406 Metagame-XML, 421 PropertySets), 10 leer.
- **String-Literale** in den Expression-Trees:
  `0x04 <u16> 0x04 <u32 Länge> <Bytes>` (ASCII, kein NUL).
  Scan aller 711 Binaries: **49.537 Literale** in 704 Einträgen,
  299 eindeutige `$MISSION_*`-Keys, 218 `\Global\NIS\…`-Pfade,
  dazu Spawn-Namen (`SP_*`), `Settings_*`, Objective-IDs
  (`M_VE_GO_TO_FIRST_VENDOR` …) und Debug-Strings
  (`) _gameslice_main called` u. ä.).
- Literal-Reihenfolge = Klassen-/Routinen-Layout, **nicht**
  Spielreihenfolge. Spielreihenfolge: Definition-Kinder +
  Dependency-Graph; Objective-Reihenfolge: Objectives-XML.
- Symbol-Hash-Funktion weiterhin **unbekannt**: CRC32 (alle
  Varianten), FNV1/1a, DJB, SDBM, Jenkins, Murmur3, xxHash32
  über die bekannten Scriptclass-Namen (`VEMission` …) treffen
  keinen der 711 Erst-Hashes. Klassennamen kommen daher aus
  der Metagame-XML, nicht aus den Hashes.
- Expression-Opcodes (Invocation/Branch/Spawn-Semantik, Radien,
  Fail-Timer, Rewards) sind **nicht** dekodiert.

## Engine-Verdrahtung

Neues Modul `sdie::skookum`
(`engine/core/include/sdie/SkookumGameslice.hpp`):

- `parseGamesliceBinary()` — bounds-geprüfter Parser für ein
  dekomprimiertes Gameslice-Binary (Klassenanzahl, Symbol,
  Literale mit Klassifikation). Gegen echte Einträge verifiziert
  (372: 13 Klassen/805 Literale/25 Mission-Keys/3 NIS;
  220: 8/710/16/11; 567: 9/532/19/9; 183: 2/12/0/1).
- `missionDefinitions()` — **alle 83 `<mission>`-Definitionen** (FINAL-RESET-Korrektur: `RP_M_SU` ergänzt, s. FINAL-RESET-CAMPAIGN.md)
  der Metagame-XML (inkl. Demo/MP, nichts gefiltert):
  Scriptclass, Titel-Key (`$SGTITLE_…`), Kind-Gameslices in
  Spielreihenfolge, Prerequisites aus dem ausgelieferten
  Dependency-Hauptgraphen (666 Graphitems/626 Namen; doppelte
  Namen = mehrere UND-Voraussetzungen, z. B. `M_WED` braucht
  `R_NP_03` **und** `M_BTB`), Restore-/Complete-Marker und —
  wo identifiziert — Global.big-Entry des Skookum-Binarys
  (**41 von 83**, identifiziert über exakte Missionsnamen-
  Literale ≥10 Treffer bzw. Objective-/Settings-Literale:
  u. a. M_BSL→1037, M_HS→215, M_WTHK→937, M_TBH→408,
  M_CK1/2/3→362/652/60, Popstar/Hotshot-Teile s. u.).
  Damit ist die komplette Story-Kette (M_STARTER → M_WTHK →
  M_GU → M_VE → … → M_BSL) als Daten in der Engine, nicht nur
  die zwölf spielbaren Missionen.
- `missionBindings()` — die zwölf Story-Missionen an ihre
  echten Binaries gebunden, mit NIS-Szenen aus den
  `\Global\NIS\`-Literalen, der **vollständigen**
  Objective-Liste aus der Objectives-XML (XML-Reihenfolge,
  Name + `$`-Caption-Key) und den im Bytecode referenzierten
  FAIL/WARN-Keys (Fail-Bedingungen existieren in den Skripten,
  ihre Trigger-Semantik ist offen):

| Mission | Gameslice | Entry(s) | Objectives (XML) | NIS-Literale |
|---|---|---|---:|---|
| Vendor Extortion | M_VE | 372 | 23 | BULLY, OUTRO, INTRO |
| Night Market Chase | M_NMC | 220 | 10 | CHASE_INTRO2, CHASE_MID, CHASE_INTRO, CHASE_OUTRO, ARRESTED_INTRO + 5 GameMoments |
| Popstar Lead | C_PS | 183 (Start), 723 (PS1), 414 (PS2), 711 (PS3) | 56 | TENG_CASE_01_POPSTAR, Popstar1_Cops, POPSTAR_PICTURE_DEAL/EXECUTION |
| Amanda | M_AM | 380 | 10 | Amanda_BBC, Amanda_Temple, STORY_MID/OUTRO/INTRO |
| Club Bam Bam | M_BBC | 623 | 17 | BAMBAM_MID, BENNY_FLEE, BAMBAM_OUTRO, BAMBAM_INTRO |
| Not Ping / Pendrew's Bugs | M_PB | 665 | 16 | NIS_PENDREWS_BUGS_INTRO, PendrewsBugs_Thief, …_REST_SNEAK |
| Hotshot Lead | C_R | 658 (Start), 1015 (R2), 295 (R3/R4) | 39 | HotShotStart_RaceIntro/Outro, TENG_CASE_02_HOTSHOT, HOTSHOT_PICTURE |
| Uncle Po | M_UP | 886 | 13 | INTRO, ROLAND_HO, UnclePo_PatsyChase, MID_PT1–3 |
| Bride to Be | M_BTB | 1062 | 16 | MEET_PEGGY, INTRO, MID, MID_TITLECARD, MID_02, OUTRO |
| The Wedding | M_WED | 488 | 25 | INTRO, INTRO_PT2, OUTRO, FOYER, MID_WINSTON_DIES, PO_FLEES, MID_3, Wedding_Path |
| Mrs. Chu's Revenge | M_MCR | 934 | 17 | ARGUE, OUTRO_DEMO, OUTRO, INTRO |
| Meet the New Boss | M_TNB | 567 | 10 | INTRO, DEMO_MONTAGE, EscapeCops, MID, JACKIE_CAR, CHASE, TACKLE, OUTRO, BROKEN_NOSE |

  Korrekturen/Belege gegenüber `StoryMissions`:
  - `BOSSES_MEET_*`-NIS gehört zu **M_HS** (Hospital Shootout,
    Entry 215), nicht zu Meet the New Boss — TNB nutzt
    `NEW_BOSS_*` (Entry 567), wie im Code angenommen. ✔
  - Szenen im Code ohne Literal im Missions-Binary (aus
    AnimationNIS belegt, Abspielort offen): Amanda
    `STORY_WALKING`, Wedding `WEDDING_ATTACK`, Uncle Po
    `UNCLE_PO_PATSY` (stattdessen GameMoment
    `UnclePo_PatsyChase`), Popstar `POPSTAR_CASE_WEI`,
    Not Ping `TENG_CASE_03_NOTPING` (Briefing; das
    M_PB-Binary nutzt `NIS_PENDREWS_BUGS_INTRO`/`REST_SNEAK`).
  - Zusätzlich referenziert, im Code noch nicht enthalten:
    `BENNY_FLEE` (BBC), `BRIDE_TO_BE_MID_TITLECARD`,
    `MRS_CHUS_REVENGE_OUTRO_DEMO`, `DEMO_MONTAGE` (TNB,
    vermutlich Demo-Rest), GameMoments (Amanda_BBC/Temple,
    NightMarket*, Popstar1_Cops, HotShot*).
  - Ein Objective-Caption in der XML ist Klartext statt
    `$`-Key (`C_Return`); er wird **nicht** im Repo gespeichert
    (Caption leer), Text kommt zur Laufzeit aus Burhans Dateien.

## Gameplay-Objekte (Game.big)

- Census bestätigt: 4763 Chunks `0xE7F23AEE` in 5299 Entries,
  0 Decode-Fehler. Missions-Spawn-Sets liegen in **Entry 4180**
  (571 Gameplay-Chunks): `SP_M_VE_1/2`, `SP_M_BBC_1/2/3`,
  `SP_M_WED`, `SP_M_TNB`, `SP_M_SU`, `SP_M_TE`, `SP_M_POP(_2)`,
  `SP_M_SE_2`, `SP_MP_1`.
- Chunk-Aufbau (SP_M_*): 80-Byte-Header inkl. Name, bei +120
  Welt-BBox (min/max, Spielkoordinaten z-up wie NIS-Marker),
  danach Spawn-Punkt-Records (Position + Richtung als Floats,
  Record-Layout noch nicht vollständig dekodiert).
  `missionSpawnSets()` liefert Name + BBox aller 13 Sets,
  z. B. SP_M_VE_1 ≈ (980.5, −277.6, 18.2), SP_M_WED ≈
  (1085.7, −40.8, 14.6), SP_M_TNB ≈ (820.7, 9.3, 24.1).
  Echte Objective-Trigger-Volumen/Radien sind damit noch
  **nicht** ersetzt (StoryMissions-Platzhalter bleiben markiert).

## Offen / nächste Schritte

1. Expression-Tree-Opcodes dekodieren (Routinen-Header,
   Invocation-Symbole, Branch/Wait/Spawn) — Voraussetzung für
   echte Objective-Aktivierung, NIS-Timing, Fail-Bedingungen.
2. Symbol-Hash-Funktion identifizieren (dann Klassen-/
   Routinennamen direkt aus den Binaries statt über XML).
3. Entry 97 (Haupt-Hierarchie) und die 41 Missionen ohne
   identifizierten Entry zuordnen; Spawn-Punkt-Records und
   Trigger-Volumen in `0xE7F23AEE` dekodieren.
4. Rewards-PropertySets (Global.big Entry 421) — Schema offen,
   Zahlen werden nicht geraten (`kRewardsArePlaceholders`
   bleibt `true`).
5. Fehlende Story-Missionen (M_GU, M_SU, M_MB, M_SS, M_TG,
   M_CK1–3 …) als spielbare Missionen ergänzen; Katalog und
   Reihenfolge dafür liegen jetzt in `missionDefinitions()`.

Host-Tests: `sdie_skookum_tests` (Parser synthetisch + Katalog-
Invarianten), alle 5 CTest-Suiten grün. Nicht gepusht.
