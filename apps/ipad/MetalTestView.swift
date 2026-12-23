import Metal
import MetalKit
import simd
import SwiftUI
import UIKit

@MainActor
final class PerformanceModel: ObservableObject {
    @Published var gpuName = "Metal device"
    @Published var framesPerSecond = 0.0
    @Published var frameTimeMilliseconds = 0.0
    @Published var cpuTimeMilliseconds = 0.0
    @Published var gpuTimeMilliseconds = 0.0
    @Published var drawableWidth = 0.0
    @Published var drawableHeight = 0.0
    @Published var renderScale = 1.0
    @Published var vertexCount = 0
}

struct MetalTestView: UIViewRepresentable {
    @ObservedObject var performance: PerformanceModel

    func makeCoordinator() -> Renderer {
        Renderer(performance: performance)
    }

    func makeUIView(context: Context) -> MTKView {
        let view = MTKView()
        view.device = context.coordinator.device
        view.delegate = context.coordinator
        view.colorPixelFormat = .bgra8Unorm
        view.depthStencilPixelFormat = .depth32Float
        view.clearColor = MTLClearColor(red: 0.012, green: 0.025, blue: 0.065, alpha: 1.0)
        view.preferredFramesPerSecond = 60
        view.enableSetNeedsDisplay = false
        view.isPaused = false
        view.autoResizeDrawable = false
        view.isMultipleTouchEnabled = true

        let pan = UIPanGestureRecognizer(
            target: context.coordinator,
            action: #selector(Renderer.handlePan(_:)))
        pan.maximumNumberOfTouches = 1
        view.addGestureRecognizer(pan)

        let pinch = UIPinchGestureRecognizer(
            target: context.coordinator,
            action: #selector(Renderer.handlePinch(_:)))
        view.addGestureRecognizer(pinch)

        let doubleTap = UITapGestureRecognizer(
            target: context.coordinator,
            action: #selector(Renderer.handleDoubleTap(_:)))
        doubleTap.numberOfTapsRequired = 2
        view.addGestureRecognizer(doubleTap)

        return view
    }

    func updateUIView(_ uiView: MTKView, context: Context) {
        context.coordinator.performance = performance
    }
}

private struct SceneVertex {
    var position: SIMD3<Float>
    var normal: SIMD3<Float>
    var color: SIMD4<Float>
    var material: SIMD4<Float> // roughness, metalness, emissive strength, unused
}

private struct SceneUniforms {
    var viewProjection: simd_float4x4
    var lightViewProjection: simd_float4x4
    var cameraPosition: SIMD4<Float>
    var lightDirection: SIMD4<Float>
    var lightColor: SIMD4<Float>
    var ambientColor: SIMD4<Float>
    var fog: SIMD4<Float>
}

private struct MeshBuilder {
    private(set) var vertices: [SceneVertex] = []

    mutating func addQuad(
        _ a: SIMD3<Float>,
        _ b: SIMD3<Float>,
        _ c: SIMD3<Float>,
        _ d: SIMD3<Float>,
        color: SIMD4<Float>,
        material: SIMD4<Float>)
    {
        let normal = simd_normalize(simd_cross(b - a, d - a))
        for point in [a, b, c, a, c, d] {
            vertices.append(SceneVertex(
                position: point,
                normal: normal,
                color: color,
                material: material))
        }
    }

    mutating func addBox(
        center: SIMD3<Float>,
        size: SIMD3<Float>,
        color: SIMD4<Float>,
        material: SIMD4<Float> = SIMD4<Float>(0.82, 0.0, 0.0, 0.0))
    {
        let h = size * 0.5
        let p000 = center + SIMD3<Float>(-h.x, -h.y, -h.z)
        let p100 = center + SIMD3<Float>(h.x, -h.y, -h.z)
        let p110 = center + SIMD3<Float>(h.x, h.y, -h.z)
        let p010 = center + SIMD3<Float>(-h.x, h.y, -h.z)
        let p001 = center + SIMD3<Float>(-h.x, -h.y, h.z)
        let p101 = center + SIMD3<Float>(h.x, -h.y, h.z)
        let p111 = center + SIMD3<Float>(h.x, h.y, h.z)
        let p011 = center + SIMD3<Float>(-h.x, h.y, h.z)

        addQuad(p001, p101, p111, p011, color: color, material: material) // front
        addQuad(p100, p000, p010, p110, color: color, material: material) // back
        addQuad(p101, p100, p110, p111, color: color, material: material) // right
        addQuad(p000, p001, p011, p010, color: color, material: material) // left
        addQuad(p011, p111, p110, p010, color: color, material: material) // top
        addQuad(p000, p100, p101, p001, color: color, material: material) // bottom
    }

    mutating func addCylinder(
        center: SIMD3<Float>,
        radius: Float,
        height: Float,
        segments: Int = 12,
        color: SIMD4<Float>,
        material: SIMD4<Float> = SIMD4<Float>(0.7, 0.1, 0.0, 0.0))
    {
        let bottomY = center.y - height * 0.5
        let topY = center.y + height * 0.5
        for segment in 0..<segments {
            let angle0 = Float(segment) / Float(segments) * Float.pi * 2.0
            let angle1 = Float(segment + 1) / Float(segments) * Float.pi * 2.0
            let a = SIMD3<Float>(center.x + cos(angle0) * radius, bottomY, center.z + sin(angle0) * radius)
            let b = SIMD3<Float>(center.x + cos(angle1) * radius, bottomY, center.z + sin(angle1) * radius)
            let c = SIMD3<Float>(b.x, topY, b.z)
            let d = SIMD3<Float>(a.x, topY, a.z)
            addQuad(a, b, c, d, color: color, material: material)
            addQuad(
                SIMD3<Float>(center.x, topY, center.z), d, c,
                SIMD3<Float>(center.x, topY, center.z),
                color: color, material: material)
        }
    }
}

private func makeScene() -> [SceneVertex] {
    var mesh = MeshBuilder()
    let asphalt = SIMD4<Float>(0.035, 0.045, 0.065, 1.0)
    let sidewalk = SIMD4<Float>(0.16, 0.18, 0.20, 1.0)
    let roadPaint = SIMD4<Float>(0.82, 0.84, 0.78, 1.0)
    let neonCyan = SIMD4<Float>(0.05, 0.85, 1.0, 1.0)
    let neonPink = SIMD4<Float>(1.0, 0.12, 0.55, 1.0)
    let neonOrange = SIMD4<Float>(1.0, 0.48, 0.08, 1.0)
    let warmWindow = SIMD4<Float>(1.0, 0.72, 0.32, 1.0)
    let coolWindow = SIMD4<Float>(0.35, 0.75, 1.0, 1.0)

    mesh.addBox(center: SIMD3<Float>(0, -0.12, 0), size: SIMD3<Float>(95, 0.24, 95), color: asphalt)
    mesh.addBox(center: SIMD3<Float>(-7.4, 0.08, 0), size: SIMD3<Float>(3.2, 0.16, 82), color: sidewalk)
    mesh.addBox(center: SIMD3<Float>(7.4, 0.08, 0), size: SIMD3<Float>(3.2, 0.16, 82), color: sidewalk)

    for index in -9...9 {
        mesh.addBox(
            center: SIMD3<Float>(0, 0.025, Float(index) * 4.2),
            size: SIMD3<Float>(0.22, 0.05, 2.0),
            color: roadPaint,
            material: SIMD4<Float>(0.55, 0.0, 0.08, 0.0))
    }
    for index in -3...3 {
        mesh.addBox(
            center: SIMD3<Float>(Float(index) * 1.45, 0.03, 10.5),
            size: SIMD3<Float>(0.85, 0.06, 3.4),
            color: roadPaint,
            material: SIMD4<Float>(0.55, 0.0, 0.05, 0.0))
    }

    let buildingColors: [SIMD4<Float>] = [
        SIMD4<Float>(0.20, 0.16, 0.18, 1),
        SIMD4<Float>(0.13, 0.18, 0.24, 1),
        SIMD4<Float>(0.24, 0.18, 0.13, 1),
        SIMD4<Float>(0.15, 0.20, 0.18, 1),
        SIMD4<Float>(0.22, 0.14, 0.20, 1),
        SIMD4<Float>(0.12, 0.15, 0.22, 1),
    ]
    let signColors = [neonCyan, neonPink, neonOrange]

    for side in [-1.0, 1.0] as [Float] {
        for index in 0..<7 {
            let z: Float = -30.0 + Float(index) * 10.0
            let height: Float = 9.0 + Float((index * 37 + (side > 0 ? 11 : 0)) % 13)
            let depth: Float = 8.4
            let width: Float = 7.0 + Float(index % 3)
            let x: Float = side * (12.6 + width * 0.22)
            let color = buildingColors[(index + (side > 0 ? 3 : 0)) % buildingColors.count]

            mesh.addBox(
                center: SIMD3<Float>(x, height * 0.5, z),
                size: SIMD3<Float>(width, height, depth),
                color: color,
                material: SIMD4<Float>(0.88, 0.02, 0.0, 0.0))

            let facadeX = x - side * (width * 0.5 + 0.035)
            let floors = max(3, Int(height / 2.1))
            for floor in 0..<floors {
                for column in 0..<4 {
                    let lit = (floor * 7 + column * 3 + index + (side > 0 ? 1 : 0)) % 4 != 0
                    let windowColor = lit
                        ? ((floor + column) % 3 == 0 ? coolWindow : warmWindow)
                        : SIMD4<Float>(0.025, 0.045, 0.07, 1)
                    mesh.addBox(
                        center: SIMD3<Float>(
                            facadeX,
                            1.7 + Float(floor) * 2.0,
                            z - 2.7 + Float(column) * 1.8),
                        size: SIMD3<Float>(0.07, 1.05, 1.05),
                        color: windowColor,
                        material: SIMD4<Float>(0.28, 0.25, lit ? 0.85 : 0.0, 0.0))
                }
            }

            let signColor = signColors[(index + (side > 0 ? 1 : 0)) % signColors.count]
            mesh.addBox(
                center: SIMD3<Float>(facadeX - side * 0.28, 4.6 + Float(index % 3), z + 3.15),
                size: SIMD3<Float>(0.22, 4.8, 0.72),
                color: signColor,
                material: SIMD4<Float>(0.32, 0.0, 2.4, 0.0))
            mesh.addBox(
                center: SIMD3<Float>(facadeX - side * 0.75, 2.75, z),
                size: SIMD3<Float>(1.55, 0.16, 6.8),
                color: signColor * SIMD4<Float>(0.55, 0.55, 0.55, 1.0),
                material: SIMD4<Float>(0.65, 0.0, 0.35, 0.0))
        }
    }

    for index in -4...4 {
        for side in [-1.0, 1.0] as [Float] {
            let z = Float(index) * 9.0 + (side > 0 ? 4.5 : 0.0)
            mesh.addCylinder(
                center: SIMD3<Float>(side * 6.15, 2.5, z),
                radius: 0.09,
                height: 5.0,
                color: SIMD4<Float>(0.08, 0.10, 0.12, 1),
                material: SIMD4<Float>(0.45, 0.65, 0.0, 0.0))
            mesh.addBox(
                center: SIMD3<Float>(side * 5.72, 5.05, z),
                size: SIMD3<Float>(0.95, 0.14, 0.28),
                color: SIMD4<Float>(0.08, 0.10, 0.12, 1),
                material: SIMD4<Float>(0.45, 0.65, 0.0, 0.0))
            mesh.addBox(
                center: SIMD3<Float>(side * 5.35, 4.92, z),
                size: SIMD3<Float>(0.42, 0.16, 0.42),
                color: warmWindow,
                material: SIMD4<Float>(0.3, 0.0, 2.0, 0.0))
        }
    }

    func addCar(center: SIMD3<Float>, color: SIMD4<Float>, facing: Float) {
        let bodyMaterial = SIMD4<Float>(0.24, 0.55, 0.0, 0.0)
        mesh.addBox(center: center + SIMD3<Float>(0, 0.62, 0), size: SIMD3<Float>(1.85, 0.72, 4.35), color: color, material: bodyMaterial)
        mesh.addBox(
            center: center + SIMD3<Float>(0, 1.22, -0.18 * facing),
            size: SIMD3<Float>(1.62, 0.62, 2.15),
            color: SIMD4<Float>(0.035, 0.09, 0.14, 1),
            material: SIMD4<Float>(0.16, 0.35, 0.12, 0.0))
        for x in [-0.82, 0.82] as [Float] {
            for z in [-1.45, 1.45] as [Float] {
                mesh.addBox(
                    center: center + SIMD3<Float>(x, 0.36, z),
                    size: SIMD3<Float>(0.28, 0.72, 0.72),
                    color: SIMD4<Float>(0.012, 0.012, 0.015, 1),
                    material: SIMD4<Float>(0.92, 0.0, 0.0, 0.0))
            }
        }
        mesh.addBox(
            center: center + SIMD3<Float>(0, 0.72, 2.2 * facing),
            size: SIMD3<Float>(1.45, 0.22, 0.08),
            color: warmWindow,
            material: SIMD4<Float>(0.25, 0.0, 2.2, 0.0))
        mesh.addBox(
            center: center + SIMD3<Float>(0, 0.72, -2.2 * facing),
            size: SIMD3<Float>(1.45, 0.22, 0.08),
            color: SIMD4<Float>(1.0, 0.05, 0.08, 1),
            material: SIMD4<Float>(0.25, 0.0, 1.8, 0.0))
    }

    addCar(center: SIMD3<Float>(-2.7, 0, -7), color: SIMD4<Float>(0.72, 0.06, 0.10, 1), facing: 1)
    addCar(center: SIMD3<Float>(2.7, 0, 5), color: SIMD4<Float>(0.05, 0.28, 0.72, 1), facing: -1)
    addCar(center: SIMD3<Float>(-2.7, 0, 20), color: SIMD4<Float>(0.85, 0.62, 0.08, 1), facing: 1)

    for index in 0..<10 {
        let side: Float = index % 2 == 0 ? -1 : 1
        mesh.addCylinder(
            center: SIMD3<Float>(side * 6.7, 0.48, -24 + Float(index) * 5.2),
            radius: 0.36,
            height: 0.96,
            color: index % 3 == 0 ? neonOrange * 0.55 : SIMD4<Float>(0.12, 0.28, 0.30, 1),
            material: SIMD4<Float>(0.58, 0.35, 0.0, 0.0))
    }

    return mesh.vertices
}

private func perspectiveMatrix(
    fieldOfViewY: Float,
    aspectRatio: Float,
    nearPlane: Float,
    farPlane: Float) -> simd_float4x4
{
    let focalLength = 1.0 / tan(fieldOfViewY * 0.5)
    let zScale = farPlane / (nearPlane - farPlane)
    return simd_float4x4(columns: (
        SIMD4<Float>(focalLength / aspectRatio, 0, 0, 0),
        SIMD4<Float>(0, focalLength, 0, 0),
        SIMD4<Float>(0, 0, zScale, -1),
        SIMD4<Float>(0, 0, zScale * nearPlane, 0)))
}

private func orthographicMatrix(
    left: Float,
    right: Float,
    bottom: Float,
    top: Float,
    nearPlane: Float,
    farPlane: Float) -> simd_float4x4
{
    simd_float4x4(columns: (
        SIMD4<Float>(2.0 / (right - left), 0, 0, 0),
        SIMD4<Float>(0, 2.0 / (top - bottom), 0, 0),
        SIMD4<Float>(0, 0, 1.0 / (nearPlane - farPlane), 0),
        SIMD4<Float>(
            -(right + left) / (right - left),
            -(top + bottom) / (top - bottom),
            nearPlane / (nearPlane - farPlane),
            1)))
}

private func lookAtMatrix(
    eye: SIMD3<Float>,
    target: SIMD3<Float>,
    up: SIMD3<Float>) -> simd_float4x4
{
    let forward = simd_normalize(target - eye)
    let right = simd_normalize(simd_cross(forward, up))
    let correctedUp = simd_cross(right, forward)
    return simd_float4x4(columns: (
        SIMD4<Float>(right.x, correctedUp.x, -forward.x, 0),
        SIMD4<Float>(right.y, correctedUp.y, -forward.y, 0),
        SIMD4<Float>(right.z, correctedUp.z, -forward.z, 0),
        SIMD4<Float>(
            -simd_dot(right, eye),
            -simd_dot(correctedUp, eye),
            simd_dot(forward, eye),
            1)))
}

final class Renderer: NSObject, MTKViewDelegate {
    let device: MTLDevice
    var performance: PerformanceModel

    private let commandQueue: MTLCommandQueue
    private let scenePipeline: MTLRenderPipelineState
    private let shadowPipeline: MTLRenderPipelineState
    private let depthState: MTLDepthStencilState
    private let shadowDepthState: MTLDepthStencilState
    private let shadowSampler: MTLSamplerState
    private let shadowMap: MTLTexture
    private let vertexBuffer: MTLBuffer
    private let vertexCount: Int

    private let startTime = CACurrentMediaTime()
    private var previousFrameTime = CACurrentMediaTime()
    private var smoothedFrameTime = 1.0 / 60.0
    private var smoothedCPUTime = 0.0
    private var smoothedGPUTime = 0.0
    private var framesSincePublish = 0
    private var framesSinceResolutionAdjustment = 0
    private var renderScale: CGFloat = 1.0
    private var nativeDrawableSize = CGSize.zero

    private var cameraYaw: Float = 0.42
    private var cameraPitch: Float = 0.34
    private var cameraDistance: Float = 27.0
    private var lastInteractionTime = 0.0

    init(performance: PerformanceModel) {
        guard let device = MTLCreateSystemDefaultDevice() else {
            fatalError("Metal is not available on this device")
        }
        guard let commandQueue = device.makeCommandQueue() else {
            fatalError("Could not create Metal command queue")
        }
        guard let library = device.makeDefaultLibrary(),
              let sceneVertex = library.makeFunction(name: "sceneVertex"),
              let sceneFragment = library.makeFunction(name: "sceneFragment"),
              let shadowVertex = library.makeFunction(name: "shadowVertex") else {
            fatalError("Could not load Metal renderer shaders")
        }

        let sceneDescriptor = MTLRenderPipelineDescriptor()
        sceneDescriptor.label = "Milestone 1 Scene"
        sceneDescriptor.vertexFunction = sceneVertex
        sceneDescriptor.fragmentFunction = sceneFragment
        sceneDescriptor.colorAttachments[0].pixelFormat = .bgra8Unorm
        sceneDescriptor.depthAttachmentPixelFormat = .depth32Float

        let shadowDescriptor = MTLRenderPipelineDescriptor()
        shadowDescriptor.label = "Milestone 1 Shadow Map"
        shadowDescriptor.vertexFunction = shadowVertex
        shadowDescriptor.depthAttachmentPixelFormat = .depth32Float

        do {
            scenePipeline = try device.makeRenderPipelineState(descriptor: sceneDescriptor)
            shadowPipeline = try device.makeRenderPipelineState(descriptor: shadowDescriptor)
        } catch {
            fatalError("Could not create Metal pipelines: \(error)")
        }

        let depthDescriptor = MTLDepthStencilDescriptor()
        depthDescriptor.depthCompareFunction = .lessEqual
        depthDescriptor.isDepthWriteEnabled = true
        guard let depthState = device.makeDepthStencilState(descriptor: depthDescriptor) else {
            fatalError("Could not create depth state")
        }
        self.depthState = depthState

        let shadowDepthDescriptor = MTLDepthStencilDescriptor()
        shadowDepthDescriptor.depthCompareFunction = .less
        shadowDepthDescriptor.isDepthWriteEnabled = true
        guard let shadowDepthState = device.makeDepthStencilState(descriptor: shadowDepthDescriptor) else {
            fatalError("Could not create shadow depth state")
        }
        self.shadowDepthState = shadowDepthState

        let samplerDescriptor = MTLSamplerDescriptor()
        samplerDescriptor.minFilter = .linear
        samplerDescriptor.magFilter = .linear
        samplerDescriptor.sAddressMode = .clampToEdge
        samplerDescriptor.tAddressMode = .clampToEdge
        samplerDescriptor.compareFunction = .lessEqual
        guard let shadowSampler = device.makeSamplerState(descriptor: samplerDescriptor) else {
            fatalError("Could not create shadow sampler")
        }
        self.shadowSampler = shadowSampler

        let shadowTextureDescriptor = MTLTextureDescriptor.texture2DDescriptor(
            pixelFormat: .depth32Float,
            width: 2048,
            height: 2048,
            mipmapped: false)
        shadowTextureDescriptor.usage = [.renderTarget, .shaderRead]
        shadowTextureDescriptor.storageMode = .private
        guard let shadowMap = device.makeTexture(descriptor: shadowTextureDescriptor) else {
            fatalError("Could not create shadow map")
        }
        shadowMap.label = "Directional Shadow Map"
        self.shadowMap = shadowMap

        let vertices = makeScene()
        vertexCount = vertices.count
        guard let vertexBuffer = device.makeBuffer(
            bytes: vertices,
            length: MemoryLayout<SceneVertex>.stride * vertices.count,
            options: .storageModeShared) else {
            fatalError("Could not create scene vertex buffer")
        }
        vertexBuffer.label = "Original Neon Street Test Scene"
        self.vertexBuffer = vertexBuffer

        self.device = device
        self.commandQueue = commandQueue
        self.performance = performance
        super.init()

        let count = vertexCount
        Task { @MainActor in
            performance.gpuName = device.name
            performance.vertexCount = count
        }
    }

    @objc func handlePan(_ gesture: UIPanGestureRecognizer) {
        let translation = gesture.translation(in: gesture.view)
        cameraYaw -= Float(translation.x) * 0.005
        cameraPitch = min(max(cameraPitch + Float(translation.y) * 0.004, 0.08), 1.15)
        gesture.setTranslation(.zero, in: gesture.view)
        lastInteractionTime = CACurrentMediaTime()
    }

    @objc func handlePinch(_ gesture: UIPinchGestureRecognizer) {
        cameraDistance = min(max(cameraDistance / Float(gesture.scale), 12.0), 48.0)
        gesture.scale = 1.0
        lastInteractionTime = CACurrentMediaTime()
    }

    @objc func handleDoubleTap(_ gesture: UITapGestureRecognizer) {
        cameraYaw = 0.42
        cameraPitch = 0.34
        cameraDistance = 27.0
        lastInteractionTime = CACurrentMediaTime()
    }

    func mtkView(_ view: MTKView, drawableSizeWillChange size: CGSize) {
        updateNativeDrawableSize(for: view)
    }

    func draw(in view: MTKView) {
        let frameStart = CACurrentMediaTime()
        let frameTime = max(frameStart - previousFrameTime, 0.0001)
        previousFrameTime = frameStart
        smoothedFrameTime = smoothedFrameTime * 0.92 + frameTime * 0.08
        framesSincePublish += 1
        framesSinceResolutionAdjustment += 1

        updateNativeDrawableSize(for: view)
        adjustDynamicResolution(in: view)

        if frameStart - lastInteractionTime > 4.0 {
            cameraYaw += Float(frameTime) * 0.045
        }

        guard let drawable = view.currentDrawable,
              let renderPassDescriptor = view.currentRenderPassDescriptor,
              let commandBuffer = commandQueue.makeCommandBuffer() else {
            return
        }
        commandBuffer.label = "Milestone 1 Frame"

        let aspect = Float(max(view.drawableSize.width, 1) / max(view.drawableSize.height, 1))
        let target = SIMD3<Float>(0, 3.2, 0)
        let cameraPosition = target + SIMD3<Float>(
            sin(cameraYaw) * cos(cameraPitch),
            sin(cameraPitch),
            cos(cameraYaw) * cos(cameraPitch)) * cameraDistance
        let viewMatrix = lookAtMatrix(eye: cameraPosition, target: target, up: SIMD3<Float>(0, 1, 0))
        let projection = perspectiveMatrix(
            fieldOfViewY: 58.0 * Float.pi / 180.0,
            aspectRatio: aspect,
            nearPlane: 0.1,
            farPlane: 180.0)

        let lightDirection = simd_normalize(SIMD3<Float>(-0.45, 0.82, 0.35))
        let lightEye = lightDirection * 55.0
        let lightView = lookAtMatrix(eye: lightEye, target: SIMD3<Float>(0, 0, 0), up: SIMD3<Float>(0, 1, 0))
        let lightProjection = orthographicMatrix(
            left: -42, right: 42, bottom: -42, top: 42, nearPlane: 1, farPlane: 115)

        var uniforms = SceneUniforms(
            viewProjection: projection * viewMatrix,
            lightViewProjection: lightProjection * lightView,
            cameraPosition: SIMD4<Float>(cameraPosition, 1),
            lightDirection: SIMD4<Float>(lightDirection, 0),
            lightColor: SIMD4<Float>(1.25, 1.08, 0.88, 1),
            ambientColor: SIMD4<Float>(0.20, 0.27, 0.42, 1),
            fog: SIMD4<Float>(0.025, 0.045, 0.09, 0.008))

        let shadowPass = MTLRenderPassDescriptor()
        shadowPass.depthAttachment.texture = shadowMap
        shadowPass.depthAttachment.loadAction = .clear
        shadowPass.depthAttachment.storeAction = .store
        shadowPass.depthAttachment.clearDepth = 1.0

        if let shadowEncoder = commandBuffer.makeRenderCommandEncoder(descriptor: shadowPass) {
            shadowEncoder.label = "Shadow Pass"
            shadowEncoder.setRenderPipelineState(shadowPipeline)
            shadowEncoder.setDepthStencilState(shadowDepthState)
            shadowEncoder.setCullMode(.back)
            shadowEncoder.setVertexBuffer(vertexBuffer, offset: 0, index: 0)
            shadowEncoder.setVertexBytes(
                &uniforms,
                length: MemoryLayout<SceneUniforms>.stride,
                index: 1)
            shadowEncoder.drawPrimitives(type: .triangle, vertexStart: 0, vertexCount: vertexCount)
            shadowEncoder.endEncoding()
        }

        if let encoder = commandBuffer.makeRenderCommandEncoder(descriptor: renderPassDescriptor) {
            encoder.label = "Neon Street Scene"
            encoder.setRenderPipelineState(scenePipeline)
            encoder.setDepthStencilState(depthState)
            encoder.setCullMode(.back)
            encoder.setVertexBuffer(vertexBuffer, offset: 0, index: 0)
            encoder.setVertexBytes(
                &uniforms,
                length: MemoryLayout<SceneUniforms>.stride,
                index: 1)
            encoder.setFragmentBytes(
                &uniforms,
                length: MemoryLayout<SceneUniforms>.stride,
                index: 1)
            encoder.setFragmentTexture(shadowMap, index: 0)
            encoder.setFragmentSamplerState(shadowSampler, index: 0)
            encoder.drawPrimitives(type: .triangle, vertexStart: 0, vertexCount: vertexCount)
            encoder.endEncoding()
        }

        commandBuffer.addCompletedHandler { [weak self] buffer in
            guard let self else { return }
            let gpuTime = max(buffer.gpuEndTime - buffer.gpuStartTime, 0)
            if gpuTime > 0 {
                self.smoothedGPUTime = self.smoothedGPUTime == 0
                    ? gpuTime
                    : self.smoothedGPUTime * 0.9 + gpuTime * 0.1
            }
        }
        commandBuffer.present(drawable)
        commandBuffer.commit()

        let cpuTime = CACurrentMediaTime() - frameStart
        smoothedCPUTime = smoothedCPUTime == 0 ? cpuTime : smoothedCPUTime * 0.9 + cpuTime * 0.1

        if framesSincePublish >= 15 {
            framesSincePublish = 0
            publish(size: view.drawableSize)
        }
    }

    private func updateNativeDrawableSize(for view: MTKView) {
        let scale = view.window?.screen.nativeScale ?? 2.0
        let size = CGSize(
            width: max(view.bounds.width * scale, 1),
            height: max(view.bounds.height * scale, 1))
        if size != nativeDrawableSize {
            nativeDrawableSize = size
            applyRenderScale(to: view)
        }
    }

    private func adjustDynamicResolution(in view: MTKView) {
        guard framesSinceResolutionAdjustment >= 45 else { return }
        framesSinceResolutionAdjustment = 0

        let frameMilliseconds = smoothedFrameTime * 1000.0
        var nextScale = renderScale
        if frameMilliseconds > 18.0 {
            nextScale -= 0.05
        } else if frameMilliseconds < 13.7 {
            nextScale += 0.025
        }
        nextScale = min(max(nextScale, 0.55), 1.0)
        if nextScale != renderScale {
            renderScale = nextScale
            applyRenderScale(to: view)
        }
    }

    private func applyRenderScale(to view: MTKView) {
        guard nativeDrawableSize.width > 0, nativeDrawableSize.height > 0 else { return }
        view.drawableSize = CGSize(
            width: max((nativeDrawableSize.width * renderScale).rounded(), 1),
            height: max((nativeDrawableSize.height * renderScale).rounded(), 1))
    }

    private func publish(size: CGSize) {
        let fps = 1.0 / smoothedFrameTime
        let frameMilliseconds = smoothedFrameTime * 1000.0
        let cpuMilliseconds = smoothedCPUTime * 1000.0
        let gpuMilliseconds = smoothedGPUTime * 1000.0
        let width = Double(size.width)
        let height = Double(size.height)
        let scale = Double(renderScale)
        let count = vertexCount

        Task { @MainActor in
            performance.framesPerSecond = fps
            performance.frameTimeMilliseconds = frameMilliseconds
            performance.cpuTimeMilliseconds = cpuMilliseconds
            performance.gpuTimeMilliseconds = gpuMilliseconds
            performance.drawableWidth = width
            performance.drawableHeight = height
            performance.renderScale = scale
            performance.vertexCount = count
        }
    }
}
