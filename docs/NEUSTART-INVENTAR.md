# Neustart-Inventar — Sleeping Dogs iPad/Metal

Stand: 24.12.2026 (Inventar-Lauf, kein Build, keine IPA, kein Push).
Quelle: Burhans eigene Game Files in `~/workspace/sd-gamefiles/dropdrive/`
(deutsche Steam-Version, Original 2012, keine Definitive Edition).
Dieses Dokument enthält nur Dateinamen, Größen und Status —
keine proprietären Assets. Keine Gamefile wurde kopiert oder verändert;
alle Messungen waren read-only.

## Methode & Ehrlichkeitsregeln

- Jede der **244 Dateien** wurde einzeln vermessen (Name, Extension, Bytes).
  Das Verzeichnis ist flach (0 Unterordner); die Original-Ordnerstruktur
  ging beim Transfer verloren und ist aus diesen Daten nicht rekonstruierbar.
- `_manifest.json` wurde gegen den Ist-Bestand abgeglichen (s. u.).
- Alle 9 `.bix` wurden mit der im Repo vorhandenen Parser-Logik
  (`apps/ipad/GameDataImport.swift`, `parseBix`: 144-B-Header,
  Einträge à 24 B ab Offset 144, Payload-Offset = Wort1×4,
  gespeicherte Länge = Wort3+Wort4 bzw. Wort5 bei Wort3=0)
  read-only nachgeparst und gegen die gepaarte `.big` geprüft.
  Ein eigenständiges Extractor-Tool existiert in `tools/` nicht
  (dort: `ground_truth.cpp`, Kamera-/Icon-/Codebook-Helfer);
  die Engine-Parser liegen in `engine/core/` (Qcmp, PermTemp,
  ChunkTree, WwiseAudio/WwiseHirc u. a.).
- Magic-Bytes aller Dateien stichprobenfrei je Extension geprüft
  (erste 4 Bytes jeder Datei).
- **Status-Ladder:** `FOUND` (vorhanden/identifiziert) < `EXTRACTED`
  (Payload-Inhalte dekodiert/analysiert, nicht nur Verzeichnis gelesen) <
  `CONVERTED` (in iPad/Metal-nutzbare Form überführt) < `INTEGRATED`
  (in App/Engine-Codepfad verdrahtet) < `FUNCTIONAL` (laufzeitfähig,
  offline/Host bewiesen) < `VERIFIED` (auf Burhans iPad bestätigt).
- Der Status ist die **höchste bewiesene Stufe einer Teilmenge**, nie
  des ganzen Archivs, wo „(Teilmenge)“ steht. Kein Archiv ist als Ganzes
  konvertiert, integriert oder verifiziert. Eine reine `CONVERTED`-Stufe
  vergibt dieses Inventar nicht: Konvertierung passiert bisher zur
  Laufzeit on-demand an Teilmengen und ist dann bereits `INTEGRATED`/
  `FUNCTIONAL` oder eben noch gar nicht geschehen.
- **Neustart-Regel:** Dieser Lauf hat nur Inventar, Manifest, BIX-Indizes
  und Magic-Bytes neu gemessen. `FUNCTIONAL`/`VERIFIED`-Einstufungen
  stützen sich auf frühere Belege (`docs/INVENTORY-STATUS.md`, Code,
  Burhans 2.2.0-Test) und wurden hier **nicht** erneut geräteverifiziert.
  Alles seit 2.2.0 ist geräteseitig unverifiziert; 2.2.0 selbst war
  optisch negativ (keine dichte Stadt, nur Striche, Kamera nur im Stand,
  59 FPS bei leerer Stadt).

## Gesamtzahlen (Evidence)

- Dateien: **244** = 242 Spieldateien + `_manifest.json` + `_errors.json`
- Gesamtgröße: **6.818.676.899 B = 6.350 GiB**
- Runtime-relevant (`.big`+`.bix`+`.pck`): **21 Dateien, 5.872.217.251 B** (86.1 % der Gesamtgröße)
- DirectX-Redist (`.cab`): 154 Dateien = 63,1 % der Dateianzahl, aber nur 100.751.363 B (1.48 %) — für den Port wertlos
- Größte Datei: `SFX.pck` (1.879.223.537 B), dann `Game.big` (1.738.502.144 B), `English(US).pck` (928.506.418 B)
- Kleinste Datei: `_errors.json` (2 B); 0 Dateien mit 0 B
- Einzige byte-identische Dublette (SHA-256, alle gleich großen Dateien gehasht):
  `fe_main_menu_loop.bik` = `fe_dlcselection_loop_dlc_1.bik` (je 35.014.700 B)

### Nach Extension

| Extension | Anzahl | Bytes | MiB | Anteil |
|---|---:|---:|---:|---:|
| `.pck` | 3 | 3.006.667.859 | 2867.382 | 44.09 % |
| `.big` | 9 | 2.865.176.576 | 2732.445 | 42.02 % |
| `.bik` | 49 | 820.955.640 | 782.924 | 12.04 % |
| `.cab` | 154 | 100.751.363 | 96.084 | 1.48 % |
| `.exe` | 4 | 21.730.200 | 20.724 | 0.32 % |
| `.dll` | 6 | 2.573.056 | 2.454 | 0.04 % |
| `.bix` | 9 | 372.816 | 0.356 | 0.01 % |
| `.mdmp` | 1 | 264.556 | 0.252 | 0.00 % |
| `.dat` | 3 | 84.892 | 0.081 | 0.00 % |
| `.bin` | 2 | 60.888 | 0.058 | 0.00 % |
| `.json` | 2 | 37.694 | 0.036 | 0.00 % |
| `.vdf` | 2 | 1.359 | 0.001 | 0.00 % |
| **Gesamt** | **244** | **6.818.676.899** | **6502.797** | **100 %** |

### Nach Kategorie

