# Teil A — Böden/Modelle/Texturen + Fahrzeug (nicht gepusht)

Offline an Burhans echten Dateien verifiziert (Software-Render der
LIMO01 mit Rädern/Glas/Paint, Textur-Dumps, Zensus), Host-Tests 4/4.
Swift/Metal kompiliert erst CI/Gerät.

## Ursachen (2.4-Screenshots)
- Fahrzeug-Texturen liegen nicht im Body-Eintrag: Paint/Glas/Engine
  in Vehicles#631, Misc/Glas in SeekFreeBoot#15/Vehicles#510 —
  keiner davon war Priorität, also Fallback-Farbe = blauer Block.
  V_PAINT01_D ist eine 16x16-Weiß-Swatch (Farbe = Material-Tint)
  und fiel durch den 32px-Filter.
- Räder sind eigene Meshes (WHEELSTYLE12_A, SeekFreeBoot#14),
  wurden nie gerendert. Kleinste-Ausdehnung-ist-oben kippte den
  CUNGSAU-Truck (Breite 2.52 < Höhe 2.54).
- Textur-Pool war first-come (Cap 1100): danach wurde jede neue
  Stream-Textur still verworfen -> graue/beige Böden für immer.
- _N-Siblings wurden beim City-Streaming gefiltert, Normal-Pairing
  traf fast nie. BC-Texturen wurden CPU-dekodiert (RGBA, 4-8x
  Speicher, regenerierte Mips = verwaschen).

## Fixes
- BC nativ: PermTexture.bcBlocks (Blob v8), Metal bc1/2/3_rgba mit
  gespeicherter Mip-Kette, RGBA-Fallback; BC ohne .renderTarget
  (fixte auch den toten BC7-Pfad). Cache v33, RGBA im Cache nur
  noch für UI.
- LRU-Pool: Cap 1600, Touch pro Draw (diffuse+normal), Recycling
  des am längsten nicht gezeichneten Stream-Slots (Normal zuerst,
  nie <3 s alt), Meshes verlieren Slot statt Fremdtextur, Eintrag
  wird re-queued. Diffuse vor _N beim Merge; _N-Siblings bleiben.
- Boden: namedTexture exakter Name vor Contains (RDS_ASPHALT001_D
  neutral 91,91,91 verifiziert), echte Asphalt/Paver + _N.
- Fahrzeug: Prioritäten Vehicles [434,631,510,143,318,9,616...],
  SeekFreeBoot [12,14,15,28,25]; Z-up-Meter-Frame (Ground z=0),
  Paint = Weiß x Farbe, Glas dunkel-blaugrau, Engine/Misc neutral,
  4 echte Räder in den Radkästen (Limo x=+2.55/-2.20, r=0.43),
  Spin mit Speed, Front-Lenkung (Physics-Steer, Vorzeichen aus
  VehiclePhysics: rechts+ senkt Yaw).

## Ehrlich offen
- BC-Support auf M4 angenommen (apple7-Gate + RGBA-Fallback, falls
  makeTexture ablehnt); Geräte-Test entscheidet.
- Radkasten-Positionen nur für LIMO01 verifiziert, CUNGSAU skaliert
  per Längenverhältnis. Lenk-Vorzeichen + Spin auf Gerät prüfen.
- Anisotropie bleibt 4 (Teil-C-Perf), BC-Mips sollten das
  Verwaschene trotzdem deutlich bessern.
