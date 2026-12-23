# HKShip.exe — static reverse-engineering report

Date: 23 December 2026

Scope: Burhan's own German Steam `HKShip.exe` was inspected statically only. It was
not executed. Parsers ran through the sandbox wrapper. This report contains
observations and identifiers needed for interoperability work; it does not contain
copied game code or assets.

## File identity

- Size: 16,790,584 bytes
- SHA-256: `30538a344ceeba307ec12fc977ee3f3c8acd8accedab2a985b3e3be9f800cf8d`
- PE timestamp: 2012-11-08 18:42:19 UTC
- Format: PE32, machine `0x14c` (32-bit x86), Windows GUI subsystem
- Image base: `0x00400000`
- Entry point RVA: `0x003f6a30`
- Linker version: 9.0
- Characteristics include relocations stripped; there is no base-relocation
  directory. This is a fixed-base 32-bit Windows executable, not an ARM64 or
  64-bit binary.

This proves that direct static recompilation to iPad would still require replacing
the Windows, Direct3D, input, Steam, Bink and middleware interfaces. Translating
x86 instructions alone would not produce a working iPad game.

## Sections

| Section | Virtual size | Raw size | Purpose inferred from flags/name |
|---|---:|---:|---|
| `.text` | 13,508,298 | 13,508,608 | executable code |
| `.rdata` | 2,727,116 | 2,727,424 | read-only data, imports/exports, strings, RTTI |
| `.data` | 1,413,604 | 476,672 | writable data; virtual size exceeds raw size |
| `.tls` | 89 | 512 | thread-local storage |
| `.crsig` | 4,096 | 4,096 | writable data; exact purpose not established |
| `.version` | 4 | 512 | small read-only data |
| `.rsrc` | 65,768 | 66,048 | Windows resources |

There is also a security directory (5,688 bytes), a TLS directory, a load-config
directory, an export directory, and a debug directory. There is no exception
directory and no delay-import directory.

## Debug and PDB evidence

The debug directory contains one CodeView entry. Its RSDS record names:

`d:\ufg\madscience\project\builds\hk_german\dev\build\Project\int\HK-PC-Ship\HKShip.pdb`

This confirms a German PC ship build and that a PDB existed at build time. The PDB
itself was not supplied and is not embedded in the executable. No function-level
symbol table is present in the PE COFF header.

Other embedded source-path strings identify packages/components including Quark,
AgogCore, Illusion, Render, SimpleXML, SimplePacket, Chatline, Tido, NIS, AI and
vehicles. These are names only; they do not provide source code or complete class
layouts.

## Imports and platform dependencies

Direct DLL imports:

- Graphics/input: `d3d11.dll`, `dxgi.dll`, `D3DCOMPILER_43.dll`,
  `DINPUT8.dll`, `XINPUT1_3.dll`
- Video: `binkw32.dll`
- Platform: `steam_api.dll`
- Windows/system: `KERNEL32.dll`, `USER32.dll`, `GDI32.dll`, `ADVAPI32.dll`,
  `ole32.dll`, `OLEAUT32.dll`, `PSAPI.DLL`, `SHLWAPI.dll`, `WINMM.dll`
- Networking/crypto: `WSOCK32.dll`, `WS2_32.dll`, `IPHLPAPI.DLL`,
  `WININET.dll`, `CRYPT32.dll`

Observed imported entry points include `D3D11CreateDevice`,
`CreateDXGIFactory1`, `D3DReflect`, `DirectInput8Create`, Bink open/frame/pause/
volume functions, and Steam callback registration. Therefore the renderer target
is Direct3D 11 on Windows; a Metal renderer must be independently implemented or
adapted from our existing renderer.

Havok, Wwise, Scaleform GFx and SkookumScript are not separate direct DLL imports
in the import table. Their names and RTTI/strings are embedded in the executable,
which is consistent with static linking or another internal linkage arrangement.
That does not grant reusable iPad runtimes or licences.

## Exports: embedded Wwise surface

