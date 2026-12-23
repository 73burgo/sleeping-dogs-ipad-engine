# Milestone 2: Streaming City District

Milestone 2 expands the renderer test scene into an original streamed city
district. It contains no proprietary Sleeping Dogs code or assets.

## Implemented

- C++20 world-streaming foundation:
  - centered 36 m cell coordinates
  - world-position to cell lookup, including negative coordinates
  - radius-two cell set (25 cells)
  - near/medium/far/culled LOD selection by distance
  - unit tests for boundaries, radius, centers, LOD and coordinate hashing
- Swift/Metal streaming runtime:
  - cells load and unload around the camera target
  - each loaded cell owns a Metal vertex buffer
  - LOD changes rebuild only the affected cell
  - HUD reports loaded cells, near/medium/far counts, vertices and draw calls
- Deterministic procedural district generation per cell:
  - roads in both axes that align across cell boundaries
  - sidewalks, lane markings and crosswalks
  - four building quadrants per cell
  - windows, rooftop units, neon signs and awnings
  - street lamps, parked cars, barrels and other props
  - near, medium and far geometry detail levels
- Enterable cafe interior in the central cell:
  - open west/south storefront
  - floor, walls, columns, header signs, awning and ceiling beams
  - counter, display case, shelves, menu board
  - tables, chairs, pendant lights and plants
- Controls:
  - one finger: orbit
  - two-finger drag: move camera target through the district and interior
  - pinch: zoom, including close interior views
  - double-tap: reset
  - triple-tap: next weather state
  - long-press: jump twelve hours between day and night
- Environment:
  - accelerated 120-second day/night cycle
  - interpolated sun/moon direction, light color, ambient, fog and clear color
  - stronger emissive neon at night
  - clear, rain and fog states, changing automatically every 40 seconds or by
    triple-tap
  - 900 animated rain line segments around the camera target
  - weather-dependent fog density and wet specular response
- Version 0.3.0, build 3.

## Acceptance test on iPad

1. Sign and install the unsigned IPA with Feather.
2. Confirm version 0.3.0, build 3 starts in landscape.
3. Confirm the HUD shows 25 loaded cells and a near/medium/far distribution.
4. Move the target with a two-finger drag across several intersections and
   confirm cells stream without a loading screen.
5. Move into the central cafe, pinch closer and orbit inside it.
6. Triple-tap through clear, rain and fog.
7. Long-press to jump between day and night; also observe the automatic cycle.
8. Record FPS, CPU/GPU time, drawable size, render scale, vertices, draw calls
   and LOD counts.

## Known limitations

- Geometry is original and procedural; there is still no glTF or proprietary
  asset loader.
- Cell generation is synchronous on the render thread. Crossing a cell
  boundary or changing several LODs can therefore cause a brief hitch.
- The district is generated from repeating quadrant blocks; it is not yet a
  hand-authored city map.
- Cars and props are static. There is no player character, collision, traffic
  simulation, pedestrian system or interior interaction yet.
- The camera has no collision, so it can pass through walls and furniture.
- Rain is a camera-local line effect without splashes, puddles or audio.
- The shadow map covers the area around the camera target and is rebuilt every
  frame.
