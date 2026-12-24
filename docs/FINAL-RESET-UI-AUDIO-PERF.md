# FINAL RESET — UI / HUD / Minimap / Menü / Fonts / GFx, Audio, Touch, Performance (Worker D)

Stand: 24.12.2026 abends Europe/Berlin. **Nichts gepusht, keine IPA gebaut,
keine Spieldateien ins Repo.** Alle Zahlen unten sind auf dem Host an
Burhans echten Dateien (`~/workspace/sd-gamefiles/dropdrive`, nur gelesen)
oder per Host-Test gemessen — nicht vom iPad. Swift/Metal konnte auf dem
Host nicht kompiliert werden (kein `swiftc`/`xcodebuild`): Swift-Änderungen
sind code-geprüft, aber **nicht compile- oder geräteverifiziert**.

Status-Skala: FOUND → EXTRACTED → CONVERTED → INTEGRATED → FUNCTIONAL →
HOST-TESTED → VERIFIED (Gerät). VERIFIED ist hier nichts.

## 1. Evidence (echte Dateien, 24.12.2026)

### GFx / UI.big
- Alle **88 GFx-Movies** (Chunk `0x442A39D9`) parsen mit `GfxMovie`:
  **88/88 success**, Stage durchgehend **25600×14400 Twips = 1280×720 pt**,
  **30 fps**, alle mit End-Tag.
- Summen: 4.730 Exports, 17 Fonts / 6.025 Glyphen, 769 EditTexts,
  3.014 Sprites, 2.753.650 Byte ActionScript (nicht ausgeführt).
- **Placements: 30.505 gesamt** = 1.111 Root-PO2 + 28.033 Sprite-PO2 +
  37 Root-PO3 + 1.324 Sprite-PO3 (Tag-Histogramm exakt getroffen),
  dazu 1.117 RemoveObject2 in Sprites. Vor diesem Fix lieferte der Parser
  nur die 1.111 Root-Placements — **~96 % des Original-Layouts fehlte**.
- Beispiele: Hud 2.649 Placements / 167 Sprites / 247 Exports / 29 EditTexts;
  MainMenu 78 / 22; PauseMenu 25 / 49; WorldMap 1.045 / 118;
  Options_Audio 336 / 61; MinimapIcons 352 / 82; GfxFontLib 5 Fonts /
  647 Glyphen; FontsEnglish 3 Fonts / 1.387 Glyphen.
- Font-Namen in den Movies: DINCondensedTT, Proxima Nova Lt Cyr,
  Magistral Medium, HKBody, Arial, Lucida Console_10pt_st, NPGothIWA-Md
  (+ 1 leerer Name). **Keiner davon wird in der App gerendert** (s. §3).

### Audio / SFX.pck
- HIRC-Index: **656 Banken, 35.155 Objekte, 2.750 Events** aufgebaut.
- Alle Katalog-Events lösen zu ≥1 Sound auf: Long-Form (Menü
  `PLAY_MUS_FE_LIC`, Pause `Play_mus_pause`, Loading
  `play_mus_loading_lp_01a`, Score a–e, Ambient `PLAY_AMB_CITY_2` = 2 Layer,
  Wind) und alle 19 Gameplay-Cues (Footstep, Kampf, UI, Tür, Stings).
  Stop-Events `Stop_mus_fe_lic` / `stop_mus_pause` / `stop_mus_score`
  existieren als Stop-Aktionen (Typ 1).
- **Radio-Negativbeweis**: `mus_radio_station_0`, `play_mus_radio`,
  `Play_radio`, `stop_mus_radio`, `play_radio_station` lösen alle zu
  **0 Sounds / 0 Aktionen** auf. Es gibt kein verifiziertes Radio-Start-Event;
  Radio bleibt stumm statt erfunden (Katalog liefert `nullptr`).

### Tests
- Host Release: `sdie_ui_audio_tests`, `sdie_wwise_tests` (138 Checks),
  `sdie_core_tests` bestanden. Volle Suite: 9/10 — `sdie_campaign_tests`
  („invocation argument context“) stammt von einem parallelen Worker
  (Dateien während der Session neu entstanden), nicht aus diesem Teil;
  nicht angefasst.
- ASan/UBSan (`-fno-sanitize-recover=all`, `detect_leaks=0` wegen
  LSAN/ptrace-Umgebung): UI/Audio- und Wwise-Suite bestanden.

## 2. Fixes in diesem Teil (beweisbar, keine Fake-Buttons)

### GFx-Parser (`GfxMovie.hpp/.cpp`) — HOST-TESTED
- DefineSprite-Timelines werden **rekursiv** geparst (Tiefen-Cap 16);
  Placements tragen `spriteId` (0 = Root), Frame pro Timeline.
