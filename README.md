# Sleeping Dogs iPadOS Engine

Native iPadOS engine research project for iPad Air M4.

Milestone 2 provides:

- A C++20 engine core with math, frame statistics, dynamic resolution and
  world-streaming cell/LOD logic
- A SwiftUI iPad app shell
- A native Metal renderer with directional shadows and materials
- A streamed original city district made of 36 m cells in a radius of two
  cells, with near/medium/far levels of detail
- A two-axis road grid, deterministic buildings, neon signs, lamps, cars and
  props generated per cell
- An enterable open cafe interior in the central cell
- Touch orbit, two-finger target movement and pinch zoom
- Accelerated day/night cycle plus clear, rain and fog weather states
- CPU/GPU, streaming, LOD, draw-call, time and weather performance HUD
- CMake/Xcode project generation
- GitHub Actions workflow for an unsigned device IPA and simulator app

This repository contains no proprietary Sleeping Dogs code or assets. It is an independent engine project and does not claim to be a complete port of the commercial game.

## Local core test

The platform-independent C++ core can be tested on Linux, macOS or Windows:

```bash
cmake -S . -B build/host -DSDIE_BUILD_IPAD_APP=OFF -DSDIE_BUILD_TESTS=ON
cmake --build build/host
ctest --test-dir build/host --output-on-failure
```

## iPad simulator build on macOS

Generate the app icon first:

```bash
python3 tools/generate_app_icon.py
```

Then configure and build:

```bash
cmake -S . -B build/ios-simulator -G Xcode \
  -DCMAKE_SYSTEM_NAME=iOS \
  -DCMAKE_OSX_SYSROOT=iphonesimulator \
  -DCMAKE_OSX_ARCHITECTURES=arm64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=26.0 \
  -DSDIE_BUILD_IPAD_APP=ON

cmake --build build/ios-simulator --config Debug -- \
  -sdk iphonesimulator CODE_SIGNING_ALLOWED=NO
```

## Unsigned IPA

The `iOS Build` workflow builds an unsigned ARM64 device app and uploads
`SleepingDogsIPadEngine-unsigned.ipa` as a GitHub Actions artifact. The IPA is
intended to be signed and installed by the device owner with a tool such as
Feather. No Apple Developer Program membership or signing secrets are stored in
this repository.
