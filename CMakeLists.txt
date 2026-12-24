cmake_minimum_required(VERSION 3.24)

project(SleepingDogsIPadEngine
    VERSION 1.1.0
    DESCRIPTION "Native iPadOS C++ and Metal engine research project"
    LANGUAGES C CXX
)

option(SDIE_BUILD_TESTS "Build platform-independent unit tests" ON)
option(SDIE_BUILD_IPAD_APP "Build the native iPadOS app" OFF)
option(SDIE_BUILD_GROUND_TRUTH "Build offline ground-truth host tool" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

include(cmake/compiler-warnings.cmake)

add_library(sdie_core STATIC
    engine/core/src/AudioPlayback.cpp
    engine/core/src/CampaignIntro.cpp
    engine/core/src/CampaignRuntime.cpp
    engine/core/src/ChunkTree.cpp
    engine/core/src/Collision.cpp
    engine/core/src/CityCatalog.cpp
    engine/core/src/CombatAI.cpp
    engine/core/src/Crowd.cpp
    engine/core/src/DdsDecode.cpp
    engine/core/src/DynamicResolution.cpp
    engine/core/src/EngineInfo.cpp
    engine/core/src/FrameStats.cpp
    engine/core/src/GameDataInventory.cpp
    engine/core/src/GameplayObjects.cpp
    engine/core/src/GfxMovie.cpp
    engine/core/src/GroundClassify.cpp
    engine/core/src/HavokAnim.cpp
    engine/core/src/Localization.cpp
    engine/core/src/Math.cpp
    engine/core/src/PermTemp.cpp
    engine/core/src/Physics.cpp
    engine/core/src/Qcmp.cpp
    engine/core/src/ResourceSignature.cpp
    engine/core/src/RoadNetwork.cpp
    engine/core/src/SceneChunk.cpp
    engine/core/src/Traffic.cpp
    engine/core/src/SkookumGameslice.cpp
    engine/core/src/SkookumRuntime.cpp
    engine/core/src/StoryMissions.cpp
    engine/core/src/VehicleData.cpp
    engine/core/src/VehiclePhysics.cpp
    engine/core/src/WwiseAudio.cpp
    engine/core/src/WwiseHirc.cpp
    engine/core/src/WorldStreaming.cpp
)

target_include_directories(sdie_core
    PUBLIC
        engine/core/include
)

# GfxMovie inflates CFX movies with zlib (system libz on host
# and iOS; no vendored copy).
find_package(ZLIB REQUIRED)
target_link_libraries(sdie_core PUBLIC ZLIB::ZLIB)

target_compile_features(sdie_core PUBLIC cxx_std_20)
set_source_files_properties(engine/core/src/AudioPlayback.cpp PROPERTIES COMPILE_OPTIONS "-Wno-unused-function;-Wno-sign-conversion;-Wno-conversion")
sdie_enable_warnings(sdie_core)

if(SDIE_BUILD_TESTS AND NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
    enable_testing()

    add_executable(sdie_core_tests
        tests/unit/EngineCoreTests.cpp
    )
    target_link_libraries(sdie_core_tests PRIVATE sdie_core)
    sdie_enable_warnings(sdie_core_tests)
    add_test(NAME sdie_core_tests COMMAND sdie_core_tests)

    add_executable(sdie_story_tests tests/unit/StoryMissionsTests.cpp)
    target_link_libraries(sdie_story_tests PRIVATE sdie_core)
    sdie_enable_warnings(sdie_story_tests)
    add_test(NAME sdie_story_tests COMMAND sdie_story_tests)

    add_executable(sdie_skookum_tests tests/unit/SkookumGamesliceTests.cpp)
    target_link_libraries(sdie_skookum_tests PRIVATE sdie_core)
    sdie_enable_warnings(sdie_skookum_tests)
    add_test(NAME sdie_skookum_tests COMMAND sdie_skookum_tests)

    add_executable(sdie_vehicle_tests tests/unit/VehiclePhysicsTests.cpp)
    target_link_libraries(sdie_vehicle_tests PRIVATE sdie_core)
    sdie_enable_warnings(sdie_vehicle_tests)
    add_test(NAME sdie_vehicle_tests COMMAND sdie_vehicle_tests)

    add_executable(sdie_intro_tests tests/unit/CampaignIntroTests.cpp)
    target_link_libraries(sdie_intro_tests PRIVATE sdie_core)
    sdie_enable_warnings(sdie_intro_tests)
    add_test(NAME sdie_intro_tests COMMAND sdie_intro_tests)

    add_executable(sdie_ui_audio_tests tests/unit/UiAudioTests.cpp)
    target_link_libraries(sdie_ui_audio_tests PRIVATE sdie_core)
    sdie_enable_warnings(sdie_ui_audio_tests)
    add_test(NAME sdie_ui_audio_tests COMMAND sdie_ui_audio_tests)

    add_executable(sdie_gameplay_tests tests/unit/GameplayRepairTests.cpp)
    target_link_libraries(sdie_gameplay_tests PRIVATE sdie_core)
    sdie_enable_warnings(sdie_gameplay_tests)
    add_test(NAME sdie_gameplay_tests COMMAND sdie_gameplay_tests)

    add_executable(sdie_world_tests tests/unit/WorldFoundationTests.cpp)
    target_link_libraries(sdie_world_tests PRIVATE sdie_core)
    sdie_enable_warnings(sdie_world_tests)
    add_test(NAME sdie_world_tests COMMAND sdie_world_tests)

    add_executable(sdie_campaign_tests tests/unit/CampaignRuntimeTests.cpp)
    target_link_libraries(sdie_campaign_tests PRIVATE sdie_core)
    sdie_enable_warnings(sdie_campaign_tests)
    add_test(NAME sdie_campaign_tests COMMAND sdie_campaign_tests)

    add_executable(sdie_gameplay_objects_tests
        tests/unit/GameplayObjectsTests.cpp)
    target_link_libraries(sdie_gameplay_objects_tests
        PRIVATE sdie_core)
    sdie_enable_warnings(sdie_gameplay_objects_tests)
    add_test(NAME sdie_gameplay_objects_tests
        COMMAND sdie_gameplay_objects_tests)

    add_executable(sdie_skookum_runtime_tests
        tests/unit/SkookumRuntimeTests.cpp)
    target_link_libraries(sdie_skookum_runtime_tests
        PRIVATE sdie_core)
    sdie_enable_warnings(sdie_skookum_runtime_tests)
    add_test(NAME sdie_skookum_runtime_tests
        COMMAND sdie_skookum_runtime_tests)

    add_executable(sdie_physics_tests tests/unit/PhysicsFoundationTests.cpp)
    target_link_libraries(sdie_physics_tests PRIVATE sdie_core)
    sdie_enable_warnings(sdie_physics_tests)
    add_test(NAME sdie_physics_tests COMMAND sdie_physics_tests)

    add_executable(sdie_traffic_tests tests/unit/TrafficTests.cpp)
    target_link_libraries(sdie_traffic_tests PRIVATE sdie_core)
    sdie_enable_warnings(sdie_traffic_tests)
    add_test(NAME sdie_traffic_tests COMMAND sdie_traffic_tests)

    add_executable(sdie_wwise_tests tests/unit/WwiseAudioTests.cpp)
    target_link_libraries(sdie_wwise_tests PRIVATE sdie_core)
    sdie_enable_warnings(sdie_wwise_tests)
    add_test(NAME sdie_wwise_tests COMMAND sdie_wwise_tests)

    add_executable(sdie_ground_tests tests/unit/GroundClassifyTests.cpp)
    target_link_libraries(sdie_ground_tests PRIVATE sdie_core)
    sdie_enable_warnings(sdie_ground_tests)
    add_test(NAME sdie_ground_tests COMMAND sdie_ground_tests)
endif()

if(SDIE_BUILD_IPAD_APP)
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
        message(FATAL_ERROR "SDIE_BUILD_IPAD_APP requires CMAKE_SYSTEM_NAME=iOS")
    endif()

    enable_language(Swift)
    enable_language(OBJCXX)

    set(SDIE_BUNDLE_IDENTIFIER "com.burhan.sleepingdogsengine" CACHE STRING "iPad app bundle identifier")
    set(SDIE_DEVELOPMENT_TEAM "" CACHE STRING "Apple Developer Team ID")
    set(SDIE_BUILD_NUMBER "38" CACHE STRING "CFBundleVersion")

    add_executable(SleepingDogsIPadEngine MACOSX_BUNDLE
        apps/ipad/SleepingDogsIPadApp.swift
        apps/ipad/AdaptiveTouchHUD.swift
        apps/ipad/ContentView.swift
        apps/ipad/GameAudio.swift
        apps/ipad/GameDataImport.swift
        apps/ipad/PlayableGameView.swift
        apps/ipad/RealTexturePreviewView.swift
        shaders/TestScene.metal
        apps/ipad/Assets.xcassets
    )

    target_link_libraries(SleepingDogsIPadEngine PRIVATE sdie_core)

    set_source_files_properties(shaders/TestScene.metal PROPERTIES
        LANGUAGE METAL
    )

    set_source_files_properties(apps/ipad/Assets.xcassets PROPERTIES
        MACOSX_PACKAGE_LOCATION Resources
    )

    set_target_properties(SleepingDogsIPadEngine PROPERTIES
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/apps/ipad/Info.plist"
        MACOSX_BUNDLE_BUNDLE_NAME "SD Engine"
        MACOSX_BUNDLE_GUI_IDENTIFIER "${SDIE_BUNDLE_IDENTIFIER}"
        MACOSX_BUNDLE_BUNDLE_VERSION "${SDIE_BUILD_NUMBER}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "${SDIE_BUNDLE_IDENTIFIER}"
        XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${SDIE_DEVELOPMENT_TEAM}"
        XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Automatic"
        XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "2"
        XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET "26.0"
        XCODE_ATTRIBUTE_SWIFT_VERSION "5.0"
        XCODE_ATTRIBUTE_ASSETCATALOG_COMPILER_APPICON_NAME "AppIcon"
        XCODE_ATTRIBUTE_CURRENT_PROJECT_VERSION "${SDIE_BUILD_NUMBER}"
        XCODE_ATTRIBUTE_MARKETING_VERSION "${PROJECT_VERSION}"
        XCODE_ATTRIBUTE_ENABLE_PREVIEWS "NO"
        XCODE_ATTRIBUTE_CLANG_ENABLE_OBJC_ARC "YES"
    )

    target_link_libraries(SleepingDogsIPadEngine PRIVATE
        "-framework Metal"
        "-framework MetalKit"
        "-framework SwiftUI"
        "-framework UIKit"
        "-framework GameController"
        "-framework AVFoundation"
    )
endif()

# Offline ground-truth analysis against the user's own local game
# files (path passed at runtime; no proprietary data in the repo).
if(SDIE_BUILD_GROUND_TRUTH AND NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
    add_executable(sdie_ground_truth tools/ground_truth.cpp)
    target_link_libraries(sdie_ground_truth PRIVATE sdie_core)
    sdie_enable_warnings(sdie_ground_truth)
endif()
