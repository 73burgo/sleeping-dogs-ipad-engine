# Story-Missionen: Audit gegen die echten Dateien (24.12.2026)

Nur Metadaten (Namen, Indizes, Keys, Abhängigkeiten) — keine Assets,
keine proprietären Texte im Repo. Geprüft offline an Burhans eigenen
Dateien in `~/workspace/sd-gamefiles/dropdrive/` mit eigenen Skripten
auf Basis von `~/workspace/proactivity/sd-pipeline/big_inventory.py`
(nur gelesen/ausgeführt, keine fremden Binaries). Regel: **keine
erfundene Story** — was nicht belegt ist, ist unten als
Engine-Platzhalter markiert oder offen.

## Neue Quelle: Metagame-XML in Global.big

`Global.big` Eintrag 406 enthält 283 Chunks (Typ `0x24D0C3A0`), jeder
innen QCMP-komprimiert. Dekomprimiert (283/283, 0 Fehler) sind es
XML-Dateien aus `data\world\game\metagame\…`:

- 107 `definition` — Missionen (`<mission name="M_VE" …>`) mit
  Gameslice-Kindern in Spielreihenfolge, Titeln (`$SGTITLE_…`),
  Scriptklassen, Restore-/Complete-Markern.
- 99 `objectives` — echte Objective-Namen + Captions
  (`$MISSION_…`) in Reihenfolge, inkl. Indikator-Markernamen.
- 8 `dependency` — Abhängigkeitsgraphen (`<graphitem name="M_NMC"
  requires="M_VE"/>`). Nur einer ist der ausgelieferte Hauptgraph
  (36 KB, 666 Items, inkl. DLC-Rewards/Ambient-Unlocker). Die anderen
  sind eine Demo-Kette (14 Items), ein Alles-`DISABLED`-Graph
  (65 Items), ein älterer Teilgraph (96 Items, widerspricht dem
  Hauptgraphen, z. B. `M_VE requires M_NMC`, `M_MCR requires M_WED`
  ohne C_R4) und Kleingraphen. Verwendet wurde nur der Hauptgraph.
- 59 `scenesettings`, 9 `progression` (nur Templates), 1 `replayable`.

Damit sind Missionsreihenfolge und Objective-Listen erstmals aus den
Dateien belegt statt erschlossen. Skookum-Gameslice-Bytecode selbst
(711 Einträge in Global.big, `$MISSION_…`-Keys, NIS-Pfade als Strings
sichtbar) ist weiterhin **nicht** dekodiert.

## Belegte Reihenfolge (Hauptgraph, Auszug)

Storage-Reihenfolge in `missions()` bleibt stabil (Save-Mask-Bits);
`chainRank` ist eine lineare Erweiterung dieses Teilgraphen,
`prerequisiteMask` die In-Set-Voraussetzungen, der Rest steht in
`externalPrerequisites` (nicht erzwungen, bis die Missionen ergänzt
sind).

| Rang | Mission | Gameslice | Graph-Beleg (requires) |
|---:|---|---|---|
| 0 | Vendor Extortion | `M_VE` | `M_GU` (← `M_WTHK` ← `M_STARTER`, nicht im Set) |
| 1 | Night Market Chase | `M_NMC` | `M_VE` |
| 2 | Popstar Lead | `C_PS` | `C_PS_Start` ← `E_OutToOpenWorld` ← `M_NMC`; `C_PS1`→`C_PS2`; `C_PS3` erst nach `M_AM`+`M_MB` (verschachtelt) |
| 3 | Amanda | `M_AM` | `C_PS2` |
| 4 | Club Bam Bam | `M_BBC` | `M_AM` + `C_PS2` + `M_MB` (← `M_SU` ← `M_NMC`) |
| 5 | Not Ping / Pendrew's Bugs | `M_PB` | `TextPrePB` ← `SnitchScene` ← `C_PS3` + `M_CK1` (← `M_BBC`) |
| 6 | Hotshot Lead | `C_R` | `C_R_Start` ← `RacerCaseUnlocker` ← `TextPrePB`; `C_R2` nach `M_PB`/`M_TG`; `C_R4` erst nach `M_CK3` ← `M_WED` (verschachtelt) |
| 7 | Uncle Po | `M_UP` | `SweatshopSleep` ← `M_SS` + `C_R2`; `M_SS` ← `TextPostPB` ← `M_TG` ← `M_PB` |
| 8 | Bride to Be | `M_BTB` | `M_CK2` ← `M_UP` |
| 9 | The Wedding | `M_WED` | `M_BTB` + `R_NP_03` (← `M_CK2`) |
| 10 | Mrs. Chu's Revenge | `M_MCR` | `C_R4` ← `M_CK3` ← `M_WED` |
| 11 | Meet the New Boss | `M_TNB` | `C_R4` (parallel zu `M_MCR`, Rangfolge untereinander willkürlich) |

