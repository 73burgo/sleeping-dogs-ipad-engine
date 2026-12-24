import GameController
import Metal
import MetalKit
import SwiftUI
import simd

// Havok animation bridge (engine/core/src/HavokAnim.cpp, 1.7.0).
@_silgen_name("sdie_skeleton_bone_names")
private func sdieSkeletonBoneNames(
    _ chunk: UnsafePointer<UInt8>?, _ chunkSize: Int,
    _ buffer: UnsafeMutablePointer<CChar>?, _ bufferCapacity: Int) -> Int32

@_silgen_name("sdie_sample_skin_matrices")
private func sdieSampleSkinMatrices(
    _ skeletonChunk: UnsafePointer<UInt8>?, _ skeletonChunkSize: Int,
    _ clipA: UnsafePointer<UInt8>?, _ clipASize: Int,
    _ timeA: Float, _ loopA: Int32,
    _ clipB: UnsafePointer<UInt8>?, _ clipBSize: Int,
    _ timeB: Float, _ loopB: Int32, _ weightB: Float,
    _ outMatrices: UnsafeMutablePointer<Float>?, _ maxBones: Int,
    _ outRootDuration: UnsafeMutablePointer<Float>?) -> Int32

// Combat AI bridge (engine/core/src/CombatAI.cpp, 2.1.0).
@_silgen_name("sdie_combat_step")
private func sdieCombatStep(
    _ stateIn: UnsafePointer<Float>?, _ dt: Float, _ distance: Float,
    _ aggro: Int32, _ attackSlotFree: Int32, _ playerHitDamage: Float,
    _ countered: Int32, _ stateOut: UnsafeMutablePointer<Float>?)
@_silgen_name("sdie_combo_damage")
private func sdieComboDamage(_ comboIndex: Int32) -> Float

// Footstep cadence bridge (engine/core/src/AudioPlayback.cpp, 2.5.0).
@_silgen_name("sdie_footstep_update")
private func sdieFootstepUpdate(
    _ accumulated: UnsafeMutablePointer<Float>?, _ distanceDelta: Float,
    _ speed: Float, _ grounded: Int32, _ driving: Int32) -> Int32

// Localization bridge (engine/core/src/Localization.cpp, 2.1.0).
@_silgen_name("sdie_loc_load")
private func sdieLocLoad(_ chunk: UnsafePointer<UInt8>?,
                         _ size: Int) -> Int32
@_silgen_name("sdie_loc_lookup")
private func sdieLocLookup(_ key: UInt32,
                           _ buffer: UnsafeMutablePointer<CChar>?,
                           _ capacity: Int32) -> Int32

// RoadNetwork bridge (engine/core/src/RoadNetwork.cpp, 2.1.0).
@_silgen_name("sdie_road_load")
private func sdieRoadLoad(_ chunk: UnsafePointer<UInt8>?,
                          _ size: Int) -> Int32
@_silgen_name("sdie_road_sample")
private func sdieRoadSample(_ laneId: Int32, _ distance: Float,
                            _ out: UnsafeMutablePointer<Float>?) -> Int32
@_silgen_name("sdie_road_nearest")
private func sdieRoadNearest(_ x: Float, _ y: Float,
                             _ maxDist: Float, _ seed: Int32) -> Int32
// FINAL RESET: original topology + pedestrian-lane class.
@_silgen_name("sdie_road_nearest_ex")
private func sdieRoadNearestEx(_ x: Float, _ y: Float,
                               _ maxDist: Float, _ seed: Int32,
                               _ pedestrianOnly: Int32,
                               _ out: UnsafeMutablePointer<Float>?)
    -> Int32
@_silgen_name("sdie_road_pick_successor")
private func sdieRoadPickSuccessor(_ laneId: Int32, _ seed: Int32,
                                   _ pedestrianOnly: Int32) -> Int32
@_silgen_name("sdie_road_lanes_near")
private func sdieRoadLanesNear(_ x: Float, _ y: Float,
                               _ radius: Float,
                               _ pedestrianOnly: Int32,
                               _ out: UnsafeMutablePointer<Int32>?,
                               _ maxOut: Int32) -> Int32
@_silgen_name("sdie_road_lane_info")
private func sdieRoadLaneInfo(_ laneId: Int32,
                              _ out: UnsafeMutablePointer<Float>?)
    -> Int32

// Vehicle physics bridge (engine/core/src/VehiclePhysics.cpp, 2.4.0;
// per-class handling table decoded from Global.big, 2.5.0).
@_silgen_name("sdie_vehicle_step")
private func sdieVehicleStep(
    _ state: UnsafeMutablePointer<Float>?, _ dt: Float,
    _ throttle: Float, _ steer: Float, _ handbrake: Int32,
    _ boost: Int32, _ out: UnsafeMutablePointer<Float>?)
@_silgen_name("sdie_vehicle_collide")
private func sdieVehicleCollide(
    _ state: UnsafeMutablePointer<Float>?, _ intendedX: Float,
    _ intendedZ: Float, _ actualX: Float, _ actualZ: Float,
    _ dt: Float) -> Float
@_silgen_name("sdie_vehicle_step_class")
private func sdieVehicleStepClass(
    _ state: UnsafeMutablePointer<Float>?, _ dt: Float,
    _ throttle: Float, _ steer: Float, _ handbrake: Int32,
    _ boost: Int32, _ vehicleClass: Int32,
    _ out: UnsafeMutablePointer<Float>?)
@_silgen_name("sdie_vehicle_collide_class")
private func sdieVehicleCollideClass(
    _ state: UnsafeMutablePointer<Float>?, _ intendedX: Float,
    _ intendedZ: Float, _ actualX: Float, _ actualZ: Float,
    _ dt: Float, _ vehicleClass: Int32) -> Float
@_silgen_name("sdie_vehicle_class_for_name")
private func sdieVehicleClassForName(
    _ name: UnsafePointer<CChar>?) -> Int32

// Crowd bridge (engine/core/src/Crowd.cpp, 2.4.0 logic, 2.5.0
// Swift rendering): TrueCrowd-style ambient pedestrians over
// walk segments derived below from the road lanes / market
// corridor. Segment kinds: 0 sidewalk, 1 road edge, 2 market,
// 3 crossing. Threat kinds: 0 combat, 1 vehicle, 2 gunshot,
// 3 bump. Ped state: 0 walk, 1 idle, 2 flee, 3 rejoin.
@_silgen_name("sdie_crowd_reset")
private func sdieCrowdReset(_ seed: UInt32, _ maxPeds: Int32)
@_silgen_name("sdie_crowd_configure")
private func sdieCrowdConfigure(_ densityPer100m: Float,
                                _ marketDensityBoost: Float,
                                _ minSpawnDistance: Float)
@_silgen_name("sdie_crowd_begin_segments")
private func sdieCrowdBeginSegments()
@_silgen_name("sdie_crowd_add_segment")
private func sdieCrowdAddSegment(
    _ ax: Float, _ ay: Float, _ bx: Float, _ by: Float,
    _ z: Float, _ width: Float, _ kind: Int32) -> Int32
@_silgen_name("sdie_crowd_add_segment_directed")
private func sdieCrowdAddSegmentDirected(
    _ ax: Float, _ ay: Float, _ bx: Float, _ by: Float,
    _ z: Float, _ width: Float, _ kind: Int32) -> Int32
@_silgen_name("sdie_crowd_step")
private func sdieCrowdStep(
    _ dt: Float, _ playerX: Float, _ playerY: Float,
    _ playerZ: Float, _ playerVx: Float, _ playerVy: Float,
    _ threats: UnsafePointer<Float>?, _ threatCount: Int32) -> Int32
@_silgen_name("sdie_crowd_get")
private func sdieCrowdGet(_ index: Int32,
                          _ out: UnsafeMutablePointer<Float>?) -> Int32
@_silgen_name("sdie_crowd_set_body_entry")
private func sdieCrowdSetBodyEntry(_ setIndex: Int32) -> Int32
@_silgen_name("sdie_crowd_set_head_entry")
private func sdieCrowdSetHeadEntry(_ setIndex: Int32) -> Int32
@_silgen_name("sdie_crowd_set_female")
private func sdieCrowdSetFemale(_ setIndex: Int32) -> Int32

// City streaming planner bridge (engine/core/src/WorldStreaming.cpp, 1.8.0).
@_silgen_name("sdie_plan_scene_streaming")
private func sdiePlanSceneStreaming(
    _ bboxes: UnsafePointer<Float>?, _ instanceCounts: UnsafePointer<Int32>?,
    _ wasActive: UnsafePointer<UInt8>?, _ sceneCount: Int32,
    _ playerX: Float, _ playerY: Float,
    _ outLod: UnsafeMutablePointer<UInt8>?) -> Int32

// Entry streaming planner bridge (engine/core/src/CityCatalog.cpp, 1.9.0).
@_silgen_name("sdie_plan_entry_streaming")
private func sdiePlanEntryStreaming(
    _ sceneEntries: UnsafePointer<Int32>?,
    _ sceneBBoxes: UnsafePointer<Float>?,
    _ sceneInstanceCounts: UnsafePointer<Int32>?,
    _ refOffsets: UnsafePointer<Int32>?,
    _ refModelIds: UnsafePointer<UInt32>?,
    _ sceneCount: Int32,
    _ meshIds: UnsafePointer<UInt32>?,
    _ meshEntries: UnsafePointer<Int32>?,
    _ meshIdCount: Int32,
    _ wasActive: UnsafePointer<UInt8>?,
    _ sceneIsVariant: UnsafePointer<UInt8>?,
    _ residentEntries: UnsafePointer<Int32>?,
    _ residentCount: Int32,
    _ playerX: Float, _ playerY: Float,
    _ lodOut: UnsafeMutablePointer<UInt8>?,
    _ loadOut: UnsafeMutablePointer<Int32>?,
    _ loadCount: UnsafeMutablePointer<Int32>?,
    _ unloadOut: UnsafeMutablePointer<Int32>?,
    _ unloadCount: UnsafeMutablePointer<Int32>?) -> Int32

/// Shared touch/controller input and HUD state for the playable test zone.
final class PlayableInputModel: ObservableObject {
    @Published var joystick = CGVector.zero
    @Published var isRunning = false
    @Published var jumpPressed = false
    @Published var interactPressed = false
    @Published var punchPressed = false
    @Published var blockPressed = false
    @Published var dodgePressed = false
    /// Free-look offset (2.2.0, freed while moving in 2.3.0):
    /// drag orbits a full 360 degrees around Wei and pitches
    /// up/down at any time - standing, running, driving. It
    /// stays where the player leaves it; only after 8 s without
    /// touching the camera does it ease back behind Wei while
    /// moving, and never while standing still.
    @Published var cameraLookYaw: Float = 0
    @Published var cameraLookPitch: Float = 0
    @Published var cameraLookActive = false
    @Published var isNight = true
    @Published var npcPositions: [SIMD3<Float>] = []
    @Published var carPosition = SIMD3<Float>(-2.5, 0, -30)
    @Published var targetPosition = SIMD3<Float>(8, 0, -18)
    @Published var hitFlash = false
    @Published var cameraYaw: Float = 0.12
    @Published var cameraPitch: Float = 0.17
    @Published var cameraDistance: Float = 4.3
    @Published var framesPerSecond: Double = 0
    @Published var renderScale: Double = 1
    /// Honest frame times (FINAL RESET): average/worst frame
    /// time in ms and 1% low FPS over the last 240 frames.
    /// Average FPS alone hides hitches; these are what a
    /// "60 FPS" claim has to be judged by.
    @Published var frameTimeMilliseconds: Double = 0
    @Published var worstFrameTimeMilliseconds: Double = 0
    @Published var onePercentLowFramesPerSecond: Double = 0
    /// Map / HUD editor / dev menu / main menu open: gameplay
    /// update is paused (the world must not run on behind a
    /// full-screen overlay), rendering continues.
    @Published var isOverlayPaused = false
    @Published var playerPosition = SIMD3<Float>(0, 0, 12)
    @Published var infoText = "Hong Kong bei Nacht. Erkunde die Stadt, Wei."
    @Published var nearbyText = ""
    @Published var missionText = "Erreiche den Marktstand"
    @Published var money = 0
    @Published var playerHealth: Float = 100
    @Published var enemyHealthText = ""
    @Published var counterPrompt = false
    @Published var storyPressed = false
    /// Adaptive HUD (2.7): FIRE held = real combo chain keeps
    /// striking; Ziel = lock-on aim stance (aiming layout).
    /// Vehicle hold buttons override stick throttle.
    @Published var firePressed = false
    @Published var isAiming = false
    @Published var acceleratePressed = false
    @Published var brakePressed = false
    @Published var handbrakePressed = false
    @Published var subtitleText = ""
    @Published var isDriving = false
    @Published var sceneMeshNames = ""
    /// Incremented by the Stadt button; coordinator teleports to the
    /// next district spawn and restreams the city around it (1.8.0).
    @Published var districtRequest = 0
    @Published var districtName = "Night Market"
    /// Player position in original game coordinates (x, y ground).
    @Published var playerGamePosition = SIMD2<Float>(1039, -240)
    /// Pause menu open (2.3 UI): coordinator skips update(),
    /// the frozen frame stays visible behind the menu.
    @Published var isPaused = false
    /// Face meter 0...1 (right minimap arc, original HUD):
    /// fills on KOs and completed missions.
    @Published var faceProgress: Float = 0.25
}

/// Playable third-person test zone rendered with native Metal. Buildings,
/// ground, signs and props use real textures extracted from the user's
/// Sleeping Dogs archives when available; the player is a clearly
/// stylized capsule figure, not an original model.
struct PlayableGameView: UIViewRepresentable {
    let textures: [RealTexturePreview]
    var meshes: [RealMesh] = []
    var scenes: [SceneData] = []
    var skeletonChunk: Data? = nil
    var femaleSkeletonChunk: Data? = nil
    var animationChunks: [String: Data] = [:]
    var roadChunk: Data? = nil
    var localizedChunks: [String: Data] = [:]
    var catalog = CityCatalogData()
    var cityStreamer: ((Int, Set<UInt32>?) -> StreamedCityEntry?)?
    let input: PlayableInputModel

    func makeCoordinator() -> Coordinator { Coordinator(input: input) }

    func makeUIView(context: Context) -> MTKView {
        let view = MTKView()
        view.device = context.coordinator.device
        view.delegate = context.coordinator
        view.colorPixelFormat = .bgra8Unorm
        view.depthStencilPixelFormat = .depth32Float
        view.clearColor = MTLClearColor(red: 0.05, green: 0.07, blue: 0.14, alpha: 1)
        view.preferredFramesPerSecond = 60
        view.sampleCount = 2 // MSAA (2.1.0 perf: 4x cost 23 fps)
        view.isPaused = false
        view.enableSetNeedsDisplay = false
        context.coordinator.setTextures(textures)
        context.coordinator.setMeshes(meshes)
        context.coordinator.setScenes(scenes)
        context.coordinator.setAnimation(skeleton: skeletonChunk,
                                         femaleSkeleton: femaleSkeletonChunk,
                                         clips: animationChunks)
        context.coordinator.setCatalog(catalog, streamer: cityStreamer)
        context.coordinator.setRoadNetwork(roadChunk)
        context.coordinator.setLocalization(localizedChunks)
        return view
    }

    func updateUIView(_ uiView: MTKView, context: Context) {
        context.coordinator.setTextures(textures)
        context.coordinator.setMeshes(meshes)
        context.coordinator.setScenes(scenes)
        context.coordinator.setAnimation(skeleton: skeletonChunk,
                                         femaleSkeleton: femaleSkeletonChunk,
                                         clips: animationChunks)
        context.coordinator.setCatalog(catalog, streamer: cityStreamer)
        context.coordinator.setRoadNetwork(roadChunk)
        context.coordinator.setLocalization(localizedChunks)
    }

    final class Coordinator: NSObject, MTKViewDelegate {
        let device = MTLCreateSystemDefaultDevice()
        private let input: PlayableInputModel
        private var queue: MTLCommandQueue?
        private var pipeline: MTLRenderPipelineState?
        private var depthState: MTLDepthStencilState?
        private var metalTextures: [MTLTexture] = []
        private var textureNames: [String] = []
        private var textureScores: [Int] = []
        /// Resource id per texture slot (0 = procedural/empty).
        /// A mesh may only use a slot whose id equals its
        /// diffuseTextureId; index-only trust put procedural
        /// brick (red) / foreign textures on NPCs when the
        /// initial pool and streamed slots shifted indices.
        private var textureResourceIds: [UInt32] = []
        private var proceduralIndices: [String: Int] = [:]
        private var textureKey = ""
        private var realMeshes: [RealMesh] = []
        private var meshKey = ""
        // Night Market scene slice (1.6.0): original placement from
        // scene chunk 0x7480E00B, rendered as static batches.
        private var scene: SceneData?
        private var geoScene: SceneData?
        // City streaming (1.8.0): every extracted scene cell, the
        // planner's LOD per cell (0 near, 1 medium, 2 far, 3 culled)
        // and the player game position at the last plan.
        private var allScenes: [SceneData] = []
        private var sceneLod: [UInt8] = []
        // Seamless city streaming (1.9.0): full catalog, resident
        // Game.big entries decoded on demand, evicted when far.
        private var catalog = CityCatalogData()
        private var catalogKey = ""
        private var cityStreamer: ((Int, Set<UInt32>?) -> StreamedCityEntry?)?
        private var catalogLod: [UInt8] = []
        private var catalogSceneEntries: [Int32] = []
        private var catalogBBoxes: [Float] = []
        private var catalogCounts: [Int32] = []
        private var catalogRefOffsets: [Int32] = []
        private var catalogRefIds: [UInt32] = []
        private var catalogMeshIds: [UInt32] = []
        private var catalogMeshEntries: [Int32] = []
        /// __NIGHT/__FESTIVAL scenes whose base scene exists in
        /// the catalog. Names do not cross the C bridge, so the
        /// flag is computed here; without it the entry planner
        /// activated variants (double-placed props, starved
        /// real cells) even though the C++ name logic was right.
        private var catalogVariantFlags: [UInt8] = []
        /// Entries whose textures could not enter the pool
        /// (full/LRU-blocked). Their attempted-wanted mark is
        /// cleared when a slot frees, so the diffuse streams in
        /// later instead of staying a grey slab forever.
        private var entriesWithMissingTextures = Set<Int>()
        /// Approximate GPU bytes per texture slot + streamed
        /// total, for a byte budget next to the slot-count cap
        /// (1600 large BC3 textures would be >1 GB).
        private var textureSlotBytes: [Int] = []
        private var streamedTextureBytes = 0
        /// Player game position at the last static rebuild.
        /// Collision triangles/placed reach are centred on it;
        /// walking far inside one active set must rebuild even
        /// when no LOD tier changed.
        private var lastStaticRebuildGamePos =
            SIMD2<Float>(1e9, 1e9)
        private var residentEntries = Set<Int>()
        private var pendingEntries = Set<Int>()
        /// Mesh ids already requested per resident entry. An
        /// entry first loaded for one cell must load again when
        /// a neighbouring cell needs more of its meshes;
        /// residency alone used to make those meshes missing
        /// forever (streaming holes in the ground/geo).
        private var attemptedWantedByEntry: [Int: Set<UInt32>] = [:]
        private var failedEntryUntil: [Int: Float] = [:]
        private var meshEntryByIdUInt: [UInt32: Int] = [:]
        private var residentMeshKeys = Set<String>()
        private var lastStaticRebuildAt: Float = -10
        private var streamDrainScheduled = false
        private let streamQueue = DispatchQueue(
            label: "sdie.city-streaming", qos: .utility)
        private var textureSlotByResourceId: [UInt32: Int] = [:]
        private var streamedTextureSlots: [Int: (resourceId: UInt32, entryIndex: Int)] = [:]
        private var freeTextureSlots: [Int] = []
        // LRU texture pool (Teil A): last frame each slot was
        // actually bound in draw(). The old pool was first-come:
        // once 1100 slots filled, every later streamed texture
        // was silently dropped and its meshes kept the grey/
        // beige fallback forever (Burhan's empty floors). Now
        // the least-recently-drawn streamed slot is recycled;
        // its meshes lose textureIndex (never a stale slot
        // pointing at a foreign texture) and its entry is
        // re-queued so the texture streams back in on return.
        private var textureLastUsedFrame: [Int] = []
        private var textureFrameCounter = 0
        private func touchTextureSlot(_ slot: Int) {
            if slot >= 0, slot < textureLastUsedFrame.count {
                textureLastUsedFrame[slot] = textureFrameCounter
            }
        }
        private var groundY: Float = 0
        // Spawn clearance (FINAL RESET): district spawns were
        // verified for density, not clearance - Night Market
        // spawn sits inside a market-stall AABB, Ferry Terminal
        // inside bench/palm/bush AABBs (offline instance audit).
        private var spawnValidationPending = true
        private var spawnAnchor = SIMD3<Float>(0, 0, 0)
        private var lastPlanGamePos = SIMD2<Float>(1e9, 1e9)
        private var lastStreamRetryAt: Float = -10
        private var lastDistrictRequest = 0
        private var districtIndex = 0
        /// District spawns in game coordinates (x, y ground, z up),
        /// verified offline against instance density/ground height.
        private let districtSpawns: [(name: String, pos: SIMD3<Float>)] = [
            ("Night Market", SIMD3(1039, -240, 16.1)),
            ("Central", SIMD3(114.6, 651.1, 34.5)),
            ("Kennedy Town", SIMD3(-707.6, 568.9, 26.7)),
            ("Aberdeen", SIMD3(-409.1, -206.1, 13.2)),
            ("Ferry Terminal", SIMD3(9.0, 1547.9, 2.9)),
            ("Victoria Park", SIMD3(-52, 1175, 8)),
        ]
        private var sceneKey = ""
        private var staticDirty = true
        // GPU-instanced static city (2.3.0 density restore): each
        // unique submesh is uploaded once (indexed), every placed
        // instance contributes one 80-byte InstanceData. Draws are
        // grouped per submesh with contiguous sector ranges so the
        // frame can frustum-cull whole octants; sector -1 is the
        // near ring (< 35 m, always drawn).
        private struct InstancedMesh {
            var vertexBuffer: MTLBuffer
            var indexBuffer: MTLBuffer
            var indexCount: Int
        }
        private struct InstanceRange {
            var sector: Int
            var start: Int
            var count: Int
            var minDistance: Float
            /// Largest angular radius (rad) of an instance in
            /// this range around its sector centre direction.
            /// Sector culling by centre alone made wide geo/
            /// building instances vanish at screen edges.
            var angularSlack: Float = 0
        }
        private struct InstanceDraw {
            var mesh: InstancedMesh
            var texture: Int
            var ranges: [InstanceRange]
        }
        private struct InstanceData {
            var model: simd_float4x4
            var color: SIMD4<Float>
        }
        private var instancedPipeline: MTLRenderPipelineState?
        private var instancedShadowPipeline: MTLRenderPipelineState?
        private var instancedMeshCache: [String: InstancedMesh] = [:]
        private var instanceBuffer: MTLBuffer?
        private var instanceDraws: [InstanceDraw] = []
        // Real collision (2.0.0): instance AABBs (all sizes, incl.
        // buildings) + steep/flat triangles from the placed scene
        // geometry itself, spatial-hashed. Ground height comes
        // from those triangles/AABB tops, not a histogram guess.
        private struct CollisionBox {
            var min: SIMD2<Float>; var max: SIMD2<Float>
            var bottom: Float; var top: Float
        }
        private var collisionBoxes: [CollisionBox] = []
        private var groundBoxes: [CollisionBox] = []
        /// Collision triangle with its role: only ground-role
        /// triangles may lift Wei (canopy/awning/sign triangles
        /// ratcheted him up into trees), only solid-role
        /// triangles push him sideways.
        private struct CollisionTriangle {
            var a: SIMD3<Float>; var b: SIMD3<Float>
            var c: SIMD3<Float>
            var ground: Bool; var solid: Bool
        }
        private var collisionTriangles: [CollisionTriangle] = []
        /// 1 m-grid ground height cache (60 FPS): crowd peds,
        /// legacy NPCs, cars and Wei query ground every frame;
        /// each query scans a 4 m triangle-grid cell. Cleared
        /// whenever collision geometry rebuilds.
        private var groundHeightCache: [Int: Float] = [:]
        private var triangleGrid: [Int: [Int]] = [:]
        private var boxGrid: [Int: [Int]] = [:]
        private var groundGrid: [Int: [Int]] = [:]
        /// Shapes too wide for the 4 m grid (merged-geo ground
        /// triangles span whole cells). They used to be dropped
        /// from collision entirely = holes in the ground and
        /// walk-through walls; now always checked (few).
        private var overflowTriangles: [Int] = []
        private var overflowBoxes: [Int] = []
        private var overflowGroundBoxes: [Int] = []
        private var shadowPipeline: MTLRenderPipelineState?
        private var shadowDepthState: MTLDepthStencilState?
        // Directional shadow map + normal mapping (2.3.0 graphics):
        // depth-only pass over dynamic + static batches, PCF in the
        // main fragment shader; normal maps paired by name
        // (_D -> _N, material slot 0xADBE1A5A verified offline
        // against Characters.big/Game.big) with a flat fallback.
        private var shadowMapPipeline: MTLRenderPipelineState?
        private var shadowMapTexture: MTLTexture?
        private var shadowSamplerState: MTLSamplerState?
        private var flatNormalTexture: MTLTexture?
        private var normalSlotCache: [Int: Int] = [:]
        // Post-processing (2.4.0): SSAO + bloom. The scene renders
        // into an MSAA rgba16Float target; half-res SSAO reads the
        // MSAA depth (sample 0), bloom bright-passes at quarter
        // resolution, and a composite pass resolves MSAA by
        // averaging samples into the drawable. Post shaders live in
        // their own Metal library: if they fail to compile or any
        // texture/pipeline is missing, draw() falls back to the
        // pre-2.4 direct-to-drawable path unchanged.
        private var pipelineHDR: MTLRenderPipelineState?
        private var instancedPipelineHDR: MTLRenderPipelineState?
        private var contactShadowPipelineHDR: MTLRenderPipelineState?
        private var ssaoPipeline: MTLRenderPipelineState?
        private var aoBlurPipeline: MTLRenderPipelineState?
        private var brightPipeline: MTLRenderPipelineState?
        private var bloomBlurPipeline: MTLRenderPipelineState?
        private var copyPipeline: MTLRenderPipelineState?
        private var compositePipeline: MTLRenderPipelineState?
        private var postSamplerState: MTLSamplerState?
        private var sceneColorMS: MTLTexture?
        private var sceneDepthMS: MTLTexture?
        private var aoTextures: [MTLTexture] = []
        private var bloomQuarterTextures: [MTLTexture] = []
        private var bloomEighthTextures: [MTLTexture] = []
        private var postTextureWidth = 0
        private var postTextureHeight = 0
        /// Perf cap: SSAO is the first thing dropped when the frame
        /// rate sags (bloom at quarter res is far cheaper); dynamic
        /// resolution handles the rest. Hysteresis in draw().
        private var postAOEnabled = true
        private var aoRecoveryWindows = 0
        /// Under frame pressure the 2048 shadow map refreshes
        /// every 2nd frame (camera is texel-snapped, Wei moves
        /// <15 cm/frame: invisible, halves shadow-pass cost).
        private var shadowHalfRate = false
        private var lastShadowMVP: simd_float4x4?
        private var postPipelinesReady: Bool {
            pipelineHDR != nil && instancedPipelineHDR != nil &&
                contactShadowPipelineHDR != nil &&
                ssaoPipeline != nil && aoBlurPipeline != nil &&
                brightPipeline != nil && bloomBlurPipeline != nil &&
                copyPipeline != nil && compositePipeline != nil &&
                postSamplerState != nil
        }
        // Vehicle physics state (2.4.0, C++ bicycle model):
        // [x, z, yaw, velX, velZ, steerAngle, driftTime, impactShake]
        private var vehicleState: [Float] =
            [0, 0, 0, 0, 0, 0, 0, 0]
        // Handling class id (2.5.0 decoded table), resolved from
        // the drivable mesh name in appendCar; 0 = sedan fallback.
        private var vehicleClassId: Int32 = 0
        private var vehicleFovKick: Float = 0
        private var vehicleFovKickSmooth: Float = 0
        private var vehicleImpactShake: Float = 0
        private var handbrakeUntil: Float = -10
        private var cameraYawSmooth: Float = 0.12
        private var cameraPitchSmooth: Float = 0.17
        private var cameraDistanceSmooth: Float = 4.3
        private var cameraTargetSmooth = SIMD3<Float>(0, 1.6, 8)
        private var lastLookYaw: Float = 0
        private var lastLookPitch: Float = 0
        private var lastLookChangeAt: Float = -100
        /// Camera distance after wall pull-in (smoothed out,
        /// snapped in); equals cameraDistanceSmooth when clear.
        private var cameraCollisionDistance: Float = 4.3
        private var lastGroundY: Float = 0
        private var blockClipName = "DEF_Block_HI_Center"
        private var counterIndex = 0
        private var grabUntil: Float = -10
        private var combatClip: String?
        private var combatUntil: Float = -10
        private var comboIndex = 0
        private var lastPunchAt: Float = -10
        private var blockUntil: Float = -10
        private var wasBlockPressed = false
        private var dodgeUntil: Float = -10
        private var dodgeDirection = SIMD2<Float>(0, 1)
        private var wasDodgePressed = false
        // Enemy combat (2.1.0): three thugs with the C++ state
        // machine (approach/circle/telegraph/strike/recover/
        // hit-stun/KO) and real THG_*/STR_Reac_*/GRD_KO_* clips.
        private struct Enemy {
            var pos = SIMD3<Float>(0, 0, 0)
            var facing: Float = 0
            var state: [Float] = [100, 0, 0, 0, 1, 0, 0]
            var clip = "STR_Idle_Ready"
            var clipTime: Float = 0
            var pendingHit: Float = 0
            var pendingCounter = false
            var counterWindow = false
            /// Explicit mission/story aggro only. Civilians are
            /// crowd peds, never Enemy instances, and proximity
            /// must not turn anyone hostile.
            var aggro = false
        }
        private var enemies: [Enemy] = []
        private var playerHealth: Float = 100
        private var playerHitUntil: Float = -10
        private var fightRewarded = false
        // Story NIS (2.1.0): Vendor Extortion intro playback.
        private var storyStart: Float = -1000
        private var storyActive = false
        private var wasStoryPressed = false
        private var localizationLoaded = false
        private var animationKey = -1
        private var localizationKey = 0
        private var trafficCars: [(pos: SIMD3<Float>, yaw: Float, speed: Float)] = []
        // Lane traffic (2.1.0): cars follow original RoadNetwork
        // lanes (left-hand traffic, segment speed limits).
        private var roadLoaded = false
        private var roadChunkKey = 0
        private var laneCars: [(lane: Int, dist: Float, speed: Float, lap: Int)] = []
        private var sceneActivated = false
        /// Game-space origin (x, y ground, z up) at the market spawn;
        /// render space is relative to it: (x, z-up, -y). Verified
        /// offline against the scene instances: the market street
        /// runs around x=1042 with stalls west (x 1029-1036) and
        /// storefronts north, ground level z=16.1 (market floor /
        /// stall bases). The old origin (1065,-235,18) was ~30 m
        /// east in empty space, 1.9 m above the street.
        private var sceneOrigin = SIMD3<Float>(1039, -240, 16.1)
        private var sceneActive: Bool { scene != nil }
        private var elapsed: Float = 0
        private var punchTime: Float = -10
        private var wasPunchPressed = false
        private var carZ: Float = -34
        private var vertexBuffers: [MTLBuffer] = []
        private var bufferIndex = 0
        private let semaphore = DispatchSemaphore(value: 3)
        private var lastTime: CFTimeInterval = 0
        private var frameCount = 0
        private var fpsAccumulator: Double = 0
        /// Ring of recent frame times (seconds) for worst /
        /// 1% low; totalFrameCount never resets (shadow
        /// half-rate parity used the resetting frameCount).
        private var frameTimeRing: [Double] = []
        private var totalFrameCount = 0
        private var lastInfoText = ""
        private var infoTextSince: Float = 0
        private var currentScale: CGFloat = 1

        // Player state.
        private var player = SIMD3<Float>(0, 0, 8)
        private var velocityY: Float = 0
        private var facing: Float = Float.pi
        private var grounded = true
        private var walkPhase: Float = 0
        private var footstepAccumulated: Float = 0 // 2.5.0 audio
        private var moveSpeed: Float = 0
        /// Smoothed ground velocity (2.3.0 light movement):
        /// acceleration/deceleration instead of instant speed
        /// changes, so direction changes curve like the original
        /// instead of snapping Wei (and the camera) around.
        private var moveVelocity = SIMD2<Float>(0, 0)
        private var driveSpeedSmooth: Float = 0
        // Havok animation state (1.7.0): current clip + crossfade
        // from the previous clip. Clips are in-place cycles (root
        // stays at the origin, verified offline), so playback rate
        // is matched to the player's ground speed instead of
        // root-motion displacement.
        private var skeletonChunk: Data?
        private var femaleSkeletonChunk: Data?
        private var animationChunks: [String: Data] = [:]
        private var boneIndexByName: [String: Int] = [:]
        private var paletteBoneCache: [String: [Int]] = [:]
        private var animClip = "LOC_Stand_Idle"
        private var animTime: Float = 0
        private var animPrevClip: String?
        private var animPrevTime: Float = 0
        private var animBlend: Float = 1 // 0 = prev, 1 = current
        private var hasHavokAnimation: Bool {
            skeletonChunk != nil && animationChunks[animClip] != nil
        }
        // Crowd rendering (2.5.0): peds simulated by the C++
        // TrueCrowd module, read back per frame in render space
        // and sorted nearest-first for the distance render caps.
        // No crowd resident = no ambient NPCs (FINAL RESET: the
        // 4 legacy loop NPCs on invented paths are gone).
        private struct CrowdPed {
            var pos = SIMD3<Float>(0, 0, 0) // render space
            var heading: Float = 0 // game space atan2(dx, dy)
            var speed: Float = 0
            var state: Int = 0
            var setIndex: Int = 0
            var clipVariant: Int = 0
            var phase: Float = 0
        }
        private var crowdPeds: [CrowdPed] = []
        private var crowdAnchor = SIMD2<Float>(1e9, 1e9)
        private var crowdSegmentsReady = false
        private var crowdRoadWasLoaded = false
        private var crowdResetPending = true
        /// Flattened threat rows [kind, x, y, vx, vy, radius]
        /// queued by combat events, consumed by updateCrowd.
        private var crowdThreatPulse: [Float] = []
        /// Verified NPC set meshes by catalog index, resolved
        /// from Characters.big entry indices (2.5.0).
        private var crowdSetCache: [Int: (body: [RealMesh],
                                          head: [RealMesh],
                                          female: Bool)] = [:]
        private var crowdSetCacheKey = ""
        private var driving = false
        private var driveCar = SIMD3<Float>(4.2, 0, 18)
        private var driveYaw: Float = Float.pi
        private var missionStage = 0
        private var doorOpen = false
        private var doorAngle: Float = 0
        private var wasInteractPressed = false
        private var wasJumpPressed = false

        private struct Box {
            var center: SIMD3<Float>
            var size: SIMD3<Float>
            var texture: Int
            var color: SIMD4<Float>
            var solid: Bool = true
            var uvScale: Float = 1
        }

        init(input: PlayableInputModel) {
            self.input = input
            super.init()
            guard let device else { return }
            queue = device.makeCommandQueue()
            let source = """
            #include <metal_stdlib>
            using namespace metal;
            struct VertexIn {
                float3 position [[attribute(0)]];
                float3 normal [[attribute(1)]];
                float2 uv [[attribute(2)]];
                float4 color [[attribute(3)]];
            };
            struct VertexOut {
                float4 position [[position]];
                float3 normal;
                float2 uv;
                float4 color;
                float3 world;
            };
            struct Uniforms {
                float4x4 mvp; float3 lightDirection; float night;
                float3 cameraPosition; float fogDensity;
                float2 viewport; float time; float normalStrength;
                float4x4 shadowMVP;
                // strength, texel size (uv), normal offset (m), bias
                float4 shadowParams;
            };
            struct ShadowVertexOut {
                float4 position [[position]];
                float2 uv;
                float colorAlpha;
            };
            // Depth-only shadow pass; alpha-test materials (foliage,
            // fences, hair: color.a < 0.5) punch through so their
            // shadows are not solid quads.
            vertex ShadowVertexOut shadowVertex(
                VertexIn in [[stage_in]],
                constant Uniforms& uniforms [[buffer(1)]]) {
                ShadowVertexOut out;
                out.position = uniforms.shadowMVP *
                    float4(in.position, 1.0);
                out.uv = in.uv;
                out.colorAlpha = in.color.a;
                return out;
            }
            fragment void shadowFragment(
                ShadowVertexOut in [[stage_in]],
                texture2d<float> image [[texture(0)]]) {
                constexpr sampler linearSampler(
                    mag_filter::linear, min_filter::linear,
                    address::repeat);
                if (in.colorAlpha < 0.1 &&
                    image.sample(linearSampler, in.uv).a < 0.3) {
                    discard_fragment();
                }
            }
            // Tangent-space normal decode. Real _N textures come in
            // two packings (verified offline on Burhan's files):
            // DXT1 = plain RGB, DXT5 = DXT5nm (X in alpha, Y in
            // green, R/B constant 255). Procedural normal maps are
            // RGB. The cotangent frame is built from screen-space
            // derivatives of world position and UV, so no tangent
            // attribute is needed and skinning/static/box geometry
            // all share the path.
            static float3 perturbNormal(
                float3 geometricNormal, float3 world, float2 uv,
                float4 normalTexel, float strength) {
                float3 tsn;
                if (normalTexel.r > 0.98 && normalTexel.b > 0.98) {
                    float2 xy = normalTexel.ag * 2.0 - 1.0;
                    tsn = float3(xy, sqrt(max(
                        1.0 - dot(xy, xy), 0.0)));
                } else {
                    tsn = normalTexel.rgb * 2.0 - 1.0;
                }
                tsn.xy *= strength;
                tsn = normalize(tsn);
                // Derivatives first, in uniform control flow:
                // dfdx/dfdy after a data-dependent early return
                // are undefined for the rest of the quad.
                float3 dp1 = dfdx(world);
                float3 dp2 = dfdy(world);
                float2 duv1 = dfdx(uv);
                float2 duv2 = dfdy(uv);
                if ((abs(tsn.x) < 0.001 && abs(tsn.y) < 0.001) ||
                    dot(duv1, duv1) + dot(duv2, duv2) < 1e-12) {
                    return geometricNormal;
                }
                float3 dp2perp = cross(dp2, geometricNormal);
                float3 dp1perp = cross(geometricNormal, dp1);
                float3 tangent = dp2perp * duv1.x +
                    dp1perp * duv2.x;
                float3 bitangent = dp2perp * duv1.y +
                    dp1perp * duv2.y;
                float invMax = rsqrt(max(dot(tangent, tangent),
                                         dot(bitangent, bitangent)));
                return normalize(tangent * (tsn.x * invMax) +
                                 bitangent * (tsn.y * invMax) +
                                 geometricNormal * tsn.z);
            }
            // 3x3 PCF directional shadow visibility (1 = lit).
            // Normal-offset + slope-scaled bias against acne;
            // fades to lit at the frustum edge so the 110 m shadow
            // box around Wei has no hard border.
            static float shadowVisibility(
                float3 world, float3 geometricNormal,
                float3 lightDirection,
                constant Uniforms& uniforms,
                depth2d<float> shadowMap, sampler shadowSampler) {
                float ndotl = max(dot(geometricNormal,
                                      lightDirection), 0.0);
                float3 offsetWorld = world + geometricNormal *
                    uniforms.shadowParams.z * (0.4 + 0.6 *
                        (1.0 - ndotl));
                float4 clip = uniforms.shadowMVP *
                    float4(offsetWorld, 1.0);
                float3 ndc = clip.xyz / clip.w;
                float2 uv = ndc.xy * 0.5 + 0.5;
                uv.y = 1.0 - uv.y;
                if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 ||
                    uv.y > 1.0 || ndc.z < 0.0 || ndc.z > 1.0) {
                    return 1.0;
                }
                float bias = uniforms.shadowParams.w *
                    (1.0 + 2.0 * (1.0 - ndotl));
                float referenceDepth = ndc.z - bias;
                float texel = uniforms.shadowParams.y;
                float visibility = 0.0;
                for (int y = -1; y <= 1; ++y) {
                    for (int x = -1; x <= 1; ++x) {
                        visibility += shadowMap.sample_compare(
                            shadowSampler,
                            uv + float2(float(x), float(y)) * texel,
                            referenceDepth);
                    }
                }
                visibility /= 9.0;
                float edge = smoothstep(0.0, 0.07, uv.x) *
                    smoothstep(1.0, 0.93, uv.x) *
                    smoothstep(0.0, 0.07, uv.y) *
                    smoothstep(1.0, 0.93, uv.y);
                return mix(1.0, visibility, edge);
            }
            vertex VertexOut gameVertex(VertexIn in [[stage_in]],
                                        constant Uniforms& uniforms [[buffer(1)]]) {
                VertexOut out;
                out.position = uniforms.mvp * float4(in.position, 1.0);
                out.normal = in.normal;
                out.uv = in.uv;
                out.color = in.color;
                out.world = in.position;
                return out;
            }
            // GPU instancing for the static city (2.3.0 density
            // restore): every placed scene instance is drawn, the
            // submesh geometry is uploaded once. This replaces the
            // baked static batches whose 480k-index budget kept
            // only ~5% of the city (empty grey slabs in 2.2).
            struct InstanceData {
                float4x4 model;
                float4 color;
            };
            vertex VertexOut instancedVertex(
                VertexIn in [[stage_in]],
                constant Uniforms& uniforms [[buffer(1)]],
                const device InstanceData* instances [[buffer(2)]],
                uint instanceId [[instance_id]]) {
                InstanceData instance = instances[instanceId];
                float4 world = instance.model *
                    float4(in.position, 1.0);
                VertexOut out;
                out.position = uniforms.mvp * world;
                float3 n = (instance.model *
                    float4(in.normal, 0.0)).xyz;
                out.normal = normalize(n);
                out.uv = in.uv;
                out.color = instance.color;
                out.world = world.xyz;
                return out;
            }
            vertex ShadowVertexOut instancedShadowVertex(
                VertexIn in [[stage_in]],
                constant Uniforms& uniforms [[buffer(1)]],
                const device InstanceData* instances [[buffer(2)]],
                uint instanceId [[instance_id]]) {
                InstanceData instance = instances[instanceId];
                ShadowVertexOut out;
                out.position = uniforms.shadowMVP * instance.model *
                    float4(in.position, 1.0);
                out.uv = in.uv;
                out.colorAlpha = instance.color.a;
                return out;
            }
            fragment float4 gameFragment(VertexOut in [[stage_in]],
                                         constant Uniforms& uniforms [[buffer(1)]],
                                         texture2d<float> image [[texture(0)]],
                                         texture2d<float> normalMap [[texture(1)]],
                                         depth2d<float> shadowMap [[texture(2)]],
                                         sampler shadowSampler [[sampler(0)]]) {
                constexpr sampler linearSampler(
                    mag_filter::linear, min_filter::linear,
                    mip_filter::linear, max_anisotropy(4),
                    address::repeat);
                float3 geometricNormal = normalize(in.normal);
                float3 lightDir = normalize(uniforms.lightDirection);
                float4 tex = image.sample(linearSampler, in.uv);
                float3 n = perturbNormal(
                    geometricNormal, in.world, in.uv,
                    normalMap.sample(linearSampler, in.uv),
                    uniforms.normalStrength);
                float diffuse = max(dot(n, lightDir), 0.0);
                float shadowFactor = mix(1.0, shadowVisibility(
                    in.world, geometricNormal, lightDir, uniforms,
                    shadowMap, shadowSampler),
                    uniforms.shadowParams.x);
                // Punch-through alpha (foliage, signs, chain-link):
                // fully transparent texels must not render as quads.
                // Alpha is a specular mask on most diffuse maps;
                // discarding on it ate alternate rows of Wei's
                // jacket (stripes in the 1.6.1 preview). Only
                // flagged alpha-test materials (color.a < 0.5:
                // foliage/fence/hair) punch through.
                if (in.color.a < 0.1 && tex.a < 0.3) discard_fragment();
                // Original 2012 grade (2.5 Teil C): the old flat
                // 0.52 ambient x blue hemisphere washed the whole
                // city blue-grey and killed texture contrast.
                // Day = warm sun + warm ground bounce; night =
                // low teal sky ambient so sodium/neon pools and
                // emissive signs carry the scene, deep shadows.
                float ambient = mix(0.42, 0.34, uniforms.night);
                // Warm market lights along the street (night):
                // three soft point lights, no shadow cost.
                float3 warm = float3(0.0);
                if (uniforms.night > 0.5) {
                    // Street/market lights follow Wei on a snapped
                    // 14 m grid (2.5 fix): the old fixed stage
                    // positions left the real city unlit once he
                    // walked away from the spawn street.
                    float2 grid = floor(
                        uniforms.cameraPosition.xz / 14.0) * 14.0;
                    float ly = uniforms.cameraPosition.y + 3.2;
                    float3 lp[3] = {
                        float3(grid.x - 3.0, ly, grid.y + 4.0),
                        float3(grid.x + 10.0, ly, grid.y - 3.0),
                        float3(grid.x + 4.0, ly, grid.y + 12.0)};
                    for (int i = 0; i < 3; i++) {
                        float3 toLight = lp[i] - in.world;
                        float d = length(toLight);
                        float att = min(30.0 / (1.0 + 0.20 * d * d), 1.10);
                        warm += float3(1.0, 0.55, 0.25) * att *
                            max(dot(n, toLight / max(d, 0.001)), 0.0);
                    }
                }
                // Soft ambient occlusion near the ground on vertical faces.
                float groundRefY = uniforms.cameraPosition.y - 3.0;
                float ao = mix(0.62, 1.0, clamp(
                    (in.world.y - groundRefY) / 3.5, 0.0, 1.0));
                if (abs(geometricNormal.y) > 0.7) ao = 1.0;
                float3 hemiDay = mix(float3(0.52, 0.47, 0.42),
                                     float3(0.92, 0.96, 0.98),
                                     clamp(geometricNormal.y * 0.5 + 0.5, 0.0, 1.0));
                float3 hemiNight = mix(float3(0.42, 0.30, 0.22),
                                       float3(0.32, 0.46, 0.52),
                                       clamp(geometricNormal.y * 0.5 + 0.5, 0.0, 1.0));
                float3 hemi = mix(hemiDay, hemiNight, uniforms.night);
                float3 keyTint = mix(float3(1.12, 1.04, 0.90),
                                     float3(0.45, 0.58, 0.72),
                                     uniforms.night);
                float3 rgb = tex.rgb * in.color.rgb *
                    (ambient * hemi +
                     keyTint * diffuse * shadowFactor + warm) * ao;
                // World-space detail breakup on up-facing surfaces
                // (2.5 fix): large ground/geo areas whose texture
                // is missing, atlas-flat or mip-blurred must never
                // read as one smooth blue/beige slab. Two hash
                // scales (0.35 m grain, 2.8 m patchiness) modulate
                // brightness only, so real texture detail stays.
                if (geometricNormal.y > 0.7) {
                    float2 gp = in.world.xz;
                    float grain = fract(sin(dot(
                        floor(gp * 2.8),
                        float2(127.1, 311.7))) * 43758.5453);
                    float patch = fract(sin(dot(
                        floor(gp * 0.36),
                        float2(269.5, 183.3))) * 28001.8384);
                    rgb *= 0.86 + 0.20 * grain + 0.14 * patch;
                }
                // Specular (2.2.0): diffuse alpha is the original
                // specular mask; Blinn-Phong from the key light
                // plus neon rim at night gives wet Hong Kong
                // surfaces instead of flat matte colour.
                float3 viewDir0 = normalize(
                    uniforms.cameraPosition - in.world);
                float3 halfDir = normalize(
                    normalize(uniforms.lightDirection) + viewDir0);
                // No specular on alpha-test foliage/fences:
                // their diffuse alpha is coverage, not the
                // specular mask, and leaves glinted like foil.
                float specMask = in.color.a < 0.5 &&
                        in.color.a > 0.1 ? 1.0
                    : in.color.a < 0.5 ? 0.0 : tex.a;
                float spec = pow(max(dot(n, halfDir), 0.0), 42.0) *
                    specMask * 0.22 * shadowFactor *
                    mix(1.0, 1.7, uniforms.night);
                rgb += spec * mix(float3(1.0, 0.95, 0.85),
                                  float3(0.65, 0.8, 1.0),
                                  uniforms.night);
                float rim = pow(1.0 - max(dot(n, viewDir0), 0.0),
                                3.0);
                rgb += rim * uniforms.night *
                    float3(0.06, 0.12, 0.16) *
                    clamp(1.0 - length(in.world -
                        uniforms.cameraPosition) / 60.0, 0.0, 1.0);
                // Wet-street sheen: grazing view on upward faces.
                // At night (2.5.0) the sheen picks up cheap neon
                // colour bands (pink/cyan by world position, no
                // extra texture or pass) so the street feels like
                // it reflects the signs; day is unchanged.
                float3 viewDir = normalize(uniforms.cameraPosition - in.world);
                float fresnel = pow(1.0 - max(dot(n, viewDir), 0.0), 3.0);
                if (geometricNormal.y > 0.7 &&
                    in.world.y < groundRefY + 1.4) {
                    float shimmer = 0.7 + 0.3 *
                        sin(uniforms.time * 2.0 + in.world.z);
                    rgb += mix(float3(0.10, 0.10, 0.09),
                               float3(0.05, 0.09, 0.13),
                               uniforms.night) * fresnel * shimmer;
                    float band = 0.5 + 0.5 * sin(
                        in.world.z * 0.35 + in.world.x * 0.20);
                    float3 neonTint = mix(
                        float3(0.30, 0.08, 0.22),
                        float3(0.05, 0.20, 0.30), band);
                    rgb += neonTint * fresnel * shimmer *
                        uniforms.night * 0.85;
                }
                // Neon glow (2.5.0): vertex/instance colours above
                // 1.0 encode emissive signs and lamps (sign tint
                // 1.9, lanterns ~2.3). The emissive term is kept
                // separate and added AFTER the ACES tonemap below:
                // before, ACES clamped it to <= 1.0, so signs could
                // never feed the HDR bloom bright pass and the
                // whole lit scene bloomed instead. A small part is
                // still added pre-tonemap so the sign face itself
                // stays bright; day keeps roughly the old level.
                float3 emissiveColor = tex.rgb *
                    max(in.color.rgb - 1.0, float3(0.0));
                rgb += emissiveColor * 0.35;
                float distance = length(in.world - uniforms.cameraPosition);
                float fog = 1.0 - exp(-distance * uniforms.fogDensity);
                // Warm humid haze by day, deep teal-black at
                // night (was saturated blue = grey-blue wash).
                float3 fogColor = mix(float3(0.66,0.71,0.72),
                                      float3(0.04,0.08,0.10), uniforms.night);
                rgb = mix(rgb, fogColor, clamp(fog, 0.0, 0.92));
                // Colour grading: saturation, filmic shoulder
                // (ACES approximation) so neon highlights roll
                // off instead of clipping, then vignette.
                // Exposure down at night (1.38 lifted blacks to
                // grey), saturation up, ACES shoulder, then a
                // mild S-curve + teal-shadow/warm-highlight split
                // tone like the 2012 original.
                float exposure = mix(1.05, 1.18, uniforms.night);
                float luma = dot(rgb, float3(0.299, 0.587, 0.114));
                rgb = mix(float3(luma), rgb,
                          mix(1.22, 1.30, uniforms.night)) * exposure;
                rgb = clamp(rgb * (2.51 * rgb + 0.03) /
                            (rgb * (2.43 * rgb + 0.59) + 0.14),
                            0.0, 1.0);
                rgb = mix(rgb, rgb * rgb * (3.0 - 2.0 * rgb), 0.35);
                float postLuma = dot(rgb, float3(0.299, 0.587, 0.114));
                rgb += uniforms.night *
                    (float3(0.00, 0.03, 0.04) *
                         pow(1.0 - postLuma, 2.0) +
                     float3(0.03, 0.015, 0.0) *
                         pow(postLuma, 2.0));
                // HDR emissive for bloom: signs/lamps exceed 1.0
                // at night (sign tint 1.9 -> ~0.5 extra over the
                // tonemapped face, lamps far more). The day factor
                // 0.5 reproduces roughly the old pre-tonemap-only
                // sign brightness, so daylight is unchanged. Fog
                // still applies via the pre-tonemap part; distant
                // signs glowing through fog is the desired look.
                rgb += emissiveColor *
                    mix(0.5, 1.15, uniforms.night);
                float2 uv = in.position.xy / uniforms.viewport;
                float vignette = 1.0 - 0.20 * pow(length(uv - 0.5) * 1.35, 2.0);
                rgb *= clamp(vignette, 0.55, 1.0);
                // Water surfaces encode color.a = 0.25: real
                // SRF_WATER diffuse plus animated fresnel so
                // the harbour reads as water, not static
                // ground. Opaque pass (no transparent sort),
                // matching the original's mostly opaque look
                // at glancing angles.
                if (in.color.a > 0.1 && in.color.a < 0.5) {
                    float3 viewDirW = normalize(
                        uniforms.cameraPosition - in.world);
                    float fresnelW = pow(1.0 - max(
                        dot(geometricNormal, viewDirW), 0.0), 3.0);
                    float ripple = 0.5 + 0.5 * sin(
                        uniforms.time * 1.7 +
                        in.world.x * 0.8 + in.world.z * 0.6) *
                        sin(uniforms.time * 1.1 -
                            in.world.z * 0.9);
                    rgb = mix(rgb, mix(
                        float3(0.03, 0.10, 0.13),
                        float3(0.10, 0.22, 0.26),
                        uniforms.night),
                        0.35 + 0.45 * fresnelW);
                    rgb += float3(0.10, 0.16, 0.18) *
                        fresnelW * ripple *
                        mix(1.0, 0.6, uniforms.night);
                }
                // Soft contact shadow discs encode alpha in
                // color.a 0.5...0.9 (drawn last, blended, no
                // depth write); everything else is opaque.
                if (in.color.a > 0.5 && in.color.a < 0.95) {
                    return float4(0.0, 0.0, 0.0,
                                  (in.color.a - 0.5) * 1.6);
                }
                return float4(clamp(rgb, 0.0, 1.6), 1.0);
            }
            """
            guard let library = try? device.makeLibrary(source: source, options: nil),
                  let vertex = library.makeFunction(name: "gameVertex"),
                  let fragment = library.makeFunction(name: "gameFragment")
            else { return }
            let vertexDescriptor = MTLVertexDescriptor()
            vertexDescriptor.attributes[0].format = .float3
            vertexDescriptor.attributes[0].offset = 0
            vertexDescriptor.attributes[0].bufferIndex = 0
            vertexDescriptor.attributes[1].format = .float3
            vertexDescriptor.attributes[1].offset = 12
            vertexDescriptor.attributes[1].bufferIndex = 0
            vertexDescriptor.attributes[2].format = .float2
            vertexDescriptor.attributes[2].offset = 24
            vertexDescriptor.attributes[2].bufferIndex = 0
            vertexDescriptor.attributes[3].format = .float4
            vertexDescriptor.attributes[3].offset = 32
            vertexDescriptor.attributes[3].bufferIndex = 0
            vertexDescriptor.layouts[0].stride = 48

            let descriptor = MTLRenderPipelineDescriptor()
            descriptor.vertexFunction = vertex
            descriptor.fragmentFunction = fragment
            descriptor.vertexDescriptor = vertexDescriptor
            descriptor.colorAttachments[0].pixelFormat = .bgra8Unorm
            descriptor.depthAttachmentPixelFormat = .depth32Float
            descriptor.rasterSampleCount = 2
            pipeline = try? device.makeRenderPipelineState(descriptor: descriptor)
            let shadowDescriptor = MTLRenderPipelineDescriptor()
            shadowDescriptor.vertexFunction = vertex
            shadowDescriptor.fragmentFunction = fragment
            shadowDescriptor.vertexDescriptor = vertexDescriptor
            shadowDescriptor.colorAttachments[0].pixelFormat = .bgra8Unorm
            shadowDescriptor.colorAttachments[0].isBlendingEnabled = true
            shadowDescriptor.colorAttachments[0].rgbBlendOperation = .add
            shadowDescriptor.colorAttachments[0].alphaBlendOperation = .add
            shadowDescriptor.colorAttachments[0].sourceRGBBlendFactor = .sourceAlpha
            shadowDescriptor.colorAttachments[0].destinationRGBBlendFactor = .oneMinusSourceAlpha
            shadowDescriptor.colorAttachments[0].sourceAlphaBlendFactor = .one
            shadowDescriptor.colorAttachments[0].destinationAlphaBlendFactor = .oneMinusSourceAlpha
            shadowDescriptor.depthAttachmentPixelFormat = .depth32Float
            shadowDescriptor.rasterSampleCount = 2
            shadowPipeline = try? device.makeRenderPipelineState(
                descriptor: shadowDescriptor)
            let shadowDepth = MTLDepthStencilDescriptor()
            shadowDepth.depthCompareFunction = .lessEqual
            shadowDepth.isDepthWriteEnabled = false
            shadowDepthState = device.makeDepthStencilState(
                descriptor: shadowDepth)

            let depthDescriptor = MTLDepthStencilDescriptor()
            depthDescriptor.depthCompareFunction = .less
            depthDescriptor.isDepthWriteEnabled = true
            depthState = device.makeDepthStencilState(descriptor: depthDescriptor)

            for _ in 0..<3 {
                if let buffer = device.makeBuffer(
                    length: 48 * 260_000, options: .storageModeShared) {
                    vertexBuffers.append(buffer)
                }
            }
            metalTextures = [makeSolidTexture(red: 255, green: 255, blue: 255)]
                .compactMap { $0 }

            // Shadow map (2.3.0): 2048 depth texture over a 110 m
            // ortho box around Wei, comparison sampler for PCF,
            // depth-only pipeline sharing the vertex layout.
            flatNormalTexture = makeSolidTexture(
                red: 128, green: 128, blue: 255)
            let shadowMapDescriptor = MTLTextureDescriptor
                .texture2DDescriptor(
                    pixelFormat: .depth32Float, width: 2048,
                    height: 2048, mipmapped: false)
            shadowMapDescriptor.usage = [.renderTarget, .shaderRead]
            shadowMapDescriptor.storageMode = .private
            shadowMapTexture = device.makeTexture(
                descriptor: shadowMapDescriptor)
            let shadowSamplerDescriptor = MTLSamplerDescriptor()
            shadowSamplerDescriptor.compareFunction = .lessEqual
            shadowSamplerDescriptor.minFilter = .linear
            shadowSamplerDescriptor.magFilter = .linear
            shadowSamplerDescriptor.sAddressMode = .clampToEdge
            shadowSamplerDescriptor.tAddressMode = .clampToEdge
            shadowSamplerState = device.makeSamplerState(
                descriptor: shadowSamplerDescriptor)
            if let shadowVertexFunction = library.makeFunction(
                    name: "shadowVertex"),
               let shadowFragmentFunction = library.makeFunction(
                    name: "shadowFragment") {
                let shadowMapPipelineDescriptor =
                    MTLRenderPipelineDescriptor()
                shadowMapPipelineDescriptor.vertexFunction =
                    shadowVertexFunction
                shadowMapPipelineDescriptor.fragmentFunction =
                    shadowFragmentFunction
                shadowMapPipelineDescriptor.vertexDescriptor =
                    vertexDescriptor
                shadowMapPipelineDescriptor
                    .depthAttachmentPixelFormat = .depth32Float
                shadowMapPipelineDescriptor.rasterSampleCount = 1
                shadowMapPipeline = try? device
                    .makeRenderPipelineState(
                        descriptor: shadowMapPipelineDescriptor)
            }
            // Instanced city pipelines (2.3.0): same fragment and
            // vertex layout as the dynamic path, per-instance model
            // matrix + tint from buffer 2.
            if let instancedVertex = library.makeFunction(
                name: "instancedVertex") {
                let instancedDescriptor = MTLRenderPipelineDescriptor()
                instancedDescriptor.vertexFunction = instancedVertex
                instancedDescriptor.fragmentFunction = fragment
                instancedDescriptor.vertexDescriptor = vertexDescriptor
                instancedDescriptor.colorAttachments[0].pixelFormat =
                    .bgra8Unorm
                instancedDescriptor.depthAttachmentPixelFormat =
                    .depth32Float
                instancedDescriptor.rasterSampleCount = 2
                instancedPipeline = try? device
                    .makeRenderPipelineState(
                        descriptor: instancedDescriptor)
            }
            if let instancedShadowVertex = library.makeFunction(
                    name: "instancedShadowVertex"),
               let shadowFragmentFunction = library.makeFunction(
                    name: "shadowFragment") {
                let descriptor = MTLRenderPipelineDescriptor()
                descriptor.vertexFunction = instancedShadowVertex
                descriptor.fragmentFunction = shadowFragmentFunction
                descriptor.vertexDescriptor = vertexDescriptor
                descriptor.depthAttachmentPixelFormat = .depth32Float
                descriptor.rasterSampleCount = 1
                instancedShadowPipeline = try? device
                    .makeRenderPipelineState(descriptor: descriptor)
            }
            // SSAO + bloom (2.4.0): HDR variants of the scene
            // pipelines plus the post chain. Any failure leaves the
            // post pipelines nil and draw() renders exactly as
            // before, directly into the drawable.
            makePostPipelines(
                device: device, vertex: vertex, fragment: fragment,
                instancedVertex: library.makeFunction(
                    name: "instancedVertex"),
                vertexDescriptor: vertexDescriptor)
        }

        /// Builds the rgba16Float scene pipelines and the SSAO/bloom
        /// post chain from a separate shader library, so a post
        /// shader problem can never take the whole game down.
        private func makePostPipelines(
            device: MTLDevice, vertex: MTLFunction,
            fragment: MTLFunction, instancedVertex: MTLFunction?,
            vertexDescriptor: MTLVertexDescriptor)
        {
            func scenePipeline(
                _ vertexFunction: MTLFunction,
                blending: Bool) -> MTLRenderPipelineState?
            {
                let descriptor = MTLRenderPipelineDescriptor()
                descriptor.vertexFunction = vertexFunction
                descriptor.fragmentFunction = fragment
                descriptor.vertexDescriptor = vertexDescriptor
                descriptor.colorAttachments[0].pixelFormat =
                    .rgba16Float
                if blending {
                    descriptor.colorAttachments[0]
                        .isBlendingEnabled = true
                    descriptor.colorAttachments[0].rgbBlendOperation =
                        .add
                    descriptor.colorAttachments[0]
                        .alphaBlendOperation = .add
                    descriptor.colorAttachments[0]
                        .sourceRGBBlendFactor = .sourceAlpha
                    descriptor.colorAttachments[0]
                        .destinationRGBBlendFactor =
                        .oneMinusSourceAlpha
                    descriptor.colorAttachments[0]
                        .sourceAlphaBlendFactor = .one
                    descriptor.colorAttachments[0]
                        .destinationAlphaBlendFactor =
                        .oneMinusSourceAlpha
                }
                descriptor.depthAttachmentPixelFormat = .depth32Float
                descriptor.rasterSampleCount = 2
                return try? device.makeRenderPipelineState(
                    descriptor: descriptor)
            }
            pipelineHDR = scenePipeline(vertex, blending: false)
            contactShadowPipelineHDR = scenePipeline(
                vertex, blending: true)
            if let instancedVertex {
                instancedPipelineHDR = scenePipeline(
                    instancedVertex, blending: false)
            }

            let postSource = """
            #include <metal_stdlib>
            using namespace metal;
            struct PostUniforms {
                // radius, bias, intensity, near plane
                float4 ssao;
                // far plane, tan(fovY/2), aspect, time
                float4 proj;
                // blur dir x/y, blur radius scale, bloom threshold
                float4 blur;
                // ao strength, bloom strength, night, bloom knee
                float4 comp;
                // full width/height, target width/height
                float4 size;
            };
            struct PostOut {
                float4 position [[position]];
                float2 uv;
            };
            vertex PostOut postVertex(uint vid [[vertex_id]]) {
                float2 pos = float2(float((vid << 1) & 2),
                                    float(vid & 2)) * 2.0 - 1.0;
                PostOut out;
                out.position = float4(pos, 0.0, 1.0);
                out.uv = float2(pos.x * 0.5 + 0.5,
                                0.5 - pos.y * 0.5);
                return out;
            }
            // Inverse of this engine's projection: stored depth d
            // Inverse of the Metal projection (perspective()):
            // d = far*(eye-near)/((far-near)*eye).
            static float linearDepth(float d, float nearPlane,
                                     float farPlane) {
                return farPlane * nearPlane / max(
                    farPlane - d * (farPlane - nearPlane),
                    0.0001);
            }
            // Half-res SSAO from the MSAA depth buffer (sample 0).
            // View position from depth + fov, normal from screen
            // derivatives, 16-sample hemisphere kernel rotated per
            // pixel (interleaved gradient noise), range-checked so
            // distant geometry does not halo. Deliberately subtle:
            // it grounds Wei/NPCs/cars and darkens market corners,
            // it must not turn the night scene to mud.
            fragment float ssaoFragment(
                PostOut in [[stage_in]],
                constant PostUniforms& u [[buffer(1)]],
                depth2d_ms<float, access::read> depthTex
                    [[texture(0)]]) {
                uint2 fullCoord = uint2(in.position.xy * 2.0);
                fullCoord = min(fullCoord,
                                uint2(u.size.xy) - 1);
                float d = depthTex.read(fullCoord, 0);
                if (d > 0.99995) { return 1.0; }
                float eye = linearDepth(d, u.ssao.w, u.proj.x);
                float2 uv = (float2(fullCoord) + 0.5) / u.size.xy;
                float2 ndc = float2(uv.x * 2.0 - 1.0,
                                    1.0 - uv.y * 2.0);
                float3 viewPos = float3(
                    ndc.x * u.proj.z * u.proj.y,
                    ndc.y * u.proj.y, -1.0) * eye;
                float3 normal = normalize(cross(
                    dfdx(viewPos), dfdy(viewPos)));
                if (normal.z < 0.0) { normal = -normal; }
                float hash = fract(sin(dot(
                    in.position.xy,
                    float2(12.9898, 78.233))) * 43758.5453);
                float angle = hash * 6.2831853;
                float3 tangent0 = normalize(
                    abs(normal.y) < 0.99
                        ? cross(float3(0.0, 1.0, 0.0), normal)
                        : cross(float3(1.0, 0.0, 0.0), normal));
                float3 bitangent0 = cross(normal, tangent0);
                float3 tangent = tangent0 * cos(angle) +
                    bitangent0 * sin(angle);
                float3 bitangent = cross(normal, tangent);
                const float3 kernel[16] = {
                    float3(0.10, 0.05, 0.20), float3(-0.15, 0.10, 0.25),
                    float3(0.20, -0.12, 0.30), float3(-0.08, -0.20, 0.35),
                    float3(0.30, 0.18, 0.40), float3(-0.32, -0.05, 0.45),
                    float3(0.05, 0.35, 0.50), float3(-0.25, 0.30, 0.55),
                    float3(0.42, -0.28, 0.55), float3(-0.45, 0.22, 0.60),
                    float3(0.15, -0.48, 0.65), float3(-0.12, -0.52, 0.70),
                    float3(0.55, 0.35, 0.70), float3(-0.58, -0.38, 0.75),
                    float3(0.30, 0.62, 0.80), float3(-0.35, 0.60, 0.85)};
                float radius = u.ssao.x;
                float bias = u.ssao.y * (1.0 + eye * 0.03);
                float occlusion = 0.0;
                for (int i = 0; i < 12; ++i) {
                    float3 samplePos = viewPos + (tangent *
                        kernel[i].x + bitangent * kernel[i].y +
                        normal * kernel[i].z) * radius;
                    float sampleEye = -samplePos.z;
                    if (sampleEye < u.ssao.w) { continue; }
                    float2 sampleNdc = float2(
                        samplePos.x /
                            (sampleEye * u.proj.y * u.proj.z),
                        samplePos.y / (sampleEye * u.proj.y));
                    float2 sampleUv = float2(
                        sampleNdc.x * 0.5 + 0.5,
                        0.5 - sampleNdc.y * 0.5);
                    if (sampleUv.x < 0.0 || sampleUv.x > 1.0 ||
                        sampleUv.y < 0.0 || sampleUv.y > 1.0) {
                        continue;
                    }
                    uint2 sampleCoord = min(
                        uint2(sampleUv * u.size.xy),
                        uint2(u.size.xy) - 1);
                    float sampleDepth = linearDepth(
                        depthTex.read(sampleCoord, 0),
                        u.ssao.w, u.proj.x);
                    float rangeCheck = smoothstep(
                        0.0, 1.0,
                        radius / max(abs(eye - sampleDepth),
                                     0.0001));
                    occlusion += (sampleDepth <=
                        sampleEye - bias ? 1.0 : 0.0) * rangeCheck;
                }
                float ao = 1.0 - (occlusion / 12.0) * u.ssao.z;
                return clamp(ao, 0.32, 1.0);
            }
            // Separable bilateral blur for the half-res AO: depth
            // weights keep occlusion from bleeding across silhouettes
            // (Wei against a bright wall stays clean).
            fragment float aoBlurFragment(
                PostOut in [[stage_in]],
                constant PostUniforms& u [[buffer(1)]],
                texture2d<float> aoTex [[texture(0)]],
                depth2d_ms<float, access::read> depthTex
                    [[texture(1)]]) {
                constexpr sampler linearSampler(
                    mag_filter::linear, min_filter::linear,
                    address::clamp_to_edge);
                float2 texel = u.blur.xy / u.size.zw;
                uint2 fullCoord = min(
                    uint2(in.position.xy * 2.0),
                    uint2(u.size.xy) - 1);
                float centerEye = linearDepth(
                    depthTex.read(fullCoord, 0),
                    u.ssao.w, u.proj.x);
                float sum = 0.0;
                float weightSum = 0.0;
                for (int i = -2; i <= 2; ++i) {
                    float offset = float(i);
                    float2 tapUv = in.uv + texel * offset;
                    uint2 tapCoord = uint2(clamp(
                        (in.position.xy + u.blur.xy * offset) * 2.0,
                        float2(0.0), u.size.xy - 1.0));
                    float tapEye = linearDepth(
                        depthTex.read(tapCoord, 0),
                        u.ssao.w, u.proj.x);
                    float weight = exp(-offset * offset / 2.0) *
                        exp(-abs(tapEye - centerEye) / 0.4);
                    sum += aoTex.sample(linearSampler, tapUv).r *
                        weight;
                    weightSum += weight;
                }
                return sum / max(weightSum, 0.0001);
            }
            // Bloom bright pass at quarter resolution: 2x2 box of
            // MSAA-resolved colour, soft-knee threshold so only neon
            // signs, headlights and specular peaks glow (the scene
            // shader already ACES-tonemaps and lets emissive colour
            // exceed 1.0, which is what feeds this).
            fragment float4 brightFragment(
                PostOut in [[stage_in]],
                constant PostUniforms& u [[buffer(1)]],
                texture2d_ms<float, access::read> scene
                    [[texture(0)]]) {
                uint2 base = uint2(in.position.xy * 4.0);
                uint samples = scene.get_num_samples();
                float3 color = float3(0.0);
                for (uint dy = 0; dy < 2; ++dy) {
                    for (uint dx = 0; dx < 2; ++dx) {
                        uint2 coord = min(
                            base + uint2(dx, dy) * 2,
                            uint2(u.size.xy) - 1);
                        for (uint s = 0; s < samples; ++s) {
                            color += scene.read(coord, s).rgb;
                        }
                    }
                }
                color /= float(4 * samples);
                float luma = dot(color,
                                 float3(0.299, 0.587, 0.114));
                float soft = clamp(
                    (luma - u.blur.w) / max(u.comp.w, 0.001),
                    0.0, 1.0);
                soft = soft * soft * (3.0 - 2.0 * soft);
                return float4(color * soft, 1.0);
            }
            // Separable 9-tap gaussian for the bloom chain.
            fragment float4 bloomBlurFragment(
                PostOut in [[stage_in]],
                constant PostUniforms& u [[buffer(1)]],
                texture2d<float> tex [[texture(0)]]) {
                constexpr sampler linearSampler(
                    mag_filter::linear, min_filter::linear,
                    address::clamp_to_edge);
                float2 texel = u.blur.xy * u.blur.z / u.size.zw;
                const float weights[5] = {0.227, 0.194, 0.121,
                                          0.054, 0.016};
                float3 color = tex.sample(linearSampler, in.uv).rgb *
                    weights[0];
                for (int i = 1; i < 5; ++i) {
                    float2 offset = texel * float(i);
                    color += tex.sample(
                        linearSampler, in.uv + offset).rgb *
                        weights[i];
                    color += tex.sample(
                        linearSampler, in.uv - offset).rgb *
                        weights[i];
                }
                return float4(color, 1.0);
            }
            fragment float4 copyFragment(
                PostOut in [[stage_in]],
                texture2d<float> tex [[texture(0)]]) {
                constexpr sampler linearSampler(
                    mag_filter::linear, min_filter::linear,
                    address::clamp_to_edge);
                return tex.sample(linearSampler, in.uv);
            }
            // Composite: MSAA resolve by sample averaging, SSAO
            // multiply (subtle), two-level bloom add for the neon
            // night look.
            fragment float4 compositeFragment(
                PostOut in [[stage_in]],
                constant PostUniforms& u [[buffer(1)]],
                texture2d_ms<float, access::read> scene
                    [[texture(0)]],
                texture2d<float> aoTex [[texture(1)]],
                texture2d<float> bloomQuarter [[texture(2)]],
                texture2d<float> bloomEighth [[texture(3)]]) {
                constexpr sampler linearSampler(
                    mag_filter::linear, min_filter::linear,
                    address::clamp_to_edge);
                uint2 coord = min(uint2(in.position.xy),
                                  uint2(u.size.xy) - 1);
                uint samples = scene.get_num_samples();
                float3 color = float3(0.0);
                for (uint s = 0; s < samples; ++s) {
                    color += scene.read(coord, s).rgb;
                }
                color /= float(samples);
                float ao = aoTex.sample(linearSampler, in.uv).r;
                // Ternary, not mix(...,0): a stale AO texture may
                // hold NaN bit patterns, and NaN * 0 is still NaN.
                color *= u.comp.x > 0.001
                    ? mix(1.0, ao, u.comp.x) : 1.0;
                float3 bloom = bloomQuarter.sample(
                    linearSampler, in.uv).rgb +
                    bloomEighth.sample(linearSampler, in.uv).rgb *
                    0.85;
                color += bloom * u.comp.y;
                return float4(color, 1.0);
            }
            """
            guard let postLibrary = try? device.makeLibrary(
                    source: postSource, options: nil),
                  let postVertex = postLibrary.makeFunction(
                    name: "postVertex")
            else { return }
            func postPipeline(
                _ fragmentName: String,
                _ format: MTLPixelFormat,
                sampleCount: Int = 1,
                depthFormat: MTLPixelFormat = .invalid)
                -> MTLRenderPipelineState?
            {
                guard let function = postLibrary.makeFunction(
                    name: fragmentName) else { return nil }
                let descriptor = MTLRenderPipelineDescriptor()
                descriptor.vertexFunction = postVertex
                descriptor.fragmentFunction = function
                descriptor.colorAttachments[0].pixelFormat = format
                descriptor.depthAttachmentPixelFormat = depthFormat
                descriptor.rasterSampleCount = sampleCount
                return try? device.makeRenderPipelineState(
                    descriptor: descriptor)
            }
            ssaoPipeline = postPipeline("ssaoFragment", .r16Float)
            aoBlurPipeline = postPipeline("aoBlurFragment", .r16Float)
            brightPipeline = postPipeline(
                "brightFragment", .rgba16Float)
            bloomBlurPipeline = postPipeline(
                "bloomBlurFragment", .rgba16Float)
            copyPipeline = postPipeline("copyFragment", .rgba16Float)
            // Composite writes the MTKView drawable: bgra8, MSAA 2x
            // like the view, depth attachment present but unused
            // (depth state always/no-write at encode time).
            compositePipeline = postPipeline(
                "compositeFragment", .bgra8Unorm, sampleCount: 2,
                depthFormat: .depth32Float)
            let samplerDescriptor = MTLSamplerDescriptor()
            samplerDescriptor.minFilter = .linear
            samplerDescriptor.magFilter = .linear
            samplerDescriptor.sAddressMode = .clampToEdge
            samplerDescriptor.tAddressMode = .clampToEdge
            postSamplerState = device.makeSamplerState(
                descriptor: samplerDescriptor)
        }

        /// (Re)creates the offscreen post targets when the drawable
        /// size changes. Returns false when allocation fails, in
        /// which case draw() uses the direct path.
        private func ensurePostTextures(width: Int, height: Int)
            -> Bool
        {
            if width == postTextureWidth &&
                height == postTextureHeight &&
                sceneColorMS != nil {
                return true
            }
            guard let device, width > 8, height > 8 else {
                return false
            }
            func target(_ format: MTLPixelFormat, _ w: Int, _ h: Int,
                        sampleCount: Int = 1) -> MTLTexture?
            {
                let descriptor = MTLTextureDescriptor
                    .texture2DDescriptor(
                        pixelFormat: format, width: max(1, w),
                        height: max(1, h), mipmapped: false)
                descriptor.usage = [.renderTarget, .shaderRead]
                descriptor.storageMode = .private
                descriptor.sampleCount = sampleCount
                return device.makeTexture(descriptor: descriptor)
            }
            let halfW = max(1, width / 2)
            let halfH = max(1, height / 2)
            let quarterW = max(1, width / 4)
            let quarterH = max(1, height / 4)
            let eighthW = max(1, width / 8)
            let eighthH = max(1, height / 8)
            guard let color = target(
                    .rgba16Float, width, height, sampleCount: 2),
                  let depth = target(
                    .depth32Float, width, height, sampleCount: 2),
                  let aoA = target(.r16Float, halfW, halfH),
                  let aoB = target(.r16Float, halfW, halfH),
                  let bloomQA = target(
                    .rgba16Float, quarterW, quarterH),
                  let bloomQB = target(
                    .rgba16Float, quarterW, quarterH),
                  let bloomEA = target(
                    .rgba16Float, eighthW, eighthH),
                  let bloomEB = target(
                    .rgba16Float, eighthW, eighthH)
            else {
                sceneColorMS = nil
                sceneDepthMS = nil
                postTextureWidth = 0
                postTextureHeight = 0
                return false
            }
            sceneColorMS = color
            sceneDepthMS = depth
            aoTextures = [aoA, aoB]
            bloomQuarterTextures = [bloomQA, bloomQB]
            bloomEighthTextures = [bloomEA, bloomEB]
            postTextureWidth = width
            postTextureHeight = height
            return true
        }

        func setTextures(_ previews: [RealTexturePreview]) {
            let key = "\(previews.count)-\(previews.reduce(0) { $0 + $1.entryIndex + $1.width })"
            guard key != textureKey, let device else { return }
            textureKey = key
            staticDirty = true
            var uploaded: [MTLTexture] = []
            var uploadedNames: [String] = []
            var uploadedScores: [Int] = []
            var uploadedIds: [UInt32] = []
            var mipGenTextures: [MTLTexture] = []
            for preview in previews.prefix(576) {
                if let uploadedTexture = uploadPreviewTexture(preview) {
                    uploaded.append(uploadedTexture.texture)
                    if uploadedTexture.needsMipGen {
                        mipGenTextures.append(uploadedTexture.texture)
                    }
                    uploadedNames.append(preview.name.uppercased())
                    uploadedScores.append(preview.validationScore)
                    uploadedIds.append(preview.resourceId)
                } else if let placeholder = makeSolidTexture(
                    red: 128, green: 128, blue: 128) {
                    // Placeholder keeps texture indices aligned
                    // with mesh.textureIndex; skipping would
                    // shift them.
                    uploaded.append(placeholder)
                    uploadedNames.append(preview.name.uppercased())
                    uploadedScores.append(0)
                    uploadedIds.append(0)
                }
            }
            if uploaded.isEmpty,
               let white = makeSolidTexture(red: 255, green: 255, blue: 255) {
                uploaded = [white]
                uploadedNames = [""]
                uploadedScores = [0]
                uploadedIds = [0]
            }
            // High-quality procedural night-city materials guarantee the
            // start view looks modern even before real textures validate;
            // validated real textures replace them by name below.
            proceduralIndices = [:]
            for kind in ["asphalt", "concrete", "brick", "plaster", "facade",
                         "shutter", "wood", "tile",
                         "paintDark", "paint"] {
                if let texture = makeProceduralTexture(kind: kind) {
                    proceduralIndices[kind] = uploaded.count
                    uploaded.append(texture)
                    uploadedNames.append("PROCEDURAL_" + kind.uppercased())
                    uploadedScores.append(100)
                    uploadedIds.append(0)
                    // Matching height-derived normal map so
                    // procedural surfaces get real relief until
                    // validated _N textures cover them.
                    if let normal = makeProceduralTexture(
                        kind: kind, normalMap: true) {
                        uploaded.append(normal)
                        uploadedNames.append(
                            "PROCEDURAL_" + kind.uppercased() + "_N")
                        uploadedScores.append(100)
                        uploadedIds.append(0)
                    }
                }
            }
            metalTextures = uploaded
            textureNames = uploadedNames
            textureScores = uploadedScores
            textureResourceIds = uploadedIds
            textureSlotByResourceId = [:]
            for (index, preview) in previews.prefix(576).enumerated()
            where preview.resourceId != 0 && index < uploaded.count {
                if textureSlotByResourceId[preview.resourceId] == nil {
                    textureSlotByResourceId[preview.resourceId] = index
                }
            }
            streamedTextureSlots = [:]
            freeTextureSlots = []
            textureSlotBytes = [Int](
                repeating: 0, count: metalTextures.count)
            streamedTextureBytes = 0
            entriesWithMissingTextures = []
            // Streamed texture slots were just wiped; resident
            // entries must decode again or their meshes keep a
            // dead diffuse slot forever.
            attemptedWantedByEntry = [:]
            if catalogStreamingActive {
                DispatchQueue.main.async { [weak self] in
                    self?.replanStreaming(force: true)
                }
            }
            normalSlotCache = [:]
            textureLastUsedFrame = [Int](
                repeating: textureFrameCounter,
                count: metalTextures.count)
            // Only RGBA uploads need generated mips; BC textures
            // carry the original stored mip chain.
            generateMipmaps(for: mipGenTextures)
        }

        /// Uploads one extracted texture. Native BC first
        /// (DXT1/3/5 blocks + stored mip chain from the temp
        /// payload: 4-8x less GPU memory than decoded RGBA and
        /// original mips instead of regenerated ones), RGBA as
        /// fallback when the device or descriptor rejects BC.
        /// BC textures must not declare .renderTarget usage or
        /// makeTexture fails (that silently killed the old BC7
        /// path too). Alpha stays original: it is the specular
        /// mask; discard is gated by color.a in the shader.
        private func uploadPreviewTexture(
            _ preview: RealTexturePreview
        ) -> (texture: MTLTexture, needsMipGen: Bool)? {
            guard let device, preview.width >= 4,
                  preview.height >= 4 else { return nil }
            if let bc = preview.bcData, preview.bcFormat >= 1,
               preview.bcFormat <= 3,
               device.supportsFamily(.apple7) {
                let blockBytes = preview.bcFormat == 1 ? 8 : 16
                // Count stored mip levels from the payload size.
                var levels = 0
                var remaining = bc.count
                var levelWidth = preview.width
                var levelHeight = preview.height
                while remaining > 0 {
                    let levelBytes = ((levelWidth + 3) / 4) *
                        ((levelHeight + 3) / 4) * blockBytes
                    guard remaining >= levelBytes else { break }
                    remaining -= levelBytes
                    levels += 1
                    if levelWidth == 1 && levelHeight == 1 { break }
                    levelWidth = max(1, levelWidth / 2)
                    levelHeight = max(1, levelHeight / 2)
                }
                if levels >= 1 {
                    let descriptor = MTLTextureDescriptor
                        .texture2DDescriptor(
                            pixelFormat: preview.bcFormat == 1
                                ? .bc1_rgba
                                : preview.bcFormat == 2
                                    ? .bc2_rgba : .bc3_rgba,
                            width: preview.width,
                            height: preview.height,
                            mipmapped: levels > 1)
                    descriptor.mipmapLevelCount = levels
                    descriptor.usage = .shaderRead
                    descriptor.storageMode = .shared
                    if let texture = device.makeTexture(
                        descriptor: descriptor) {
                        var offset = 0
                        var width = preview.width
                        var height = preview.height
                        bc.withUnsafeBytes { buffer in
                            guard let base = buffer.baseAddress
                            else { return }
                            for level in 0..<levels {
                                let bytesPerRow =
                                    ((width + 3) / 4) * blockBytes
                                texture.replace(
                                    region: MTLRegionMake2D(
                                        0, 0, width, height),
                                    mipmapLevel: level,
                                    withBytes: base.advanced(
                                        by: offset),
                                    bytesPerRow: bytesPerRow)
                                offset += bytesPerRow *
                                    ((height + 3) / 4)
                                width = max(1, width / 2)
                                height = max(1, height / 2)
                            }
                        }
                        return (texture, false)
                    }
                }
            }
            if let bc7 = preview.bc7Data {
                let descriptor = MTLTextureDescriptor
                    .texture2DDescriptor(
                        pixelFormat: .bc7_rgbaUnorm,
                        width: preview.width,
                        height: preview.height, mipmapped: false)
                descriptor.usage = .shaderRead
                descriptor.storageMode = .shared
                if let texture = device.makeTexture(
                    descriptor: descriptor) {
                    bc7.withUnsafeBytes { buffer in
                        guard let base = buffer.baseAddress
                        else { return }
                        texture.replace(
                            region: MTLRegionMake2D(
                                0, 0, preview.width,
                                preview.height),
                            mipmapLevel: 0, withBytes: base,
                            bytesPerRow: ((preview.width + 3) / 4)
                                * 16)
                    }
                    return (texture, false)
                }
            }
            guard let rgba = preview.rgbaData,
                  rgba.count >= preview.width * preview.height * 4
            else { return nil }
            let descriptor = MTLTextureDescriptor
                .texture2DDescriptor(
                    pixelFormat: .rgba8Unorm,
                    width: preview.width, height: preview.height,
                    mipmapped: true)
            descriptor.usage = [.shaderRead, .renderTarget]
            descriptor.storageMode = .shared
            guard let texture = device.makeTexture(
                descriptor: descriptor) else { return nil }
            rgba.withUnsafeBytes { buffer in
                guard let base = buffer.baseAddress else { return }
                texture.replace(
                    region: MTLRegionMake2D(
                        0, 0, preview.width, preview.height),
                    mipmapLevel: 0, withBytes: base,
                    bytesPerRow: preview.width * 4)
            }
            return (texture, true)
        }

        /// Normal-map slot paired with a diffuse slot by name
        /// (TF_B_024_D -> TF_B_024_N). RealMesh carries only the
        /// diffuse texture id (material slot 0xDCE06689); the
        /// normal slot 0xADBE1A5A texture shares the diffuse stem
        /// in the census of Characters.big/Game.big, so name
        /// pairing recovers it whenever _N textures are in the
        /// pool. -1 = no normal map (flat fallback is bound).
        private func normalSlot(forDiffuseSlot slot: Int) -> Int {
            if let cached = normalSlotCache[slot] { return cached }
            var result = -1
            if slot >= 0, slot < textureNames.count {
                let name = textureNames[slot]
                var candidates: [String] = []
                for suffix in ["_D_HD", "_DC", "_DD", "_D", "_CT",
                               "_T", "_M", "_B"]
                where name.hasSuffix(suffix) {
                    candidates.append(
                        String(name.dropLast(suffix.count)) + "_N")
                }
                candidates.append(name + "_N")
                for candidate in candidates {
                    if let index = textureNames.firstIndex(
                        of: candidate) {
                        result = index
                        break
                    }
                }
            }
            normalSlotCache[slot] = result
            return result
        }

        private func normalTexture(
            forDiffuseSlot slot: Int) -> MTLTexture
        {
            let normal = normalSlot(forDiffuseSlot: slot)
            if normal >= 0, normal < metalTextures.count {
                return metalTextures[normal]
            }
            // Flat tangent-space normal; never the white texture
            // (1,1,1) would decode as a strong DXT5nm tilt.
            return flatNormalTexture ?? metalTextures[0]
        }

        private func proceduralIndex(_ kind: String) -> Int {
            proceduralIndices[kind] ?? 0
        }

        /// Specular/normal maps are alpha-packed and render magenta;
        /// they must never be used as diffuse, fallback or ground.
        private func isDiffuseName(_ name: String) -> Bool {
            !(name.hasSuffix("_S") || name.hasSuffix("_N") ||
              name.contains("_S_") || name.contains("_N_") ||
              name.contains("SPEC") || name.contains("NORMAL"))
        }

        private func mappedTextureValid(
            _ index: Int, diffuseId: UInt32 = 0) -> Bool
        {
            guard index >= 0, index < textureScores.count,
                  index < textureNames.count,
                  isDiffuseName(textureNames[index])
            else { return false }
            // Score gate only for name-based picks. An
            // id-matched diffuse is the mesh's own texture by
            // construction; rejecting it for score 60-64 (the
            // importer's own validated threshold is 60) left
            // grey slabs where the real texture was resident.
            if diffuseId == 0 && textureScores[index] < 65 {
                return false
            }
            // Index alone is not identity: pool churn / the
            // 576-slot initial cap can leave a mesh index
            // pointing at a procedural or foreign slot (red
            // brick NPC). The slot must carry this mesh's
            // diffuse resource id.
            if diffuseId != 0 {
                return index < textureResourceIds.count &&
                    textureResourceIds[index] == diffuseId
            }
            return (textureResourceIds.indices.contains(index) &&
                    textureResourceIds[index] != 0) ||
                !textureNames[index].hasPrefix("PROCEDURAL_")
        }

        /// Diffuse slot for a mesh: streamed slot by resource
        /// id first (textures arriving after the mesh), then
        /// the extraction-time index if it still matches.
        private func diffuseSlot(for mesh: RealMesh) -> Int {
            if mesh.diffuseTextureId != 0,
               let slot = textureSlotByResourceId[
                   mesh.diffuseTextureId],
               mappedTextureValid(slot,
                                  diffuseId: mesh.diffuseTextureId) {
                return slot
            }
            return mappedTextureValid(
                mesh.textureIndex,
                diffuseId: mesh.diffuseTextureId)
                ? mesh.textureIndex : -1
        }

        /// Only validated real _D textures cover the city; otherwise a
        /// procedural material is used - never _S/_N magenta noise.
        private func namedTexture(_ keywords: [String],
                                  procedural: String) -> Int {
            // Exact name first: "RDS_ASPHALT001_D" must not
            // resolve to a _D_HD/_DC variant or an unrelated
            // texture that merely contains the keyword, which
            // put wrong (blurry/blue) materials on the ground.
            for keyword in keywords {
                if let index = textureNames.indices.first(where: {
                    textureNames[$0] == keyword &&
                    mappedTextureValid($0)
                }) {
                    return index
                }
            }
            for keyword in keywords {
                if let index = textureNames.indices.first(where: {
                    textureNames[$0].contains(keyword) &&
                    !textureNames[$0].hasPrefix("PROCEDURAL_") &&
                    mappedTextureValid($0)
                }) {
                    return index
                }
            }
            return proceduralIndex(procedural)
        }

        private func generateMipmaps(for textures: [MTLTexture]) {
            guard let queue,
                  let commandBuffer = queue.makeCommandBuffer(),
                  let blit = commandBuffer.makeBlitCommandEncoder()
            else { return }
            for texture in textures where texture.mipmapLevelCount > 1 {
                blit.generateMipmaps(for: texture)
            }
            blit.endEncoding()
            commandBuffer.commit()
        }

        /// Deterministic 256x256 procedural materials: wet asphalt,
        /// concrete, brick, plaster, window facade, neon signs, shutter,
        /// wood, tile and car paint.
        private func makeProceduralTexture(
            kind: String, normalMap: Bool = false) -> MTLTexture? {
            guard let device else { return nil }
            let size = 256
            var pixels = [UInt8](repeating: 255, count: size * size * 4)
            func hash(_ x: Int, _ y: Int) -> Int {
                var value = (x &* 374761393) &+ (y &* 668265263)
                value = (value ^ (value >> 13)) &* 1274126177
                return (value ^ (value >> 16)) & 0xFF
            }
            func setPixel(_ x: Int, _ y: Int, _ r: Int, _ g: Int, _ b: Int) {
                let offset = (y * size + x) * 4
                pixels[offset] = UInt8(max(0, min(255, r)))
                pixels[offset + 1] = UInt8(max(0, min(255, g)))
                pixels[offset + 2] = UInt8(max(0, min(255, b)))
                pixels[offset + 3] = 255
            }
            for y in 0..<size {
                for x in 0..<size {
                    let noise = hash(x, y) % 28 - 14
                    let grain = hash(x / 4, y / 4) % 20 - 10
                    switch kind {
                    case "asphalt":
                        // Neutral mid-grey asphalt with aggregate
                        // speckle, patch rectangles and slab joints
                        // (2.5: was 34,36,42 - blue-black and smooth
                        // at street scale).
                        let crack = (x + y * 3) % 97 == 0 ? -22 : 0
                        let speckle = hash(x, y) % 11 == 0 ? 34
                            : (hash(x, y) % 13 == 0 ? -26 : 0)
                        let patch = hash(x / 64, y / 64) % 24 - 12
                        let joint = x % 128 == 0 || y % 128 == 0
                            ? -18 : 0
                        let base = 64 + noise + grain + crack +
                            speckle + patch + joint
                        setPixel(x, y, base, base + 1, base + 4)
                    case "concrete":
                        let joint = x % 64 == 0 || y % 64 == 0 ? -30 : 0
                        setPixel(x, y, 118 + noise + grain + joint,
                                 120 + noise + grain + joint,
                                 124 + noise + grain + joint)
                    case "brick":
                        let row = y / 16
                        let offsetX = row % 2 == 0 ? 0 : 32
                        let mortar = y % 16 == 0 || (x + offsetX) % 64 == 0
                        if mortar {
                            setPixel(x, y, 150 + noise, 142 + noise, 132 + noise)
                        } else {
                            setPixel(x, y, 128 + noise + grain, 62 + noise,
                                     48 + noise)
                        }
                    case "plaster":
                        // Cooler, less saturated (2.5: 172,158,138
                        // made every unmapped wall a beige slab).
                        let stain = hash(x / 32, y / 32) % 36 - 18
                        let streak = hash(x / 8, 0) % 16 - 8
                        setPixel(x, y, 154 + noise + stain + streak,
                                 150 + noise + stain + streak,
                                 142 + noise + stain)
                    case "facade":
                        let windowX = x % 42, windowY = y % 52
                        let inWindow = windowX > 8 && windowX < 34 &&
                            windowY > 10 && windowY < 42
                        if inWindow {
                            let lit = hash(x / 42, y / 52) % 3 != 0
                            if lit {
                                setPixel(x, y, 235, 196, 120)
                            } else {
                                setPixel(x, y, 26, 38, 56)
                            }
                        } else {
                            setPixel(x, y, 104 + noise + grain,
                                     96 + noise + grain, 88 + noise + grain)
                        }
                    case "shutter":
                        let slat = y % 12 < 3 ? -42 : 0
                        setPixel(x, y, 96 + noise + slat, 104 + noise + slat,
                                 112 + noise + slat)
                    case "wood":
                        let plank = x % 36 == 0 ? -36 : 0
                        let ring = Int(sin(Double(y) * 0.35 +
                            Double(hash(x / 36, 0) % 10)) * 12)
                        setPixel(x, y, 122 + noise + ring + plank,
                                 84 + noise + ring + plank,
                                 52 + noise + plank)
                    case "tile":
                        let grout = x % 32 == 0 || y % 32 == 0
                        if grout {
                            setPixel(x, y, 70, 74, 78)
                        } else {
                            setPixel(x, y, 168 + noise, 178 + noise,
                                     180 + noise)
                        }
                    case "paint":
                        // Near-white metallic paint swatch: the
                        // original V_PAINT01_D is a 16x16 white
                        // texture and the car colour is a material
                        // tint, so paint = white x colour. The old
                        // dark paintDark fallback multiplied the
                        // colour into a blue/grey block.
                        let flake = hash(x, y) % 9 == 0 ? 18 : 0
                        setPixel(x, y, 232 + grain + flake,
                                 234 + grain + flake,
                                 238 + grain + flake)
                    default: // paintDark: neutral graphite car paint
                        // with metallic flake (2.5: was blue-black,
                        // read as a blue box on unmapped car parts).
                        let flake = hash(x, y) % 9 == 0 ? 26 : 0
                        setPixel(x, y, 54 + grain + flake,
                                 56 + grain + flake,
                                 60 + grain + flake)
                    }
                }
            }
            if normalMap {
                // Height (smoothed luminance) -> tangent-space
                // normal. Brick mortar is brighter than brick, so
                // its height is inverted to recess the joints.
                let strength: Float = kind == "brick" ||
                    kind == "tile" ? 2.2
                    : kind == "paintDark" || kind == "facade" ||
                      kind == "asphalt" ? 0.6 : 1.2
                let sign: Float = kind == "brick" ? -1 : 1
                func height(_ x: Int, _ y: Int) -> Float {
                    var sum: Float = 0
                    for dy in -1...1 {
                        for dx in -1...1 {
                            let wrappedX = (x + dx + size) % size
                            let wrappedY = (y + dy + size) % size
                            let offset = (wrappedY * size +
                                          wrappedX) * 4
                            sum += (Float(pixels[offset]) +
                                    Float(pixels[offset + 1]) +
                                    Float(pixels[offset + 2])) / 765
                        }
                    }
                    return sign * sum / 9
                }
                var normalPixels = pixels
                for y in 0..<size {
                    for x in 0..<size {
                        let gradientX = (height(x + 1, y) -
                                         height(x - 1, y)) * strength
                        let gradientY = (height(x, y + 1) -
                                         height(x, y - 1)) * strength
                        var normal = SIMD3<Float>(
                            -gradientX, gradientY, 1)
                        normal /= simd_length(normal)
                        let offset = (y * size + x) * 4
                        normalPixels[offset] = UInt8(max(0, min(255,
                            (normal.x * 0.5 + 0.5) * 255)))
                        normalPixels[offset + 1] = UInt8(max(0, min(255,
                            (normal.y * 0.5 + 0.5) * 255)))
                        normalPixels[offset + 2] = UInt8(max(0, min(255,
                            (normal.z * 0.5 + 0.5) * 255)))
                        normalPixels[offset + 3] = 255
                    }
                }
                pixels = normalPixels
            }
            let descriptor = MTLTextureDescriptor.texture2DDescriptor(
                pixelFormat: .rgba8Unorm, width: size, height: size,
                mipmapped: true)
            descriptor.usage = [.shaderRead, .renderTarget]
            descriptor.storageMode = .shared
            guard let texture = device.makeTexture(descriptor: descriptor)
            else { return nil }
            pixels.withUnsafeBytes { buffer in
                if let base = buffer.baseAddress {
                    texture.replace(
                        region: MTLRegionMake2D(0, 0, size, size),
                        mipmapLevel: 0, withBytes: base,
                        bytesPerRow: size * 4)
                }
            }
            return texture
        }

        func setMeshes(_ meshes: [RealMesh]) {
            let key = "\(meshes.count)-\(meshes.reduce(0) { $0 + $1.entryIndex + $1.vertexCount })"
            guard key != meshKey else { return }
            meshKey = key
            // Preserve streamed city meshes: replacing the array
            // with the extraction set while entries stay
            // resident left permanent holes in the city.
            func meshKeyOf(_ mesh: RealMesh) -> String {
                "\(mesh.archivePath)#\(mesh.entryIndex)#" +
                "\(mesh.name)#\(mesh.resourceId)"
            }
            let newKeys = Set(meshes.map(meshKeyOf))
            let preserved = realMeshes.filter {
                $0.archivePath.lowercased().contains("game") &&
                !newKeys.contains(meshKeyOf($0))
            }
            realMeshes = meshes + preserved
            residentMeshKeys = Set(realMeshes.map(meshKeyOf))
            staticDirty = true
        }

        func setScenes(_ scenes: [SceneData]) {
            let key = "\(scenes.count)-\(scenes.reduce(0) { $0 + $1.instances.count })"
            guard key != sceneKey else { return }
            sceneKey = key
            // Explicit slice: entry 1496 placement + 2033 merged
            // geo. Max/min instance count would silently switch
            // scenes if another NIGHTMARKET scene is extracted.
            scene = scenes.first { $0.entryIndex == 1496 }
                ?? scenes.max { $0.instances.count < $1.instances.count }
            geoScene = scenes.first { $0.entryIndex == 2033 }
            let extractedScenes = scenes.filter {
                $0.worldBBox.count == 6
            }
            let extractedKeys = Set(extractedScenes.map {
                "\($0.entryIndex)#\($0.name)"
            })
            allScenes = extractedScenes + allScenes.filter {
                !extractedKeys.contains(
                    "\($0.entryIndex)#\($0.name)")
            }
            sceneLod = [UInt8](repeating: 3, count: allScenes.count)
            residentEntries = Set(allScenes.map { $0.entryIndex })
            for mesh in realMeshes
            where mesh.archivePath.lowercased().contains("game") {
                residentEntries.insert(mesh.entryIndex)
            }
            lastPlanGamePos = SIMD2(1e9, 1e9)
            replanStreaming(force: true)
            staticDirty = true
            if sceneActive && !sceneActivated {
                sceneActivated = true
                player = SIMD3(0, 0, 0)
                spawnValidationPending = true
                spawnAnchor = player
                // Spawn looks south-west down the market street
                // (stalls west, render z +5..+30); the default yaw
                // faced a storefront wall 7 m ahead. Verified in
                // the offline preview render.
                facing = -0.35
                input.cameraYaw = Float.pi - 0.35
                cameraYawSmooth = Float.pi - 0.35
                cameraPitchSmooth = 0.16
                cameraDistanceSmooth = 4.3
                input.cameraPitch = 0.16
                input.cameraDistance = 4.3
                driveCar = SIMD3(6, 0, 10)
                carZ = -30
                input.infoText =
                    "North Point Night Market — echtes Sleeping Dogs, Original-Platzierung."
                input.missionText = "Erkunde den Night Market"
            }
        }

        /// Full city catalog + on-demand decoder (1.9.0). Flattened
        /// planner arrays are built once; replans marshal pointers.
        func setCatalog(
            _ newCatalog: CityCatalogData,
            streamer: ((Int, Set<UInt32>?) -> StreamedCityEntry?)?)
        {
            let key = "\(newCatalog.scenes.count)#\(newCatalog.meshEntryById.count)#\(newCatalog.gameBigRelativePath)#\(streamer != nil)"
            guard key != catalogKey else { return }
            catalogKey = key
            catalog = newCatalog
            cityStreamer = streamer
            catalogLod = [UInt8](repeating: 3,
                                  count: catalog.scenes.count)
            catalogSceneEntries = catalog.scenes.map {
                Int32(clamping: $0.entryIndex)
            }
            catalogBBoxes = catalog.scenes.flatMap { scene in
                scene.worldBBox.count == 6
                    ? scene.worldBBox
                    : [Float](repeating: 0, count: 6)
            }
            catalogCounts = catalog.scenes.map {
                Int32(clamping: $0.instanceCount)
            }
            let baseNames = Set(catalog.scenes.map { $0.name }
                .filter { !$0.hasSuffix("__NIGHT") &&
                    !$0.hasSuffix("__FESTIVAL") })
            catalogVariantFlags = catalog.scenes.map { scene in
                for suffix in ["__NIGHT", "__FESTIVAL"]
                where scene.name.hasSuffix(suffix) {
                    let base = String(
                        scene.name.dropLast(suffix.count))
                    if baseNames.contains(base) { return 1 }
                }
                return 0
            }
            catalogRefOffsets = [0]
            catalogRefIds = []
            for scene in catalog.scenes {
                catalogRefIds.append(contentsOf: scene.refModelIds)
                catalogRefOffsets.append(
                    Int32(clamping: catalogRefIds.count))
            }
            let meshPairs = catalog.meshEntryById.compactMap {
                key, entry -> (UInt32, Int32)? in
                guard let id = UInt32(key) else { return nil }
                return (id, Int32(clamping: entry))
            }.sorted { $0.0 < $1.0 }
            catalogMeshIds = meshPairs.map { $0.0 }
            catalogMeshEntries = meshPairs.map { $0.1 }
            meshEntryByIdUInt = Dictionary(
                meshPairs.map { ($0.0, Int($0.1)) },
                uniquingKeysWith: { first, _ in first })
            lastPlanGamePos = SIMD2(1e9, 1e9)
            if sceneActive { replanStreaming(force: true) }
        }

        private var catalogStreamingActive: Bool {
            catalog.isComplete && cityStreamer != nil
        }

        /// Entry-level replan over the full catalog: active cells,
        /// prefetch loads (nearest first, capped in C++) and
        /// evictions beyond the hysteresis radius.
        private func replanCatalogStreaming(gamePos: SIMD2<Float>) {
            let sceneCount = catalog.scenes.count
            guard sceneCount > 0 else { return }
            let was: [UInt8] = catalogLod.map { $0 < 3 ? 1 : 0 }
            var lod = [UInt8](repeating: 3, count: sceneCount)
            var loadBuffer = [Int32](repeating: 0, count: 64)
            var unloadBuffer = [Int32](
                repeating: 0, count: max(residentEntries.count, 1))
            var loadCount: Int32 = 0
            var unloadCount: Int32 = 0
            let resident = residentEntries.sorted().map {
                Int32(clamping: $0)
            }
            let active = catalogVariantFlags.withUnsafeBufferPointer { variantPtr in
              catalogSceneEntries.withUnsafeBufferPointer { entriesPtr in
                catalogBBoxes.withUnsafeBufferPointer { bboxPtr in
                    catalogCounts.withUnsafeBufferPointer { countsPtr in
                        catalogRefOffsets.withUnsafeBufferPointer { offsetsPtr in
                            catalogRefIds.withUnsafeBufferPointer { refsPtr in
                                catalogMeshIds.withUnsafeBufferPointer { meshIdsPtr in
                                    catalogMeshEntries.withUnsafeBufferPointer { meshEntriesPtr in
                                        was.withUnsafeBufferPointer { wasPtr in
                                            resident.withUnsafeBufferPointer { residentPtr in
                                                lod.withUnsafeMutableBufferPointer { lodPtr in
                                                    loadBuffer.withUnsafeMutableBufferPointer { loadPtr in
                                                        unloadBuffer.withUnsafeMutableBufferPointer { unloadPtr in
                                                            sdiePlanEntryStreaming(
                                                                entriesPtr.baseAddress,
                                                                bboxPtr.baseAddress,
                                                                countsPtr.baseAddress,
                                                                offsetsPtr.baseAddress,
                                                                refsPtr.baseAddress,
                                                                Int32(sceneCount),
                                                                meshIdsPtr.baseAddress,
                                                                meshEntriesPtr.baseAddress,
                                                                Int32(catalogMeshIds.count),
                                                                wasPtr.baseAddress,
                                                                variantPtr.baseAddress,
                                                                residentPtr.baseAddress,
                                                                Int32(resident.count),
                                                                gamePos.x, gamePos.y,
                                                                lodPtr.baseAddress,
                                                                loadPtr.baseAddress,
                                                                &loadCount,
                                                                unloadPtr.baseAddress,
                                                                &unloadCount)
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
              }
            }
            guard active >= 0 else { return }
            if lod != catalogLod {
                catalogLod = lod
                staticDirty = true
            }
            syncSceneLodFromCatalog()
            // District label follows the nearest active catalog cell.
            if let nearest = catalog.scenes.indices
                .filter({ catalogLod[$0] < 3 })
                .min(by: {
                    catalogDistance(catalog.scenes[$0], gamePos) <
                    catalogDistance(catalog.scenes[$1], gamePos)
                }) {
                let name = catalog.scenes[nearest].name
                if !name.isEmpty && name != input.districtName {
                    input.districtName = name
                }
            }
            for index in 0..<Int(unloadCount) {
                evictEntry(Int(unloadBuffer[index]))
            }
            guard let streamer = cityStreamer else { return }
            // Wanted meshes per entry in ONE pass over active
            // cells (was: full catalog scan per load entry on
            // the main thread, 44x per plan).
            var wantedByEntry: [Int: Set<UInt32>] = [:]
            for (index, scene) in catalog.scenes.enumerated()
            where catalogLod[index] < 3 {
                if wantedByEntry[scene.entryIndex] == nil {
                    wantedByEntry[scene.entryIndex] = []
                }
                for refId in scene.refModelIds {
                    if let entry = meshEntryByIdUInt[refId] {
                        wantedByEntry[entry, default: []]
                            .insert(refId)
                    }
                }
            }
            var queued = 0
            func queueEntry(_ entryIndex: Int) {
                guard queued < 44,
                      !pendingEntries.contains(entryIndex),
                      elapsed >= (failedEntryUntil[entryIndex] ?? 0)
                else { return }
                let wanted = wantedByEntry[entryIndex] ?? []
                // Resident entries reload only for meshes not
                // yet attempted (neighbouring cell needs more
                // of this entry, or textures were wiped).
                if residentEntries.contains(entryIndex),
                   wanted.isSubset(
                       of: attemptedWantedByEntry[entryIndex]
                           ?? []) {
                    return
                }
                queued += 1
                pendingEntries.insert(entryIndex)
                streamQueue.async { [weak self] in
                    let streamed = streamer(entryIndex, wanted)
                    DispatchQueue.main.async {
                        guard let self else { return }
                        self.pendingEntries.remove(entryIndex)
                        if let streamed {
                            self.mergeStreamedEntry(
                                streamed, wanted: wanted)
                        } else {
                            // Decode failure must not stall the
                            // drain loop or retry every plan.
                            self.failedEntryUntil[entryIndex] =
                                self.elapsed + 30
                        }
                        if self.pendingEntries.isEmpty
                            && !self.streamDrainScheduled {
                            self.streamDrainScheduled = true
                            DispatchQueue.main.asyncAfter(
                                deadline: .now() + 0.4) {
                                self.streamDrainScheduled = false
                                self.replanStreaming(force: true)
                            }
                        }
                    }
                }
            }
            for index in 0..<Int(loadCount) {
                queueEntry(Int(loadBuffer[index]))
            }
            // Active entries the planner already considers
            // resident but that owe meshes/textures.
            for entryIndex in wantedByEntry.keys.sorted() {
                queueEntry(entryIndex)
            }
        }

        private func catalogDistance(
            _ scene: CatalogSceneData, _ gamePos: SIMD2<Float>) -> Float
        {
            guard scene.worldBBox.count == 6 else { return 1e9 }
            let dx = max(scene.worldBBox[0] - gamePos.x, 0,
                         gamePos.x - scene.worldBBox[3])
            let dy = max(scene.worldBBox[1] - gamePos.y, 0,
                         gamePos.y - scene.worldBBox[4])
            return sqrt(dx * dx + dy * dy)
        }

        private func syncSceneLodFromCatalog() {
            var lodBySceneKey: [String: UInt8] = [:]
            for (index, scene) in catalog.scenes.enumerated() {
                lodBySceneKey["\(scene.entryIndex)#\(scene.name)"] =
                    catalogLod[index]
            }
            // Unknown under catalog streaming = culled, not
            // near: defaulting to 0 rendered extracted scenes
            // the catalog planner never activated (double
            // placement over the streamed cell).
            let synced = allScenes.map {
                lodBySceneKey["\($0.entryIndex)#\($0.name)"] ?? 3
            }
            if synced != sceneLod {
                sceneLod = synced
                staticDirty = true
            }
        }

        /// Coalesced replan after streaming state changes
        /// (drain finished, texture slot freed, ...).
        private func scheduleStreamReplan() {
            guard !streamDrainScheduled else { return }
            streamDrainScheduled = true
            DispatchQueue.main.asyncAfter(deadline: .now() + 0.4) {
                [weak self] in
                guard let self else { return }
                self.streamDrainScheduled = false
                self.replanStreaming(force: true)
            }
        }

        /// A texture slot just freed: entries whose diffuse
        /// could not enter the pool get their attempted mark
        /// cleared and stream again on the next plan.
        private func noteTextureSlotFreed() {
            if !entriesWithMissingTextures.isEmpty {
                for entry in entriesWithMissingTextures {
                    attemptedWantedByEntry.removeValue(forKey: entry)
                }
                entriesWithMissingTextures = []
            }
            scheduleStreamReplan()
        }

        /// Normal-slot cache invalidation without wiping every
        /// pairing on each streamed entry (that made rebuilds
        /// rescan the whole texture name list per group).
        /// evictedSlot >= 0 drops pairings pointing at it;
        /// negative results always drop (a _N may have arrived).
        private func invalidateNormalSlotCache(evictedSlot: Int = -1) {
            normalSlotCache = normalSlotCache.filter {
                $0.value >= 0 && $0.value != evictedSlot &&
                $0.key != evictedSlot
            }
        }

        /// Merges one decoded entry: textures into the slot pool,
        /// meshes/scenes into residency. Main thread only.
        private func mergeStreamedEntry(
            _ streamed: StreamedCityEntry,
            wanted: Set<UInt32> = [])
        {
            residentEntries.insert(streamed.entryIndex)
            attemptedWantedByEntry[streamed.entryIndex] =
                (attemptedWantedByEntry[streamed.entryIndex]
                    ?? []).union(wanted)
            // Diffuse first, _N siblings last: under pool
            // pressure a missing normal map is invisible, a
            // missing diffuse is a grey slab.
            let orderedTextures = streamed.textures.sorted {
                let leftNormal = $0.name.uppercased()
                    .hasSuffix("_N") ? 1 : 0
                let rightNormal = $1.name.uppercased()
                    .hasSuffix("_N") ? 1 : 0
                return leftNormal < rightNormal
            }
            var missingTexture = false
            for texture in orderedTextures
            where texture.resourceId != 0 &&
                textureSlotByResourceId[texture.resourceId] == nil {
                if let slot = uploadStreamedTexture(texture) {
                    textureSlotByResourceId[texture.resourceId] = slot
                    streamedTextureSlots[slot] = (
                        texture.resourceId, streamed.entryIndex)
                } else if texture.width >= 4 && texture.height >= 4 &&
                            texture.width <= 2048 &&
                            texture.height <= 2048 {
                    // Valid texture, pool full: retry when a
                    // slot frees instead of marking attempted
                    // and keeping the grey fallback forever.
                    missingTexture = true
                }
            }
            if missingTexture {
                entriesWithMissingTextures.insert(streamed.entryIndex)
            } else {
                entriesWithMissingTextures.remove(streamed.entryIndex)
            }
            for var mesh in streamed.meshes {
                let key = "\(mesh.archivePath)#\(mesh.entryIndex)#\(mesh.name)#\(mesh.resourceId)"
                guard residentMeshKeys.insert(key).inserted
                else { continue }
                mesh.paletteBoneNames = []
                mesh.skinData = Data()
                mesh.textureIndex =
                    textureSlotByResourceId[mesh.diffuseTextureId] ?? -1
                realMeshes.append(mesh)
            }
            // Meshes whose diffuse just arrived resolve it via
            // diffuseSlot(for:) at material time; no O(n) scan
            // over all resident meshes per merged entry.
            for scene in streamed.scenes
            where !allScenes.contains(where: {
                $0.entryIndex == scene.entryIndex && $0.name == scene.name
            }) {
                allScenes.append(scene)
            }
            syncSceneLodFromCatalog()
            staticDirty = true
            invalidateNormalSlotCache()
        }

        /// Evicts one far-away entry: its scenes, game meshes and
        /// streamed texture slots (reused by later loads).
        private func evictEntry(_ entryIndex: Int) {
            guard residentEntries.contains(entryIndex),
                  !pendingEntries.contains(entryIndex) else { return }
            residentEntries.remove(entryIndex)
            attemptedWantedByEntry.removeValue(forKey: entryIndex)
            allScenes.removeAll { $0.entryIndex == entryIndex }
            let removedMeshes = realMeshes.filter {
                $0.entryIndex == entryIndex &&
                $0.archivePath.lowercased().contains("game")
            }
            for mesh in removedMeshes {
                residentMeshKeys.remove(
                    "\(mesh.archivePath)#\(mesh.entryIndex)#" +
                    "\(mesh.name)#\(mesh.resourceId)")
            }
            realMeshes.removeAll {
                $0.entryIndex == entryIndex &&
                $0.archivePath.lowercased().contains("game")
            }
            let evictedSlots = streamedTextureSlots.filter {
                $0.value.entryIndex == entryIndex
            }
            if !evictedSlots.isEmpty {
                noteTextureSlotFreed()
            }
            for (slot, info) in evictedSlots {
                if slot < textureSlotBytes.count {
                    streamedTextureBytes -= textureSlotBytes[slot]
                    textureSlotBytes[slot] = 0
                }
                invalidateNormalSlotCache(evictedSlot: slot)
                if let placeholder = makeSolidTexture(
                    red: 128, green: 128, blue: 128),
                   slot < metalTextures.count {
                    metalTextures[slot] = placeholder
                    textureNames[slot] = ""
                    textureScores[slot] = 0
                    if slot < textureResourceIds.count {
                        textureResourceIds[slot] = 0
                    }
                }
                textureSlotByResourceId.removeValue(forKey: info.resourceId)
                streamedTextureSlots.removeValue(forKey: slot)
                freeTextureSlots.append(slot)
                if slot < textureLastUsedFrame.count {
                    textureLastUsedFrame[slot] = 0
                }
            }
            syncSceneLodFromCatalog()
            staticDirty = true
            invalidateNormalSlotCache()
        }

        /// Recycles the least-recently-drawn streamed slot.
        /// Normal maps go first, then diffuse slots unused for
        /// at least ~3 s; a slot drawn recently is never taken
        /// (that was the beige-plate/stale-texture bug class).
        /// The evicted texture's meshes lose their slot and its
        /// entry leaves residency so the planner streams it
        /// back in when the player returns. Returns the freed
        /// slot, or nil when everything is in active use.
        private func evictLeastRecentlyUsedTexture(
            forNormalMap: Bool
        ) -> Int? {
            var bestSlot: Int? = nil
            var bestFrame = Int.max
            for (slot, _) in streamedTextureSlots {
                guard slot < textureNames.count,
                      slot < textureLastUsedFrame.count
                else { continue }
                let isNormal = textureNames[slot]
                    .hasSuffix("_N")
                // A normal map never evicts a diffuse texture.
                if forNormalMap && !isNormal { continue }
                let lastUsed = textureLastUsedFrame[slot]
                // Prefer normals over diffuse regardless of age.
                let rank = lastUsed - (isNormal ? 1_000_000 : 0)
                if rank < bestFrame {
                    bestFrame = rank
                    bestSlot = slot
                }
            }
            guard let slot = bestSlot,
                  let info = streamedTextureSlots[slot]
            else { return nil }
            let age = textureFrameCounter -
                textureLastUsedFrame[slot]
            let isNormal = textureNames[slot].hasSuffix("_N")
            guard isNormal || age > 180 else { return nil }
            textureSlotByResourceId.removeValue(
                forKey: info.resourceId)
            streamedTextureSlots.removeValue(forKey: slot)
            if slot < textureSlotBytes.count {
                streamedTextureBytes -= textureSlotBytes[slot]
                textureSlotBytes[slot] = 0
            }
            invalidateNormalSlotCache(evictedSlot: slot)
            // diffuseSlot(for:) validates by resource id, so
            // meshes pointing at this recycled slot fall back
            // safely without an O(n) scan here.
            attemptedWantedByEntry.removeValue(
                forKey: info.entryIndex)
            // Re-queue the entry (meshes/scenes stay; merge
            // deduplicates them) so its textures return.
            if residentEntries.contains(info.entryIndex),
               !pendingEntries.contains(info.entryIndex) {
                residentEntries.remove(info.entryIndex)
            }
            // The freed slot is reused immediately by the
            // caller; entries waiting for a diffuse retry on
            // the next plan (their attempted mark is cleared).
            noteTextureSlotFreed()
            staticDirty = true
            return slot
        }

        private func uploadStreamedTexture(
            _ preview: RealTexturePreview) -> Int?
        {
            guard preview.width >= 4, preview.height >= 4,
                  preview.width <= 2048, preview.height <= 2048,
                  let uploaded = uploadPreviewTexture(preview)
            else { return nil }
            if uploaded.needsMipGen {
                generateMipmaps(for: [uploaded.texture])
            }
            let isNormal = preview.name.uppercased()
                .hasSuffix("_N")
            // Byte budget next to the slot-count cap: BC1
            // ~0.5 B/px, BC3/BC7 ~1 B/px, RGBA 4 B/px, plus
            // the mip chain. 1600 slots alone could exceed
            // 1 GB with large BC3 maps; over budget the LRU
            // slot is recycled, and a texture that still does
            // not fit reports missing and retries when slots
            // free (mergeStreamedEntry) instead of forcing
            // memory pressure / jetsam.
            let halfBytesPerPixel: Int
            if let bc = preview.bcData, !bc.isEmpty {
                halfBytesPerPixel = preview.bcFormat == 1 ? 1 : 2
            } else if preview.bc7Data != nil {
                halfBytesPerPixel = 2
            } else {
                halfBytesPerPixel = 8
            }
            let approxBytes = preview.width * preview.height *
                halfBytesPerPixel / 2 * 4 / 3
            let byteBudget = 640 * 1024 * 1024
            func install(_ slot: Int) -> Int {
                metalTextures[slot] = uploaded.texture
                textureNames[slot] = preview.name.uppercased()
                textureScores[slot] = preview.validationScore
                if slot < textureResourceIds.count {
                    textureResourceIds[slot] = preview.resourceId
                }
                if slot < textureLastUsedFrame.count {
                    textureLastUsedFrame[slot] =
                        textureFrameCounter
                }
                while textureSlotBytes.count <= slot {
                    textureSlotBytes.append(0)
                }
                streamedTextureBytes += approxBytes -
                    textureSlotBytes[slot]
                textureSlotBytes[slot] = approxBytes
                return slot
            }
            if let slot = freeTextureSlots.popLast(),
               slot < metalTextures.count {
                if streamedTextureBytes + approxBytes <=
                        byteBudget || isNormal {
                    return install(slot)
                }
                freeTextureSlots.append(slot)
            }
            // BC-native textures cost 4-8x less GPU memory than
            // the old RGBA pool, so the cap can grow; beyond it
            // LRU recycling replaces first-come starvation.
            if metalTextures.count < 1600 &&
                streamedTextureBytes + approxBytes <= byteBudget {
                metalTextures.append(uploaded.texture)
                textureNames.append(preview.name.uppercased())
                textureScores.append(preview.validationScore)
                textureResourceIds.append(preview.resourceId)
                textureLastUsedFrame.append(textureFrameCounter)
                textureSlotBytes.append(approxBytes)
                streamedTextureBytes += approxBytes
                return metalTextures.count - 1
            }
            if let slot = evictLeastRecentlyUsedTexture(
                forNormalMap: isNormal) {
                return install(slot)
            }
            return nil
        }

        private func makeSolidTexture(red: UInt8, green: UInt8, blue: UInt8) -> MTLTexture? {
            guard let device else { return nil }
            let descriptor = MTLTextureDescriptor.texture2DDescriptor(
                pixelFormat: .rgba8Unorm, width: 1, height: 1, mipmapped: false)
            descriptor.usage = .shaderRead
            descriptor.storageMode = .shared
            guard let texture = device.makeTexture(descriptor: descriptor)
            else { return nil }
            var pixel: [UInt8] = [red, green, blue, 255]
            texture.replace(
                region: MTLRegionMake2D(0, 0, 1, 1), mipmapLevel: 0,
                withBytes: &pixel, bytesPerRow: 4)
            return texture
        }

        private func sceneBoxes() -> [Box] {
            if sceneActive {
                // FINAL RESET: no safety floor. The old 220 m
                // asphalt plate under Wei plugged streaming
                // holes with invented geometry - exactly the
                // empty slab Burhan rejected. Ground is the
                // original geo placement only; a hole now reads
                // as a streaming bug to fix, not as street.
                return []
            }
            let proceduralCycle = ["brick", "plaster", "concrete", "tile",
                                   "shutter", "wood", "facade"]
            func tex(_ index: Int) -> Int {
                proceduralIndex(proceduralCycle[abs(index) % proceduralCycle.count])
            }
            let roadTex = namedTexture(["ASPHALT","ROAD","STREET"], procedural: "asphalt")
            let pavementTex = namedTexture(["PARKPAVERS","PAVER","SIDEWALK","CONCRETE"], procedural: "concrete")
            let signTex = namedTexture(["SGN_","SHOPFRONT"], procedural: "wood")
            let lanternTex = namedTexture(["LANTERN"], procedural: "plaster")
            var boxes: [Box] = []
            // Ground, road and sidewalks.
            boxes.append(Box(center: SIMD3(0, -0.25, 0), size: SIMD3(110, 0.5, 110),
                             texture: pavementTex, color: SIMD4(0.8, 0.82, 0.85, 1),
                             solid: false, uvScale: 22))
            boxes.append(Box(center: SIMD3(0, 0.02, 0), size: SIMD3(10, 0.08, 110),
                             texture: roadTex, color: SIMD4(0.32, 0.33, 0.38, 1),
                             solid: false, uvScale: 18))
            boxes.append(Box(center: SIMD3(-7, 0.06, 0), size: SIMD3(4, 0.12, 110),
                             texture: pavementTex, color: SIMD4(1.15, 1.1, 1.0, 1),
                             solid: false, uvScale: 18))
            boxes.append(Box(center: SIMD3(7, 0.06, 0), size: SIMD3(4, 0.12, 110),
                             texture: pavementTex, color: SIMD4(1.15, 1.1, 1.0, 1),
                             solid: false, uvScale: 18))
            // Wet-looking center line and crosswalk stripes.
            for stripe in 0..<18 {
                boxes.append(Box(center: SIMD3(0, 0.09, Float(stripe) * 6 - 51),
                                 size: SIMD3(0.28, 0.03, 2.6), texture: pavementTex,
                                 color: SIMD4(1.5, 1.35, 0.55, 1), solid: false))
            }
            // Cross street (stage floor only; buildings are real meshes).
            boxes.append(Box(center: SIMD3(0, 0.03, -18), size: SIMD3(90, 0.08, 9),
                             texture: roadTex, color: SIMD4(0.36, 0.37, 0.42, 1),
                             solid: false, uvScale: 18))
            // Neon signs on poles (stage lighting, not fake buildings).
            for index in 0..<8 {
                let side: Float = index % 2 == 0 ? -9.4 : 9.4
                let z = Float(index) * 9 - 30
                boxes.append(Box(center: SIMD3(side, 2.6, z),
                                 size: SIMD3(0.16, 5.2, 0.16),
                                 texture: proceduralIndex("paintDark"),
                                 color: SIMD4(0.3, 0.3, 0.34, 1), solid: false))
                boxes.append(Box(center: SIMD3(side, 4.6, z),
                                 size: SIMD3(0.28, 3.4, 1.15),
                                 texture: signTex,
                                 color: SIMD4(1.25, 1.25, 1.25, 1),
                                 solid: false))
                boxes.append(Box(center: SIMD3(side * 0.55, 0.09, z),
                                 size: SIMD3(2.8, 0.03, 1.1),
                                 texture: signTex,
                                 color: SIMD4(0.35, 0.35, 0.38, 1),
                                 solid: false))
            }
            // Target marker pillar.
            boxes.append(Box(center: SIMD3(8, 3, -18), size: SIMD3(0.5, 6, 0.5),
                             texture: tex(3), color: SIMD4(1.6, 1.2, 0.2, 1),
                             solid: false))
            // Street lamps.
            for index in 0..<8 {
                let x: Float = index % 2 == 0 ? -5.8 : 5.8
                let z = Float(index) * 8 - 28
                boxes.append(Box(center: SIMD3(x, 2.2, z),
                                 size: SIMD3(0.18, 4.4, 0.18),
                                 texture: tex(0), color: SIMD4(0.25, 0.25, 0.28, 1)))
                boxes.append(Box(center: SIMD3(x, 4.35, z),
                                 size: SIMD3(0.72, 0.9, 0.72),
                                 texture: lanternTex,
                                 color: SIMD4(2.3, 0.75, 0.55, 1), solid: false))
            }
            // String lights across the street (catenary of emissive bulbs).
            for row in 0..<5 {
                let z = Float(row) * 14 - 26
                for bulb in 0..<13 {
                    let x = Float(bulb) * 1.55 - 9.3
                    let sag = 5.6 - (1 - pow(abs(x) / 9.6, 2)) * 0.9
                    boxes.append(Box(center: SIMD3(x, sag, z),
                                     size: SIMD3(0.22, 0.3, 0.22),
                                     texture: lanternTex,
                                     color: bulb % 2 == 0
                                        ? SIMD4(2.4, 1.5, 0.7, 1)
                                        : SIMD4(2.4, 0.8, 0.6, 1),
                                     solid: false))
                }
            }
            // Interactable door on the right sidewalk.
            let doorX: Float = 9.7 - sin(doorAngle) * 0.9
            let doorZ: Float = 4 + (1 - cos(doorAngle)) * 0.9
            boxes.append(Box(center: SIMD3(doorX, 1.5, doorZ),
                             size: SIMD3(0.22, 3, 1.8),
                             texture: tex(3), color: SIMD4(0.45, 0.2, 0.12, 1),
                             solid: !doorOpen))
            return boxes
        }

        func setAnimation(skeleton: Data?, femaleSkeleton: Data?,
                          clips: [String: Data]) {
            let animKey = (skeleton?.count ?? 0) * 100000 +
                (femaleSkeleton?.count ?? 0) +
                clips.count * 1000 +
                clips.values.reduce(0) { $0 + $1.count } % 997
            guard animKey != animationKey else { return }
            animationKey = animKey
            skeletonChunk = skeleton
            femaleSkeletonChunk = femaleSkeleton
            animationChunks = clips
            boneIndexByName = [:]
            paletteBoneCache = [:]
            guard let skeleton else { return }
            var buffer = [CChar](repeating: 0, count: 16384)
            let count = skeleton.withUnsafeBytes { bytes in
                sdieSkeletonBoneNames(
                    bytes.baseAddress?.assumingMemoryBound(to: UInt8.self),
                    bytes.count, &buffer, buffer.count)
            }
            guard count > 0 else { return }
            let names = String(cString: buffer)
                .split(separator: "\n").map(String.init)
            for (index, name) in names.enumerated() {
                boneIndexByName[name] = index
            }
        }

        func setLocalization(_ chunks: [String: Data]) {
            let key = chunks.values.reduce(0) { $0 + $1.count }
            guard key != localizationKey, !chunks.isEmpty else { return }
            localizationKey = key
            var total: Int32 = 0
            for chunk in chunks.values {
                total = chunk.withUnsafeBytes { bytes in
                    sdieLocLoad(
                        bytes.baseAddress?
                            .assumingMemoryBound(to: UInt8.self),
                        bytes.count)
                }
            }
            localizationLoaded = total > 0
        }

        /// Original German string by key hash, or fallback.
        private func loc(_ key: UInt32, _ fallback: String) -> String {
            guard localizationLoaded else { return fallback }
            var buffer = [CChar](repeating: 0, count: 512)
            let length = sdieLocLookup(key, &buffer, 512)
            return length > 0 ? String(cString: buffer) : fallback
        }

        func setRoadNetwork(_ chunk: Data?) {
            guard let chunk, chunk.count != roadChunkKey else { return }
            roadChunkKey = chunk.count
            let lanes = chunk.withUnsafeBytes { bytes in
                sdieRoadLoad(
                    bytes.baseAddress?.assumingMemoryBound(to: UInt8.self),
                    bytes.count)
            }
            roadLoaded = lanes > 0
            laneCars = []
        }

        /// Nominal ground speed of each locomotion cycle; playback
        /// rate scales so feet roughly match the player's speed.
        private func clipRate(_ clip: String) -> Float {
            switch clip {
            case "LOC_Walk_FRT_CYC": return max(moveSpeed, 0.1) / 1.7
            case "LOC_Jog_CYC": return max(moveSpeed, 0.1) / 3.6
            case "LOC_Run_CYC": return max(moveSpeed, 0.1) / 6.5
            default: return 1
            }
        }

        private func advanceAnimation(dt: Float) {
            guard skeletonChunk != nil else { return }
            let punchAge = elapsed - punchTime
            let desired: String
            if storyActive &&
                animationChunks["NIS_VENDOR_EXTORTION_INTRO_WEI"] != nil {
                desired = "NIS_VENDOR_EXTORTION_INTRO_WEI"
            } else if elapsed < playerHitUntil &&
                animationChunks["BCK_Reac_Light"] != nil {
                desired = "BCK_Reac_Light"
            } else if elapsed < dodgeUntil &&
                animationChunks["DEF_Evade_Dodge"] != nil {
                desired = "DEF_Evade_Dodge"
            } else if elapsed < grabUntil &&
                animationChunks["GRA_Trans_Ready2IdleFront_Player_GI"] != nil {
                desired = "GRA_Trans_Ready2IdleFront_Player_GI"
            } else if elapsed < blockUntil &&
                animationChunks[blockClipName] != nil {
                desired = blockClipName
            } else if punchAge >= 0 && punchAge < 0.8 &&
                moveSpeed < 3.0, let combatClip,
                animationChunks[combatClip] != nil {
                desired = combatClip
            } else if elapsed < combatUntil &&
                animationChunks["STR_Idle_Ready"] != nil {
                desired = "STR_Idle_Ready"
            } else if driving || moveSpeed < 0.15 {
                desired = "LOC_Stand_Idle"
            } else if moveSpeed < 2.6 {
                desired = "LOC_Walk_FRT_CYC"
            } else if moveSpeed < 5.6 {
                desired = "LOC_Jog_CYC"
            } else {
                desired = "LOC_Run_CYC"
            }
            if desired != animClip && animationChunks[desired] != nil {
                animPrevClip = animClip
                animPrevTime = animTime
                animClip = desired
                // Jab starts at its first frame; locomotion keeps
                // phase continuity through the crossfade.
                animTime = desired.hasPrefix("NIS_")
                    ? elapsed - storyStart
                    : desired.hasPrefix("STR_") ||
                      desired.hasPrefix("DEF_") ||
                      desired.hasPrefix("BCK_") ? 0 : animTime
                animBlend = 0
            }
            animTime += dt * clipRate(animClip)
            animPrevTime += dt * clipRate(animPrevClip ?? animClip)
            if animBlend < 1 {
                animBlend = min(1, animBlend + dt / 0.22)
                if animBlend >= 1 { animPrevClip = nil }
            }
        }

        /// Per-bone skinning matrices (12 floats each) for the
        /// current blended pose, or nil when animation data is
        /// missing (procedural fallback then applies).
        private func currentSkinMatrices() -> [Float]? {
            guard let skeletonChunk,
                  let clip = animationChunks[animClip] else { return nil }
            let prevClip = animBlend < 1 ? animPrevClip : nil
            let prevData = prevClip.flatMap { animationChunks[$0] }
            var matrices = [Float](repeating: 0, count: 256 * 12)
            var rootDuration = [Float](repeating: 0, count: 4)
            let jab = animClip.hasPrefix("STR_") || animClip.hasPrefix("DEF_") || animClip.hasPrefix("BCK_")
            let count = skeletonChunk.withUnsafeBytes { skeletonBytes in
                clip.withUnsafeBytes { clipBytes in
                    (prevData ?? Data()).withUnsafeBytes { prevBytes in
                        sdieSampleSkinMatrices(
                            skeletonBytes.baseAddress?
                                .assumingMemoryBound(to: UInt8.self),
                            skeletonBytes.count,
                            clipBytes.baseAddress?
                                .assumingMemoryBound(to: UInt8.self),
                            clipBytes.count,
                            animTime, jab ? 0 : 1,
                            prevData == nil ? nil : prevBytes.baseAddress?
                                .assumingMemoryBound(to: UInt8.self),
                            prevData?.count ?? 0,
                            animPrevTime, 1,
                            prevData == nil ? 0 : 1 - animBlend,
                            &matrices, 256, &rootDuration)
                    }
                }
            }
            guard count > 0 else { return nil }
            return Array(matrices.prefix(Int(count) * 12))
        }

        /// Identity skin matrices (bind pose) for 256 bones.
        private static let identitySkinMatrices: [Float] = {
            var matrices = [Float](repeating: 0, count: 256 * 12)
            for bone in 0..<256 {
                matrices[bone * 12] = 1
                matrices[bone * 12 + 5] = 1
                matrices[bone * 12 + 10] = 1
            }
            return matrices
        }()

        /// Skin matrices for one named clip at a time (NPC PED
        /// walk/idle, 1.9.0), no crossfade.
        private func clipSkinMatrices(
            _ clipName: String, time: Float, loop: Bool = true,
            female: Bool = false) -> [Float]?
        {
            // Female NPC meshes are authored against BasicFemale
            // (same bone names/order, female proportions); the male
            // rig stretched their fingers/arms into spikes (2.3.0
            // offline-verified with real meshes + PED clips).
            guard let skeletonChunk = female
                    ? (femaleSkeletonChunk ?? skeletonChunk)
                    : skeletonChunk,
                  let clip = animationChunks[clipName] else { return nil }
            var matrices = [Float](repeating: 0, count: 256 * 12)
            var rootDuration = [Float](repeating: 0, count: 4)
            let count = skeletonChunk.withUnsafeBytes { skeletonBytes in
                clip.withUnsafeBytes { clipBytes in
                    sdieSampleSkinMatrices(
                        skeletonBytes.baseAddress?
                            .assumingMemoryBound(to: UInt8.self),
                        skeletonBytes.count,
                        clipBytes.baseAddress?
                            .assumingMemoryBound(to: UInt8.self),
                        clipBytes.count,
                        time, loop ? 1 : 0, nil, 0, 0, 1, 0,
                        &matrices, 256, &rootDuration)
                }
            }
            guard count > 0 else { return nil }
            return Array(matrices.prefix(Int(count) * 12))
        }


        // MARK: - Real collision / ground (2.0.0)

        private func gridKey(_ x: Float, _ z: Float) -> Int {
            // Clamp before Int(): a non-finite or far-out
            // position must not trap the conversion.
            let gx = Int(min(4000, max(-4000,
                floor((x.isFinite ? x : 0) / 4)))) + 4096
            let gz = Int(min(4000, max(-4000,
                floor((z.isFinite ? z : 0) / 4)))) + 4096
            return gx * 16384 + gz
        }

        /// Grid cells overlapped by a capsule of `radius` at
        /// (x, z): centre cell plus neighbours. Querying only
        /// the centre cell missed walls whose footprint ends
        /// across a cell boundary within the capsule radius
        /// (walk-through at every 4 m grid line).
        private func gridKeysAround(x: Float, z: Float,
                                    radius: Float) -> [Int] {
            var keys: [Int] = []
            let reach = max(radius, 0.01)
            for sampleX in [x - reach, x + reach] {
                for sampleZ in [z - reach, z + reach] {
                    let key = gridKey(sampleX, sampleZ)
                    if !keys.contains(key) { keys.append(key) }
                }
            }
            let centre = gridKey(x, z)
            if !keys.contains(centre) { keys.append(centre) }
            return keys
        }

        private func rebuildCollisionGrids() {
            triangleGrid = [:]; boxGrid = [:]; groundGrid = [:]
            overflowTriangles = []
            overflowBoxes = []
            overflowGroundBoxes = []
            for (index, tri) in collisionTriangles.enumerated() {
                let loX = min(tri.a.x, tri.b.x, tri.c.x)
                let hiX = max(tri.a.x, tri.b.x, tri.c.x)
                let loZ = min(tri.a.z, tri.b.z, tri.c.z)
                let hiZ = max(tri.a.z, tri.b.z, tri.c.z)
                guard loX.isFinite, hiX.isFinite,
                      loZ.isFinite, hiZ.isFinite else { continue }
                if hiX - loX >= 40 || hiZ - loZ >= 40 ||
                    abs(loX) > 16000 || abs(hiX) > 16000 ||
                    abs(loZ) > 16000 || abs(hiZ) > 16000 {
                    overflowTriangles.append(index)
                    continue
                }
                for gx in Int(floor(loX / 4))...Int(floor(hiX / 4)) {
                    for gz in Int(floor(loZ / 4))...Int(floor(hiZ / 4)) {
                        triangleGrid[(gx + 4096) * 16384 + gz + 4096,
                                     default: []].append(index)
                    }
                }
            }
            func fill(_ boxes: [CollisionBox],
                      into grid: inout [Int: [Int]],
                      overflow: inout [Int]) {
                for (index, box) in boxes.enumerated() {
                    guard box.min.x.isFinite, box.max.x.isFinite,
                          box.min.y.isFinite, box.max.y.isFinite
                    else { continue }
                    if box.max.x - box.min.x >= 120 ||
                        box.max.y - box.min.y >= 120 ||
                        abs(box.min.x) > 16000 ||
                        abs(box.max.x) > 16000 ||
                        abs(box.min.y) > 16000 ||
                        abs(box.max.y) > 16000 {
                        overflow.append(index)
                        continue
                    }
                    for gx in Int(floor(box.min.x / 4))...Int(floor(box.max.x / 4)) {
                        for gz in Int(floor(box.min.y / 4))...Int(floor(box.max.y / 4)) {
                            grid[(gx + 4096) * 16384 + gz + 4096,
                                 default: []].append(index)
                        }
                    }
                }
            }
            fill(collisionBoxes, into: &boxGrid,
                 overflow: &overflowBoxes)
            fill(groundBoxes, into: &groundGrid,
                 overflow: &overflowGroundBoxes)
        }

        /// Highest walkable surface under (x,z) from real scene
        /// triangles and ground AABB tops, within step-up/down
        /// tolerance of the reference height. Nil = no geometry
        /// there (caller keeps the last known street level).
        private func groundHeightAt(x: Float, z: Float,
                                    referenceY: Float) -> Float? {
            guard sceneActive else { return 0 }
            guard x.isFinite, z.isFinite, referenceY.isFinite
            else { return nil }
            // Half-metre cells (1 m cells made crowd/Wei pop
            // on slopes and kerbs) and a reference bucket that
            // does not saturate at district heights. NaN in
            // the cache is a negative entry: off-geometry
            // queries used to rescan the grid every frame.
            // Reference bucket at 0.05 m: the old 0.5 m bucket
            // reused a result computed with a different
            // step-up window (surface up to 0.5 m too high/low
            // at bucket edges = kerb pop / sink).
            let cacheKey = ((Int(min(7000, max(-7000,
                                floor(x * 2)))) + 8192) * 16384 +
                            (Int(min(7000, max(-7000,
                                floor(z * 2)))) + 8192)) * 16384 +
                min(16383, max(0, Int(
                    (min(255, max(-256, referenceY)) + 256) * 20)))
            if let cached = groundHeightCache[cacheKey] {
                return cached.isNaN ? nil : cached
            }
            // Step-up is 0.45 m from the feet, never a ratchet:
            // the old reference=max(feet,lastGround-0.35) with a
            // +0.9 window over ANY flat triangle let Wei climb
            // awning/canopy triangles frame by frame into trees.
            // Only ground-role triangles/boxes lift him now.
            let reference = referenceY
            var best: Float?
            func consider(_ y: Float) {
                if y <= reference + 0.45 && y >= reference - 4.5 {
                    if best == nil || y > best! { best = y }
                }
            }
            for index in (groundGrid[gridKey(x, z)] ?? []) +
                    overflowGroundBoxes {
                let box = groundBoxes[index]
                if x >= box.min.x && x <= box.max.x &&
                    z >= box.min.y && z <= box.max.y {
                    consider(box.top)
                }
            }
            for index in (triangleGrid[gridKey(x, z)] ?? []) +
                    overflowTriangles {
                let tri = collisionTriangles[index]
                guard tri.ground else { continue }
                let a = tri.a, b = tri.b, c = tri.c
                // Only mostly-flat triangles are floors/ramps.
                let normal = simd_cross(b - a, c - a)
                let length = simd_length(normal)
                guard length > 0.0001,
                      abs(normal.y) / length > 0.55 else { continue }
                let denom = (b.z - c.z) * (a.x - c.x) +
                    (c.x - b.x) * (a.z - c.z)
                guard abs(denom) > 0.0001 else { continue }
                let w0 = ((b.z - c.z) * (x - c.x) +
                          (c.x - b.x) * (z - c.z)) / denom
                let w1 = ((c.z - a.z) * (x - c.x) +
                          (a.x - c.x) * (z - c.z)) / denom
                let w2 = 1 - w0 - w1
                if w0 >= -0.001 && w1 >= -0.001 && w2 >= -0.001 {
                    consider(w0 * a.y + w1 * b.y + w2 * c.y)
                }
            }
            if groundHeightCache.count > 4096 {
                groundHeightCache = [:]
            }
            groundHeightCache[cacheKey] = best ?? .nan
            return best
        }

        /// Push a vertical capsule (circle in XZ) out of walls:
        /// building/prop AABBs of every size plus steep scene
        /// triangles. Step-up surfaces (top within 0.5 m of the
        /// feet) do not block. Returns the corrected position;
        /// sliding along walls falls out of the push-out.
        private func resolveCollisions(
            _ position: SIMD3<Float>, radius: Float) -> SIMD3<Float>
        {
            guard sceneActive else { return position }
            guard position.x.isFinite, position.y.isFinite,
                  position.z.isFinite, radius.isFinite,
                  radius > 0 else { return position }
            var pos = position
            for _ in 0..<3 {
                var moved = false
                var seenBoxes = Set<Int>()
                var boxIndices: [Int] = []
                for key in gridKeysAround(x: pos.x, z: pos.z,
                                          radius: radius) {
                    for index in boxGrid[key] ?? []
                    where seenBoxes.insert(index).inserted {
                        boxIndices.append(index)
                    }
                }
                boxIndices.append(contentsOf: overflowBoxes)
                for index in boxIndices {
                    let box = collisionBoxes[index]
                    // Above the feet + step-up, or below the head:
                    // not a wall for this capsule.
                    if box.top <= pos.y + 0.5 ||
                        box.bottom >= pos.y + 1.7 { continue }
                    let closestX = min(max(pos.x, box.min.x), box.max.x)
                    let closestZ = min(max(pos.z, box.min.y), box.max.y)
                    let dx = pos.x - closestX
                    let dz = pos.z - closestZ
                    let distSq = dx * dx + dz * dz
                    if distSq >= radius * radius { continue }
                    if distSq > 0.000001 {
                        let dist = sqrt(distSq)
                        pos.x = closestX + dx / dist * radius
                        pos.z = closestZ + dz / dist * radius
                    } else {
                        // Centre inside: exit through the nearest face.
                        let exits: [(Float, Float, Float)] = [
                            (pos.x - box.min.x, box.min.x - radius, pos.z),
                            (box.max.x - pos.x, box.max.x + radius, pos.z),
                            (pos.z - box.min.y, pos.x, box.min.y - radius),
                            (box.max.y - pos.z, pos.x, box.max.y + radius)]
                        let exit = exits.min { $0.0 < $1.0 }!
                        // Streaming/spawn can place a huge
                        // building AABB over Wei; teleporting
                        // him to its nearest face (metres away,
                        // possibly into a tree/wall) is worse
                        // than letting him walk out.
                        if exit.0 > 2.0 { continue }
                        pos.x = exit.1; pos.z = exit.2
                    }
                    moved = true
                }
                var seenTriangles = Set<Int>()
                var triangleIndices: [Int] = []
                for key in gridKeysAround(x: pos.x, z: pos.z,
                                          radius: radius) {
                    for index in triangleGrid[key] ?? []
                    where seenTriangles.insert(index).inserted {
                        triangleIndices.append(index)
                    }
                }
                triangleIndices.append(
                    contentsOf: overflowTriangles)
                for index in triangleIndices {
                    let tri = collisionTriangles[index]
                    guard tri.solid else { continue }
                    // Wide steep triangles are merged-geo
                    // facades: geo instances get no wall AABB
                    // (their box spans whole blocks), so these
                    // triangles are the only thing stopping Wei
                    // walking through geo buildings. The old
                    // span>2.5 skip removed exactly them.
                    // Canopy/awning sheets are already non-solid
                    // by name classification; the inside-exit
                    // below is capped at 2 m so a huge facade
                    // can never teleport Wei across a building.
                    let minY = min(tri.a.y, tri.b.y, tri.c.y)
                    let maxY = max(tri.a.y, tri.b.y, tri.c.y)
                    if maxY <= pos.y + 0.5 || minY >= pos.y + 1.7 {
                        continue
                    }
                    let normal = simd_cross(tri.b - tri.a, tri.c - tri.a)
                    let length = simd_length(normal)
                    guard length > 0.0001,
                          abs(normal.y) / length <= 0.55 else { continue }
                    // Closest point on the XZ-projected triangle.
                    let p = SIMD2(pos.x, pos.z)
                    let a = SIMD2(tri.a.x, tri.a.z)
                    let b = SIMD2(tri.b.x, tri.b.z)
                    let c = SIMD2(tri.c.x, tri.c.z)
                    func closestOnSegment(
                        _ p: SIMD2<Float>, _ a: SIMD2<Float>,
                        _ b: SIMD2<Float>) -> SIMD2<Float> {
                        let ab = b - a
                        let t = min(1, max(0, simd_dot(p - a, ab) /
                            max(simd_dot(ab, ab), 0.000001)))
                        return a + ab * t
                    }
                    var closest = closestOnSegment(p, a, b)
                    for candidate in [closestOnSegment(p, b, c),
                                      closestOnSegment(p, c, a)]
                    where simd_length(p - candidate) <
                        simd_length(p - closest) {
                        closest = candidate
                    }
                    let delta = p - closest
                    let dist = simd_length(delta)
                    // Inside the projected triangle the closest
                    // edge point lies outward: pushing along
                    // delta would push Wei further in. Exit
                    // through the nearest edge instead.
                    func cross2(_ u: SIMD2<Float>,
                                _ v: SIMD2<Float>) -> Float {
                        u.x * v.y - u.y * v.x
                    }
                    let sign0 = cross2(b - a, p - a)
                    let sign1 = cross2(c - b, p - b)
                    let sign2 = cross2(a - c, p - c)
                    let inside = (sign0 >= 0 && sign1 >= 0 &&
                                  sign2 >= 0) ||
                        (sign0 <= 0 && sign1 <= 0 && sign2 <= 0)
                    if inside {
                        let edges: [(SIMD2<Float>, SIMD2<Float>)] =
                            [(a, b), (b, c), (c, a)]
                        var bestExit: SIMD2<Float>?
                        var bestDist = Float.greatestFiniteMagnitude
                        for (e0, e1) in edges {
                            let edge = e1 - e0
                            let edgeLength = simd_length(edge)
                            guard edgeLength > 0.0001 else {
                                continue
                            }
                            let normal = SIMD2<Float>(
                                edge.y, -edge.x) / edgeLength
                            let signed = simd_dot(p - e0, normal)
                            let exitPoint = p +
                                normal * ((signed >= 0 ? 1 : -1) *
                                          radius - signed)
                            let exitDist = simd_length(
                                exitPoint - p)
                            if exitDist < bestDist {
                                bestDist = exitDist
                                bestExit = exitPoint
                            }
                        }
                        if let bestExit, bestDist < 2.0 {
                            pos.x = bestExit.x
                            pos.z = bestExit.y
                            moved = true
                        }
                    } else if dist < radius && dist > 0.0001 {
                        let pushed = closest + delta / dist * radius
                        pos.x = pushed.x; pos.z = pushed.y
                        moved = true
                    }
                }
                if !moved { break }
            }
            return pos
        }

        /// Swept move: substeps of at most 0.15 m so a sprinting
        /// player or a car can never tunnel through a wall.
        private func moveWithCollision(
            from start: SIMD3<Float>, delta: SIMD2<Float>,
            radius: Float) -> SIMD3<Float>
        {
            var pos = start
            guard delta.x.isFinite, delta.y.isFinite,
                  start.x.isFinite, start.z.isFinite
            else { return start }
            let distance = simd_length(delta)
            // Cap substeps: a teleport-sized delta must not
            // turn into thousands of grid scans in one frame.
            let steps = max(1, min(128,
                Int(ceil(distance / 0.15))))
            for _ in 0..<steps {
                pos.x += delta.x / Float(steps)
                pos.z += delta.y / Float(steps)
                pos = resolveCollisions(pos, radius: radius)
            }
            return pos
        }

        /// Capsule at `pos` touches no solid box/triangle and
        /// stands on real ground geometry.
        private func capsuleClear(_ pos: SIMD3<Float>) -> Bool {
            guard groundHeightAt(x: pos.x, z: pos.z,
                                 referenceY: pos.y) != nil
            else { return false }
            let resolved = resolveCollisions(pos, radius: 0.38)
            return simd_length(SIMD2(resolved.x - pos.x,
                                     resolved.z - pos.z)) < 0.01
        }

        /// Deterministic nearest-clear-point search around the
        /// spawn: spiral rings, first candidate with real
        /// ground at street level and a clear capsule wins.
        /// Runs after collision rebuilds until the spawn is
        /// proven clear; never invents a position far away
        /// (12 m cap, then keeps the spawn and stops trying).
        private func validateSpawnClearance() {
            guard sceneActive, spawnValidationPending,
                  !collisionBoxes.isEmpty ||
                    !collisionTriangles.isEmpty else { return }
            if capsuleClear(player) {
                spawnAnchor = player
                spawnValidationPending = false
                return
            }
            var ring: Float = 0.5
            while ring <= 12 {
                for step in 0..<16 {
                    let angle = Float(step) / 16 * 2 * Float.pi +
                        ring * 0.37
                    let x = player.x + cos(angle) * ring
                    let z = player.z + sin(angle) * ring
                    guard let y = groundHeightAt(
                        x: x, z: z, referenceY: player.y),
                        abs(y - player.y) <= 1.5 else { continue }
                    let candidate = SIMD3<Float>(x, y, z)
                    if capsuleClear(candidate) {
                        player = candidate
                        groundY = y
                        velocityY = 0
                        cameraTargetSmooth =
                            SIMD3(x, y + 1.55, z)
                        spawnAnchor = candidate
                        spawnValidationPending = false
                        return
                    }
                }
                ring += 0.5
            }
            spawnAnchor = player
            spawnValidationPending = false
        }

        // MARK: - Crowd (2.5.0 TrueCrowd rendering integration)

        /// Night Market spawn in game coordinates; the market
        /// corridor around it carries the densest crowd.
        private static let crowdMarketSpawn = SIMD2<Float>(1039, -240)

        /// Walk segments for the C++ crowd: ONLY original
        /// RoadNetwork pedestrian lanes (speed-0 segments plus
        /// the intersection lanes connecting them, verified on
        /// Game.big entry 569: 140 segment lanes, 454 with
        /// connectors, Night Market loop included). Each lane
        /// spline is sampled into directed pieces (a -> b is
        /// the original lane direction; the C++ crowd never
        /// walks them backwards). Where the original data has
        /// no pedestrian lane (most districts), the crowd is
        /// honestly inert: no invented market corridor, no
        /// kerb-offset lines, no legacy loop. Rebuilt when Wei
        /// moves 45 m from the anchor; peds survive the swap
        /// (Rejoin).
        private func rebuildCrowdSegments(gamePos: SIMD2<Float>) {
            sdieCrowdBeginSegments()
            var added = 0
            if roadLoaded {
                var laneIds = [Int32](repeating: -1, count: 48)
                let laneCount = laneIds.withUnsafeMutableBufferPointer {
                    sdieRoadLanesNear(gamePos.x, gamePos.y, 105, 1,
                                      $0.baseAddress, 48)
                }
                func laneSample(_ lane: Int,
                                _ dist: Float) -> [Float]? {
                    var out = [Float](repeating: 0, count: 7)
                    let ok = out.withUnsafeMutableBufferPointer {
                        sdieRoadSample(Int32(lane), dist,
                                       $0.baseAddress)
                    }
                    return ok == 1 ? out : nil
                }
                for index in 0..<max(0, Int(laneCount)) {
                    let lane = Int(laneIds[index])
                    guard lane >= 0,
                          let first = laneSample(lane, 0)
                    else { continue }
                    var info = [Float](repeating: 0, count: 7)
                    let infoOk = info.withUnsafeMutableBufferPointer {
                        sdieRoadLaneInfo(Int32(lane), $0.baseAddress)
                    }
                    // Intersection connector = crossing pace,
                    // pedestrian segment = market pace.
                    let kind: Int32 =
                        infoOk == 1 && info[6] > 0.5 ? 3 : 2
                    let length = first[4]
                    var prev: [Float]? = first
                    var dist: Float = 12
                    while added < 240 {
                        let at = min(dist, length)
                        guard let sample = laneSample(lane, at)
                        else { break }
                        if let prev {
                            let a = SIMD2<Float>(prev[0], prev[1])
                            let b = SIMD2<Float>(sample[0], sample[1])
                            let mid = (a + b) / 2
                            if simd_length(mid - gamePos) <= 75 &&
                                simd_length(b - a) >= 1.0 &&
                                sdieCrowdAddSegmentDirected(
                                    a.x, a.y, b.x, b.y,
                                    (prev[2] + sample[2]) / 2,
                                    1.2, kind) >= 0 {
                                added += 1
                            }
                        }
                        prev = sample
                        if at >= length { break }
                        dist += 12
                    }
                    if added >= 240 { break }
                }
            }
            crowdAnchor = gamePos
            // Built for this anchor even when empty: otherwise
            // updateCrowd rebuilt (and rescanned lanes) every
            // frame in districts without pedestrian lanes.
            crowdSegmentsReady = true
            if added == 0 {
                // No original pedestrian lane here: clear any
                // peds carried over from the last district
                // instead of leaving them standing in the road.
                sdieCrowdReset(0x5D1E_2501, 64)
                crowdPeds = []
            }
            // No seed fill: peds spawn in the 16-55 m annulus
            // only, never pop in beside Wei.
        }

        /// Step the C++ crowd with this frame's threats (combat
        /// swings queued by the punch handler, enemy attacks,
        /// Wei's car + traffic as vehicle threats, sprint bumps)
        /// and read the peds back nearest-first for rendering.
        private func updateCrowd(dt: Float) {
            let gamePos = playerGamePosition()
            if crowdResetPending {
                crowdResetPending = false
                sdieCrowdReset(0x5D1E_2501, 64)
                crowdSegmentsReady = false
                crowdAnchor = SIMD2(1e9, 1e9)
                crowdPeds = []
            }
            if !crowdSegmentsReady ||
                simd_length(gamePos - crowdAnchor) > 45 ||
                (roadLoaded && !crowdRoadWasLoaded) {
                rebuildCrowdSegments(gamePos: gamePos)
            }
            crowdRoadWasLoaded = roadLoaded
            // Density is a frame-budget target, not original
            // TrueCrowd data (unproven); placement/direction
            // are original pedestrian lanes only.
            let nearMarket =
                simd_length(gamePos - Self.crowdMarketSpawn) < 75
            sdieCrowdConfigure(nearMarket ? 13 : 11,
                               nearMarket ? 3.8 : 3.2, 16)
            var threats = crowdThreatPulse
            crowdThreatPulse = []
            func vehicleThreat(pos: SIMD3<Float>, yaw: Float,
                               speed: Float) {
                // Render dir (sin, cos) -> game velocity
                // (sin, -cos) * speed (y ground flips).
                threats += [1, sceneOrigin.x + pos.x,
                            sceneOrigin.y - pos.z,
                            sin(yaw) * speed, -cos(yaw) * speed, 14]
            }
            if driving && abs(driveSpeedSmooth) > 4 {
                vehicleThreat(pos: driveCar, yaw: driveYaw,
                              speed: driveSpeedSmooth)
            }
            var trafficThreats = 0
            for car in trafficCars
            where car.speed > 4 && trafficThreats < 3 &&
                simd_length(SIMD2(car.pos.x - player.x,
                                  car.pos.z - player.z)) < 48 {
                vehicleThreat(pos: car.pos, yaw: car.yaw,
                              speed: car.speed)
                trafficThreats += 1
            }
            if enemies.contains(where: {
                $0.state[1] == 3 || $0.state[1] == 4
            }) {
                threats += [0, gamePos.x, gamePos.y, 0, 0, 9]
            }
            if !driving && moveSpeed > 4.6 {
                // Sprinting through the crowd bumps peds aside.
                threats += [3, gamePos.x, gamePos.y, 0, 0, 1.5]
            }
            if threats.count > 60 {
                threats = Array(threats.prefix(60))
            }
            let playerVelocity = driving
                ? SIMD2<Float>(sin(driveYaw) * driveSpeedSmooth,
                               -cos(driveYaw) * driveSpeedSmooth)
                : SIMD2<Float>(moveVelocity.x, -moveVelocity.y)
            let active = threats.withUnsafeBufferPointer { ptr in
                sdieCrowdStep(dt, gamePos.x, gamePos.y,
                              sceneOrigin.z + player.y,
                              playerVelocity.x, playerVelocity.y,
                              ptr.baseAddress,
                              Int32(threats.count / 6))
            }
            var peds: [CrowdPed] = []
            peds.reserveCapacity(max(0, Int(active)))
            for index in 0..<max(0, Int(active)) {
                var out = [Float](repeating: 0, count: 9)
                guard sdieCrowdGet(Int32(index), &out) == 1 else {
                    break
                }
                peds.append(CrowdPed(
                    pos: gameToRender(SIMD3(out[0], out[1], out[2])),
                    heading: out[3], speed: out[4],
                    state: Int(out[5]), setIndex: Int(out[6]),
                    clipVariant: Int(out[7]), phase: out[8]))
            }
            peds.sort {
                simd_length(SIMD2($0.pos.x - player.x,
                                  $0.pos.z - player.z)) <
                simd_length(SIMD2($1.pos.x - player.x,
                                  $1.pos.z - player.z))
            }
            crowdPeds = peds
            if !peds.isEmpty {
                input.npcPositions = peds.prefix(4).map { $0.pos }
            }
        }

        private func update(dt: Float) {
            elapsed += dt
            if input.districtRequest != lastDistrictRequest {
                lastDistrictRequest = input.districtRequest
                districtIndex = (districtIndex + 1) % districtSpawns.count
                let spawn = districtSpawns[districtIndex]
                sceneOrigin = spawn.pos
                groundY = 0
                player = SIMD3(0, 0, 0)
                spawnValidationPending = true
                spawnAnchor = player
                driveCar = SIMD3(5, 0, 12)
                trafficCars = []
                laneCars = []
                enemies = []
                // Teleport: the crowd ring belongs to the old
                // district; reseed around the new spawn (2.5.0).
                crowdResetPending = true
                crowdPeds = []
                crowdThreatPulse = []
                playerHealth = 100
                fightRewarded = false
                collisionBoxes = []; groundBoxes = []
                collisionTriangles = []
                instanceDraws = []
                rebuildCollisionGrids()
                velocityY = 0
                moveVelocity = SIMD2(0, 0)
                driveSpeedSmooth = 0
                cameraTargetSmooth = SIMD3(0, 1.55, 0)
                driving = false
                input.isDriving = false
                input.districtName = spawn.name
                input.infoText = "\(spawn.name) — echte Stadtzellen werden gestreamt."
                replanStreaming(force: true)
                staticDirty = true
            }
            if sceneActive {
                let gamePos = playerGamePosition()
                if simd_length(gamePos - lastPlanGamePos) > 25 {
                    replanStreaming(force: false)
                }
                // Placed reach (340 m), sector near ring and
                // collision triangles (55 m) are centred on
                // the last rebuild position. Walking inside
                // one active set changed no LOD tier, so no
                // rebuild ever happened and Wei walked out of
                // his collision/ground window.
                if simd_length(gamePos -
                        lastStaticRebuildGamePos) > 30 {
                    staticDirty = true
                }
                // Failed entry decodes retry after 30 s, but
                // replans only happened on 25 m movement or
                // queue drain: standing still over a failed
                // cell left a permanent hole. Periodic replan
                // while failures are outstanding.
                if catalogStreamingActive &&
                    !failedEntryUntil.isEmpty &&
                    elapsed - lastStreamRetryAt > 5 {
                    lastStreamRetryAt = elapsed
                    replanStreaming(force: true)
                }
            }
            carZ += dt * 11
            if carZ > 52 { carZ = -52 }
            // Lane traffic: cars drive ONLY original RoadNetwork
            // lanes (left-hand traffic, segment speed limits,
            // original directed topology at junctions incl. turn
            // choices). No RoadNetwork chunk -> no traffic at
            // all; the old straight-line fallback cars beside
            // Wei were invented and are gone. Car count is a
            // frame budget, not original density (segment
            // density fields are exposed but unproven).
            if sceneActive && roadLoaded {
                let gamePos = playerGamePosition()
                func spawnLaneCar(_ index: Int)
                    -> (lane: Int, dist: Float, speed: Float,
                        lap: Int)? {
                    // Nearest drivable spline point, then offset
                    // along the lane so the car never pops in
                    // beside Wei or at a distant lane start.
                    for attempt in 0..<8 {
                        var pick = [Float](repeating: 0, count: 3)
                        let lane = pick.withUnsafeMutableBufferPointer {
                            sdieRoadNearestEx(
                                gamePos.x, gamePos.y, 260,
                                Int32(index * 7 + attempt * 13 + 1),
                                0, $0.baseAddress)
                        }
                        guard lane >= 0 else { return nil }
                        if laneCars.contains(where: {
                            $0.lane == Int(lane)
                        }) { continue }
                        var info = [Float](repeating: 0, count: 7)
                        let infoOk =
                            info.withUnsafeMutableBufferPointer {
                                sdieRoadLaneInfo(lane, $0.baseAddress)
                            }
                        guard infoOk == 1, info[0] > 0,
                              info[2] < 0.5 else { continue }
                        let length = info[1]
                        let along = pick[1]
                        let offset = Float(45 + index * 9)
                        var dist = index % 2 == 0
                            ? along + offset : along - offset
                        if dist < 0 || dist > length {
                            dist = index % 2 == 0
                                ? along - offset : along + offset
                        }
                        guard dist >= 0, dist <= length else {
                            continue
                        }
                        return (lane: Int(lane), dist: dist,
                                speed: info[0] * 0.7, lap: 0)
                    }
                    return nil
                }
                if laneCars.isEmpty {
                    for i in 0..<6 {
                        if let car = spawnLaneCar(i) {
                            laneCars.append(car)
                        }
                    }
                }
                trafficCars = []
                var survivors: [(lane: Int, dist: Float,
                                 speed: Float, lap: Int)] = []
                for i in laneCars.indices {
                    var car = laneCars[i]
                    var out = [Float](repeating: 0, count: 7)
                    let ok = out.withUnsafeMutableBufferPointer {
                        sdieRoadSample(Int32(car.lane), car.dist,
                                       $0.baseAddress)
                    }
                    // Speed 0 = pedestrian lane: traffic must
                    // never be here; despawn instead of the old
                    // invented 4 m/s floor through the market.
                    guard ok == 1, out[5] > 0 else { continue }
                    var limit = out[5]
                    // Headway: same-lane car ahead caps speed so
                    // the fleet cannot overlap/merge through
                    // each other at junctions.
                    for other in laneCars where other.lane == car.lane
                        && other.dist > car.dist {
                        let gap = other.dist - car.dist
                        if gap < 10 {
                            limit = min(limit, other.speed *
                                max(0, (gap - 5) / 5))
                        }
                    }
                    car.speed += (limit - car.speed) * min(1, dt)
                    car.dist += car.speed * dt
                    if car.dist >= out[4] {
                        car.lap += 1
                        let successor = sdieRoadPickSuccessor(
                            Int32(car.lane),
                            Int32(i * 31 + car.lap * 7), 0)
                        if successor >= 0 {
                            car.lane = Int(successor)
                            car.dist = 0
                        } else if let respawn = spawnLaneCar(i) {
                            car = respawn
                        } else {
                            continue
                        }
                        survivors.append(car)
                        continue
                    }
                    let render = SIMD3<Float>(
                        out[0] - sceneOrigin.x,
                        out[2] - sceneOrigin.z,
                        -(out[1] - sceneOrigin.y))
                    if simd_length(SIMD2(render.x - player.x,
                                         render.z - player.z)) > 190 {
                        if let respawn = spawnLaneCar(i) {
                            survivors.append(respawn)
                        }
                        continue
                    }
                    trafficCars.append((
                        pos: render, yaw: Float.pi - out[3],
                        speed: car.speed))
                    survivors.append(car)
                }
                laneCars = survivors
            } else if sceneActive {
                // No original lane data resident: inert.
                laneCars = []
                trafficCars = []
            }
            // Lane cars push Wei aside instead of driving
            // through him (circle approximation of the car
            // footprint; original vehicle-pedestrian reaction
            // is not decoded).
            if sceneActive && !driving {
                for car in trafficCars {
                    let delta = SIMD2(player.x - car.pos.x,
                                      player.z - car.pos.z)
                    let dist = simd_length(delta)
                    if dist > 0.01 && dist < 2.0 &&
                        abs(player.y - car.pos.y) < 1.5 {
                        let push = delta / dist * (2.0 - dist)
                        player.x += push.x
                        player.z += push.y
                        player = resolveCollisions(
                            player, radius: 0.38)
                    }
                }
            }
            // Simple car collision: push the player aside. No cars
            // drive through the pedestrian Night Market.
            if !sceneActive && abs(player.x + 2.5) < 1.6 && abs(player.z - carZ) < 2.6 && player.y < 1 {
                player.x = player.x < -2.5 ? -4.4 : -0.6
                input.infoText = "Pass auf den Verkehr auf!"
            }
            // Story NIS (2.1.0): first mission intro, real Wei
            // clip (110 s, multi-block) + German subtitles.
            if input.storyPressed && !wasStoryPressed {
                if storyActive {
                    storyActive = false
                    input.subtitleText = ""
                    input.infoText = loc(0x1A8D792A,
                                         "Gehen Sie zum ersten Händler.")
                } else if animationChunks[
                    "NIS_VENDOR_EXTORTION_INTRO_WEI"] != nil {
                    storyActive = true
                    storyStart = elapsed
                    input.infoText =
                        "Story: Vendor Extortion — Story-Button = überspringen"
                } else {
                    input.infoText =
                        "Story-Daten noch nicht extrahiert (Scan abwarten)."
                }
            }
            wasStoryPressed = input.storyPressed
            if storyActive {
                let t = elapsed - storyStart
                if t > 110 {
                    storyActive = false
                    input.subtitleText = ""
                    input.missionText = loc(
                        0x1A8D792A, "Gehen Sie zum ersten Händler.")
                } else {
                    // Original German NIS subtitle lines.
                    input.subtitleText = t < 35
                        ? loc(0x05552945, "")
                        : t < 70 ? loc(0x05D037BC, "")
                        : loc(0x412394D2,
                              "Schutzgeld des Metzgers eintreiben.")
                }
            }
            // Original combat rules (2.0.0): Wei never punches
            // while sprinting or driving. Punch roots him in a
            // fighting stance, locks onto the nearest NPC and
            // chains the real combo clips; block and dodge are
            // their own states. Sprinting into a punch first
            // brakes into the stance (no attack that press).
            let sprinting = input.isRunning && moveSpeed > 3.0
            if input.blockPressed && !wasBlockPressed && !driving {
                blockUntil = elapsed + 0.7
                // Directional blocks like the original: stick
                // direction picks HI/MID/LO + LFT/RIT/Center.
                let stick = input.joystick
                let height = stick.dy < -0.35 ? "HI"
                    : stick.dy > 0.35 ? "LO" : "MID"
                let side = stick.dx < -0.35 ? "LFT"
                    : stick.dx > 0.35 ? "RIT" : "Center"
                let wanted = height == "LO" && side == "Center"
                    ? "DEF_Block_MID_Center"
                    : "DEF_Block_\(height)_\(side)"
                blockClipName = animationChunks[wanted] != nil
                    ? wanted : "DEF_Block_HI_Center"
                input.infoText = "Block!"
                GameAudioPlayer.cue(.block)
                // Original counter: block during the enemy
                // telegraph flash counters with a real clip.
                for index in enemies.indices
                where enemies[index].counterWindow {
                    let ep = enemies[index].pos
                    if simd_length(SIMD2(player.x - ep.x,
                                         player.z - ep.z)) < 3.2 {
                        enemies[index].pendingCounter = true
                        let counters = [
                            "DEF_Counter_High_Right_GIV",
                            "DEF_Counter_High_Left_GIV",
                            "DEF_Counter_Kick_Mid_Right_GIV",
                            "DEF_Counter_High_Right_Quick_GIV",
                            "DEF_Counter_Kick_HI_RIT_GIV"]
                        combatClip = counters[
                            counterIndex % counters.count]
                        counterIndex += 1
                        combatUntil = elapsed + 0.9
                        facing = atan2(ep.x - player.x,
                                       ep.z - player.z)
                        input.infoText = "Konter!"
                        GameAudioPlayer.cue(.kickSwing)
                        break
                    }
                }
            }
            wasBlockPressed = input.blockPressed
            if input.dodgePressed && !wasDodgePressed && !driving &&
                grounded {
                dodgeUntil = elapsed + 0.45
                let back = SIMD2(-sin(facing), -cos(facing))
                dodgeDirection = back
                input.infoText = "Ausweichen!"
            }
            wasDodgePressed = input.dodgePressed
            // Ziel stance (adaptive HUD aiming layout): Wei
            // keeps facing the nearest enemy while the camera
            // stays free for a second finger.
            if input.isAiming && !driving {
                var nearestAim: (Float, Float, Float)?
                for enemy in enemies where enemy.state[1] != 7 {
                    let dist = simd_length(SIMD2(
                        player.x - enemy.pos.x,
                        player.z - enemy.pos.z))
                    if dist < 9 && (nearestAim == nil
                        || dist < nearestAim!.0) {
                        nearestAim = (dist, enemy.pos.x, enemy.pos.z)
                    }
                }
                if let target = nearestAim {
                    facing = atan2(target.1 - player.x,
                                   target.2 - player.z)
                }
            }
            // FIRE held (adaptive HUD): chain the next real
            // combo strike as soon as the current one ends,
            // while another finger keeps dragging the camera.
            if (input.punchPressed && !wasPunchPressed)
                || (input.firePressed && !driving
                    && elapsed >= combatUntil
                    && elapsed >= blockUntil) {
                if driving {
                    input.infoText = "Nicht beim Fahren schlagen."
                } else if sprinting {
                    input.infoText = "Erst stehen bleiben — Kampfhaltung!"
                    combatUntil = elapsed + 0.6
                } else if elapsed >= blockUntil && elapsed >= dodgeUntil {
                    // Lock-on: face the nearest resident crowd
                    // ped in range (original pedestrian lanes
                    // only; no legacy loop NPCs exist).
                    if !crowdPeds.isEmpty {
                        for ped in crowdPeds {
                            let dist = simd_length(SIMD2(
                                player.x - ped.pos.x,
                                player.z - ped.pos.z))
                            if dist < 4.5 {
                                facing = atan2(ped.pos.x - player.x,
                                               ped.pos.z - player.z)
                                break // crowdPeds is nearest-first
                            }
                        }
                    }
                    // Combat panic (2.5.0): every swing scares
                    // the crowd around Wei (C++ threat kind 0).
                    let fightPos = playerGamePosition()
                    crowdThreatPulse += [0, fightPos.x, fightPos.y,
                                         0, 0, 9]
                    if elapsed - lastPunchAt > 1.6 { comboIndex = 0 }
                    lastPunchAt = elapsed
                    punchTime = elapsed
                    // Full original chain (2.2.0): light 1-5,
                    // alternate backhand/back-spin at 4/5 on the
                    // second loop, heavy kick finishers after.
                    let comboClips = comboIndex < 6 ? [
                        "STR_LCombo01_L_Jab_Hi",
                        "STR_LCombo02_R_Cross_Hi",
                        "STR_LCombo03_L_Hook_Hi",
                        "STR_LCombo04_R_Overhand_Hi",
                        "STR_LCombo05_L_Uppercut_Hi",
                        "STR_HCombo01_SideKick_Mid"] : [
                        "STR_LCombo01_L_Jab_Hi",
                        "STR_LCombo02_R_Cross_Hi",
                        "STR_LCombo03_L_Hook_Hi",
                        "STR_LCombo04_BackHand",
                        "STR_LCombo05_BackSpinFist",
                        "STR_HCombo02_L_RoundKick_Hi",
                        "STR_HCombo03_R_BackSpinKick_Hi"]
                    combatClip = comboClips[comboIndex % comboClips.count]
                    comboIndex += 1
                    combatUntil = elapsed + 0.75
                    var hit = false
                    // Enemies first (2.1.0): real combo damage into
                    // the C++ combat state machine.
                    var nearestEnemy: (Int, Float)?
                    for index in enemies.indices
                    where enemies[index].state[1] != 7 {
                        let ep = enemies[index].pos
                        let dist = simd_length(SIMD2(
                            player.x - ep.x, player.z - ep.z))
                        if dist < 2.2 && (nearestEnemy == nil ||
                            dist < nearestEnemy!.1) {
                            nearestEnemy = (index, dist)
                            facing = atan2(ep.x - player.x,
                                           ep.z - player.z)
                        }
                    }
                    if let target = nearestEnemy {
                        enemies[target.0].pendingHit =
                            sdieComboDamage(Int32(comboIndex - 1))
                        hit = true
                    }
                    // 2.5.0 audio: swing always, impact on hit;
                    // combo steps 6/7 are the kick finishers.
                    GameAudioPlayer.cue(comboIndex >= 6
                        ? .kickSwing : .punchSwing)
                    if hit {
                        GameAudioPlayer.cue(comboIndex >= 6
                            ? .kickHit : .punchHit)
                    }
                    input.hitFlash = true
                    input.infoText = hit ? "Treffer!"
                                         : "Schlag! Geh näher an einen Gegner."
                    DispatchQueue.main.asyncAfter(deadline: .now() + 0.18) { [input] in
                        input.hitFlash = false
                    }
                }
            }
            wasPunchPressed = input.punchPressed
            // Enemy combat update: enemies exist only when an
            // explicit mission/story trigger creates them with
            // aggro=true. The old unconditional spawn of three
            // AM bodies near Wei + distance aggro made random
            // civilians attack him in free roam. No mission
            // fight trigger is integrated yet (honest gap, no
            // invented encounter), so free roam stays peaceful
            // and crowd peds flee from Wei's swings instead.
            var anyTelegraph = false
            var attackerActive = enemies.contains {
                $0.state[1] == 3 || $0.state[1] == 4
            }
            for index in enemies.indices {
                var enemy = enemies[index]
                let toPlayer = SIMD2(player.x - enemy.pos.x,
                                     player.z - enemy.pos.z)
                let dist = simd_length(toPlayer)
                let slotFree = !attackerActive ||
                    enemy.state[1] == 3 || enemy.state[1] == 4
                var out = [Float](repeating: 0, count: 13)
                enemy.state.withUnsafeBufferPointer { inPtr in
                    out.withUnsafeMutableBufferPointer { outPtr in
                        sdieCombatStep(
                            inPtr.baseAddress, dt, dist,
                            enemy.aggro ? 1 : 0, slotFree ? 1 : 0,
                            enemy.pendingHit,
                            enemy.pendingCounter ? 1 : 0,
                            outPtr.baseAddress)
                    }
                }
                enemy.pendingHit = 0
                enemy.pendingCounter = false
                let prevState = enemy.state[1]
                enemy.state = Array(out.prefix(7))
                enemy.counterWindow = out[10] > 0.5
                if enemy.counterWindow { anyTelegraph = true }
                if enemy.state[1] == 3 || enemy.state[1] == 4 {
                    attackerActive = true
                }
                if out[11] > 0 && !driving {
                    if elapsed < dodgeUntil {
                        input.infoText = "Ausgewichen!"
                    } else if elapsed < blockUntil {
                        playerHealth = max(0, playerHealth - out[11] * 0.25)
                        input.infoText = "Geblockt!"
                        GameAudioPlayer.cue(.block)
                    } else {
                        playerHealth = max(0, playerHealth - out[11])
                        playerHitUntil = elapsed + 0.55
                        GameAudioPlayer.cue(
                            out[11] > 12 ? .hitTakenHard : .hitTaken)
                        input.infoText = playerHealth <= 0
                            ? "Wei ist K.O. — Gesundheit lädt neu."
                            : "Treffer kassiert! Block = Konter beim Aufblinken."
                        if playerHealth <= 0 { playerHealth = 100 }
                    }
                }
                if out[12] > 0.5 {
                    input.infoText = "Gegner K.O.!"
                    GameAudioPlayer.cue(.boneBreak)
                    input.money += 250
                    input.faceProgress = min(1, input.faceProgress + 0.15)
                }
                // Movement from the state machine, collision-checked.
                let forward = dist > 0.01 ? toPlayer / dist
                                          : SIMD2<Float>(0, 1)
                let tangent = SIMD2(-forward.y, forward.x)
                let delta = (forward * out[7] + tangent * out[8]) *
                    out[9] * dt
                if simd_length(delta) > 0.0001 && enemy.state[1] != 7 {
                    enemy.pos = moveWithCollision(
                        from: enemy.pos, delta: delta, radius: 0.38)
                }
                enemy.pos.y = sceneActive
                    ? (groundHeightAt(x: enemy.pos.x, z: enemy.pos.z,
                                      referenceY: enemy.pos.y)
                        ?? enemy.pos.y)
                    : 0
                enemy.facing = atan2(toPlayer.x, toPlayer.y)
                // Clip by state: real thug/reactions/KO clips.
                let attackClips = [
                    "THG_STR_Punch_LFT_Hi_Light_Jab",
                    "THG_BRW_STR_LungePunch",
                    "THG_STR_Kick_LFT_MID_Heavy_Round"]
                let clip: String
                switch Int(enemy.state[1]) {
                case 0: clip = "THG_BRW_Taunt_HandPunch"
                case 1: clip = "LOC_Jog_CYC"
                case 2, 5: clip = "STR_Idle_Ready"
                case 3: clip = "THG_BRW_Taunt_HandPunch"
                case 4: clip = attackClips[
                    Int(enemy.state[5]) % attackClips.count]
                case 6: clip = "BCK_Reac_Light"
                case 7: clip = "GRD_KO_LieBack_PosX"
                default: clip = "STR_Idle_Ready"
                }
                if clip != enemy.clip || prevState != enemy.state[1] {
                    enemy.clip = clip
                    enemy.clipTime = 0
                } else {
                    enemy.clipTime += dt
                }
                enemies[index] = enemy
            }
            input.counterPrompt = anyTelegraph
            input.playerHealth = playerHealth
            let alive = enemies.filter { $0.state[1] != 7 }
            input.enemyHealthText = enemies.isEmpty ? ""
                : alive.isEmpty ? "Alle Gegner K.O.!"
                : "Gegner: " + alive.map {
                    "\(Int($0.state[0]))"
                  }.joined(separator: " · ") + " HP"
            if !enemies.isEmpty && alive.isEmpty && !fightRewarded {
                fightRewarded = true
                input.money += 1000
                input.faceProgress = min(1, input.faceProgress + 0.25)
                input.infoText = "Kampf gewonnen! +HK$ 1000"
            }
            // Mission chain with marker + reward.
            let missionTargets: [(SIMD3<Float>, String, Int)] = sceneActive ? [
                (SIMD3(-6, 0, 8), loc(0x1A8D792A, "Gehen Sie zum ersten Händler."), 500),
                (SIMD3(-4, 0, -8), loc(0x412394D2, "Schutzgeld des Metzgers eintreiben."), 300),
                (SIMD3(-8, 0, 18), "Hol die Lockbox", 800),
                (SIMD3(-6, 0, 8), "Zurück zum Marktstand", 1000),
            ] : [
                (SIMD3(8, 0, -18), "Erreiche den Marktstand", 500),
                (SIMD3(6.4, 0, 10), "Geh zum Schrein", 300),
                (SIMD3(-6.2, 0, 12), "Hol die Lockbox", 800),
                (SIMD3(8, 0, -18), "Zurück zum Marktstand", 1000),
            ]
            if missionStage < missionTargets.count {
                input.targetPosition = missionTargets[missionStage].0
                input.missionText = missionTargets[missionStage].1
                if simd_length(SIMD2(player.x - input.targetPosition.x,
                                     player.z - input.targetPosition.z)) < 2.4 {
                    input.money += missionTargets[missionStage].2
                    input.faceProgress = min(1, input.faceProgress + 0.2)
                    input.infoText = loc(0x08333E74, "MISSION ABGESCHLOSSEN") + " +HK$ \(missionTargets[missionStage].2)"
                    GameAudioPlayer.cue(
                        .missionComplete)
                    missionStage += 1
                    if missionStage >= missionTargets.count {
                        input.missionText = "Freies Hong Kong — erkunde die Straße"
                    }
                }
            }
            input.npcPositions = crowdPeds.prefix(4).map { $0.pos }
            input.carPosition = SIMD3(-2.5, 0, carZ)
            var move = SIMD2<Float>(Float(input.joystick.dx), Float(input.joystick.dy))
            var running = input.isRunning
            var jump = input.jumpPressed
            var interact = input.interactPressed
            // Driving extras (2.4.0): handbrake (touch: Springen
            // button while driving, pad: X or A) and analog
            // throttle/brake on the pad triggers.
            var handbrakeInput = input.handbrakePressed
            var triggerGas: Float = 0
            var triggerBrake: Float = 0
            if let pad = GCController.current?.extendedGamepad {
                let stick = pad.leftThumbstick
                if abs(stick.xAxis.value) > 0.12 || abs(stick.yAxis.value) > 0.12 {
                    move = SIMD2(stick.xAxis.value, -stick.yAxis.value)
                }
                // Right stick = free look, same convention as the
                // touch drag (stick up = look up = pitch down).
                // Deadzone + write only while deflected: resting
                // drift used to rewrite the look every frame, which
                // kept resetting the auto-return timer forever.
                let look = pad.rightThumbstick
                if abs(look.xAxis.value) > 0.15 ||
                    abs(look.yAxis.value) > 0.15 {
                    var lookYaw = input.cameraLookYaw -
                        look.xAxis.value * dt * 2.6
                    while lookYaw > Float.pi { lookYaw -= 2 * Float.pi }
                    while lookYaw < -Float.pi { lookYaw += 2 * Float.pi }
                    input.cameraLookYaw = lookYaw
                    input.cameraLookPitch = min(0.85, max(-0.55,
                        input.cameraLookPitch -
                        look.yAxis.value * dt * 1.6))
                }
                running = running || pad.leftShoulder.isPressed
                jump = jump || pad.buttonA.isPressed
                interact = interact || pad.buttonB.isPressed
                handbrakeInput = pad.buttonX.isPressed
                    || input.handbrakePressed
                triggerGas = pad.rightTrigger.value
                triggerBrake = pad.leftTrigger.value
            }
            let magnitude = min(simd_length(move), 1)
            moveSpeed = 0
            if driving {
                // Vehicle physics (2.4.0, engine/core
                // VehiclePhysics.cpp): bicycle model with
                // speed-sensitive steering, engine/brake curves,
                // tyre grip and handbrake drift. Joystick Y =
                // gas/brake/reverse, X = steering, Laufen = Turbo,
                // Springen/X = Handbremse. The C++ step returns the
                // desired displacement; collision here decides what
                // actually happens and the blocked part is fed back
                // so impacts kill speed instead of sliding.
                var throttle = -move.y
                if input.acceleratePressed
                    || input.brakePressed {
                    throttle = (input.acceleratePressed ? 1 : 0)
                        - (input.brakePressed ? 1 : 0)
                }
                if triggerGas > 0.04 || triggerBrake > 0.04 {
                    throttle = triggerGas - triggerBrake
                }
                if jump {
                    handbrakeUntil = elapsed + 0.45
                }
                let handbrake = handbrakeInput ||
                    elapsed < handbrakeUntil
                vehicleState[0] = driveCar.x
                vehicleState[1] = driveCar.z
                var vehicleOut = [Float](repeating: 0, count: 7)
                vehicleState.withUnsafeMutableBufferPointer { statePtr in
                    vehicleOut.withUnsafeMutableBufferPointer { outPtr in
                        sdieVehicleStepClass(
                            statePtr.baseAddress, dt, throttle,
                            move.x, handbrake ? 1 : 0,
                            running ? 1 : 0, vehicleClassId,
                            outPtr.baseAddress)
                    }
                }
                driveYaw = vehicleState[2]
                let intended = SIMD2<Float>(vehicleOut[0],
                                            vehicleOut[1])
                let carBefore = driveCar
                moveVelocity = SIMD2(0, 0)
                driveCar = moveWithCollision(
                    from: driveCar, delta: intended, radius: 1.15)
                // Capsule-ish car body: also resolve front and rear
                // axle points so the 4.4 m car does not clip its
                // corners through walls the centre circle misses.
                let carForward = SIMD2<Float>(sin(driveYaw),
                                              cos(driveYaw))
                for axleOffset: Float in [1.35, -1.35] {
                    let point = SIMD3<Float>(
                        driveCar.x + carForward.x * axleOffset,
                        driveCar.y,
                        driveCar.z + carForward.y * axleOffset)
                    let resolved = resolveCollisions(
                        point, radius: 0.95)
                    driveCar.x += resolved.x - point.x
                    driveCar.z += resolved.z - point.z
                }
                let actual = SIMD2<Float>(
                    driveCar.x - carBefore.x,
                    driveCar.z - carBefore.z)
                vehicleState.withUnsafeMutableBufferPointer { statePtr in
                    _ = sdieVehicleCollideClass(
                        statePtr.baseAddress, intended.x, intended.y,
                        actual.x, actual.y, dt, vehicleClassId)
                }
                vehicleState[0] = driveCar.x
                vehicleState[1] = driveCar.z
                driveSpeedSmooth = vehicleOut[2]
                driveWheelSpin += driveSpeedSmooth * dt / 0.43
                vehicleFovKick = vehicleOut[5]
                vehicleImpactShake = vehicleState[7]
                let speed = driveSpeedSmooth
                if sceneActive {
                    driveCar.x = min(3600, max(-3600, driveCar.x))
                    driveCar.z = min(3600, max(-3600, driveCar.z))
                    driveCar.y = groundHeightAt(
                        x: driveCar.x, z: driveCar.z,
                        referenceY: driveCar.y) ?? driveCar.y
                } else {
                    driveCar.x = min(40, max(-40, driveCar.x))
                    driveCar.z = min(47, max(-47, driveCar.z))
                }
                player = driveCar
                facing = driveYaw
                moveSpeed = abs(speed)
            } else if elapsed < dodgeUntil {
                // Dodge: quick step back, collision-checked.
                player = moveWithCollision(
                    from: player, delta: dodgeDirection * 6.5 * dt,
                    radius: 0.38)
                moveVelocity = dodgeDirection * 6.5
                moveSpeed = 6.5
            } else {
                // Light camera-relative movement (2.3.0): stick
                // direction is read against the camera yaw the
                // player chose (base + free-look offset) and the
                // camera does NOT chase Wei while a look offset is
                // held, so running toward/across the camera works
                // and the stick never fights a swinging camera.
                // Velocity eases toward the stick target
                // (acceleration/braking + curved turns) instead of
                // snapping to full speed in the new direction.
                var desiredVelocity = SIMD2<Float>(0, 0)
                if magnitude > 0.08 &&
                    elapsed >= combatUntil && elapsed >= blockUntil {
                    let direction = move /
                        max(simd_length(move), 0.001)
                    let yaw = cameraYawSmooth + input.cameraLookYaw
                    let forward = SIMD2<Float>(-sin(yaw), -cos(yaw))
                    let right = SIMD2<Float>(cos(yaw), -sin(yaw))
                    let world = right * direction.x +
                        forward * -direction.y
                    let speed: Float = running ? 7.6 : 3.4
                    // Rescale past the deadzone for a fine slow
                    // walk at small stick deflection.
                    let analog = min(1, (magnitude - 0.08) / 0.92)
                    desiredVelocity = world * speed * analog
                }
                let easing: Float = magnitude > 0.08 ? 7 : 10
                moveVelocity += (desiredVelocity - moveVelocity) *
                    min(1, dt * easing)
                if simd_length(moveVelocity) > 0.02 {
                    player = moveWithCollision(
                        from: player, delta: moveVelocity * dt,
                        radius: 0.38)
                }
                if magnitude > 0.08 &&
                    elapsed >= combatUntil && elapsed >= blockUntil &&
                    simd_length(moveVelocity) > 0.4 {
                    // Face the actual velocity, turning smoothly.
                    // Not during combat/block: Wei keeps facing the
                    // enemy while the residual velocity decays.
                    let targetFacing = atan2(moveVelocity.x,
                                             moveVelocity.y)
                    var turn = targetFacing - facing
                    while turn > Float.pi { turn -= 2 * Float.pi }
                    while turn < -Float.pi { turn += 2 * Float.pi }
                    facing += turn * min(1, dt * 10)
                }
                moveSpeed = simd_length(moveVelocity)
            }
            walkPhase += dt * (2 + moveSpeed * 1.55)
            // 2.5.0 audio: steps from travelled distance (C++
            // cadence), so walk/run/sprint stay in sync.
            if sdieFootstepUpdate(&footstepAccumulated,
                                  moveSpeed * dt, moveSpeed,
                                  grounded ? 1 : 0,
                                  driving ? 1 : 0) > 0 {
                GameAudioPlayer.cue(
                    .footstep, volume: 0.8)
            }
            if driving {
                GameAudioPlayer.engineSpeed(
                    driveSpeedSmooth)
            }
            if jump && !wasJumpPressed && grounded && !driving {
                velocityY = 6.2
                grounded = false
            }
            wasJumpPressed = jump
            velocityY -= 16 * dt
            player.y += velocityY * dt
            // Ground from real geometry (2.0.0): highest walkable
            // triangle/AABB top under Wei. The histogram street
            // level is only the fallback where no geometry is
            // resident yet - no more glitching through the floor.
            // 2.2.0 foot-exact ground: sample centre + 4 points
            // at capsule radius, take the highest walkable
            // surface; grounded Wei snaps to it every frame and
            // can never end a frame below it (was: centre-only
            // sample + 0.6 m stick window = sinking into steps,
            // kerbs and stall floors).
            let floorY: Float
            if sceneActive {
                // Centre sample first: max-of-5 samples lifted
                // Wei onto kerbs/canopy edges beside his feet
                // before he stepped there. Offsets only fill a
                // centre hole (edge of a geo triangle).
                var sampled = groundHeightAt(
                    x: player.x, z: player.z,
                    referenceY: player.y)
                if sampled == nil {
                    for offset in [SIMD2<Float>(0.3, 0),
                                   SIMD2(-0.3, 0), SIMD2(0, 0.3),
                                   SIMD2(0, -0.3)] {
                        if let y = groundHeightAt(
                            x: player.x + offset.x,
                            z: player.z + offset.y,
                            referenceY: player.y) {
                            sampled = max(sampled ?? y, y)
                        }
                    }
                }
                // No geometry: fall to the street-level
                // estimate. The old lastGroundY-0.5 fallback
                // ratcheted an invisible floor down 0.5 m
                // per frame over streaming holes.
                floorY = sampled ?? groundY
            } else {
                floorY = 0
            }
            if grounded && velocityY <= 0 &&
                floorY > player.y - 1.25 && floorY < player.y + 0.5 {
                player.y = floorY
                velocityY = 0
            } else if grounded && velocityY <= 0 &&
                        floorY < player.y - 1.25 {
                // Walked off a ledge: grounded stayed true
                // while falling (jump allowed mid-air,
                // footsteps continued).
                grounded = false
            }
            if player.y <= floorY + 0.02 {
                player.y = floorY
                velocityY = 0
                grounded = true
            }
            if grounded { lastGroundY = player.y }
            if sceneActive {
                player.x = min(3600, max(-3600, player.x))
                player.z = min(3600, max(-3600, player.z))
                player = resolveCollisions(player, radius: 0.38)
            } else {
                player.x = min(42, max(-42, player.x))
                player.z = min(48, max(-48, player.z))
            }
            for box in sceneBoxes() where box.solid && box.size.y > 0.4 {
                let half = box.size / 2
                let closestX = min(max(player.x, box.center.x - half.x), box.center.x + half.x)
                let closestZ = min(max(player.z, box.center.z - half.z), box.center.z + half.z)
                let dx = player.x - closestX
                let dz = player.z - closestZ
                let distanceSquared = dx * dx + dz * dz
                let radius: Float = 0.45
                if distanceSquared < radius * radius {
                    if distanceSquared > 0.0001 {
                        let distance = sqrt(distanceSquared)
                        player.x = closestX + dx / distance * radius
                        player.z = closestZ + dz / distance * radius
                    } else {
                        player.x = box.center.x + (player.x >= box.center.x ? half.x + radius : -half.x - radius)
                    }
                }
            }
            if interact && !wasInteractPressed && !driving,
               let target = enemies.indices.first(where: {
                   enemies[$0].state[1] != 7 &&
                   simd_length(SIMD2(player.x - enemies[$0].pos.x,
                                     player.z - enemies[$0].pos.z)) < 1.9
               }) {
                // Original grab (2.2.0): Tong grapple pair.
                grabUntil = elapsed + 1.1
                combatUntil = elapsed + 1.1
                facing = atan2(enemies[target].pos.x - player.x,
                               enemies[target].pos.z - player.z)
                enemies[target].pendingHit = 16
                enemies[target].clip = "GRA_Trans_Ready2IdleFront_Player_RC"
                enemies[target].clipTime = 0
                input.infoText = "Gegriffen!"
                wasInteractPressed = interact
            } else if interact && !wasInteractPressed {
                let carDistance = simd_length(SIMD2(player.x - driveCar.x,
                                                    player.z - driveCar.z))
                if driving {
                    driving = false
                    input.isDriving = false
                    GameAudioPlayer.engineStop()
                    GameAudioPlayer.cue(.carDoorOpen)
                    GameAudioPlayer.cue(.carDoorClose)
                    driveSpeedSmooth = 0
                    vehicleState = [0, 0, 0, 0, 0, 0, 0, 0]
                    vehicleFovKick = 0
                    vehicleImpactShake = 0
                    moveVelocity = SIMD2(0, 0)
                    player.x += 2.2
                    input.infoText = "Ausgestiegen. Einsteigen am Auto = wieder fahren."
                } else if carDistance < 3.2 {
                    driving = true
                    input.isDriving = true
                    GameAudioPlayer.cue(.carDoorOpen)
                    GameAudioPlayer.cue(.carDoorClose)
                    GameAudioPlayer.engineStart()
                    driveSpeedSmooth = 0
                    vehicleState = [driveCar.x, driveCar.z,
                                    driveYaw, 0, 0, 0, 0, 0]
                    vehicleFovKick = 0
                    vehicleImpactShake = 0
                    player = driveCar
                    input.infoText = "Du fährst! Stick = Gas/Bremse/Lenkung, Laufen = Turbo, Springen = Handbremse (Drift), Aussteigen = raus."
                } else if simd_length(SIMD2(player.x - 9.7, player.z - 4)) < 3 {
                    let doorDistance = simd_length(SIMD2(player.x - 9.7, player.z - 4))
                    _ = doorDistance
                    doorOpen.toggle()
                    input.infoText = doorOpen ? "Tür geöffnet." : "Tür geschlossen."
                }
                // No debug position/texture text in the HUD;
                // diagnostics live only in the dev menu.
            }
            wasInteractPressed = interact
            doorAngle += ((doorOpen ? Float.pi / 2 : 0) - doorAngle) * min(1, dt * 6)
            // Free camera (2.3.0, Burhan feedback): dragging
            // orbits a full 360 degrees and pitches at ANY time -
            // standing, running, sprinting, driving. While the
            // player touches the camera or did so within the last
            // 8 s, the base yaw does not chase Wei at all and
            // there is no auto-return, so the chosen angle holds
            // while running and movement stays light (stick is
            // read against this fixed camera). The old code chased
            // facing+pi at 2.4/s while movement was camera-
            // relative, which fought every drag and spiralled Wei
            // around (779 degrees of heading travel in 6 s in the
            // logic simulation, tools/camera_logic_check.py).
            if input.cameraLookYaw != lastLookYaw ||
                input.cameraLookPitch != lastLookPitch {
                lastLookYaw = input.cameraLookYaw
                lastLookPitch = input.cameraLookPitch
                lastLookChangeAt = elapsed
            }
            let lookHeld = input.cameraLookActive ||
                elapsed - lastLookChangeAt < 8
            // Gentle auto-return only long after releasing the
            // camera, only while moving; standing still keeps the
            // free-look angle indefinitely.
            if !lookHeld && moveSpeed > 1.2 {
                let decay = max(0, 1 - dt * 0.35)
                input.cameraLookYaw *= decay
                input.cameraLookPitch *= decay
                if abs(input.cameraLookYaw) < 0.001 {
                    input.cameraLookYaw = 0
                }
                if abs(input.cameraLookPitch) < 0.001 {
                    input.cameraLookPitch = 0
                }
                lastLookYaw = input.cameraLookYaw
                lastLookPitch = input.cameraLookPitch
            }
            // Desired BASE yaw. In follow mode the total yaw
            // (base + look offset) eases behind Wei/the car, so
            // the offset is subtracted here; chasing facing+pi
            // directly double-counted the offset (the spiral).
            let desiredYaw: Float
            var followRate: Float = driving ? 1.4 : 1.0
            if lookHeld {
                desiredYaw = cameraYawSmooth
            } else if driving {
                desiredYaw = driveYaw + Float.pi - input.cameraLookYaw
            } else if moveSpeed > 0.4 {
                desiredYaw = facing + Float.pi - input.cameraLookYaw
            } else {
                desiredYaw = cameraYawSmooth
            }
            var yawDelta = desiredYaw - cameraYawSmooth
            while yawDelta > Float.pi { yawDelta -= 2 * Float.pi }
            while yawDelta < -Float.pi { yawDelta += 2 * Float.pi }
            // Small deadband on foot: no constant micro-swing
            // behind Wei while running roughly straight.
            if driving || abs(yawDelta) > 0.12 {
                cameraYawSmooth += yawDelta * min(1, dt * followRate)
            }
            let desiredPitch: Float = driving ? 0.24
                : (moveSpeed > 5 ? 0.20 : 0.16)
            cameraPitchSmooth += (desiredPitch - cameraPitchSmooth) *
                min(1, dt * 3)
            let desiredDistance: Float = driving
                ? 7.6 + min(abs(driveSpeedSmooth) / 38, 1) * 1.9
                : input.isAiming ? 3.1
                : (moveSpeed > 5 ? 5.4 : 4.3)
            cameraDistanceSmooth +=
                (desiredDistance - cameraDistanceSmooth) * min(1, dt * 2.5)
            input.cameraYaw = cameraYawSmooth
            input.cameraPitch = cameraPitchSmooth
            input.cameraDistance = cameraDistanceSmooth
            let cameraTarget = player + SIMD3(0, 1.55, 0)
            cameraTargetSmooth += (cameraTarget - cameraTargetSmooth) *
                min(1, dt * 10)
            // Crowd step last (2.5.0): final player position,
            // driving speed and this frame's combat threats.
            updateCrowd(dt: dt)
            advanceAnimation(dt: dt)
            input.playerPosition = player
            // Minimap centre must track Wei in every mode (2.5:
            // gated on sceneActive, so before/without the city
            // scene the minimap sat at the stale spawn point).
            input.playerGamePosition = playerGamePosition()
            // Info line auto-expires (2.5): it was set on events
            // and never cleared, so a permanent text box sat on
            // the HUD like a debug overlay. Debug data itself
            // (FPS/streaming) only ever goes to sceneMeshNames,
            // which ContentView shows only in the dev menu.
            if input.infoText != lastInfoText {
                lastInfoText = input.infoText
                infoTextSince = elapsed
            } else if !input.infoText.isEmpty &&
                        elapsed - infoTextSince > 6 {
                input.infoText = ""
                lastInfoText = ""
            }
        }

        // Packed 48-byte vertex matching the Metal vertex descriptor.
        private struct Vertex {
            var px: Float; var py: Float; var pz: Float
            var nx: Float; var ny: Float; var nz: Float
            var u: Float; var v: Float
            var r: Float; var g: Float; var b: Float; var a: Float
        }

        private func appendBox(
            _ box: Box, rotationY: Float = 0,
            into batches: inout [Int: [Vertex]])
        {
            let half = box.size / 2
            let faces: [(SIMD3<Float>, [SIMD3<Float>])] = [
                (SIMD3(0, 0, 1), [SIMD3(-1,-1,1), SIMD3(1,-1,1), SIMD3(1,1,1), SIMD3(-1,1,1)]),
                (SIMD3(0, 0, -1), [SIMD3(1,-1,-1), SIMD3(-1,-1,-1), SIMD3(-1,1,-1), SIMD3(1,1,-1)]),
                (SIMD3(1, 0, 0), [SIMD3(1,-1,1), SIMD3(1,-1,-1), SIMD3(1,1,-1), SIMD3(1,1,1)]),
                (SIMD3(-1, 0, 0), [SIMD3(-1,-1,-1), SIMD3(-1,-1,1), SIMD3(-1,1,1), SIMD3(-1,1,-1)]),
                (SIMD3(0, 1, 0), [SIMD3(-1,1,1), SIMD3(1,1,1), SIMD3(1,1,-1), SIMD3(-1,1,-1)]),
                (SIMD3(0, -1, 0), [SIMD3(-1,-1,-1), SIMD3(1,-1,-1), SIMD3(1,-1,1), SIMD3(-1,-1,1)]),
            ]
            let cosR = cos(rotationY)
            let sinR = sin(rotationY)
            func transform(_ local: SIMD3<Float>) -> SIMD3<Float> {
                let scaled = local * half
                return box.center + SIMD3(
                    scaled.x * cosR + scaled.z * sinR,
                    scaled.y,
                    -scaled.x * sinR + scaled.z * cosR)
            }
            func rotateNormal(_ normal: SIMD3<Float>) -> SIMD3<Float> {
                SIMD3(normal.x * cosR + normal.z * sinR, normal.y,
                      -normal.x * sinR + normal.z * cosR)
            }
            let uvs = [SIMD2<Float>(0, 1), SIMD2(1, 1), SIMD2(1, 0), SIMD2(0, 0)]
                .map { $0 * box.uvScale }
            for (normal, corners) in faces {
                let vertices = corners.enumerated().map { index, corner -> Vertex in
                    let position = transform(corner)
                    let rotated = rotateNormal(normal)
                    return Vertex(
                        px: position.x, py: position.y, pz: position.z,
                        nx: rotated.x, ny: rotated.y, nz: rotated.z,
                        u: uvs[index].x, v: uvs[index].y,
                        r: box.color.x, g: box.color.y,
                        b: box.color.z, a: box.color.w)
                }
                batches[box.texture, default: []].append(contentsOf: [
                    vertices[0], vertices[1], vertices[2],
                    vertices[0], vertices[2], vertices[3],
                ])
            }
        }

        /// Real character submeshes grouped by archive entry (body+head
        /// of one character). Wei Shen / player names rank first, then
        /// AF/AS skin bodies from Characters.big.
        private var cachedCharacterGroups: [[RealMesh]] = []
        // 2.2.0 perf caches: decoded vertex floats, NPC body/head
        // sets, Wei outfit parts and vehicle parts are computed
        // once per mesh set instead of filtered/decoded per frame.
        private var decodedFloatsCache: [String: [Float]] = [:]
        private var decodedFloatsKey = ""
        private var npcSetsCache: [(body: [RealMesh], head: [RealMesh],
                                    female: Bool)] = []
        private var npcSetsKey = ""
        private var outfitCache: [RealMesh] = []
        private var outfitCacheKey = ""
        private var vehiclePartsCache: [RealMesh] = []
        private var vehicleWheelCache: RealMesh?
        private var vehiclePartsKey = ""
        private var driveWheelSpin: Float = 0
        private func decodedFloats(_ mesh: RealMesh) -> [Float] {
            if decodedFloatsKey != meshKey {
                decodedFloatsCache = [:]
                decodedFloatsKey = meshKey
            }
            let key = "\(mesh.archivePath)#\(mesh.entryIndex)#" +
                "\(mesh.name)#\(mesh.resourceId)#\(mesh.materialId)#" +
                "\(mesh.vertexCount)#\(mesh.indices.count)#" +
                "\(mesh.vertexData.count)"
            if let cached = decodedFloatsCache[key] { return cached }
            var floats = [Float](repeating: 0,
                                  count: mesh.vertexData.count / 4)
            _ = floats.withUnsafeMutableBytes { destination in
                mesh.vertexData.copyBytes(to: destination)
            }
            if decodedFloatsCache.count < 400 {
                decodedFloatsCache[key] = floats
            }
            return floats
        }
        private var cachedCharacterGroupsKey = ""
        private func characterMeshGroups() -> [[RealMesh]] {
            // Cached (2.1.0 perf): grouping/sorting every frame
            // over thousands of meshes was pure CPU waste.
            if cachedCharacterGroupsKey == meshKey &&
                !cachedCharacterGroups.isEmpty {
                return cachedCharacterGroups
            }
            defer {
                cachedCharacterGroupsKey = meshKey
            }
            let chars = realMeshes.filter {
                let name = $0.name.uppercased()
                return $0.archivePath.lowercased().contains("characters") ||
                    name.contains("SKIN_BODY") || name.contains("SKIN_HEAD") ||
                    name.contains("WEI") || name.contains("SHEN") ||
                    name.contains("ULTRALOWPED")
            }
            var byEntry: [String: [RealMesh]] = [:]
            for mesh in chars {
                byEntry["\(mesh.archivePath)#\(mesh.entryIndex)", default: []].append(mesh)
            }
            func rank(_ group: [RealMesh]) -> Int {
                var score = group.reduce(0) { $0 + $1.indices.count }
                if group.contains(where: { $0.name.uppercased().contains("WEI_HEAD") }) { score += 2_000_000 }
                for mesh in group {
                    let name = mesh.name.uppercased()
                    if name.contains("WEI") || name.contains("SHEN") ||
                        name.contains("PLAYER") || name.contains("HERO") { score += 1_000_000 }
                    if name.contains("ULTRALOWPED") { score += 200_000 }
                    if name.contains("SKIN_BODY") { score += 100_000 }
                    if name.contains("SKIN_HEAD") { score += 50_000 }
                }
                return score
            }
            cachedCharacterGroups =
                byEntry.values.sorted { rank($0) > rank($1) }
            return cachedCharacterGroups
        }

        /// Soft elliptical contact shadow (2.0.0) replacing the
        /// black box under Wei/NPCs: radial alpha falloff disc,
        /// drawn last with blending and no depth write (batch -1).
        private func appendSoftShadow(
            origin: SIMD3<Float>, radius: Float,
            into batches: inout [Int: [Vertex]])
        {
            let segments = 20
            let center = Vertex(
                px: origin.x, py: origin.y + 0.03, pz: origin.z,
                nx: 0, ny: 1, nz: 0, u: 0.5, v: 0.5,
                r: 0, g: 0, b: 0, a: 0.82)
            for segment in 0..<segments {
                let a0 = Float(segment) / Float(segments) * 2 * Float.pi
                let a1 = Float(segment + 1) / Float(segments) * 2 * Float.pi
                func rim(_ angle: Float) -> Vertex {
                    Vertex(px: origin.x + cos(angle) * radius,
                           py: origin.y + 0.03,
                           pz: origin.z + sin(angle) * radius * 0.82,
                           nx: 0, ny: 1, nz: 0, u: 0.5, v: 0.5,
                           r: 0, g: 0, b: 0, a: 0.5)
                }
                batches[-1, default: []].append(contentsOf: [
                    center, rim(a0), rim(a1)])
            }
        }

        private func appendCharacter(
            groups: [[RealMesh]], groupIndex: Int, origin: SIMD3<Float>,
            facing: Float, phase: Float, amount: Float, punch: Float,
            shirt: SIMD4<Float>, animated: Bool = false,
            into batches: inout [Int: [Vertex]])
        {
            appendSoftShadow(origin: origin, radius: 0.52, into: &batches)
            if !groups.isEmpty {
                var group = groups[groupIndex % groups.count]
                // ULTRALOWPED ships animation frames as separate meshes
                // in one entry; render a single frame, not all of them.
                let frames = group.filter {
                    $0.name.uppercased().contains("ULTRALOWPED_FRAME")
                }
                if !frames.isEmpty {
                    group = [frames.first {
                        $0.name.uppercased().contains("FRAME00")
                    } ?? frames[0]]
                }
                // Character entries ship A/B/C LOD variants of the
                // same body as separate mesh names; rendering all of
                // them stacks three bodies with z-fighting. Keep one
                // variant (all its material submeshes).
                func singleVariant(_ meshes: [RealMesh]) -> [RealMesh] {
                    let names = Array(Set(meshes.map { $0.name }))
                    guard names.count > 1 else { return meshes }
                    func score(_ name: String) -> Int {
                        let upper = name.uppercased()
                        var value = meshes
                            .filter { $0.name == name }
                            .reduce(0) { $0 + $1.indices.count }
                        if upper.contains("_A_") || upper.hasSuffix("_A") {
                            value += 1_000_000
                        }
                        return value
                    }
                    guard let best = names.max(by: { score($0) < score($1) })
                    else { return meshes }
                    return meshes.filter { $0.name == best }
                }
                group = singleVariant(group)
                let isWeiGroup = group.contains {
                    let name = $0.name.uppercased()
                    return name.contains("WEI_HEAD") || name.contains("WEI_HAIR")
                }
                if isWeiGroup {
                    // Wei body: 18K_BRAWLERA01 first, then a
                    // streetworker. Never AS_026 (sexygirl), AF_ or
                    // TIFFANY - 1.5.0 screenshot showed a female body.
                    func bodyGroup(matching token: String) -> [RealMesh]? {
                        groups.first(where: { candidate in
                            candidate.contains {
                                let name = $0.name.uppercased()
                                return name.contains("SKIN_BODY") &&
                                    name.contains(token) &&
                                    !name.contains("AS_026") &&
                                    !name.hasPrefix("AF_") &&
                                    !name.contains("TIFFANY") &&
                                    !name.contains("SEXY")
                            }
                        })
                    }
                    let bodyGroup = bodyGroup(matching: "18K_BRAWLERA01")
                        ?? bodyGroup(matching: "18K_")
                        ?? bodyGroup(matching: "STREETWORKER")
                    // Havok-animated Wei (1.7.0): body + head skinned
                    // in one skeleton space, no T-pose, no procedural
                    // swing/punch deformation. 1.9.0: real Wei outfit
                    // (T_TSHIRT + P_JEANSBOOT + S_WHITETOPS, modular
                    // clothing in the same authoring space, offline-
                    // verified) instead of the 18K brawler body.
                    if animated, let matrices = currentSkinMatrices() {
                        if outfitCacheKey != meshKey {
                            outfitCacheKey = meshKey
                            func outfitPart(_ token: String) -> [RealMesh] {
                                singleVariant(groups.flatMap { $0 }.filter {
                                    $0.name.uppercased().contains(token) &&
                                    !$0.skinData.isEmpty
                                })
                            }
                            outfitCache = outfitPart("T_TSHIRT") +
                                outfitPart("P_JEANSBOOT") +
                                outfitPart("S_WHITETOPS")
                        }
                        let headMeshes = group.filter { !$0.skinData.isEmpty }
                        let outfit = outfitCache
                        if outfit.count >= 2 &&
                            !headMeshes.isEmpty {
                            for mesh in outfit + headMeshes {
                                appendSkinnedMesh(
                                    mesh, matrices: matrices,
                                    origin: origin, facing: facing,
                                    tint: SIMD4(1.15, 1.15, 1.15, 1),
                                    into: &batches)
                            }
                            return
                        }
                        if let bodyGroup {
                            let bodyMeshes = singleVariant(bodyGroup).filter {
                                $0.name.uppercased().contains("SKIN_BODY") &&
                                !$0.skinData.isEmpty
                            }
                            if !bodyMeshes.isEmpty && !headMeshes.isEmpty {
                                for mesh in bodyMeshes + headMeshes {
                                    appendSkinnedMesh(
                                        mesh, matrices: matrices,
                                        origin: origin, facing: facing,
                                        tint: mesh.textureIndex >= 0
                                            ? SIMD4(1.15, 1.15, 1.15, 1)
                                            : shirt * 1.2,
                                        into: &batches)
                                }
                                return
                            }
                        }
                    }
                    if let bodyGroup {
                        for mesh in singleVariant(bodyGroup) where
                            mesh.name.uppercased().contains("SKIN_BODY") {
                            appendRealMesh(
                                mesh, origin: origin, targetHeight: 1.82,
                                maxFootprint: 1.6, rotationY: facing,
                                tint: mesh.textureIndex >= 0
                                    ? SIMD4(1.15, 1.15, 1.15, 1) : shirt * 1.2,
                                animPhase: phase, animAmount: amount,
                                punch: punch, contactShadow: false,
                                into: &batches)
                        }
                    }
                    // Head shares the body's authoring space:
                    // body z 0...0.426 -> 1.82 m, head z
                    // 0.338...0.462 -> base 1.44 m, height 0.53 m.
                    for mesh in group {
                        appendRealMesh(
                            mesh, origin: origin + SIMD3(0, 1.44, 0),
                            targetHeight: 0.53, maxFootprint: 0.6,
                            rotationY: facing,
                            tint: mesh.textureIndex >= 0
                                ? SIMD4(1.15, 1.15, 1.15, 1)
                                : SIMD4(1.35, 1.05, 0.85, 1),
                            contactShadow: false,
                            into: &batches)
                    }
                    return
                }
                for mesh in group {
                    let name = mesh.name.uppercased()
                    let tint: SIMD4<Float> = mesh.textureIndex >= 0
                        ? SIMD4(1.15, 1.15, 1.15, 1)
                        : name.contains("HEAD") || name.contains("FACE")
                            ? SIMD4(1.35, 1.05, 0.85, 1)
                            : shirt * 1.2
                    appendRealMesh(mesh, origin: origin, targetHeight: 1.82,
                                   maxFootprint: 1.6, rotationY: facing,
                                   tint: tint, animPhase: phase,
                                   animAmount: amount, punch: punch,
                                   contactShadow: false,
                                   into: &batches)
                }
                return
            }
            // Detailed Wei Shen figure until the real mesh is extracted:
            // hair, face, white tank/shirt, arms with swing, dark pants,
            // shoes. Replaced automatically by the real mesh after scan.
            let swing = sin(phase) * amount
            let bob = abs(cos(phase)) * amount * 0.06
            let punchReach = (punch >= 0 && punch < 0.35)
                ? sin(punch / 0.35 * Float.pi) * 0.55 : 0
            let skin = SIMD4<Float>(0.92, 0.68, 0.5, 1)
            let hair = SIMD4<Float>(0.08, 0.07, 0.08, 1)
            let pants = SIMD4<Float>(0.16, 0.17, 0.24, 1)
            let parts: [(SIMD3<Float>, SIMD3<Float>, SIMD4<Float>, String)] = [
                (SIMD3(-0.17, 0.42, swing * 0.32), SIMD3(0.27, 0.84, 0.3), pants, "paintDark"),
                (SIMD3(0.17, 0.42, -swing * 0.32), SIMD3(0.27, 0.84, 0.3), pants, "paintDark"),
                (SIMD3(-0.17, 0.06, swing * 0.42 + 0.06), SIMD3(0.28, 0.12, 0.44), hair, "paintDark"),
                (SIMD3(0.17, 0.06, -swing * 0.42 + 0.06), SIMD3(0.28, 0.12, 0.44), hair, "paintDark"),
                (SIMD3(0, 0.92 + bob, 0), SIMD3(0.58, 0.22, 0.36), pants, "paintDark"),
                (SIMD3(0, 1.32 + bob, 0), SIMD3(0.66, 0.62, 0.4), shirt, "plaster"),
                (SIMD3(-0.46, 1.28 + bob, -swing * 0.3), SIMD3(0.21, 0.72, 0.25), skin, "plaster"),
                (SIMD3(0.46, 1.28 + bob, swing * 0.3 + punchReach), SIMD3(0.21, 0.72, 0.25), skin, "plaster"),
                (SIMD3(0, 1.78 + bob, 0), SIMD3(0.42, 0.46, 0.42), skin, "plaster"),
                (SIMD3(0, 2.0 + bob, -0.03), SIMD3(0.46, 0.16, 0.46), hair, "paintDark"),
                (SIMD3(0, 1.9 + bob, -0.2), SIMD3(0.46, 0.34, 0.1), hair, "paintDark"),
            ]
            for (offset, size, color, texture) in parts {
                let rotated = SIMD3<Float>(
                    offset.x * cos(facing) + offset.z * sin(facing), offset.y,
                    -offset.x * sin(facing) + offset.z * cos(facing))
                appendBox(Box(center: origin + rotated, size: size,
                              texture: proceduralIndex(texture),
                              color: color * 1.2, solid: false),
                          rotationY: facing, into: &batches)
            }
        }

        /// Real vehicle: body submeshes (_A variant) plus four
        /// real wheels. Offline-verified on Burhan's files
        /// (Teil A): authoring space is metres, x forward
        /// (trunk at -x), y left, z up with ground at z=0;
        /// LIMO01 bounds 7.14 x 2.08 x 1.73, wheel arches at
        /// x=+2.55/-2.20, WHEELSTYLE12 radius 0.43. The old
        /// smallest-extent-is-up frame tipped the CUNGSAU truck
        /// (width 2.52 < height 2.54) onto its side and scaled
        /// by height; paint/glass/engine diffuse textures live
        /// in shared entries (Vehicles#631), not the body entry,
        /// and V_PAINT01_D is a white swatch tinted by colour.
        private func appendCar(center: SIMD3<Float>, yaw: Float,
                               color: SIMD4<Float>,
                               speed: Float = 0,
                               steer: Float = 0,
                               spin: Float = 0,
                               into batches: inout [Int: [Vertex]]) {
            if vehiclePartsKey != meshKey {
                vehiclePartsKey = meshKey
                if let vehicle = realMeshes.first(where: {
                    let name = $0.name.uppercased()
                    return (name.contains("LIMO01") ||
                            name.contains("CUNGSAU")) &&
                        name.contains("BODY")
                }) ?? realMeshes.first(where: {
                    $0.archivePath.lowercased().contains("vehicles")
                }) {
                    let prefix = vehicle.name.uppercased()
                        .contains("LIMO01") ? "LIMO01" : "CUNGSAU"
                    // Handling follows the drivable mesh (2.5.0):
                    // LIMO01 -> limo class, CUNGSAU -> truck.
                    vehicleClassId = prefix.withCString {
                        sdieVehicleClassForName($0)
                    }
                    let parts = realMeshes.filter {
                        $0.archivePath == vehicle.archivePath &&
                        $0.entryIndex == vehicle.entryIndex &&
                        $0.name.uppercased().contains(prefix) &&
                        $0.name.uppercased().hasSuffix("_A")
                    }
                    vehiclePartsCache = parts.isEmpty ? [vehicle] : parts
                } else {
                    vehiclePartsCache = []
                }
                vehicleWheelCache = realMeshes.first(where: {
                    $0.name.uppercased() == "WHEELSTYLE12_A"
                }) ?? realMeshes.first(where: {
                    $0.name.uppercased() == "WHEELSTYLE05_A"
                }) ?? realMeshes.first(where: {
                    let name = $0.name.uppercased()
                    return name.hasPrefix("WHEELSTYLE") &&
                        name.hasSuffix("_A")
                })
            }
            if !vehiclePartsCache.isEmpty {
                var unionMin = SIMD3<Float>(
                    repeating: .greatestFiniteMagnitude)
                var unionMax = SIMD3<Float>(
                    repeating: -.greatestFiniteMagnitude)
                for part in vehiclePartsCache {
                    unionMin = simd_min(unionMin, part.boundsMin)
                    unionMax = simd_max(unionMax, part.boundsMax)
                }
                // z-up authoring (see above): remap (x,z,-y).
                func remap(_ v: SIMD3<Float>) -> SIMD3<Float> {
                    SIMD3(v.x, v.z, -v.y)
                }
                let length = max(unionMax.x - unionMin.x, 0.1)
                let width = max(unionMax.y - unionMin.y, 0.1)
                // Metres already; only cap absurd lengths.
                let frameScale = min(1, 7.3 / length)
                let frameCenter = remap(
                    (unionMin + unionMax) / 2)
                // Authoring z=0 is the ground (body bottom sits
                // 0.20 m above it, wheels fill the arches).
                let frame = (upAxis: 2, center: frameCenter,
                             scale: frameScale,
                             groundOffset: frameCenter.y *
                                 frameScale)
                for part in vehiclePartsCache {
                    let partSlot = diffuseSlot(for: part)
                    let slotName = partSlot >= 0
                        ? textureNames[partSlot] : ""
                    let mapped = partSlot >= 0
                    // Material by diffuse name: paint is a
                    // white swatch x car colour, glass dark
                    // blue-grey with specular shine, misc/engine
                    // neutral. Never brick/plaster fallback.
                    let material: (texture: Int,
                                   tint: SIMD4<Float>)
                    if slotName.contains("PAINT") ||
                        part.diffuseTextureId == 0xCCBEDA91 {
                        material = (
                            mapped ? partSlot
                                : namedTexture(
                                    ["V_PAINT01_D"],
                                    procedural: "paint"),
                            SIMD4(color.x * 1.35, color.y * 1.35,
                                  color.z * 1.35, 1))
                    } else if slotName.contains("GLASS") {
                        material = (
                            mapped ? partSlot
                                : namedTexture(
                                    ["V_LIMO01_GLASS01_D",
                                     "V_GLASS01_D", "GLASS01_D"],
                                    procedural: "paintDark"),
                            SIMD4(0.42, 0.52, 0.66, 1))
                    } else if slotName.contains("ENGINE") {
                        material = (
                            mapped ? partSlot
                                : namedTexture(
                                    ["V_ENGINE01_D",
                                     "V_TRUCK01ENGINE01_D"],
                                    procedural: "paintDark"),
                            SIMD4(1.0, 1.0, 1.0, 1))
                    } else if mapped {
                        material = (partSlot,
                                    SIMD4(1.15, 1.15, 1.15, 1))
                    } else {
                        material = (
                            namedTexture(
                                ["V_LIMO01_MISC01_D",
                                 "V_CUNGSAU01_MISC01_D",
                                 "MISC01_D"],
                                procedural: "paint"),
                            SIMD4(color.x * 1.1, color.y * 1.1,
                                  color.z * 1.1, 1))
                    }
                    appendRealMesh(
                        part, origin: center, targetHeight: 1.55,
                        maxFootprint: 7.3,
                        // Nose is +X after remap; driving
                        // forward is +Z (2.7 audit).
                        rotationY: yaw - Float.pi / 2,
                        tint: material.tint,
                        contactShadow: false,
                        smallestAxisIsUp: true,
                        frameOverride: frame,
                        textureOverride: material.texture,
                        into: &batches)
                }
                // Four real wheels in the arches, spinning with
                // speed, front pair steering. Arch positions
                // scale with body length (limo-verified ratios).
                if let wheel = vehicleWheelCache {
                    let radius = max(
                        (wheel.boundsMax.x - wheel.boundsMin.x)
                            / 2, 0.1)
                    let track = width / 2 - 0.15
                    // Arch centres as length fractions from
                    // the rear bumper (limo: front 2.55,
                    // rear -2.20 at length 7.14).
                    let frontAxle = unionMin.x + length * 0.859
                    let rearAxle = unionMin.x + length * 0.193
                    let wheelName = wheel.name.uppercased()
                    let wheelTexture = wheelName
                        .contains("WHEELSTYLE12")
                        ? namedTexture(
                            ["V_WHEELSTYLE12_02_D"],
                            procedural: "paintDark")
                        : diffuseSlot(for: wheel) >= 0
                            ? diffuseSlot(for: wheel)
                            : namedTexture(
                                ["V_WHEELSTYLE21_D",
                                 "WHEELSTYLE"],
                                procedural: "paintDark")
                    for (axleX, isFront) in
                        [(frontAxle, true), (rearAxle, false)] {
                        for side: Float in [1, -1] {
                            appendVehicleWheel(
                                wheel, center: center, yaw: yaw,
                                axleX: axleX, side: side,
                                track: track, radius: radius,
                                scale: frameScale,
                                spin: spin,
                                steer: isFront ? steer : 0,
                                texture: wheelTexture,
                                into: &batches)
                        }
                    }
                }
                return
            }
            func part(_ offset: SIMD3<Float>, _ size: SIMD3<Float>,
                      _ texture: String, _ partColor: SIMD4<Float>) {
                let rotated = SIMD3<Float>(
                    offset.x * cos(yaw) + offset.z * sin(yaw), offset.y,
                    -offset.x * sin(yaw) + offset.z * cos(yaw))
                appendBox(Box(center: center + rotated, size: size,
                              texture: proceduralIndex(texture),
                              color: partColor, solid: false),
                          rotationY: yaw, into: &batches)
            }
            part(SIMD3(0, 0.55, 0), SIMD3(1.9, 0.72, 4.4), "paint", color)
            // Dark glass cabin (2.5: was saturated blue - the
            // "blue box" when no vehicle mesh was resident).
            part(SIMD3(0, 1.14, -0.25), SIMD3(1.68, 0.58, 2.15), "paintDark",
                 SIMD4(0.35, 0.42, 0.52, 1))
            part(SIMD3(0, 0.62, 2.24), SIMD3(1.7, 0.34, 0.12), "tile",
                 SIMD4(1.9, 1.8, 1.2, 1)) // headlights
            part(SIMD3(0, 0.62, -2.24), SIMD3(1.7, 0.3, 0.12), "paintDark",
                 SIMD4(2.0, 0.35, 0.3, 1)) // taillights
            for wheelX: Float in [-0.88, 0.88] {
                for wheelZ: Float in [-1.5, 1.5] {
                    part(SIMD3(wheelX, 0.34, wheelZ), SIMD3(0.3, 0.68, 0.68),
                         "paintDark", SIMD4(0.09, 0.09, 0.1, 1))
                }
            }
        }

        /// One real wheel: spin around its axle (authoring y),
        /// steer around z (front), mirror for the right side so
        /// the rim faces out, then the same remap/rotation as
        /// the body. spin/steer in radians; steer right is
        /// positive in the physics model, hence the sign flip
        /// into authoring space (y left).
        private func appendVehicleWheel(
            _ wheel: RealMesh, center: SIMD3<Float>, yaw: Float,
            axleX: Float, side: Float, track: Float,
            radius: Float, scale: Float, spin: Float,
            steer: Float, texture: Int,
            into batches: inout [Int: [Vertex]])
        {
            let floats = decodedFloats(wheel)
            guard floats.count >= wheel.vertexCount * 8 else {
                return
            }
            let cosSpin = cos(spin), sinSpin = sin(spin)
            let steerAngle = -steer
            let cosSteer = cos(steerAngle)
            let sinSteer = sin(steerAngle)
            let rotationY = yaw - Float.pi / 2
            let cosYaw = cos(rotationY), sinYaw = sin(rotationY)
            func vertex(_ index: UInt32) -> Vertex? {
                let base = Int(index) * 8
                guard base + 7 < floats.count else { return nil }
                var local = SIMD3<Float>(
                    floats[base], floats[base + 1] * side,
                    floats[base + 2])
                var normal = SIMD3<Float>(
                    floats[base + 5], floats[base + 6] * side,
                    floats[base + 7])
                // Spin around axle (y): top of wheel moves +x
                // when driving forward.
                local = SIMD3(
                    local.x * cosSpin + local.z * sinSpin,
                    local.y,
                    -local.x * sinSpin + local.z * cosSpin)
                normal = SIMD3(
                    normal.x * cosSpin + normal.z * sinSpin,
                    normal.y,
                    -normal.x * sinSpin + normal.z * cosSpin)
                // Steer around z.
                local = SIMD3(
                    local.x * cosSteer - local.y * sinSteer,
                    local.x * sinSteer + local.y * cosSteer,
                    local.z)
                normal = SIMD3(
                    normal.x * cosSteer - normal.y * sinSteer,
                    normal.x * sinSteer + normal.y * cosSteer,
                    normal.z)
                // Authoring -> car-local render (x fwd, y up,
                // z = -left), scaled, at the arch centre.
                let carLocal = SIMD3<Float>(
                    (axleX + local.x) * scale,
                    (radius + local.z) * scale,
                    -(side * track + local.y) * scale)
                let rotated = SIMD3<Float>(
                    carLocal.x * cosYaw + carLocal.z * sinYaw,
                    carLocal.y,
                    -carLocal.x * sinYaw + carLocal.z * cosYaw)
                let renderNormal = SIMD3<Float>(
                    normal.x, normal.z, -normal.y)
                let rotatedNormal = SIMD3<Float>(
                    renderNormal.x * cosYaw +
                        renderNormal.z * sinYaw,
                    renderNormal.y,
                    -renderNormal.x * sinYaw +
                        renderNormal.z * cosYaw)
                return Vertex(
                    px: center.x + rotated.x,
                    py: center.y + rotated.y,
                    pz: center.z + rotated.z,
                    nx: rotatedNormal.x, ny: rotatedNormal.y,
                    nz: rotatedNormal.z,
                    u: floats[base + 3], v: floats[base + 4],
                    r: 1.15, g: 1.15, b: 1.15, a: 1)
            }
            var triangle: [Vertex] = []
            triangle.reserveCapacity(3)
            for index in wheel.indices {
                if let vertex = vertex(index) {
                    triangle.append(vertex)
                } else {
                    triangle.removeAll()
                }
                if triangle.count == 3 {
                    batches[texture, default: []]
                        .append(contentsOf: triangle)
                    triangle.removeAll(keepingCapacity: true)
                }
            }
        }

        /// Verified NPC set for a crowd catalog index (2.5.0):
        /// body/head meshes resolved from Characters.big by the
        /// entry indices verified offline in 2.4.0. Sets whose
        /// meshes are not resident (extraction cap) fall back to
        /// the existing npcSetsCache pool so no ped is headless.
        private func crowdSet(
            _ setIndex: Int,
            fallback: [(body: [RealMesh], head: [RealMesh],
                        female: Bool)])
            -> (body: [RealMesh], head: [RealMesh], female: Bool)
        {
            if crowdSetCacheKey != meshKey {
                crowdSetCacheKey = meshKey
                crowdSetCache = [:]
            }
            if let cached = crowdSetCache[setIndex] {
                return cached
            }
            let bodyEntry = Int(sdieCrowdSetBodyEntry(Int32(setIndex)))
            let headEntry = Int(sdieCrowdSetHeadEntry(Int32(setIndex)))
            let female = sdieCrowdSetFemale(Int32(setIndex)) == 1
            func meshes(entry: Int, body: Bool) -> [RealMesh] {
                guard entry >= 0 else { return [] }
                return realMeshes.filter { mesh in
                    guard mesh.entryIndex == entry &&
                        mesh.archivePath.lowercased()
                            .contains("characters") &&
                        !mesh.skinData.isEmpty else { return false }
                    let name = mesh.name.uppercased()
                    return body
                        ? name.contains("SKIN_BODY_A_MT00") ||
                          name.contains("SKIN_BOBY_A_MT00") ||
                          name.hasSuffix("_BODY_A_MT00")
                        : name.contains("SKIN_HEAD_A_MT00")
                }
            }
            let body = meshes(entry: bodyEntry, body: true)
            let resolved: (body: [RealMesh], head: [RealMesh],
                           female: Bool)
            if body.isEmpty {
                resolved = fallback[abs(setIndex) % fallback.count]
            } else {
                let head = meshes(entry: headEntry, body: false)
                resolved = (body: body,
                            head: head.isEmpty
                                ? fallback[abs(setIndex) %
                                           fallback.count].head
                                : head,
                            female: female)
            }
            crowdSetCache[setIndex] = resolved
            return resolved
        }

        /// Crowd peds with real bodies + PED Havok clips (2.5.0).
        /// FPS budget: CPU skinning is the cost, so rendering is
        /// distance-tiered and hard-capped (near <= 30 m full
        /// with contact shadow, 30-52 m without, beyond culled;
        /// caps shrink when the frame rate sags). Skin matrices
        /// are shared per frame across peds with the same clip,
        /// gender and quantized phase/rate bucket.
        private func appendCrowd(
            npcBodies: [(body: [RealMesh], head: [RealMesh],
                         female: Bool)],
            into batches: inout [Int: [Vertex]])
        {
            let fps = input.framesPerSecond
            let nearCap = fps > 0 && fps < 34 ? 9
                : fps > 0 && fps < 46 ? 14 : 20
            let farCap = fps > 0 && fps < 34 ? 0
                : fps > 0 && fps < 46 ? 6 : 12
            let walkClips = ["PED_Walk_CYC_2", "PED_Walk_CYC_3",
                             "PED_Walk_Fast_CYC"]
            let idleClips = ["PED_Idle_HandsInPockets",
                             "PED_Idle_HandsBehindBack",
                             "PED_Stand_CrossArms",
                             "PED_Stand_LookWatch", "PED_Stand_Idle"]
            var near = 0
            var far = 0
            var matrixCache: [String: [Float]] = [:]
            for ped in crowdPeds { // nearest-first from update
                let dist = simd_length(SIMD2(ped.pos.x - player.x,
                                             ped.pos.z - player.z))
                if dist <= 30 {
                    if near >= nearCap { continue }
                    near += 1
                } else if dist <= 52 {
                    if far >= farCap { continue }
                    far += 1
                } else {
                    break
                }
                let set = crowdSet(ped.setIndex, fallback: npcBodies)
                guard !set.body.isEmpty else { continue }
                let clip: String
                let rate: Float
                switch ped.state {
                case 1: // idle
                    clip = idleClips[abs(ped.clipVariant) %
                                     idleClips.count]
                    rate = 1
                case 2: // flee
                    clip = "LOC_Run_CYC"
                    rate = 1.35
                default: // walk / rejoin
                    clip = walkClips[abs(ped.clipVariant) %
                                     walkClips.count]
                    rate = min(1.45, max(0.75, ped.speed / 1.35))
                }
                let phaseBucket = Int(ped.phase * 2) % 8
                let key = "\(clip)|\(set.female)|\(phaseBucket)|" +
                    "\(Int(rate * 4))"
                let matrices: [Float]
                if let cached = matrixCache[key] {
                    matrices = cached
                } else {
                    matrices = clipSkinMatrices(
                        clip,
                        time: elapsed * rate +
                            Float(phaseBucket) * 0.5,
                        female: set.female)
                        ?? Self.identitySkinMatrices
                    matrixCache[key] = matrices
                }
                var origin = ped.pos
                origin.y = sceneActive
                    ? (groundHeightAt(x: origin.x, z: origin.z,
                                      referenceY: origin.y)
                        ?? origin.y)
                    : 0
                if dist <= 30 {
                    appendSoftShadow(origin: origin, radius: 0.5,
                                     into: &batches)
                }
                // Game heading atan2(dx, dy) -> render facing
                // (same conversion as lane traffic yaw).
                let facing = Float.pi - ped.heading
                for mesh in set.body + set.head {
                    appendSkinnedMesh(
                        mesh, matrices: matrices, origin: origin,
                        facing: facing,
                        tint: SIMD4(1.1, 1.1, 1.1, 1),
                        into: &batches)
                }
            }
        }

        private func buildBatches() -> [Int: [Vertex]] {
            var batches: [Int: [Vertex]] = [:]
            for box in sceneBoxes() {
                appendBox(box, into: &batches)
            }
            // Player: real Sleeping Dogs character mesh (body+head group
            // from Characters.big) with procedural walk/run animation;
            // detailed Wei Shen figure until the scan delivers the mesh.
            let groups = characterMeshGroups()
            if !driving {
                appendCharacter(groups: groups, groupIndex: 0, origin: player,
                                facing: facing, phase: walkPhase,
                                amount: min(1, moveSpeed / 5),
                                punch: elapsed - punchTime,
                                shirt: SIMD4(0.92, 0.9, 0.86, 1),
                                animated: true, into: &batches)
            }
            // NPCs with real bodies + PED Havok clips (1.9.0):
            // AM_* SKIN_BODY + matching SKIN_HEAD, skinned with
            // PED_Walk_CYC_2 / PED_Idle_HandsInPockets.
            if npcSetsKey != meshKey {
                npcSetsKey = meshKey
                let allMeshes = groups.flatMap { $0 }
                // Bodies and heads are separate pools in the
                // original (2.2.0): pair same-gender head pool
                // by index instead of broken name-prefix matching
                // that left most NPCs headless. Heads are GROUPS of
                // submeshes (face + EYE material share one mesh
                // name); pooling single submeshes made the eye-only
                // submesh a whole head for some NPCs and dropped
                // the eyes for others (2.3.0 offline-verified).
                func headGroups(_ prefix: String) -> [[RealMesh]] {
                    var byName: [String: [RealMesh]] = [:]
                    var order: [String] = []
                    for mesh in allMeshes {
                        let n = mesh.name.uppercased()
                        guard n.hasPrefix(prefix) &&
                            n.contains("SKIN_HEAD_A_MT00") &&
                            !mesh.skinData.isEmpty else { continue }
                        let key = "\(mesh.entryIndex)#\(n)"
                        if byName[key] == nil { order.append(key) }
                        byName[key, default: []].append(mesh)
                    }
                    return order.compactMap { byName[$0] }
                }
                let maleHeads = headGroups("AM")
                let femaleHeads = headGroups("AF")
                var maleIndex = 0
                var femaleIndex = 0
                npcSetsCache = groups.compactMap { group in
                    let body = group.filter {
                        let n = $0.name.uppercased()
                        return (n.contains("SKIN_BODY_A_MT00") ||
                                n.contains("SKIN_BOBY_A_MT00") ||
                                n.hasSuffix("_BODY_A_MT00")) &&
                            (n.hasPrefix("AM") || n.hasPrefix("AF") ||
                             n.hasPrefix("AS_")) &&
                            !n.contains("SEXY") &&
                            // AS_026 is the sexygirl body; its mesh
                            // name carries no SEXY token and it was
                            // paired with a male head (2.3.0).
                            !n.hasPrefix("AS_026") &&
                            !$0.skinData.isEmpty
                    }
                    guard let first = body.first else { return nil }
                    let upper = first.name.uppercased()
                    let female = upper.hasPrefix("AF") ||
                        upper.contains("FEMALE") ||
                        upper.contains("OLDWOMAN") ||
                        upper.contains("WAITRESS")
                    let pool = female ? femaleHeads : maleHeads
                    guard !pool.isEmpty else {
                        return (body: body, head: [], female: female)
                    }
                    // Prefer the same-number head when it exists.
                    let number = upper.split(separator: "_")
                        .first(where: { $0.allSatisfy(\.isNumber) })
                    let matched = number.flatMap { num in
                        pool.first {
                            $0[0].name.uppercased().contains("_\(num)_")
                        }
                    }
                    let head: [RealMesh]
                    if let matched {
                        head = matched
                    } else if female {
                        head = pool[femaleIndex % pool.count]
                        femaleIndex += 1
                    } else {
                        head = pool[maleIndex % pool.count]
                        maleIndex += 1
                    }
                    return (body: body, head: head, female: female)
                }
            }
            let npcBodies = npcSetsCache
            if !crowdPeds.isEmpty && !npcBodies.isEmpty {
                // Ambient NPCs exist only as crowd peds on
                // original pedestrian lanes (FINAL RESET).
                // No resident crowd = no NPCs, never the old
                // 4 legacy loop bodies on invented paths.
                appendCrowd(npcBodies: npcBodies, into: &batches)
            }

            // Winston beside Wei during the story NIS (2.1.0),
            // real NIS clip on a real AM body.
            if storyActive,
               let winstonSet = npcBodies.first(where: { !$0.female })
                   ?? npcBodies.first,
               let matrices = clipSkinMatrices(
                   "NIS_VENDOR_EXTORTION_INTRO_WINSTON",
                   time: elapsed - storyStart, loop: false) {
                let bodyMeshes = winstonSet.body
                let headMeshes = winstonSet.head
                let origin = player + SIMD3(1.6, 0, -1.2)
                appendSoftShadow(origin: origin, radius: 0.5,
                                 into: &batches)
                for mesh in bodyMeshes + headMeshes {
                    appendSkinnedMesh(
                        mesh, matrices: matrices, origin: origin,
                        facing: facing + Float.pi,
                        tint: SIMD4(1.1, 1.1, 1.1, 1), into: &batches)
                }
            }
            // Enemies (2.1.0): real AM bodies, real thug clips;
            // telegraph flashes red like the original counter cue.
            let maleSets = npcBodies.filter { !$0.female }
            for (index, enemy) in enemies.enumerated()
            where !maleSets.isEmpty {
                let set = maleSets[(index + 1) % maleSets.count]
                let bodyMeshes = set.body
                let headMeshes = set.head
                let looping = enemy.state[1] == 1 || enemy.state[1] == 2
                guard let matrices = clipSkinMatrices(
                    enemy.clip, time: enemy.clipTime, loop: looping),
                    !bodyMeshes.isEmpty else { continue }
                appendSoftShadow(origin: enemy.pos, radius: 0.5,
                                 into: &batches)
                // Counter cue is a limb flash in the original,
                // not a whole red NPC: keep a mild warm lift
                // plus the HUD counter prompt.
                let tint: SIMD4<Float> = enemy.counterWindow
                    ? SIMD4(1.35, 0.85, 0.8, 1)
                    : SIMD4(1.05, 1.0, 0.95, 1)
                for mesh in bodyMeshes + headMeshes {
                    appendSkinnedMesh(
                        mesh, matrices: matrices, origin: enemy.pos,
                        facing: enemy.facing, tint: tint,
                        into: &batches)
                }
            }
            // Drivable car everywhere (real vehicle mesh), plus
            // ambient traffic outside the pedestrian market.
            if !sceneActive {
                appendCar(center: SIMD3(-2.5, 0, carZ), yaw: 0,
                          color: SIMD4(0.62, 0.63, 0.65, 1), into: &batches)
            }
            for car in trafficCars where sceneActive &&
                simd_length(SIMD2(car.pos.x - player.x,
                                  car.pos.z - player.z)) < 80 {
                appendCar(center: car.pos, yaw: car.yaw,
                          color: SIMD4(0.62, 0.63, 0.65, 1),
                          speed: car.speed,
                          spin: elapsed * car.speed / 0.43,
                          into: &batches)
                appendSoftShadow(origin: car.pos, radius: 2.2,
                                 into: &batches)
            }
            appendCar(center: driveCar, yaw: driveYaw,
                      color: SIMD4(0.68, 0.69, 0.71, 1),
                      speed: driveSpeedSmooth,
                      steer: vehicleState[5],
                      spin: driveWheelSpin,
                      into: &batches)
            appendSoftShadow(origin: driveCar, radius: 2.2,
                             into: &batches)
            // Punch arm swing (fallback only; with Havok animation
            // the real jab clip moves Wei's arm).
            let punchPhase = elapsed - punchTime
            if !hasHavokAnimation && punchPhase >= 0 && punchPhase < 0.35 {
                let reach = sin(punchPhase / 0.35 * Float.pi) * 0.9
                let forward = SIMD3<Float>(sin(facing), 0, cos(facing))
                appendBox(Box(center: player + SIMD3(0, 1.35, 0) + forward * (0.5 + reach),
                              size: SIMD3(0.24, 0.24, 0.7), texture: proceduralIndex("plaster"),
                              color: SIMD4(0.95, 0.75, 0.55, 1), solid: false),
                          rotationY: facing, into: &batches)
            }
            if sceneActive {
                // 60 FPS: rebuildStaticBatches is a full city
                // regroup + collision build on the main thread.
                // Every streamed entry set staticDirty, so a
                // 44-entry plan rebuilt 44x in consecutive
                // frames. Coalesce to at most ~3x/s while
                // streaming, ~7x/s when settled; first build
                // (no draws yet) is always immediate.
                if staticDirty &&
                    (instanceDraws.isEmpty ||
                     elapsed - lastStaticRebuildAt >=
                         (pendingEntries.isEmpty ? 0.15 : 0.35)) {
                    rebuildStaticBatches()
                }
            } else {
                appendRealMeshes(into: &batches)
            }
            return batches
        }

        /// The street itself is built from REAL Sleeping Dogs meshes:
        /// building fronts (LTC_BLDALLEY / LBC_STRFRNTS / LBA_...) line
        /// both sides, original props stand on the sidewalks. Procedural
        /// geometry is only the stage (ground, road, lamps, neon).
        private func appendRealMeshes(into batches: inout [Int: [Vertex]]) {
            guard !realMeshes.isEmpty else { return }
            func isCharacter(_ mesh: RealMesh) -> Bool {
                let name = mesh.name.uppercased()
                return mesh.archivePath.lowercased().contains("characters") ||
                    name.contains("SKIN_") || name.contains("WEI") ||
                    name.contains("SHEN") || name.contains("ULTRALOWPED")
            }
            func isVehicle(_ mesh: RealMesh) -> Bool {
                mesh.archivePath.lowercased().contains("vehicles") ||
                    mesh.name.uppercased().contains("CUNGSAU") ||
                    mesh.name.uppercased().contains("LIMO01") ||
                    mesh.name.uppercased().contains("WHEELSTYLE")
            }
            func isBuilding(_ mesh: RealMesh) -> Bool {
                let name = mesh.name.uppercased()
                return name.contains("BLD") || name.contains("STRFRNTS") ||
                    name.contains("ALLEY") || name.hasPrefix("LBA_") ||
                    name.hasPrefix("LBC_") || name.hasPrefix("LTC_") ||
                    name.contains("BUILDING") || name.contains("FACADE")
            }
            let buildings = realMeshes.filter { isBuilding($0) && !isCharacter($0) }
                .sorted {
                    let left = ($0.textureIndex >= 0 ? 1_000_000 : 0) + $0.indices.count
                    let right = ($1.textureIndex >= 0 ? 1_000_000 : 0) + $1.indices.count
                    return left > right
                }
            let props = realMeshes.filter {
                !isBuilding($0) && !isCharacter($0) && !isVehicle($0)
            }.sorted {
                let left = ($0.textureIndex >= 0 ? 1_000_000 : 0) + $0.indices.count
                let right = ($1.textureIndex >= 0 ? 1_000_000 : 0) + $1.indices.count
                return left > right
            }
            var namesInImage: [String] = []
            // Building fronts along both sides, repeated to fill the street.
            if !buildings.isEmpty {
                var slot = 0
                for sideIndex in 0..<2 {
                    let side: Float = sideIndex == 0 ? -13.5 : 13.5
                    for bay in 0..<7 {
                        let mesh = buildings[slot % buildings.count]
                        slot += 1
                        let z = Float(bay) * 11 - 33
                        appendRealMesh(mesh, origin: SIMD3(side, 0, z),
                                       targetHeight: 14 + Float((bay + sideIndex) % 3) * 3,
                                       maxFootprint: 18,
                                       rotationY: sideIndex == 0 ? Float.pi / 2 : -Float.pi / 2,
                                       into: &batches)
                        if !mesh.name.isEmpty && !namesInImage.contains(mesh.name) {
                            namesInImage.append(mesh.name)
                        }
                    }
                }
            }
            // Original props on the sidewalks.
            for (index, mesh) in props.prefix(14).enumerated() {
                let side: Float = index % 2 == 0 ? -6.6 : 6.6
                let z = Float(index) * 5.2 - 30
                appendRealMesh(mesh, origin: SIMD3(side, 0, z),
                               targetHeight: 2.4, maxFootprint: 5,
                               rotationY: Float(index) * 0.7, into: &batches)
                if !mesh.name.isEmpty && namesInImage.count < 6 &&
                    !namesInImage.contains(mesh.name) {
                    namesInImage.append(mesh.name)
                }
            }
            let label = namesInImage.isEmpty ? "" :
                "Echte Meshes im Bild: " + namesInImage.prefix(4).joined(separator: " · ")
            if label != input.sceneMeshNames {
                DispatchQueue.main.async { [input] in input.sceneMeshNames = label }
            }
            // Nearest named original mesh for the HUD.
            if let nearest = realMeshes.min(by: {
                abs($0.boundsMin.x - player.x) < abs($1.boundsMin.x - player.x)
            }), !nearest.name.isEmpty {
                let text = "Original: \(nearest.name) · \(nearest.indices.count / 3) tris" +
                    (nearest.textureIndex >= 0 ? " · diffuse mapped" : "")
                if text != input.nearbyText {
                    DispatchQueue.main.async { [input] in input.nearbyText = text }
                }
            }
        }


        // MARK: - Night Market scene slice (original placement)

        private func gameToRender(_ point: SIMD3<Float>) -> SIMD3<Float> {
            SIMD3(point.x - sceneOrigin.x,
                  point.z - sceneOrigin.z,
                  -(point.y - sceneOrigin.y))
        }


        /// Player position in game coordinates (x, y ground plane).
        private func playerGamePosition() -> SIMD2<Float> {
            SIMD2(sceneOrigin.x + player.x, sceneOrigin.y - player.z)
        }

        /// Runs the C++ streaming planner over all extracted scene
        /// cells; marks static batches dirty when the active set or
        /// an LOD tier changes. Hysteresis lives in the planner
        /// (load < 340 m bbox distance, unload > 440 m).
        private func replanStreaming(force: Bool) {
            guard !allScenes.isEmpty || catalogStreamingActive
            else { return }
            let gamePos = playerGamePosition()
            if !force && simd_length(gamePos - lastPlanGamePos) <= 25 {
                return
            }
            lastPlanGamePos = gamePos
            // Seamless whole-city streaming (1.9.0) replaces the
            // extracted-cells-only plan when the catalog is ready.
            if catalogStreamingActive {
                replanCatalogStreaming(gamePos: gamePos)
                return
            }
            var bboxes: [Float] = []
            bboxes.reserveCapacity(allScenes.count * 6)
            var counts: [Int32] = []
            var was: [UInt8] = []
            for (index, cell) in allScenes.enumerated() {
                bboxes.append(contentsOf: cell.worldBBox)
                counts.append(Int32(clamping: cell.instances.count))
                was.append(index < sceneLod.count && sceneLod[index] < 3
                           ? 1 : 0)
            }
            var lod = [UInt8](repeating: 3, count: allScenes.count)
            let active = bboxes.withUnsafeBufferPointer { bboxPtr in
                counts.withUnsafeBufferPointer { countPtr in
                    was.withUnsafeBufferPointer { wasPtr in
                        lod.withUnsafeMutableBufferPointer { lodPtr in
                            sdiePlanSceneStreaming(
                                bboxPtr.baseAddress, countPtr.baseAddress,
                                wasPtr.baseAddress,
                                Int32(allScenes.count),
                                gamePos.x, gamePos.y, lodPtr.baseAddress)
                        }
                    }
                }
            }
            if active >= 0 && lod != sceneLod {
                sceneLod = lod
                staticDirty = true
            }
        }

        /// Builds the GPU-instanced static city from scene
        /// instances: every instance matrix places its ref mesh at
        /// the original world position. 2.3.0 density restore -
        /// offline simulation at all six district spawns showed
        /// the old baked path (reach 210 m + 480k-index budget,
        /// geo first) kept only 370-568 of 4.8-10.6k placed
        /// instances, which is exactly the empty grey city Burhan
        /// reported in 2.2. Instancing draws all of them:
        /// reach 340 m with distance-ring LOD (small props fade
        /// by ring, geo/buildings always), exact-duplicate
        /// removal across overlapping cells, sector frustum
        /// culling per frame. Worst-case in-frustum load at the
        /// spawns is 0.8-1.3M tris, well inside M4 headroom.
        private func rebuildStaticBatches() {
            // Guard BEFORE clearing: a transient empty mesh
            // set used to wipe the city + collision and mark
            // the rebuild done, leaving holes until the next
            // unrelated dirty flag.
            guard sceneActive, !realMeshes.isEmpty, let device
            else { return }
            staticDirty = false
            lastStaticRebuildAt = elapsed
            lastStaticRebuildGamePos = playerGamePosition()
            instanceDraws = []
            collisionBoxes = []
            groundBoxes = []
            collisionTriangles = []
            groundHeightCache = [:]
            var meshesById: [UInt32: [RealMesh]] = [:]
            for mesh in realMeshes where mesh.resourceId != 0 {
                meshesById[mesh.resourceId, default: []].append(mesh)
            }
            let gamePos = playerGamePosition()
            struct Placed {
                var instance: SceneInstance
                var meshes: [RealMesh]
                var distance: Float
                var isGeo: Bool
                var center: SIMD3<Float>
                var groundSurface: Bool
                var solidSurface: Bool
                var foliage: Bool
                var radius: Float
                // Original BLOCKING/COLLISION proxy: triangles
                // feed collision, never the render batches.
                var collisionOnly: Bool = false
            }
            struct PlacedDedupKey: Hashable {
                var modelId: UInt32
                var quantized: [Int32]
            }
            var placed: [Placed] = []
            var activeScenes = 0
            var seenInstances = Set<PlacedDedupKey>()
            var seenCollision = Set<PlacedDedupKey>()
            // Ground height estimate: histogram of instance
            // translation z within 60 m (offline-verified at all
            // district spawns; the mode is the street level).
            var groundBins: [Int: Float] = [:]
            // First pass only for the ground estimate, so the
            // floating-foliage filter below can tell a park lawn
            // (bottom at street level) from a hovering plate.
            for (cellIndex, cell) in allScenes.enumerated() {
                let lod: UInt8 = cellIndex < sceneLod.count
                    ? sceneLod[cellIndex] : 3
                guard lod < 3 else { continue }
                for instance in cell.instances
                where instance.matrix.count == 16 {
                    let dx = instance.matrix[12] - gamePos.x
                    let dy = instance.matrix[13] - gamePos.y
                    let distance = sqrt(dx * dx + dy * dy)
                    if distance < 60,
                       instance.matrix[14].isFinite,
                       abs(instance.matrix[14]) < 1000 {
                        let bin = Int(instance.matrix[14].rounded())
                        groundBins[bin, default: 0] +=
                            1 / (1 + distance * 0.05)
                    }
                }
            }
            var groundZ = sceneOrigin.z + groundY
            if let best = groundBins.max(by: { $0.value < $1.value }) {
                groundZ = Float(best.key)
                let target = groundZ - sceneOrigin.z
                if abs(target - groundY) < 14 {
                    groundY += (target - groundY) * 0.5
                }
            }
            // __NIGHT/__FESTIVAL variants duplicate the base
            // placement (offline-verified on Game.big; the C++
            // entry planner already excludes them, this covers
            // the extracted-cells path). Base + emissive signs
            // carry the night look.
            // Base names from the catalog as well as resident
            // scenes: a variant whose base has not streamed
            // into allScenes yet must still not double-place.
            let baseSceneNames = Set(
                (allScenes.map { $0.name } +
                 catalog.scenes.map { $0.name }).filter {
                    !$0.hasSuffix("__NIGHT") &&
                    !$0.hasSuffix("__FESTIVAL")
                })
            for (cellIndex, cell) in allScenes.enumerated() {
                let lod: UInt8 = cellIndex < sceneLod.count
                    ? sceneLod[cellIndex] : 3
                guard lod < 3 else { continue }
                if (cell.name.hasSuffix("__NIGHT") ||
                    cell.name.hasSuffix("__FESTIVAL")),
                   baseSceneNames.contains(
                    String(cell.name.dropLast(
                        cell.name.hasSuffix("__NIGHT") ? 7 : 10))) {
                    continue
                }
                activeScenes += 1
                for instance in cell.instances where instance.refIndex >= 0
                    && instance.refIndex < cell.refs.count {
                    let ref = cell.refs[instance.refIndex]
                    let name = ref.name.uppercased()
                    // Invisible helpers: decals and rain-stopper
                    // plates never render. BLOCKING/COLLISION
                    // instances (428 in Game.big: storefront
                    // collision, building footprints, staircases)
                    // are original collision proxies - they never
                    // render either, but their triangles are the
                    // most authentic wall data in the placement
                    // and were previously thrown away entirely.
                    let collisionProxy =
                        name.contains("COLLISION") ||
                        name.contains("BLOCKING")
                    if name.contains("DECAL") || name.hasPrefix("BLOB") ||
                        name.contains("RAINSTOPPER") {
                        continue
                    }
                    guard instance.matrix.count == 16,
                          instance.box.count == 6 else { continue }
                    let meshes = meshesById[ref.modelId] ?? []
                    var lo = SIMD3<Float>(repeating: .greatestFiniteMagnitude)
                    var hi = SIMD3<Float>(repeating: -.greatestFiniteMagnitude)
                    for corner in 0..<8 {
                        let local = SIMD3<Float>(
                            corner & 1 == 0 ? instance.box[0] : instance.box[3],
                            corner & 2 == 0 ? instance.box[1] : instance.box[4],
                            corner & 4 == 0 ? instance.box[2] : instance.box[5])
                        let world = transform(local, by: instance.matrix)
                        lo = simd_min(lo, world)
                        hi = simd_max(hi, world)
                    }
                    let center = (lo + hi) / 2
                    let extent = hi - lo
                    guard center.x.isFinite, center.y.isFinite,
                          center.z.isFinite, extent.x.isFinite,
                          extent.y.isFinite, extent.z.isFinite
                    else { continue }
                    let distance = simd_length(
                        SIMD2(center.x - gamePos.x, center.y - gamePos.y))
                    let reach = distance -
                        simd_length(SIMD2(extent.x, extent.y)) / 2
                    let isGeo = instance.w2 == 15
                    let diag = simd_length(extent)
                    // Role classification (Wei-im-Baum fix):
                    // foliage/trees/signs/lamps are never ground
                    // and never a wall AABB (canopy footprint);
                    // only geo, named ground and low flat
                    // surfaces at street level lift Wei.
                    let foliage = ["FOL_", "LEAV", "PALM", "TREE",
                        "TRUNK", "BRANCH", "BUSH", "IVY", "GRASS",
                        "FLOWER", "PLANT", "HEDGE"]
                        .contains { name.contains($0) }
                    let isWater = ["SRF_WATER", "WATERSURFACE",
                                   "WATERGROUND", "WATERLEVEL"]
                        .contains { name.contains($0) }
                    let nonSolid = foliage || isWater ||
                        ["SGN_", "SIGN", "LAMP", "LIGHT",
                         "LANTERN", "DECAL", "BLOB", "WIRE",
                         "CABLE", "BANNER", "FLAG", "AWNING",
                         "CANOPY", "TARP"]
                        .contains { name.contains($0) }
                    let groundName = ["ROAD", "GROUND", "GRND",
                        "FLOOR", "STAIR", "RAMP", "SIDEWALK",
                        "PAVER", "PAVEMENT", "PLAZA", "STREET",
                        "ASPHALT", "MARKETFLOOR", "GEO", "CELL_",
                        "TERRAIN", "LAWN"]
                        .contains { name.contains($0) }
                    let groundSurface = !foliage && !isWater &&
                        (collisionProxy
                            ? name.contains("STAIR")
                            : (isGeo || groundName ||
                               (extent.z < 0.55 &&
                                lo.z <= groundZ + 1.0 && !nonSolid)))
                    // Collision from original SceneChunk
                    // placement, independent of mesh residency
                    // and render LOD: a building/stall whose
                    // mesh has not streamed yet (or was ring-
                    // culled) still blocks and still carries
                    // ground. Before, Wei walked through every
                    // not-yet-resident instance and could spawn
                    // inside one. Deduped across overlapping
                    // cells like the render path.
                    if reach < 95, extent.x < 90, extent.y < 90,
                       extent.z > 0.22 {
                        let collisionKey = PlacedDedupKey(
                            modelId: ref.modelId,
                            quantized: instance.matrix.map {
                                Int32(min(2_000_000_000, max(
                                    -2_000_000_000,
                                    (($0.isFinite ? $0 : 0) * 50)
                                        .rounded())))
                            })
                        if seenCollision.insert(collisionKey).inserted {
                            let a = gameToRender(lo)
                            let b = gameToRender(hi)
                            let box = CollisionBox(
                                min: SIMD2(min(a.x, b.x),
                                           min(a.z, b.z)),
                                max: SIMD2(max(a.x, b.x),
                                           max(a.z, b.z)),
                                bottom: min(a.y, b.y),
                                top: max(a.y, b.y))
                            if groundSurface {
                                groundBoxes.append(box)
                            }
                            if !isGeo && !nonSolid &&
                                extent.z > 0.4 {
                                collisionBoxes.append(box)
                            }
                        }
                    }
                    // Rendering still needs a resident mesh.
                    guard !meshes.isEmpty else { continue }
                    // Floating foliage plates only: flat, wide and
                    // clearly above street level. The old blanket
                    // diag > 14 rule deleted real park/hospital
                    // lawns (VICPARKGEO013_GRASS 174 m diag at
                    // ground level) and whole trees, leaving grey
                    // ground in Victoria Park.
                    if !collisionProxy &&
                        (name.contains("FOL_") || name.contains("GRASS") ||
                        name.contains("LEAVES") ||
                        name.contains("FLOWERBED")) &&
                        extent.z < 0.6 && diag > 7 &&
                        lo.z > groundZ + 2.5 {
                        continue
                    }
                    // Distance-ring LOD: density near Wei, only
                    // larger silhouettes far away; geo (merged
                    // ground/building shells) always survives.
                    if reach > 340 && !collisionProxy { continue }
                    // Merged-cell shell (CELL_xxx geo, DIFFUSE_CELL
                    // atlas) is the far LOD: near Wei it covers
                    // detailed roads/facades with flat atlas
                    // patches (offline-verified). It fills only
                    // beyond 110 m centre distance; road/building
                    // geo (the actual ground) always stays.
                    if !collisionProxy && isGeo && distance < 110 && diag > 80 &&
                        (name.hasPrefix("CELL_")
                         || name.contains("NIGHTMARKET")) {
                        continue
                    }
                    if !isGeo && !collisionProxy {
                        if reach > 220 && diag < 6 { continue }
                        if reach > 130 && diag < 2.2 { continue }
                        if reach > 60 && diag < 0.9 { continue }
                    }
                    // Overlapping cells repeat some instances
                    // verbatim; draw each placement once.
                    // Hashable struct key instead of building a
                    // 16-number string per instance per rebuild.
                    let dedupKey = PlacedDedupKey(
                        modelId: ref.modelId,
                        quantized: instance.matrix.map {
                            Int32(min(2_000_000_000, max(
                                -2_000_000_000,
                                (($0.isFinite ? $0 : 0) * 50)
                                    .rounded())))
                        })
                    guard seenInstances.insert(dedupKey).inserted
                    else { continue }
                    placed.append(Placed(
                        instance: instance, meshes: meshes,
                        distance: max(reach, 0), isGeo: isGeo,
                        center: center,
                        groundSurface: groundSurface,
                        solidSurface: collisionProxy || !nonSolid,
                        foliage: foliage,
                        radius: diag / 2,
                        collisionOnly: collisionProxy))
                }
            }
            // Safety cap only (simulation peak ~15k at the spawns):
            // nearest first so a pathological cell stack degrades
            // far detail, never the street Wei stands in.
            placed.sort { $0.distance < $1.distance }
            if placed.count > 24000 {
                placed.removeLast(placed.count - 24000)
            }
            // Group instances per submesh, sector-sorted inside
            // each group for frustum culling.
            struct Group {
                var mesh: RealMesh
                var key: String
                var texture: Int
                var color: SIMD4<Float>
                var items: [(sector: Int, distance: Float,
                             slack: Float,
                             data: InstanceData)] = []
            }
            var groups: [String: Group] = [:]
            var totalTriangles = 0
            // Triangle budget: instance-count cap alone let a
            // stack of merged-geo cells exceed any frame
            // budget. Placed is nearest-first, so the budget
            // drops far silhouettes, never the street at Wei.
            let triangleBudget = 2_400_000
            for item in placed where !item.collisionOnly {
                let renderCenter = gameToRender(item.center)
                let dx = renderCenter.x - player.x
                let dz = renderCenter.z - player.z
                let centerDistance = sqrt(dx * dx + dz * dz)
                let sector = centerDistance < 35 ? -1
                    : Int((atan2(dz, dx) / (Float.pi / 4)).rounded())
                        & 7
                let itemTriangles = item.meshes.reduce(0) {
                    $0 + $1.indices.count / 3
                }
                if totalTriangles + itemTriangles >
                        triangleBudget && item.distance > 60 {
                    continue
                }
                totalTriangles += itemTriangles
                let slack: Float = centerDistance > 1
                    ? asin(min(1, item.radius / centerDistance))
                    : .pi / 2
                let model = instanceModel(matrix: item.instance.matrix)
                for mesh in item.meshes {
                    let key = "\(mesh.archivePath)#\(mesh.entryIndex)#" +
                        "\(mesh.name)#\(mesh.materialId)#" +
                        "\(mesh.vertexCount)#\(mesh.indices.count)#" +
                        "\(mesh.indices.first ?? 0)#" +
                        "\(mesh.indices.last ?? 0)#" +
                        "\(mesh.diffuseTextureId)"
                    if groups[key] == nil {
                        let material = sceneMeshMaterial(mesh)
                        groups[key] = Group(
                            mesh: mesh, key: key,
                            texture: material.texture,
                            color: SIMD4<Float>(
                                material.tint, material.tint,
                                material.tint, material.alphaTest))
                    }
                    let groupColor = groups[key]!.color
                    groups[key]?.items.append((
                        sector: sector, distance: item.distance,
                        slack: slack,
                        data: InstanceData(
                            model: model,
                            color: groupColor)))
                }
            }
            var instanceData: [InstanceData] = []
            instanceData.reserveCapacity(
                groups.values.reduce(0) { $0 + $1.items.count })
            var usedMeshKeys = Set<String>()
            for group in groups.values.sorted(by: { $0.key < $1.key }) {
                guard let uploaded = instancedMesh(
                    for: group.mesh, key: group.key) else { continue }
                usedMeshKeys.insert(group.key)
                let sorted = group.items.sorted {
                    $0.sector != $1.sector
                        ? $0.sector < $1.sector
                        : $0.distance < $1.distance
                }
                var ranges: [InstanceRange] = []
                for item in sorted {
                    if var last = ranges.last,
                       last.sector == item.sector {
                        last.count += 1
                        last.minDistance = min(
                            last.minDistance, item.distance)
                        last.angularSlack = max(
                            last.angularSlack, item.slack)
                        ranges[ranges.count - 1] = last
                    } else {
                        ranges.append(InstanceRange(
                            sector: item.sector,
                            start: instanceData.count, count: 1,
                            minDistance: item.distance,
                            angularSlack: item.slack))
                    }
                    instanceData.append(item.data)
                }
                instanceDraws.append(InstanceDraw(
                    mesh: uploaded, texture: group.texture,
                    ranges: ranges))
            }
            // Prune submesh buffers no longer placed (entry
            // eviction / district change) so GPU memory follows
            // the streamed city instead of growing forever.
            instancedMeshCache = instancedMeshCache.filter {
                usedMeshKeys.contains($0.key)
            }
            if !instanceData.isEmpty {
                instanceBuffer = device.makeBuffer(
                    bytes: instanceData,
                    length: instanceData.count *
                        MemoryLayout<InstanceData>.stride,
                    options: .storageModeShared)
            } else {
                instanceBuffer = nil
            }
            // Collision triangles from the placed geometry itself
            // near the player, capped, spatial-hashed. This stops
            // Wei at stall counters, railings and stairs the AABBs
            // approximate badly, and the ground snap raycasts it.
            var triCount = 0
            for item in placed where item.distance < 55 &&
                triCount < 90_000 {
                for mesh in item.meshes where triCount < 90_000 {
                    let floats = decodedFloats(mesh)
                    guard floats.count >= mesh.vertexCount * 8
                    else { continue }
                    var i = 0
                    while i + 2 < mesh.indices.count &&
                        triCount < 90_000 {
                        var corners: [SIMD3<Float>] = []
                        for k in 0..<3 {
                            let base = Int(mesh.indices[i + k]) * 8
                            guard base + 2 < floats.count else {
                                corners = []
                                break
                            }
                            let local = SIMD3<Float>(
                                floats[base], floats[base + 1],
                                floats[base + 2])
                            corners.append(gameToRender(transform(
                                local, by: item.instance.matrix)))
                        }
                        i += 3
                        guard corners.count == 3 else { continue }
                        // BBox overlap with the collision
                        // window, not centre distance: a large
                        // merged-geo ground triangle covering
                        // Wei has its centre far away and was
                        // dropped, leaving a ground hole.
                        let triLo = SIMD3<Float>(
                            min(corners[0].x, corners[1].x,
                                corners[2].x),
                            min(corners[0].y, corners[1].y,
                                corners[2].y),
                            min(corners[0].z, corners[1].z,
                                corners[2].z))
                        let triHi = SIMD3<Float>(
                            max(corners[0].x, corners[1].x,
                                corners[2].x),
                            max(corners[0].y, corners[1].y,
                                corners[2].y),
                            max(corners[0].z, corners[1].z,
                                corners[2].z))
                        if triHi.x < player.x - 55 ||
                            triLo.x > player.x + 55 ||
                            triHi.z < player.z - 55 ||
                            triLo.z > player.z + 55 ||
                            triHi.y < player.y - 6 ||
                            triLo.y > player.y + 8 { continue }
                        // Trunk/root triangles near street
                        // level still block (narrow-filtered in
                        // resolveCollisions); canopy above
                        // head height never does.
                        let triTop = max(corners[0].y,
                                         corners[1].y,
                                         corners[2].y)
                        collisionTriangles.append(
                            CollisionTriangle(
                                a: corners[0], b: corners[1],
                                c: corners[2],
                                ground: item.groundSurface,
                                solid: item.solidSurface ||
                                    (item.foliage &&
                                     triTop <= groundY + 2.0)))
                        triCount += 1
                    }
                }
            }
            rebuildCollisionGrids()
            // Spawn may only become provably blocked once the
            // stall/building around it streams in; revalidate
            // while Wei is still at the spawn anchor.
            if !spawnValidationPending &&
                simd_length(SIMD2(player.x - spawnAnchor.x,
                                  player.z - spawnAnchor.z)) < 2.5 &&
                !capsuleClear(player) {
                spawnValidationPending = true
            }
            validateSpawnClearance()
            let catalogCells = catalogStreamingActive
                ? catalog.scenes.count : allScenes.count
            let label = "\(input.districtName) · Stadt-Streaming: " +
                "\(activeScenes)/\(catalogCells) Zellen · " +
                "\(residentEntries.count) Einträge · " +
                "\(placed.count) Instanzen · \(totalTriangles) Tris"
            if label != input.sceneMeshNames {
                DispatchQueue.main.async { [input] in
                    input.sceneMeshNames = label
                }
            }
        }

        /// Row-vector transform: world = local * matrix.
        private func transform(_ local: SIMD3<Float>,
                               by m: [Float]) -> SIMD3<Float> {
            SIMD3(local.x * m[0] + local.y * m[4] + local.z * m[8] + m[12],
                  local.x * m[1] + local.y * m[5] + local.z * m[9] + m[13],
                  local.x * m[2] + local.y * m[6] + local.z * m[10] + m[14])
        }

        /// Material resolution for one city submesh: texture slot,
        /// tint and alpha-test flag. Road/ground materials mostly
        /// reference _N/_S slots (offline census: RD_* diffuse
        /// picks were 3736x RDS_ASPHALT001_N, 1348x _S, almost
        /// never _D); the real diffuse shares the stem
        /// (RDS_ASPHALT001_D in shared entry 1388), so swap the
        /// suffix before falling back to a family material. That
        /// swap is what puts real asphalt/pavers/lines on the
        /// ground instead of smooth grey.
        private func sceneMeshMaterial(
            _ mesh: RealMesh
        ) -> (texture: Int, tint: Float, alphaTest: Float) {
            let upperName = mesh.name.uppercased()
            let isGround = upperName.hasPrefix("ROAD") ||
                upperName.hasPrefix("RD_") ||
                upperName.hasPrefix("RDD_") ||
                upperName.contains("GROUND") ||
                upperName.contains("GRND") ||
                upperName.contains("MARKETFLOOR") ||
                upperName.contains("FLOOR") ||
                upperName.contains("STREET") ||
                upperName.contains("PLAZA") ||
                upperName.contains("PAVEMENT") ||
                upperName.contains("SIDEWALK") ||
                upperName.contains("PAVER") ||
                upperName.contains("ASPHALT")
            func fallbackTexture() -> Int {
                if isGround {
                    return namedTexture(
                        ["RDS_ASPHALT001_D", "RDS_ASPHALTROUGH001_D",
                         "SWK_PAVERS002_D", "MARKETROAD001_D",
                         "ASPHALTROUGH002_D", "HERRINGBONE001_D",
                         "TRN_STREETGRND003_D", "STREETGRND"],
                        procedural: "asphalt")
                }
                let families: [([String], [String], String)] = [
                    (["STALL", "AWNING", "TARP", "CANOPY"],
                     ["MARKETSTALL001_D", "TARP001_D", "AWNING"], "wood"),
                    (["SIGN", "SGN", "NEON", "BILLBOARD"],
                     ["SGN_", "SIGN"], "plaster"),
                    (["GLASS", "WINDOW"],
                     ["GENERICWINDOWGLASS001_D", "WINDOWGLASS"], "tile"),
                    (["WOOD", "CRATE", "PLANK", "DOOR"],
                     ["WOODPLANK001_D", "WOODCRATE001_D", "DOOR"], "wood"),
                    (["METAL", "PIPE", "ACUNIT", "DUCT", "RAIL", "FENCE"],
                     ["METAL001_D", "METALDIRTY001_D", "PIPE"], "concrete"),
                    (["BRICK"], ["BRICKWALLOLD001_D", "BRICK"], "brick"),
                    (["TILE"], ["TILESMALL001_D", "TILE"], "tile"),
                    (["CONCRETE", "WALL", "BLD", "BUILDING", "FACADE",
                      "STOREFRONT", "SHOP"],
                     ["PLASTER001_D", "ALLEYGREYWALL001_D",
                      "CONCRETE001_D", "STOREFRONT001_D"], "concrete"),
                ]
                for (tokens, textures, procedural) in families
                where tokens.contains(where: { upperName.contains($0) }) {
                    return namedTexture(textures, procedural: procedural)
                }
                return namedTexture(
                    ["PLASTER001_D", "CONCRETE001_D", "WALL_D"],
                    procedural: "concrete")
            }
            var textureIndex = diffuseSlot(for: mesh)
            var texName = textureIndex >= 0
                ? textureNames[textureIndex].uppercased() : ""
            if textureIndex < 0, mesh.textureIndex >= 0,
               mesh.textureIndex < textureNames.count,
               mesh.textureIndex < textureResourceIds.count,
               textureResourceIds[mesh.textureIndex] ==
                   mesh.diffuseTextureId {
                // _N/_S slot chosen as diffuse: try the _D stem.
                let slotName = textureNames[mesh.textureIndex]
                    .uppercased()
                for suffix in ["_N", "_S"] where slotName.hasSuffix(suffix) {
                    let diffuseName =
                        String(slotName.dropLast(suffix.count)) + "_D"
                    if let index = textureNames.firstIndex(
                        of: diffuseName),
                       mappedTextureValid(index) {
                        textureIndex = index
                        texName = diffuseName
                        break
                    }
                }
            }
            let mapped = textureIndex >= 0
            if !mapped {
                textureIndex = fallbackTexture()
                texName = textureIndex >= 0 &&
                    textureIndex < textureNames.count
                    ? textureNames[textureIndex].uppercased() : ""
            }
            // Illuminated signs (_SI/_ASI/SGN) glow at night.
            let isSign = texName.contains("_SI") ||
                texName.contains("_ASI") ||
                texName.hasPrefix("SGN_") ||
                upperName.contains("SIGN")
            // 2.5: ground and unmapped fallbacks were tinted
            // below 1.0 on top of night ambient, which crushed
            // streets/walls to dark blue or flat beige.
            let tint: Float = isSign ? 1.9
                : isGround ? (mapped ? 1.30 : 1.25)
                : mapped ? 1.15 : 0.98
            // Instance colour alpha encodes the material
            // class for the fragment shader: 0 = alpha-test
            // (foliage/fence), 0.25 = water surface, 1 =
            // opaque. Water is the real SRF_WATER diffuse /
            // WATERGROUND geo, shaded with animated fresnel
            // in the shader instead of as static ground.
            let isWater = ["SRF_WATER", "WATERSURFACE",
                           "WATERGROUND", "WATERLEVEL"]
                .contains { texName.contains($0) ||
                    upperName.contains($0) }
            let alphaTest: Float = isWater ? 0.25
                : ["FOL_", "LEAV", "IVY", "CHAINLINK",
                   "FENCE", "GRASS", "PALM", "BARBWIRE",
                   "FLOWERBED"]
                    .contains { texName.contains($0) ||
                        upperName.contains($0) } ? 0 : 1
            return (textureIndex, tint, alphaTest)
        }

        /// Uploads one submesh once for GPU instancing (indexed,
        /// local space; the instance matrix places it). Cached by
        /// entry+name+material+index range; pruned to the used set
        /// on every rebuild.
        private func instancedMesh(
            for mesh: RealMesh, key: String) -> InstancedMesh?
        {
            if let cached = instancedMeshCache[key] { return cached }
            guard let device, mesh.vertexCount > 0,
                  mesh.indices.count >= 3 else { return nil }
            // Out-of-range indices read garbage GPU memory
            // (streaks/lines across the city); reject the
            // submesh instead of drawing undefined geometry.
            guard mesh.indices.allSatisfy({
                Int($0) < mesh.vertexCount
            }) else { return nil }
            let floats = decodedFloats(mesh)
            guard floats.count >= mesh.vertexCount * 8 else { return nil }
            func finite(_ value: Float, _ fallback: Float) -> Float {
                value.isFinite ? value : fallback
            }
            var vertices: [Vertex] = []
            vertices.reserveCapacity(mesh.vertexCount)
            for vertex in 0..<mesh.vertexCount {
                let base = vertex * 8
                vertices.append(Vertex(
                    px: finite(floats[base], 0),
                    py: finite(floats[base + 1], 0),
                    pz: finite(floats[base + 2], 0),
                    nx: finite(floats[base + 5], 0),
                    ny: finite(floats[base + 6], 1),
                    nz: finite(floats[base + 7], 0),
                    u: finite(floats[base + 3], 0),
                    v: finite(floats[base + 4], 0),
                    r: 1, g: 1, b: 1, a: 1))
            }
            guard let vertexBuffer = device.makeBuffer(
                    bytes: vertices,
                    length: vertices.count *
                        MemoryLayout<Vertex>.stride,
                    options: .storageModeShared),
                  let indexBuffer = device.makeBuffer(
                    bytes: mesh.indices,
                    length: mesh.indices.count * 4,
                    options: .storageModeShared)
            else { return nil }
            let uploaded = InstancedMesh(
                vertexBuffer: vertexBuffer, indexBuffer: indexBuffer,
                indexCount: mesh.indices.count)
            instancedMeshCache[key] = uploaded
            return uploaded
        }

        /// Instance model matrix in render space: gameToRender
        /// composed with the row-vector instance matrix
        /// (world = local * m). Render axes: x = game x,
        /// y = game z (up), z = -game y.
        private func instanceModel(matrix m: [Float]) -> simd_float4x4 {
            simd_float4x4(columns: (
                SIMD4<Float>(m[0], m[2], -m[1], 0),
                SIMD4<Float>(m[4], m[6], -m[5], 0),
                SIMD4<Float>(m[8], m[10], -m[9], 0),
                SIMD4<Float>(m[12] - sceneOrigin.x,
                             m[14] - sceneOrigin.z,
                             -(m[13] - sceneOrigin.y), 1)))
        }


        /// CPU skinning for the Havok-animated player (1.7.0).
        /// Mesh authoring space is skeleton reference space / 4
        /// (verified offline); matrices map skeleton meters to
        /// animated world (x forward, y left, z up), which remaps
        /// to render space as (y, z, x) - left +x, up +y, forward
        /// +z, matching appendRealMesh - before facing rotation.
        private func appendSkinnedMesh(
            _ mesh: RealMesh, matrices: [Float], origin: SIMD3<Float>,
            facing: Float, tint: SIMD4<Float>,
            into batches: inout [Int: [Vertex]])
        {
            let vertexCount = mesh.vertexCount
            guard vertexCount > 0,
                  mesh.skinData.count >= vertexCount * 8,
                  !mesh.paletteBoneNames.isEmpty else { return }
            let cacheKey = "\(mesh.archivePath)#\(mesh.entryIndex)#" +
                "\(mesh.name)#\(mesh.resourceId)"
            let paletteBones: [Int]
            if let cached = paletteBoneCache[cacheKey] {
                paletteBones = cached
            } else {
                // Face/prop palette bones are not in BasicMale;
                // falling back to the head/pelvis bone keeps NPC
                // heads attached instead of collapsing (headless).
                let fallback = mesh.name.uppercased()
                    .contains("SKIN_HEAD")
                    ? (boneIndexByName["Bip01 Head"] ?? 10)
                    : (boneIndexByName["Bip01 Pelvis"] ?? 1)
                paletteBones = mesh.paletteBoneNames.map {
                    boneIndexByName[$0] ?? fallback
                }
                paletteBoneCache[cacheKey] = paletteBones
            }
            let boneCount = matrices.count / 12
            let upperMeshName = mesh.name.uppercased()
            let outfitTexture: [String] =
                upperMeshName.contains("T_TSHIRT")
                    ? ["T_TSHIRT_A_D", "WEI_ARMS_D"]
                : upperMeshName.contains("P_JEANSBOOT")
                    ? ["P_JEANSBOOT_A_D"]
                : upperMeshName.contains("S_WHITETOPS")
                    ? ["S_WHITETOPS_A_D"]
                : upperMeshName.contains("WEI_HEAD")
                    ? ["WEI_HEAD_D"]
                : upperMeshName.contains("SKIN_HEAD")
                    ? ["TM_H_020_D", "TM_H_014_D", "TF_H_024_D"]
                : []
            // Real diffuse by resource id only. The old fallback
            // stretched HANDS_MW_B / WEI_ARMS over whole NPC
            // bodies when their slot was stale (red NPC); a
            // neutral plaster fallback is honest until the real
            // diffuse streams in.
            let diffuse = diffuseSlot(for: mesh)
            let textureIndex = diffuse >= 0 ? diffuse
                : namedTexture(outfitTexture, procedural: "plaster")
            let floats = decodedFloats(mesh)
            guard floats.count >= vertexCount * 8 else { return }
            let skin = [UInt8](mesh.skinData)
            let cosF = cos(facing)
            let sinF = sin(facing)
            var positions: [SIMD3<Float>] = []
            var normals: [SIMD3<Float>] = []
            positions.reserveCapacity(vertexCount)
            normals.reserveCapacity(vertexCount)
            for vertex in 0..<vertexCount {
                let base = vertex * 8
                // Parser now returns metres (2.7 stride-16
                // scale fix); no x4 compensation here.
                let point = SIMD3<Float>(floats[base], floats[base + 1],
                                         floats[base + 2])
                let normal = SIMD3<Float>(floats[base + 5], floats[base + 6],
                                          floats[base + 7])
                var skinned = SIMD3<Float>(0, 0, 0)
                var skinnedNormal = SIMD3<Float>(0, 0, 0)
                var weightSum: Float = 0
                for influence in 0..<4 {
                    let paletteIndex = Int(skin[vertex * 8 + influence])
                    let weight = Float(skin[vertex * 8 + 4 + influence]) / 255
                    guard weight > 0, paletteIndex < paletteBones.count
                    else { continue }
                    let bone = paletteBones[paletteIndex]
                    guard bone >= 0, bone < boneCount else { continue }
                    let m = bone * 12
                    skinned += weight * SIMD3<Float>(
                        matrices[m] * point.x + matrices[m + 1] * point.y +
                            matrices[m + 2] * point.z + matrices[m + 3],
                        matrices[m + 4] * point.x + matrices[m + 5] * point.y +
                            matrices[m + 6] * point.z + matrices[m + 7],
                        matrices[m + 8] * point.x + matrices[m + 9] * point.y +
                            matrices[m + 10] * point.z + matrices[m + 11])
                    skinnedNormal += weight * SIMD3<Float>(
                        matrices[m] * normal.x + matrices[m + 1] * normal.y +
                            matrices[m + 2] * normal.z,
                        matrices[m + 4] * normal.x + matrices[m + 5] * normal.y +
                            matrices[m + 6] * normal.z,
                        matrices[m + 8] * normal.x + matrices[m + 9] * normal.y +
                            matrices[m + 10] * normal.z)
                    weightSum += weight
                }
                if weightSum > 0.001 {
                    skinned /= weightSum
                    skinnedNormal /= weightSum
                } else {
                    skinned = point
                    skinnedNormal = normal
                }
                // Animated world (x fwd, y left, z up) -> render
                // (x right, y up, z fwd), then facing rotation.
                let local = SIMD3<Float>(skinned.y, skinned.z, skinned.x)
                let rotated = SIMD3<Float>(
                    local.x * cosF + local.z * sinF, local.y,
                    -local.x * sinF + local.z * cosF)
                positions.append(origin + rotated)
                let localNormal = SIMD3<Float>(skinnedNormal.y,
                                               skinnedNormal.z,
                                               skinnedNormal.x)
                let rotatedNormal = SIMD3<Float>(
                    localNormal.x * cosF + localNormal.z * sinF,
                    localNormal.y,
                    -localNormal.x * sinF + localNormal.z * cosF)
                let length = simd_length(rotatedNormal)
                normals.append(length > 0.001
                    ? rotatedNormal / length : SIMD3(0, 1, 0))
            }
            var triangle: [Vertex] = []
            triangle.reserveCapacity(3)
            for index in mesh.indices {
                let vertex = Int(index)
                guard vertex >= 0, vertex < vertexCount else {
                    triangle.removeAll()
                    continue
                }
                let position = positions[vertex]
                let normal = normals[vertex]
                triangle.append(Vertex(
                    px: position.x, py: position.y, pz: position.z,
                    nx: normal.x, ny: normal.y, nz: normal.z,
                    // Original UVs: v=0 is the texture top
                    // (DX/Metal). Flipping v sampled the black
                    // atlas regions - arms/hands 100% black,
                    // heads/bodies half black (2.3.0 offline
                    // render of real NPC meshes/textures).
                    u: floats[vertex * 8 + 3],
                    v: floats[vertex * 8 + 4],
                    r: tint.x, g: tint.y, b: tint.z, a: 1))
                if triangle.count == 3 {
                    batches[textureIndex, default: []]
                        .append(contentsOf: triangle)
                    triangle.removeAll(keepingCapacity: true)
                }
            }
        }

        private func appendRealMesh(
            _ mesh: RealMesh, origin: SIMD3<Float>, targetHeight: Float,
            maxFootprint: Float = 6, rotationY: Float = 0,
            tint: SIMD4<Float> = SIMD4(1.25, 1.25, 1.25, 1),
            animPhase: Float = 0, animAmount: Float = 0, punch: Float = -10,
            contactShadow: Bool = true,
            smallestAxisIsUp: Bool = false,
            frameOverride: (upAxis: Int, center: SIMD3<Float>,
                            scale: Float, groundOffset: Float)? = nil,
            textureOverride: Int = -2,
            into batches: inout [Int: [Vertex]])
        {
            let extent = mesh.boundsMax - mesh.boundsMin
            guard extent.x > 0.0001, extent.y > 0.0001, extent.z > 0.0001
            else { return }
            // Tallest axis is up: character bounds are ~0.36 tall in Z,
            // props are usually tallest in Y. Vehicles are the
            // exception (2.5 fix): their LONGEST axis is the car
            // length, so tallest-is-up stood every car on its nose
            // (Burhan's vertical car in 2.4). For a car the height
            // is the SMALLEST extent (1.5 < width 1.9 < length 4.6),
            // whichever authoring axis that is.
            let upAxis = frameOverride?.upAxis ?? (smallestAxisIsUp
                ? (extent.x <= extent.y && extent.x <= extent.z ? 0
                   : (extent.y <= extent.z ? 1 : 2))
                : (extent.z >= extent.y && extent.z >= extent.x ? 2
                   : (extent.y >= extent.x ? 1 : 0)))
            func remap(_ value: SIMD3<Float>) -> SIMD3<Float> {
                switch upAxis {
                case 2: return SIMD3(value.x, value.z, -value.y)
                case 0: return SIMD3(value.z, value.x, value.y)
                default: return value
                }
            }
            let remappedMin = remap(mesh.boundsMin)
            let remappedMax = remap(mesh.boundsMax)
            let remappedExtent = SIMD3(
                abs(remappedMax.x - remappedMin.x),
                abs(remappedMax.y - remappedMin.y),
                abs(remappedMax.z - remappedMin.z))
            guard remappedExtent.y > 0.0001 else { return }
            var scale = targetHeight / remappedExtent.y
            let footprint = max(remappedExtent.x, remappedExtent.z)
            if footprint * scale > maxFootprint { scale = maxFootprint / footprint }
            // Shared frame (vehicle parts): every submesh of one
            // car must use the UNION bounds' centre/scale, or each
            // part is normalised to full car height on its own and
            // wheels/glass/body explode into a jumbled box (2.4).
            let center = frameOverride?.center
                ?? remap((mesh.boundsMin + mesh.boundsMax) / 2)
            let groundOffset = frameOverride?.groundOffset
                ?? (center.y - min(remappedMin.y, remappedMax.y)) * scale
            if let frameOverride { scale = frameOverride.scale }
            let diffuse = diffuseSlot(for: mesh)
            let mappedValid = diffuse >= 0
            // Unmapped fallback must never be a blood/grime/decal
            // texture (1.4.1 Wei wore OBJ_SCUFFBLOOD). Characters
            // fall back to skin/shirt tones, city to wall diffuse.
            let isCharacterMesh = mesh.archivePath.lowercased().contains("characters") ||
                mesh.name.uppercased().contains("SKIN_") ||
                mesh.name.uppercased().contains("WEI")
            let textureIndex = textureOverride >= 0
                ? textureOverride
                : mappedValid
                ? diffuse
                : isCharacterMesh
                    ? namedTexture([], procedural: "plaster")
                    : namedTexture(["BRICKWALLOLD001_D","ALLEYGREYWALL001_D","PLASTER001_D","CONCRETEWALL001_D","WALL_D"],
                                   procedural: mesh.archivePath.lowercased().contains("vehicles")
                                       ? "paintDark" : "concrete")
            let floats = decodedFloats(mesh)
            guard floats.count >= mesh.vertexCount * 8 else { return }
            func vertex(_ index: UInt32) -> Vertex? {
                let base = Int(index) * 8
                guard base + 7 < floats.count else { return nil }
                let local = remap(SIMD3<Float>(floats[base], floats[base + 1],
                                               floats[base + 2])) - center
                let normal = remap(SIMD3<Float>(floats[base + 5],
                                                floats[base + 6],
                                                floats[base + 7]))
                var scaled = SIMD3(local.x * scale,
                                   local.y * scale + groundOffset,
                                   local.z * scale)
                if animAmount > 0.01 {
                    // Procedural walk/run on the real mesh: legs swing
                    // opposite by side, arms counter-swing, body bobs.
                    let yNorm = min(1, max(0, scaled.y / max(targetHeight, 0.01)))
                    let side: Float = scaled.x >= 0 ? 1 : -1
                    let swing = sin(animPhase) * animAmount
                    if yNorm < 0.52 {
                        scaled.z += swing * side * (0.52 - yNorm) * 0.85
                    } else if abs(scaled.x) > targetHeight * 0.16 {
                        scaled.z -= swing * side * (yNorm - 0.52) * 0.7
                    }
                    scaled.y += abs(cos(animPhase)) * animAmount * 0.055
                }
                if punch >= 0 && punch < 0.35 {
                    // Right arm thrusts forward.
                    let yNorm = scaled.y / max(targetHeight, 0.01)
                    if scaled.x > targetHeight * 0.14 && yNorm > 0.5 && yNorm < 0.85 {
                        scaled.z += sin(punch / 0.35 * Float.pi) * 0.55
                    }
                }
                let rotated = SIMD3(
                    scaled.x * cos(rotationY) + scaled.z * sin(rotationY),
                    scaled.y,
                    -scaled.x * sin(rotationY) + scaled.z * cos(rotationY))
                let position = origin + rotated
                // Normals must yaw with the mesh (2.5: they did
                // not, so turned cars/props lit from the wrong
                // side and read as flat dark boxes).
                let rotatedNormal = SIMD3(
                    normal.x * cos(rotationY) +
                        normal.z * sin(rotationY),
                    normal.y,
                    -normal.x * sin(rotationY) +
                        normal.z * cos(rotationY))
                return Vertex(
                    px: position.x, py: position.y, pz: position.z,
                    nx: rotatedNormal.x, ny: rotatedNormal.y,
                    nz: rotatedNormal.z,
                    u: floats[base + 3], v: floats[base + 4], // v=0 top, no flip (2.3.0)
                    r: tint.x, g: tint.y, b: tint.z, a: 1)
            }
            var triangle: [Vertex] = []
            triangle.reserveCapacity(3)
            for index in mesh.indices {
                if let vertex = vertex(index) {
                    triangle.append(vertex)
                } else {
                    triangle.removeAll()
                }
                if triangle.count == 3 {
                    batches[textureIndex, default: []].append(contentsOf: triangle)
                    triangle.removeAll(keepingCapacity: true)
                }
            }
            // Fake contact shadow (ground-level meshes only; the
            // head composite passes contactShadow: false - this box
            // at shoulder height was the black plane in 1.4.1).
            if contactShadow {
                appendSoftShadow(
                    origin: origin,
                    radius: max(0.6, remappedExtent.x * scale * 0.6),
                    into: &batches)
            }
        }

        /// SSAO -> bilateral blur -> bloom bright/blur chain ->
        /// composite into the drawable (2.4.0). All targets are
        /// half/quarter/eighth resolution except the composite, so
        /// the whole chain costs a fraction of the scene pass on M4;
        /// SSAO additionally drops out first under frame pressure
        /// (postAOEnabled, toggled in draw()).
        private func encodePostPasses(
            commandBuffer: MTLCommandBuffer,
            drawableDescriptor: MTLRenderPassDescriptor,
            fovY: Float, aspect: Float, nearPlane: Float,
            farPlane: Float)
        {
            guard let sceneColorMS, let sceneDepthMS,
                  aoTextures.count == 2,
                  bloomQuarterTextures.count == 2,
                  bloomEighthTextures.count == 2,
                  let ssaoPipeline, let aoBlurPipeline,
                  let brightPipeline, let bloomBlurPipeline,
                  let copyPipeline, let compositePipeline,
                  let postSamplerState, let shadowDepthState
            else { return }
            let fullW = Float(postTextureWidth)
            let fullH = Float(postTextureHeight)
            let night = input.isNight
            var uniforms = PostUniforms(
                // radius 0.55 m, bias, intensity, near
                ssao: SIMD4<Float>(0.55, 0.025, 0.60, nearPlane),
                proj: SIMD4<Float>(farPlane, tan(fovY * 0.5),
                                   aspect, elapsed),
                // Bloom threshold (2.5.0 neon): emissive signs
                // now exceed 1.0 in HDR at night, so the night
                // threshold rises 0.72 -> 0.82 and only signs,
                // lamps and specular peaks bloom instead of the
                // whole lit street; strength up, knee tighter.
                // Day values unchanged.
                blur: SIMD4<Float>(1, 0, 1, night ? 0.82 : 0.95),
                // ao strength, bloom strength, night, knee
                comp: SIMD4<Float>(
                    postAOEnabled ? 0.55 : 0,
                    night ? 0.95 : 0.4, night ? 1 : 0,
                    night ? 0.30 : 0.35),
                size: SIMD4<Float>(fullW, fullH, fullW / 2,
                                   fullH / 2))

            func pass(
                pipeline: MTLRenderPipelineState,
                target: MTLTexture, uniforms: PostUniforms,
                configure: (MTLRenderCommandEncoder) -> Void)
            {
                var uniforms = uniforms
                let descriptor = MTLRenderPassDescriptor()
                descriptor.colorAttachments[0].texture = target
                descriptor.colorAttachments[0].loadAction = .dontCare
                descriptor.colorAttachments[0].storeAction = .store
                guard let encoder = commandBuffer
                    .makeRenderCommandEncoder(
                        descriptor: descriptor)
                else { return }
                encoder.setRenderPipelineState(pipeline)
                encoder.setFragmentBytes(
                    &uniforms,
                    length: MemoryLayout<PostUniforms>.stride,
                    index: 1)
                configure(encoder)
                encoder.drawPrimitives(
                    type: .triangle, vertexStart: 0, vertexCount: 3)
                encoder.endEncoding()
            }

            if postAOEnabled {
                uniforms.size = SIMD4<Float>(
                    fullW, fullH, fullW / 2, fullH / 2)
                pass(pipeline: ssaoPipeline,
                     target: aoTextures[0], uniforms: uniforms) { encoder in
                    encoder.setFragmentTexture(
                        sceneDepthMS, index: 0)
                }
                // Bilateral blur, horizontal then vertical.
                uniforms.blur = SIMD4<Float>(
                    1, 0, 1, uniforms.blur.w)
                pass(pipeline: aoBlurPipeline,
                     target: aoTextures[1], uniforms: uniforms) { encoder in
                    encoder.setFragmentTexture(
                        aoTextures[0], index: 0)
                    encoder.setFragmentTexture(
                        sceneDepthMS, index: 1)
                }
                uniforms.blur = SIMD4<Float>(
                    0, 1, 1, uniforms.blur.w)
                pass(pipeline: aoBlurPipeline,
                     target: aoTextures[0], uniforms: uniforms) { encoder in
                    encoder.setFragmentTexture(
                        aoTextures[1], index: 0)
                    encoder.setFragmentTexture(
                        sceneDepthMS, index: 1)
                }
            }

            // Bloom: bright at quarter res, gaussian ping-pong,
            // downsample to eighth, blur again for the wide neon
            // halo. Threshold/knee ride in blur.w/comp.w.
            uniforms.size = SIMD4<Float>(
                fullW, fullH, fullW / 4, fullH / 4)
            pass(pipeline: brightPipeline,
                 target: bloomQuarterTextures[0], uniforms: uniforms) { encoder in
                encoder.setFragmentTexture(sceneColorMS, index: 0)
            }
            uniforms.blur = SIMD4<Float>(1, 0, 1.2, uniforms.blur.w)
            pass(pipeline: bloomBlurPipeline,
                 target: bloomQuarterTextures[1], uniforms: uniforms) { encoder in
                encoder.setFragmentTexture(
                    bloomQuarterTextures[0], index: 0)
            }
            uniforms.blur = SIMD4<Float>(0, 1, 1.2, uniforms.blur.w)
            pass(pipeline: bloomBlurPipeline,
                 target: bloomQuarterTextures[0], uniforms: uniforms) { encoder in
                encoder.setFragmentTexture(
                    bloomQuarterTextures[1], index: 0)
            }
            uniforms.size = SIMD4<Float>(
                fullW, fullH, fullW / 8, fullH / 8)
            pass(pipeline: copyPipeline,
                 target: bloomEighthTextures[0], uniforms: uniforms) { encoder in
                encoder.setFragmentTexture(
                    bloomQuarterTextures[0], index: 0)
            }
            uniforms.blur = SIMD4<Float>(1, 0, 1.6, uniforms.blur.w)
            pass(pipeline: bloomBlurPipeline,
                 target: bloomEighthTextures[1], uniforms: uniforms) { encoder in
                encoder.setFragmentTexture(
                    bloomEighthTextures[0], index: 0)
            }
            uniforms.blur = SIMD4<Float>(0, 1, 1.6, uniforms.blur.w)
            pass(pipeline: bloomBlurPipeline,
                 target: bloomEighthTextures[0], uniforms: uniforms) { encoder in
                encoder.setFragmentTexture(
                    bloomEighthTextures[1], index: 0)
            }

            // Composite into the drawable (MSAA resolve + AO +
            // bloom). Depth attachment is present in the view
            // descriptor but unused: always-pass, no write.
            uniforms.size = SIMD4<Float>(fullW, fullH, fullW, fullH)
            drawableDescriptor.colorAttachments[0].loadAction =
                .dontCare
            drawableDescriptor.depthAttachment.loadAction = .dontCare
            drawableDescriptor.depthAttachment.storeAction =
                .dontCare
            guard let encoder = commandBuffer
                .makeRenderCommandEncoder(
                    descriptor: drawableDescriptor)
            else { return }
            encoder.setRenderPipelineState(compositePipeline)
            encoder.setDepthStencilState(shadowDepthState)
            encoder.setFragmentBytes(
                &uniforms,
                length: MemoryLayout<PostUniforms>.stride, index: 1)
            encoder.setFragmentTexture(sceneColorMS, index: 0)
            encoder.setFragmentTexture(aoTextures[0], index: 1)
            encoder.setFragmentTexture(
                bloomQuarterTextures[0], index: 2)
            encoder.setFragmentTexture(
                bloomEighthTextures[0], index: 3)
            encoder.setFragmentSamplerState(
                postSamplerState, index: 0)
            encoder.drawPrimitives(
                type: .triangle, vertexStart: 0, vertexCount: 3)
            encoder.endEncoding()
        }

        func mtkView(_ view: MTKView, drawableSizeWillChange size: CGSize) {}

        func draw(in view: MTKView) {
            guard let queue, let pipeline, let depthState,
                  !vertexBuffers.isEmpty,
                  let descriptor = view.currentRenderPassDescriptor,
                  let drawable = view.currentDrawable
            else { return }
            // A timed-out wait means all 3 vertex buffers are
            // still in flight; overwriting one corrupts the
            // frame on screen (streaks). Skip this frame.
            guard semaphore.wait(timeout: .now() + 0.1) ==
                    .success else { return }
            let now = CACurrentMediaTime()
            let rawDt = lastTime == 0 ? 1.0 / 60.0
                : min(max(now - lastTime, 0.001), 1.0)
            let dt = Float(min(rawDt, 0.05))
            let firstFrame = lastTime == 0
            lastTime = now
            if !input.isPaused && !input.isOverlayPaused {
                update(dt: dt)
            }
            // Frozen pause frame does not need 60 Hz rendering
            // (battery/heat); pause frames are excluded from
            // the stats/governor below.
            let wantedRate = input.isPaused ? 10 : 60
            if view.preferredFramesPerSecond != wantedRate {
                view.preferredFramesPerSecond = wantedRate
            }

            totalFrameCount += 1
            textureFrameCounter += 1
            // Stats/governor only measure gameplay frames:
            // the 10 Hz pause rendering (or a menu overlay)
            // must not read as 10 FPS and degrade SSAO/scale
            // for the resume, nor pollute the frame-time ring.
            let statsActive = !input.isPaused &&
                !input.isOverlayPaused
            if statsActive {
                frameCount += 1
                if !firstFrame {
                    frameTimeRing.append(rawDt)
                    if frameTimeRing.count > 240 {
                        frameTimeRing.removeFirst(
                            frameTimeRing.count - 240)
                    }
                }
                // Governor sees the real frame time, not the
                // gameplay-clamped dt (a 100 ms frame used to
                // report as 50 ms / 20 FPS floor).
                fpsAccumulator += rawDt
            }
            if statsActive && frameCount >= 30 {
                let fps = Double(frameCount) / max(fpsAccumulator, 0.001)
                frameCount = 0
                fpsAccumulator = 0
                // Perf governor (2.5 Teil C): 60 FPS budget.
                // Tier 1 drop SSAO (half-res 12-tap + blur) to
                // protect resolution; tier 2 scale down to 0.65;
                // recovery restores scale first, SSAO only after
                // two consecutive >59 FPS windows (no oscillation
                // around the old 58 threshold / 75% scale).
                if fps < 52 && postAOEnabled {
                    postAOEnabled = false
                    aoRecoveryWindows = 0
                } else if fps < 55 && currentScale > 0.65 {
                    currentScale = max(0.65, currentScale -
                        (fps < 45 ? 0.10 : 0.05))
                    view.contentScaleFactor =
                        UIScreen.main.scale * currentScale
                    aoRecoveryWindows = 0
                } else if fps > 59 {
                    if currentScale < 1 {
                        currentScale = min(1, currentScale + 0.05)
                        view.contentScaleFactor =
                            UIScreen.main.scale * currentScale
                    } else if !postAOEnabled {
                        aoRecoveryWindows += 1
                        if aoRecoveryWindows >= 2 {
                            postAOEnabled = true
                            aoRecoveryWindows = 0
                        }
                    }
                } else {
                    aoRecoveryWindows = 0
                }
                shadowHalfRate = fps < 57
                let scale = currentScale
                let ring = frameTimeRing
                let averageMs = ring.isEmpty ? 0
                    : ring.reduce(0, +) / Double(ring.count) * 1000
                let worstMs = (ring.max() ?? 0) * 1000
                let slowCount = max(1, ring.count / 100)
                let slowAverage = ring.sorted(by: >)
                    .prefix(slowCount)
                    .reduce(0, +) / Double(slowCount)
                let onePercentLow = slowAverage > 0
                    ? 1 / slowAverage : 0
                DispatchQueue.main.async { [input] in
                    input.framesPerSecond = fps
                    input.renderScale = Double(scale)
                    input.frameTimeMilliseconds = averageMs
                    input.worstFrameTimeMilliseconds = worstMs
                    input.onePercentLowFramesPerSecond =
                        onePercentLow
                }
            }

            let batches = buildBatches()
            let buffer = vertexBuffers[bufferIndex % vertexBuffers.count]
            bufferIndex += 1
            var offset = 0
            var draws: [(texture: Int, start: Int, count: Int)] = []
            let destination = buffer.contents()
            for (texture, vertices) in batches.sorted(by: { $0.key < $1.key }) {
                let byteCount = vertices.count * MemoryLayout<Vertex>.stride
                guard offset + byteCount <= buffer.length else { break }
                vertices.withUnsafeBytes { source in
                    if let base = source.baseAddress {
                        memcpy(destination.advanced(by: offset), base, byteCount)
                    }
                }
                draws.append((texture, offset / MemoryLayout<Vertex>.stride, vertices.count))
                offset += byteCount
            }

            let aspect = Float(max(view.drawableSize.width, 1) /
                               max(view.drawableSize.height, 1))
            // Speed FOV kick (2.4.0): widens up to +0.13 rad at
            // full speed while driving, eases back on foot.
            vehicleFovKickSmooth +=
                ((driving ? vehicleFovKick : 0) -
                 vehicleFovKickSmooth) * min(1, dt * 2.2)
            let fovY: Float = 0.98 + vehicleFovKickSmooth * 0.13
            let nearPlane: Float = 0.3
            let farPlane: Float = sceneActive ? 750 : 160
            let projection = perspective(
                fovY: fovY, aspect: aspect, near: nearPlane,
                far: farPlane)
            // Shoulder-offset target like the original: Wei sits
            // slightly left of centre, camera behind/right.
            let yaw = cameraYawSmooth + input.cameraLookYaw
            // Full pitch range without dead zone: base pitch
            // (0.16-0.24) + look pitch (-0.55...+0.85).
            let pitch = min(1.09, max(-0.42,
                cameraPitchSmooth + input.cameraLookPitch))
            let right = SIMD3<Float>(cos(yaw), 0, -sin(yaw))
            let target = cameraTargetSmooth + right * 0.45
            let orbitDirection = SIMD3<Float>(
                sin(yaw) * cos(pitch),
                sin(pitch),
                cos(yaw) * cos(pitch))
            // Wall pull-in (2.3.0): orbiting 360 degrees in the
            // market used to put the camera inside stalls and
            // storefronts. Sample the orbit ray against the real
            // collision AABBs (spatial hash, ~22 samples/frame);
            // snap in before a wall, ease back out. Boxes that
            // already contain the target are ignored so Wei
            // standing close to a prop cannot collapse the camera.
            var allowedDistance = cameraDistanceSmooth
            if sceneActive && (!collisionBoxes.isEmpty ||
                    !groundBoxes.isEmpty) {
                let steps = max(1, Int(cameraDistanceSmooth / 0.35))
                for step in 1...steps {
                    let distance = min(cameraDistanceSmooth,
                                       Float(step) * 0.35)
                    let point = target + orbitDirection * distance
                    var blocked = false
                    // Collision boxes plus geo/ground boxes:
                    // merged building shells live in the
                    // latter, so the camera used to orbit
                    // straight through buildings.
                    func boxBlocks(_ box: CollisionBox) -> Bool {
                        guard point.x >= box.min.x - 0.25,
                              point.x <= box.max.x + 0.25,
                              point.z >= box.min.y - 0.25,
                              point.z <= box.max.y + 0.25,
                              point.y > box.bottom,
                              point.y < box.top else {
                            return false
                        }
                        let targetInside =
                            target.x >= box.min.x &&
                            target.x <= box.max.x &&
                            target.z >= box.min.y &&
                            target.z <= box.max.y &&
                            target.y > box.bottom &&
                            target.y < box.top
                        return !targetInside
                    }
                    let cellKey = gridKey(point.x, point.z)
                    for index in boxGrid[cellKey] ?? []
                    where boxBlocks(collisionBoxes[index]) {
                        blocked = true
                        break
                    }
                    if !blocked {
                        for index in groundGrid[cellKey] ?? []
                        where boxBlocks(groundBoxes[index]) {
                            blocked = true
                            break
                        }
                    }
                    if !blocked {
                        for index in overflowBoxes
                        where boxBlocks(collisionBoxes[index]) {
                            blocked = true
                            break
                        }
                    }
                    if !blocked {
                        for index in overflowGroundBoxes
                        where boxBlocks(groundBoxes[index]) {
                            blocked = true
                            break
                        }
                    }
                    if blocked {
                        allowedDistance = max(0.7, distance - 0.45)
                        break
                    }
                }
            }
            cameraCollisionDistance =
                allowedDistance < cameraCollisionDistance
                ? allowedDistance
                : min(allowedDistance,
                      cameraCollisionDistance + dt * 3)
            var eye = target +
                orbitDirection * cameraCollisionDistance
            // Looking up at the towers must not sink the camera
            // under the street (min pitch put the eye 0.08 m
            // below ground at full distance).
            eye.y = max(eye.y, cameraTargetSmooth.y - 1.2)
            // Collision shake (2.4.0): brief, decays in the C++
            // vehicle step; zero on foot.
            if vehicleImpactShake > 0.01 {
                eye.x += sin(elapsed * 67) *
                    vehicleImpactShake * 0.05
                eye.y += cos(elapsed * 83) *
                    vehicleImpactShake * 0.04
            }
            let cameraOffset = eye - target
            let viewMatrix = lookAt(
                eye: eye, center: target,
                up: SIMD3<Float>(0, 1, 0))
            view.clearColor = input.isNight
                ? MTLClearColor(red: 0.02, green: 0.05, blue: 0.07, alpha: 1)
                : MTLClearColor(red: 0.55, green: 0.68, blue: 0.78, alpha: 1)
            // Directional light (sun by day, moon at night) and
            // its shadow camera: 110 m ortho box centred on Wei,
            // snapped to shadow texels so edges do not shimmer
            // while walking. Buildings, Wei, NPCs and cars all
            // cast; the fragment shader PCF-samples the result.
            let lightDirection = simd_normalize(input.isNight
                ? SIMD3<Float>(0.3, 0.9, -0.2)
                : SIMD3<Float>(-0.4, 0.85, 0.35))
            let shadowRadius: Float = 55
            let lightForward = -lightDirection
            let lightRight = simd_normalize(simd_cross(
                lightForward, SIMD3<Float>(0, 1, 0)))
            let lightUp = simd_cross(lightRight, lightForward)
            let shadowTexelWorld = 2 * shadowRadius / 2048
            let centerLight = SIMD3<Float>(
                simd_dot(lightRight, player),
                simd_dot(lightUp, player),
                simd_dot(lightDirection, player))
            let snappedLight = SIMD3<Float>(
                (centerLight.x / shadowTexelWorld).rounded() *
                    shadowTexelWorld,
                (centerLight.y / shadowTexelWorld).rounded() *
                    shadowTexelWorld,
                centerLight.z)
            let snappedCenter = lightRight * snappedLight.x +
                lightUp * snappedLight.y +
                lightDirection * snappedLight.z
            let lightView = lookAt(
                eye: snappedCenter + lightDirection * 90,
                center: snappedCenter, up: SIMD3<Float>(0, 1, 0))
            let shadowMVP = ortho(
                left: -shadowRadius, right: shadowRadius,
                bottom: -shadowRadius, top: shadowRadius,
                near: 5, far: 185) * lightView
            let renderShadow = !shadowHalfRate ||
                totalFrameCount % 2 == 0 || lastShadowMVP == nil
            var uniforms = Uniforms(
                mvp: projection * viewMatrix,
                lightDirection: lightDirection,
                night: input.isNight ? 1 : 0,
                cameraPosition: target + cameraOffset,
                // 0.0032 fogged 49% at 210 m / 66% at 340 m and
                // washed the streamed city grey-blue (2.2 test);
                // the original keeps facades readable across the
                // whole 340 m ring, fog only softens the skyline.
                fogDensity: input.isNight ? 0.0013 : 0.0012,
                viewport: SIMD2<Float>(Float(view.drawableSize.width),
                                       Float(view.drawableSize.height)),
                time: elapsed, normalStrength: 0.9,
                shadowMVP: renderShadow ? shadowMVP
                    : (lastShadowMVP ?? shadowMVP),
                shadowParams: SIMD4<Float>(
                    input.isNight ? 0.40 : 0.85,
                    1.0 / 2048, 0.035, 0.0004))

            guard let commandBuffer = queue.makeCommandBuffer()
            else {
                semaphore.signal()
                return
            }
            // Shadow depth pass: dynamic batches (Wei/NPCs/cars/
            // props) and the static city cast into the shadow map.
            // Contact discs (texture -1) never cast.
            if renderShadow, let shadowMapPipeline,
               let shadowMapTexture {
                lastShadowMVP = shadowMVP
                let shadowPass = MTLRenderPassDescriptor()
                shadowPass.depthAttachment.texture = shadowMapTexture
                shadowPass.depthAttachment.loadAction = .clear
                shadowPass.depthAttachment.clearDepth = 1
                shadowPass.depthAttachment.storeAction = .store
                if let shadowEncoder = commandBuffer
                    .makeRenderCommandEncoder(descriptor: shadowPass) {
                    shadowEncoder.setRenderPipelineState(
                        shadowMapPipeline)
                    shadowEncoder.setDepthStencilState(depthState)
                    shadowEncoder.setVertexBuffer(
                        buffer, offset: 0, index: 0)
                    shadowEncoder.setVertexBytes(
                        &uniforms,
                        length: MemoryLayout<Uniforms>.stride,
                        index: 1)
                    shadowEncoder.setFragmentBytes(
                        &uniforms,
                        length: MemoryLayout<Uniforms>.stride,
                        index: 1)
                    for draw in draws where draw.texture >= 0 {
                        let texture = metalTextures[min(
                            draw.texture, metalTextures.count - 1)]
                        shadowEncoder.setFragmentTexture(
                            texture, index: 0)
                        shadowEncoder.drawPrimitives(
                            type: .triangle,
                            vertexStart: draw.start,
                            vertexCount: draw.count)
                    }
                    if sceneActive, let instanceBuffer,
                       let instancedShadowPipeline,
                       !instanceDraws.isEmpty {
                        shadowEncoder.setRenderPipelineState(
                            instancedShadowPipeline)
                        shadowEncoder.setVertexBuffer(
                            instanceBuffer, offset: 0, index: 2)
                        for draw in instanceDraws {
                            // Shadow box is 110 m around Wei;
                            // farther ranges cannot cast into it.
                            let ranges = draw.ranges.filter {
                                $0.minDistance < 110
                            }
                            guard !ranges.isEmpty else { continue }
                            let texture = metalTextures[min(
                                max(draw.texture, 0),
                                metalTextures.count - 1)]
                            shadowEncoder.setFragmentTexture(
                                texture, index: 0)
                            shadowEncoder.setVertexBuffer(
                                draw.mesh.vertexBuffer,
                                offset: 0, index: 0)
                            for range in ranges {
                                shadowEncoder
                                    .drawIndexedPrimitives(
                                        type: .triangle,
                                        indexCount: draw.mesh
                                            .indexCount,
                                        indexType: .uint32,
                                        indexBuffer: draw.mesh
                                            .indexBuffer,
                                        indexBufferOffset: 0,
                                        instanceCount: range.count,
                                        baseVertex: 0,
                                        baseInstance: range.start)
                            }
                        }
                    }
                    shadowEncoder.endEncoding()
                }
            }
            // Post-processing (2.4.0): render the scene into the
            // MSAA HDR target when the post chain is available,
            // otherwise straight into the drawable as before.
            let usePost = postPipelinesReady &&
                ensurePostTextures(
                    width: Int(view.drawableSize.width),
                    height: Int(view.drawableSize.height))
            let sceneDescriptor: MTLRenderPassDescriptor
            if usePost, let sceneColorMS, let sceneDepthMS {
                let postDescriptor = MTLRenderPassDescriptor()
                postDescriptor.colorAttachments[0].texture =
                    sceneColorMS
                postDescriptor.colorAttachments[0].loadAction = .clear
                postDescriptor.colorAttachments[0].clearColor =
                    input.isNight
                    ? MTLClearColor(red: 0.02, green: 0.05,
                                    blue: 0.07, alpha: 1)
                    : MTLClearColor(red: 0.55, green: 0.68,
                                    blue: 0.78, alpha: 1)
                postDescriptor.colorAttachments[0].storeAction = .store
                postDescriptor.depthAttachment.texture = sceneDepthMS
                postDescriptor.depthAttachment.loadAction = .clear
                postDescriptor.depthAttachment.clearDepth = 1
                postDescriptor.depthAttachment.storeAction = .store
                sceneDescriptor = postDescriptor
            } else {
                sceneDescriptor = descriptor
            }
            let scenePipeline = usePost
                ? (pipelineHDR ?? pipeline) : pipeline
            let sceneInstancedPipeline = usePost
                ? instancedPipelineHDR : instancedPipeline
            let sceneContactPipeline = usePost
                ? contactShadowPipelineHDR : shadowPipeline
            guard let encoder = commandBuffer
                .makeRenderCommandEncoder(
                    descriptor: sceneDescriptor)
            else {
                semaphore.signal()
                return
            }
            encoder.setRenderPipelineState(scenePipeline)
            encoder.setDepthStencilState(depthState)
            encoder.setVertexBuffer(buffer, offset: 0, index: 0)
            encoder.setVertexBytes(&uniforms, length: MemoryLayout<Uniforms>.stride, index: 1)
            encoder.setFragmentBytes(&uniforms, length: MemoryLayout<Uniforms>.stride, index: 1)
            if let shadowMapTexture {
                encoder.setFragmentTexture(shadowMapTexture, index: 2)
            }
            if let shadowSamplerState {
                encoder.setFragmentSamplerState(
                    shadowSamplerState, index: 0)
            }
            for draw in draws where draw.texture >= 0 {
                touchTextureSlot(draw.texture)
                touchTextureSlot(
                    normalSlot(forDiffuseSlot: draw.texture))
                let texture = metalTextures[min(draw.texture, metalTextures.count - 1)]
                encoder.setFragmentTexture(texture, index: 0)
                encoder.setFragmentTexture(
                    normalTexture(forDiffuseSlot: draw.texture),
                    index: 1)
                encoder.drawPrimitives(
                    type: .triangle, vertexStart: draw.start,
                    vertexCount: draw.count)
            }
            if sceneActive, let instanceBuffer,
               let instancedPipeline = sceneInstancedPipeline,
               !instanceDraws.isEmpty {
                // Sector frustum culling: octants around Wei,
                // near ring always drawn. Camera forward in
                // render xz is -(sin yaw, cos yaw).
                let forwardAngle = atan2(-cos(yaw), -sin(yaw))
                // Horizontal half-FOV from the actual
                // projection, plus the sector half-width and
                // the widest instance's angular radius in the
                // range. The fixed 72-degree centre test
                // culled wide geo/buildings at screen edges
                // and was wrong in portrait.
                let halfFov = atan(tan(fovY * 0.5) * aspect)
                func sectorVisible(_ range: InstanceRange)
                    -> Bool {
                    if range.sector < 0 { return true }
                    var diff = Float(range.sector) * Float.pi / 4 -
                        forwardAngle
                    while diff > Float.pi { diff -= 2 * Float.pi }
                    while diff < -Float.pi { diff += 2 * Float.pi }
                    return abs(diff) < halfFov + Float.pi / 8 +
                        range.angularSlack
                }
                encoder.setRenderPipelineState(instancedPipeline)
                encoder.setVertexBuffer(
                    instanceBuffer, offset: 0, index: 2)
                for draw in instanceDraws {
                    let ranges = draw.ranges.filter {
                        sectorVisible($0)
                    }
                    guard !ranges.isEmpty else { continue }
                    touchTextureSlot(draw.texture)
                    touchTextureSlot(
                        normalSlot(forDiffuseSlot: draw.texture))
                    let texture = metalTextures[
                        min(max(draw.texture, 0),
                            metalTextures.count - 1)]
                    encoder.setFragmentTexture(texture, index: 0)
                    encoder.setFragmentTexture(
                        normalTexture(forDiffuseSlot: draw.texture),
                        index: 1)
                    encoder.setVertexBuffer(
                        draw.mesh.vertexBuffer, offset: 0, index: 0)
                    for range in ranges {
                        encoder.drawIndexedPrimitives(
                            type: .triangle,
                            indexCount: draw.mesh.indexCount,
                            indexType: .uint32,
                            indexBuffer: draw.mesh.indexBuffer,
                            indexBufferOffset: 0,
                            instanceCount: range.count,
                            baseVertex: 0,
                            baseInstance: range.start)
                    }
                }
                encoder.setRenderPipelineState(scenePipeline)
            }
            // Soft shadows last: blended, depth-tested, no write.
            if let shadowPipeline = sceneContactPipeline,
               let shadowDepthState,
               let shadow = draws.first(where: { $0.texture == -1 }) {
                encoder.setRenderPipelineState(shadowPipeline)
                encoder.setDepthStencilState(shadowDepthState)
                encoder.setVertexBuffer(buffer, offset: 0, index: 0)
                encoder.setFragmentTexture(metalTextures[0], index: 0)
                encoder.setFragmentTexture(
                    flatNormalTexture ?? metalTextures[0], index: 1)
                encoder.drawPrimitives(
                    type: .triangle, vertexStart: shadow.start,
                    vertexCount: shadow.count)
            }
            encoder.endEncoding()
            if usePost {
                encodePostPasses(
                    commandBuffer: commandBuffer,
                    drawableDescriptor: descriptor, fovY: fovY,
                    aspect: aspect, nearPlane: nearPlane,
                    farPlane: farPlane)
            }
            commandBuffer.present(drawable)
            let semaphore = self.semaphore
            commandBuffer.addCompletedHandler { _ in semaphore.signal() }
            commandBuffer.commit()
        }

        // Layout must mirror the MSL PostUniforms struct exactly.
        private struct PostUniforms {
            var ssao: SIMD4<Float>
            var proj: SIMD4<Float>
            var blur: SIMD4<Float>
            var comp: SIMD4<Float>
            var size: SIMD4<Float>
        }

        // Layout must mirror the MSL Uniforms struct exactly.
        private struct Uniforms {
            var mvp: simd_float4x4
            var lightDirection: SIMD3<Float>
            var night: Float
            var cameraPosition: SIMD3<Float>
            var fogDensity: Float
            var viewport: SIMD2<Float>
            var time: Float
            var normalStrength: Float
            var shadowMVP: simd_float4x4
            var shadowParams: SIMD4<Float>
        }

        /// Metal-convention orthographic projection (clip z 0...1)
        /// for the directional shadow camera.
        private func ortho(
            left: Float, right: Float, bottom: Float, top: Float,
            near: Float, far: Float) -> simd_float4x4
        {
            simd_float4x4(columns: (
                SIMD4<Float>(2 / (right - left), 0, 0, 0),
                SIMD4<Float>(0, 2 / (top - bottom), 0, 0),
                SIMD4<Float>(0, 0, -1 / (far - near), 0),
                SIMD4<Float>(-(right + left) / (right - left),
                             -(top + bottom) / (top - bottom),
                             -near / (far - near), 1)))
        }

        private func perspective(
            fovY: Float, aspect: Float, near: Float, far: Float) -> simd_float4x4
        {
            let yScale = 1 / tan(fovY * 0.5)
            let xScale = yScale / aspect
            // Metal clip space is z in [0, 1], not OpenGL
            // [-1, 1]: the old matrix clipped everything
            // closer than ~2*near (camera near walls / Wei's
            // head) and wasted half the depth range.
            let zScale = far / (near - far)
            return simd_float4x4(columns: (
                SIMD4<Float>(xScale, 0, 0, 0),
                SIMD4<Float>(0, yScale, 0, 0),
                SIMD4<Float>(0, 0, zScale, -1),
                SIMD4<Float>(0, 0, near * zScale, 0)))
        }

        private func lookAt(
            eye: SIMD3<Float>, center: SIMD3<Float>,
            up: SIMD3<Float>) -> simd_float4x4
        {
            let forward = simd_normalize(center - eye)
            let right = simd_normalize(simd_cross(forward, up))
            let trueUp = simd_cross(right, forward)
            return simd_float4x4(columns: (
                SIMD4<Float>(right.x, trueUp.x, -forward.x, 0),
                SIMD4<Float>(right.y, trueUp.y, -forward.y, 0),
                SIMD4<Float>(right.z, trueUp.z, -forward.z, 0),
                SIMD4<Float>(-simd_dot(right, eye),
                             -simd_dot(trueUp, eye),
                             simd_dot(forward, eye), 1)))
        }
    }
}
