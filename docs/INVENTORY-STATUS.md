# Inventar & System-Status (Phase 1)

Stand: 24.12.2026, Direktive Burhan 22:30 Uhr. Kein Build, keine IPA.
Quelle: Burhans eigene Game Files lokal (`sd-gamefiles/dropdrive/`,
deutsche Steam-Version Original 2012, keine Definitive Edition).
Keine proprietären Assets in diesem Dokument oder Repo.

Taxonomie (Burhan): **1 Gefunden · 2 Extrahiert · 3 Konvertiert ·
4 Integriert · 5 Laufzeit-fähig · 6 iPad-verifiziert.**
Nichts ist höher eingestuft als bewiesen. Stufe 6 nur eng aus Burhans
2.2.0-Test (59 FPS bei leerer Stadt, deutsche Mission aktiv, Wei mit
echtem Outfit; Stadt fehlte/Striche, Kamera nur im Stand). Alles seit
2.2.0 ist geräteseitig unverifiziert. Doc-Behauptung ≠ Beweis.

## Datei-Inventar (selbst vermessen)

244 Dateien, 6.818.676.899 B = 6,350 GiB, flach ohne Unterordner
(Original-Struktur beim Transfer verloren). 242 Spieldateien +
`_manifest.json` (242 Einträge) + `_errors.json` (leer).

| Extension | Anzahl | Größe | Anmerkung |
|---|---:|---:|---|
| .cab | 154 | 96 MiB | DX-Redist, wertlos |
| .bik | 49 | 783 MiB | Bink-Videos, kein Decoder |
| .big | 9 | 2.732 MiB | Archive, s. u. |
| .bix | 9 | — | Index zu .big |
| .pck | 3 | 2.867 MiB | Wwise: SFX 1.792 MiB, English(US) 886 MiB, F3ABACA0 |
| .exe | 4 | — | inkl. HKShip.exe 16.790.584 B |
| .dll | 6 | — | inkl. binkw32 (1.9i), steam_api |
| .dat/.bin/.vdf/.json/.mdmp | 3/2/2/2/1 | — | Rest |

Runtime-relevant: 12 Dateien (9 `.big` + 3 `.pck`) + 9 `.bix`.
Größte: SFX.pck, Game.big (1.658 MiB), English(US).pck.
Dublette: `fe_main_menu_loop.bik` = `fe_dlcselection_loop_dlc_1.bik`
(byte-identisch).

**Fehlt/erwartet:** `HKShip.pdb` (nur Build-Pfad in EXE), `GameHD.big/.bix`
(CharactersHD vorhanden, nicht integriert), kein deutsches Voice-`.pck`
(EN-Stimmen + DE-Texte), keine Saves/Config (DisplaySettings.xml,
HK*Slot* fehlen ⇒ Original-Saveformat unbekannt), keine
Definitive-Dateien (korrekt). Mehr als Basis-Depot: 49 statt 29 `.bik`
(Zodiac/CNY-DLC-Videos), 3 statt 2 `.pck` ⇒ DLC-Spielinhalt damit
**nicht** bewiesen, nur Stufe 1.

## Archive .big/.bix (read-only selbst geparst)

Alle 9 `.bix` exakt: Magic a8405c2c, 144-B-Header, Einträge @144 à 24 B,
144+n×24 = Dateigröße, Eintrags-Enden ≤ `.big`. `.big` ohne eigenen
Header, Payload QCMP/Perm-Temp. AKPK-Magic aller 3 `.pck` und BIKi
stichprobengeprüft.

| Archiv | Einträge |
|---|---:|
| Game.big | 5.299 |
| Characters.big | 3.969 |
| UI.big | 2.103 |
| Global.big | 1.177 |
| Vehicles.big | 1.118 |
| Animation.big | 1.019 |
| AnimationNIS.big | 433 |
| CharactersHD.big | 332 |
| SeekFreeBoot.big | 30 |
| **Gesamt** | **15.480** |

Doc-Claim „15.480 Einträge, 0 Decode-Fehler": Code-Beleg vorhanden
(Qcmp/PermTemp/ChunkTree + Tests); in Phase 1 nur Header/Tabellen
selbst geprüft, nicht der vollständige Decode.

## System-Status