**Korrekturen gegenüber der alten, erschlossenen Kette:** Amanda kommt
nach Popstar-Lead 2 (nicht davor), Not Ping/Hotshot beginnen erst nach
Club Bam Bam, Uncle Po nach Hotshot-Lead 2, und Mrs. Chu's Revenge
sowie Meet the New Boss sind späte Akt-2-Missionen nach der Hochzeit
(nicht Akt 1). `isAvailable()` nutzt jetzt die Prereq-Maske statt
„alle früheren Triaden-Missionen"; `nextMission()` folgt `chainRank`.

Gameslice-Kinder (Definition-XML, Spielreihenfolge), z. B.
`M_VE`: VE1, VE2, VE2a, VE2c, VE2d, VE2f, VE2g, VE3, VE3_Fight,
VE_4_GoToKitchen · `C_PS1`: PS_11_Pickup, PS_12_Favor, PS_13_Deal ·
`C_R2`: R_21_Trace … R_25_Call · `C_R4`: R_31_Text … R_42_Race,
C_R_Close (kein eigenes `C_R3`-Mission-Group) · `M_PB`: PB_1_NotPing
… PB_6_ExitRestaurant. Die Dialogue-Tabellen (`german_VE_2_Extort`,
`german_PS_11_Pickup`, `german_R_23_Plant`, `german_TW_NP_…`) passen
zu diesen Slice-Namen.

## Verifiziert (belegt)

- **NIS (48 Szenen):** Name, Entry, LightRig-/Face-Entry,
  Dauer/Frames, Wei-/Kamera-Clipname, Marker-Zentrum/Cut-Anzahl
  gegen `AnimationNIS.big` (433 Einträge, 282 Marker in Entry 404)
  erneut geprüft. Korrigiert: `animClipCount` zählt jetzt alle
  parsebaren Anim-Chunks des Entries (19 Werte waren zu niedrig,
  Prop-Clips fehlten); `NIS_MRS_CHUS_REVENGE_ARGUE` Face-Entry 345
  war ein duplizierter FEMALE00-Clip, kein Face → `-1`.
- **Lokalisierung:** 419 `german_*`-Tabellen, 18.615 Strings, alle
  parsen exakt ans Chunk-Ende. Alle 74 Dialogue-Tabellen
  (Entry/String-Anzahl) stimmen. Alle Title-/Description-Keys
  lösen auf die behaupteten deutschen Titel/Beschreibungen auf.
