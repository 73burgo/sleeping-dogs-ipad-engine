# Static Recompilation HKShip.exe → ARM64/iPadOS — Machbarkeitsprüfung (Phase 1)

Stand: 24.12.2026, Direktive Burhan 22:30 Uhr. Kein Build, keine IPA.
Grundlage: Burhans eigene deutsche Steam-Version (Original 2012, keine
Definitive Edition), lokal analysiert, nie ausgeführt. Dieses Dokument
enthält nur eigene Messungen/Schlussfolgerungen, keine proprietären Assets,
keinen kopierten Spielcode. Ergänzt `docs/STATIC-RECOMPILATION.md`.

## Urteil

**Nicht realistisch** mit den vorhandenen Mitteln (keine PDB, kein Source,
keine Middleware-Lizenzen/ARM64-Libs, kein Team, iOS ohne JIT).
Klassifizierung nach Direktive: *geprüft, nicht realistisch* — nicht
„teilweise erledigt", nicht „Static Recompilation durchgeführt".
Größenordnung bei ernsthaftem Versuch: 15–40+ Personenjahre mit offenem
Ausgang (Lifter/CFG 2–5, Win32-HLE 3–8, D3D11→Metal 3–6, Middleware 5–15,
Integration offen); selbst „Menü + erste Mission" 3–8 PJ. Das ist eine
begründete Spanne, keine Deadline und keine Prozentangabe.

Gangbare Alternative: ehrlich benannte eigene native ARM64/Metal-Runtime,
die Burhans Originaldaten direkt liest; `HKShip.exe` als
Spezifikations-Orakel (RTTI, Strings, Verhalten). Das ist **keine**
Static Recompilation und wird nie so bezeichnet.

## Gemessene Fakten an dieser EXE

- `HKShip.exe`: 16.790.584 B, PE32 x86-32, Machine 0x014c, Linker 9.0
  (VS2008), ImageBase 0x400000, EntryPoint RVA 0x3f6a30 in `.text`,
  SizeOfImage 0x10eb000, Subsystem GUI, kein LARGE_ADDRESS_AWARE,
  DllCharacteristics nur TERMINAL_SERVER_AWARE (kein ASLR/NX/CFG).
- 7 Sektionen: `.text` 13,5 MB (Entropie 6,70), `.rdata` (5,44),
  `.data` (5,60, ~937 KB BSS), `.tls`, `.crsig`, `.version`, `.rsrc`.
  Keine W+X-Sektion, `.text` R+X.
- **Kein SteamStub/Packing:** keine `.bind`-Sektion, Entropie/Klartext-
  Strings (112.428 ASCII) und sofort sinnvolle Disassembly sprechen für
  plain Code. **Aber Steam CEG integriert:** DOS-Stub durch `VLV\0`
  ersetzt, „ceglib" 1.1.0.2100, `.crsig` mit Sektions-Hashes,
  MFortress-Export/-Strings (Anti-Debug), CEG-Entry-Stub mit Sprung auf
  nicht ausgerichtetes Ziel, Valve-Authenticode-Signatur 2025 bei
  PE-Zeitstempel 2012 (bei Steam-Auslieferung generiert). Welche
  Funktionen Fortress-transformiert sind, ist statisch nicht seriös
  bezifferbar — offen, nicht geraten.
- **Keine Relocations** (RELOCS_STRIPPED, BaseReloc-Verzeichnis leer):
  absolute 32-bit-Adressen überall, fest bei 0x400000.
- Exception-Verzeichnis leer: stackbasiertes SEH über `FS:[0]`, kein
  `.pdata`. SafeSEH-Tabelle mit 8.225 Handlern (nur Middleware/CRT-Region).
  TLS-Template vorhanden, keine TLS-Callbacks.
