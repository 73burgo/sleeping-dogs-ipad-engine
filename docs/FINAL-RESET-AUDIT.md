# FINAL RESET — Audit, Engine-Entscheidung, Kampagnen-Roadmap

Stand: 24.12.2026, ca. 20:00 Uhr Europe/Berlin. Worker A.
Nur Bericht, **kein App-Code geändert, nichts gepusht, keine IPA gebaut**.
Geprüft: lokaler Tree `~/workspace/sleeping-dogs-ipad-engine`
(Version 2.8.0 Build 35 laut `CMakeLists.txt:4,122`; geliefert,
**ungetestet**), `docs/AUDIT-ORIGINAL.md`, `docs/BUG-DATABASE.md`,
`docs/REPAIR-2.8.md`, `docs/CAMPAIGN-INTRO.md`,
`docs/STORY-MISSIONS.md`, `docs/SKOOKUM-GAMESLICES.md` und der
Code selbst (Greps mit Datei:Zeile unten). Burhans Spieldateien
(`~/workspace/sd-gamefiles/dropdrive/`, 6,4 GB) wurden **nicht**
ins Repo kopiert; im Tree liegt keine einzige
`.big/.bix/.pck/.bik/.ipa`-Datei (frisch geprüft, `find` leer).

## 0. Verbindliche Regeln (FINAL RESET)

- Echtes Sleeping Dogs, Original 2012 (DE Steam), nativ auf dem
  iPad Air M4. Keine Sandbox, kein Zufall, keine erfundenen
  Inhalte als Hauptbild. Technik darf umgeschrieben werden,
  Inhalt muss 100 % Original sein.
- Status strikt, höchste belegte Stufe pro Teilmenge:
  **FOUND** (in Originaldateien gezählt) → **EXTRACTED**
  (Format dekodiert/lesbar) → **CONVERTED** (Engine-Daten/Code)
  → **INTEGRATED** (im Runtime-Pfad für den Spieler erreichbar)
  → **FUNCTIONAL** (INTEGRATED + Ende-zu-Ende belegt per
  Host-Test/Offline-Simulation an echten Daten) →
  **VERIFIED** (**nur** Burhans iPad-Test in genau diesem Build).
  Host-Tests sind niemals VERIFIED.
- Letzter VERIFIED-Befund überhaupt: **2.2.0 Build 29, negativ**
  (Stadt fast leer, nur Striche, freie Kamera nur im Stand,
  59 FPS bei fast leerer Stadt, Wei mit echtem Outfit, deutsche
  Mission aktiv). Alles aus 2.3–2.8 ist höchstens FUNCTIONAL.
  **2.8.0/35 ist geliefert und ungetestet — kein einziger
  sichtbarer Claim darüber ist VERIFIED.**
- Kein Mac, keine Apple-Developer-Mitgliedschaft, Projekt
  komplett kostenlos, unsignierte IPA + Feather-Signierung
  durch Burhan, Touch vor Controller, fertige IPA statt
  eigenem Einfügen von Dateien (Lieferform offen, BUG-026).

## 1. Architektur-Audit: genuine vs. Demo

### 1.1 Was die Architektur ist

- **C++20-Core** (`engine/core/`, 27 Module, ca. 20.500 Zeilen
  inkl. Header): Parser (BIG/BIX/QCMP/Perm-Temp/ChunkTree),
  Welt (SceneChunk/CityCatalog/WorldStreaming/RoadNetwork/
  Collision), Charaktere (HavokAnim), Story (StoryMissions/
  SkookumGameslice/CampaignIntro), Audio (WwiseAudio 3.522 Z. /
  WwiseHirc/AudioPlayback), UI-Daten (Localization/GfxMovie).
  Host-testbar ohne iOS: **8 CTest-Suiten, frisch 8/8 grün**
  (core/story/skookum/vehicle/intro/ui_audio/gameplay/wwise,
  0,36 s; 2 Warnungen `RoadNetwork.cpp:168` int→float).
- **Swift-App** (`apps/ipad/`, 17.246 Zeilen): SwiftUI-Shell
  + Metal-Renderer. Bridge zum Core über `@_silgen_name`
  (C-ABI, kein Swift-C++-Interop-Header). Das ist tragfähig,
  aber die Aufteilung ist das Problem (siehe 1.3).
