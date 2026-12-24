# GFx-Übersetzer — Original-HUD/Minimap/Menü (24.12.2026)

Nur Übersetzer, kein Nachbau: `engine/core/GfxMovie` liest die
echten Scaleform-Movies aus Burhans `UI.big` und übersetzt sie
in native Strukturen + Display-Lists. Kein Layout wird per
Augenmaß nachgebaut; jede Zahl unten stammt aus seinen Dateien
(Host-Probe, nur gelesen) oder aus Host-Tests. **Nichts
gepusht, keine IPA, keine Spieldateien im Repo. Swift ist auf
dem Host nicht kompilierbar (kein swiftc) — Swift-Änderungen
sind code-geprüft, nicht compile-/geräteverifiziert.**

Status-Skala: FOUND → EXTRACTED → CONVERTED → INTEGRATED →
FUNCTIONAL → HOST-TESTED → VERIFIED (Gerät). VERIFIED ist
hier nichts.

## Evidence (alle 88 Movies, UI.big)

- 88/88 Movies parsen, Stage 25600×14400 Twips (1280×720 pt),
  30 fps (RaceHud/CombatMeter 24).
- Tag-Zensus inkl. Sprite-Timelines: 29.144 PlaceObject2,
  1.361 PlaceObject3 (935 mit Filterliste, 426 mit BlendMode),
  1.117 RemoveObject2, 3.014 DefineSprite, 1.301 DefineShape
  + 91 Shape2 + 99 Shape3 + 64 Shape4, 769 DefineEditText,
  17 DefineFont3, 4.730 ExportAssets, 940 FrameLabel,
  145 ImportAssets2, 86 DefineScalingGrid, 3.463× GFx-Tag
  1009, 88× Tag 1000, 2,75 MB ActionScript (nicht ausgeführt).
- **Tag 1009 = GFx DefineExternalImage** (3.463/3.463 passen):
  u32 Character-ID, u16 Format (immer 0x000D), u16 Breite,
  u16 Höhe, u8 Namenslänge + Name (z. B. `Icon_Heat`),
  u8 Dateilänge + `<Name>.tga`. Das sind die Original-HUD-/
  Minimap-/Menü-Texturen per Name; Pixel liegen in den
  UI.big-Texturpacks. 5 Tags haben leeren Namen, Dateiname
  vorhanden — werden behalten.
- **ImportAssets2 (GFx-Variante)**: URL, ein reserviertes u16,
  Count u16, dann (ID, Name). Das zweite Reserved-u16 der
  SWF-Spec fehlt; mit Spec-Lesart waren alle IDs verschoben.
  Hud importiert RaceHud/CombatMeter/Buff/RadioStations/
  GameplayHelp/FullscreenFX + `$TitleFont/$BodyFont/
  $PoliceFont` aus `gfxfontlib.swf`; MainMenu importiert
  AccordionMenu. Import-URLs gesamt: 13.
- Bitmap-Fills: 2.179 (Hud: 101, davon 33 mit Bitmap-ID
  0xFFFF = laufzeit-substituierte Textur, HKTexturedClip —
  ehrlich unaufgelöst, nicht erfunden), Solid 335,
  Gradient 11. Shape-Edges gesamt: 15.377, **Shape-Parse-
  Fehler: 0** (Shape4-LineStyle2-Bitfeld korrigiert).

## Was der Übersetzer jetzt kann (Core, HOST-TESTED)

- Placements mit voller Treue: Matrix a/b/c/d (Rotation/Skew
  wurde vorher verworfen), Farbtransform inkl. Alpha (Fades
  waren vorher harte Schnitte), Ratio, ClipDepth (Masken),
  BlendMode, Filter-Anzahl, Move-Flag + has*-Flags,
  ClassName, Visible, Sequenznummer für Place/Remove-
  Reihenfolge im selben Frame.
- Character-Dictionary: Shapes (Bounds, Fill-/Line-Styles
  inkl. Bitmap-Fill-Character+Matrix und Gradient-Stops,
  Edge-Records mit Style-Indizes), ExternalImages, Imports,
  FrameLabels, ScalingGrids (9-Slice), Hintergrundfarbe,
  Sprite-FrameCounts, Fonts/EditTexts/Exports wie bisher.
- `evaluateDisplayList(movie, frame, mode)`: SWF-Timeline-
  Semantik (Place/Move-Merge/Remove pro Depth bis Frame,
  Sprite-Rekursion, Matrix-/Farb-Komposition, Masken-
  ClipDepths, Subtree-Bounds, Instanz-Pfade). Sprite-Modus
  `FirstFrame` (Default, autorisiertes Layout) oder
  `Advance` (SWF-Playback ohne Script). Move ohne platziertes
  Objekt wird gezählt (`orphanMoves`), nie erfunden.
- C-Bridge `sdie_gfx_anchor(chunk, instance)`: Weltposition
  + Subtree-Bounds + Alpha in Stage-Punkten (1280×720).