| Kategorie | Anzahl | Bytes | MiB |
|---|---:|---:|---:|
| Wwise-Audio-Paket (AKPK) | 3 | 3.006.667.859 | 2867.382 |
| BIG-Archiv (Payload) | 9 | 2.865.176.576 | 2732.445 |
| Bink-Video (BIKi) | 49 | 820.955.640 | 782.924 |
| DirectX-Redistributable (Windows) | 154 | 100.751.363 | 96.084 |
| Original-Executable (Windows x86) | 1 | 16.790.584 | 16.013 |
| Windows-Binary x86 (Installer/Middleware) | 9 | 7.512.672 | 7.165 |
| BIX-Index zu BIG | 9 | 372.816 | 0.356 |
| Crash-Dump (Windows) | 1 | 264.556 | 0.252 |
| Config-/Steam-/Spieldaten klein | 7 | 147.139 | 0.140 |
| Transfer-Manifest (kein Spielinhalt) | 2 | 37.694 | 0.036 |

### Nach Status (höchste bewiesene Stufe, Teilmenge wo vermerkt)

| Status | Dateien | Bedeutung hier |
|---|---:|---|
| `FOUND` | 224 | vorhanden, nicht (payloadseitig) extrahiert/integriert |
| `EXTRACTED` | 3 | Inhalte analysiert/dekodiert, nicht integriert |
| `CONVERTED` | 0 | — (wird nicht vergeben, s. Regeln) |
| `INTEGRATED` | 4 | Codepfad vorhanden, kein Laufzeit-/Gerätebeweis |
| `FUNCTIONAL` | 9 | offline/Host laufzeitfähig (Teilmenge), nicht geräteverifiziert |
| `VERIFIED` | 4 | auf iPad bestätigt, nur eng/Teilmenge (2.2.0) |

Ehrlich gelesen: **224 von 244 Dateien sind nur `FOUND`** (154 `.cab`,
49 `.bik`, 9 Windows-Binaries außer HKShip.exe, 7 kleine Config-/
Steam-Dateien, 1 Crash-Dump, 2 Transfer-JSONs und das
CharactersHD-Paar). Der eigentliche Port hängt an
21 Dateien (9×`.big`, 9×`.bix`, 3×`.pck`) plus `HKShip.exe` als Orakel.

## Manifest-Abgleich

- `_manifest.json`: **242 Einträge**, alle 242 auf Disk vorhanden,
  **0 Größen-Abweichungen**, Summe der Manifest-Größen
  6.818.639.205 B (= Gesamtgröße minus 37.694 B der beiden JSONs).
- Auf Disk, aber nicht im Manifest: nur `_manifest.json` und `_errors.json` selbst.
- `_errors.json`: `[]` (2 B, leer) — Transfer ohne gemeldete Fehler.
- Nicht in `dropdrive/` vorhanden (Ist-Feststellung, keine Wunschliste):
  kein `GameHD.big/.bix`, keine `.pdb` (u. a. kein `HKShip.pdb`),
  kein deutsches Voice-`.pck`, keine Save-/Display-Config-Dateien
  (kein `DisplaySettings.xml`, keine HK-Slot-Dateien), keine
  Definitive-Edition-Dateien (kein `sdhdship.exe`).

## BIG/BIX-Archive (in diesem Lauf nachgeparst)

Alle 9 `.bix`: Magic `a8 40 5c 2c` korrekt, Längenfelder = Dateigröße−16,
Entry-Count bei Offset 88, Verzeichnis ab 144, Dateigröße exakt
144 + Einträge×24 (0 Trailing-Bytes), Header-Archivname = Dateiname,
**0 Einträge außerhalb der gepaarten `.big`, 0 doppelte Hashes**.
`.big` hat keinen eigenen Header (Payload QCMP/Perm-Temp).
„Gespeichert Σ“ = Summe der gespeicherten Entry-Längen (≤ `.big`-Größe,
Differenz = Alignment/Padding); „Dekomprimiert Σ“ = Summe Wort5.
Einträge mit komprimierter Länge 0 sind unkomprimiert/anders abgelegt;
Einträge mit dekomprimierter Länge 0 sind Platzhalter/Temp-Anteile —
beides ist eine Zählung, kein Decode-Beweis. Dieser Lauf hat **keine**
Payloads dekodiert; Decode-Belege stammen aus Engine-Code/Tests/Docs.

| Archiv | Einträge | `.big` Bytes | `.bix` Bytes | Gespeichert Σ | Dekomprimiert Σ | Kompr.=0 | Dekomp.=0 | Außerhalb | Dup-Hash |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Animation | 1.019 | 81.178.624 | 24.600 | 77.355.624 | 101.802.928 | 196 | 0 | 0 | 0 |
| AnimationNIS | 433 | 264.040.448 | 10.536 | 262.590.708 | 351.546.332 | 159 | 0 | 0 | 0 |
| Characters | 3.969 | 388.120.576 | 95.400 | 377.275.048 | 616.633.680 | 2.330 | 929 | 0 | 0 |
| CharactersHD | 332 | 175.206.400 | 8.112 | 174.293.648 | 265.990.288 | 159 | 81 | 0 | 0 |
| Game | 5.299 | 1.738.502.144 | 127.320 | 1.718.698.728 | 2.720.701.260 | 1.529 | 728 | 0 | 0 |
| Global | 1.177 | 23.986.176 | 28.392 | 20.256.310 | 48.615.870 | 976 | 10 | 0 | 0 |
| SeekFreeBoot | 30 | 2.744.320 | 864 | 2.623.346 | 3.870.056 | 6 | 3 | 0 | 0 |
| UI | 2.103 | 69.705.728 | 50.616 | 61.081.548 | 151.029.256 | 1.552 | 37 | 0 | 0 |
| Vehicles | 1.118 | 121.692.160 | 26.976 | 119.088.350 | 213.113.672 | 635 | 348 | 0 | 0 |
| **Gesamt** | **15.480** | **2.865.176.576** | **372.816** | — | — | — | — | **0** | **0** |

## Magic-Bytes / Formate (jede Datei, erste 4 Bytes)