- **PlaceObject3** (Tag 70) geparst (Flags, ClassName, Character, Matrix,
  ColorTransform-Skip, Ratio, Instanzname).
- **RemoveObject2** (Tag 28) als `removals` gesammelt (Depth/Sprite/Frame)
  — Voraussetzung, eine Timeline zu einem Frame auszuwerten statt alles
  zu stapeln.
- Erfolg nur noch mit **End-Tag** und nicht-leerer Stage; abgeschnittene
  Movies melden Fehler statt still Teil-Layout als Erfolg. GFx-Custom-Tags
  1000/1009 werden gezählt (`gfxCustomTagBytes`), nicht ausgeführt.
- Host-Tests: synthetisches Sprite + PO3 + Removal + Missing-End.

### Audio (`GameAudio.swift`, `AudioPlayback.cpp`) — Core HOST-TESTED, Swift unkompiliert
- **Engine-Lautstärke-Bug**: `applyCategoryVolumes` überschrieb die
  Layer-Lautstärke ohne den Divisor aus `startEngineLoop` → Motor wurde
  beim ersten Slider-/Speed-Update bis 4× lauter (Clipping). Divisor ist
  jetzt Zustand und wird überall verwendet.
- **Stop-Matching-Bug**: `stop_mus_score` sollte `Play_mus_score_a..e`
  stoppen, `hasSuffix("mus_score")` matchte aber nie → Score-Loops liefen
  weiter. Matching jetzt exakt/Suffix/`needle + "_"`.
- **Long-Form-Doppelstart**: gleicher Kind zweimal (Menü-Reentry,
  `enterGame`) stapelte doppelte Loops. `activeLongForm`-Guard; Musik-Kinds
  teilen `musicNode`, Start eines Musik-Kinds deaktiviert die anderen.
- **Loop-Pool getrennt**: Ambient/Score/Wind lagen auf dem Cue-Pool; ein
  Footstep konnte irgendwann die Ambient-Node stehlen und sie stumm
  schalten. Eigener 4-Node-Pool für Loops.
- **Dialog-Race**: langsamer Hintergrund-Decode konnte nach Stop/
  Ordnerwechsel/neuerem Dialog trotzdem abspielen. Generations-Zähler in
  Start/Stop/Attach.
- **Cache-Cap in Bytes** (~96 MB, Einzel-Buffer >32 MB werden gespielt,
  nicht gepinnt) statt nur Anzahl (128 lange Musik-Buffer = GB-Gefahr);
  PCK-URL-Cache statt Ordner-Enumeration bei jedem Cue-Cache-Miss.
- Settings beim Laden geclampt/NaN-sicher; `gain()` NaN-sicher;
  3D-Cue nutzt die Katalog-Kategorie statt hart `.sfx`.
- Core: `distanceGain` mit min ≥ max lieferte Voll-Gain jenseits max und
  dividierte durch ≤0 — gefixt; `FootstepCadence`/Stride NaN-sicher
  (NaN-Delta vergiftete den Akkumulator dauerhaft).

### UI / Overlay (`ContentView.swift`, `AdaptiveTouchHUD.swift`)
- **Overlay-Pause**: Karte, HUD-Editor, Dev-Menü, Hauptmenü, Press-Start,
  Loading, Textur-Galerie und Game-Data-Panel pausieren jetzt das
  Gameplay-Update. Vorher lief die Welt (NPCs, Verkehr, Story-Timer)
  hinter Karte/Menü weiter.
- Dev-Menü-Button heißt ehrlich „Radio (offen)“; Status-Text sagt
  „Radio-Event nicht verifiziert (offen)“.
- Touch: `releaseAll()` bricht einen ausstehenden Story-Pulse ab
  (feuerte sonst in den nächsten Modus/Editor-Zustand).

### Performance (`PlayableGameView.swift`, `FrameStats`, `DynamicResolution`)
- **Ehrliche Frame-Times**: Dev-HUD zeigt jetzt FPS **und** Ø ms, Worst ms
  und 1%-Low-FPS über die letzten 240 Gameplay-Frames. Vorher nur
  30-Frame-Ø-FPS — ein 100-ms-Hänger pro Sekunde wäre unsichtbar gewesen.
- Pause rendert mit 10 Hz statt 60 Hz (Akku/Hitze); Pause-/Overlay-Frames
  sind aus Stats **und** Governor ausgeschlossen — vorher hätte das
  10-Hz-Pause-Rendern als „10 FPS“ SSAO/Skala für den Resume degradiert.
