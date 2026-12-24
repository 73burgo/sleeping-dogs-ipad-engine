# Static recompilation of HKShip.exe — feasibility assessment

Date: 24 December 2026

Scope: Burhan's own German Steam `HKShip.exe` inspected statically only, never
executed. Parsers/disassembly ran sandboxed. This document contains only our
own measurements and conclusions, no copied game code or assets. Any
recompiled output would be a derivative of proprietary code: it must stay
private, must not enter this public repository, and must not be redistributed.

## Measured facts (this binary)

- PE32, 32-bit x86, Windows GUI, 16,790,584 bytes, image base `0x00400000`,
  relocations stripped, no base-relocation directory, no exception directory,
  no delay imports. Authenticode security directory present (5,688 bytes).
- `.text` 13,508,608 bytes (entropy 6.7 — not packed/encrypted), `.rdata`
  2,727,424, `.data` 476,672 raw / 1,413,604 virtual, `.tls` 89 bytes,
  `.crsig` 4,096 writable, `.rsrc` 66,048.
- Linear-sweep disassembly: 4,770,259 instructions, of which 810,110 are
  `int3` padding, leaving roughly **3.96 million real instructions** and 478
  distinct mnemonics.
- **38,178 distinct direct-call targets** and 43,857 distinct direct-jump
  targets (upper bound on function count; includes thunks and jump-table
  landings). 253,351 direct calls, 93,545 direct jumps.
- **39,738 indirect branches** (34,924 indirect calls, 4,814 indirect jumps);
  about 7,974 go through the import address table, the rest are mostly C++
  virtual calls and function pointers.
- 53,502 references to `fs:0x0` (Win32 SEH chain), ~130 TLS accesses via
  `fs:0x2c`. C++ exceptions/SEH are woven through the code.
- Instruction mix: ~147k SSE instructions in the sampled families
  (`movaps` 79,568, `shufps` 28,049, `mulps` 24,120, `addps` 15,974,
  `movss` 15,921 …) and ~282k x87 instructions (`flds` 62,934, `fstps`
  52,497, `fxch` 19,783 …). Both FP models must be emulated exactly,
  including x87 80-bit intermediates and SSE denormal behaviour.
- Absolute-address-like dwords (byte-aligned scan, heuristic): ~573k in
  `.text`, ~222k in `.rdata`, ~32k in `.data`. The code assumes it lives at
  `0x00400000` with 32-bit pointers everywhere; there are no relocations to
  fix this up.
- Imports: **323 functions from 21 DLLs** — KERNEL32 174, USER32 42,
  WSOCK32 26 (by ordinal), binkw32 17, steam_api 17, ADVAPI32 10, ole32 6,
  WINMM/WS2_32/WININET/CRYPT32 4 each, XINPUT1_3 3 (ordinal), GDI32 3,
  OLEAUT32 2 (ordinal), and exactly 1 each from d3d11, dxgi,
  D3DCOMPILER_43, DINPUT8, PSAPI, SHLWAPI, IPHLPAPI.
- Exports: 210, overwhelmingly Wwise `AK::` functions — Wwise is statically
  linked in, as are Havok (~1,588 `hkp`/`hka`/`hkai` strings), Scaleform GFx
  (~328 strings) and SkookumScript. Middleware is inside the 13.5 MB of
  code, not separable DLLs.
- 112,428 ASCII strings, **4,831 MSVC RTTI type names** (`.?AV`/`.?AU`).
  No PDB embedded (only its build-machine path), no COFF symbols.

## Why the Xbox 360 route does not transfer

XenonRecomp-style recompilation works on Xbox 360 titles because PPC code is
fixed-width, function boundaries and jump tables are recoverable with
heuristics plus per-game config, the OS surface is a known kernel import set,
and a hand-written runtime replaces graphics/audio/input. Even there, the
tool only emits C++; making the game run is a separate, large runtime project
per title.

`HKShip.exe` is harder on every axis:

1. **Variable-length x86** with code/data ambiguity, overlapping
   instructions, jump tables in `.rdata`, and 39,738 indirect branches whose
   targets are only known at runtime (vtables, callbacks, Skookum/GFx/Havok
   dispatch). Static CFG recovery for arbitrary x86 is undecidable in
   general; research lifters (McSema/Remill/rev.ng) need an externally
   recovered CFG and inherit its errors.
2. **No relocations, fixed base, 32-bit pointers** baked into code and data
   (~800k absolute-address-like dwords). A recompiled image must replicate
   the original 4 GB guest address space with a base pointer, exactly like
   XenonRecomp does for PPC — every load/store becomes base+offset, every
   code pointer becomes a dispatch-table lookup.
