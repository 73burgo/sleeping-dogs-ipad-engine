# Bug-Datenbank + Subsystem-Inventar (FULL REPAIR Teil D)

Stand: 24.12.2026, ca. 19:22 Uhr Europe/Berlin. Nur Audit/Doku/Tests,
**kein App-Code geändert, nicht gepusht**. Snapshot des lokalen Trees
(kein Git-Repository vorhanden, s. BUG-021). Parallel laufende Arbeit
anderer Teile kann Zeilennummern verschieben; Befunde sind am Snapshot
geprüft und mit Datei:Zeile belegt.

Quellen: Code (`apps/ipad/*.swift`, `engine/core/`, `tests/unit/`),
`docs/AUDIT-ORIGINAL.md` §11–14, `docs/WORLD-FIX-2.7.md`,
`docs/CAMPAIGN-INTRO.md`, frischer Host-Testlauf + ASan/UBSan-Lauf
(s. `docs/REPAIR-2.8.md` §Evidence), IPA-Inhaltsprüfung.

## 0. Status-Definitionen (verbindlich, löst Taxonomie-Konflikt)

`docs/CAMPAIGN-INTRO.md` definiert VERIFIED als „Host oder Gerät",
`docs/AUDIT-ORIGINAL.md` §11.1 als „nur Burhans iPad". Das ist ein
Widerspruch (BUG-022). Verbindlich ab hier die strenge Lesart:

- **FOUND** — in Burhans Originaldateien gezählt/identifiziert.
- **EXTRACTED** — Format dekodiert, Inhalt offline/Parser lesbar.
- **CONVERTED** — als Engine-Daten/Code abgebildet.
- **INTEGRATED** — im Runtime-Pfad der App für den Spieler erreichbar
  (nicht nur C++-Daten, Test oder toter Code).
- **FUNCTIONAL** — INTEGRATED + Ende-zu-Ende belegt (Host-Test,
  Offline-Simulation an echten Daten, Software-Render).
  Host-Tests allein machen ein nicht verdrahtetes System **nicht**
  FUNCTIONAL, nur CONVERTED+host-getestet.
- **VERIFIED** — von Burhan auf dem iPad in genau diesem Build
  bestätigt. Letzter Geräte-Befund überhaupt: **2.2.0 Build 29,
  negativ** (Stadt fast leer, nur Striche, Kamera nur im Stand frei,
  59 FPS bei fast leerer Stadt, Wei mit echtem Outfit, deutsche
  Mission aktiv). Alles aus 2.3–2.7 ist höchstens FUNCTIONAL.

Prioritäten: **P0** = Release-Blocker / falsche Behauptung /
Kernspiel fehlt. **P1** = sichtbar falsch oder System nicht echt.
**P2** = Qualität/Vollständigkeit. **P3** = Hygiene.

## 1. Subsystem-Inventar

Legende: ● erreicht, ◐ Teilmenge, ○ nicht erreicht, — nicht anwendbar.
Zahlen aus AUDIT-ORIGINAL §11.2 (Offline-Zensus an Burhans Dateien),
Status gegen den Runtime-Code des Snapshots geprüft.

