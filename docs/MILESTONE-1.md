# Milestone 1: Metal Renderer

Milestone 1 replaces the single test triangle with an original neon-street
renderer test scene. It contains no proprietary Sleeping Dogs code or assets.

## Implemented

- C++20 vector/matrix math with perspective, orthographic and look-at cameras
- C++ dynamic-resolution controller with unit tests
- Native Metal scene rendering with a shared vertex buffer
- Directional lighting, ambient light, specular highlights and fog
- 2048 × 2048 directional shadow map with 3 × 3 PCF sampling
- Original procedural street scene with buildings, lit windows, neon signs,
  street lamps, cars, road markings and props
- Material parameters for roughness, metalness and emissive strength
- Touch orbit camera, pinch zoom and double-tap reset
- Automatic camera orbit after four seconds without interaction
- Dynamic render scale between 55% and 100%
- Performance HUD with FPS, frame time, CPU encode time, GPU time, drawable
  size, render scale and vertex count
- Unsigned ARM64 IPA and simulator app from GitHub Actions

## Acceptance test on iPad

1. Download the unsigned IPA artifact, sign it in Feather and install it.
2. Confirm that version 0.2.0, build 2 starts in landscape.
3. Confirm that the neon street, buildings, cars, lighting and shadows render.
4. Drag to orbit, pinch to zoom and double-tap to reset the camera.
5. Record FPS, frame time, CPU time, GPU time, drawable size and render scale.

## Known limitations

- The scene is an original renderer test scene, not Sleeping Dogs content.
- Geometry is procedural; a glTF asset loader is not part of this milestone.
- The shadow map is rebuilt every frame to keep the renderer path measurable.
- Dynamic resolution changes the drawable size; it does not yet use temporal
  upscaling.
