# SYSTEMS RECONSTRUCTION — Foundation 1.0 (Aufgabe D)

Stand: 24.12.2026, ~21:40 Europe/Berlin. **Nichts gepusht.**
Audit-Basis: Code im Tree (live, Parallel-Worker aktiv — Zeilennummern
können driften), Burhans echte Dateien in
`~/workspace/sd-gamefiles/dropdrive` (nur gelesen, nichts kopiert),
Host-Build/Tests auf dieser Maschine. Swift/Metal ist hier **nicht**
kompilierbar (kein `swiftc`/`xcodebuild`): alles Swift-seitige ist
Code-Audit, nicht Compile- oder Geräte-Beweis. Letzter Geräte-Befund
bleibt 2.2.0 (59 FPS, Stadt leer, Kamera eingeschränkt) — negativ.

Status-Skala (durchgehend): `FOUND → EXTRACTED → CONVERTED →
INTEGRATED → FUNCTIONAL → HOST-TESTED → VERIFIED` (VERIFIED = auf
Burhans iPad gesehen). Nichts in diesem Dokument ist VERIFIED, außer
wo es ausdrücklich steht.

## 0. Architekturprinzip v1.0 (verbindlich)

**Burhan hat das Sagen. Diese Engine ist eine Übersetzer-/Converter-
Schicht über Burhans eigenen Spieldateien — sonst nichts.**

1. Jeder sichtbare/hörbare Inhalt muss aus Burhans Dateien stammen
   (Archive, Skripte, Tabellen, Texte, Audio) oder als reine
   Übersetzungstechnik (Parser, Decoder, Metal-Renderer, Input-
   Abbildung) erkennbar sein.
2. Eigene erfundene Inhalte (Story, Missionsziele, Rewards, Texte,
   Platzhalter-Stadt, prozedurale Texturen als Welt, erfundene
   Verhaltenswerte) werden **entfernt oder deaktiviert**, nicht
   weitergebaut. Wo ein Originalsystem noch nicht dekodiert ist,
   bleibt die Stelle leer/stumm und wird als Lücke benannt — kein
   Fake-Ersatz (Beispiel bereits umgesetzt: kein Radio, weil kein
   verifiziertes Radio-Event existiert; keine NPCs ohne echte Lanes).
3. COMPAT-Werte (unvermeidliche Näherungen, z. B. Crowd-Dichte,
   Kampf-Timings) sind nur als markierte, ersetzbare Konstanten
   erlaubt, bis die Originaldaten dekodiert sind. Sie dürfen nie als
   „Original“ verkauft werden.
4. Sample ≠ komplett: Ein System gilt nur für den Teil als
   CONVERTED/INTEGRATED, der an der Gesamtmenge gemessen wurde
   (siehe Inventar §2). Hochrechnungen werden als solche benannt.
5. Keine Piraterie, kein geleakter Code, keine DRM-Umgehung, keine
   proprietären Assets im öffentlichen Repo. Spieldateien bleiben
   lokal / werden lokal in die IPA injiziert.

### 0.1 Externe Referenzen — nur Referenz, kein Code

- **SDmodding** (github.com/SDmodding, TheoryEngine, SDK,
  docs.sdmodding.win): Architektur-/Technikreferenz für die
  Definitive Edition unter Windows, archiviert, **keine klare
  Lizenz** → kein Code, keine Assets, keine Tabellen daraus
  kopieren. Nur Ideen/Formate als Forschungs-Hinweis, dann an
  Burhans 2012-Dateien selbst verifizieren. DE ≠ 2012-Original:
  Offsets/Strukturen sind nicht übertragbar, ohne sie hier neu zu
  beweisen.
- **EliteMV (Android, DE)**: inoffizieller ARM64-Port mit
  Vulkan/DXVK+Turnip-Hinweisen, Adreno-fokussiert, DE+DLC-Bundle
  (~15 GB) aus Piraterie-Quelle → **nicht herunterladen, nichts
  kopieren, keine Binaries/Assets übernehmen.** Einzige erlaubte
  Technik-Lehre: nativ ARM64 + Graphics-Translation statt Emulator
  ist der tragfähige Weg; fürs iPad ist das Analogon unser eigener
  Metal-Übersetzer. DE-Inhalte (DLC, HD) sind nicht Burhans
  2012-Original und werden nicht nachgebaut.
- Gleiches gilt für OpenMW, re3/reVC u. ä.: Referenz, kein Code.

## 1. Neustart v1.0 — Version

Gesetzt in diesem Teil (alle Definitionsstellen, synchron):

| Stelle | Alt | Neu |
|---|---|---|
| `CMakeLists.txt` `VERSION` | 2.9.0 | **1.0.0** |
| `CMakeLists.txt` `SDIE_BUILD_NUMBER` | 36 | **37** (fortlaufend, Feather-Update) |
| `engine/core/src/EngineInfo.cpp` `engineVersion()` | 2.8.0 (Drift!) | **1.0.0** |
| `EngineInfo.cpp` `milestoneName()` | „Milestone 23 …“ | „Foundation 1.0 …“ |
| `tests/unit/EngineCoreTests.cpp:162` | assert 2.8.0 | assert 1.0.0 |
| `apps/ipad/GameDataImport.swift:1035` | „SD Engine 2.5.0 (build 32)“ | „SD Engine 1.0.0 (build 37)“ |
| `apps/ipad/Info.plist` | `$(MARKETING_VERSION)` / `$(CURRENT_PROJECT_VERSION)` | unverändert — erbt 1.0.0/37 aus CMake/Xcode ✓ |
| CI `.github/workflows/ios-simulator.yml` | nur iOS, Tests OFF | + Host-Test-Job (Ubuntu, cmake+ctest) |