### Display-Lists Frame 0 (echte Movies)

| Movie | Knoten | Masken/maskiert | Imports | Orphan-Moves |
|---|---|---|---|---|
| Hud | 535 | 2/4 | 8 | 0 |
| MainMenu | 16 | 1/2 | 1 (AccordionMenu) | 0 |
| PauseMenu | 25 | 1/2 | 0 | 0 |
| MinimapIcons | 129 | 0/0 | 0 | 0 |
| WorldMap | 220 | 0/0 | 0 | 0 |
| Loading | 10 | 0/0 | 0 | 0 |

Hud-Anker (Stage-Punkte): `mcOuterRing` Zentrum (157,4;
605,1), Bounds 29,4..285,4 × 477,1..733,1 (Ø 256);
`circle_mask` Ø 139, Zentrum (158,6; 604,3); `mc_Reticle`
(640; 360); `mc_regionIndicator` (640; 84,1), Bounds
512..768 × −44..212; `mcHeatMeter` Bounds 54,5..118,5 ×
484,5..556,5; `mc_Money` tx 1010, Bounds 704..955 × 2..158
(Subtree inkl. Glow/Text — nicht als Geld-Textbreite lesen).
MainMenu-Fade bewiesen: `mc_blackSolid` Alpha Frame 1 = 1,0,
10 = 0,73, 20 = 0,44, 35 = 0, 47 = 0,04, 72 = 1,0.

## Integration in der App (INTEGRATED, Swift unkompiliert)

- `GameDataImport` extrahiert 14 GFx-Movies whole-chunk per
  Name aus UI.big (Hud/MainMenu/PauseMenu/MinimapIcons/
  WorldMap/Loading/GfxFontLib + 7 Import-Movies) in
  `stats.gfxChunks`; Entry-Indizes nur Priorität, Chunk-Name
  entscheidet. Extraktions-Cache-Version 34 → 35.
- `ContentView` lädt 12 Anker per `sdie_gfx_anchor` und
  dimensioniert die Minimap aus dem Original: Masken-Ø =
  circle_mask-Bounds (139/720 der Bildschirmhöhe), Ring-Ø =
  mcOuterRing-Bounds (256/720), Ring wird in Original-
  Proportion um die Maske gezeichnet statt auf Maskengröße
  gequetscht. Ohne Hud-Chunk: bisherige 196-pt-Größe als
  ehrlicher Fallback. Dev-Menü zeigt Movie-/Anker-Zahl und
  ob Original- oder Fallback-Maße aktiv sind.
- Menü/HUD-Layout sonst unverändert SwiftUI mit echten
  Texturen/Strings — noch **kein** GFx-Renderer. Die Anker
  für mc_header/mc_cchar/mc_Money/Region werden geladen,
  aber noch nicht zur Positionierung benutzt.

## Offen (ehrlich)

1. **Kein GFx-Renderer**: Shapes/Edges/Fills sind übersetzt,
   aber nichts zeichnet sie (Metal/SwiftUI-Pfad fehlt).
   Erst dann ersetzt die Display-List das SwiftUI-Layout.
2. **ActionScript nicht ausgeführt** (2,75 MB): Listen-
   Auswahl, Tweens (GreenSock), gotoAndStop-Label-States
   (NORMAL/HIGHLIGHT/INTRO…), Localizer-Text. Deshalb
   Sprite-Default Frame 0.
3. **Imports nicht rekursiv aufgelöst**: Import-Knoten sind
   Blätter; RaceHud/CombatMeter/Buff/RadioStations/
   GameplayHelp/FullscreenFX/AccordionMenu-Chunks werden
   extrahiert, aber ihre Display-Lists noch nicht in Hud/
   MainMenu eingesetzt. Fonts ($TitleFont etc.) ebenso:
   Glyphen liegen in GfxFontLib, App nutzt Systemschrift.
4. Filter-Parameter (935 PO3) werden gezählt/übersprungen,
   nicht angewendet. Tag 1000 (GFx-Index) nicht dekodiert.
   DefineText-Glyph-Runs (3) nur Bounds.
5. Bitmap-Fill 0xFFFF (dynamische Textur) unaufgelöst.
6. Geräte-Verifikation steht aus: CI-Swift-Compile, dann
   iPad: GFx-Movies im Dev-Menü > 0, Minimap-Proportion.

## Geänderte Dateien

- `engine/core/include/sdie/GfxMovie.hpp`
- `engine/core/src/GfxMovie.cpp`
- `tests/unit/UiAudioTests.cpp` (synthetischer Übersetzer-
  Test: Shape+Bitmap-Fill, ExternalImage, Import, Label,
  Grid, Move-Merge-Alpha, Maske, Blend/Filter, Anchor)
- `apps/ipad/GameDataImport.swift`, `apps/ipad/ContentView.swift`
- `docs/GFX-TRANSLATOR.md` (diese Datei)
