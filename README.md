# Sleeping Dogs iPadOS Engine

Native iPadOS engine research project for iPad Air M4.

Milestone 0 provides:

- A C++20 engine core library
- A SwiftUI iPad app shell
- A native Metal test scene
- Frame-time statistics from the C++ core
- CMake/Xcode project generation
- GitHub Actions workflows for an unsigned simulator build and a signed TestFlight build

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

## TestFlight

The signed workflow is manual (`workflow_dispatch`) and requires an Apple Developer Program membership plus these GitHub Actions secrets:

- `APPLE_TEAM_ID`
- `APP_STORE_CONNECT_KEY_ID`
- `APP_STORE_CONNECT_ISSUER_ID`
- `APP_STORE_CONNECT_PRIVATE_KEY`

The private key is the complete contents of the App Store Connect `.p8` file. Never commit it to the repository.
