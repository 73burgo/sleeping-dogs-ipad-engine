# City density 2.3 — why 2.2 looked empty, and the fix

Verified offline on the user's real `Game.big` (970 scenes,
346,882 instances; catalog + district renders from the shipped
C++ decoders). Preview: `city-density-2.3-preview.png`
(Night Market / Central / Ferry Terminal / Aberdeen).

## Root causes (measured, not guessed)

1. **Planner starvation.** 2.2 caps (10 active scenes / 14,000
   instances, largest-scene tie-break, bbox distance 0 for ~200
   overlapping scenes) culled the actual Night Market detail
   scene `NP_NIGHTMARKET_04` (entry 1496, 2,508 instances) at
   its own spawn.
2. **Geo-first budget.** Static budget 480k indices sorted
   geo-first: simulation at the Night Market spawn kept 259
   instances, **all merged geo, zero detail** (160k tris) —
   stalls/signs/props never got budget. That is the "only
   lines / grey areas" picture.
3. **Variant duplication.** `__NIGHT`/`__FESTIVAL` scenes are
   alternate placement sets of the same cell. At the Night
   Market they took 12 of 28 active-scene slots and 14,674
   instances, double-placing props and starving real cells.
4. **Fog + stage slab.** Fog density 0.006 (later 0.0032)
   fogged 49–72% at 210 m; the 320 m stage floor at
   groundY-0.3 was the empty grey surface whenever a geo cell
   had not streamed in.
5. **Texture cap.** 160 textures/entry dropped cross-entry
   diffuse maps behind same-entry materials; districts need
   419–563 unique diffuse textures in the streamed ring.

## Layer model (from the real data)

- Merged geo (`w2=15`, `CELL_xxx` + `DIFFUSE_CELL` atlas) is
  the far-LOD city shell — but road/building geo is also the
  actual ground, so geo cannot simply be dropped near.
- Detail scenes are props/signs/stalls/facades overlaying it.
- `__NIGHT`/`__FESTIVAL` are swap-in variants, not additive.

## Policy now

- Planner: 28 scenes / 70k instances, load 340 m, prefetch
  470 m, resident 280 entries, 44 loads/plan; variant scenes
  with an existing base never activate or prefetch
  (`CityCatalog.cpp`, host-tested; Swift rebuild filters too).
- Renderer: instanced batches grouped by submesh with sector
  frustum culling, exact-placement dedupe, distance rings
  (full ≤60 m, diag filters to 340 m), merged-cell shell only
  beyond 110 m centre distance.
- Fog 0.0016 day / 0.0024 night, anisotropy 8, stage floor
  140 m dark at groundY-0.55 (streaming-hole plug only),
  384 textures/entry.

## Numbers (offline, same policy, 1.70M tri ring budget)

| District | Instances | Tris | Textures | Textured |
|---|---|---|---|---|
| Night Market | 6,708 | 1.70M | 555 | 99.99% |
| Central | 6,796 | 1.70M | 562 | 99.96% |
| Ferry Terminal | 7,088 | 1.70M | 525 | 99.99% |
| Aberdeen | 7,987 | 1.70M | 419 | 99.96% |

Ring split example Night Market (inst/tris): near
2,941/646k, mid 2,804/663k, far 622/255k, skyline 341/136k.

Honest limits: offline software rasterizer (per-triangle mip)
understates ground texture detail vs Metal aniso-8; Night
Market/Central ground still shows flat atlas patches in the
preview. FPS and the merged-cell rule need the device test.
SDmodding/TheoryEngine/SDK were reference only (DE vs 2012,
no clear licence); nothing was copied — every number above
comes from the user's own 2012 files.
