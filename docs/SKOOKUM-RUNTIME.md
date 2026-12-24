# Skookum Runtime Events: Objective/Wait/Spawn/NIS/Conditional (24.12.2026)

Erster Expression-Level-Schritt über den Literal-Census hinaus
(`SKOOKUM-GAMESLICES.md`, `FINAL-RESET-CAMPAIGN.md`): die
Invocation-Grammatik ist an Burhans eigenen Dateien
(Global.big, DE Steam 2012, 711 demand-geladene Binaries,
4.305.410 B) dekodiert und als strikter Event-Decoder
implementiert (`sdie::skookum::decodeRuntimeEvents`,
`engine/core/include/sdie/SkookumRuntime.hpp`).
**Kein Interpreter, keine Fake-Semantik:** nur Formen, die
corpusweit exakt verifiziert sind, erzeugen ein Event; alles
andere wird übersprungen. Nur Metadaten (Symbole, Counts,
Objective-/NIS-/Spawn-Namen als Beispiele) — keine Assets,
keine proprietären Texte, Gamefiles bleiben privat.
Nicht gepusht, nicht in die App integriert, nicht
geräteverifiziert.

## Dekodierte Grammatik (verifiziert)

```
node       = tag u8 + source-index u16 + payload
invocation = 0x0E src receiver kind sym scope argc args 0x00
receiver   = 0x00                            (implizit)
           | 0x02 src sym 0x00               (Identifier)
           | 0x03 src sym 0x04 src 0x06 sym  (Identifier+Typ)
           | 0x04 src 0x06 sym               (Klassen-Symbol)
kind       = 1 (Methode) | 2 (Coroutine), scope = 0xFFFFFFFF
literal    = 0x04 src kind payload
             kind 0/2/5/6 = u32, 3 = float32,
             4 = u32 Länge + ASCII; nacktes 0x00-Argument = nil
list       = 0x05 src 0x00 count 0x00, danach count Literale
routine    = kind u8 + sym u32 + 0x00 0x00 0x00 + return-sym
             (z. B. 0x03 + _gameslice_main-Symbol 0x43CA4681
             als File-Bytes `81 46 ca 43`, Return `17 28 f9 dc`)
block      = 0x09 src u32 0 + u32 Statement-Count
```

Belege: kleinste Binaries (Entry 35: 55 B, eine Invocation;
135/778: Print-Invocation mit `) _gameslice_main called`;
183: Container + Kind, Routinen cleanup/main/nis) und
Corpus-Census aller Invocation-Header mit den vier
Receiver-Formen (kind nur 1/2, scope fast immer
`0xFFFFFFFF`). Der Decoder prüft Receiver-Form, kind, scope,
Argumentformen und das Trailer-Byte `0x00`; ein String-Inhalt
kann das Muster nicht fälschen, weil es `ff ff ff ff` enthält
und String-Literale druckbares ASCII sind.

## Events (Corpus-Counts, strikt geparst)

| Event | Symbol (u32 LE) | Form | Count |
|---|---|---|---:|
| ObjectiveStart | `0x0372964C` | kind 1, implizit, 1 String | 861 |
| ObjectiveEnd | `0xE1ADA19E` | kind 1, implizit, 1 String | 741 |
| WaitSeconds | `0x2E8C31C8` | kind 2, implizit, 1 Float | 2.513 |
| WaitFrame | `0x2E8C31C8` | kind 2, implizit, 0 Args | 451 |
| NisPlay | `0x0EE30527` | kind 2, Receiver `0x790723E1`+Typ `0x75C42DE0`, Pfad + Settings/nil (+Literal) | 85 |
| Spawn | `0x505DF2F9` | kind 1, Identifier-Receiver, Ident/Ident/Float/Liste[4 Strings] | 1.326 |
| ConditionalGate | Tag `0x0A` | `0x0A src 01 00 00 00` + Check-Invocation (Ident, 0 Args) | 1.951 |

606 von 711 Binaries enthalten mindestens ein Event.

