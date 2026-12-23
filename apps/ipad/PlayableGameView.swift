import GameController
import Metal
import MetalKit
import SwiftUI
import simd

/// Shared touch/controller input and HUD state for the playable test zone.
final class PlayableInputModel: ObservableObject {
    @Published var joystick = CGVector.zero
    @Published var isRunning = false
    @Published var jumpPressed = false
    @Published var interactPressed = false
    @Published var punchPressed = false
    @Published var isNight = true
    @Published var npcPositions: [SIMD3<Float>] = []
    @Published var carPosition = SIMD3<Float>(-2.5, 0, -30)
    @Published var targetPosition = SIMD3<Float>(8, 0, -18)
    @Published var hitFlash = false
    @Published var cameraYaw: Float = 0.12
    @Published var cameraPitch: Float = 0.30
    @Published var cameraDistance: Float = 7.4
    @Published var framesPerSecond: Double = 0
    @Published var renderScale: Double = 1
    @Published var playerPosition = SIMD3<Float>(0, 0, 12)
    @Published var infoText = "Hong Kong night street. Interact near the door, shrine or market stalls."
    @Published var nearbyText = ""
}

/// Playable third-person test zone rendered with native Metal. Buildings,
/// ground, signs and props use real textures extracted from the user's
/// Sleeping Dogs archives when available; the player is a clearly
/// stylized capsule figure, not an original model.
struct PlayableGameView: UIViewRepresentable {
    let textures: [RealTexturePreview]
    var meshes: [RealMesh] = []
    let input: PlayableInputModel

    func makeCoordinator() -> Coordinator { Coordinator(input: input) }

    func makeUIView(context: Context) -> MTKView {
        let view = MTKView()
        view.device = context.coordinator.device
        view.delegate = context.coordinator
        view.colorPixelFormat = .bgra8Unorm
        view.depthStencilPixelFormat = .depth32Float
        view.clearColor = MTLClearColor(red: 0.03, green: 0.05, blue: 0.12, alpha: 1)
        view.preferredFramesPerSecond = 60
        view.sampleCount = 4 // MSAA anti-aliasing
        view.isPaused = false
        view.enableSetNeedsDisplay = false
        context.coordinator.setTextures(textures)
        context.coordinator.setMeshes(meshes)
        return view
    }

    func updateUIView(_ uiView: MTKView, context: Context) {
        context.coordinator.setTextures(textures)
        context.coordinator.setMeshes(meshes)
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
        private var proceduralIndices: [String: Int] = [:]
        private var textureKey = ""
        private var realMeshes: [RealMesh] = []
        private var meshKey = ""
        private var elapsed: Float = 0
        private var punchTime: Float = -10
        private var wasPunchPressed = false
        private var npcKnockback: [Float] = [0, 0, 0, 0]
        private var carZ: Float = -34
        private var vertexBuffers: [MTLBuffer] = []
        private var bufferIndex = 0
        private let semaphore = DispatchSemaphore(value: 3)
        private var lastTime: CFTimeInterval = 0
        private var frameCount = 0
        private var fpsAccumulator: Double = 0
        private var currentScale: CGFloat = 1

        // Player state.
        private var player = SIMD3<Float>(0, 0, 8)
        private var velocityY: Float = 0
        private var facing: Float = Float.pi
        private var grounded = true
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
                float2 viewport; float time; float pad;
            };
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
            fragment float4 gameFragment(VertexOut in [[stage_in]],
                                         constant Uniforms& uniforms [[buffer(1)]],
                                         texture2d<float> image [[texture(0)]]) {
                constexpr sampler linearSampler(
                    mag_filter::linear, min_filter::linear,
                    mip_filter::linear, max_anisotropy(8),
                    address::repeat);
                float3 n = normalize(in.normal);
                float diffuse = max(dot(n, normalize(uniforms.lightDirection)), 0.0);
                float4 tex = image.sample(linearSampler, in.uv);
                float ambient = mix(0.46, 0.34, uniforms.night);
                // Soft ambient occlusion near the ground on vertical faces.
                float ao = mix(0.55, 1.0, clamp(in.world.y / 3.5, 0.0, 1.0));
                if (abs(n.y) > 0.7) ao = 1.0;
                float3 rgb = tex.rgb * in.color.rgb *
                    (ambient + 0.9 * diffuse) * ao;
                // Wet-street sheen: grazing view on upward faces.
                float3 viewDir = normalize(uniforms.cameraPosition - in.world);
                float fresnel = pow(1.0 - max(dot(n, viewDir), 0.0), 3.0);
                if (n.y > 0.7 && in.world.y < 0.4) {
                    rgb += float3(0.10, 0.14, 0.22) * fresnel *
                        (0.7 + 0.3 * sin(uniforms.time * 2.0 + in.world.z));
                }
                // Neon glow: colours above 1.0 bloom into the scene.
                float emissive = max(max(in.color.r, in.color.g), in.color.b);
                if (emissive > 1.0) {
                    rgb += tex.rgb * in.color.rgb * (emissive - 1.0) * 0.9;
                }
                float distance = length(in.world - uniforms.cameraPosition);
                float fog = 1.0 - exp(-distance * uniforms.fogDensity);
                float3 fogColor = mix(float3(0.35,0.55,0.75),
                                      float3(0.04,0.06,0.14), uniforms.night);
                rgb = mix(rgb, fogColor, clamp(fog, 0.0, 0.92));
                // Colour grading + vignette.
                float luma = dot(rgb, float3(0.299, 0.587, 0.114));
                rgb = mix(float3(luma), rgb, 1.18);
                rgb = (rgb - 0.5) * 1.06 + 0.5;
                float2 uv = in.position.xy / uniforms.viewport;
                float vignette = 1.0 - 0.38 * pow(length(uv - 0.5) * 1.35, 2.0);
                rgb *= clamp(vignette, 0.55, 1.0);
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
            descriptor.rasterSampleCount = 4
            pipeline = try? device.makeRenderPipelineState(descriptor: descriptor)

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
        }

