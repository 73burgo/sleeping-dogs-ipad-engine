# FINAL RESET Kampagne/Missionen/Scripts/Cutscenes/Dialoge (Worker B, 24.12.2026)

Nur Metadaten (Namen, Keys, Indizes, Positionen, Counts) — keine
Assets, keine proprietären Texte im Repo, Gamefiles bleiben privat
in `~/workspace/sd-gamefiles/dropdrive/`. Alles unten wurde in
diesem Lauf frisch an Burhans eigenen Dateien (DE Steam 2012)
nachgezählt, nicht aus älteren Docs abgeschrieben. Regel:
**NO FAKE** — FOUND ≠ EXTRACTED ≠ CONVERTED ≠ INTEGRATED ≠
FUNCTIONAL ≠ VERIFIED (Gerät). Host-Tests sind nie VERIFIED.

## Inventar (frisch verifiziert)

| System | Bestand | Evidence |
|---|---|---|
| Global.big | 1.177 Entries, 1.177/1.177 dekodiert, 0 Fehler | BIX/QCMP-Scan |
| Skookum-Gameslices | 711 demand-geladene Binaries, 1.425 Klassen, 4.305.410 B, 49.537 String-Literale in 704 Entries, 7 Entries ohne Literale | Klassenanzahl 1–15 + Literal-Scan |
| Literal-Kinds | 362 eindeutige `$MISSION_*`/`$CASE_*`-Keys, 216 eindeutige `\Global\NIS\…`-Pfade, dazu Spawn-/Settings-/Audio-Literale | Klassifikation aller Literale |
| Haupt-Hierarchie | Entry 97, 1.076.815 B, anderes Header-Format, **nicht geparst (OPEN)** | Größen-/Header-Check |
| Metagame-XML | Entry 406: 283 Chunks `0x24D0C3A0`, alle QCMP-dekodiert; Roots: 101 `gameslices`, 99 `objectives`, 47 `scenesettingsgroup`, 8 `dependencygraph`, 8 `gameslice`, 6 `groups`, 2 `supportfiles`, 1 `event`, 11 ohne Root (Kommentare) | Chunk-Walk + XML-Scan |
| Missionen | **83** `<mission>`-Definitionen (nicht 82, s. Korrektur), 1.470 `<objective>` gesamt, 864 `<graphitem>` in 8 Graphen (Hauptgraph 666) | Regex-Census über alle 283 Docs |
| AnimationNIS.big | 433 Entries, 433/433 dekodiert | BIX/QCMP-Scan |
| UI.big | 2.103 Entries (Dialog-Tabellen `german_*` s. CAMPAIGN-INTRO.md) | BIX-Header |
| Intro-Kette | M_STARTER → M_WTHK (937) → M_GU (149) → M_VE (372) → M_NMC (220), 27 Slices, 65 Objectives (3+29+23+10), 20 NIS-Szenen | CampaignIntro + Bindings |

### Korrektur: 83. Mission `RP_M_SU`

Der Katalog hatte 82 Definitionen; die XML enthält 83.
`RP_M_SU` (Replay-Variante von M_SU, Scriptclass `SUMission`,
Kinder SU1–SU6, Restore `Locations-SU_spawn`, Complete
`EndLocations-M_SU`, Klartext-Titel wird nicht gespeichert,
kein Dependency-Graphitem) fehlte und ist jetzt ergänzt
(`missionDefinitions()` = 83, Test pinnt das). Ihr Skookum-Entry
ist nicht separat identifiziert (M_SU-Binary = Entry 860,
87× `M_SU`-Literal) → `globalEntry = -1`, ehrlich offen.
Identifizierte Entries bleiben 41 von jetzt 83.

## Skookum Expression-Analyse (neu, Census statt Interpreter)

Knoten-Framing empirisch über alle 711 Binaries verifiziert:
**Tag u8 + u16 Source-Index + Payload**. String-Literal =
`04 <u16> 04 <u32 Länge> <Bytes>`. Der u16 steigt monoton
innerhalb einer Routine und setzt 2.393-mal zurück
(Routinen-Grenzen). Verifizierte Muster:

- **Invocation-Argument**: Literal nach `ff ff ff ff 00 00`
  (4.460×), `ff ff ff ff 01` (9.159×) — Argument eines
  `0x0e`-Invocation-Knotens.
- **Block-Anfang**: `05 <u16-1> 00 03 00` vor dem Literal
  (3.979×) — erste Anweisung eines `0x05`-Block-Knotens.