- Imports: **323 Funktionen / 21 DLLs** — KERNEL32 174, USER32 42,
  WSOCK32 26 (Ordinals), binkw32 17, steam_api 17, ADVAPI32 10, ole32 6,
  WINMM/WS2_32/WININET/CRYPT32 je 4, XINPUT1_3 3, GDI32 3, OLEAUT32 2,
  je 1: d3d11 (`D3D11CreateDevice`), dxgi, D3DCOMPILER_43 (nur
  `D3DReflect`), DINPUT8, PSAPI, SHLWAPI, IPHLPAPI. Korrektur:
  `dbghelp` ist **kein** Import (von Havok dynamisch geladen).
  D3D11-Rest läuft über COM-vtables und ist in Importen unsichtbar.
- Exporte: 210, davon 202 Wwise-`AK::`-API. Keine UFG/Illusion/Havok/
  GFx-Exports.
- RTTI: 4.831 Typdeskriptoren (4.682 Klassen, 149 Structs), ~4.826
  Vtable-Kandidaten, ~46.023 Vtable-Einträge (Obergrenze, Überlappungen).
  Namensräume u. a. UFG-Komponente 1.118, hk* 519 (hkp 288, hka/hkai 79,
  hkx 33), GFx* 142, CryptoPP 103, SS* (Skookum) 65, AK 36, Illusion 28,
  UIScreen enthalten 85.
- Linear-Sweep: 4.770.248 Instruktionen (810.110 int3-Padding), direkte
  Calls 218.429 mit 37.766 eindeutigen Zielen, **indirekte Calls 34.922
  (13,8 % aller Calls)**, indirekte Jumps 4.803. Funktions-Schätzung
  ~40.000–55.000 ohne Thunks (+15–25k Static-Init-Thunks), Unsicherheit
  ±~20 % — keine exakte CFG-Zahl. Prolog-Heuristik versagt (FPO-Code).
- Middleware-Versionen aus Strings: **Havok `hk_2011.2.0-r1`**,
  **Bink 1.9i**, Scaleform GFx Loader „version 3-4.x" (keine exakte
  SDK-Version), Wwise ohne Versionsnummer im Binary, **keine Lua-VM**
  (0× luaL_/lua_State; nur UIScreenLuaMenu/LuaFunc/LuaParam) —
  Scripting ist **SkookumScript/AgogCore**. Kein FMOD/PhysX/SpeedTree.
  Zusätzlich CryptoPP, zlib 1.2.3, OSuite, Chatline, Quark.
- Shader: **0× DXBC/DXIL in der EXE**, kein `D3DCompile`, nur
  `D3DReflect`. Pfade `Data\Shaders\ShaderList.xml`, `%s.vsbin/.psbin/
  .csbin` ⇒ vorkompilierte Shader liegen in den `.big`-Archiven.
- Debug: 1 CodeView/RSDS-Eintrag, nur Build-Pfad zur `HKShip.pdb`,
  **keine PDB-Datei**, keine COFF-Symbole, kein FPO. Rekonstruierbar:
  Call-Ziele, Vtables/RTTI, SafeSEH, Exports, 1.686
  `Klasse::Methode`-Strings. Nicht rekonstruierbar: Namen nicht-virtueller
  Funktionen, Lokale, Signaturen.
- Kein Beleg für selbstmodifizierenden Spielcode (kein
  FlushInstructionCache); ob CEG zur Laufzeit patcht, bleibt offen.

## Die 5 stärksten Belege gegen Static Recompilation

1. **Kein Werkzeug, keine Präzedenz.** Kein erfolgreicher Static Recomp
   eines kommerziellen x86-Win32-AAA-Spiels nach ARM64/iOS ist öffentlich
   belegbar. McSema/Remill/revng/RetDec sind Analyse-Forschung mit Lücken
   bei Exceptions/FPU/SSE; CFG-Recovery ist allgemein unentscheidbar,
   reale Systeme brauchen einen JIT-Fallback.
2. **Das Binary selbst.** 13,5 MB MSVC-C++ ohne Symbole/Funktionsgrenzen,
   ~40–55k Funktionen, 39.738 indirekte Branches, SEH-Kette über `FS:[0]`,
   32-bit-Pointer/ABI (thiscall/stdcall/cdecl), x87-80-bit + SSE/MXCSR →
   NEON-Semantik, keine Relocations, CEG-Transformation unbekannten
   Umfangs.