The export table contains 210 named exports. The sampled names are overwhelmingly
Wwise `AK::SoundEngine`, `AK::StreamMgr`, `AK::MemoryMgr`, motion/dynamic-sequence
and registered-object functions. This is strong evidence that Wwise code is linked
into the executable and exported for plug-in/tool interaction.

For the port, this identifies the audio boundary to replace: soundbank loading,
event posting, game-object registration, spatial audio, streaming and external
sources. It does not make the original Wwise runtime available for iPadOS.

## Resources

The Windows resource directory contains:

- one cursor resource
- nine icon images plus an icon group
- three 16-byte Steam-related RCDATA entries (`STEAM_GUIDD`,
  `STEAM_MINSTANCE`, `STEAM_SPLIT_GUID`)
- one additional cursor/icon-group style entry

No game texture/model archive was found in the PE resource directory. The useful
game content remains in the external BIG/BIX, PCK, BIK and loose data files.

## BIG/BIX and QCMP evidence

Relevant strings include:

- `Characters.big`, `game.big`, `UI.big`/`ui.big`, `Vehicles.big`,
  `Animation.big`, `Global.big`, `GameHD.big`
- `PATCH1.BIX`, `PATCH2.BIX`
- `%s.bix`, `%s%s.bix`, `%s_override.bix`, `%s\%s_override.bix`
- `BIGFileInventory`, `BIGFileNameLookupInventory`, `BigFileLogic`,
  `OverrideBigFiles`, `IsBigFile`
- log messages for closing/reopening a bigfile
- one QCMP-related string fragment at file offset `0x4d245e`

This confirms BIG/BIX as a first-class resource system with override indexes and a
name-lookup inventory. It does not by itself prove the complete BIX entry layout;
that layout was verified separately against Burhan's real `UI.bix`.

## Resource and hash system evidence

Strings and RTTI identify a chunk/resource system with 32-bit UIDs, resource
inventories, asynchronous loading, bundle tables, loaded-chunk tracking, reference
counts, hot swapping and debug names. Examples include `ResourceFileSystem`,
`StreamResourceLoader`, `ResourceRequest`, `TextureD3DResourceInventory`,
`RigInfoResourceInventory`, `CameraResourceInventory`, and log formats containing
`DataUID`, memory ranges, sizes and 36-character names.

`ERROR: Bad String Hash!` and symbol-related strings show that names are hashed and
validated, but this static pass did not recover the exact hash algorithm or a
complete hash-to-filename table. `BIGFileNameLookupInventory` is the most relevant
next reverse-engineering target for filename resolution.

## Textures, models and materials

Evidence found:

- 145 strings containing `.perm.bin`
- many `Data\UI\*_texturepack.perm.bin` paths
- `TexturePack`, `TexturePackReference`, `LoadTextureQueueNode`
- `Illusion.ModelUser`, `Illusion.ModelUserPlat`
- `SkeletonToModelBoneMap`
- material/raster-state and shader-template strings, including
  `Data\Shaders\%s.template.bin`
- vehicle data such as `Data\Vehicles_New\Global.temp.bin`

This supports the existing direction: BIG entries contain resource chunks, and
texture packs/models are likely represented through `perm.bin`/`temp.bin` resource
payloads rather than loose DDS/model files in every case. The exact internal chunk
headers, texture descriptors, vertex formats, index formats, material bindings and
skeleton layouts are not yet proven.

## Animation, characters and vehicles

RTTI/strings identify animation banks, blend trees, base/dialogue animation
components, skeleton/bone mapping, model-swap animation events, character tasks,
vehicle tasks, AI driving, vehicle collision listeners and ragdoll tasks.

This confirms the gameplay architecture is component/task based. It does not provide
the animation codec, skeleton format, blend-tree data layout or vehicle physics
parameters.

## Havok evidence