- Shadow-Half-Rate-Parität nutzt einen nie zurückgesetzten Frame-Zähler
  (vorher der alle 30 Frames resettete `frameCount`).
- Core `FrameStats`: `percentileFrameTimeMilliseconds` (p95) +
  `framesOverBudget` (60-FPS-Budget) ergänzt, host-getestet
  (95×16 ms + 5×50 ms: Ø ~56 FPS, aber Worst 50 ms, 5 über Budget,
  1%-Low <25).
- Core `DynamicResolutionController`: NaN-Frame/Parameter vergifteten den
  geglätteten Wert für immer (alle Vergleiche falsch, nie wieder
  Anpassung). Eingaben werden jetzt sanitisiert, host-getestet.

## 3. Status pro Komponente

| Komponente | Status | Ehrlich |
|---|---|---|
| GFx-Container/Parser | EXTRACTED + HOST-TESTED | 88/88 Movies, alle Placements inkl. Sprites/PO3/Removals, Fonts/EditTexts/Exports. **Nicht in Swift verdrahtet** (`sdie_gfx_movie_summary` wird nirgends aufgerufen), kein Renderer, kein ActionScript (2,75 MB), GFx-Tags 1000/1009 nur gezählt. |
| Fonts | EXTRACTED (Parser) | Glyphen/Advances aus GfxFontLib/FontsEnglish lesbar, aber App nutzt überall Systemschrift. Original-Font-Rendering offen. |
| Hauptmenü/Pause/Loading | INTEGRATED (SwiftUI) | Echte UI-Texturen + echte DE-Strings per Key, Buttons alle verdrahtet (Weiter nur mit echtem Save, Laden = Save-Slot, Optionen/Statistik echte Werte). Layout ist SwiftUI-Augenmaß, **nicht** GFx-Layout; Press-Start nutzt injiziertes Cover (`SleepingDogsCover` nicht im Repo, ohne Injektion leer) statt `fe_press_start_loop.bik` (kein BIK-Decoder). |
| HUD | INTEGRATED (SwiftUI) | Objective aus Save/Story-Keys, Geld aus Save, Counter-Prompt Original-String, Pause-Button echt. Face-Bogen: Startwert 0,25 und Zuwächse (+0,15/+0,25) sind **erfunden**; Geld-Boni (+250/+1000) und Info-Texte („Block!“, „Treffer!“) sind Engine-Texte, nicht Original. Health/Waffe/Heat/XP-Anzeige wie Original offen. |
| Minimap/Karte | FUNCTIONAL (Basis) | Echte MMAP_CHIP-Tiles, gefittete Transform, Objective-/Wegpunkt-Blip mit Ring-Clamp, Tap setzt Wegpunkt. Kein GPS-Routing, keine Polizei-/POI-Blips, Nord fest (Karte rotiert nicht), Legende zeigt Icons (Fall/Versteck/Rennen/Gefallen), für die es **keine Blips gibt** — Legende verspricht mehr als die Karte zeigt. Aufhellung der Tiles ist Engine-Anpassung. |
| Lokalisierung DE | FUNCTIONAL (Teilmenge) | Tabellen atomar geparst, Kollisionen first-wins, Markup/Entities gestrippt, UTF-8-sicheres Truncation (host-getestet). Nur Teilmenge der Keys genutzt; Fallback-Strings im Code sind die Originaltexte. |
| Touch-HUD adaptiv | INTEGRATED | 3 Modi aus echtem Spielzustand, jeder Button auf echte Aktion (Combo-Hold, Ziel-Lock-on, kein Fake-Schießen/Reload), Editor mit Clamp/Min-Touch 44 pt/kritischen Controls, Multitouch-Design (eigene Gesten + simultane Kamera). Multitouch selbst nur auf Gerät prüfbar. „Stadt“-Button ist ein Distrikt-Teleport (Engine-Cheat, kein Original-Button). |
| Kamera-Touch | INTEGRATED | 360°-Orbit + Pitch auch beim Laufen/Fahren (Code), Wand-Pull-in. Kein Pinch-Zoom. Geräte-Verifikation steht aus (2.2-Befund war: nur im Stand frei). |
| Audio-Settings | INTEGRATED | Original-Kategorien Musik/Dialog/SFX/Radio + Engine-Master, persistiert, wirken auf laufende Nodes. Radio-Slider ist Original-Option, aber ohne Radio-Wiedergabe (s. u.). |
| Musik/Ambient | INTEGRATED | Verifizierte Events, Loop-Pool, Doppelstart-Schutz, Stop-Events. Kein originales Musik-System (Zonen/RTPC/Score-Trigger sind Engine-Auswahl; Score nur Dev-Button). |
| Dialog/NIS | INTEGRATED (Teilmenge) | Echter 6ch-Stream, Center-Downmix, Cue-Zeiten/-Labels aus WEM, Musik-Ducking. Nur Dev-Button startet den VE-Intro-Stream; Story-Button spielt **kein** Dialog-Audio, Untertitel sind 3 Zeilen mit erfundenem 35/70-s-Timing, Cue→DE-Text-Mapping offen. Cue-Timer sind Wanduhr, keine Audio-Clock (Pause/Interruption desynchronisiert). |
| 3D-Audio | CONVERTED | Distanz-Gain + Equal-Power-Pan im Core host-getestet, aber **kein Aufrufer** nutzt die 3D-`playCue`-Variante im Gameplay; Original-Attenuation/RTPC nicht dekodiert. |
| Radio | OPEN (ehrlich stumm) | Kein verifiziertes Start-/Station-Event in den Banken (Negativbeweis §1). Kein Sound erfunden. Stationswechsel/Switch (`mus_radio_station_%d`) undekodiert. |
| Fahrzeug-Audio | INTEGRATED | Engine-Blend-Layer geloopt, Pitch/Volume nach Speed, Tür-Cues. RPM-RTPC-Crossfade der Layer offen. |
| Performance-Governor | INTEGRATED | SSAO-Drop → Skala bis 0,65 → Recovery mit Hysterese, MSAA 2×, Shadow-Half-Rate, Sektor-Culling. **Kein Geräte-FPS-Wert für aktuellen Stand**; letzter Wert 59 FPS in 2.2.0 bei fast leerer Stadt. „60 FPS“ ist Ziel/Budget, kein Fakt. |
| Frame-Time-Reporting | INTEGRATED + Core HOST-TESTED | Ø/Worst/1%-Low im Dev-HUD, p95/Over-Budget im Core. Raw-Dt bei 1 s gedeckelt (Hänger >1 s werden als 1 s gezählt). |