| Subsystem | FOUND | EXTRACTED | CONVERTED | INTEGRATED | FUNCTIONAL | VERIFIED | Beleg / Gap |
|---|---|---|---|---|---|---|---|
| Spieldateien gesamt (242) | ● | ◐ | ◐ | ◐ 9 BIG + 3 PCK | ◐ | ○ | 49 BIK, 154 CAB, 10 EXE/DLL ungenutzt; IPA enthält keine Spieldateien (BUG-026) |
| BIG/BIX + QCMP (9 Archive, 15.480 Einträge) | ● | ● 0 Decode-Fehler | ● Parser | ● | ● | ○ | Kernpfad echt; Geräte-Decode seit 2.2 nicht erneut bestätigt |
| Perm/Temp-Paarung | ● | ● | ● | ● | ● | ◐ 2.2 indirekt | Durchbruch 1.3; Slot-Identität per Resource-ID neu (2.7), unverifiziert |
| Texturen (46.291 valide) | ● | ◐ Stichproben+Runtime | ● BC1/2/3-Upload+RGBA-Fallback | ◐ Pool-Cap 1.600 LRU, 384/Entry | ◐ | ○ | BC auf M4 angenommen (apple7-Gate), Cap-verdrängte Menge nicht gezählt |
| Meshes (65.504 valide) | ● | ◐ | ● Instancing/Skinning | ◐ Caps 2.800/340/160 | ◐ | ○ | Rest cap-verdrängt, nicht gezählt |
| Welt-Scenes/Instanzen (970 / 346.882) | ● | ● 965/970 Formel exakt | ● Streaming-Plan | ◐ ~28 Scenes/~70k aktiv (Simulation) | ◐ Simulation | ○ (2.2: fast leer) | 317/54.014 Modell-Refs ungelöst; Sicherheitsboden+Stage-Fallback existieren (BUG-005) |
| Renderer Metal (Instancing, Schatten, Normal, SSAO/Bloom, ACES) | — | — | ● eigener Renderer | ● | ◐ Host/Simulation | ○ | 371 DXBC-Shader FOUND, 0 ausgewertet; Licht erfunden (BUG-019) |
| Kollision/Boden (AABB + Geo-Dreiecke) | ◐ MOPP 102/Parkour 82/NavMesh 3 nur FOUND | ○ Interna | ● AABB-Näherung | ● | ◐ Host-Tests | ○ | Ground-/Baum-Fixes 2.7 nur Code-Audit (BUG-009) |
| Wei / Charaktere (119 Sets, 2.827 Skeleton-Chunks) | ● | ◐ 61 Rigs im Detail | ● FK/Skinning | ◐ Wei+Crowd-Teilmenge | ◐ | ◐ Wei-Outfit 2.2 | Kopf-/Set-Paarung Heuristik; Face-/Float-Tracks offen |
| Havok-Animation (9.024 Clips) | ● | ◐ Stichproben exakt | ● Spline+Blending | ◐ Loco/Combat/PED-Teilmenge | ◐ | ○ | Genutzte Clip-Menge nicht gezählt |
| NIS (1.540 Clips, 282 Marker, 156 LightRigs) | ● | ● Decoder exakt | ◐ 48 Szenen/12 Missionen + 20 Intro-Szenen als Daten | ◐ 1 Ausschnitt Wei+Winston | ◐ | ○ | Keine Kamera/Props/LightRig/Dialog-Sync; Untertitel-Timing erfunden |
| Story/Missionen (107 Def., 82 `<mission>`, 99 Objective-Listen) | ● | ● | ● Katalog+12 Bindings | ○ **0 original spielbar** | ○ | ○ | Spielbar ist erfundene 4-Ziel-Kette (BUG-003) |
| Campaign-Intro (M_STARTER→M_NMC) | ● | ● | ● Daten+Statusflags | ◐ nur Zähler im Dev-Menü (`ContentView.swift:1306`) | ○ | ○ | App startet im Night-Market-Slice, nicht bei M_STARTER |
| Skookum (711 Binaries, 1.425 Klassen) | ● | ◐ 49.537 Literale, 41/82 zugeordnet | ◐ Literal-Parser | ○ 0 ausgeführt | ○ | ○ | Kein Interpreter, Entry 97 (1,08 MB) unparst, Symbol-Hash offen (BUG-015) |
| Gameplay-Objekte `0xE7F23AEE` (4.763) | ● | ◐ nur BBox/Name | ◐ 13 `SP_M_*`-Spawn-Sets | ○ | ○ | ○ | Trigger/POI/Vendor-Innenleben offen (BUG-029) |
| Lokalisierung DE (419 Tabellen, 18.615 Strings) | ● | ● alle exakt geparst | ● Key→String | ◐ HUD/Menü-Teilmenge | ◐ | ◐ DE-Text 2.2 | 786 Ambient-Zeilen ungenutzt; `$`-Key→u32-Hash offen; kein direkter Unit-Test (BUG-025) |
| HUD/Menüs (2.458 UI-Texturen, 88 GFx) | ● | ◐ Texturen; GFx-Container inflatieren | ◐ SwiftUI-Nachbau | ● | ◐ | ○ | Kein GFx-Renderer, Werte/Fonts/Layout geraten (BUG-012/016) |
| Minimap (633 Tiles) | ● | ● Transform-Fit <0,01 px | ● 3×3-Stitching | ● 1 Objective-Blip | ◐ | ○ | Kein GPS/Blips/Rotation, SF-Symbol-Pfeil, aufgehellt (BUG-013) |
| Crowd/NPC-AI | ◐ Körper/Köpfe echt | ● Sets/Clips | ● eigene Logik | ● Cap 64, Render-Caps 9/0 bei <34 FPS | ◐ Host | ○ | Segmente/Dichte/Timings erfunden, keine Original-Ped-Daten (BUG-008) |
| Kampf (CombatAI + THG/STR-Clips) | ● Clips | ● | ● State-Machine | ○ **nicht erreichbar**: `enemies` wird nie befüllt, `aggro` nie `true` | ○ nur Host-Test | ○ | Zivilisten-Angriff gefixt, aber Kampf-Trigger fehlt komplett (BUG-007) |
| Traffic (RoadNetwork 841 Segm./4.893 Lanes) | ● | ● traversierbar | ● Lane-Splines | ◐ Lane-Following Teilmenge | ◐ | ○ | 1 Modell für alle, keine Fahrer/Ampeln (sec4/sec5 offen) |
| Fahrzeug/Fahren (81 Modelle, 181 Handling-Sets) | ● | ◐ 181 Sets konvertiert (129 Auto), Semantik erschlossen | ● Converter+Bicycle-Modell | ◐ 1 fahrbares Modell, Traffic-Komposition/Handling original | ◐ Host+Offline-Render LIMO01 | ○ | Räder nur LIMO01 verifiziert, Boost deaktiviert (BUG-014) |
| Audio Wwise/HIRC (44.740 Streams, 1.376 Banks) | ● | ● Event→Media aufgelöst | ● Vorbis-Rekonstruktion | ◐ Cue-Teilmenge, 24 Event-Namen verifiziert | ◐ | ○ | Kein Musik/Radio/Ambient/3D/RTPC, NIS-Dialog nicht synchron (BUG-011) |
| Video BIK (49) | ● | ○ | ○ | ○ | ○ | ○ | Kein Decoder (BUG-017) |
| Save/Checkpoint | ◐ Original hat System | ○ | ○ | ○ nur RAM + HUD-Layout + Bookmark in UserDefaults | ○ | ○ | Neustart = Anfang (BUG-004) |
| Polizei/Heat, Vendoren, Interiors, Nebeninhalte | ◐ Icons/Texte | ○ | ○ | ○ | ○ | ○ | Komplett fehlend (BUG-018) |
| Touch-HUD adaptiv (2.7) | — | — | ● | ● Code | ○ Swift nie kompiliert im Host | ○ | Multitouch nur Gerät (BUG-002) |
| Kamera frei (auch beim Laufen) | — | — | ● | ● Code seit 2.3 | ◐ Code-Audit | ○ (2.2 negativ) | Geräte-Beweis fehlt |
| Game-Data-Import/Extraktion + Cache v33 | ● | ● | ● | ● | ◐ | ◐ bis 2.2 | Cache-Version muss bei Extraktions-Änderung steigen (Gate, REPAIR-2.8) |
| Build/CI/IPA | — | — | ◐ | ◐ IPA baubar | ◐ | ○ | Falsch etikettiert, CI ohne Host-Tests, kein Git (BUG-001/020/021) |