| Extension | Magic | Treffer |
|---|---|---:|
| `.pck` | `AKPK` (Wwise) | 3/3 |
| `.bik` | `BIKi` (Bink) | 49/49 |
| `.cab` | `MSCF` | 154/154 |
| `.exe` / `.dll` | `MZ` + PE32, Machine `0x14c` (x86) | 10/10 |
| `.bix` | `a8 40 5c 2c` | 9/9 |
| `.mdmp` | `MDMP` | 1/1 |
| `.dat`/`.bin`/`.vdf`/`.json` | kein einheitliches Magic | — |

`.cab`-Aufschlüsselung: d3dx9 40, XACT 38, d3dx10 24, XAudio 16,
X3DAudio 12, xinput 8, D3DCompiler 4, d3dcsx 4, d3dx11 4, MDX1 2,
`dxdllreg_x86.cab` 1, `dxupdate.cab` 1; davon x86 78, x64 75, ohne
Architektur-Suffix 1 (`dxupdate.cab`).
`.bik`-Gruppen: `nis_*` 8, `zodiac_*` 9, `fe_*` 7, `torture_*` 7,
`photocamera_*` 6, `bnk_monitor_*` 3, `gameintro_*` 3, Rest 6
(`binkalphatest`, `bride_to_be_titlecard`, `bsl chipper_1`,
`demoendmovie`, `hk_intro_video_beta`, `sleepingdogstitle`).
DLC-Videos (Zodiac/CNY) sind vorhanden; ob DLC-Spielinhalt in den
Archiven vollständig/spielbar ist, ist damit **nicht** bewiesen (`FOUND`).

## Jede Datei einzeln (244)

Sortierung: Kategorie, dann Dateiname. Status = höchste bewiesene
Stufe (Teilmenge wo vermerkt), Beleg/Einschränkung in der letzten Spalte.

### BIG-Archiv (Payload) (9)

| # | Datei | Ext | Bytes | MiB | Status | Beleg / Einschränkung |
|---:|---|---|---:|---:|---|---|
| 1 | `Animation.big` | `.big` | 81.178.624 | 77.418 | `FUNCTIONAL (Teilmenge)` | Havok-Clips dekodiert (Caps); Face/Float offen, nicht geräteverifiziert |
| 2 | `AnimationNIS.big` | `.big` | 264.040.448 | 251.809 | `INTEGRATED (Teilmenge)` | NIS-Szenen/Clip-Katalog in Story-/Campaign-Code; Kamera/LightRig/Dialog-Sync offen, kein NIS-Playback-Nachweis |
| 3 | `Characters.big` | `.big` | 388.120.576 | 370.141 | `VERIFIED (eng, Teilmenge)` | Nur Wei-Outfit in Burhans 2.2.0-iPad-Test bestätigt; Rest FUNCTIONAL-Teilmenge (Caps), nicht archivweit verifiziert |
| 4 | `CharactersHD.big` | `.big` | 175.206.400 | 167.090 | `FOUND` | Nur BIX-Index in diesem Lauf geparst; Inhalt nicht extrahiert/integriert (HD-Texturen ungenutzt) |
| 5 | `Game.big` | `.big` | 1.738.502.144 | 1657.965 | `FUNCTIONAL (Teilmenge)` | Welt/Platzierung/RoadNetwork offline + Streaming-Code; dichte Stadt auf iPad in 2.2.0 negativ (leer/Striche) ⇒ nicht VERIFIED |
| 6 | `Global.big` | `.big` | 23.986.176 | 22.875 | `FUNCTIONAL (Teilmenge)` | Einträge 406/421 u. a. dekodiert (Missionen-Katalog, Fahrzeug-Properties); 0 Original-Missionen spielbar, Skookum-Bytecode offen |
| 7 | `SeekFreeBoot.big` | `.big` | 2.744.320 | 2.617 | `INTEGRATED (Teilmenge)` | Perm/Temp-Layout daran verifiziert, generischer Import-/Decode-Pfad; kein eigener Gameplay-/Geräte-Nachweis |
| 8 | `UI.big` | `.big` | 69.705.728 | 66.477 | `VERIFIED (eng, Teilmenge)` | Nur deutsche Texte/Mission in 2.2.0 bestätigt; HUD/Minimap FUNCTIONAL-Basis, GFx nur EXTRACTED (kein Renderer/ActionScript) |
| 9 | `Vehicles.big` | `.big` | 121.692.160 | 116.055 | `FUNCTIONAL (Teilmenge)` | Lt. INVENTORY-STATUS 1 von 81 Modellen; Handling kommt aus Global.big #421, nicht geräteverifiziert |

### BIX-Index zu BIG (9)

| # | Datei | Ext | Bytes | MiB | Status | Beleg / Einschränkung |
|---:|---|---|---:|---:|---|---|
| 10 | `Animation.bix` | `.bix` | 24.600 | 0.023 | `FUNCTIONAL (Teilmenge)` | Havok-Clips dekodiert (Caps); Face/Float offen, nicht geräteverifiziert |
| 11 | `AnimationNIS.bix` | `.bix` | 10.536 | 0.010 | `INTEGRATED (Teilmenge)` | NIS-Szenen/Clip-Katalog in Story-/Campaign-Code; Kamera/LightRig/Dialog-Sync offen, kein NIS-Playback-Nachweis |
| 12 | `Characters.bix` | `.bix` | 95.400 | 0.091 | `VERIFIED (eng, Teilmenge)` | Nur Wei-Outfit in Burhans 2.2.0-iPad-Test bestätigt; Rest FUNCTIONAL-Teilmenge (Caps), nicht archivweit verifiziert |
| 13 | `CharactersHD.bix` | `.bix` | 8.112 | 0.008 | `FOUND` | Nur BIX-Index in diesem Lauf geparst; Inhalt nicht extrahiert/integriert (HD-Texturen ungenutzt) |
| 14 | `Game.bix` | `.bix` | 127.320 | 0.121 | `FUNCTIONAL (Teilmenge)` | Welt/Platzierung/RoadNetwork offline + Streaming-Code; dichte Stadt auf iPad in 2.2.0 negativ (leer/Striche) ⇒ nicht VERIFIED |
| 15 | `Global.bix` | `.bix` | 28.392 | 0.027 | `FUNCTIONAL (Teilmenge)` | Einträge 406/421 u. a. dekodiert (Missionen-Katalog, Fahrzeug-Properties); 0 Original-Missionen spielbar, Skookum-Bytecode offen |
| 16 | `SeekFreeBoot.bix` | `.bix` | 864 | 0.001 | `INTEGRATED (Teilmenge)` | Perm/Temp-Layout daran verifiziert, generischer Import-/Decode-Pfad; kein eigener Gameplay-/Geräte-Nachweis |
| 17 | `UI.bix` | `.bix` | 50.616 | 0.048 | `VERIFIED (eng, Teilmenge)` | Nur deutsche Texte/Mission in 2.2.0 bestätigt; HUD/Minimap FUNCTIONAL-Basis, GFx nur EXTRACTED (kein Renderer/ActionScript) |
| 18 | `Vehicles.bix` | `.bix` | 26.976 | 0.026 | `FUNCTIONAL (Teilmenge)` | Lt. INVENTORY-STATUS 1 von 81 Modellen; Handling kommt aus Global.big #421, nicht geräteverifiziert |