Nicht angefasst (bewusst): historische Versions-Kommentare im Code
(„2.5.0 audio“ etc. = Herkunft, keine Definition), Milestone-Docs,
README-Kopf (veraltet „Milestone 13/1.4.0“ — SYS-014),
Extraktions-Cache v33 (`GameDataImport.swift:1245,1273`): Bump nur,
wenn sich Extraktion ändert; ob der Neustart einen erzwungenen
Re-Extract auf dem Gerät will, ist eine Integrator-Entscheidung
(Kosten: Import-Zeit auf dem iPad), keine stille Änderung.

**Versionsregel ab 1.0:** Eine Versionsnummer, eine Buildnummer,
definiert nur in CMake; `EngineInfo.cpp` + Test-Assert ziehen im
selben Commit mit; IPA-Dateiname = Info.plist = Binary-String,
sonst keine Lieferung (BUG-001 darf sich nicht wiederholen).

## 2. Gesamtinventar aller 242 Dateien

Quelle: `~/workspace/sd-gamefiles/dropdrive` = 244 Dateien, davon
2 Meta (`_manifest.json`, `_errors.json`, leer) → **242 Spieldateien**,
6,82 GB. Eigene Zählung 24.12.2026 (Dateinamen/Größen, BIX-Header-
Arithmetik `(size-144)/24` nach `GameDataInventory.hpp:81-82`).
„Inspected“ = Format/Inhalt an echten Daten geprüft; „Extracted“ =
Parser liest die Gesamtmenge fehlerfrei; „Converted“ = in Engine-
Daten übersetzt; „Integrated“ = Runtime-Pfad in der App verdrahtet
(Code-Audit, nicht Gerät); „Unsupported“ = bewusst nicht getragen.

### 2.1 Nach Kategorie

| Kategorie | Total | Größe | Inspected | Extracted | Converted | Integrated | Unsupported / N/A |
|---|---:|---:|---:|---:|---:|---:|---:|
| `.big` Archive | 9 | 2.865 MB | 9 | s. §2.2 | teilweise | teilweise | 0 |
| `.bix` Indexe | 9 | 0,4 MB | 9 | 9 (15.480 Einträge) | 9 | 9 | 0 |
| `.pck` Wwise | 3 | 3.007 MB | 3 | 1 (SFX) | 1 | 1 | 2 (Sprache, s. u.) |
| `.bik` Bink-Video | 49 | 821 MB | 49 (Namen/Größen) | 0 | 0 | 0 | **49** (kein Decoder) |
| `.cab` DirectX-Redist | 154 | 101 MB | Namen | 0 | 0 | 0 | **154** (Windows-Installer, kein Spielinhalt) |
| `.exe` | 4 | 22 MB | 1 (HKShip.exe als Spezifikations-Orakel) | 0 | 0 | 0 | 4 (3 Installer + Spiel-EXE wird nicht ausgeführt/kopiert) |
| `.dll` | 6 | 3 MB | Namen | 0 | 0 | 0 | 6 (Steam/Bink/DirectX, Windows) |
| `.dat` | 3 | <1 MB | teilweise | 0 | 0 | 0 | 3 (UserOptions/Buildlab-Defaults) |
| `.bin` infoticker perm/temp | 2 | <1 MB | FOUND | 0 | 0 | 0 | 2 (offen) |
| `.vdf` Steam | 2 | <1 MB | Namen | 0 | 0 | 0 | 2 |
| `.mdmp` Crash-Dump | 1 | <1 MB | FOUND | 0 | 0 | 0 | 1 (nicht auswerten, keine Spielbasis) |
| **Summe** | **242** | **6,82 GB** | | | | | |

Ehrlich gelesen: Von 242 Dateien sind 154+4+6+2+1 = 167 reines
Windows-/Steam-Beiwerk (korrekt unsupported), 49 Videos ohne
Decoder, und der eigentliche Spielinhalt steckt in 9+9+3 = 21
Dateien. „Alle Gamefiles analysiert“ heißt ab jetzt: diese 21
vollständig (§2.2), der Rest inventarisiert und begründet
ausgeschlossen — nicht so tun, als wären 242 Dateien Spielinhalt.

### 2.2 Die 9 Archive (15.480 Einträge gesamt)

