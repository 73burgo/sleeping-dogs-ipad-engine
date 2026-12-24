# 2.7 — Adaptive HUD + Boden/Modell/Material-Audit-Fixes (nicht gepusht)

## Adaptive Touch HUD (sd-hud-bundle)
- Neue `apps/ipad/AdaptiveTouchHUD.swift`: Layouts Zu Fuß/Fahrzeug/Zielen
  automatisch aus echtem State (`isDriving`/`isAiming`), normalisiert auf
  Safe Area (Landscape), pro Modus unabhängig in UserDefaults gespeichert.
- Multitouch: jeder Button eigener DragGesture, Kamera
  `simultaneousGesture` — FIRE halten + zweiter Finger Kamera + Stick
  gleichzeitig. Loslassen/Abbruch gibt nur den eigenen Button frei.
- Editor (Pause → STEUERUNG): Modus wählen, Button ziehen, Größe-/
  Transparenz-Slider, Sichtbar-Toggle, Reset Modus/Alle, Autosave, Fertig.
- Echte Actions: Feuer = echte Combo-Kette gehalten, Ziel = Lock-on-
  Kampfhaltung + nähere Kamera, Gas/Bremse/Handbremse/Turbo im Fahrzeug,
  Schlag/Block/Ausweichen/Springen/Laufen/Einsteigen/Story/Stadt wie
  bisher. Kein Waffensystem im Spiel → Reload/Waffe nicht gefaked.

## Böden/Modelle/Texturen (Offline-Audits an echten Dateien)
- Stride-16-Skala 2^-14 → 2^-12 (Meter): Auto-Teile waren exakt BBox/4,
  Mini-Auto unter dunkler Hülle („blaue Box“). Skinning-x4 entfernt,
  Auto-Yaw −π/2 (Nase +X), Limo-Footprint 7.3.
- Stale `textureIndex` nach Pool-Churn → −1 statt Fremdtextur (beige
  Platten auf Böden/Wänden).
- Alpha nicht mehr auf 255 gezwungen: Original-Alpha = Specular-Maske
  (blauer Glanz auf Shirt/Auto/Gebäuden war 3.3× zu stark).
- Warmlicht-Attenuation geklemmt (gelbe Arme), Nacht-Hemi entsättigt
  (blaues Shirt), Safety-Floor echte Asphalt-Textur zuerst + tiefer,
  Night-Market-Atlas-Geo nah ausgeschlossen.
- Streaming-Drain: Plan lädt max. 44 von 203–280 Entries und replante
  nur nach 25 m — im Stand nie fertig (Löcher/flacher Boden). Jetzt
  Folge-Plan bis nichts mehr queued. Wanted-Meshes nur aktive Zellen
  statt 470-m-Prefetch (Textur-Pool starb an Ferne statt Nähe).

## Ehrlich offen
- Swift/Metal kompiliert erst CI/Gerät; Multitouch + 60 FPS auf iPad
  testen (FIRE+Kamera, Editor, Fahrzeug-Layout).
- Textur-LRU/BC-Upload und Normal-Slot-per-ID sind nächste Stufe
  (Audit: Central/VP diffuse-Abdeckung), nicht in diesem Schritt.
- Host-Tests 4/4. Nicht gepusht.