### Wwise-Audio-Paket (AKPK) (3)

| # | Datei | Ext | Bytes | MiB | Status | Beleg / Einschränkung |
|---:|---|---|---:|---:|---|---|
| 19 | `English(US).pck` | `.pck` | 928.506.418 | 885.493 | `EXTRACTED (Teilmenge)` | AKPK/HIRC analysiert (Code-Kommentar WwiseHirc); kein eigener Playback-/Geräte-Nachweis, keine DE-Stimmen |
| 20 | `F3ABACA0.pck` | `.pck` | 198.937.904 | 189.722 | `EXTRACTED (Teilmenge)` | AKPK/HIRC analysiert; Zweck offen, nicht integriert |
| 21 | `SFX.pck` | `.pck` | 1.879.223.537 | 1792.167 | `FUNCTIONAL (Teilmenge)` | AKPK/BNK/WEM/HIRC clean-room, Cue-Teilmenge in GameAudio verdrahtet; RTPC/Musik-Semantik offen, nicht geräteverifiziert |

### Original-Executable (Windows x86) (1)

| # | Datei | Ext | Bytes | MiB | Status | Beleg / Einschränkung |
|---:|---|---|---:|---:|---|---|
| 22 | `HKShip.exe` | `.exe` | 16.790.584 | 16.013 | `EXTRACTED (Analyse)` | Als Spezifikations-Orakel analysiert; Static Recompilation geprüft nicht realistisch, nicht integriert/ausgeführt |

### Bink-Video (BIKi) (49)

| # | Datei | Ext | Bytes | MiB | Status | Beleg / Einschränkung |
|---:|---|---|---:|---:|---|---|
| 23 | `binkalphatest.bik` | `.bik` | 2.617.508 | 2.496 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 24 | `bnk_monitor_1.bik` | `.bik` | 465.524 | 0.444 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 25 | `bnk_monitor_2.bik` | `.bik` | 467.060 | 0.445 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 26 | `bnk_monitor_3.bik` | `.bik` | 149.516 | 0.143 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 27 | `bride_to_be_titlecard.bik` | `.bik` | 11.152 | 0.011 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 28 | `bsl chipper_1.bik` | `.bik` | 9.507.732 | 9.067 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 29 | `demoendmovie.bik` | `.bik` | 122.568.112 | 116.890 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 30 | `fe_dlcselection_loop_dlc_1.bik` | `.bik` | 35.014.700 | 33.393 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 31 | `fe_main_menu_loop.bik` | `.bik` | 35.014.700 | 33.393 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 32 | `fe_main_menu_loop_dlc_1.bik` | `.bik` | 40.016.924 | 38.163 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 33 | `fe_main_menu_loop_dlc_2.bik` | `.bik` | 47.513.140 | 45.312 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 34 | `fe_main_menu_trans.bik` | `.bik` | 3.680.856 | 3.510 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 35 | `fe_press_start_loop.bik` | `.bik` | 81.686.504 | 77.902 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 36 | `fe_press_start_trans.bik` | `.bik` | 3.459.076 | 3.299 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 37 | `gameintro_monitor_1.bik` | `.bik` | 6.120.548 | 5.837 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 38 | `gameintro_monitor_2.bik` | `.bik` | 9.968.168 | 9.506 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 39 | `gameintro_monitor_3.bik` | `.bik` | 2.404.408 | 2.293 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 40 | `hk_intro_video_beta.bik` | `.bik` | 6.646.244 | 6.338 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 41 | `nis_cny_0_title.bik` | `.bik` | 18.576.860 | 17.716 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 42 | `nis_cny_1_intro.bik` | `.bik` | 47.921.656 | 45.702 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 43 | `nis_cny_1_intro_montage.bik` | `.bik` | 30.590.420 | 29.173 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 44 | `nis_zodiac_ferry_intro.bik` | `.bik` | 44.838.660 | 42.761 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 45 | `nis_zodiac_fight_to_death.bik` | `.bik` | 36.817.592 | 35.112 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 46 | `nis_zodiac_finale.bik` | `.bik` | 54.187.464 | 51.677 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 47 | `nis_zodiac_fire_win.bik` | `.bik` | 3.877.052 | 3.697 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 48 | `nis_zodiac_welcome.bik` | `.bik` | 53.090.276 | 50.631 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 49 | `photocamera_hotshot.bik` | `.bik` | 4.740.952 | 4.521 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 50 | `photocamera_importantvisitor.bik` | `.bik` | 7.259.896 | 6.924 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 51 | `photocamera_kidnapper.bik` | `.bik` | 3.935.116 | 3.753 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 52 | `photocamera_popstardeal.bik` | `.bik` | 4.736.852 | 4.517 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 53 | `photocamera_popstarexecution.bik` | `.bik` | 4.731.932 | 4.513 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 54 | `photocamera_serialkiller_bodies.bik` | `.bik` | 4.739.892 | 4.520 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 55 | `sleepingdogstitle.bik` | `.bik` | 9.902.180 | 9.443 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 56 | `torture_flashback_01.bik` | `.bik` | 9.394.792 | 8.960 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 57 | `torture_flashback_02.bik` | `.bik` | 8.668.180 | 8.267 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 58 | `torture_flashback_03.bik` | `.bik` | 7.917.736 | 7.551 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 59 | `torture_flashback_04.bik` | `.bik` | 6.413.476 | 6.116 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 60 | `torture_pendrew_1.bik` | `.bik` | 7.408.156 | 7.065 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 61 | `torture_uncle_po_1.bik` | `.bik` | 2.483.140 | 2.368 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 62 | `torture_uncle_po_2.bik` | `.bik` | 3.960.448 | 3.777 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 63 | `zodiac_ch_intro.bik` | `.bik` | 3.647.780 | 3.479 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 64 | `zodiac_endgame_zhang_intro.bik` | `.bik` | 2.694.156 | 2.569 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 65 | `zodiac_endgame_zhang_runs.bik` | `.bik` | 3.139.456 | 2.994 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 66 | `zodiac_hh_ambush.bik` | `.bik` | 4.939.084 | 4.710 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 67 | `zodiac_hh_karl_intro.bik` | `.bik` | 3.649.472 | 3.480 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 68 | `zodiac_lms_intro.bik` | `.bik` | 8.956.876 | 8.542 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 69 | `zodiac_tbf_round1.bik` | `.bik` | 4.186.848 | 3.993 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 70 | `zodiac_tbf_round2.bik` | `.bik` | 2.462.884 | 2.349 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |
| 71 | `zodiac_tbf_round3.bik` | `.bik` | 3.774.484 | 3.600 | `FOUND` | Kein Bink-Decoder; binkw32.dll ist Windows-x86 und auf iOS unbrauchbar |