| Archiv | Einträge | Inspected | Extracted (Gesamtmenge) | Converted | Integrated | Offene Lücke |
|---|---:|---|---|---|---|---|
| Game.big (1.739 MB) | 5.299 | ja | Parser läuft über Gesamtmenge (0 Decode-Fehler lt. Vorarbeit); semantisch dekodiert ist nur ein Teil | Szenen-Platzierung 970 Szenen/463 Namen, RoadNetwork (Entry 569), Katalog | Streaming/Collision/Traffic/Crowd-Lanes (Code) | MOPP/NavMesh/Parkour, Gameplay-Objekte (4.763), Trigger-Volumen, Lichtproben (224.986), Cell-Umgebung — FOUND, nicht CONVERTED |
| Characters.big (388 MB) | 3.969 | ja | 3.969/3.969 dekodiert (`Crowd.hpp`) | Wei, 119 NPC-Sets katalogisiert | Wei + Crowd-Körper (Code) | Outfits/Wardrobe, Waffen, Face — teilweise |
| UI.big (70 MB) | 2.103 | ja | 2.103/2.103; 88/88 GFx-Movies parsen (Container) | Texte (DE), Texturen, GFx-Layout-Daten | HUD/Menü-Nachbau mit echten Texturen/Texten | GFx wird **nicht ausgeführt** (ActionScript 2,75 MB), Fonts nicht gerendert |
| Global.big (24 MB) | 1.177 | ja | teilweise | Fahrzeug-Handling-Tabelle (Entry 421, Semantik per Größenordnung), Lokalisierung, Story/Skookum-Tabellen | Handling-Klassen, DE-Texte (Code) | Property-Namen/Hash offen, Skookum-Bytecode nicht ausgeführt |
| Vehicles.big (122 MB) | 1.118 | ja | Meshes/Texturen teilweise | 1 fahrbares Modell + Traffic-Modell | Fahren (Code) | Modellvielfalt, MT01-Topologie, Fahrer, Schadensmodell |
| Animation.big (81 MB) | 1.019 | ja | Havok-Clips dekodiert (Teilmenge genutzt) | LOC/PED/THG-Clips | Wei/NPC/Kampf-Animation (Code) | Clip-Abdeckung nicht als Gesamtmenge gemessen → Sample-Status |
| AnimationNIS.big (264 MB) | 433 | ja | 433/433 dekodiert (`StoryMissions.cpp:181`) | NIS-Marker/Katalog | nur Intro-Slice (Wei+Winston, erfundene Position) | Kamera/Props/LightRig/Face/Dialog-Sync fehlen |
| CharactersHD.big (175 MB) | 332 | ja | in Extraktionsliste (`GameDataImport.swift:1586`) | unbewiesen | **unbewiesen** | HD-Texturen optional; nicht als integriert claimen |
| SeekFreeBoot.big (3 MB) | 30 | ja | ja | Boot-/Lade-Assets, 6 GFx-Boot-Screens | teilweise | Boot-Ablauf nicht original |

### 2.3 Audio-Pakete

| Paket | Größe | Status |
|---|---:|---|
| SFX.pck | 1.879 MB | EXTRACTED/CONVERTED/INTEGRATED (Code): HIRC-Index 656 Banken / 35.155 Objekte / 2.750 Events; Wwise-Vorbis-Decode clean-room; 24 Cue-Eventnamen verifiziert. Musik/Ambient/Long-Form katalogisiert, Radio ehrlich stumm. Kein 3D/RTPC/State-System. |
| English(US).pck | 929 MB | FOUND/INSPECTED, **nicht integriert**: Sprach-/Dialog-Audio fehlt komplett (NIS-Dialoge stumm). |
| F3ABACA0.pck | 199 MB | FOUND, Hash-Name, Inhalt/Zweck nicht abschließend benannt → nicht integriert, nicht claimen. |

### 2.4 Video (49 `.bik`, 821 MB)

Alle FOUND/inventarisiert (Menü-Loops, NIS-Titel, DLC-/Zodiac-
Videos, Photokamera, Torture-/Pendrew-Flashbacks, Demo-Endmovie).
**0 extrahiert, 0 konvertiert, 0 integriert, 49 unsupported** —
kein Bink-Decoder (proprietär; clean-room wäre ein eigenes
Großprojekt, Lizenzfrage). Menü-Loops sind aktuell Standbilder =
Ersatz, nach §0 als Lücke zu benennen, nicht als Original.
DLC-Videos (CNY/Zodiac) gehören zu Inhalten, die Burhans
2012-Basis ggf. gar nicht enthält → erst klären, ob sie überhaupt
Ziel sind, bevor ein Decoder gebaut wird.

## 3. Kann Custom Metal das tragen? Engine-Vergleich unter harten Constraints

Constraints: 0 €, kein Mac, keine Apple-Developer-Mitgliedschaft,
unsigned IPA via Feather (eigenes Zertifikat), Build nur über
GitHub Actions macOS, Ziel iPad Air M4, Touch zuerst, Inhalt =
Burhans Dateien (proprietäre Formate, kein Quellcode).

