# Milestone 12 — Version 1.3.0 Build 18

## Durchbruch: Perm und Temp sind getrennte BIX-Einträge

Verifiziert am 23.12.2026 direkt an Burhans echten Dateien
(`Global.big/.bix`, `SeekFreeBoot.big/.bix`), nicht mehr blind geraten:

- Die ganze dekomprimierte Payload eines Perm-Eintrags ist Perm-Daten.
  Es gibt **keinen Split bei `loadOffset`** — diese Annahme war der
  Grund für das Textur-Rauschen in 0.9.0–1.2.0.
- Temp ist ein eigener BIX-Eintrag und beginnt mit einem 16-Byte-Header
  `0x5E73CDD7`.
- Paarung: `max(vn[12] + vn[13])` aller Texture-Deskriptoren eines
  Perm-Eintrags == `decompressedSize` des Temp-Eintrags.
- Texture-Deskriptor: `vn[1]` Format (0=RGBA32, 1=DXT1, 2=DXT3,
  3=DXT5), `vn[3]` Breite (low 16) | Höhe (high 16), `vn[12]`
  absoluter Offset im Temp-Eintrag, `vn[13]` Länge inkl. Mip-Kette.
  Basis-Mip wird direkt BC-dekodiert — keine Transform-Suche mehr.
- QCMP-Magic-Suchfenster: `max(compressed+extra, loadOffset+64)`.
- Diffuse-Slot `0xDCE06689` bestätigt (z. B. LIMO01-Material →
  `V_LIMO01_MISC01_D`, `V_LIMO01_GLASS01_D`); Diffuse-Texturen liegen
  oft in einem anderen Eintrag als das Mesh, Auflösung daher global
  über Resource-IDs.

Verifizierte Zahlen (Host-Harness gegen die echten Dateien):

- Global: 8 Perm/Temp-Paare, 377 dekodierte Texturen (u. a.
  `BLACK_CT`, FX-/Wand-Texturen), `ULTRALOWPED`-Charakter 1,80 m.
- SeekFreeBoot: 2 Paare, 9 Texturen, `LIMO01`-Mesh erkennbar
  (4,84 m lang, 1,67 m hoch) inkl. Diffuse-IDs der Limo-Texturen.

## Änderungen

- C++: `parsePermTempPair(perm, temp)`, `permTempRequiredSize()`,
  `isTempPayload()`; Transform-/Hypothesen-Suche komplett entfernt;
  direkte BC-/RGBA32-Dekodierung, exakte Deskriptor-Länge = validiert
  (Score ≥ 90); Blob-Format v5.
- Swift-Extraktion: Einträge dekodieren, Temp-Einträge am Header
  erkennen, Perm per Required-Size mit Temp paaren (Temp-Cache),
  harte Budgets (≤64 Versuche/Archiv, ≤256 MiB gelesen), Archive
  Characters → Game → Vehicles → Global → SeekFreeBoot →
  CharactersHD; Cache `sdie-extraction-cache-v18.json`.
- Spiel: echte Texturen auf echten Meshes (Diffuse per Material,
  global aufgelöst), `ULTRALOWPED`-Charakter als Spieler (ein Frame),
  NPCs, Gebäudefronten, `LIMO01`/CUNGSAU als fahrbares Auto mit allen
  Material-Submeshes; Galerie zeigt echte Texturen mit Namen, HUD
  zeigt validated/diffuse.
- Tests: synthetisches Perm+Temp-Paar (DXT1 64×64, DXT5 128×64
  non-square, Paarungsgröße, fehlendes/trunkiertes Temp).

## Risiken / Geräteprüfung

- Swift/Metal lokal nicht kompilierbar (kein Xcode) — nur statisch
  geprüft; GitHub-Build und Geräte-Test entscheiden.
- Auf dem Gerät prüfen: Scan-Dauer, HUD validated/diffuse > 0,
  Charaktername, Galerie-Texturen erkennbar, Limo/Pickup texturiert,
  FPS/Render-Scale.