- **Build**: CMake erzeugt Xcode-Projekt; GitHub-Actions-
  Workflow `.github/workflows/ios-simulator.yml` baut auf
  `macos-26-intel` unsigniert (`CODE_SIGNING_ALLOWED=NO`)
  Device-IPA + Simulator-App. Kein Signing-Secret, keine
  Developer-Mitgliedschaft nötig. **Das ist der einzige
  kostenlose Xcode-Zugang ohne Mac und funktioniert bereits.**
  Lücke: CI fährt `SDIE_BUILD_TESTS=OFF` — Host-Tests laufen
  in CI nie (BUG-020).
- **Kein lokales Git-Repository** (`git status`: „not a git
  repository"). Push-Stand, Changed-Listen und Commit-
  Zuordnung sind aus diesem Tree nicht prüfbar (BUG-021).
  Jede Lieferung braucht ein Changed-Manifest mit SHA-256.

### 1.2 Genuine (REUSE/COMPAT) — das ist echt und bleibt

| System | Beleg | Status (Teilmenge) |
|---|---|---|
| Archive BIG/BIX/QCMP, 9 Archive, 15.480 Einträge, 0 Decode-Fehler | `Qcmp.cpp`, `PermTemp.cpp`, AUDIT §11.2 | FUNCTIONAL |
| Weltplatzierung 970 Scenes / 346.882 Instanzen, echte Matrizen | `SceneChunk.cpp`, `CityCatalog.cpp`, `WorldStreaming.cpp` | FUNCTIONAL (Simulation), nicht VERIFIED |
| Meshes/Texturen (65.504 / 46.291 valide), Diffuse+Normal per Resource-ID, BC-Upload + LRU-Pool | `PermTemp.cpp`, `PlayableGameView.swift` | FUNCTIONAL (Teilmenge unter Caps) |
| RoadNetwork 841 Segmente / 4.893 Lanes, Linksverkehr, Speed-Limits | `RoadNetwork.cpp`, Traffic-Lane-Following | FUNCTIONAL (Teilmenge) |
| Wei/NPC/Fahrzeug-Meshes, 119 Charakter-Sets, Havok-Clips (9.024 + 1.540 NIS) | `HavokAnim.cpp`, Skinning in Swift | FUNCTIONAL (Teilmenge) |
| DE-Lokalisierung 419 Tabellen / 18.615 Strings, Key→String | `Localization.cpp` | FUNCTIONAL (HUD-Teilmenge) |
| Wwise PCK/HIRC, Event→Media, Clean-Room-Vorbis, 24 Event-Namen verifiziert | `WwiseAudio.cpp`, `WwiseHirc.cpp`, `GameAudio.swift` | FUNCTIONAL (Cue-Teilmenge) |
| Missionskatalog 82 `<mission>`-Definitionen + Dependency-Graph (666 Items), 12 Missionen als Bindings mit echten Objective-Keys/NIS-Daten | `SkookumGameslice.cpp`, `StoryMissions.cpp`, `CampaignIntro.cpp` | CONVERTED (Katalog), s. 1.4 |
| Save-Format v2 (64 B, Checksum) + Persistenz in UserDefaults, Intro-Maske, HUD-Objective aus echtem Story-State | `ContentView.swift:371-510` (Teil C) | INTEGRATED, nicht VERIFIED |
| HUD/Minimap mit echten UI-Texturen + MMAP-Tiles, gefittete Transform | `ContentView.swift`, `GfxMovie.cpp` (nur Parser) | FUNCTIONAL (Nachbau, s. 1.4) |
| Fahrzeug-Handling-Tabelle (10 Klassen aus Entry 421), Bicycle-Modell | `VehiclePhysics.cpp` | FUNCTIONAL, Werte nicht VERIFIED |

Kernsatz bleibt: **Die Engine liest echtes Sleeping Dogs;
sie spielt es noch nicht.** Die Datenlage ist weitgehend
verstanden, die Spiellogik ist es nicht.

### 1.3 Architektur-Schulden (strukturell, nicht kosmetisch)

1. **Monolithen**: `PlayableGameView.swift` 7.698 Zeilen
   (Renderer + Gameplay + Missionen + Kamera + NPCs + Kampf
   in einer Datei, Shader als Inline-Strings via
   `makeLibrary(source:)` Zeile 1104/1556),
   `GameDataImport.swift` 4.086 Z. (Scan + Extraktion + Cache
   + UI), `ContentView.swift` 2.091 Z. (Menüs + HUD + Save +
   Story-Anzeige). Jede Änderung riskiert alles; Swift/Metal
   ist lokal gar nicht kompilierbar (kein `swiftc` auf dem
   Host), also ist CI der einzige Compile-Beweis und das
   iPad der einzige Verhaltens-Beweis.
2. **Toter Demo-Code in der App**: `MetalTestView.swift`
   (1.462 Z., prozedurale Zufallsstadt mit
   `DeterministicRandom`, Zeile 161–1003) und
   `RealTexturePreviewView.swift` (125 Z.) werden in die App
   kompiliert (`CMakeLists.txt` App-Target), aber nirgends
   instanziiert (Grep leer). `shaders/TestScene.metal` gehört
   zu dieser Demo-Schicht. Das ist exakt die „Sandbox/Zufall“-
   Schicht, die der FINAL RESET verbietet — sie darf nicht
   weiter mit ausgeliefert werden, auch nicht unerreichbar.
3. **Doppelte Wahrheit Story** (frisch verifiziert):
   `ContentView` zeigt das echte Objective aus dem
   Story-State (`storyObjectiveText`, Zeile 435, HUD Zeile
   999/1399) und persistiert den Save — aber das Gameplay in
   `PlayableGameView.swift:4296-4322` fährt weiter die
   **erfundene 4-Ziel-Kette** (`missionTargets`: 2 echte
   DE-Zeilen + „Hol die Lockbox“/„Zurück zum Marktstand“,
   Radius 2,4 m, HK$ 500/300/800/1000, Face +0,2, danach
   „Freies Hong Kong“). HUD-Text und Spielziel können also
   auseinanderlaufen. `sdie_story_*`/`sdie_skookum_*` werden
   in `PlayableGameView` gar nicht aufgerufen (Grep leer).
4. **Kampf ist toter Runtime-Pfad**: `enemies = []`
   (`PlayableGameView.swift:3783`), `aggro` wird nirgends
   `true` (nur Default `false`, Zeile 554). CombatAI ist
   host-getestet (CONVERTED), im Spiel unerreichbar.
   Fight-Reward HK$ 1000 / Face +0,25 (Zeile 4290-4295)
   ist erfunden und ebenfalls unerreichbar.
5. **Sichtbare Platzhalter als Sicherheitsnetz**:
   prozedurale Texturen (`makeProceduralTexture`, Zeile
   2028; Asphalt/Brick/Plaster/…), prozeduraler
   Sicherheitsboden, Stage-Straße mit Neonpfählen
   (Zeile 2847-2898, 5843-5844), Legacy-NPC-Schleife
   (Zeile 636, 3653), prozedurales Walk/Punch als Fallback
   (Zeile 5585, 5810, 6893). Ehrlich kommentiert, aber
   sichtbar = genau Burhans 2.2-Kritik („leere Flächen/
   Striche“). FINAL RESET: Fallback darf **nie** sichtbar
   werden; Streaming-Lücke = Ladebildschirm/Fehler-Log,
   nicht Ersatzgeometrie.
6. **Caps statt Dichte**: ca. 28/970 Scenes aktiv, 6.700–
   8.000 gezeichnete Instanzen/Ring (Simulation), Textur-
   Pool 1.600 LRU, Mesh-Caps 2.800/340/160, Crowd-Cap 64
   mit Render-Caps. „Ganze Stadt“ ist damit falsch;
   durchquerbar geplant ≠ sichtbar voll (BUG-006).
7. **Erfundene Werte in echten Systemen**: Rewards
   (`kRewardsArePlaceholders = true`,
   `StoryMissions.hpp:166`), Face/Health-Beträge, Kampf-
   Timings/Schaden, Crowd-Dichte/-Segmente, Licht/Fog/Neon,
   HUD-Layoutgrößen (kein GFx-Renderer, 88 Movies nur
   EXTRACTED), Minimap-Aufhellung + SF-Symbol-Pfeil,
   Fahrzeug-Boost +18 %, Untertitel-Timing 35 s/70 s.
   Alles im Code meist ehrlich markiert — aber es ist
   REPLACE und muss ersetzt, nicht verkauft werden.
8. **Fehlende Systeme komplett**: Skookum-Interpreter
   (711 Binaries, nur Literale EXTRACTED, Entry 97 unparst,
   Symbol-Hash offen), Gameplay-Objekte `0xE7F23AEE`
   (4.763, nur BBox), Polizei/Heat, Waffen/Schießen,
   Vendoren/Shops/Wardrobe, Interiors, Nebeninhalte
   (Favors/Races/Fight Clubs/Karaoke/Lockboxen/Shrines),
   Musik/Radio/Ambient-System, BIK-Decoder (49 Dateien,
   FOUND), GFx-Ausführung, MOPP/Parkour/NavMesh
   (102/82/3 Chunks, FOUND), Lichtprobes/Cell-Umgebung
   (ungenutzt), DXBC-Shader (371, FOUND).

### 1.4 Urteil pro Schicht

- **Daten-Schicht (Parser/Kataloge): genuine, behalten.**
  Das ist der wertvollste Teil und engine-unabhängig.
- **Runtime-Schicht (Streaming/Renderer/Skinning/Audio):
  COMPAT, behalten, aber entkoppeln** (Monolithen splitten,
  Shader aus Swift-Strings in `.metal`-Dateien, Demo-Code
  raus).
- **Gameplay-Schicht (Missionen/Kampf/Crowd-Verhalten/
  Rewards): überwiegend REPLACE oder tot.** Das ist die
  eigentliche Baustelle — nicht die Grafik-Engine.
- **Präsentations-Schicht (HUD/Menüs): SwiftUI-Nachbau mit
  echten Texturen.** Entscheidung GFx-Renderer vs.
  vermessener Nachbau steht aus (BUG-016).

## 2. Engine-Eval: Unreal / Unity / Godot / Custom Metal

Bewertet gegen Burhans harte Constraints: **0 €, kein Mac,
keine Developer-Mitgliedschaft, unsignierte IPA für Feather,
iPad Air M4, echte Dateien zur Laufzeit (nichts Proprietäres
in Repo/IPA), Touch, höchste Authentizität.**

Wichtiger Vorbehalt für alle Fremd-Engines: Keine von ihnen
kennt BIG/BIX/QCMP/Perm-Temp/Havok-Spline/Wwise-Vorbis/
Skookum/GFx. Die gesamte Daten-Schicht (ca. 20.500 Zeilen
C++) müsste als Plugin/GDExtension/Native-Lib mitwandern,
und Meshes/Texturen/Animationen müssten **zur Laufzeit**
aus Burhans Dateien in Engine-Objekte hochgeladen werden
(Baken in ein Projekt würde proprietäre Assets in Repo/IPA
legen — verboten). Was eine Fremd-Engine schenkt (Physik,
NavMesh, Animationsgraph, Editor), ist generisch und
**nicht** das Originalverhalten; was fehlt (Skookum-Logik,
Trigger, Rewards, NIS-Regie, Heat, GFx), fehlt in jeder
Engine gleichermaßen. Ein Wechsel tauscht also den
Renderer — den Teil, der schon funktioniert — und behält
die eigentliche Baustelle.

| Kriterium | Unreal | Unity | Godot | Custom Metal (Ist) |
|---|---|---|---|---|
| Lizenz/Kosten | Frei, 5 % Royalty auf Lifetime-Gross über 1 Mio. USD/Produkt [1][2]. Für 0-€-Privatprojekt faktisch 0 €, aber EULA + Release-Form-Pflicht bei Distribution | Personal frei bis 200.000 USD Revenue+Funding (12 Mon.), Pro 2.310 USD/Sitz/Jahr darüber [3][4]. Runtime-Fee seit 09/2024 abgeschafft | MIT, komplett frei, keine Royalties [4] | 0 €, eigene Lizenz |
| iOS-Export ohne Mac | Editor läuft Win/Linux, iOS-Build braucht Mac+Xcode (Remote-Build per SSH auf einen Mac) [1][2]. Kein kostenloser Cloud-Mac im Standardweg; GitHub-Runner für UE-Editor praktisch ungeeignet (Größe, Build-Zeit, EULA) | Generiert Xcode-Projekt, braucht Mac+Xcode; Build Automation = Cloud-Mac-Minuten (kostenpflichtig nach Freikontingent) [3][4] | Export **muss** auf macOS mit Xcode laufen, Team-ID + Bundle-ID Pflichtfelder [5]. GitHub-Actions-macOS-Runner als Workaround möglich, aber Export-Template + Xcode-Projekt-Pflege nötig | Läuft bereits: GitHub Actions `macos-26-intel`, unsigniert, public Repo = Standard-Runner kostenlos [6] |
| Ohne Developer-Mitgliedschaft / Feather | Signing-Provisioning ist der vorgesehene Weg; unsignierte IPA nur über Umwege, fragil bei Engine-Updates | Wie Unreal: Xcode-Signing vorgesehen; unsigniert = Hack | Team-ID-Pflichtfeld im Exporter [5]; Dummy-ID + unsigniert denkbar, aber nicht der dokumentierte Weg | Bewiesen: `CODE_SIGNING_ALLOWED=NO`, IPA ohne Team, Feather signiert. Keine Entitlements nötig |
| iPad M4 Performance | Stärkster Renderer (Nanite/Lumen mobil eingeschränkt), aber schwerste Runtime, große IPA, Thermal-Risiko bei Open World ohne Original-Streaming-Logik | Mature Mobile-Renderer, gut; Runtime-Overhead + IL2CPP-Builds | Leichteste Runtime, Mobile-Renderer ok, aber 3D-Open-World-Streaming/Instancing (346.882 Instanzen) müsste weitgehend selbst gebaut werden | Renderer exakt auf Daten zugeschnitten (Instancing, BC-Upload, Sektor-Culling, Governor); 59 FPS in 2.2 bei leerer Stadt VERIFIED, dichte Stadt offen |
| Wiederverwendung Ist-Code | C++-Core als Plugin möglich, Swift/Metal-Schicht (17.246 Z.) verloren | C++-Core nur als Native-Plugin + C#-Bridge, Swift/Metal verloren, doppelte Bridge-Pflege | C++-Core als GDExtension möglich, Swift/Metal verloren | Alles bleibt; Host-Tests 8/8 |
| Authentizität | Generische Physik/Animation ≠ Original; Verführung zu „sieht gut aus, ist aber erfunden“ am größten | Gleich | Gleich | Volle Kontrolle, kein Engine-Look dazwischen; REPLACE-Anteile sind sichtbar eigene Entscheidung |
| Risiko | Höchste Umstellung, Build-Infrastruktur ohne Mac am schwächsten | Lizenz-Aktivierung/Account, Cloud-Kostenfalle, Umstellung groß | Kleinste Umstellung der drei, aber Renderer/Streaming-Neubau + Team-ID-Reibung | Monolith-Schuld + fehlende Systeme bleiben eigene Arbeit (kein Editor-Komfort) |

Quellen (Stand 12/2026, Sekundärquellen mit Vendor-Angaben;
vor einer echten Wechsel-Entscheidung Vendor-Seiten direkt
prüfen): [1] syncdev.com/blogs/best-game-engine-for-mobile-games
[2] 9thimpact.com/unreal-engine-vs-unity-which-one-is-right-for-you
[3] didirtech.com/en/blog/unity-or-godot
[4] voyager.so/blog/godot-vs-unity
[5] docs.godotengine.org/en/4.2/tutorials/export/exporting_for_ios.html
[6] macbox.ai/guides/github-macos-runner-cost (Standard-Runner
in public Repos kostenlos; privat 0,062 USD/min macOS).

### Empfehlung (begründet, eindeutig)

**Bei Custom Metal bleiben. Kein Engine-Wechsel.**

1. **Constraint-Beweis**: Nur der Ist-Weg erfüllt heute
   nachweislich alle harten Constraints gleichzeitig
   (0 €, kein Mac via GitHub Actions, keine Mitgliedschaft,
   unsignierte Feather-IPA). Unreal/Unity/Godot brauchen
   für iOS alle Xcode auf einem Mac [1][3][5]; der
   kostenlose Ersatz (GitHub-Runner) ist für Godot
   mühsam, für Unity/Unreal praktisch keine Lösung.
2. **Engpass-Argument**: Der Engpass ist nicht Rendering,
   sondern Spiellogik (Skookum, Trigger, Rewards, Heat,
   NIS-Regie). Keine Fremd-Engine liefert davon irgendetwas.
   Ein Wechsel würde Monate in Renderer-Portierung stecken
   und die Kampagne um keinen Schritt voranbringen —
   Verstoß gegen „höchste Effizienz, Authentizität vor Tempo“.
3. **Asset-Argument**: Laufzeit-Decode aus Burhans Dateien
   ist in der Custom-Engine der Normalfall, in Fremd-Engines
   ein Fremdkörper (Editor-Import ist der Normalfall, Baken
   ist verboten).
4. **Einzige plausible Alternative wäre Godot** (MIT, leicht,
   GDExtension für den C++-Core). Sie wird verworfen, weil
   Streaming/Instancing/Skinning/Audio/HUD trotzdem neu
   gebaut werden müssten und der Team-ID-/Xcode-Exportweg
   schlechter zu Feather passt als der bewiesene Ist-Weg.
   Wiederaufnahme nur, falls Custom Metal an einem
   VERIFIED-Blocker scheitert (z. B. BC-Upload auf M4
   unmöglich + RGBA-Pfad zu langsam auf dem Gerät).

Statt Wechsel: **Foundation-Härtung** (Phase 0 unten):
Demo-Code raus, Monolithen splitten, eine Story-Wahrheit,
sichtbare Platzhalter verbieten, CI-Host-Tests an.

## 3. Roadmap: Kampagne Anfang bis Ende, systematisch

Prinzipien: Jede Phase endet mit **Gerätetest-Gate**
(Burhan, Screenshot/Bericht) — ohne VERIFIED keine
nächste Phase als „fertig“ verkaufen. Gebündelte
Riesen-Updates, keine kleinen Builds. Jede Mission wird
nach derselben Checkliste gebaut: Objectives in
XML-Reihenfolge → Marker/Trigger aus echten Daten
(Gameplay-Objekte/SP_M_*) → NIS komplett (alle Akteure,
Kamera-Clip, Dialog-Audio synchron, Untertitel aus
Cue-Zeiten) → Kampf/Verfolgung mit echten Spawns →
Rewards aus Entry 421 → Save/Checkpoint/Fail → HUD/
Minimap-Blips → Gerätetest. Was nicht belegt ist, steht
im Dev-Menü als PLACEHOLDER, nie im Spiel als Original.

### Phase 0 — Foundation (vor jeder neuen Mission)

1. 2.8.0/35 Gerätetest auswerten (Skript `REPAIR-2.8.md` §5).
   Erst danach sind Stadt-Dichte/Kamera/Crowd/Audio/HUD
   überhaupt bewertbar. **Blockiert durch Burhans Test.**
2. Demo-Schicht löschen: `MetalTestView`,
   `RealTexturePreviewView`, `TestScene.metal` aus App-
   Target (oder als Dev-Werkzeug außerhalb der IPA).
3. Eine Story-Wahrheit: erfundene `missionTargets`-Kette
   löschen; Gameplay liest denselben Story-State wie HUD
   (Objective, Marker, Fortschritt, Save). Kein Geld/Face
   mehr aus erfundenen Zielen.
4. Sichtbare Platzhalter verbieten: prozeduraler Boden/
   Stage/Texturen nur noch als Log + Ladezustand, nie als
   Bild. Streaming muss vor Spielstart die Spawn-Umgebung
   vollständig laden (kein „füllt sich langsam“).
5. Monolithen splitten: Renderer / Streaming / Gameplay /
   Kamera / NPC / Mission-Runtime als getrennte Dateien;
   Shader in `.metal`-Dateien; `GameDataImport` in
   Scan/Extraktion/Cache trennen. Verhalten unverändert,
   Host-Tests bleiben 8/8.
6. CI: Host-Test-Job (cmake+ctest+ASan/UBSan) zusätzlich
   zum iOS-Job; Versions-Grep-Gate; Changed-Manifest +
   IPA-SHA-256 pro Lieferung (BUG-020/021).
7. Lieferform entscheiden (BUG-026): fertige IPA ohne
   Burhans Zutun vs. genau eine Import-Anleitung.
   Nie Spieldateien ins öffentliche Repo.

Exit: 2.8-Gerätebefund liegt vor, kein Demo-/Zufallscode
in der IPA, HUD-Ziel = Spielziel, Host 8/8 + CI grün.

### Phase 1 — Spielsysteme, die jede Mission braucht

1. **Gameplay-Objekte `0xE7F23AEE` dekodieren** (4.763):
   Trigger-Volumen, Spawn-Punkte, POI/Vendor/Audio.
   Ersetzt erfundene Radien/Marker überall.
2. **Rewards/Progression Entry 421** vollständig:
   Cash/Triad/Cop/Face-XP, Level, Upgrades mit echten
   Werten; `kRewardsArePlaceholders` wird `false`.
3. **Kampf erreichbar machen**: Mission-Spawns statt
   Auto-Spawn, echte Gegner-Sets/Clips, Grapple/Umgebung,
   Konter-Fenster aus Daten statt geraten; Waffen/
   Schießen als eigenes System (bisher komplett fehlend).
4. **Polizei/Heat**: Erkennungskreise (Minimap), Verfolgung
   über RoadNetwork, Festnahme/Fail. Voraussetzung für
   NMC-Flucht und freies Spiel.
5. **NIS-Runtime komplett**: alle Akteure, Kamera-Clip als
   Kamera, Props, LightRig (`0x1418DD74`), Face/Float-
   Tracks, Dialog-Audio aus SFX.pck synchron per
   Cue-Labels, Untertitel aus `german_NIS` mit Cue-Zeiten,
   Skip. Eine Runtime für alle 282 Szenen-Marker.
6. **Save/Checkpoint/Fail**: Missionsstart-Checkpoint,
   Fail-Bedingungen (FAIL/WARN-Keys sind FOUND, Semantik
   offen), Replay/Complete-Screens mit echten Rewards,
   mehrere Slots wie im Original (Anzahl n. g.).
7. **Welt ohne Netz**: Original-Licht (Cell-Umgebung
   `0x7480E00F`/`0x89A7BDF7`, Lichtprobes `0xAEDF1081`),
   `__NIGHT`-Varianten zeitabhängig, Material-Slots
   (Emissive/Specular/Alpha) inventarisieren, Kollision
   MOPP/Parkour wo vorhanden, Interiors betretbar.
8. **Minimap/Karte komplett**: GPS-Route (Tail-Graphen),
   Farb-/POI-/Polizei-Blips, WorldMap mit Wegpunkt/
   Schnellreise, Original-Farben statt Aufhellung.
9. **Audio komplett**: Musik/Radio/Ambient-Zonen
   (HIRC/RTPC/States), 3D-Positionierung, Ambient-Zeilen
   (786 DE-Zeilen ungenutzt), NIS-Dialog für alle Szenen.

Exit: Ein Missions-Durchlauf ohne einen einzigen
erfundenen Wert (außer markierten PLACEHOLDERn im
Dev-Menü) ist auf dem Gerät VERIFIED.

### Phase 2 — Intro + Akt 1 (belegte Reihenfolge)

Dependency-Graph (Global.big Entry 406), keine erfundene
Reihenfolge. Pro Mission Checkliste aus §3-Kopf.

1. `M_STARTER` → `M_WTHK` (Welcome to Hong Kong, 5 Slices,
   23:30 heavyrain) → `M_GU` (Getting Up, 29 Objectives,
   Kampf-Tutorials) — Intro-Kette inkl. NIS-Cluster
   GAME_INTRO_OPENING/ARREST/INTRO2/3, überspringbar.
   App startet hier, nicht im Night-Market-Slice.
2. `M_VE` Vendor Extortion (23 Objectives, VE1…VE_4) —
   erste echte Mission statt 4-Ziel-Kette.
3. `M_NMC` Night Market Chase (10 Objectives, Verfolgung
   + Polizei) → `E_OutToOpenWorld` (Open World öffnet).
4. Fehlende Akt-1-Missionen ergänzen: `M_SU`, `M_MB`
   (Voraussetzungen für BBC/C_PS3), dann `C_PS` Popstar
   Lead Teil 1–2, `M_AM` Amanda, `C_PS3`, `M_BBC` Club
   Bam Bam (Karaoke-Minispiel nötig).
5. `M_PB` Not Ping / Pendrew's Bugs (Foto/Abhören),
   `C_R` Hotshot Lead Teil 1–2 (Rennen auf RoadNetwork),
   `M_TG`, `M_SS` (Voraussetzungen für UP/C_R2).

Exit: Akt 1 von M_STARTER bis M_PB/C_R2 auf dem Gerät
durchspielbar, Save über App-Neustart VERIFIED.

### Phase 3 — Akt 2 (verschachtelte Leads auflösen)

1. `M_CK1–3` ergänzen (Voraussetzungen PB/BTB/WED/C_R4).
2. `M_UP` Uncle Po → `M_BTB` Bride to Be → `M_WED`
   The Wedding → `C_R4` Hotshot-Abschluss.
3. `M_MCR` Mrs. Chu's Revenge und `M_TNB` Meet the New
   Boss (parallel, beide nach C_R4; Schießerei- und
   Polizei-Flucht-Systeme aus Phase 1 nötig).
4. Alle bis hierher externen Prerequisites
   (`externalPrerequisites`) werden erzwungen, sobald die
   Missionen existieren — keine stillen Skips.

Exit: Akt 2 komplett, verschachtelte Leads mit
Teil-Abschlüssen wie im Original, Gerätetest pro Mission.

### Phase 4 — Akt 3 bis Finale

1. Restliche Story-Missionen aus dem 82er-Katalog in
   Dependency-Reihenfolge ergänzen (u. a. `M_HS` Hospital
   Shootout; vollständige Liste steht als Daten in
   `SkookumGameslice.cpp`, Reihenfolge wird aus dem
   Graphen gelesen, nicht erfunden).
2. Finale `M_BSL` + Abspann/Complete-State, danach
   freies Spiel mit allen freigeschalteten Systemen.
3. **Skookum-Interpreter als kritischer Pfad parallel**:
   Opcodes + Symbol-Hash + Entry 97. Bis dahin ist jede
   Mission ein ehrlich markierter Nachbau aus
   XML/Objectives/NIS/Spawns; mit Interpreter werden
   Aktivierung/Timing/Fail/Rewards datengetrieben echt.
   Entscheidungspunkt nach Akt 1: Interpreter-Forschung
   vs. weiter Nachbau pro Mission (Kosten/Nutzen ehrlich
   gegen Restmissionen rechnen).

Exit: Kampagne Anfang→Ende auf dem Gerät durchgespielt
(Burhan), jede Mission einzeln VERIFIED, kein PLACEHOLDER
mehr im Story-Pfad.

### Phase 5 — Nebeninhalte + Vollständigkeit (Original-Reihenfolge der Freischaltung)

Favors, Races, Fight Clubs, Karaoke/Minigames (GFx-Screens
nativ oder GFx-Renderer, Entscheidung BUG-016), Lockboxen/
Health Shrines/Jade-Statuen/Kamera-Hacking aus Gameplay-
Objekten, Vendoren/Shops/Wardrobe/Safehouse, Upgrades-Menü
mit echten Werten, Statistiken, DLC-Inhalte nur falls in
Burhans Dateien vorhanden (FOUND prüfen, nichts erfinden),
BIK-Video zuletzt (Clean-Room-Decoder oder bewusster
Verzicht mit Standbild, ehrlich benannt), Fonts aus
`UI.big`, Crowd/Traffic originalnäher (Pedestrian-Daten
suchen, Ampeln sec4/sec5, Fahrer, Fahrzeugvielfalt alle
81 Modelle, geparkte Autos aus Platzierung).

Exit: 100-%-Checkliste gegen Original-Inventar
(AUDIT §11.2) ohne Unsupported-Zeile im Story-/Open-
World-Pfad; Rest ehrlich als offen benannt.

### Was die Roadmap nicht verspricht

- Keine Termine. Skookum-Bytecode, Gameplay-Objekt-
  Innenleben und GFx sind Forschungsrisiken mit offenem
  Ausgang; Static Recompilation ist geprüft keine
  Abkürzung (`docs/STATIC-RECOMPILATION.md`), EXE bleibt
  Spezifikations-Orakel. SDmodding/OpenMW/re3 nur
  Architektur-Referenz, kein Code (keine Lizenz).
- Kein „ganzes Spiel“ als Claim, bevor Phase 4 auf dem
  Gerät durchgespielt ist. Bis dahin gilt pro System
  exakt die Status-Tabelle oben.

## 4. Evidence dieses Audits

- Host frisch: `cmake -S . -B /tmp/sdie-finalreset-build
  -DSDIE_BUILD_IPAD_APP=OFF -DSDIE_BUILD_TESTS=ON`
  (Release), Build Exit 0, `ctest` **8/8 bestanden**,
  0,36 s. Warnungen: 2× `RoadNetwork.cpp:168`.
  Swift/Metal lokal nicht kompiliert (kein `swiftc`).
- Greps frisch: `missionTargets` `PlayableGameView.swift:
  4296`, `enemies = []` Zeile 3783, `aggro` nur Default
  `false` Zeile 554, `MetalTestView(`/`RealTexturePreview
  View(` nirgends instanziiert, `sdie_story_*` in
  `PlayableGameView`/`GameDataImport` nicht aufgerufen,
  Save-Persistenz `ContentView.swift:371-510`,
  keine Spieldatei im Tree (`find` leer).
- Code-Umfang: Swift 17.246 Zeilen, C++-Core + Tests
  25.198 Zeilen; größte
  Dateien `PlayableGameView.swift` 7.698,
  `GameDataImport.swift` 4.086, `WwiseAudio.cpp` 3.522.
- Geändert durch Worker A: **nur diese Datei**. Kein
  Code, daher keine neue Foundation nötig; Foundation-
  Arbeit ist Phase 0 und braucht erst den 2.8-Gerätebefund
  plus Integrator-Freigabe. Nicht gepusht (kein lokales
  Git-Repository vorhanden).
