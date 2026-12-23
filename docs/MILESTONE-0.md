# Milestone 0

## Implemented

- Repository and module structure
- C++20 core library
- Engine identity C bridge for Swift
- Rolling frame-time statistics with average FPS, worst frame and 1% low FPS
- Unit tests for the C++ core
- SwiftUI iPad app shell in landscape orientation
- Native Metal test scene with a rotating colored triangle
- On-screen engine version, build number, GPU name, FPS, frame time and drawable size
- CMake/Xcode generation for iPadOS ARM64
- Unsigned iOS simulator CI workflow
- Manual signed TestFlight CI workflow

## Not yet verified

The code was prepared without a local Mac. The first external macOS CI run must verify:

- Xcode project generation
- Swift and Objective-C++ compilation
- Metal shader compilation
- Asset catalog compilation
- Simulator launch
- Code signing and provisioning
- TestFlight upload
- Runtime behavior on the physical iPad Air M4

## Acceptance test on iPad

1. Install the TestFlight build.
2. Launch the app in landscape orientation.
3. Confirm that the rotating triangle is visible.
4. Confirm that engine version, build number and GPU name are shown.
5. Confirm that FPS and frame time update.
6. Rotate between both landscape orientations and confirm that the scene remains correctly proportioned.
7. Leave the app running for five minutes and record FPS, frame time and device temperature behavior.