### Windows-Binary x86 (Installer/Middleware) (9)

| # | Datei | Ext | Bytes | MiB | Status | Beleg / Einschränkung |
|---:|---|---|---:|---:|---|---|
| 72 | `binkw32.dll` | `.dll` | 173.056 | 0.165 | `FOUND` | PE32 x86 (Machine 0x14c), auf iOS unbrauchbar, nicht integriert |
| 73 | `D3D11Install_2010.exe` | `.exe` | 204.800 | 0.195 | `FOUND` | PE32 x86 (Machine 0x14c), auf iOS unbrauchbar, nicht integriert |
| 74 | `D3D11InstallHelper.dll` | `.dll` | 50.688 | 0.048 | `FOUND` | PE32 x86 (Machine 0x14c), auf iOS unbrauchbar, nicht integriert |
| 75 | `DSETUP.dll` | `.dll` | 95.576 | 0.091 | `FOUND` | PE32 x86 (Machine 0x14c), auf iOS unbrauchbar, nicht integriert |
| 76 | `dsetup32.dll` | `.dll` | 1.566.040 | 1.493 | `FOUND` | PE32 x86 (Machine 0x14c), auf iOS unbrauchbar, nicht integriert |
| 77 | `DXSETUP.exe` | `.exe` | 517.976 | 0.494 | `FOUND` | PE32 x86 (Machine 0x14c), auf iOS unbrauchbar, nicht integriert |
| 78 | `sdkencryptedappticket.dll` | `.dll` | 567.080 | 0.541 | `FOUND` | PE32 x86 (Machine 0x14c), auf iOS unbrauchbar, nicht integriert |
| 79 | `steam_api.dll` | `.dll` | 120.616 | 0.115 | `FOUND` | PE32 x86 (Machine 0x14c), auf iOS unbrauchbar, nicht integriert |
| 80 | `vcredist_x86.exe` | `.exe` | 4.216.840 | 4.021 | `FOUND` | PE32 x86 (Machine 0x14c), auf iOS unbrauchbar, nicht integriert |

### DirectX-Redistributable (Windows) (154)