3. **Win32 + COM + SEH + TLS**: 53.5k SEH references, C++ exceptions across
   recompiled/native boundaries, `fs:` segment state, thread creation,
   critical sections, file/memory APIs (174 KERNEL32 imports). All of this
   needs a Win32 compatibility runtime, not just instruction translation.
4. **Direct3D 11 via COM vtables**: only 1 imported function
   (`D3D11CreateDevice`) hides the entire renderer — every draw call is an
   indirect call through a COM interface vtable. Recompiling the game code
   still leaves a full D3D11→Metal translation layer to write, including
   DXBC shader translation (the archives contain DXBC blobs).
5. **Middleware inside the binary**: Havok physics/AI, Wwise audio,
   Scaleform GFx UI and SkookumScript would be recompiled along with the
   game — which is the only way to get their exact behaviour, but also means
   their data formats, threading and platform calls all have to work inside
   the guest runtime. There is no separable boundary to swap in a native
   replacement without reverse-engineering each interface anyway.
6. **Scale**: ~3.96M instructions lift to an estimated 40–80M lines of
   generated C++ (XenonRecomp style) or a comparably huge LLVM module.
   Compile times of hours, a binary of hundreds of MB, and debugging without
   symbols across ~38k functions. Every crash is an unnamed guest address.
7. **iPadOS constraints**: the output must be AOT-compiled and signed before
   install (no JIT for normal/sideloaded apps without debugger tricks), so
   recompilation happens on the build machine, and the derivative binary
   cannot be published in this repo or shared.

## What is realistically translatable

- **Pure leaf functions** (no IO, no globals beyond tables): hash functions,
  QCMP decompression, math/animation sampling, string/table lookups. These
  can be lifted or — usually faster — identified and reimplemented
  clean-room, then validated against real asset data. QCMP already went
  this route and works.
- **Data tables and constants** in `.rdata`: tuning values, name/hash
  tables, shader-template metadata. Extractable as facts for the native
  engine.
- **System identification** via RTTI/vtables: 4,831 class names map the
  architecture (tasks, components, inventories) and tell us what to
  reimplement first. This is the highest-value use of the exe today.

## Interfaces that would have to be replaced in a full recomp

| Surface | Size | Replacement |
|---|---|---|
| KERNEL32/USER32/GDI32/ADVAPI32/ole32… | ~240 imports | Win32 shim: threads, sync, files, memory, window, registry, timing |
| D3D11/DXGI/D3DCompiler | 3 imports, whole renderer behind COM vtables | D3D11→Metal layer + DXBC→MSL shader translation |
| DINPUT8/XINPUT1_3 | 4 imports | Touch + controller mapping |
| binkw32 | 17 imports | Bink decoder replacement (49 `.bik` files) |
| steam_api | 17 imports | Stub/no-op + save handling |
| WSOCK32/WS2_32/WININET/CRYPT32/IPHLPAPI | 39 imports | Stub (single-player) |
| Wwise (linked in, 210 exports) | whole audio engine | Either recompiled inside guest, or native event/bank player |
| Havok (linked in) | physics + AI nav | Either recompiled inside guest, or native physics/navmesh |
| Scaleform GFx (linked in) | whole UI | Either recompiled inside guest, or native HUD/screens |
| SkookumScript (linked in) | mission/gameplay logic | Either recompiled inside guest, or script VM reimplementation |

## Hybrid plan (recommended)

Native Metal engine (current path) for rendering, input, audio playback and
UI; use the exe as a **specification oracle**, not as shipped code:

1. Offline function/vtable/RTTI map (private): name subsystems, find the
   string-hash function and validate it against known archive names, locate
   chunk-type handlers per resource type.
2. Reimplement subsystems clean-room in dependency order, validated against
   Burhan's real archives: resource loading (done: BIG/BIX/QCMP/Perm-Temp),
   character/animation, collision/navmesh data, Skookum script data,
   Wwise bank/event mapping, GFx screen data.
3. Optional proof-of-concept lift of one pure function (e.g. the hash) to
   AOT ARM64 with a guest-memory dispatch harness, benchmarked against the
   native version — only to keep the recomp option measured, not assumed.

## Verdict

Full static recompilation of `HKShip.exe` is not a shortcut: it is a
multi-month runtime project (guest memory model, Win32 shim, D3D11→Metal,
SEH/TLS, dispatch for 39,738 indirect branches) on top of lifting ~3.96M
instructions, with a derivative binary that cannot be published. The hybrid
above reaches a playable game sooner and keeps every build shippable.
Revisit full recomp only if a subsystem (e.g. Skookum semantics) proves
impossible to reimplement from data alone.