## 2. Bug-Datenbank

| ID | Prio | Subsystem | Befund (Evidence) | Status / nächster Schritt | Verifikation nötig |
|---|---|---|---|---|---|
| BUG-001 | P0 | Build/Version | `SleepingDogsIPadEngine-2.7.0-unsigned.ipa` (SHA-256 `bee09fef…e2fe5`, 3.319.720 B) enthält `CFBundleShortVersionString=2.6.0`, `CFBundleVersion=33`, Binary-String `2.6.0` + „Milestone 23“ (eigene IPA-Prüfung, REPAIR-2.8). Tree steht jetzt auf 2.7.0/34 (`CMakeLists.txt:4,106`, `EngineInfo.cpp:10`), ist aber seit der IPA weiter verändert (WORLD-FIX/CampaignIntro) — gleicher Versionsstand für anderen Inhalt. | Offen. Nächste Lieferung **muss** 2.8.0/35 sein, alle Stellen synchron (Liste in REPAIR-2.8 §2). Kein App-Code in Teil D, daher hier nur dokumentiert. | IPA-Info.plist + Binary-Strings + Dateiname identisch; Hash notiert |
| BUG-002 | P0 | Alle sichtbaren Systeme | Kein Geräte-Befund seit 2.2.0 (negativ). Dichte Stadt, Kamera beim Laufen, Crowd, Audio-Hooks, Adaptive HUD, BC-Upload, SSAO/Bloom, Boden/Baum, NPC-Farbe, Dev-Menü: alle nur Host/Offline/Code-Audit. Swift/Metal kompiliert lokal gar nicht (kein `swiftc`/`xcodebuild` auf dem Host, geprüft). | Offen. Keine dieser Sachen als Fakt verkaufen; Gerätetest-Skript in REPAIR-2.8 §5. | Burhan-Screenshots/Bericht pro Punkt |
| BUG-003 | P0 | Story | Spielbare Kette hartcodiert `PlayableGameView.swift:3974` `missionTargets`: 4 Ziele an Render-Koordinaten, 2 echte DE-Zeilen + 2 erfundene („Hol die Lockbox“, „Zurück zum Marktstand“), Radius 2,4 m, HK$ 500/300/800/1000, Face +0,2 — alles erfunden. `sdie_story_*`/`sdie_skookum_*`-Bridges existieren in C++, werden in Swift **nirgends** aufgerufen (Grep: nur `sdie_intro_*`-Zähler). | Offen. StoryMissions/CampaignIntro in Swift verdrahten, Kette löschen (AUDIT Roadmap A1). | Host-Test der Verdrahtung + Gerät: echte Objectives in XML-Reihenfolge |
| BUG-004 | P0 | Save | Fortschritt/Geld/Face/Health nur RAM (`PlayableInputModel`). Persistiert werden nur HUD-Layout und Ordner-Bookmark (`UserDefaults`, Grep). Kein Checkpoint/Fail/Restart. | Offen. Save v1 (Mission, Geld, Position, Face/Health), Checkpoint=Missionsstart. | Host-Test Roundtrip + Gerät: App-Neustart behält Stand |
| BUG-005 | P1 | Welt/Streaming | Prozeduraler Sicherheitsboden (220×220 m) + Stage-Straße als Fallback existieren weiter; bei Streaming-Lücken sichtbar = genau Burhans 2.2-Kritik. Streaming-Fixes 2.7 (Drain, Wanted-Semantik, Resident-Reload, Backoff) nur Code-Audit + C++-Planer-Host-Tests. | Teilweise gefixt (Code), unverifiziert. Fallback nur noch als Log, nie sichtbar. | Gerät: Stand 60 s am Spawn + Fahrt durch 3 Districts, keine Löcher/Platten |
| BUG-006 | P1 | Dichte/Caps | Stadt ist budgetierte Auswahl: ~28/970 Scenes aktiv, 6.700–8.000 gezeichnete Instanzen/Ring (Simulation), Textur-Pool 1.600 LRU, Mesh-Caps. „Ganze Stadt“/„volle Dichte“ ist damit falsch. `__NIGHT`/`__FESTIVAL`-Varianten verworfen. | Offen, ehrlich benennen; Caps erst nach Geräte-FPS bewerten. | Gerät-FPS + sichtbare Dichte zusammen, nicht getrennt |
| BUG-007 | P1 | Kampf | 2.7-Fix echt: kein Auto-Spawn, `aggro=false` Default, C++ aggrot nicht per Distanz (Host-Test „civilian does not attack on proximity“ grün). Aber: `enemies` wird im Snapshot nirgends befüllt (nur `enemies = []`, `PlayableGameView.swift:3471`), `aggro` nirgends `true` gesetzt (Grep). Kampf, Konter, Fight-Reward (HK$ 1000, Face +0,25, ebenfalls erfunden) sind toter Runtime-Pfad. | Offen. Mission-/Story-Kampf-Trigger verdrahten statt Auto-Spawn; bis dahin „freie Erkundung friedlich, Kampf nicht erreichbar“ sagen. | Host-Test Trigger + Gerät: Kampf startet nur per Mission |
| BUG-008 | P1 | Crowd | Verhalten erfunden: Segmente aus Markt-Loop/Straßenrändern, Dichte 11–13/100 m, Cap 64, Panik-Radien, Render-Caps. Körper/Clips echt, Verhalten nicht. Legacy-Fallback 4 NPCs auf erfundener Schleife. | Offen. Original-Ped-Daten suchen oder als COMPAT benennen. | Gerät: Dichte + kein Wegpoppen im Sichtfeld |
| BUG-009 | P1 | Kollision/Boden | AABB-Näherung statt MOPP/Parkour/NavMesh (102/82/3 Chunks nur FOUND). 2.7-Fixes (Ground-Rolle, Step 0,45 m, Baumkrone kein Boden/Wand, kein Teleport aus Riesen-AABB) ohne Swift-Host-Test. | Gefixt (Code), unverifiziert. | Gerät: Treppen, Markisen, Bäume, Wände, kein Hochklettern/Sinken |
| BUG-010 | P1 | NPC-Textur | Roter NPC: Ursachen (Index-only Slot, HANDS-Fallback, Ganzkörper-Rot-Tint) in 2.7 adressiert, nur Code-Audit. Telegraph jetzt 1,35/0,85/0,80 + HUD-Prompt (Prompt-Text erfunden). | Gefixt (Code), unverifiziert. | Gerät-Screenshot NPCs nah, keine Fremd-/Rot-Textur |
| BUG-011 | P1 | Audio | Cues echt (24 Event-Namen gegen SFX-Banks verifiziert), Auswahl/Timing Engine-Design. Kein Musik/Radio/Ambient-System, kein NIS-Dialog-Sync, kein 3D/RTPC/State. Feste Media-ID-Demo-Fallbacks. | Offen. | Gerät: Schritte/Schläge/UI hörbar, keine Doppel-/Fehl-Cues |
| BUG-012 | P1 | HUD/Menü | SwiftUI-Nachbau mit echten Texturen; Face/Health/Geld-Werte erfunden, keine Triad/Cop-XP/Heat/Waffe, Systemschrift statt Original-Fonts, erfundene Texte („JETZT BLOCK = KONTER!“, „… HP“). Debug jetzt nur Dev-Menü (Code geprüft, `ContentView.swift:1274ff`), unverifiziert. | Offen. Werte an echte Systeme koppeln oder als Platzhalter kennzeichnen. | Gerät: normales HUD ohne Debug, Werte plausibel |
| BUG-013 | P2 | Minimap/Karte | 1 Blip, kein GPS (Tail-Graphen undekodiert), keine Farb-/POI-/Polizei-Blips, Nord fest, Spieler-Pfeil SF Symbol, Tiles aufgehellt (+0,28/1,15). Große Karte erfundenes Fenster ohne Wegpunkt/Schnellreise. | Offen. | Gerät: Blip folgt Ziel, Tiles lesbar ohne Wash |
| BUG-014 | P2 | Fahrzeug | 1 fahrbares Modell, Traffic 1 gerendertes Modell für alle (Identität/Handling seit FINAL-RESET-VEHICLE-TRAFFIC aus Spawnsets konvertiert), keine Fahrer/Ampeln/geparkte Vielfalt. Handling-Semantik aus Größenordnung erschlossen, Boost deaktiviert (kein Original-Feld). Räder/Radkästen nur LIMO01 verifiziert, Lenk-Vorzeichen offen. | Teilweise: Converter+Traffic-Foundation Host-getestet, Modellvielfalt/Fahrer/Ampeln offen. | Gerät: Einsteigen, Fahren, Lenken, Räder drehen/steuern korrekt, Traffic bremst vor Wei |
| BUG-015 | P1 | Skookum | Kein Bytecode-Interpreter; Opcodes/Symbol-Hash/Entry 97 offen. Konsequenz: Objective-Aktivierung, Fail-Timer, Rewards, Spawn-Posen können nicht aus Skripten kommen. | Offen, Engpass für „ganzes Spiel“. Bis dahin jede Mission ehrlich als Nachbau markieren. | — (Forschung) |
| BUG-016 | P2 | GFx | 88 Movies (+6 Boot) EXTRACTED (Container), 0 ausgeführt. Layout/Animation Augenmaß. | Offen, Entscheidung nötig (Renderer vs. vermessener Nachbau). | — |
| BUG-017 | P2 | Video | 49 BIK FOUND, kein Decoder, Menü-Loops durch Standbilder ersetzt. | Offen, niedrige Prio. | — |
| BUG-018 | P1 | Polizei/Nebeninhalte | Heat/Verfolgung/Festnahme, Vendoren/Shops/Wardrobe, Favors/Races/Fight Clubs/Karaoke/Minigames/Lockboxen/Shrines/Statuen, Interiors: alles fehlend, obwohl Missionen es verlangen. | Offen. Reihenfolge AUDIT Roadmap C/D. | — |
| BUG-019 | P2 | Licht/Material | Licht/Fog/Neon gesetzt, nicht original; Cell-Umgebung (656×2 Chunks) + 224.986 Lichtprobe-Records ungenutzt; Material-Slots jenseits Diffuse/Normal/Specular-Alpha nicht inventarisiert. | Offen. | Gerät-Tag/Nacht-Screenshots gegen Original-Referenz |
| BUG-020 | P1 | CI/Tests | `.github/workflows/ios-simulator.yml` baut nur iOS (Device+Simulator) mit `SDIE_BUILD_TESTS=OFF` — Host-Tests laufen in CI **nie**, kein Sanitizer-Job, kein Swift-Test. Ein Push kann C++-Tests brechen, ohne dass CI es merkt. | Offen (Workflow nicht in Teil-D-Hoheit). Host-Job ergänzen: cmake+ctest+ASan/UBSan. | CI-Lauf grün inkl. 6/6 |
| BUG-021 | P1 | Integrität | Kein lokales Git-Repository (`git status`: „not a git repository“). „Nicht gepusht“, Changed-Listen und Commit-Zuordnung sind aus diesem Tree nicht prüfbar; kein Build-Log zur IPA. | Offen. Vor Lieferung: Changed-Manifest mit Hashes (REPAIR-2.8 §3). | Manifest liegt der IPA bei |
| BUG-022 | P2 | Doku-Konsistenz | Veraltet/widersprüchlich: README-Kopf „Milestone 13 (1.4.0)“, `milestoneName()` „Milestone 23“ bei 2.7.0, `GameDataImport.swift:1035` „Generated by SD Engine 2.5.0 (build 32)“, „Host-Tests 4/4“ (MILESTONE-24/25/26, Teil A/C) und „5/5“ (AUDIT §14) vs. aktuell 6 Suiten, VERIFIED-Definition CAMPAIGN vs. AUDIT (§0 hier). | Offen. Beim 2.8-Bump mitziehen (REPAIR-2.8 §2). | Grep ohne Altstände |
| BUG-023 | P3 | Toter Code | `MetalTestView.swift` (1.462 Zeilen, „Milestone 2 City District“, 10× `fatalError`) + `RealTexturePreviewView.swift` (125 Zeilen) werden in die App kompiliert, aber nirgends instanziiert (Grep). | Offen. Entfernen oder als Dev-Werkzeug kennzeichnen (nicht Teil D). | Build ohne sie / Dev-Menü-Eintrag |
| BUG-024 | P3 | Warnungen | Host-Build Release: 3 Warnungen — `RoadNetwork.cpp:168` 2× int→float Conversion, `SkookumGameslice.cpp:490` `a \|\| b && c` ohne Klammern (Semantik aktuell wie vermutlich gemeint, aber fragil). | Offen, trivial. Klammern + Casts. | Warnungsfreier Host-Build |
| BUG-025 | P2 | Testabdeckung | 6 Suiten, ~518 Check-Aufrufe (312 core/76 wwise/48 story/37 vehicle/25 skookum/20 intro). `Localization.hpp` in keinem Test inkludiert; Swift-Schicht (7.211 Zeilen PlayableGameView, 4.086 GameDataImport) und Metal-Shader ohne jeden Test; keine Fuzz-/Malformed-Input-Tests für Parser (QCMP/PermTemp/HIRC/Wwise), keine Perf-Tests. | Offen. Plan §4. | Neue Tests grün + ASan |
| BUG-026 | P1 | Lieferform | IPA enthält nur Binary/metallib/Assets/Icons/Info.plist — keine Spieldateien (korrekt fürs Repo, aber Burhan erwartet fertige IPA ohne eigenes Einfügen; App legt Marker „Kopiere deinen SleepingDogs-Ordner…“ an, `SleepingDogsIPadApp.swift`). Erwartung vs. Lieferform klaffen. | Offen, Entscheidung des Integrators: lokale Injektion wie beim Cover-Icon oder klare Import-Anleitung. Nie Spieldateien ins öffentliche Repo. | Burhan startet ohne Zusatzschritt oder mit genau einer Anleitung |
| BUG-027 | P1 | Performance | Kein FPS-Wert vom Gerät seit 2.2 (59 FPS, fast leere Stadt). Governor senkt still SSAO/Render-Scale (bis 0,65) und Shadow-Rate — „60 FPS“ kann bei 65 % Scale + ohne SSAO erreicht sein und wäre trotzdem kein Original-Look. Kein Frame-Time-Perzentil-/Speicher-/Thermal-Logging. | Offen. Messprotokoll §4.2; FPS nur mit Scale/SSAO/Crowd-Cap zusammen berichten. | Gerät-Protokoll §4.2 ausgefüllt |
| BUG-028 | P2 | NIS/Charaktere | NIS nur Wei+Winston an erfundener Position, Kamera-Clip extrahiert aber nicht abgespielt, weitere Akteure/Props/LightRig/Face fehlen, Untertitel 3 Zeilen mit 35 s/70 s-Raten, Start per Button statt Missionsfluss. | Offen. | Gerät: NIS mit Kamera+Dialog+Untertiteln synchron |
| BUG-029 | P2 | Rewards/Trigger | `kRewardsArePlaceholders = true` (`StoryMissions.hpp:166`); Radien/Defeat-Zahlen/Marker erfunden, echte Werte vermutlich Entry 421 + Gameplay-Objekte (4.763, Innenleben undekodiert). | Offen, im Code ehrlich markiert — so lassen, bis dekodiert. | — |
| BUG-030 | P2 | Extraktion-Cache | Cache v33 (`GameDataImport.swift:1238,1273`). Ändert 2.8 Extraktion/Prioritäten ohne Cache-Bump, testet Burhan still den alten Stand. | Gate in REPAIR-2.8 §2. | Cache-Version = Release-Stand |

