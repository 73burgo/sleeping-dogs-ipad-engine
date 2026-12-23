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
    @Published var cameraYaw: Float = 0.6
    @Published var cameraPitch: Float = 0.42
    @Published var cameraDistance: Float = 9
    @Published var framesPerSecond: Double = 0
    @Published var renderScale: Double = 1
    @Published var playerPosition = SIMD3<Float>(0, 0, 8)
    @Published var infoText = "Explore the test street. Interact near the door, sign or crates."
}

/// Playable third-person test zone rendered with native Metal. Buildings,
/// ground, signs and props use real textures extracted from the user's
/// Sleeping Dogs archives when available; the player is a clearly
/// stylized capsule figure, not an original model.
struct PlayableGameView: UIViewRepresentable {
    let textures: [RealTexturePreview]
    let input: PlayableInputModel

    func makeCoordinator() -> Coordinator { Coordinator(input: input) }

    func makeUIView(context: Context) -> MTKView {
        let view = MTKView()
        view.device = context.coordinator.device
        view.delegate = context.coordinator
        view.colorPixelFormat = .bgra8Unorm
        view.depthStencilPixelFormat = .depth32Float
        view.clearColor = MTLClearColor(red: 0.35, green: 0.55, blue: 0.75, alpha: 1)
        view.preferredFramesPerSecond = 60
        view.isPaused = false
        view.enableSetNeedsDisplay = false
        context.coordinator.setTextures(textures)
        return view
    }

    func updateUIView(_ uiView: MTKView, context: Context) {
        context.coordinator.setTextures(textures)
    }

    final class Coordinator: NSObject, MTKViewDelegate {
        let device = MTLCreateSystemDefaultDevice()
        private let input: PlayableInputModel
        private var queue: MTLCommandQueue?
        private var pipeline: MTLRenderPipelineState?
        private var depthState: MTLDepthStencilState?
        private var metalTextures: [MTLTexture] = []
        private var textureKey = ""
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
            };
            struct Uniforms { float4x4 mvp; float3 lightDirection; };
            vertex VertexOut gameVertex(VertexIn in [[stage_in]],
                                        constant Uniforms& uniforms [[buffer(1)]]) {
                VertexOut out;
                out.position = uniforms.mvp * float4(in.position, 1.0);
                out.normal = in.normal;
                out.uv = in.uv;
                out.color = in.color;
                return out;
            }
            fragment float4 gameFragment(VertexOut in [[stage_in]],
                                         constant Uniforms& uniforms [[buffer(1)]],
                                         texture2d<float> image [[texture(0)]]) {
                constexpr sampler linearSampler(
                    mag_filter::linear, min_filter::linear,
                    address::repeat);
                float3 n = normalize(in.normal);
                float diffuse = max(dot(n, normalize(uniforms.lightDirection)), 0.0);
                float4 tex = image.sample(linearSampler, in.uv);
                float3 rgb = tex.rgb * in.color.rgb * (0.35 + 0.75 * diffuse);
                return float4(rgb, 1.0);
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
            pipeline = try? device.makeRenderPipelineState(descriptor: descriptor)

            let depthDescriptor = MTLDepthStencilDescriptor()
            depthDescriptor.depthCompareFunction = .less
            depthDescriptor.isDepthWriteEnabled = true
            depthState = device.makeDepthStencilState(descriptor: depthDescriptor)

            for _ in 0..<3 {
                if let buffer = device.makeBuffer(
                    length: 48 * 60_000, options: .storageModeShared) {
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
            for preview in previews.prefix(12) {
                let descriptor = MTLTextureDescriptor.texture2DDescriptor(
                    pixelFormat: preview.bc7Data != nil ? .bc7_rgbaUnorm : .rgba8Unorm,
                    width: preview.width, height: preview.height,
                    mipmapped: false)
                descriptor.usage = .shaderRead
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
            }
            if uploaded.isEmpty,
               let white = makeSolidTexture(red: 255, green: 255, blue: 255) {
                uploaded = [white]
            }
            metalTextures = uploaded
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
            let count = max(metalTextures.count, 1)
            func tex(_ index: Int) -> Int { index % count }
            var boxes: [Box] = []
            // Ground, road and sidewalks.
            boxes.append(Box(center: SIMD3(0, -0.25, 0), size: SIMD3(64, 0.5, 64),
                             texture: tex(0), color: SIMD4(0.55, 0.58, 0.6, 1),
                             solid: false, uvScale: 16))
            boxes.append(Box(center: SIMD3(0, 0.02, 0), size: SIMD3(10, 0.08, 64),
                             texture: tex(1), color: SIMD4(0.22, 0.22, 0.25, 1),
                             solid: false, uvScale: 10))
            boxes.append(Box(center: SIMD3(-7, 0.06, 0), size: SIMD3(4, 0.12, 64),
                             texture: tex(2), color: SIMD4(0.75, 0.72, 0.68, 1),
                             solid: false, uvScale: 12))
            boxes.append(Box(center: SIMD3(7, 0.06, 0), size: SIMD3(4, 0.12, 64),
                             texture: tex(2), color: SIMD4(0.75, 0.72, 0.68, 1),
                             solid: false, uvScale: 12))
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
                    texture: tex(index + 1),
                    color: SIMD4(0.9, 0.85, 0.8, 1), uvScale: 3))
            }
            // Signs, awnings and props.
            for index in 0..<6 {
                let side: Float = index % 2 == 0 ? -9.8 : 9.8
                let z = Float(index) * 9 - 22
                boxes.append(Box(center: SIMD3(side, 3.4, z),
                                 size: SIMD3(0.25, 1.6, 4.5),
                                 texture: tex(index + 3),
                                 color: SIMD4(1.2, 0.9, 0.7, 1), solid: false))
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
                boxes.append(Box(center: SIMD3(x, 4.55, z),
                                 size: SIMD3(0.55, 0.3, 0.55),
                                 texture: tex(index + 2),
                                 color: SIMD4(1.4, 1.2, 0.7, 1), solid: false))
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

        private func update(dt: Float) {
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
            player.x = min(28, max(-28, player.x))
            player.z = min(30, max(-30, player.z))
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
            let count = max(metalTextures.count, 1)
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
                              texture: texture % count, color: color, solid: false),
                          rotationY: facing, into: &batches)
            }
            return batches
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
                if fps < 50 && currentScale > 0.6 {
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
            var uniforms = Uniforms(
                mvp: projection * viewMatrix,
                lightDirection: simd_normalize(SIMD3<Float>(-0.4, 0.85, 0.35)))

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
            var padding: Float = 0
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