| Kriterium | Custom C++/Metal (ist) | Godot | Unity | Unreal |
|---|---|---|---|---|
| Lizenz/Kosten | 0 €, eigener Code | 0 €, MIT | Personal 0 € (Umsatzgrenze, Konto/Aktivierung) | 0 € bis Umsatzschwelle, EULA |
| iOS-Build ohne Mac | GHA macOS + CMake/Xcode, `CODE_SIGNING_ALLOWED=NO` — läuft bereits | GHA macOS + Export-Templates + Xcode-Projekt; unsigned möglich, aber Template-/Version-Pflege | GHA braucht Unity-Lizenz-Aktivierung (Secrets, game-ci) — fragil, Konto nötig | Auf GHA macOS praktisch nein (Engine-Größe, Build-Zeit > Runner-Limits, kein Cache) |
| Feather unsigned IPA | ja (Ist-Zustand) | ja, gleicher Weg | ja, gleicher Weg | theoretisch |
| Proprietäre Formate (BIG/BIX, QCMP, Perm/Temp, Havok, Wwise, Skookum, GFx) | Parser existieren, host-getestet | **alle Parser neu** in GDScript/C#/GDExtension; gewonnene Jahre weg | alle Parser neu (C#/native Plugin) | alle Parser neu (C++) |
| Vehicle Physics / NPC AI / Mission / Gameplay | eigene Systeme nötig — so oder so (Original-Logik ist Skookum-Bytecode, keine Engine liefert sie) | Physik/NavMesh vorhanden, aber Original-Verhalten trotzdem Nachbau | dito | dito, schwerster Runtime-Overhead |
| Streaming/Collision Stadt | eigener Planer + AABB/Triangel-Grid; MOPP offen | GridMap/Streaming selbst bauen | Addressables/Streaming selbst bauen | World Partition stark, aber für fremde Daten trotzdem Converter nötig |
| Renderer iPad | Metal direkt, BC-Texturen nativ, volle Kontrolle über Budget | Metal-Backend (4.x), weniger Kontrolle, Import-Pipeline gegen Runtime-Streaming | Metal, IL2CPP, große Binary, Splash/Telemetry-Themen | Metal, sehr große Binary, Thermal-/Speicher-Risiko auf iPad |
| Determinismus/Tests | C++-Core host-testbar (10 Suiten) | Logik in Engine-Szenen schwerer host-zu-testen | EditMode-Tests, aber CI-Lizenz | Automation schwer auf GHA |
| Risiko | Monolith-Swift-Schicht (§4), alles selbst | Neuanfang + iOS-Export-Reibung ohne Mac | Lizenz/CI + Neuanfang | ausgeschlossen unter Constraints |

**Urteil: Custom Metal bleibt.** Kein Fremd-Engine-Wechsel löst das
eigentliche Problem (Originalsysteme aus den Dateien übersetzen);
er würde nur die bereits gebauten Parser/Decoder wegwerfen und neue
Constraints (Lizenz, CI, Binary-Größe) einführen. Godot wäre die
einzige 0-€-Alternative, falls der Renderer je scheitert — dann als
Renderer-Ersatz hinter demselben C++-Converter, nicht als Neustart.
Vehicle/NPC/Streaming/Collision/Mission sind in jeder Engine
Eigenbau; die Frage ist nur, ob die Schichtgrenzen sauber sind (§4).

## 4. Architektur-Audit (Ist-Zustand)

### 4.1 Schichten und Größen

```
SwiftUI (ContentView 2.121 + AdaptiveTouchHUD 636 Z.)
  └─ PlayableInputModel (ObservableObject, ~40 @Published)
Metal/Swift (PlayableGameView.swift 7.753 Z., Coordinator = Monolith)
  ├─ Renderer (inline-MSL-Shader ~Z.720-1290, Post, Shadow, Instancing)
  ├─ Gameplay (update() 1.021 Z.: Traffic, NIS, Kampf, Mission,
  │   Bewegung, Fahrzeug, Kamera, Crowd, Animation, Audio-Hooks)
  ├─ Streaming/Kollision/Textur-Pool (Main-Thread-Merge, LRU 1.600)
  └─ CPU-Skinning + buildBatches() pro Frame
C-Bridge: 132 sdie_*-Symbole in libsdie_core, 93 von Swift deklariert
C++-Core (engine/core, 28 Module): Parser/Decoder + Logik-Systeme
Import (GameDataImport.swift 4.086 Z.) + GameAudio.swift 1.215 Z.
```

Ja: **PlayableGameView ist ein Monolith.** Der `Coordinator`
(Z.300-7753) besitzt gleichzeitig GPU-Ressourcen, Weltzustand,
Spielerzustand, Missionszustand, Kamera, Streaming-Residenz,
Kollisions-Grids und schreibt HUD-Zustand. Es gibt keine
Systemgrenze zwischen „Simulation“, „Präsentation“ und „UI“ —
`PlayableInputModel` ist Eingabe + HUD + Spielstand (money,
playerHealth, faceProgress) in einem ObservableObject, mit
52 `input.* =`-Schreibstellen allein in `update()` (viele pro
Frame → SwiftUI-Invalidierung pro Frame).

### 4.2 Was gut ist (genuine Foundation, übernehmen)

- **C++-Core ist die richtige Schicht**: plattformfrei, host-testbar
  (10 Suiten, ~650 Check-Aufrufe), Parser mit Malformed-Input-
  Disziplin, keine Assets im Repo. Das ist der Übersetzer-Kern.
- **C-Bridge statt Swift-C++-Interop**: schmale, stabile Grenze;
  alle 93 Swift-Deklarationen haben ein Symbol in der Lib
  (nm-Abgleich, kein Link-Risiko gefunden).
- **Streaming-Entwurf**: Planer in C++ (Budget 28 Szenen/70k
  Instanzen, Hysterese 340/440 m), Decode auf Utility-Queue,
  Merge auf Main, Drain-Coalescing, Failed-Entry-Backoff,
  Resident-Reload für Nachbar-Meshes, Textur-LRU mit Byte-Budget.
- **Ehrlichkeits-Mechanismen im Code**: kein Radio ohne Event,
  keine NPCs ohne Lanes, kein Kampf ohne Mission-Trigger,
  `kRewardsArePlaceholders`, Governor misst echte Frame-Zeit.
