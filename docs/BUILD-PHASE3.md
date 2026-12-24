# Phase 3 — Gebündelter Ground-Fix-Build 1.1.0 (Build 38)

Stand: 24.12.2026. Ehrlicher Status, keine Verkaufsversion:

- Version alt: 1.0.0 Build 37 („Neustart v1.0", ungetestet auf dem iPad).
  Letzter von Burhan getesteter Build bleibt 2.2.0 Build 29.
- Version neu: **1.1.0 Build 38** — gebündelter Ground-Fix-Build.
  Das ist **nicht** das fertige Spiel und keine komplette Kampagne.
  Zweck dieses Builds: prüfen, ob Wei am Night-Market-Spawn auf dem
  echten Original-Boden steht und laufen kann, statt durchzufallen.
- Eingetragen in: `CMakeLists.txt` (`VERSION 1.1.0`,
  `SDIE_BUILD_NUMBER "38"`), `engine/core/src/EngineInfo.cpp`,
  `tests/unit/EngineCoreTests.cpp`, `apps/ipad/GameDataImport.swift`.
  `apps/ipad/Info.plist` erbt `$(MARKETING_VERSION)` /
  `$(CURRENT_PROJECT_VERSION)` aus CMake/Xcode.

## Was in diesem Build geprüft wurde (hostseitig)

- Ground-Klassifikation ist Single Source of Truth in C++
  (`engine/core/src/GroundClassify.cpp`, `sdie_ground_classify`) und
  in Swift verdrahtet (`apps/ipad/PlayableGameView.swift`,
  `@_silgen_name("sdie_ground_classify")`, Aufruf in der
  Platzierungs-Schleife; Flags steuern `groundSurface`,
  `groundTriangles`, Ground-Boxen und Render-Culling-Entkopplung).
- Cap-Reihenfolge der Collision-Triangles: Ground-Geometrie zuerst,
  dann nearest-first (`triOrder`-Sortierung in `PlayableGameView.swift`),
  damit das 90k-Cap die Straße unter Wei nicht verhungern lässt.
- Keine Fake-Stage/Zufallsstadt im Code: ohne Original-Szenendaten
  rendert `buildBatches()` nichts (`guard sceneActive`), kein
  erfundener Boden („No fake floor"), keine Gravitation, bis
  Original-Boden unter dem Spawn als resident bewiesen ist.
- Host-Build + Tests: frischer CMake-Build (Release, inkl.
  `sdie_ground_truth`), `ctest` **13/13 grün**.
- Swift-Kompilierung ist hostseitig **nicht** geprüft (kein Xcode/
  `swiftc` auf dem Linux-Host). Das entscheidet erst der
  GitHub-Actions-macOS-Build. Bis der grün ist und das Artifact
  existiert, gibt es **keine IPA** — nichts anderes behaupten.
- App-Icon: Burhans Cover liegt lokal privat
  (`~/workspace/sd-private/AppIcon-1024.png`, 1024×1024) und geht
  **nicht** ins öffentliche Repo. `tools/inject_app_icon.py` wurde
  trocken an einer Dummy-IPA getestet: 15 Icon-Größen injiziert,
  `Info.plist` (`CFBundleIcons`/`CFBundleIconFiles`) korrekt
  gepatcht. Injektion in die echte IPA erst nach CI-Artifact,
  lokal, vor der Auslieferung an Burhan.

## Build-Weg

1. Code/Docs (nur Text, keine Game Files/Assets/Cover) per
   GitHub-Connector (`push_files`-Snapshot) nach
   `73burgo/sleeping-dogs-ipad-engine`, Branch `main`.
2. Push auf `main` triggert `.github/workflows/ios-simulator.yml`
   (macos-26-intel): Host-Tests (ubuntu), unsigned Device-IPA als
   Artifact `SleepingDogsIPadEngine-unsigned-ipa`, Simulator-App.
3. Artifact herunterladen, Cover-Icon lokal per
   `tools/inject_app_icon.py` injizieren, unsignierte IPA an
   Burhan liefern. Kein Mac, keine Developer-Mitgliedschaft nötig.

## Installation und Test auf dem iPad (Burhan, Feather)

1. Die gelieferte unsignierte IPA (1.1.0 Build 38, mit deinem
   Cover als Icon) auf dem iPad in **Feather** öffnen und mit
   deinem ArcticSign-Zertifikat signieren.
2. Signierte App aus Feather installieren. Falls iOS fragt:
   Entwickler unter Einstellungen → Allgemein → VPN &
   Geräteverwaltung vertrauen.
3. App „SD Engine" starten. Versionszeile prüfen: **1.1.0 ·
   Build 38**. Steht dort etwas anderes, ist es die alte App —
   dann nicht weiter testen, Screenshot schicken.
4. Game Files: Wenn die App keine Spieldaten findet, deinen
   Sleeping-Dogs-Ordner über den Import-Dialog auswählen
   („Keine Spieldaten gefunden. Wähle deinen
   Sleeping-Dogs-Ordner aus …"). Laden/Scannen abwarten, bis das
   Hauptmenü bzw. die Stadt erscheint. Nichts neu herunterladen,
   keine Dateien in die App kopieren, wenn der Ordner schon
   ausgewählt ist.
5. Spiel starten und am **Night Market** spawnen lassen.
   Erst nur **stehen**: Fällt Wei durch den Boden, schwebt er
   oder steht er auf der Straße? 10 Sekunden warten.
6. Dann **laufen**: ein Stück die Marktstraße entlang, Kamera
   dabei nach links/rechts/oben/unten drehen — auch während des
   Laufens. Darauf achten: Boden bleibt unter Wei, keine
   schwarze Leere unter der Welt, Straße/Marktstände sichtbar.
7. **Abnahme-Screenshot** schicken: einmal stehend am Spawn,
   einmal laufend mit gedrehter Kamera. Dazu kurz schreiben:
   durchgefallen ja/nein, Kamera frei drehbar ja/nein,
   FPS-Anzeige falls sichtbar.
8. Bei Absturz/Hänger: Screenshot vom letzten Bild + sagen, an
   welcher Stelle (Start, Import, Spawn, Laufen). Nicht mehrfach
   neu installieren — ein sauberer Test reicht.

## Nicht in diesem Build versprochen

- Keine komplette Story/Kampagne, keine fertige Stadt in
  Originalqualität, keine iPad-Verifizierung vor Burhans Test.
- Static Recompilation wird nicht behauptet; das ist eine eigene
  native ARM64/Metal-Runtime, die Burhans Originaldaten liest.