## 3. Claims vs. Runtime (Gap-Tabelle)

| Claim | Runtime-Realität | Urteil |
|---|---|---|
| „12 Missionen“ / „Story-Kette“ | C++-Daten/Bindings; Swift verdrahtet sie nicht, spielbar ist BUG-003-Kette | CONVERTED, nicht INTEGRATED |
| „Intro-Kampagne“ | Katalog + Dev-Menü-Zähler; Start im Night-Market-Slice | CONVERTED |
| „Ganze Stadt / dichte Stadt“ | ~28/970 Scenes aktiv (Simulation), Caps, Fallback-Boden | geplant durchquerbar ≠ sichtbar voll; unverifiziert |
| „TrueCrowd-Dichte“ | Cap 64 + Render-Caps, Verhalten erfunden | Körper echt, Dichte/Verhalten nicht |
| „Kampf-System“ | C++-State-Machine host-getestet, Runtime-Pfad leer (BUG-007) | nicht erreichbar |
| „60 FPS“ | Budget/Governor-Design, letzter Geräte-Wert 59 FPS bei leerer Stadt (2.2) | nicht VERIFIED |
| „Inhalt 100 % Original“ | Gilt für gelesene Assets/Texte, nicht für Missionskette/Rewards/Face/Kampf-Timings/Crowd/Licht/HUD-Werte | nur mit REUSE/COMPAT/REPLACE-Trennung ehrlich |
| „Echte Wwise-Events“ | 24 Namen verifiziert, Cue-Timing Engine-Design, kein Musik/Ambient/Dialog-Sync | FUNCTIONAL (Teilmenge) |
| „Adaptive HUD, Multitouch“ | Code vorhanden, lokal nie kompiliert | INTEGRATED im Code, nicht FUNCTIONAL/VERIFIED |
| „BC nativ, LRU, echte Räder“ | Offline an echten Dateien verifiziert, M4-Verhalten angenommen | FUNCTIONAL offline |
| „Version 2.7.0“ (IPA-Name) | Inhalt 2.6.0 Build 33 | falsch etikettiert (BUG-001) |
| „Host-Tests 4/4“ / „5/5“ | Aktuell 6 Suiten, frisch 6/6 + ASan/UBSan 6/6 | Altangaben veraltet |
| „Nicht gepusht“ | Kein lokales Git, nicht prüfbar | unverifizierbar (BUG-021) |
| „Wei echtes Outfit, DE-Mission“ (2.2) | Am Gerät gesehen, gleichzeitig Stadt leer/Kamera eingeschränkt | VERIFIED inkl. Negativ-Befund |