- **Objective Start/End:** Die Benennung ist aus der Paarung
  erschlossen, nicht aus den (weiterhin unbekannten)
  Symbol-Namen: benachbarte Gleichnam-Paare in Dateireihenfolge
  sind 632× Start→End und nur 4× End→Start. Beispiel Entry 183
  (C_PS_Start): Start `C_PS_Start_2` → SMS-Invocation → End
  `C_PS_Start_2` → Wait 3,0 s → NIS `TENG_CASE_01_POPSTAR`
  mit `Settings_PS_Start_Pendrew_Nis`. Entry 372 (M_VE):
  23 Start / 24 End, u. a. `M_VE_TALK_TO_FAVOR_VENDOR`
  Start→Wait 4,0→End, danach End `EMPTY_OBJECTIVE_PDA`
  (ohne Start im selben Binary — Checkpoint-/Retry-Varianten).
  Der `ObjectiveTracker` zählt solche unmatched Ends und
  doppelte Starts als Diagnose, statt sie zu vervollständigen.
  Damit ist die Objective-Aktivierung nicht mehr nur
  XML-Reihenfolge: Start/End stehen im Bytecode, inkl.
  Zwischen-Waits. Reihenfolge ist Dateireihenfolge
  (Klassen-/Routinen-Layout), innerhalb einer Routine die
  serialisierte Ausdrucksreihenfolge; Spielreihenfolge über
  Routinen hinweg ist damit noch nicht bewiesen.
- **Wait:** Float-Werte 0–600 s, 64 verschiedene, häufigste
  1,0 / 0,25 / 0,1 / 0,5 / 2,0 / 3,0 — das `_wait`-Muster
  (Coroutine, impliziter Receiver). argc 0 = Frame-Wait.
- **NIS:** 85 strikt von 93 Symbol-Vorkommen; Argumentformen
  Pfad+Settings+Literal (54), Pfad+nil+Literal (16),
  Pfad+Settings (10), nur Pfad (4), Pfad+nil (1). Die übrigen
  8 haben komplexe Argumente und werden nicht geraten.
- **Spawn:** 1.326 strikt von 2.224 Symbol-Vorkommen; in
  1.258 davon ist Liste[1] ein `SP_*`-Spawn-Set-Name und
  Liste[0] ein Charaktername (Entry 802: `PuiPui`,
  `SP_MD_NP_11`, `004`, `A`). Die anderen Argumentformen
  dieses Symbols sind offen.
- **ConditionalGate (Branch/When-Kandidat):** Tag `0x0A` +
  Check-Invocation, in 1.848 von 1.951 Fällen folgt ein
  `0x09`-Block; häufigstes Check-Symbol `0x39E58441`
  (1.862×, Identifier-Receiver, 0 Args — Entry 802/47:
  Spawn-Script wartet/prüft vor dem Spawn-Block). Ob die
  Semantik `if` oder `when` (warten bis wahr) ist, ist
  **OPEN**; das Event markiert nur das Gate, der folgende
  Block darf nicht bedingungslos ausgeführt werden.

## Status (NO FAKE)

| System | Status | Gap |
|---|---|---|
| Invocation-Grammatik (4 Receiver-Formen, kind, Trailer) | FOUND+EXTRACTED+CONVERTED+HostTested | Volle Expression-Grammatik (0x06 Var, 0x0F/0x12/0x15 …) offen |
| Objective Start/End + Tracker | FOUND+EXTRACTED+CONVERTED+HostTested | Original-Routinennamen (Hash) offen; nicht in App verdrahtet |
| Wait (s/Frame) | FOUND+EXTRACTED+CONVERTED+HostTested | Kein Scheduler in der App |
| NIS-Play-Event | FOUND+EXTRACTED+CONVERTED+HostTested | NIS-Player weiterhin nicht funktional |
| Spawn-Event (strikte Form) | FOUND+EXTRACTED+CONVERTED+HostTested | 898 andere Argumentformen offen; kein NPC-Spawn in App |
| ConditionalGate | FOUND+EXTRACTED+CONVERTED+HostTested | if-vs-when offen; Branch/Sync/Race nicht dekodiert |
| Interpreter / Spielbarkeit | OPEN | Kein Statement-Executor, keine Variablen/Closures |

## Tests

- Neu: `sdie_skookum_runtime_tests` (synthetische Binaries in
  den verifizierten Layouts: Objective-Paar + Wait wie
  Entry 183, NIS wie Entry 183, Spawn wie Entry 802,
  ConditionalGate wie Entry 802/47; Negativfälle Trailer,
  Negativ-Wait, leerer Objective-Name, Truncation; Tracker
  unmatched/duplicate).
- Corpus-Counts oben stammen aus einem Python-Prototyp
  derselben strikten Logik über alle 711 Binaries
  (Payloads nur in /tmp, nichts davon im Repo) und wurden
  mit einem C++-Harness gegen `decodeRuntimeEvents` über
  denselben Corpus exakt reproduziert (606 Binaries mit
  Events, alle sieben Counts identisch).
- Frischer Host-Build (`/tmp/sdie-build-skookum`):
  **15/15 CTest-Suiten grün**, inkl. neuer
  `sdie_skookum_runtime_tests`. Swift nicht kompiliert
  (kein Xcode auf der VM), Modul ist noch nicht in die App
  verdrahtet.