3. **API-/Middleware-Wand.** Win32-HLE ≈ Wine-Teilmenge; D3D11→Metal +
   DXBC→MSL ≈ DXVK-Größenordnung mit härterem Ziel; Havok (Physik/Nav),
   Wwise, Scaleform (seit 2017 eingestellt, nicht käuflich), Bink —
   alle statisch eingelinkt, ohne ARM64-Libs und ohne Lizenzen.
4. **iOS.** Kein JIT/W^X, kein dynamic-codesigning per Feather-Sideload,
   32-bit seit iOS 11 tot, Metal only ⇒ unbekannter Sprungpfad =
   Absturz statt Rosetta-artigem JIT-Fallback.
5. **Konsolen-Erfolge beweisen das Gegenteil.** N64Recomp braucht
   Symbole, XenonRecomp `.pdata` + handgeschriebene Runtime + „no C++
   exceptions", PS2Recomp experimentell — feste Hardware, schmale
   SDK-API, Ziel Windows/Linux. Nichts davon liegt hier vor. Der
   Android-Port (EliteMV, Definitive Edition/Vulkan, Adreno-only,
   Overlay „DXVK + TURNIP") ist nach öffentlicher Beleglage ein
   Wrapper-/Übersetzungs-Stack, kein Static Recomp; Android erlaubt
   zudem JIT/Vulkan, iOS nicht. Kein Source/Doku öffentlich, keine
   Spekulation über Herkunft.

## Was fehlen würde, damit es realistisch wäre

PDB/Symbole oder Source; ARM64-SDKs + Lizenzen für Havok/Wwise/
Scaleform/Bink; eine D3D11→Metal- und Win32-HLE-Schicht in
DXVK-/Wine-Größenordnung; ein Team über Jahre; ein JIT-Fallback oder
vollständig bewiesene CFG. Nichts davon ist vorhanden oder kostenlos
beschaffbar (Projekt bleibt komplett kostenlos, keine
Apple-Developer-Mitgliedschaft).

## Nächstbeste Architektur (ehrlich benannt)

Native ARM64/Metal-Runtime, die Burhans Originaldaten direkt liest —
System-für-System-Rekonstruktion statt Erfindung, EXE als Orakel:

```
Originaldaten (.big/.bix, .pck, .bik)  ── nur lokal, nie im Repo
  └─ Daten-Schicht: Parser (QCMP/Perm-Temp/ChunkTree, DDS/BC, SceneChunk,
     CityCatalog, RoadNetwork, VehicleData, HavokAnim, Wwise/HIRC,
     GfxMovie-Parser, Localization) — host-testbar mit echten Fixtures
  └─ Welt: Streaming, Platzierung, Kollision (Originaldaten statt AABB-Raten)
  └─ Logik: Skookum-VM (kein Lua), GFx-Renderer + ActionScript-Subset,
     NIS-Player, Wwise-Runtime (RTPC/Musik), Bink-Decoder
  └─ Simulation: NPC/Crowd, Traffic, Fahrzeuge, Kampf — nur aus Originaldaten
  └─ iOS-Schale (dünn): Metal, Touch-Input, Audio-Ausgabe, Save
HLE nur an den Rändern: D3D11→Metal, Win32→iOS, Input→Touch, Steam→Stub.
```

Bestehender Code (Audit Phase 1): C++20-Core 19.044 LOC eigene
(+5.720 stb_vorbis) in 31 Modulen, Swift-App 17.356 LOC, Tests 6.222,
51 Docs. Host-Tests 12/12 grün, aber **kein Test liest echte
Spieldateien** — „verified offline" steht nur in Headern/Docs,
Probe-Skripte nicht im Repo, Belegkette nicht reproduzierbar.

- **BEHALTEN** (echte Originaldaten-Parser): Qcmp, ChunkTree, PermTemp,
  DdsDecode, SceneChunk, CityCatalog (970 Zellen), RoadNetwork
  (Game.big #569, 4.893 Lanes), VehicleData (Global.big #421),
  HavokAnim, WwiseAudio+Hirc+AudioPlayback, GfxMovie-Parser (88/88),
  Localization (german_*), SkookumGameslice (nur Metadaten), Minimap
  (echte MINIMAP_CELL-Texturen+Icons, keine selbstgezeichnete Karte),
  Collision/Physics-Kern als Technik.
- **UMSCHREIBEN:** PlayableGameView-Monolith (7.675 LOC, Rollen-Heuristik
  per Namenslisten, prozedurale Textur-Fallbacks, Blob-Schatten,
  Inline-Shader), ContentView-Menü/HUD-Nachbau + erfundenes Save-Format,
  StoryMissions-Platzhalter (Radien/Rewards erfunden, CampaignRuntime
  nicht integriert), CombatAI (Timings erfunden, Gegner nie gespawnt —
  tot), VehiclePhysics (Feld-Semantik geraten), Crowd/Traffic-
  COMPAT-Werte (korrekt deaktiviert/inert), hartkodierte
  Extraktions-Tabellen → Runtime-Extraktion.
- **RAUS:** MetalTestView komplett (prozedurale Zufallsstadt, tot aber
  mitkompiliert), Stage in PlayableGameView (`sceneBoxes()`, Flat-Floor),
  Dev-Menü/Debug-HUD/Texture-Gallery/Diagnose im Produkt, tote Module
  WorldStreaming/ResourceSignature/GameDataInventory, erfundene
  Rewards/XP. Positiv: FINAL-RESET hat Zufalls-Spawn/Ersatz-Verkehr/
  Fake-Missionen bereits entfernt — Ist-Zustand ist „ehrlich inert",
  nicht Fake. Rendering nur Metal mit eigenen Inline-Shadern, keine
  Original-Shader/Materialparameter. Kollision eigene AABB+Dreiecke,
  kein Havok/MOPP.
- **Durchfall-Ursache plausibel:** Ground-Shape nur bei Namens-/
  `w2==15`-Erkennung UND extent<90 m/reach<95 m bzw. residentem Mesh
  <55 m unter 90k-Cap — große merged-geo-Zellen und falsch benannte
  Straßen liefern kein Ground, Fallback-Floor per Design entfernt,
  Snap nur 0,5 m, AABB-Top ≠ Lauffläche, Spawn-Gate schützt nur den
  Spawn, Recovery erst bei −4 m mit Teleport, Physik-Upload nur am
  Ende von `rebuildStaticBatches` (Early-Return = leere Welt).

## Erster konkreter Implementierungsschritt danach

Offline-„Ground-Truth"-Host-Werkzeug für die Night-Market-Zellen
(**kein App-Build**): Instanzen farbig nach Klassifikation als PNG
(Top-down/Seite), Ground-Höhenkarte Dreiecke vs. AABB-Tops entlang der
Original-Lanes, Liste aller Straßen-Instanzen, die als Nicht-Ground
klassifiziert werden. Abnahme: lückenlose Ground-Abdeckung entlang der
Lane nachgewiesen oder jede Lücke einer konkreten Instanz/Regel
zugeordnet; korrigierte Regel als Host-Test **mit echter Fixture**
(schließt zugleich die Fixture-Lücke). Erst danach ist ein gebündelter
Build sinnvoll.

## Risiken

Skookum-VM (größter Engpass, Symbol-Hash ungelöst), Scaleform-
ActionScript-VM, Havok-Physik/NavMesh clean-room, Bink-Decoder
(49 `.bik`, DLL unbrauchbar), Wwise-RTPC/Musik-Semantik,
Streaming-CPU-Last (QCMP/BC-Decode) auf M4, fehlende Fixture-Strategie.

## Referenzen (nur Technik-Referenz, Lizenzen geprüft, kein Code kopiert)

SDmodding (TheoryEngine/SDK/SDK-Playground, docs.sdmodding.win —
Definitive Edition/Windows, archiviert, unklare Lizenz), Gibbed.SleepingDogs.
Präzedenz-Recherche u. a.: N64Recomp, XenonRecomp, PS2Recomp, McSema/
Remill/revng-Literatur, DXVK, Scaleform-GFx-Historie, iOS-JIT/W^X-Quellen.