- **Renderer-Bausteine**: GPU-Instancing mit Sektor-Culling,
  Shadow-Map + PCF, Normal-Mapping, SSAO/Bloom mit Fallback,
  dynamische Auflösung mit Hysterese, 3-fach Vertex-Buffer +
  Semaphor, Frame-Time-Ring (avg/worst/1%-low).

### 4.3 Systemgrenzen, die fehlen / doppelt existieren

| System | C++ | Swift | Befund |
|---|---|---|---|
| Kollision | `Collision.cpp` 911 Z. + `sdie_collision_*` Bridge | eigene AABB/Triangel-Grids, `groundHeightAt`, `resolveCollisions` (~400 Z.) | **Doppelt.** Bridge wird von Swift nie aufgerufen; getestet ist die C++-Version, laufen tut die Swift-Version. |
| Frame-Stats / Dyn. Auflösung | `FrameStats`, `DynamicResolutionController` (keine C-Bridge) | Governor + Ring in `draw()` neu implementiert | **Tot + doppelt.** C++ nur in Tests; Schwellen driften (C++ min 0,55 vs. Swift 0,65). |
| Story/Mission | `StoryMissions` 1.533 Z., `CampaignIntro`, `CampaignRuntime`, `SkookumGameslice` 809 Z. | erfundene 4-Ziele-Kette `missionTargets` (Z.4336) | **Nicht verdrahtet.** 39 Bridge-Symbole ungenutzt, darunter fast alle `sdie_story_*`/`sdie_campaign_*`/`sdie_skookum_*`. Gespielt wird die Erfindung, getestet wird das Original. |
| Kampf | `CombatAI` State-Machine, host-getestet | Gegner-Array, nie befüllt (`enemies = []`), aggro nie true | Runtime-Pfad tot (ehrlich, aber tot). |
| Crowd | `Crowd.cpp` 967 Z., globaler Singleton (`static Crowd`, Z.830), Seed fest `0x5D1E2501` | Segmente/Threats/Render-Caps | Verdrahtet; Singleton = kein zweiter Zustand, kein Save/Restore, Test-Isolation nur per Reset. |
| Fahrzeug | Bicycle-Modell + dekodierte Klassen-Tabelle | Kollision/Feedback, Kamera, Audio | Verdrahtet; Grenze sauber (C++ Logik, Swift Welt). Vorbild für andere Systeme. |
| Save | Story-Save-Format in C++ (`sdie_story_save_*`) | nur HUD-Layout + Bookmark in UserDefaults | Fortschritt/Geld/Position nur RAM. |
| Audio | Wwise/HIRC/Cue-Katalog | `GameAudioPlayer` Singleton, AVFoundation | Verdrahtet; kein Musik-/Ambient-/Dialog-System, keine 3D-Positionierung. |
| Shader | `shaders/TestScene.metal` 146 Z. | Inline-MSL-String in PlayableGameView, Runtime-Compile | TestScene gehört zum toten `MetalTestView` (1.462 Z., 10× `fatalError`, nie instanziiert; ebenso `RealTexturePreviewView`). Toter Code wird mitkompiliert. |

### 4.4 Update-Loop, Determinismus, Threading

Ablauf pro Frame (`draw()`, Z.7146): Semaphor-Wait (bis 100 ms,
**vor** dem Update — bei Timeout wird der ganze Frame inkl.
Simulation verworfen) → `update(dt)` → Governor/Stats →
`buildBatches()` (CPU-Geometrie neu) → Buffer-Kopie → Encode
(Shadow, Szene, Post) → Present.

`update(dt)`-Reihenfolge (1.021 Z., alles Main-Thread, alles
sequentiell, keine Phasen): District-Teleport → Streaming-Replan
(25 m / 30 m / Retry 5 s) → Lane-Traffic → NIS → Kampf-Eingabe →
Gegner → erfundene Missionskette → Bewegung/Fahrzeug/Kollision →
Fußschritte/Audio → Kamera → `updateCrowd` → `advanceAnimation`.
Interconnection ist implizit über geteilte Felder (`player`,
`enemies`, `crowdThreatPulse`, `input.*`), nicht über Events/
Schnittstellen. Reihenfolge-Änderungen sind deshalb riskant und
untestbar (Swift ohne Tests).

- **Kein Fixed-Timestep, keine Interpolation**: `dt` variabel,
  geklemmt auf 50 ms (`draw` Z.7160). Physik/Kampf/Crowd sind
  framerate-abhängig; bei 30 FPS simuliert das Spiel in halber
  Echtzeit statt mit größeren Schritten (Slow-Motion statt
  Aufholen). Determinismus: Crowd-RNG ist geseedet, aber
  dt-abhängig → gleiche Eingaben ≠ gleicher Verlauf. Für
  Save/Replay/Tests muss ein fester Sim-Schritt (z. B. 60 Hz
  Akkumulator, max. 3 Schritte, Rest verwerfen) her — Roadmap R1.