- **Concat/Print-Operator**: Literal gefolgt von exakt
  `0e <u16> 00 01 47 bf 8a f0 ff ff ff ff` (4.003 von 4.155
  `0x0e`-nach-String-Fällen) — Debug-Print-Verkettung
  `"  (" + Name + ") _gameslice_main called\n"`.
- **Identifier-Knoten**: `03 <u16> 25 ef 34 40` (9.616×,
  Symbol `0x4034EF25`, vermutlich `this`/Gameslice — Semantik
  **nicht bewiesen**).
- **Nicht-String-Literale (Kandidaten)**: `04 <u16> <kind>
  <4 B Payload>` mit kind 2 = Integer, 3 = Float32
  (z. B. `00 00 40 40` = 3.0), 6 = Symbol (z. B.
  `e7 64 a8 e0` in Debug-Routinen). Nur verankert gezählt
  (Count-Byte/Invocation-Head davor, bekannter Tag danach);
  bleiben Kandidaten, bis die volle Grammatik dekodiert ist.
- Klassen-Header: cc=1 (481 Entries) meist
  `Symbol, 0, 0, 0, Routinen…`; Container-Klassen (cc≥3,
  176 Entries) tragen den Member-Block `… 01, 00 8d 61 19 50 …`.
  Symbol-Hash-Funktion weiterhin **unbekannt (OPEN)**.

Code: `parseGamesliceBinary()` liefert jetzt `sourceIndex` +
`context` je Literal sowie `sourceIndexResets`,
`invocationArgumentCount`, `blockFirstCount`,
`concatOperatorCount`, `int/float/symbolLiteralCandidates`.
Gegen echte Binaries geprüft (Harness, Payloads nur in /tmp):
Entry 183 (2 Klassen, 12 Literale, 7 Invocation-Args,
2 Block-Anfänge, 3 Concat, 1 Reset), 937 (650 Literale),
220 (710), 372 (805). **Kein Interpreter**: Invocation-/
Branch-/Wait-/Spawn-Semantik, Fail-Timer und Radien sind
weiterhin **OPEN** — das ist die ehrliche Blockade für echte
Objective-Aktivierung aus dem Bytecode.

## Mission-Trigger/Objective-Aktivierung + Intro-Pfad (neu)

Neues Modul `sdie::campaign`
(`engine/core/include/sdie/CampaignRuntime.hpp`):

- `introObjectiveChain()`: 65 Objectives in Missionsreihenfolge
  (WTHK→GU→VE→NMC), XML-Reihenfolge je Mission. WTHK/GU mit
  Indicator/Blip aus der Objectives-XML; VE/NMC nur Name +
  `$-Caption` aus den Bindings.
- Trigger-Typen ehrlich getrennt: `ReachIndicator` nur wo die
  XML einen Indicator nennt; alles andere `ScriptGated` mit
  `blockedReason` (Bytecode OPEN). VE/NMC sind komplett
  ScriptGated, weil Indicator-Daten dort noch nicht extrahiert
  sind.
- `IntroRuntime`-State-Machine: startet bei `STARTER_1` ohne
  aktives Objective (blocked awaiting script), Slice-Wechsel
  wird verweigert solange Missions-Objectives offen sind
  (außer explizites Script-Event), falsche Indicator-/
  Objective-Namen ändern nichts, kein Timer-/Distanz-Fake.
  ScriptGated-Objectives schließen nur per
  `scriptObjectiveDone(name)` — das Modell für den künftigen
  Interpreter; die App darf diese Events nicht synthetisieren.
- `introSpawnPlan()`: „Neues Spiel" startet am Original-Intro
  statt Night-Market-Free-Roam: Slice `STARTER_1`, Restore
  `WTHKMission-Restore_1_Intro`, NIS `GAME_INTRO_OPENING`,
  Anker = NIS-Marker-Zentrum (−1804.14, −1637.19, 8.46),
  WTHK-Force 23:30 `heavyrain`. `headingKnown=false`,
  `nisPlayable=false` — Spawn-Pose und NIS-Playback sind
  **OPEN**, der Anker ist kein verifizierter Player-Spawn.

## Status pro System (NO FAKE)