| # | Datei | Ext | Bytes | MiB | Status | Beleg / Einschränkung |
|---:|---|---|---:|---:|---|---|
| 81 | `Apr2005_d3dx9_25_x64.cab` | `.cab` | 1.347.354 | 1.285 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 82 | `Apr2005_d3dx9_25_x86.cab` | `.cab` | 1.078.962 | 1.029 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 83 | `Apr2006_d3dx9_30_x64.cab` | `.cab` | 1.397.830 | 1.333 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 84 | `Apr2006_d3dx9_30_x86.cab` | `.cab` | 1.115.221 | 1.064 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 85 | `Apr2006_MDX1_x86.cab` | `.cab` | 916.430 | 0.874 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 86 | `Apr2006_MDX1_x86_Archive.cab` | `.cab` | 4.162.630 | 3.970 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 87 | `Apr2006_XACT_x64.cab` | `.cab` | 179.133 | 0.171 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 88 | `Apr2006_XACT_x86.cab` | `.cab` | 133.103 | 0.127 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 89 | `Apr2006_xinput_x64.cab` | `.cab` | 87.101 | 0.083 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 90 | `Apr2006_xinput_x86.cab` | `.cab` | 46.010 | 0.044 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 91 | `APR2007_d3dx10_33_x64.cab` | `.cab` | 698.612 | 0.666 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 92 | `APR2007_d3dx10_33_x86.cab` | `.cab` | 695.865 | 0.664 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 93 | `APR2007_d3dx9_33_x64.cab` | `.cab` | 1.607.358 | 1.533 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 94 | `APR2007_d3dx9_33_x86.cab` | `.cab` | 1.606.039 | 1.532 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 95 | `APR2007_XACT_x64.cab` | `.cab` | 195.766 | 0.187 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 96 | `APR2007_XACT_x86.cab` | `.cab` | 151.225 | 0.144 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 97 | `APR2007_xinput_x64.cab` | `.cab` | 96.817 | 0.092 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 98 | `APR2007_xinput_x86.cab` | `.cab` | 53.302 | 0.051 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 99 | `Aug2005_d3dx9_27_x64.cab` | `.cab` | 1.350.542 | 1.288 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 100 | `Aug2005_d3dx9_27_x86.cab` | `.cab` | 1.077.644 | 1.028 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 101 | `AUG2006_XACT_x64.cab` | `.cab` | 182.903 | 0.174 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 102 | `AUG2006_XACT_x86.cab` | `.cab` | 137.235 | 0.131 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 103 | `AUG2006_xinput_x64.cab` | `.cab` | 87.142 | 0.083 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 104 | `AUG2006_xinput_x86.cab` | `.cab` | 46.058 | 0.044 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 105 | `AUG2007_d3dx10_35_x64.cab` | `.cab` | 852.286 | 0.813 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 106 | `AUG2007_d3dx10_35_x86.cab` | `.cab` | 796.867 | 0.760 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 107 | `AUG2007_d3dx9_35_x64.cab` | `.cab` | 1.800.160 | 1.717 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 108 | `AUG2007_d3dx9_35_x86.cab` | `.cab` | 1.708.152 | 1.629 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 109 | `AUG2007_XACT_x64.cab` | `.cab` | 198.096 | 0.189 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 110 | `AUG2007_XACT_x86.cab` | `.cab` | 153.012 | 0.146 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 111 | `Aug2008_d3dx10_39_x64.cab` | `.cab` | 867.612 | 0.827 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 112 | `Aug2008_d3dx10_39_x86.cab` | `.cab` | 849.167 | 0.810 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 113 | `Aug2008_d3dx9_39_x64.cab` | `.cab` | 1.794.084 | 1.711 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 114 | `Aug2008_d3dx9_39_x86.cab` | `.cab` | 1.464.672 | 1.397 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 115 | `Aug2008_XACT_x64.cab` | `.cab` | 121.772 | 0.116 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 116 | `Aug2008_XACT_x86.cab` | `.cab` | 92.996 | 0.089 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 117 | `Aug2008_XAudio_x64.cab` | `.cab` | 271.412 | 0.259 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 118 | `Aug2008_XAudio_x86.cab` | `.cab` | 271.038 | 0.258 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 119 | `Aug2009_D3DCompiler_42_x64.cab` | `.cab` | 919.044 | 0.876 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 120 | `Aug2009_D3DCompiler_42_x86.cab` | `.cab` | 900.598 | 0.859 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 121 | `Aug2009_d3dcsx_42_x64.cab` | `.cab` | 3.112.111 | 2.968 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 122 | `Aug2009_d3dcsx_42_x86.cab` | `.cab` | 3.319.740 | 3.166 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 123 | `Aug2009_d3dx10_42_x64.cab` | `.cab` | 232.635 | 0.222 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 124 | `Aug2009_d3dx10_42_x86.cab` | `.cab` | 192.131 | 0.183 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 125 | `Aug2009_d3dx11_42_x64.cab` | `.cab` | 136.301 | 0.130 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 126 | `Aug2009_d3dx11_42_x86.cab` | `.cab` | 105.044 | 0.100 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 127 | `Aug2009_d3dx9_42_x64.cab` | `.cab` | 930.116 | 0.887 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 128 | `Aug2009_d3dx9_42_x86.cab` | `.cab` | 728.456 | 0.695 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 129 | `Aug2009_XACT_x64.cab` | `.cab` | 122.408 | 0.117 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 130 | `Aug2009_XACT_x86.cab` | `.cab` | 93.106 | 0.089 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 131 | `Aug2009_XAudio_x64.cab` | `.cab` | 273.264 | 0.261 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 132 | `Aug2009_XAudio_x86.cab` | `.cab` | 272.642 | 0.260 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 133 | `Dec2005_d3dx9_28_x64.cab` | `.cab` | 1.357.976 | 1.295 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 134 | `Dec2005_d3dx9_28_x86.cab` | `.cab` | 1.079.456 | 1.029 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 135 | `DEC2006_d3dx10_00_x64.cab` | `.cab` | 212.807 | 0.203 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 136 | `DEC2006_d3dx10_00_x86.cab` | `.cab` | 191.720 | 0.183 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 137 | `DEC2006_d3dx9_32_x64.cab` | `.cab` | 1.571.154 | 1.498 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 138 | `DEC2006_d3dx9_32_x86.cab` | `.cab` | 1.574.376 | 1.501 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 139 | `DEC2006_XACT_x64.cab` | `.cab` | 192.475 | 0.184 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 140 | `DEC2006_XACT_x86.cab` | `.cab` | 145.599 | 0.139 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 141 | `dxdllreg_x86.cab` | `.cab` | 44.624 | 0.043 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 142 | `dxupdate.cab` | `.cab` | 97.152 | 0.093 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 143 | `Feb2005_d3dx9_24_x64.cab` | `.cab` | 1.247.499 | 1.190 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 144 | `Feb2005_d3dx9_24_x86.cab` | `.cab` | 1.013.225 | 0.966 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 145 | `Feb2006_d3dx9_29_x64.cab` | `.cab` | 1.362.796 | 1.300 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 146 | `Feb2006_d3dx9_29_x86.cab` | `.cab` | 1.084.720 | 1.034 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 147 | `Feb2006_XACT_x64.cab` | `.cab` | 178.359 | 0.170 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 148 | `Feb2006_XACT_x86.cab` | `.cab` | 132.409 | 0.126 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 149 | `FEB2007_XACT_x64.cab` | `.cab` | 194.675 | 0.186 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 150 | `FEB2007_XACT_x86.cab` | `.cab` | 147.983 | 0.141 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 151 | `Feb2010_X3DAudio_x64.cab` | `.cab` | 54.678 | 0.052 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 152 | `Feb2010_X3DAudio_x86.cab` | `.cab` | 20.713 | 0.020 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 153 | `Feb2010_XACT_x64.cab` | `.cab` | 122.446 | 0.117 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 154 | `Feb2010_XACT_x86.cab` | `.cab` | 93.180 | 0.089 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 155 | `Feb2010_XAudio_x64.cab` | `.cab` | 276.960 | 0.264 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 156 | `Feb2010_XAudio_x86.cab` | `.cab` | 277.191 | 0.264 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 157 | `Jun2005_d3dx9_26_x64.cab` | `.cab` | 1.336.002 | 1.274 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 158 | `Jun2005_d3dx9_26_x86.cab` | `.cab` | 1.064.925 | 1.016 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 159 | `JUN2006_XACT_x64.cab` | `.cab` | 180.785 | 0.172 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 160 | `JUN2006_XACT_x86.cab` | `.cab` | 133.671 | 0.127 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 161 | `JUN2007_d3dx10_34_x64.cab` | `.cab` | 699.044 | 0.667 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 162 | `JUN2007_d3dx10_34_x86.cab` | `.cab` | 698.472 | 0.666 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 163 | `JUN2007_d3dx9_34_x64.cab` | `.cab` | 1.607.774 | 1.533 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 164 | `JUN2007_d3dx9_34_x86.cab` | `.cab` | 1.607.286 | 1.533 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 165 | `JUN2007_XACT_x64.cab` | `.cab` | 197.122 | 0.188 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 166 | `JUN2007_XACT_x86.cab` | `.cab` | 152.909 | 0.146 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 167 | `JUN2008_d3dx10_38_x64.cab` | `.cab` | 867.828 | 0.828 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 168 | `JUN2008_d3dx10_38_x86.cab` | `.cab` | 849.919 | 0.811 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 169 | `JUN2008_d3dx9_38_x64.cab` | `.cab` | 1.792.608 | 1.710 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 170 | `JUN2008_d3dx9_38_x86.cab` | `.cab` | 1.463.878 | 1.396 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 171 | `JUN2008_X3DAudio_x64.cab` | `.cab` | 55.154 | 0.053 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 172 | `JUN2008_X3DAudio_x86.cab` | `.cab` | 21.905 | 0.021 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 173 | `JUN2008_XACT_x64.cab` | `.cab` | 121.054 | 0.115 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 174 | `JUN2008_XACT_x86.cab` | `.cab` | 93.128 | 0.089 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 175 | `JUN2008_XAudio_x64.cab` | `.cab` | 269.628 | 0.257 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 176 | `JUN2008_XAudio_x86.cab` | `.cab` | 269.024 | 0.257 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 177 | `Jun2010_D3DCompiler_43_x64.cab` | `.cab` | 944.460 | 0.901 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 178 | `Jun2010_D3DCompiler_43_x86.cab` | `.cab` | 931.471 | 0.888 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 179 | `Jun2010_d3dcsx_43_x64.cab` | `.cab` | 752.783 | 0.718 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 180 | `Jun2010_d3dcsx_43_x86.cab` | `.cab` | 762.188 | 0.727 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 181 | `Jun2010_d3dx10_43_x64.cab` | `.cab` | 235.955 | 0.225 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 182 | `Jun2010_d3dx10_43_x86.cab` | `.cab` | 197.283 | 0.188 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 183 | `Jun2010_d3dx11_43_x64.cab` | `.cab` | 138.205 | 0.132 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 184 | `Jun2010_d3dx11_43_x86.cab` | `.cab` | 109.445 | 0.104 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 185 | `Jun2010_d3dx9_43_x64.cab` | `.cab` | 937.246 | 0.894 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 186 | `Jun2010_d3dx9_43_x86.cab` | `.cab` | 768.036 | 0.732 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 187 | `Jun2010_XACT_x64.cab` | `.cab` | 124.596 | 0.119 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 188 | `Jun2010_XACT_x86.cab` | `.cab` | 93.686 | 0.089 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 189 | `Jun2010_XAudio_x64.cab` | `.cab` | 277.338 | 0.264 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 190 | `Jun2010_XAudio_x86.cab` | `.cab` | 278.060 | 0.265 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 191 | `Mar2008_d3dx10_37_x64.cab` | `.cab` | 844.884 | 0.806 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 192 | `Mar2008_d3dx10_37_x86.cab` | `.cab` | 818.260 | 0.780 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 193 | `Mar2008_d3dx9_37_x64.cab` | `.cab` | 1.769.862 | 1.688 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 194 | `Mar2008_d3dx9_37_x86.cab` | `.cab` | 1.443.282 | 1.376 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 195 | `Mar2008_X3DAudio_x64.cab` | `.cab` | 55.058 | 0.053 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 196 | `Mar2008_X3DAudio_x86.cab` | `.cab` | 21.867 | 0.021 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 197 | `Mar2008_XACT_x64.cab` | `.cab` | 122.336 | 0.117 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 198 | `Mar2008_XACT_x86.cab` | `.cab` | 93.734 | 0.089 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 199 | `Mar2008_XAudio_x64.cab` | `.cab` | 251.194 | 0.240 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 200 | `Mar2008_XAudio_x86.cab` | `.cab` | 226.250 | 0.216 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 201 | `Mar2009_d3dx10_41_x64.cab` | `.cab` | 1.067.160 | 1.018 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 202 | `Mar2009_d3dx10_41_x86.cab` | `.cab` | 1.040.745 | 0.993 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 203 | `Mar2009_d3dx9_41_x64.cab` | `.cab` | 1.973.702 | 1.882 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 204 | `Mar2009_d3dx9_41_x86.cab` | `.cab` | 1.612.446 | 1.538 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 205 | `Mar2009_X3DAudio_x64.cab` | `.cab` | 54.600 | 0.052 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 206 | `Mar2009_X3DAudio_x86.cab` | `.cab` | 21.298 | 0.020 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 207 | `Mar2009_XACT_x64.cab` | `.cab` | 121.506 | 0.116 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 208 | `Mar2009_XACT_x86.cab` | `.cab` | 92.740 | 0.088 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 209 | `Mar2009_XAudio_x64.cab` | `.cab` | 275.044 | 0.262 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 210 | `Mar2009_XAudio_x86.cab` | `.cab` | 273.018 | 0.260 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 211 | `Nov2007_d3dx10_36_x64.cab` | `.cab` | 864.600 | 0.825 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 212 | `Nov2007_d3dx10_36_x86.cab` | `.cab` | 803.884 | 0.767 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 213 | `Nov2007_d3dx9_36_x64.cab` | `.cab` | 1.802.058 | 1.719 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 214 | `Nov2007_d3dx9_36_x86.cab` | `.cab` | 1.709.360 | 1.630 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 215 | `NOV2007_X3DAudio_x64.cab` | `.cab` | 46.144 | 0.044 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 216 | `NOV2007_X3DAudio_x86.cab` | `.cab` | 18.496 | 0.018 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 217 | `NOV2007_XACT_x64.cab` | `.cab` | 196.762 | 0.188 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 218 | `NOV2007_XACT_x86.cab` | `.cab` | 148.264 | 0.141 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 219 | `Nov2008_d3dx10_40_x64.cab` | `.cab` | 994.154 | 0.948 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 220 | `Nov2008_d3dx10_40_x86.cab` | `.cab` | 965.421 | 0.921 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 221 | `Nov2008_d3dx9_40_x64.cab` | `.cab` | 1.906.878 | 1.819 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 222 | `Nov2008_d3dx9_40_x86.cab` | `.cab` | 1.550.796 | 1.479 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 223 | `Nov2008_X3DAudio_x64.cab` | `.cab` | 54.522 | 0.052 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 224 | `Nov2008_X3DAudio_x86.cab` | `.cab` | 21.851 | 0.021 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 225 | `Nov2008_XACT_x64.cab` | `.cab` | 121.794 | 0.116 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 226 | `Nov2008_XACT_x86.cab` | `.cab` | 92.684 | 0.088 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 227 | `Nov2008_XAudio_x64.cab` | `.cab` | 273.960 | 0.261 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 228 | `Nov2008_XAudio_x86.cab` | `.cab` | 272.611 | 0.260 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 229 | `Oct2005_xinput_x64.cab` | `.cab` | 86.037 | 0.082 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 230 | `Oct2005_xinput_x86.cab` | `.cab` | 45.359 | 0.043 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 231 | `OCT2006_d3dx9_31_x64.cab` | `.cab` | 1.412.902 | 1.347 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 232 | `OCT2006_d3dx9_31_x86.cab` | `.cab` | 1.127.217 | 1.075 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 233 | `OCT2006_XACT_x64.cab` | `.cab` | 182.361 | 0.174 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |
| 234 | `OCT2006_XACT_x86.cab` | `.cab` | 138.017 | 0.132 | `FOUND` | Windows-Installer-Payload, für iPad/Metal irrelevant, nicht extrahiert |