- **Threading**: nur Streaming-Decode läuft nebenläufig
  (Utility-Queue → Main-Merge). Merge/Textur-Upload/
  `rebuildStaticBatches()` (494 Z., Stadt-Regruppierung +
  Kollisionsaufbau) laufen auf dem Main-Thread, gedrosselt auf
  ~3-7×/s — das ist die bekannte Hitch-Quelle. Kein Job-System,
  keine GPU-Skinning: Wei + bis 32 Crowd-Peds + Gegner werden
  **pro Frame auf der CPU geskinnt** (`appendSkinnedMesh`,
  Allokationen pro Mesh: Skin-Kopie, Positions-/Normalen-Arrays),
  dazu `buildBatches()`-Dictionary + Vertex-Arrays pro Frame und
  String-Key-Caches (`"\(archive)#\(entry)#\(name)…"`) im heißen
  Pfad. Auf M4 kann das laufen, ist aber das erste Budget-Risiko.
- **Pause**: Overlay/Pause stoppt `update()`, Rendering läuft
  weiter (10 Hz bei Pause) — korrekt, Stats/Governor sind davon
  ausgenommen.

### 4.5 Performance-Budget 60 FPS (Ziel, kein Messwert)

Frame-Budget 16,67 ms. **Gemessen ist davon nichts auf dem Gerät**
(letzter Wert: 59 FPS in fast leerer Stadt, 2.2.0). Folgendes ist
die Budget-Verteilung, gegen die ab 1.0 gemessen werden muss —
FPS nur zusammen mit Render-Scale, SSAO an/aus, Crowd-Cap und
aktiven Szenen berichten (BUG-027):

| Posten | Budget | Ist-Risiko |
|---|---:|---|
| Sim-Update (Bewegung/Kampf/Crowd/Traffic) | ≤ 3 ms | Crowd 64 Peds + Threats ok; Traffic-Spawn-Suche pro Frame |
| CPU-Skinning + buildBatches | ≤ 3 ms | **größtes Risiko**, wächst mit Crowd-Cap |
| Streaming-Merge/Rebuild (amortisiert) | ≤ 2 ms/Frame, kein Einzel-Hitch > 8 ms | Rebuild auf Main, nur gedrosselt |
| SwiftUI/HUD (@Published) | ≤ 1 ms | 52 Schreibstellen, Minimap/HUD pro Frame |
| Render-Encode (Draw-Calls) | ≤ 2 ms | Instancing gut; dynamische Batches pro Textur |
| GPU (Szene+Shadow+Post, Scale 1,0) | ≤ 8 ms | SSAO/Bloom/MSAA2/HDR; Governor senkt Scale bis 0,65 + SSAO aus |
| Reserve | ≥ 1,5 ms | Thermal auf iPad Air (passiv) |

Abnahme 1.0 (Vorschlag, kein Claim): Night-Market-Spawn + Lauf +
Fahrt durch 3 Districts, je 2 min: p95-Frame ≤ 16,67 ms bei
Scale ≥ 0,85, 1%-low ≥ 50 FPS, keine Streaming-Löcher im Stand
nach 60 s, kein Absturz/Hänger > 250 ms in 15 min. Verfehlt =
mit Zahlen berichten, nicht mit „60-FPS-Ziel erreicht“.

## 5. Foundation 1.0 — übernommen vs. verworfen/deaktiviert

### 5.1 Genuine übernommen (Übersetzer-Kern)

- Alle C++-Parser/Decoder: ChunkTree, QCMP, PermTemp, DDS/BC,
  HavokAnim, RoadNetwork, CityCatalog/WorldStreaming-Planer,
  Wwise/HIRC + Vorbis, GfxMovie-Container, Localization,
  GameDataInventory.
- C++-Logik aus Originaldaten: VehiclePhysics + Handling-Tabelle
  (Entry 421), CombatAI-State-Machine (Timings COMPAT-markiert),
  Crowd auf echten Ped-Lanes (Dichte COMPAT), StoryMissions/
  CampaignIntro/SkookumGameslice-Kataloge (noch zu verdrahten).
- Metal-Renderer: Instancing/Sektor-Culling, Shadow/PCF,
  Normal-Mapping, Post mit Fallback, Textur-LRU mit Byte-Budget,
  Streaming-Residenz mit Backoff/Reload.
- Import-Pipeline (GameDataImport) inkl. Cache — mit Gate:
  Cache-Version steigt bei jeder Extraktions-Änderung.
- Touch-HUD-Gerüst + GameController; HUD-Inhalte werden auf
  echte GFx-Daten/Texte umgestellt, nicht neu erfunden.

### 5.2 Verworfen / zu deaktivieren (erfunden, §0)

