# Boden/Spawn/Kamera/Streaming — Übersetzer-Fix

Screenshot-Befund (v1.0): Welt oben, Schwarz unten, Wei fällt durch den
Boden, Fake-„MISSION ABGESCHLOSSEN +HK$ 500".

Ursachen im Code:
1. Physik lief, bevor Collision aus Original-Platzierung resident war;
   kein Boden = endloser Fall, keine Recovery.
2. Flache Ground-Geo (extent.z ≤ 0,22) wurde aus Ground-Boxen gefiltert.
3. Collision-Triangle-Cap (90k) konnte Ground-Triangles verhungern lassen.
4. Spawn-Validierung gab nach Fehlschlag auf (pending=false).
5. Erfundene Missions-Kette mit Zielen/Rewards + Fake-Rewards.

Fix (nur Übersetzung, kein erfundener Boden/Inhalt):
- Keine Gravitation, bis Original-Boden unter Spawn bewiesen resident ist;
  Streaming/Rebuild läuft weiter, Retry gedrosselt.
- Flache Ground-Geo zählt als Ground-Box; Ground-Triangles zuerst.
- Spawn-Validierung bleibt pending bis bewiesen; Player snappt auf
  bewiesene Original-Bodenhöhe, Kamera snappt mit.
- Streaming-Loch-Recovery: Rückkehr zum letzten bewiesenen Anker +
  Force-Restream statt endlosem Fall.
- Fake-Missions-Kette/Rewards/Tür entfernt; Objective nur aus
  Original-Missionsdaten (OPEN).

Status: INTEGRATED (Code), Host-Tests siehe Bericht. iPad-VERIFIED erst
durch Gerätetest. Kein Push in diesem Schritt.