- **Objective-Keys:** Jeder Key wurde gegen den echten DE-String
  geprüft. Korrigiert (fehlend oder falscher String):
  - Meet the New Boss „escape the cops": `0xCB7F2D54` (existierte
    nicht in der angegebenen Tabelle) → `0xB74B99C0`,
    `german_GameplayAct2`.
  - Uncle Po „pick up Roland" / „drive Hua Hua …" trugen die
    Hotshot-Lead-1/3-Keys → `0x35068839` / `0x43D8B20C`.
  - Hotshot Lead 1/3 zeigten falsche Strings → `0x35306821` /
    `0x3CB2534F`; „bug Hotshot's car" `0x3172E004` existierte
    nirgends → `0x8AD1082B` (`german_R_20_Teng`); Titel-Key war
    ein Rennname („North Point 10") → `0x54589055` (HOTSHOT).
  - Not Ping: Die alten Act-2-Keys („meet/call Not Ping",
    Laptop zerstören) gehören zum Not-Ping-Date, nicht zur
    Mission. Ersetzt durch echte `M_PB`-Objectives in
    Objectives-XML-Reihenfolge (Dieb fassen, Raymond anrufen,
    Baustelle, klettern, Wanze platzieren, Restaurant verlassen),
    Code `NP` → `PB`, Gameslice `M_PB`. Titel-Key bleibt
    „Nicht Ping" (Teng-Case-03-Briefing); der Missionstitel im
    XML ist `$SGTITLE_PENDREWS_BUGS`, dessen DE-Key nicht
    identifiziert ist (Hash-Funktion der Loc-Keys weiterhin offen).

## Teilmenge / erschlossen (ehrlich)

- **Objectives sind eine spielbare Teilmenge** der echten Listen
  (Objectives-XML: VE 23, Amanda 10 + Martial-Arts-Schule, Popstar
  56, NMC 10, Mrs. Chu 17, BBC 18, New Boss 10, Uncle Po 13,
  Hotshot 37, Bride 16, Wedding 26, Pendrew's Bugs 17; im Code
  stehen 3–10 pro Mission). Reihenfolge im Code folgt der
  Spiel-Logik der Teilmenge, nicht immer der XML-Reihenfolge
  (z. B. Vendor-Reihenfolge, Bride-Temple erst nach dem Kuchen,
  New-Boss-Flucht vor Ponytail im XML). Vollständige Listen erst
  mit Marker-/Trigger-Daten aus Gameplay-Objekten/Skookum.
- **NIS-Szenen-Reihenfolge innerhalb einer Mission** folgt
  Namensgebung (Intro/Mid/Outro) + Definition-Slices; exakte
  Abspielzeitpunkte stehen im Skookum-Bytecode (offen).
- **MissionKind** für `M_PB` bleibt `PoliceCase` (Teng-Case-03),
  obwohl es ein `M_`-Gameslice ist; ohne Auswirkung auf die
  Verfügbarkeit.

## Engine-Platzhalter (erfunden, markiert — keine Originalwerte)

- Script-Step-**Radien**, **Defeat-Zielanzahlen** und
  **Marker-Positionen** (NIS-Marker-Zentren wiederverwendet, keine
  echten Objective-Trigger; Not-Ping-Marker leiht die Teng-HQ-
  Position). Echte Trigger-Volumen stehen in Gameplay-Objekten
  (`0xE7F23AEE` in `Game.big`) + Skookum — nicht dekodiert.
- **Rewards** (Cash/Triad-/Cop-/Face-XP): erfunden,
  `kRewardsArePlaceholders = true`. Echte Werte stehen vermutlich
  in den `default-rewards-progression-M_…`-PropertySets
  (`Global.big` Eintrag 421, z. B. `M_BBC`, `M_WED`, `M_PB` mit
  Zahlentripeln und `$REWARDS_BIO_…`/`$MISSION_REWARDS_…`-Strings),
  deren Schema nicht dekodiert ist — Zahlen werden nicht geraten.
- Save-Format, ObjectiveKinds und Advance-Logik sind Engine-Design.

## Offen / nächste Schritte

1. Skookum-Gameslice-Bytecode dekodieren (Objective-Aktivierung,
   NIS-Timing, Spawn-Posen, Fail-Bedingungen).
2. Rewards-PropertySet-Schema (Eintrag 421) + Gameplay-Objekte
   `0xE7F23AEE` in `Game.big` für echte Marker/Radien/Rewards.
   Census 24.12.2026: 4.763 Gameplay-Chunks in 5.299 Entries
   dekodiert; Chunk-Namen sind Zellen/POIs (z. B.
   `NM_…_NP_NightMarket_03`), Missionen nur als Spawn-Sets
   (`SP_M_VE_1/2`, `SP_M_BBC_1..3`, `SP_M_WED`, `SP_M_TNB`) —
   Mission-IDs/Trigger stehen in den Chunk-Inhalten, nicht in
   den Namen, und sind noch nicht dekodiert.
3. Fehlende Missionen zwischen den zwölf (M_GU, M_SU, M_MB,
   M_CK1–3, M_SS, M_TG, …) ergänzen und externe Prerequisites
   dann erzwingen; Popstar/Hotshot als verschachtelte Leads
   (Teil-Abschlüsse) statt als eine Mission modellieren.
4. Loc-Key-Hash-Funktion identifizieren (Caption `$MISSION_…` →
   u32-Key), dann Objective-Keys direkt aus den Captions ableiten
   statt per String-Suche.