## 4. Regression- und Performance-Testplan

### 4.1 Regression (jede Lieferung, in dieser Reihenfolge)

1. **Host frisch** (kein inkrementeller Alt-Build):
   `cmake -S . -B /tmp/sdie-build -DSDIE_BUILD_IPAD_APP=OFF -DSDIE_BUILD_TESTS=ON && cmake --build /tmp/sdie-build && ctest --test-dir /tmp/sdie-build --output-on-failure`
   Erwartung: 6/6 (core/story/skookum/vehicle/intro/wwise), 0 Warnungen
   (BUG-024 vorher fixen, sonst Warnungen einzeln abhaken).
2. **Sanitizer**: gleicher Lauf mit
   `-fsanitize=address,undefined -fno-sanitize-recover=all` (Debug).
   Erwartung 6/6. In Teil D ausgeführt: bestanden (REPAIR-2.8).
3. **Versions-Grep**: `2.8.0`/`35` an allen Stellen aus REPAIR-2.8 §2,
   kein `2.7.0`/`2.6.0`/`2.5.0 (build 32)`/„Milestone 23“ mehr in
   Code/README (historische Milestone-Docs ausgenommen).
4. **CI**: iOS-Device+Simulator-Build grün (einziger Swift/Metal-
   Compile-Check); Host-Test-Job ergänzen (BUG-020).