## 4. Offen / blockiert (priorisiert)

1. **GFx in die App verdrahten**: GFx-Chunks in `GameDataImport`
   extrahieren (wie `german_*`), Layout aus Placements+Sprites komponieren
   statt SwiftUI-Augenmaß, Fonts aus GfxFontLib rendern. Erst dann darf
   „Original-UI“ behauptet werden. ActionScript-Verhalten (Listen,
   Tweens, Localizer) bleibt der große offene Block.
2. **Geräte-Verifikation** (blockiert alles VERIFIED): Swift-Compile per
   CI, dann iPad-Test: Multitouch (Combo halten + Kamera + Stick),
   Kamera beim Laufen, Minimap-Blips, Audio-Lautstärken/Doppelungen,
   Frame-Times im Dev-HUD (Ø/Worst/1%-Low + Scale) nach 5 min Stadt.
3. **Radio**: Switch-/State-System der Banken dekodieren oder Radio
   dauerhaft als offen führen. Kein Ersatz-Sound.
4. **Dialog**: Story-Button an echten Dialog-Stream + Cue→DE-Untertitel
   koppeln; Cue-Timing an Audio-Clock statt Wanduhr.
5. **3D-Audio verdrahten** (NPC-/Kampf-/Verkehrs-Cues mit Position) oder
   als ungenutzt führen.
6. **Erfundene HUD-Werte** ersetzen: Face-Start/Zuwächse, Geld-Boni,
   Info-Texte, Karten-Legende ohne Blips, „Stadt“-Teleport-Button als
   Cheat kennzeichnen oder entfernen.
7. **HIRC-Aufbau synchron auf Main-Actor** beim ersten Event: kann einen
   Frame-Hitch kosten; Async-Warmup braucht Thread-Safety-Klärung des
   Index. Buffer-Decode (außer Dialog) ebenfalls synchron pro Cache-Miss.

## 5. Geänderte Dateien (Worker D)

- `engine/core/include/sdie/GfxMovie.hpp`, `engine/core/src/GfxMovie.cpp`
- `engine/core/include/sdie/FrameStats.hpp`, `engine/core/src/FrameStats.cpp`
- `engine/core/src/DynamicResolution.cpp`
- `engine/core/src/AudioPlayback.cpp`
- `tests/unit/UiAudioTests.cpp`
- `apps/ipad/GameAudio.swift`, `apps/ipad/ContentView.swift`,
  `apps/ipad/PlayableGameView.swift`, `apps/ipad/AdaptiveTouchHUD.swift`
- `docs/FINAL-RESET-UI-AUDIO-PERF.md` (diese Datei)

Nicht gepusht. Keine Spieldateien, keine proprietären Assets im Repo.