| System | Status | Beleg / Einschränkung |
|---|---|---|
| Archive BIG/BIX/QCMP/Perm-Temp | **5** | Parser + Host-Tests; Fixture-Lücke s. u. |
| Welt-Geometrie / Platzierung / Streaming | **5 Teilmenge/Simulation, 6 negativ** | 2.2.0 leer/Striche auf iPad |
| Straßennetz / Traffic-Daten | **5 Teilmenge** | RoadNetwork 4.893 Lanes; Ampeln/GPS offen; Traffic inert ohne Daten |
| Kollision/Physik Original (MOPP 102 / Parkour 82 / NavMesh 3) | **1** | Nur gefunden; AABB/Bicycle-Ersatz ist Stufe 5, aber nicht original |
| Wei-Modell / DE-Lokalisierung | **6 eng**, sonst 5 Teilmenge | Outfit + DE-Mission in 2.2.0 |
| NPC-Modelle / Texturen / Havok-Animationen | **5 Teilmenge** | Caps, BC auf M4 ungetestet, Face/Float offen |
| Fahrzeuge | **5 (1 von 81 Modellen)** | VehicleData Global.big #421 |
| NPC/Crowd-Daten | **1** | Kein Pedestrian-Datensatz gefunden; Crowd korrekt deaktiviert (Dichte 0) |
| Missionen / Skookum (kein Lua) | **3 Katalog / 2 Literale, 0 original spielbar** | StoryMissions-Platzhalter, CampaignRuntime nicht integriert |
| Story / NIS / Dialog | **4 Ausschnitt, sonst 3** | NIS-Kamera/LightRig/Dialog-Sync offen |
| UI/HUD/Minimap | **5 Basis** | Echte MINIMAP_CELL-Texturen+Icons; GFx selbst Stufe 2, kein Renderer/ActionScript |
| Audio SFX / Musik / Dialog | **5 Cue-Teilmenge / 4 / 4** | Wwise AKPK/BNK/WEM/HIRC clean-room; RTPC/Musik-Semantik offen |
| Cutscenes Bink (49 .bik) | **1** | Kein Decoder, binkw32.dll auf iOS unbrauchbar |
| Input/Touch / Menüs / Save (eigen) | **4** | Kamera Stufe 6 negativ (2.2.0 nur im Stand); Save-Format erfunden |
| Polizei/Waffen/Vendoren/Nebeninhalte | **1** | Kampf-Pfad tot, `enemies=[]` selbst geprüft |
| HKShip.exe Static Recompilation | **2 Analyse** | Geprüft, nicht realistisch (s. STATIC-RECOMP-FEASIBILITY.md); EXE = Orakel |

## Wichtigste Lücken (Blocker)

1. **Skookum-Bytecode** (Opcodes/Symbol-Hash/Entry 97) blockiert echte
   Missionslogik — größter Engpass.
2. **Gameplay-Objekte 0xE7F23AEE Innenleben** (4.763, nur BBox) ⇒
   Trigger/Spawns/POI unbekannt.
3. **PropertySets Entry 421 Semantik** ⇒ Rewards/Kampfwerte unbekannt.
4. **Crowd-Daten nicht gefunden.**
5. **GFx-Ausführung + Bink-Decoder fehlen.**
6. MOPP/Parkour/NavMesh, NIS-Kamera/LightRig/Dialog-Sync, Musik/RTPC,
   DXBC-Shader (in `.big`, in EXE 0×)/Lichtproben ungenutzt.
7. **Geräte-Beweis fehlt für alles seit 2.2.0:** dichte Stadt, Kamera
   beim Laufen, NPCs, Audio, Touch, BC-Decode, FPS (59 FPS nur bei
   leerer Stadt).
8. **Fixture-Lücke:** Host-Tests 12/12 grün, aber kein Test liest echte
   Spieldateien; „verified offline" nur in Headern/Docs, Probe-Skripte
   nicht im Repo.

## Doc-Kritik

AUDIT-ORIGINAL / BUG-DATABASE / FINAL-RESET sind ehrlich und korrigieren
Milestone-Claims („12 Missionen" = nur Daten, „ganze Stadt" =
Caps-Auswahl, „60 FPS" = Budget). Markierte Widersprüche: 82 vs. 83
Missionen, Save FEHLT vs. INTEGRATED (Code `persistStorySave` gesehen
⇒ Stufe 4), VERIFIED-Definition, F3ABACA0-Zweck, Host-Tests 4/4→8/8 in
Docs vs. 12 Suiten im Tree (in Phase 1 von Architektur-Audit ausgeführt:
12/12 grün, ohne echte Fixtures).