5. **IPA-Check**: Dateiname = Info.plist-Version/Build = Binary-Strings;
   SHA-256 + Größe + Changed-Manifest notieren; keine Spieldateien,
   kein proprietäres Cover im Repo (nur lokal injiziert).
6. **Geräte-Smoke** (Burhan, Skript REPAIR-2.8 §5): Start ohne Import-
   Fehler, Spawn-Ansicht, 360°-Kamera im Laufen, NPCs nah, Boden/
   Baum/Wand, Auto, Minimap, HUD ohne Debug, Audio-Cues, 5 Districts.
   Jeder Punkt: Screenshot oder „geht nicht“ — kein Punkt gilt ohne
   Rückmeldung als VERIFIED.
7. **Neue Regressionstests bei jedem Fix** (rot vor Fix, grün nachher,
   wie bei Zivilisten/Streaming in 2.7): mindestens für BUG-003
   (Verdrahtung), BUG-004 (Save-Roundtrip), BUG-007 (Kampf-Trigger),
   BUG-025 (Localization, Parser-Malformed/Fuzz-Seeds für
   QCMP/PermTemp/HIRC/Wwise mit ASan).

### 4.2 Performance (Gerät, sonst keine Aussage)

- Szenen: Night-Market-Spawn (Stand 60 s), Lauf durch Markt,
  Fahrt North Point → Central → Aberdeen, Crowd dicht, Nacht+Neon,
  Tag. Je 2 Minuten, iPad Air M4, Akku/Thermal-Start notieren.