        func setTextures(_ previews: [RealTexturePreview]) {
            let key = previews.map {
                "\($0.archivePath)#\($0.entryIndex)#\($0.width)x\($0.height)"
            }.joined(separator: "|")
            guard key != textureKey, let device else { return }
            textureKey = key
            var uploaded: [MTLTexture] = []
            var uploadedNames: [String] = []
            var uploadedScores: [Int] = []
            for preview in previews.prefix(48) {
                let descriptor = MTLTextureDescriptor.texture2DDescriptor(
                    pixelFormat: preview.bc7Data != nil ? .bc7_rgbaUnorm : .rgba8Unorm,
                    width: preview.width, height: preview.height,
                    mipmapped: true)
                descriptor.usage = [.shaderRead, .renderTarget]
                descriptor.storageMode = .shared
                guard let texture = device.makeTexture(descriptor: descriptor)
                else { continue }
                if let bc7 = preview.bc7Data {
                    let bytesPerRow = ((preview.width + 3) / 4) * 16
                    bc7.withUnsafeBytes { buffer in
                        guard let base = buffer.baseAddress else { return }
                        texture.replace(
                            region: MTLRegionMake2D(0, 0, preview.width, preview.height),
                            mipmapLevel: 0, withBytes: base,
                            bytesPerRow: bytesPerRow)
                    }
                } else if let rgba = preview.rgbaData {
                    rgba.withUnsafeBytes { buffer in
                        guard let base = buffer.baseAddress else { return }
                        texture.replace(
                            region: MTLRegionMake2D(0, 0, preview.width, preview.height),
                            mipmapLevel: 0, withBytes: base,
                            bytesPerRow: preview.width * 4)
                    }
                } else {
                    continue
                }
                uploaded.append(texture)
                uploadedNames.append(preview.name.uppercased())
                uploadedScores.append(preview.validationScore)
            }
            if uploaded.isEmpty,
               let white = makeSolidTexture(red: 255, green: 255, blue: 255) {
                uploaded = [white]
                uploadedNames = [""]
                uploadedScores = [0]
            }
            // High-quality procedural night-city materials guarantee the
            // start view looks modern even before real textures validate;
            // validated real textures replace them by name below.
            proceduralIndices = [:]
            for kind in ["asphalt", "concrete", "brick", "plaster", "facade",
                         "neonPink", "neonCyan", "shutter", "wood", "tile",
                         "paintRed", "paintDark"] {
                if let texture = makeProceduralTexture(kind: kind) {
                    proceduralIndices[kind] = uploaded.count
                    uploaded.append(texture)
                    uploadedNames.append("PROCEDURAL_" + kind.uppercased())
                    uploadedScores.append(100)
                }
            }
            metalTextures = uploaded
            textureNames = uploadedNames
            textureScores = uploadedScores
            generateMipmaps(for: uploaded)
        }

        private func proceduralIndex(_ kind: String) -> Int {
            proceduralIndices[kind] ?? 0
        }