| Was | Wo | Aktion |
|---|---|---|
| 4-Ziele-Missionskette + Rewards HK$500/300/800/1000, Face +0,2 | `PlayableGameView.swift:4336ff` | **Entfernen**, durch StoryMissions-Verdrahtung ersetzen (R2). Bis dahin: kein Missionsziel anzeigen statt erfundenes. |
| Kampf-Rewards HK$250/+1000, Face +0,15/+0,25 | Z.4277, 4331 | Entfernen bis Rewards dekodiert (`kRewardsArePlaceholders`). |
| Prozedurale Stage (`sceneBoxes`, 220-m-Sicherheitsboden, Fallback-Straße) | Z.2882, 5614 | Nur noch als nicht-sichtbares Sicherheitsnetz + Log; nie als Welt zeigen. Ohne Szene = Ladezustand, keine Ersatzstadt. |
| Prozedurale Texturen als Welt-Oberfläche | Z.2069ff | Nur noch neutrale Fehler-Markierung (plaster), keine Brick/Neon-Erfindung auf echten Meshes. |
| Gerades Fallback-Auto (`carZ`-Loop) ohne RoadNetwork | Z.3858, 4006 | Deaktivieren: kein Traffic ohne echte Lanes (wie Crowd-Regel). |
| `MetalTestView` + `RealTexturePreviewView` + `TestScene.metal` | apps/ipad, shaders | Aus dem App-Target entfernen (toter Demo-Code, 10× fatalError). |
| Erfundene HUD-Texte/Werte (Face/Health-Start, Prompts) | ContentView/Playable | An echte Systeme koppeln oder als Platzhalter kennzeichnen; Texte aus Lokalisierung. |
| Legacy-NPC-Loop, Auto-Aggro, Radio-Fake | — | Bereits entfernt/stumm ✓ so lassen. |

Nicht in diesem Teil gelöscht: Swift-Code ohne Compile-Check
blind zu löschen riskiert den nächsten Build. Die Liste ist die
verbindliche Abriss-Reihenfolge für die Verdrahtungs-Arbeit (R2),
jeder Punkt mit Host-Test bzw. Geräte-Smoke als Gate.

## 6. Bug-/Lücken-Datenbank (Systeme)

Status = Stand der Behebung auf der Skala FOUND..VERIFIED.
Querverweise auf `docs/BUG-DATABASE.md` (BUG-xxx) bleiben gültig.

| ID | Prio | System | Bug / Lücke | Root Cause | Status |
|---|---|---|---|---|---|
| SYS-001 | P0 | Mission | Gespielt wird erfundene Kette, Original-Katalog ungenutzt | Story/Campaign/Skookum nie in Swift verdrahtet (39 Bridge-Symbole tot) | FOUND (BUG-003) |
| SYS-002 | P0 | Save | Kein Spielstand (Mission/Geld/Position/Health nur RAM) | Save-Format in C++ vorhanden, Swift nutzt es nicht | FOUND (BUG-004) |
| SYS-003 | P0 | Verifikation | Kein Geräte-Befund seit 2.2.0 (negativ); Swift/Metal lokal unkompilierbar | Kein Mac; nur GHA + Burhan-Test | FOUND (BUG-002) |
| SYS-004 | P1 | Architektur | Coordinator-Monolith 7.753 Z., keine Sim/Render/UI-Grenze | Gewachsen statt geschnitten; InputModel = Input+HUD+Save | FOUND |
| SYS-005 | P1 | Kollision | Doppelte Implementierung, getestete ≠ laufende | C++-Bridge nie verdrahtet, Swift-Grid gewachsen | FOUND |
| SYS-006 | P1 | Perf/Stats | FrameStats/DynRes tot, Governor doppelt, Schwellen-Drift | Keine C-Bridge, Swift-Neubau | FOUND |
| SYS-007 | P1 | Loop | Kein Fixed-Timestep; dt-Klemme 50 ms = Slow-Motion bei <20 FPS, nicht deterministisch | Variabler dt direkt in alle Systeme | FOUND |
| SYS-008 | P1 | Loop | Semaphor-Wait (100 ms) vor Update verwirft Simulation bei GPU-Rückstand | Reihenfolge in `draw()` | FOUND |
| SYS-009 | P1 | Perf | CPU-Skinning + buildBatches-Allokationen pro Frame, String-Keys im heißen Pfad | Kein GPU-Skinning, keine Buffer-Pools | FOUND |
| SYS-010 | P1 | Streaming | Merge/Rebuild auf Main-Thread = Hitches; Caps (28/70k) = Auswahl, nicht „ganze Stadt“ | Kein Job-System; Budget ehrlich, aber ungemessen | INTEGRATED, ungemessen (BUG-005/006) |
| SYS-011 | P1 | Kampf/NPC | Gegner-Pfad tot, Crowd-Verhalten COMPAT, Polizei/Heat fehlt | Kein Mission-Trigger; TrueCrowd-Daten undekodiert | FOUND (BUG-007/008/018) |
| SYS-012 | P1 | Audio | Keine Sprache (English(US).pck), kein Musik-/Ambient-/3D-System | Nur SFX.pck integriert | FOUND (BUG-011) |
| SYS-013 | P1 | CI | Host-Tests liefen in CI nie | Workflow nur iOS, Tests OFF | **HOST-TESTED** — Job ergänzt (dieser Teil), CI-Lauf steht aus |
| SYS-014 | P2 | Doku/Version | Versions-Drift (2.9/2.8/2.5 gleichzeitig), README Milestone 13 | Keine Single-Source-Regel | **HOST-TESTED** — 1.0.0/37 synchron (§1), README offen |
| SYS-015 | P2 | Toter Code | MetalTestView/RealTexturePreview/TestScene.metal mitkompiliert | Demo-Reste im Target | FOUND (BUG-023) |
| SYS-016 | P2 | Warnungen | `RoadNetwork.cpp:232` stringop-overflow-Warnung (Release, Host) | vector-insert-Pfad, vermutlich False Positive, unbewiesen | FOUND |
| SYS-017 | P2 | Video/GFx | 49 BIK ohne Decoder; 88 GFx-Movies ohne Ausführung/Fonts | Proprietäre Formate, kein Interpreter | FOUND (BUG-016/017) |
| SYS-018 | P2 | Skookum | Bytecode nicht ausgeführt → Objectives/Rewards/Spawns nicht aus Skripten | Opcodes/Hash/Entry 97 offen | FOUND (BUG-015) — Engpass für „ganzes Spiel“ |
| SYS-019 | P2 | Welt-Daten | MOPP/NavMesh/Parkour, Trigger, Lichtproben, Interiors undekodiert | Nur FOUND in Game.big | FOUND (BUG-009/018/019) |
| SYS-020 | P3 | Crowd | Globaler Singleton, fester Seed, kein Save/Restore | C-Bridge-Bequemlichkeit | FOUND |