Approximately 1,364 strings match Havok-related prefixes (`hkp`, `hka`, `hkai`).
Observed areas include physics shapes/constraints, vehicle input, poses, navigation
meshes, pathfinding, line-of-sight, traversal and `HavokMemorySystem::mainInit`.

Havok therefore covers both physics and AI navigation. An iPad port needs an
independent physics/navigation replacement and converters for collision/navmesh data;
the executable does not provide a reusable Havok iOS library.

## Scaleform GFx and UI evidence

Approximately 366 strings contain `GFx`. Observed systems include
`GFxMovieRoot`, `UIGfxRenderer`, `UIGfxTexture`, `UIScreenManagerBase`, screen
push/pop/switch commands, Flash display objects, fill/line styles, tessellation,
JPEG image loading and external-interface callbacks.

The UI is therefore not a simple bitmap HUD. It is a Scaleform/Flash movie system
with game-specific screen classes. Reimplementation should start with extracted UI
texture packs and a native HUD, then decide how much GFx movie behaviour must be
recreated.

## Bink and audio evidence

`binkw32.dll` is imported directly and movie paths under `Data\Movies\*.bik` are
embedded. Wwise evidence includes `SFX.pck`, `hk_project.pck`,
`Data\Audio\Soundbanksizes.xml`, soundbank load/unload commands, audio emitters,
music states and dialogue banks.

Bink video and Wwise audio both need replacement decoders/runtimes or legally usable
alternatives on iPadOS. The executable confirms the boundaries but does not supply
those runtimes.

## SkookumScript evidence

Strings identify `SkookumMemoryPool`, `SkookumTrack`, `SkookumCondition`,
`Skookum.embedded.props`, script commands and
`Data\Scripts\Class[%x].skoo-bin`.

Missions/gameplay logic therefore cannot be recovered merely by loading models and
textures. Script bytecode/data and the action-tree/task system must be understood or
reimplemented.

## RTTI value

Approximately 4,682 MSVC RTTI class-name strings are present. They expose many
gameplay, AI, UI, vehicle, animation, Havok, CryptoPP and engine class names. This
is useful for mapping systems and prioritizing reimplementation, but RTTI names do
not provide method bodies, field offsets, vtables semantics or source code.

## What is proven

- German 2012 PC ship executable, 32-bit x86 PE32.
- Direct3D 11/DXGI renderer boundary.
- BIG/BIX resource archives with override indexes and name lookup.
- QCMP is present in the binary.
- Resource chunks use UIDs, inventories, async loading and bundle tables.
- Texture packs and model resources use `perm.bin`/`temp.bin` style payloads.
- Havok physics/navigation, Wwise audio, Scaleform GFx UI, Bink video and
  SkookumScript are embedded or directly depended upon.
- A PDB existed for the German build, but it is not embedded.

## What is not proven

- Exact hash algorithm or complete filename table.
- Complete BIG entry payload/chunk format for every resource type.
- Texture descriptor and pixel-format mapping for all texture packs.
- Model vertex/index/material/skeleton layouts.
- Animation codec and blend-tree binary layout.
- Havok collision/navmesh serialization details.
- Wwise bank/event mapping sufficient for playback.
- GFx movie assets and ActionScript behaviour.
- Skookum bytecode semantics.
- Any claim that static recompilation of this x86 executable would run on iPad
  without replacing Windows/Direct3D/middleware interfaces.

## Concrete next reverse-engineering targets

1. Parse all nine real BIX indexes and build a complete archive inventory.
2. Decompress representative entries from `UI.big`, `Global.big`, `Game.big`,
   `Characters.big` and `Vehicles.big`; classify chunk IDs and resource types.
3. Identify the `perm.bin` chunk header and texture-pack descriptor; render one
   authentic UI texture in Metal.
4. Locate and document the string-hash algorithm by correlating known paths,
   BIX hashes and `BIGFileNameLookupInventory` behaviour.
5. Identify model/skeleton chunk types from `Characters.big` and `Vehicles.big`.
6. Only after authentic texture/model loading works, build the third-person
   controller around real character/environment assets.