        /// Only validated real textures (score >= 65) cover the city;
        /// otherwise a procedural material is used - never noise.
        private func namedTexture(_ keywords: [String],
                                  procedural: String) -> Int {
            for keyword in keywords {
                if let index = textureNames.indices.first(where: {
                    textureNames[$0].contains(keyword) &&
                    !textureNames[$0].hasPrefix("PROCEDURAL_") &&
                    $0 < textureScores.count && textureScores[$0] >= 65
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
        private func makeProceduralTexture(kind: String) -> MTLTexture? {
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
                        let crack = (x + y * 3) % 97 == 0 ? -25 : 0
                        setPixel(x, y, 34 + noise + crack, 36 + noise + crack,
                                 42 + noise + crack)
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
                        let stain = hash(x / 32, y / 32) % 36 - 18
                        setPixel(x, y, 172 + noise + stain, 158 + noise + stain,
                                 138 + noise + stain)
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
                    case "neonPink", "neonCyan":
                        let stroke = (x % 36 > 6 && x % 36 < 12) ||
                            (y % 44 > 8 && y % 44 < 14) ||
                            (abs(x - y) % 72 < 6)
                        if stroke {
                            if kind == "neonPink" {
                                setPixel(x, y, 255, 70, 170)
                            } else {
                                setPixel(x, y, 60, 220, 255)
                            }
                        } else {
                            setPixel(x, y, 18, 16, 28)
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
                    case "paintRed":
                        setPixel(x, y, 168 + grain, 28, 30)
                    default: // paintDark
                        setPixel(x, y, 30 + grain, 34 + grain, 44 + grain)
                    }
                }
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
            let key = meshes.map {
                "\($0.archivePath)#\($0.entryIndex)#\($0.vertexCount)#\($0.indices.count)"
            }.joined(separator: "|")
            guard key != meshKey else { return }
            meshKey = key
            realMeshes = meshes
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
            let proceduralCycle = ["brick", "plaster", "concrete", "tile",
                                   "shutter", "wood", "facade"]
            func tex(_ index: Int) -> Int {
                proceduralIndex(proceduralCycle[abs(index) % proceduralCycle.count])
            }
            let roadTex = namedTexture(["ASPHALT","ROAD","STREET"], procedural: "asphalt")
            let pavementTex = namedTexture(["PARKPAVERS","PAVER","SIDEWALK","CONCRETE"], procedural: "concrete")
            let buildingTex = namedTexture(["BRICKWALL","ALLEYGREYWALL","CONCRETEWALL","BUILDING","FACADE"], procedural: "facade")
            let signTex = namedTexture(["SIGN","SHOP","NEON"], procedural: "neonPink")
            let lanternTex = namedTexture(["LANTERNRED","LANTERN"], procedural: "neonPink")
            let shrineTex = namedTexture(["SHRINE"], procedural: "wood")
            let lockboxTex = namedTexture(["LOCKBOX"], procedural: "shutter")
            let bodybagTex = namedTexture(["BODYBAG001_D","BODYBAG"], procedural: "paintDark")
            var boxes: [Box] = []
            // Ground, road and sidewalks.
            boxes.append(Box(center: SIMD3(0, -0.25, 0), size: SIMD3(110, 0.5, 110),
                             texture: pavementTex, color: SIMD4(0.8, 0.82, 0.85, 1),
                             solid: false, uvScale: 22))
            boxes.append(Box(center: SIMD3(0, 0.02, 0), size: SIMD3(10, 0.08, 110),
                             texture: roadTex, color: SIMD4(0.55, 0.55, 0.6, 1),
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
            // Buildings on both sides with gaps/alleys.
            let buildingData: [(Float, Float, Float, Float)] = [
                (-16, -22, 12, 18), (-16, -6, 12, 24), (-16, 12, 12, 15),
                (-16, 26, 12, 20), (16, -18, 12, 21), (16, -2, 12, 14),
                (16, 14, 12, 26), (16, 28, 12, 17),
                (-14, -34, 16, 16), (14, -34, 16, 19),
            ]
            for (index, data) in buildingData.enumerated() {
                boxes.append(Box(
                    center: SIMD3(data.0, data.3 / 2, data.1),
                    size: SIMD3(data.2, data.3, 12),
                    texture: index % 3 == 0 ? buildingTex : tex(index + 1),
                    color: SIMD4(1.25, 1.18, 1.1, 1), uvScale: 4))
            }
            // Cross street and extra blocks for a larger zone.
            boxes.append(Box(center: SIMD3(0, 0.03, -18), size: SIMD3(90, 0.08, 9),
                             texture: roadTex, color: SIMD4(0.6, 0.6, 0.65, 1),
                             solid: false, uvScale: 18))
            for index in 0..<8 {
                let x = Float(index) * 13 - 45
                if abs(x) < 12 { continue }
                boxes.append(Box(center: SIMD3(x, 7, -30),
                                 size: SIMD3(11, 14 + Float(index % 3) * 4, 11),
                                 texture: tex(index + 2),
                                 color: SIMD4(0.95, 0.9, 0.85, 1), uvScale: 3))
                boxes.append(Box(center: SIMD3(x, 6, 38),
                                 size: SIMD3(11, 12 + Float(index % 4) * 3, 11),
                                 texture: tex(index + 4),
                                 color: SIMD4(0.9, 0.88, 0.84, 1), uvScale: 3))
            }
            // Target marker pillar.
            boxes.append(Box(center: SIMD3(8, 3, -18), size: SIMD3(0.5, 6, 0.5),
                             texture: tex(3), color: SIMD4(1.6, 1.2, 0.2, 1),
                             solid: false))
            // Real-model pedestal.
            boxes.append(Box(center: SIMD3(0, 0.25, -14), size: SIMD3(8, 0.5, 8),
                             texture: tex(2), color: SIMD4(0.8, 0.8, 0.85, 1),
                             solid: false, uvScale: 2))
            // Signs, awnings and props.
            for index in 0..<6 {
                let side: Float = index % 2 == 0 ? -9.8 : 9.8
                let z = Float(index) * 9 - 22
                boxes.append(Box(center: SIMD3(side, 3.6, z),
                                 size: SIMD3(0.25, 2.6, 1.1),
                                 texture: signTex,
                                 color: index % 2 == 0
                                    ? SIMD4(2.2, 0.55, 0.8, 1)
                                    : SIMD4(0.45, 1.7, 2.0, 1), solid: false))
                boxes.append(Box(center: SIMD3(side * 0.96, 5.2, z),
                                 size: SIMD3(0.22, 0.9, 4.8),
                                 texture: tex(index + 3),
                                 color: SIMD4(1.9, 1.25, 0.45, 1), solid: false))
                boxes.append(Box(center: SIMD3(side * 0.92, 2.4, z),
                                 size: SIMD3(2.2, 0.18, 5),
                                 texture: tex(index + 4),
                                 color: SIMD4(0.8, 0.25, 0.2, 1), solid: false))
            }
            for index in 0..<10 {
                let x: Float = index % 2 == 0 ? -5.5 : 5.5
                let z = Float(index) * 6 - 26
                boxes.append(Box(center: SIMD3(x, 0.55, z),
                                 size: SIMD3(1.1, 1.1, 1.1),
                                 texture: tex(index + 5),
                                 color: SIMD4(0.85, 0.7, 0.5, 1)))
                boxes.append(Box(center: SIMD3(x, 1.6, z + 0.2),
                                 size: SIMD3(0.9, 0.9, 0.9),
                                 texture: tex(index + 6),
                                 color: SIMD4(0.7, 0.6, 0.45, 1)))
            }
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
            // Texture gallery wall: every loaded real texture, large and
            // unmissable, along the left facade.
            let validatedIndices = textureNames.indices.filter {
                !textureNames[$0].hasPrefix("PROCEDURAL_") &&
                $0 < textureScores.count && textureScores[$0] >= 65
            }
            for index in 0..<16 {
                let column = index % 8
                let row = index / 8
                let texture = index < validatedIndices.count
                    ? validatedIndices[index]
                    : proceduralIndex(index % 2 == 0 ? "neonPink" : "neonCyan")
                boxes.append(Box(
                    center: SIMD3(-9.85, 2.2 + Float(row) * 2.3,
                                  -24 + Float(column) * 3.1),
                    size: SIMD3(0.18, 2.0, 2.7), texture: texture,
                    color: SIMD4(1.5, 1.5, 1.5, 1), solid: false))
            }
            // Night-market stalls with awnings, counters and lanterns.
            for index in 0..<6 {
                let side: Float = index % 2 == 0 ? -7.6 : 7.6
                let z = Float(index) * 11 - 27
                boxes.append(Box(center: SIMD3(side, 0.65, z),
                                 size: SIMD3(2.6, 1.3, 4.6), texture: buildingTex,
                                 color: SIMD4(1.1, 0.95, 0.8, 1)))
                boxes.append(Box(center: SIMD3(side, 2.55, z),
                                 size: SIMD3(3.4, 0.18, 5.4), texture: signTex,
                                 color: index % 2 == 0
                                    ? SIMD4(1.7, 0.35, 0.3, 1)
                                    : SIMD4(0.25, 1.25, 1.5, 1), solid: false))
                for lantern in 0..<3 {
                    boxes.append(Box(
                        center: SIMD3(side, 2.05, z - 1.8 + Float(lantern) * 1.8),
                        size: SIMD3(0.5, 0.65, 0.5), texture: lanternTex,
                        color: SIMD4(2.4, 0.8, 0.55, 1), solid: false))
                }
            }
            // Named original-texture props near the spawn.
            boxes.append(Box(center: SIMD3(6.4, 0.9, 10), size: SIMD3(1.6, 1.8, 0.8),
                             texture: shrineTex, color: SIMD4(1.5, 1.25, 1.0, 1)))
            boxes.append(Box(center: SIMD3(-6.2, 0.45, 12), size: SIMD3(1.1, 0.9, 0.8),
                             texture: lockboxTex, color: SIMD4(1.35, 1.35, 1.35, 1)))
            boxes.append(Box(center: SIMD3(-6.0, 0.32, 6), size: SIMD3(0.9, 0.64, 2.2),
                             texture: bodybagTex, color: SIMD4(1.25, 1.25, 1.25, 1)))
            // Dense facade detail: lit windows, AC units, pipes, signs,
            // awnings - no giant empty walls.
            for sideIndex in 0..<2 {
                let side: Float = sideIndex == 0 ? -9.9 : 9.9
                for floor in 0..<5 {
                    for bay in 0..<9 {
                        let z = Float(bay) * 7.5 - 30
                        let y = 3.2 + Float(floor) * 3.1
                        let lit = (bay * 7 + floor * 3 + sideIndex) % 3 != 0
                        boxes.append(Box(
                            center: SIMD3(side, y, z),
                            size: SIMD3(0.16, 1.7, 1.5),
                            texture: proceduralIndex("facade"),
                            color: lit ? SIMD4(1.9, 1.45, 0.8, 1)
                                       : SIMD4(0.35, 0.5, 0.75, 1),
                            solid: false))
                        if (bay + floor) % 3 == 0 {
                            boxes.append(Box(
                                center: SIMD3(side * 0.97, y - 1.25, z + 1.4),
                                size: SIMD3(0.7, 0.65, 1.0),
                                texture: proceduralIndex("shutter"),
                                color: SIMD4(0.95, 0.98, 1.0, 1),
                                solid: false))
                        }
                    }
                }
                for pipe in 0..<7 {
                    boxes.append(Box(
                        center: SIMD3(side * 0.985, 7,
                                      Float(pipe) * 10 - 30),
                        size: SIMD3(0.22, 14, 0.22),
                        texture: proceduralIndex("shutter"),
                        color: SIMD4(0.55, 0.58, 0.62, 1), solid: false))
                }
                // Vertical neon signs with wet-road reflection streaks.
                for sign in 0..<6 {
                    let z = Float(sign) * 11 - 27
                    let pink = (sign + sideIndex) % 2 == 0
                    boxes.append(Box(
                        center: SIMD3(side * 0.94, 5.6, z),
                        size: SIMD3(0.3, 4.6, 1.2),
                        texture: proceduralIndex(pink ? "neonPink" : "neonCyan"),
                        color: pink ? SIMD4(2.4, 0.7, 1.4, 1)
                                    : SIMD4(0.6, 2.0, 2.4, 1),
                        solid: false))
                    boxes.append(Box(
                        center: SIMD3(side * 0.55, 0.1, z),
                        size: SIMD3(2.6, 0.03, 1.1),
                        texture: proceduralIndex(pink ? "neonPink" : "neonCyan"),
                        color: pink ? SIMD4(1.15, 0.35, 0.7, 1)
                                    : SIMD4(0.3, 0.95, 1.15, 1),
                        solid: false))
                    boxes.append(Box(
                        center: SIMD3(side * 0.92, 2.7, z + 2.8),
                        size: SIMD3(2.4, 0.16, 4.6),
                        texture: proceduralIndex("tile"),
                        color: pink ? SIMD4(1.25, 0.3, 0.32, 1)
                                    : SIMD4(0.25, 0.9, 1.0, 1),
                        solid: false))
                }
            }
            // Bins, crates, scooter and parked props.
            for index in 0..<12 {
                let side: Float = index % 2 == 0 ? -6.1 : 6.1
                let z = Float(index) * 6.5 - 34
                boxes.append(Box(
                    center: SIMD3(side, 0.55, z),
                    size: SIMD3(0.85, 1.1, 0.85),
                    texture: proceduralIndex("shutter"),
                    color: SIMD4(0.4, 0.65, 0.45, 1)))
                boxes.append(Box(
                    center: SIMD3(-side, 0.4, z + 2.2),
                    size: SIMD3(0.9, 0.8, 0.9),
                    texture: proceduralIndex("wood"),
                    color: SIMD4(1.0, 0.85, 0.65, 1)))
            }
            // Parked scooter near spawn.
            boxes.append(Box(center: SIMD3(5.6, 0.55, 16),
                             size: SIMD3(0.55, 0.7, 1.9),
                             texture: proceduralIndex("paintRed"),
                             color: SIMD4(1.5, 0.5, 0.5, 1)))
            boxes.append(Box(center: SIMD3(5.6, 1.05, 16.7),
                             size: SIMD3(0.5, 0.55, 0.35),
                             texture: proceduralIndex("paintDark"),
                             color: SIMD4(0.5, 0.6, 0.8, 1), solid: false))
            for wheelZ: Float in [15.25, 16.75] {
                boxes.append(Box(center: SIMD3(5.6, 0.3, wheelZ),
                                 size: SIMD3(0.22, 0.6, 0.6),
                                 texture: proceduralIndex("paintDark"),
                                 color: SIMD4(0.12, 0.12, 0.12, 1)))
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

        private func npcPosition(_ index: Int) -> SIMD3<Float> {
            // Deterministic sidewalk loops.
            let speed: Float = 1.1 + Float(index) * 0.23
            let phase = elapsed * speed + Float(index) * 17
            let span: Float = 72
            let t = phase.truncatingRemainder(dividingBy: span * 2)
            let z = t < span ? -36 + t : 36 - (t - span)
            let x: Float = index % 2 == 0 ? -6.8 : 6.8
            return SIMD3(x + npcKnockback[index], 0, z)
        }

        private func update(dt: Float) {
            elapsed += dt
            carZ += dt * 11
            if carZ > 52 { carZ = -52 }
            // Simple car collision: push the player aside.
            if abs(player.x + 2.5) < 1.6 && abs(player.z - carZ) < 2.6 && player.y < 1 {
                player.x = player.x < -2.5 ? -4.4 : -0.6
                input.infoText = "Watch the traffic!"
            }
            if input.punchPressed && !wasPunchPressed {
                punchTime = elapsed
                var hit = false
                for index in 0..<4 {
                    let npc = npcPosition(index)
                    if simd_length(SIMD2(player.x - npc.x, player.z - npc.z)) < 1.9 {
                        npcKnockback[index] += npc.x >= player.x ? 1.6 : -1.6
                        hit = true
                    }
                }
                input.hitFlash = true
                input.infoText = hit ? "Punch landed! NPC knocked back."
                                     : "Punch! Move close to an NPC."
                DispatchQueue.main.asyncAfter(deadline: .now() + 0.18) { [input] in
                    input.hitFlash = false
                }
            }
            wasPunchPressed = input.punchPressed
            for index in npcKnockback.indices {
                npcKnockback[index] *= max(0, 1 - dt * 2.5)
            }
            input.npcPositions = (0..<4).map { npcPosition($0) }
            input.carPosition = SIMD3(-2.5, 0, carZ)
            var move = SIMD2<Float>(Float(input.joystick.dx), Float(input.joystick.dy))
            var running = input.isRunning
            var jump = input.jumpPressed
            var interact = input.interactPressed
            if let pad = GCController.current?.extendedGamepad {
                let stick = pad.leftThumbstick
                if abs(stick.xAxis.value) > 0.12 || abs(stick.yAxis.value) > 0.12 {
                    move = SIMD2(stick.xAxis.value, -stick.yAxis.value)
                }
                let look = pad.rightThumbstick
                input.cameraYaw -= look.xAxis.value * dt * 2.2
                input.cameraPitch = min(1.2, max(0.08,
                    input.cameraPitch + look.yAxis.value * dt * 1.6))
                running = running || pad.leftShoulder.isPressed
                jump = jump || pad.buttonA.isPressed
                interact = interact || pad.buttonB.isPressed
            }
            let magnitude = min(simd_length(move), 1)
            if magnitude > 0.08 {
                let direction = move / max(simd_length(move), 0.001)
                let yaw = input.cameraYaw
                let forward = SIMD2<Float>(-sin(yaw), -cos(yaw))
                let right = SIMD2<Float>(cos(yaw), -sin(yaw))
                let world = right * direction.x + forward * -direction.y
                let speed: Float = running ? 8.5 : 4.2
                player.x += world.x * speed * magnitude * dt
                player.z += world.y * speed * magnitude * dt
                facing = atan2(world.x, world.y)
            }
            if jump && !wasJumpPressed && grounded {
                velocityY = 6.2
                grounded = false
            }
            wasJumpPressed = jump
            velocityY -= 16 * dt
            player.y += velocityY * dt
            if player.y <= 0 {
                player.y = 0
                velocityY = 0
                grounded = true
            }
            // Collision: circle vs solid AABBs, world bounds.
            player.x = min(42, max(-42, player.x))
            player.z = min(48, max(-48, player.z))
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
            if interact && !wasInteractPressed {
                let doorDistance = simd_length(SIMD2(player.x - 9.7, player.z - 4))
                if doorDistance < 3 {
                    doorOpen.toggle()
                    input.infoText = doorOpen
                        ? "Door opened. Real textures: \(metalTextures.count) uploaded to Metal."
                        : "Door closed."
                } else {
                    input.infoText =
                        "Position \(String(format: "%.1f, %.1f", player.x, player.z)) · " +
                        "\(metalTextures.count) real textures in Metal · chunk/model info in Game Data report."
                }
            }
            wasInteractPressed = interact
            doorAngle += ((doorOpen ? Float.pi / 2 : 0) - doorAngle) * min(1, dt * 6)
            input.playerPosition = player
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

        private func buildBatches() -> [Int: [Vertex]] {
            var batches: [Int: [Vertex]] = [:]
            for box in sceneBoxes() {
                appendBox(box, into: &batches)
            }
            // Stylized capsule/block player (not an original model):
            // legs, torso, arms, head, cap.
            let bob: Float = grounded ? 0 : 0.05
            let parts: [(SIMD3<Float>, SIMD3<Float>, SIMD4<Float>, Int)] = [
                (SIMD3(-0.18, 0.4, 0), SIMD3(0.28, 0.8, 0.32), SIMD4(0.15, 0.15, 0.3, 1), 1),
                (SIMD3(0.18, 0.4, 0), SIMD3(0.28, 0.8, 0.32), SIMD4(0.15, 0.15, 0.3, 1), 1),
                (SIMD3(0, 1.15 + bob, 0), SIMD3(0.72, 0.85, 0.42), SIMD4(0.75, 0.18, 0.15, 1), 2),
                (SIMD3(-0.48, 1.12 + bob, 0), SIMD3(0.22, 0.78, 0.26), SIMD4(0.85, 0.62, 0.45, 1), 3),
                (SIMD3(0.48, 1.12 + bob, 0), SIMD3(0.22, 0.78, 0.26), SIMD4(0.85, 0.62, 0.45, 1), 3),
                (SIMD3(0, 1.82 + bob, 0), SIMD3(0.46, 0.5, 0.46), SIMD4(0.9, 0.68, 0.52, 1), 4),
                (SIMD3(0, 2.12 + bob, 0.05), SIMD3(0.52, 0.14, 0.52), SIMD4(0.1, 0.1, 0.12, 1), 5),
            ]
            for (offset, size, color, texture) in parts {
                let rotatedOffset = SIMD3<Float>(
                    offset.x * cos(facing) + offset.z * sin(facing),
                    offset.y,
                    -offset.x * sin(facing) + offset.z * cos(facing))
                appendBox(Box(center: player + rotatedOffset, size: size,
                              texture: proceduralIndex(texture == 2 ? "paintRed" : "paintDark"), color: color * 1.25, solid: false),
                          rotationY: facing, into: &batches)
            }
            // Walking NPCs (stylized figures with real textures).
            for index in 0..<4 {
                let npc = npcPosition(index)
                let walkBob = abs(sin(elapsed * 6 + Float(index))) * 0.08
                let knocked = abs(npcKnockback[index]) > 0.4
                let torsoColor: SIMD4<Float> = [
                    SIMD4(0.2, 0.4, 0.9, 1), SIMD4(0.9, 0.7, 0.2, 1),
                    SIMD4(0.3, 0.8, 0.4, 1), SIMD4(0.8, 0.3, 0.7, 1)][index]
                let parts: [(SIMD3<Float>, SIMD3<Float>, SIMD4<Float>)] = [
                    (SIMD3(-0.16, 0.4, 0), SIMD3(0.26, 0.8, 0.3), SIMD4(0.2, 0.2, 0.25, 1)),
                    (SIMD3(0.16, 0.4, 0), SIMD3(0.26, 0.8, 0.3), SIMD4(0.2, 0.2, 0.25, 1)),
                    (SIMD3(0, 1.15 + walkBob, 0), SIMD3(0.68, 0.85, 0.4), torsoColor),
                    (SIMD3(0, 1.82 + walkBob, 0), SIMD3(0.44, 0.48, 0.44), SIMD4(0.9, 0.68, 0.52, 1)),
                ]
                for (offset, size, color) in parts {
                    appendBox(Box(center: npc + offset + SIMD3(0, knocked ? -0.25 : 0, 0),
                                  size: size, texture: proceduralIndex("plaster"),
                                  color: color, solid: false),
                              rotationY: knocked ? 0.7 : 0, into: &batches)
                }
            }
            // Driving car on the road.
            let carCenter = SIMD3<Float>(-2.5, 0, carZ)
            appendBox(Box(center: carCenter + SIMD3(0, 0.55, 0),
                          size: SIMD3(1.9, 0.7, 4.4), texture: proceduralIndex("paintRed"),
                          color: SIMD4(0.85, 0.15, 0.12, 1), solid: false),
                      into: &batches)
            appendBox(Box(center: carCenter + SIMD3(0, 1.15, -0.2),
                          size: SIMD3(1.7, 0.6, 2.2), texture: proceduralIndex("paintDark"),
                          color: SIMD4(0.15, 0.2, 0.3, 1), solid: false),
                      into: &batches)
            for wheelX: Float in [-0.85, 0.85] {
                for wheelZ: Float in [-1.5, 1.5] {
                    appendBox(Box(center: carCenter + SIMD3(wheelX, 0.32, wheelZ),
                                  size: SIMD3(0.3, 0.64, 0.64), texture: proceduralIndex("paintDark"),
                                  color: SIMD4(0.08, 0.08, 0.08, 1), solid: false),
                              into: &batches)
                }
            }
            // Punch arm swing.
            let punchPhase = elapsed - punchTime
            if punchPhase >= 0 && punchPhase < 0.35 {
                let reach = sin(punchPhase / 0.35 * Float.pi) * 0.9
                let forward = SIMD3<Float>(sin(facing), 0, cos(facing))
                appendBox(Box(center: player + SIMD3(0, 1.35, 0) + forward * (0.5 + reach),
                              size: SIMD3(0.24, 0.24, 0.7), texture: proceduralIndex("plaster"),
                              color: SIMD4(0.95, 0.75, 0.55, 1), solid: false),
                          rotationY: facing, into: &batches)
            }
            appendRealMeshes(into: &batches)
            return batches
        }

        /// Renders extracted original submeshes large in the street:
        /// character meshes walk with the NPCs, a vehicle mesh drives on
        /// the road, and the rest stand as props along both sidewalks.
        /// The tallest bounds axis becomes up (character data is Z-up and
        /// tiny), and each mesh is scaled to a plausible real-world height.
        private func appendRealMeshes(into batches: inout [Int: [Vertex]]) {
            guard !realMeshes.isEmpty else { return }
            func archiveRank(_ mesh: RealMesh) -> Int {
                let path = mesh.archivePath.lowercased()
                if path.contains("characters") { return 0 }
                if path.contains("vehicles") { return 1 }
                if path.contains("game") { return 2 }
                return 3
            }
            func meshCategory(_ mesh: RealMesh) -> Int {
                let name = mesh.name.uppercased()
                if name.contains("BLD") || name.contains("STRFRNTS") ||
                    name.contains("ALLEYBASE") { return 0 }
                if name.contains("PICKUP") || name.contains("BODY") &&
                    mesh.archivePath.lowercased().contains("vehicles") { return 1 }
                if mesh.archivePath.lowercased().contains("characters") { return 2 }
                return 3
            }
            let selected = Array(realMeshes.sorted {
                let left = meshCategory($0), right = meshCategory($1)
                if left != right { return left < right }
                return $0.indices.count > $1.indices.count
            }.prefix(24))
            let propSpots: [SIMD3<Float>] = [
                SIMD3(-6.4, 0, -8), SIMD3(6.4, 0, -4), SIMD3(-6.4, 0, 2),
                SIMD3(6.4, 0, 14), SIMD3(-6.4, 0, 18), SIMD3(6.4, 0, 24),
                SIMD3(-6.4, 0, -20), SIMD3(6.4, 0, -24), SIMD3(0, 0, -14),
                SIMD3(-12, 0, -14), SIMD3(12, 0, -14), SIMD3(-6.4, 0, 30),
                SIMD3(6.4, 0, -32), SIMD3(-12, 0, 8), SIMD3(12, 0, 8),
                SIMD3(-6.4, 0, -32),
            ]
            let frontSpots: [(SIMD3<Float>, Float)] = [
                (SIMD3(-11.5, 0, -16), Float.pi / 2),
                (SIMD3(11.5, 0, -6), -Float.pi / 2),
                (SIMD3(-11.5, 0, 6), Float.pi / 2),
                (SIMD3(11.5, 0, 18), -Float.pi / 2),
                (SIMD3(-11.5, 0, 28), Float.pi / 2),
                (SIMD3(11.5, 0, -28), -Float.pi / 2),
            ]
            var characterSlot = 0
            var vehiclePlaced = false
            var propSlot = 0
            var frontSlot = 0
            var nearestLabel = ""
            var nearestDistance: Float = 9
            for mesh in selected {
                let category = meshCategory(mesh)
                let origin: SIMD3<Float>
                let targetHeight: Float
                let maxFootprint: Float
                let rotationY: Float
                let label: String
                if category == 0 && frontSlot < frontSpots.count {
                    // Original building fronts line the street.
                    origin = frontSpots[frontSlot].0
                    rotationY = frontSpots[frontSlot].1
                    frontSlot += 1
                    targetHeight = 9
                    maxFootprint = 16
                    label = "Original building front \(mesh.name)"
                } else if category == 2 && characterSlot < 4 {
                    origin = npcPosition(characterSlot)
                    characterSlot += 1
                    targetHeight = 1.8
                    maxFootprint = 2
                    rotationY = 0
                    label = "Original character mesh \(mesh.name)"
                } else if category == 1 && !vehiclePlaced {
                    origin = SIMD3(-2.5, 0, carZ)
                    vehiclePlaced = true
                    targetHeight = 1.7
                    maxFootprint = 5.5
                    rotationY = 0
                    label = "Original pickup mesh \(mesh.name)"
                } else {
                    origin = propSpots[propSlot % propSpots.count]
                    propSlot += 1
                    targetHeight = 2.6
                    maxFootprint = 6
                    rotationY = 0
                    label = mesh.name.isEmpty
                        ? "Original mesh \(mesh.archivePath)#\(mesh.entryIndex)"
                        : "Original mesh \(mesh.name)"
                }
                let distance = simd_length(SIMD2(player.x - origin.x,
                                                 player.z - origin.z))
                if distance < nearestDistance {
                    nearestDistance = distance
                    nearestLabel = label + " · \(mesh.indices.count / 3) tris" +
                        (mesh.textureIndex >= 0 ? " · diffuse mapped" : "")
                }
                appendRealMesh(mesh, origin: origin,
                               targetHeight: targetHeight,
                               maxFootprint: maxFootprint,
                               rotationY: rotationY, into: &batches)
            }
            if nearestLabel != input.nearbyText {
                DispatchQueue.main.async { [input] in
                    input.nearbyText = nearestLabel
                }
            }
        }

        private func appendRealMesh(
            _ mesh: RealMesh, origin: SIMD3<Float>, targetHeight: Float,
            maxFootprint: Float = 6, rotationY: Float = 0,
            into batches: inout [Int: [Vertex]])
        {
            let extent = mesh.boundsMax - mesh.boundsMin
            guard extent.x > 0.0001, extent.y > 0.0001, extent.z > 0.0001
            else { return }
            // Tallest axis is up: character bounds are ~0.36 tall in Z,
            // props are usually tallest in Y.
            let upAxis = extent.z >= extent.y && extent.z >= extent.x ? 2
                : (extent.y >= extent.x ? 1 : 0)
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
            let center = remap((mesh.boundsMin + mesh.boundsMax) / 2)
            let groundOffset = (center.y - min(remappedMin.y, remappedMax.y)) * scale
            let mappedValid = mesh.textureIndex >= 0 &&
                mesh.textureIndex < textureScores.count &&
                textureScores[mesh.textureIndex] >= 65
            let textureIndex = mappedValid
                ? mesh.textureIndex
                : namedTexture(["BRICKWALL","ALLEYGREYWALL","CONCRETEWALL","OBJ_","_D"],
                               procedural: mesh.archivePath.lowercased().contains("vehicles")
                                   ? "paintRed" : "brick")
            var floats = [Float](repeating: 0, count: mesh.vertexData.count / 4)
            _ = floats.withUnsafeMutableBytes { destination in
                mesh.vertexData.copyBytes(to: destination)
            }
            guard floats.count >= mesh.vertexCount * 8 else { return }
            func vertex(_ index: UInt32) -> Vertex? {
                let base = Int(index) * 8
                guard base + 7 < floats.count else { return nil }
                let local = remap(SIMD3<Float>(floats[base], floats[base + 1],
                                               floats[base + 2])) - center
                let normal = remap(SIMD3<Float>(floats[base + 5],
                                                floats[base + 6],
                                                floats[base + 7]))
                let scaled = SIMD3(local.x * scale,
                                   local.y * scale + groundOffset,
                                   local.z * scale)
                let rotated = SIMD3(
                    scaled.x * cos(rotationY) + scaled.z * sin(rotationY),
                    scaled.y,
                    -scaled.x * sin(rotationY) + scaled.z * cos(rotationY))
                let position = origin + rotated
                return Vertex(
                    px: position.x, py: position.y, pz: position.z,
                    nx: normal.x, ny: normal.y, nz: normal.z,
                    u: floats[base + 3], v: 1 - floats[base + 4],
                    r: 1.25, g: 1.25, b: 1.25, a: 1)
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
            // Fake contact shadow.
            appendBox(Box(center: origin + SIMD3(0, 0.04, 0),
                          size: SIMD3(max(1.2, remappedExtent.x * scale), 0.03,
                                      max(1.2, remappedExtent.z * scale)),
                          texture: 0, color: SIMD4(0.08, 0.08, 0.1, 1),
                          solid: false),
                      into: &batches)
        }

        func mtkView(_ view: MTKView, drawableSizeWillChange size: CGSize) {}

        func draw(in view: MTKView) {
            guard let queue, let pipeline, let depthState,
                  !vertexBuffers.isEmpty,
                  let descriptor = view.currentRenderPassDescriptor,
                  let drawable = view.currentDrawable
            else { return }
            _ = semaphore.wait(timeout: .now() + 0.1)
            let now = CACurrentMediaTime()
            let dt = lastTime == 0 ? Float(1.0 / 60.0)
                : Float(min(max(now - lastTime, 0.001), 0.05))
            lastTime = now
            update(dt: dt)

            frameCount += 1
            fpsAccumulator += Double(dt)
            if frameCount >= 30 {
                let fps = Double(frameCount) / max(fpsAccumulator, 0.001)
                frameCount = 0
                fpsAccumulator = 0
                if fps < 45 && currentScale > 0.6 {
                    currentScale = max(0.6, currentScale - 0.1)
                    view.contentScaleFactor = UIScreen.main.scale * currentScale
                } else if fps > 58 && currentScale < 1 {
                    currentScale = min(1, currentScale + 0.05)
                    view.contentScaleFactor = UIScreen.main.scale * currentScale
                }
                let scale = currentScale
                DispatchQueue.main.async { [input] in
                    input.framesPerSecond = fps
                    input.renderScale = Double(scale)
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
            let projection = perspective(
                fovY: 1.05, aspect: aspect, near: 0.1, far: 160)
            let target = player + SIMD3<Float>(0, 1.6, 0)
            let cameraOffset = SIMD3<Float>(
                sin(input.cameraYaw) * cos(input.cameraPitch),
                sin(input.cameraPitch),
                cos(input.cameraYaw) * cos(input.cameraPitch)) * input.cameraDistance
            let viewMatrix = lookAt(
                eye: target + cameraOffset, center: target,
                up: SIMD3<Float>(0, 1, 0))
            view.clearColor = input.isNight
                ? MTLClearColor(red: 0.03, green: 0.05, blue: 0.12, alpha: 1)
                : MTLClearColor(red: 0.35, green: 0.55, blue: 0.75, alpha: 1)
            var uniforms = Uniforms(
                mvp: projection * viewMatrix,
                lightDirection: simd_normalize(input.isNight
                    ? SIMD3<Float>(0.3, 0.9, -0.2)
                    : SIMD3<Float>(-0.4, 0.85, 0.35)),
                night: input.isNight ? 1 : 0,
                cameraPosition: target + cameraOffset,
                fogDensity: input.isNight ? 0.014 : 0.008,
                viewport: SIMD2<Float>(Float(view.drawableSize.width),
                                       Float(view.drawableSize.height)),
                time: elapsed, pad: 0)

            guard let commandBuffer = queue.makeCommandBuffer(),
                  let encoder = commandBuffer.makeRenderCommandEncoder(descriptor: descriptor)
            else {
                semaphore.signal()
                return
            }
            encoder.setRenderPipelineState(pipeline)
            encoder.setDepthStencilState(depthState)
            encoder.setVertexBuffer(buffer, offset: 0, index: 0)
            encoder.setVertexBytes(&uniforms, length: MemoryLayout<Uniforms>.stride, index: 1)
            encoder.setFragmentBytes(&uniforms, length: MemoryLayout<Uniforms>.stride, index: 1)
            for draw in draws {
                let texture = metalTextures[min(draw.texture, metalTextures.count - 1)]
                encoder.setFragmentTexture(texture, index: 0)
                encoder.drawPrimitives(
                    type: .triangle, vertexStart: draw.start,
                    vertexCount: draw.count)
            }
            encoder.endEncoding()
            commandBuffer.present(drawable)
            let semaphore = self.semaphore
            commandBuffer.addCompletedHandler { _ in semaphore.signal() }
            commandBuffer.commit()
        }

        private struct Uniforms {
            var mvp: simd_float4x4
            var lightDirection: SIMD3<Float>
            var night: Float
            var cameraPosition: SIMD3<Float>
            var fogDensity: Float
            var viewport: SIMD2<Float>
            var time: Float
            var pad: Float
        }

        private func perspective(
            fovY: Float, aspect: Float, near: Float, far: Float) -> simd_float4x4
        {
            let yScale = 1 / tan(fovY * 0.5)
            let xScale = yScale / aspect
            let zRange = far - near
            return simd_float4x4(columns: (
                SIMD4<Float>(xScale, 0, 0, 0),
                SIMD4<Float>(0, yScale, 0, 0),
                SIMD4<Float>(0, 0, -(far + near) / zRange, -1),
                SIMD4<Float>(0, 0, -2 * far * near / zRange, 0)))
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
