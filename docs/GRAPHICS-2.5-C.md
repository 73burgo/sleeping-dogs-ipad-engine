# Graphics / Perf 2.5 (Teil C)

## Blau-Grau-Wash (Ursache → Fix, PlayableGameView gameFragment)
- Alt: Ambient 0.52 (Nacht) × blaue Hemisphere (0.72,0.76,0.88), Nebel
  (0.10,0.12,0.20) Dichte 0.0017, Exposure 1.38 hob Schwarz auf Grau,
  Sättigung nur 1.16 → flache blau-graue Stadt.
- Neu Nacht: Ambient 0.34, Hemisphere Teal-Himmel (0.32,0.46,0.52) /
  warmer Boden-Bounce (0.42,0.30,0.22), Mond-Key (0.45,0.58,0.72),
  Natrium-Punktlichter stärker (Cap 1.10, (1,0.55,0.25)), Nebel
  (0.04,0.08,0.10) Dichte 0.0013, Clear (0.02,0.05,0.07), Exposure
  1.18, Sättigung 1.30, S-Kurve 0.35, Split-Tone Teal-Schatten /
  warme Highlights, Rim/Wet-Sheen entsättigt.
- Neu Tag: warmer Sonnen-Key (1.12,1.04,0.90), Hemisphere neutral-warm,
  Nebel feucht-warm (0.66,0.71,0.72) Dichte 0.0012, Sättigung 1.22.
- Offline-Simulation an echten Stadt-Pixeln (Night_Market/Central aus
  Burhans Game.big-Renders, /tmp/grade-preview.png, nicht im Repo):
  Nacht Luma 0.59→~0.25 (echte Nacht statt Tagesgrau), Sättigung
  0.15→0.49; Tag Blau-Überschuss +0.05→negativ (warm), Sättigung
  0.16→0.26. Erste Tag-Abstimmung war zu gelb → Key/Hemi/Fog zurückgenommen.

## Menü / Loading
- Basis enthielt bereits: artworkBackground mit fester Frame+Clipped
  (2048×1024 scaledToFill sprengte sonst das Layout), MenuMetrics aus
  GeometryReader, Gradient statt Schwarz, player-facing Loading-Stage.
- Verifiziert: Slot+Panel+Margins ≤ Breite bei 1180×820, 1024×768,
  820×1180 (Portrait exakt), 1180×500. Pause: 7 Slots passen bei ≥500
  und <500 Höhe.
- Ergänzt: Loading-Tipp `.id(tipIndex)` + Animation-Transaction aus →
  kein Crossfade-Overlap beim Tipp-Wechsel.

## 60-FPS-Budget
- Governor gestuft mit Hysterese: <52 FPS SSAO aus (schützt Auflösung),
  <55 Scale −0.05/−0.10 bis 0.65, Recovery erst Scale, SSAO erst nach
  2 Fenstern >59 FPS bei Scale 1.0 (kein Oszillieren um 75 %).
- SSAO 16→12 Taps, AO-Blur 9→5 Taps, Anisotropie 8→4.
- Shadow-Map (2048) unter 57 FPS nur jeden 2. Frame, Uniform nutzt
  dann die gespeicherte Shadow-MVP (texel-gesnappt, <15 cm/Frame).
- Unverändert: Instancing + Sektor-Culling + LOD-Ringe, Bloom
  Quarter/Eighth, Schatten-PCF 3×3, MSAA 2×.
- Host-Tests: ctest 4/4 bestanden. Kein Push, keine Assets im Repo.
  Swift/Metal nicht lokal kompilierbar (kein swiftc) → Geräte-Build nötig.
