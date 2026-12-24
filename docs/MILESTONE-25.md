# 2.6.0 Build 33 — Maximal-Fix aus 2.4-Screenshots (Basis 2.5)

- Autos: Up-Achse kleinste Ausdehnung statt längste, gemeinsamer Frame aller Teile, neutrale Tints (kein vertikales blaues Auto mehr).
- Boden: Safety-Floor Tint 0.20->1.05, neutraler Asphalt mit Detail, Shader-Detail-Breakup, Ground-Tints heller. Kein dunkelblauer/glatter Boden.
- Beige Flächen: Fallback entsättigt kühler. Lighting: Nacht-Ambient/Exposure hoch, Fog/Sättigung/SSAO/Vignette reduziert, warme Lichter folgen Wei. Grafik sichtbar heller, 60-FPS-Ziel: keine neuen Passes, SSAO-Auto-Aus und Dynamic Resolution bleiben.
- Menü/Loading: Hintergrund hart auf Bildschirm geframt (2:1-Artwork blähte ZStack auf), Original-Layout Slots links/Logo rechts, Loading ein Tipp ohne Überlappung, echtes Artwork, keine Debug-Texte.
- Minimap: Tile-Offset-Fehler (-size/2) behoben, heller; Info-Box nur wenn Text, Auto-Expire.
- Story: echte Reihenfolge aus Global.big Metagame-XML (Eintrag 406, 283/283 dekodiert) statt erfundener Kette; falsche Keys korrigiert; Platzhalter (Rewards/Radien) klar markiert. Siehe STORY-MISSIONS.md.
- Inhalt 100% Original aus Burhans Dateien; Technik für iPad/Metal angepasst.
- Host-Tests 4/4. Swift/Metal erst CI/Gerät. Nicht gepusht.