| System | Status | Gap |
|---|---|---|
| Missionskatalog 83 + Reihenfolge | FOUND+EXTRACTED+CONVERTED+HostTested | 42 Entries unidentifiziert, Entry 97 offen |
| Objectives Intro (65) | FOUND+EXTRACTED+CONVERTED+HostTested | Caption-Hash, Aktivierungsreihenfolge = Bytecode OPEN |
| Skookum-Literale + Expression-Census | FOUND+EXTRACTED+CONVERTED+HostTested | Kein Interpreter; Branch/Wait/Spawn/Fail OPEN |
| Objective-Aktivierung Runtime | CONVERTED+HostTested, **nicht INTEGRATED** | PlayableGameView nutzt weiter die erfundene 4-Ziel-Kette; Indicator-Positionen (Game.big-Trigger) OPEN |
| Intro-Spawnplan | CONVERTED+HostTested, **nicht INTEGRATED** | Pose/Heading + NIS-Player OPEN; App spawnt weiter Night Market |
| NIS-Szenen/Dialoge/Audio | wie CAMPAIGN-INTRO.md | Trigger-Timing, Cue→Untertitel-Key OPEN |
| Spielbares Intro-Gameplay | **OPEN+PLACEHOLDER** | WTHK/GU-Gameplay, Fail/Checkpoint/Save fehlen |

## Tests

- Neu: `sdie_campaign_tests` (Kette 65, Spawnplan, State-Machine
  inkl. Ablehnungen, Census synthetisch, RP_M_SU).
- `sdie_skookum_tests` auf 83 Definitionen aktualisiert.
- Frischer Host-Build `/tmp/sdie-build-b`: **10/10 CTest-Suiten
  grün** (inkl. fremder neuer world-Suite). Swift nicht
  kompiliert (kein Xcode auf der VM), Bridge nur gelinkt.
  Nicht gepusht.

## Nächste echte Schritte

1. Expression-Grammatik vollständig dekodieren (Invocation-
   Receiver/Args, Branch/When/Sync, Identifier-Symbole) →
   Interpreter-Skelett für `_gameslice_main`-Routinen.
2. VE/NMC-Indicator-Daten aus Objectives-XML nachziehen +
   Game.big-Trigger-Volumen (`0xE7F23AEE`) dekodieren →
   ReachIndicator mit echten Positionen.
3. CampaignRuntime in PlayableGameView verdrahten und die
   erfundene 4-Ziel-Kette entfernen (erst dann INTEGRATED).
4. Loc-Key-Hash identifizieren (Caption → DE-Text direkt).

## Update 24.12.2026 (spät): Gameplay-Objekte + VE/NMC-Indikatoren + NIS-Kamera-Inventar

Alles frisch an Burhans Dateien nachgelesen (Global.big 406,
Game.big 4180, AnimationNIS.big), keine Assets/Texte im Repo,
nicht gepusht, kein Geräte-Build.

### Gameplay-Objekte `0xE7F23AEE` dekodiert (Translator)

Neues Core-Modul `sdie::gameplay`
(`engine/core/include/sdie/GameplayObjects.hpp`): parst einen
Gameplay-Chunk aus den Nutzer-Bytes zur Laufzeit. Format:
Name @+44, Count @+92, BBox @+120, self-relative Offset-Tabelle
(Basis 240, Locations 256) auf `0x24`-Records, Name-Hash @+8
(Symbol-Hash-Funktion weiter **OPEN** — CRC32/FNV/DJB/SDBM/
Jenkins/Murmur3/xxHash32 gegen bekannte Paare geprüft, kein
Treffer), Transform = validierter Kandidat (Unit-Quaternion
xyzw + Position in BBox+60 m), Record-Strings (Charakter/
Behaviour/Trigger/Corona; Trigger-Name steht direkt hinter der
Position, z. B. `WTHK`, `M_VE_START`).

Offline-Harness mit dem C++-Parser gegen alle Sets aus
Game.big Entry 4180: **571/571 Sets parsen (12 leer),
15.197 Objekte, 15.176 mit Transform** (GU 111/111, VE 139/139,
NMC 130/130, WTHK 373/373, ProgressionTriggers_Missions 42/42,
Locations 416/416, EndLocations 169/169). Status:
FOUND+EXTRACTED+CONVERTED+HostTested, **nicht** ins Gameplay
verdrahtet, nicht geräteverifiziert.

### Identifizierte Intro-Anker (String im Record)

`sdie::campaign::introAnchors()` — Position/Quaternion aus dem
Record, Identifikation nur über den String, MrsBao→Tee-Vendor
als `inferred` markiert:

| Anker | Set | # | Position (Game-Space, z-up) |
|---|---|---:|---|
| WTHK (Trigger) | ProgressionTriggers_Missions | 29 | (1246.13, −249.43, 9.07) |
| GU_1 (Trigger) | ProgressionTriggers_Missions | 0 | (1212.01, −243.63, 9.08) |
| M_VE_START (Trigger) | ProgressionTriggers_Missions | 7 | (926.77, −225.34, 16.24) |
| Jackie (Spawn) | GUMission | 3 | (1059.12, −41.17, 14.86) |
| Conroy (Spawn) | GUMission | 19 | (894.78, −212.96, 16.10) |
| MrsBao (Spawn, inferred) | GUMission | 25 | (1075.75, −131.70, 18.29) |
| Peddler (Spawn) | NMCMission | 8 | (976.81, −291.80, 18.10) |

`markerAnchorForObjective()` liefert nur für Objectives mit
identifiziertem Indikator-Objekt einen Anker (WTHK, M_GU_001/002/
006/016, Apothecary/Tee, M_VE_START, M_NMC_TALK_TO_PEDDLER);
Naz/Ming/VE-Vendors bleiben ohne Marker — kein erfundener Punkt.
Das sind Open-World-Trigger/Spawns, **nicht** der Intro-
Player-Spawn (Pose weiter OPEN, Spawnplan unverändert ehrlich
blockiert; App spawnt weiter Night Market).

### VE/NMC-Objectives: Indikatoren aus der XML

Objectives-XML (Entry 406) für VE/NMC nachgezogen:
**VE 19/23, NMC 7/10 mit Indikator/Blip/Corona**
(z. B. `VEMission-KwanVendor:spawn`/`social`,
`NMCMission-Ming:spawn`/`enemy_noncombat`); ohne Indikator
bleiben ScriptGated (VE 4, NMC 3; gesamt 25/65 ScriptGated,
40/65 ReachIndicator). `M_GU_015` hat zwei Enemy-Indikatoren
(`indicator2`). Aktivierungsreihenfolge/Timing bleibt Bytecode
(OPEN), Caption-Hash bleibt OPEN.

### NIS-Kamera: Inventar ja, Playback nein

Alle 20 Intro-Szenen haben einen `*_CAMERA`-Clip im
AnimationNIS-Entry (`introNisCameraClips()`, inkl. Clip-Counts;
GAME_INTRO3 zusätzlich CAMERAINTON/OFF, CHASE_MID heißt
`NIS_CHASE_MID_Camera`). Ehrliche Blockade: VE-Kamera-Clip
samplet über HavokAnim auf Position ≈ (0.24, 0.02, 0.01) mit
konstanter Quaternion — kein Welt-Transform ohne
Marker-/Actor-Space; GAME_INTRO_OPENING Kamera- **und**
Wei-Clip scheitern im Parser („scalar spline truncated“,
111 s/3331 Frames/3 bzw. 123 Tracks). Keine Fake-Kamera.
Dialog-Cue-Timing ist bereits über GameAudio integriert
(WEM-Cues), Cue→german_NIS-Key weiter OPEN; die erfundene
35 s/70 s-Untertitel-Schaltung in PlayableGameView bleibt
als PLACEHOLDER markiert.

### Korrekturen am Altstand

- Die „erfundene 4-Ziel-Kette“ existiert in PlayableGameView
  nicht mehr („No invented mission chain“); Status-Tabelle in
  CampaignIntro entsprechend korrigiert. Story-Button springt
  aber weiter direkt in die VE-NIS am Night Market.
- Swift: nur Diagnose-Zeile im Dev-Menü (Counts über neue
  `sdie_campaign_*`-Bridge), nicht kompiliert (kein Xcode auf
  der VM), nicht geräteverifiziert.

### Nächste echte Schritte (aktualisiert)

1. Havok-Spline-Parser für GAME_INTRO-Clips fixen
   („scalar spline truncated“) + NIS-Marker-/Actor-Space
   verstehen → echte NIS-Kamera statt Inventar.
2. Symbol-Hash knacken oder Skookum-Symbol-Literale zuordnen
   → Naz/Ming/Vendor-/Restore-Objekte identifizieren.
3. CampaignRuntime + Anker in PlayableGameView verdrahten
   (Objective-HUD/Marker nur wo identifiziert), Intro-Spawn
   erst mit verifizierter Pose.
4. Skookum-Expression-Grammatik → Aktivierung/Fail/Timing.