### Config-/Steam-/Spieldaten klein (7)

| # | Datei | Ext | Bytes | MiB | Status | Beleg / Einschränkung |
|---:|---|---|---:|---:|---|---|
| 235 | `buildlab.defaults.dat` | `.dat` | 25.193 | 0.024 | `FOUND` | Kein Code-Verweis in apps/engine/tools/tests gefunden, nicht integriert |
| 236 | `buildlab.project.dat` | `.dat` | 59.558 | 0.057 | `FOUND` | Kein Code-Verweis in apps/engine/tools/tests gefunden, nicht integriert |
| 237 | `infoticker.perm.bin` | `.bin` | 11.720 | 0.011 | `FOUND` | Kein Code-Verweis in apps/engine/tools/tests gefunden, nicht integriert |
| 238 | `infoticker.temp.bin` | `.bin` | 49.168 | 0.047 | `FOUND` | Kein Code-Verweis in apps/engine/tools/tests gefunden, nicht integriert |
| 239 | `installscript.vdf` | `.vdf` | 1.306 | 0.001 | `FOUND` | Kein Code-Verweis in apps/engine/tools/tests gefunden, nicht integriert |
| 240 | `steam_autocloud.vdf` | `.vdf` | 53 | 0.000 | `FOUND` | Kein Code-Verweis in apps/engine/tools/tests gefunden, nicht integriert |
| 241 | `UserOptions.dat` | `.dat` | 141 | 0.000 | `FOUND` | Kein Code-Verweis in apps/engine/tools/tests gefunden, nicht integriert |