- Zu protokollieren pro Szene: FPS (Mittel + schlechtester
  30-Frame-Wert aus Dev-Menü), Render-Scale %, SSAO an/aus,
  aktive Scenes/Instanzen/Texturen (Dev-Menü), Abstürze/Hänger,
  sichtbare Pop-ins/Löcher. FPS **nie** ohne Scale/SSAO berichten
  (BUG-027).
- Akzeptanz 2.8 (Vorschlag, kein Claim): Spawn+Markt ≥ 55 FPS bei
  Scale ≥ 0,85, keine Streaming-Löcher im Stand nach 60 s, kein
  Absturz in 15 min gemischtem Spiel. Wird das verfehlt, ist das
  Ergebnis trotzdem zu berichten — mit den Zahlen, nicht mit
  „60-FPS-Ziel erreicht“.
- Host-Perf (nur Regression, kein Geräte-Ersatz): C++-Planer/Crowd/
  Collision mit synthetischen Lastfällen (70k Instanzen, 64 Peds)
  als Zeitbudget-Test, damit O(n²)-Rückfälle auffallen.

## 5. Prioritäten-Reihenfolge (Repair)

1. BUG-001+021+022+030: ehrlicher, zuordenbarer 2.8.0/35-Build.
2. BUG-002: Gerätetest des 2.7-Standes in 2.8 — erst dann Caps/FPS
   bewerten (BUG-005/006/009/010/027).
3. BUG-003+007+004: echte erste Mission verdrahten (Objectives,
   Kampf-Trigger, Save) statt erfundener Kette.
4. BUG-020+025+024: CI-Host-Tests, Abdeckung, Warnungen.
5. BUG-011/012/013/014/019/028: Audio/HUD/Minimap/Fahrzeug/Licht/NIS
   an Originaldaten koppeln.
6. BUG-015/016/017/018/029: Skookum/GFx/BIK/Polizei/Nebeninhalte —
   der lange Weg, ehrlich als offen führen.