## 7. Roadmap vernetzter Systeme (Reihenfolge = Abhängigkeit)

Kein System wird „fertig“ gemeldet, bevor seine Eingänge echt sind
und sein Ausgang am Gerät gesehen wurde. Jede Phase endet mit
Host-Tests grün + Geräte-Smoke durch Burhan (Screenshot/Bericht),
sonst bleibt sie offen.

- **R0 Foundation-Gates (sofort):** 1.0.0/37-Build über GHA,
  IPA-Check (Name=Plist=Binary), Host-CI grün, Geräte-Smoke des
  aktuellen Stands (Stadt/Kamera/NPC/Audio/HUD) — erst dann
  Caps/FPS bewerten. Toten Demo-Code aus dem Target (SYS-015).
- **R1 Loop & Grenzen:** Fixed-Timestep-Akkumulator (60 Hz Sim,
  Render-Interpolation nur Kamera), Semaphor nach Update,
  Coordinator in Sim/Render/Streaming schneiden (Dateien, keine
  Verhaltensänderung), Kollision auf eine Implementierung
  festlegen (C++ verdrahten oder Swift testen), FrameStats/
  Governor auf eine Quelle. GPU-Skinning oder Skinning-Budget
  als Perf-Gate.
- **R2 Erste echte Mission (Ende-zu-Ende):** StoryMissions/
  CampaignRuntime in Swift verdrahten, erfundene Kette löschen,
  Kampf-Trigger aus Mission (Gegner spawnen mit aggro), Save v1
  (Mission/Geld/Position/Face/Health, Checkpoint=Missionsstart),
  Rewards nur dekodiert oder gar nicht. Das ist der Beweis, dass
  Mission→Kampf→Crowd-Reaktion→Audio→HUD→Save vernetzt laufen.
- **R3 Welt-Vollständigkeit:** Streaming-Hitches messen/beheben
  (Merge-Budget pro Frame), MOPP/NavMesh/Parkour dekodieren oder
  AABB-Grenzen ehrlich dokumentieren, Trigger-Volumen,
  Interiors, Tag/Nacht aus echten Lichtdaten statt Setzung.
- **R4 Bevölkerung & Verkehr:** TrueCrowd-Daten suchen (Dichte/
  Verhalten aus Dateien statt COMPAT), Fahrzeugvielfalt + Fahrer,
  Polizei/Heat als eigenes System (erst Daten, dann Logik),
  Vendoren/Shops/Wardrobe, Nebeninhalte nach Missionsbedarf.
- **R5 Präsentation original:** GFx-Layout/Fonts aus Movies
  rendern (oder vermessener Nachbau, gekennzeichnet), Sprache aus
  English(US).pck + NIS-Dialog-Sync, Musik/Ambient-System,
  BIK-Entscheidung (Decoder ja/nein, DLC-Umfang mit Burhan
  klären), F3ABACA0.pck identifizieren.
- **R6 Kampagne:** Skookum-Interpreter oder missionsweise
  Übersetzung mit Original-Objektiven in XML-Reihenfolge;
  jede Mission einzeln: Objectives, Fail, Rewards, NIS, Save —
  als CONVERTED erst nach Gesamtmengen-Messung, als VERIFIED
  erst nach Burhans Durchlauf.

## 8. Verifikation dieses Teils

- Inventar: eigene Zählung (242 Dateien, 15.480 BIX-Einträge,
  Kategorie-Summen gehen auf).
- Bridge-Abgleich: `nm libsdie_core.a` 132 Symbole vs. 93
  Swift-Deklarationen, 0 fehlend, 39 ungenutzt.
- Host-Build Release frisch: zuerst 10/10 Suiten grün
  (`/tmp/sdie-audit`, 1 Warnung SYS-016). Parallel-Worker
  änderten den Tree live (neues Physics-Modul u. a.); finaler
  Frisch-Build (`/tmp/sdie-final`) kompiliert fehlerfrei,
  **10/11 Suiten grün** — `sdie_gameplay_tests` rot
  („boost release decays, no hard cut“, aus Parallel-Änderungen
  an Vehicle/Gameplay, nicht aus diesem Teil). Vor Lieferung
  muss der Endstand komplett grün sein; dieser Audit claimt
  das nicht.
- Version 1.0.0/37: alle Stellen per Grep geprüft (§1).
  Swift-Änderung (GameDataImport-String) ist trivial, aber
  lokal unkompiliert — GHA ist der Compile-Beweis.
- Nicht gepusht, keine IPA gebaut, keine Spieldateien kopiert,
  kein SDmodding-/EliteMV-Material heruntergeladen.