### Crash-Dump (Windows) (1)

| # | Datei | Ext | Bytes | MiB | Status | Beleg / Einschränkung |
|---:|---|---|---:|---:|---|---|
| 242 | `hkship_426397_crash_2026_6_13T22_18_50C0.mdmp` | `.mdmp` | 264.556 | 0.252 | `FOUND` | Nicht ausgewertet/integriert |

### Transfer-Manifest (kein Spielinhalt) (2)

| # | Datei | Ext | Bytes | MiB | Status | Beleg / Einschränkung |
|---:|---|---|---:|---:|---|---|
| 243 | `_errors.json` | `.json` | 2 | 0.000 | `FOUND` | In diesem Lauf rechnerisch abgeglichen (s. Manifest-Abschnitt); kein Runtime-Input |
| 244 | `_manifest.json` | `.json` | 37.692 | 0.036 | `FOUND` | In diesem Lauf rechnerisch abgeglichen (s. Manifest-Abschnitt); kein Runtime-Input |

## Konsequenzen für den Neustart

1. **Tragende Basis ist schmal:** 21 Dateien (`.big`/`.bix`/`.pck`) +
   `HKShip.exe` als Orakel. 224 Dateien sind Ballast oder nur `FOUND`
   und dürfen in keinem Fortschrittsbericht als Spielinhalt zählen.
2. **Größte `FOUND`-Lücken mit Spielrelevanz:** alle 49 Bink-Videos
   (kein Decoder), `CharactersHD` (HD-Texturen ungenutzt), Zweck von
   `F3ABACA0.pck` offen, englische Stimmen nur extrahiert.
3. **Kein Archiv ist fertig:** Selbst `VERIFIED` gilt nur eng
   (Wei-Outfit, DE-Texte in 2.2.0). Stadt-Dichte, Kamera beim Laufen,
   NPCs, Audio, Touch und FPS sind seit 2.2.0 geräteseitig offen.
4. **Nächster ehrlicher Schritt** ist nicht mehr Inventar, sondern ein
   gebündelter, offline visuell geprüfter Build auf genau dieser Basis —
   oder der Nachweis, dass ein als `FUNCTIONAL` geführtes Teilsystem
   auf dem iPad tatsächlich läuft (erst dann `VERIFIED`).

