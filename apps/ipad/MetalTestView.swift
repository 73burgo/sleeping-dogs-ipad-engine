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
    @Published var loadedCellCount = 0
    @Published var nearCellCount = 0
    @Published var mediumCellCount = 0
    @Published var farCellCount = 0
    @Published var drawCallCount = 0
    @Published var targetCell = "0, 0"
    @Published var timeOfDay = "20:30"
    @Published var weather = "Clear"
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

        let orbitPan = UIPanGestureRecognizer(
            target: context.coordinator,
            action: #selector(Renderer.handleOrbitPan(_:)))
        orbitPan.minimumNumberOfTouches = 1
        orbitPan.maximumNumberOfTouches = 1
        view.addGestureRecognizer(orbitPan)

        let movePan = UIPanGestureRecognizer(
            target: context.coordinator,
            action: #selector(Renderer.handleMovePan(_:)))
        movePan.minimumNumberOfTouches = 2
        movePan.maximumNumberOfTouches = 2
        movePan.delegate = context.coordinator
        view.addGestureRecognizer(movePan)

        let pinch = UIPinchGestureRecognizer(
            target: context.coordinator,
            action: #selector(Renderer.handlePinch(_:)))
        pinch.delegate = context.coordinator
        view.addGestureRecognizer(pinch)

        let tripleTap = UITapGestureRecognizer(
            target: context.coordinator,
            action: #selector(Renderer.handleTripleTap(_:)))
        tripleTap.numberOfTapsRequired = 3
        view.addGestureRecognizer(tripleTap)

        let doubleTap = UITapGestureRecognizer(
            target: context.coordinator,
            action: #selector(Renderer.handleDoubleTap(_:)))
        doubleTap.numberOfTapsRequired = 2
        doubleTap.require(toFail: tripleTap)
        view.addGestureRecognizer(doubleTap)

        let longPress = UILongPressGestureRecognizer(
            target: context.coordinator,
            action: #selector(Renderer.handleLongPress(_:)))
        longPress.minimumPressDuration = 0.55
        view.addGestureRecognizer(longPress)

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
    var environment: SIMD4<Float> // night factor, wetness, elapsed time, unused
}

private struct CellCoord: Hashable {
    var x: Int
    var z: Int
}

private enum LevelOfDetail: Int {
    case near
    case medium
    case far
}

private enum Weather: Int, CaseIterable {
    case clear
    case rain
    case fog

    var label: String {
        switch self {
        case .clear: return "Clear"
        case .rain: return "Rain"
        case .fog: return "Fog"
        }
    }

    var fogDensity: Float {
        switch self {
        case .clear: return 0.0045
        case .rain: return 0.0095
        case .fog: return 0.028
        }
    }

    var wetness: Float {
        switch self {
        case .clear: return 0.0
        case .rain: return 1.0
        case .fog: return 0.35
        }
    }
}

private struct LoadedCell {
    var buffer: MTLBuffer
    var vertexCount: Int
    var lod: LevelOfDetail
}

private struct DeterministicRandom {
    private var state: UInt64

    init(seed: UInt64) {
        state = seed == 0 ? 0x9E3779B97F4A7C15 : seed
    }

    mutating func nextUInt64() -> UInt64 {
        state ^= state >> 12
        state ^= state << 25
        state ^= state >> 27
        return state &* 0x2545F4914F6CDD1D
    }

    mutating func nextFloat() -> Float {
        Float(nextUInt64() >> 40) / Float(1 << 24)
    }

    mutating func nextInt(upperBound: Int) -> Int {
        guard upperBound > 0 else { return 0 }
        return Int(nextUInt64() % UInt64(upperBound))
    }

    mutating func range(_ minimum: Float, _ maximum: Float) -> Float {
        minimum + nextFloat() * (maximum - minimum)
    }
}

private func cellSeed(_ coord: CellCoord, salt: UInt64) -> UInt64 {
    var value = UInt64(bitPattern: Int64(coord.x)) &* 0x9E3779B97F4A7C15
    value ^= UInt64(bitPattern: Int64(coord.z)) &* 0xC2B2AE3D27D4EB4F
    value ^= salt &* 0x165667B19E3779F9
    value ^= value >> 29
    value &*= 0xBF58476D1CE4E5B9
    value ^= value >> 32
    return value
}

private struct MeshBuilder {
    private(set) var vertices: [SceneVertex] = []

    mutating func addTriangle(
        _ a: SIMD3<Float>,
        _ b: SIMD3<Float>,
        _ c: SIMD3<Float>,
        color: SIMD4<Float>,
        material: SIMD4<Float>)
    {
        let normal = simd_normalize(simd_cross(b - a, c - a))
        for point in [a, b, c] {
            vertices.append(SceneVertex(
                position: point,
                normal: normal,
                color: color,
                material: material))
        }
    }

    mutating func addQuad(
        _ a: SIMD3<Float>,
        _ b: SIMD3<Float>,
        _ c: SIMD3<Float>,
        _ d: SIMD3<Float>,
        color: SIMD4<Float>,
        material: SIMD4<Float>)
    {
        addTriangle(a, b, c, color: color, material: material)
        addTriangle(a, c, d, color: color, material: material)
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

        addQuad(p001, p101, p111, p011, color: color, material: material)
        addQuad(p100, p000, p010, p110, color: color, material: material)
        addQuad(p101, p100, p110, p111, color: color, material: material)
        addQuad(p000, p001, p011, p010, color: color, material: material)
        addQuad(p011, p111, p110, p010, color: color, material: material)
        addQuad(p000, p100, p101, p001, color: color, material: material)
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
        let topCenter = SIMD3<Float>(center.x, topY, center.z)
        for segment in 0..<segments {
            let angle0 = Float(segment) / Float(segments) * Float.pi * 2.0
            let angle1 = Float(segment + 1) / Float(segments) * Float.pi * 2.0
            let a = SIMD3<Float>(center.x + cos(angle0) * radius, bottomY, center.z + sin(angle0) * radius)
            let b = SIMD3<Float>(center.x + cos(angle1) * radius, bottomY, center.z + sin(angle1) * radius)
            let c = SIMD3<Float>(b.x, topY, b.z)
            let d = SIMD3<Float>(a.x, topY, a.z)
            addQuad(a, b, c, d, color: color, material: material)
            addTriangle(topCenter, d, c, color: color, material: material)
        }
    }
}

private let asphaltColor = SIMD4<Float>(0.035, 0.045, 0.065, 1.0)
private let sidewalkColor = SIMD4<Float>(0.17, 0.19, 0.21, 1.0)
private let roadPaintColor = SIMD4<Float>(0.82, 0.84, 0.78, 1.0)
private let neonCyan = SIMD4<Float>(0.05, 0.85, 1.0, 1.0)
private let neonPink = SIMD4<Float>(1.0, 0.12, 0.55, 1.0)
private let neonOrange = SIMD4<Float>(1.0, 0.48, 0.08, 1.0)
private let warmWindowColor = SIMD4<Float>(1.0, 0.72, 0.32, 1.0)
private let coolWindowColor = SIMD4<Float>(0.35, 0.75, 1.0, 1.0)
private let darkWindowColor = SIMD4<Float>(0.025, 0.045, 0.07, 1.0)

private func addCar(
    to mesh: inout MeshBuilder,
    center: SIMD3<Float>,
    color: SIMD4<Float>,
    alongX: Bool,
    detailed: Bool)
{
    let bodySize = alongX ? SIMD3<Float>(4.35, 0.72, 1.85) : SIMD3<Float>(1.85, 0.72, 4.35)
    let cabinSize = alongX ? SIMD3<Float>(2.15, 0.62, 1.62) : SIMD3<Float>(1.62, 0.62, 2.15)
    mesh.addBox(
        center: center + SIMD3<Float>(0, 0.62, 0),
        size: bodySize,
        color: color,
        material: SIMD4<Float>(0.24, 0.55, 0.0, 0.0))
    mesh.addBox(
        center: center + SIMD3<Float>(0, 1.22, 0),
        size: cabinSize,
        color: SIMD4<Float>(0.035, 0.09, 0.14, 1),
        material: SIMD4<Float>(0.16, 0.35, 0.12, 0.0))

    guard detailed else { return }
    for longitudinal in [-1.45, 1.45] as [Float] {
        for lateral in [-0.82, 0.82] as [Float] {
            let offset = alongX
                ? SIMD3<Float>(longitudinal, 0.36, lateral)
                : SIMD3<Float>(lateral, 0.36, longitudinal)
            mesh.addBox(
                center: center + offset,
                size: SIMD3<Float>(0.72, 0.72, 0.72),
                color: SIMD4<Float>(0.012, 0.012, 0.015, 1),
                material: SIMD4<Float>(0.92, 0.0, 0.0, 0.0))
        }
    }
    let frontOffset = alongX ? SIMD3<Float>(2.2, 0.72, 0) : SIMD3<Float>(0, 0.72, 2.2)
    let rearOffset = alongX ? SIMD3<Float>(-2.2, 0.72, 0) : SIMD3<Float>(0, 0.72, -2.2)
    let lightSize = alongX ? SIMD3<Float>(0.08, 0.22, 1.45) : SIMD3<Float>(1.45, 0.22, 0.08)
    mesh.addBox(
        center: center + frontOffset,
        size: lightSize,
        color: warmWindowColor,
        material: SIMD4<Float>(0.25, 0.0, 2.2, 0.0))
    mesh.addBox(
        center: center + rearOffset,
        size: lightSize,
        color: SIMD4<Float>(1.0, 0.05, 0.08, 1),
        material: SIMD4<Float>(0.25, 0.0, 1.8, 0.0))
}

private func addBuilding(
    to mesh: inout MeshBuilder,
    center: SIMD3<Float>,
    size: SIMD3<Float>,
    color: SIMD4<Float>,
    signColor: SIMD4<Float>,
    lod: LevelOfDetail,
    random: inout DeterministicRandom)
{
    mesh.addBox(
        center: SIMD3<Float>(center.x, size.y * 0.5, center.z),
        size: size,
        color: color,
        material: SIMD4<Float>(0.88, 0.02, 0.0, 0.0))

    // Roof parapet and rooftop unit keep silhouettes readable from above.
    mesh.addBox(
        center: SIMD3<Float>(center.x, size.y + 0.18, center.z),
        size: SIMD3<Float>(size.x + 0.25, 0.36, size.z + 0.25),
        color: color * SIMD4<Float>(0.72, 0.72, 0.78, 1.0),
        material: SIMD4<Float>(0.9, 0.0, 0.0, 0.0))
    if lod != .far {
        mesh.addBox(
            center: SIMD3<Float>(center.x + size.x * 0.18, size.y + 0.75, center.z - size.z * 0.15),
            size: SIMD3<Float>(2.2, 1.1, 1.8),
            color: SIMD4<Float>(0.16, 0.18, 0.20, 1),
            material: SIMD4<Float>(0.65, 0.35, 0.0, 0.0))
    }

    let faceXSign: Float = center.x > 0 ? -1.0 : 1.0
    let faceZSign: Float = center.z > 0 ? -1.0 : 1.0
    let facadeX = center.x + faceXSign * (size.x * 0.5 + 0.04)
    let facadeZ = center.z + faceZSign * (size.z * 0.5 + 0.04)
    let floors = max(3, Int(size.y / 2.35))

    if lod == .far {
        var floor = 1
        while floor < floors {
            let y = 1.6 + Float(floor) * 2.35
            mesh.addBox(
                center: SIMD3<Float>(facadeX, y, center.z),
                size: SIMD3<Float>(0.08, 0.55, size.z * 0.72),
                color: warmWindowColor,
                material: SIMD4<Float>(0.35, 0.1, 0.55, 0.0))
            mesh.addBox(
                center: SIMD3<Float>(center.x, y, facadeZ),
                size: SIMD3<Float>(size.x * 0.72, 0.55, 0.08),
                color: coolWindowColor,
                material: SIMD4<Float>(0.35, 0.1, 0.45, 0.0))
            floor += 3
        }
    } else {
        let columns = lod == .near ? 4 : 2
        for floor in 0..<floors {
            let y = 1.65 + Float(floor) * 2.35
            for column in 0..<columns {
                let fraction = columns == 1 ? 0.5 : Float(column) / Float(columns - 1)
                let lit = random.nextFloat() > 0.28
                let windowColor = lit
                    ? (random.nextFloat() > 0.72 ? coolWindowColor : warmWindowColor)
                    : darkWindowColor
                let material = SIMD4<Float>(0.28, 0.25, lit ? 0.85 : 0.0, 0.0)
                mesh.addBox(
                    center: SIMD3<Float>(
                        facadeX,
                        y,
                        center.z + (fraction - 0.5) * size.z * 0.68),
                    size: SIMD3<Float>(0.08, 1.05, 1.05),
                    color: windowColor,
                    material: material)
                mesh.addBox(
                    center: SIMD3<Float>(
                        center.x + (fraction - 0.5) * size.x * 0.68,
                        y,
                        facadeZ),
                    size: SIMD3<Float>(1.05, 1.05, 0.08),
                    color: windowColor,
                    material: material)
            }
        }
    }

    // Vertical neon sign on the street-facing corner.
    let signHeight: Float = lod == .far ? 3.2 : 5.2
    mesh.addBox(
        center: SIMD3<Float>(
            facadeX + faceXSign * 0.30,
            3.2 + signHeight * 0.5,
            center.z + faceZSign * size.z * 0.34),
        size: SIMD3<Float>(0.24, signHeight, 0.78),
        color: signColor,
        material: SIMD4<Float>(0.32, 0.0, 2.5, 0.0))

    if lod == .near {
        mesh.addBox(
            center: SIMD3<Float>(facadeX + faceXSign * 0.85, 2.85, center.z),
            size: SIMD3<Float>(1.7, 0.16, size.z * 0.82),
            color: signColor * SIMD4<Float>(0.5, 0.5, 0.5, 1.0),
            material: SIMD4<Float>(0.65, 0.0, 0.35, 0.0))
        mesh.addBox(
            center: SIMD3<Float>(center.x, 2.85, facadeZ + faceZSign * 0.85),
            size: SIMD3<Float>(size.x * 0.82, 0.16, 1.7),
            color: signColor * SIMD4<Float>(0.42, 0.42, 0.42, 1.0),
            material: SIMD4<Float>(0.65, 0.0, 0.28, 0.0))
    }
}

private func addCafeInterior(to mesh: inout MeshBuilder, origin: SIMD3<Float>, lod: LevelOfDetail) {
    let center = origin + SIMD3<Float>(11.0, 0.0, -11.0)
    let wallColor = SIMD4<Float>(0.34, 0.24, 0.18, 1.0)
    let accentWall = SIMD4<Float>(0.10, 0.30, 0.32, 1.0)
    let woodColor = SIMD4<Float>(0.38, 0.22, 0.11, 1.0)
    let floorColor = SIMD4<Float>(0.48, 0.36, 0.24, 1.0)

    // Floor and open storefront. The west and south sides stay open so the
    // camera target can be moved directly into the room.
    mesh.addBox(
        center: center + SIMD3<Float>(0, 0.10, 0),
        size: SIMD3<Float>(13.4, 0.2, 13.4),
        color: floorColor,
        material: SIMD4<Float>(0.55, 0.0, 0.0, 0.0))
    mesh.addBox(
        center: center + SIMD3<Float>(6.55, 2.6, 0),
        size: SIMD3<Float>(0.35, 5.2, 13.4),
        color: accentWall,
        material: SIMD4<Float>(0.85, 0.0, 0.0, 0.0))
    mesh.addBox(
        center: center + SIMD3<Float>(0, 2.6, -6.55),
        size: SIMD3<Float>(13.4, 5.2, 0.35),
        color: wallColor,
        material: SIMD4<Float>(0.85, 0.0, 0.0, 0.0))
    mesh.addBox(
        center: center + SIMD3<Float>(-6.55, 2.6, -4.7),
        size: SIMD3<Float>(0.35, 5.2, 3.8),
        color: wallColor)
    mesh.addBox(
        center: center + SIMD3<Float>(4.7, 2.6, 6.55),
        size: SIMD3<Float>(3.8, 5.2, 0.35),
        color: wallColor)

    // Storefront columns, header, awning and sign.
    for offset in [-6.4, -2.2, 2.2] as [Float] {
        mesh.addBox(
            center: center + SIMD3<Float>(-6.55, 2.45, offset),
            size: SIMD3<Float>(0.32, 4.9, 0.32),
            color: SIMD4<Float>(0.08, 0.10, 0.11, 1),
            material: SIMD4<Float>(0.45, 0.6, 0.0, 0.0))
        mesh.addBox(
            center: center + SIMD3<Float>(offset, 2.45, 6.55),
            size: SIMD3<Float>(0.32, 4.9, 0.32),
            color: SIMD4<Float>(0.08, 0.10, 0.11, 1),
            material: SIMD4<Float>(0.45, 0.6, 0.0, 0.0))
    }
    mesh.addBox(
        center: center + SIMD3<Float>(-6.75, 5.15, 0),
        size: SIMD3<Float>(0.35, 0.85, 13.6),
        color: neonPink,
        material: SIMD4<Float>(0.3, 0.0, 2.6, 0.0))
    mesh.addBox(
        center: center + SIMD3<Float>(0, 5.15, 6.75),
        size: SIMD3<Float>(13.6, 0.85, 0.35),
        color: neonCyan,
        material: SIMD4<Float>(0.3, 0.0, 2.4, 0.0))
    mesh.addBox(
        center: center + SIMD3<Float>(-7.55, 4.55, 0),
        size: SIMD3<Float>(1.9, 0.16, 13.2),
        color: SIMD4<Float>(0.45, 0.08, 0.22, 1),
        material: SIMD4<Float>(0.7, 0.0, 0.25, 0.0))

    // Ceiling beams instead of a closed roof: interior remains visible.
    for offset in [-5.0, -2.5, 0.0, 2.5, 5.0] as [Float] {
        mesh.addBox(
            center: center + SIMD3<Float>(0, 5.35, offset),
            size: SIMD3<Float>(13.2, 0.28, 0.42),
            color: woodColor)
    }

    guard lod != .far else { return }

    // Counter, display case, shelves and menu board.
    mesh.addBox(
        center: center + SIMD3<Float>(4.55, 0.78, -1.2),
        size: SIMD3<Float>(2.0, 1.35, 8.6),
        color: woodColor,
        material: SIMD4<Float>(0.5, 0.05, 0.0, 0.0))
    mesh.addBox(
        center: center + SIMD3<Float>(4.45, 1.58, -1.2),
        size: SIMD3<Float>(2.25, 0.18, 8.9),
        color: SIMD4<Float>(0.72, 0.68, 0.60, 1),
        material: SIMD4<Float>(0.28, 0.1, 0.0, 0.0))
    mesh.addBox(
        center: center + SIMD3<Float>(3.65, 1.05, 2.2),
        size: SIMD3<Float>(0.75, 1.0, 2.6),
        color: coolWindowColor,
        material: SIMD4<Float>(0.18, 0.2, 0.55, 0.0))
    for shelf in 0..<3 {
        let y = 1.7 + Float(shelf) * 1.05
        mesh.addBox(
            center: center + SIMD3<Float>(6.05, y, -1.2),
            size: SIMD3<Float>(0.55, 0.14, 8.4),
            color: woodColor)
        if lod == .near {
            for item in 0..<9 {
                let itemColor = [neonOrange, neonCyan, warmWindowColor, neonPink][(item + shelf) % 4]
                mesh.addBox(
                    center: center + SIMD3<Float>(6.02, y + 0.34, -4.8 + Float(item) * 0.9),
                    size: SIMD3<Float>(0.38, 0.55, 0.48),
                    color: itemColor * SIMD4<Float>(0.65, 0.65, 0.65, 1.0),
                    material: SIMD4<Float>(0.5, 0.0, 0.18, 0.0))
            }
        }
    }
    mesh.addBox(
        center: center + SIMD3<Float>(1.8, 3.75, -6.28),
        size: SIMD3<Float>(5.6, 1.55, 0.14),
        color: SIMD4<Float>(0.025, 0.05, 0.06, 1),
        material: SIMD4<Float>(0.45, 0.0, 0.35, 0.0))
    for row in 0..<3 {
        mesh.addBox(
            center: center + SIMD3<Float>(1.8, 4.18 - Float(row) * 0.42, -6.18),
            size: SIMD3<Float>(4.7 - Float(row) * 0.7, 0.10, 0.06),
            color: row == 0 ? neonOrange : warmWindowColor,
            material: SIMD4<Float>(0.4, 0.0, 1.4, 0.0))
    }

    // Tables, chairs, pendant lights and plants.
    let tablePositions: [SIMD3<Float>] = [
        SIMD3<Float>(-3.8, 0, -3.8),
        SIMD3<Float>(-0.4, 0, -3.6),
        SIMD3<Float>(-3.8, 0, 0.4),
        SIMD3<Float>(-0.4, 0, 0.6),
        SIMD3<Float>(-3.6, 0, 4.2),
        SIMD3<Float>(0.2, 0, 4.3),
    ]
    for table in tablePositions {
        mesh.addCylinder(
            center: center + table + SIMD3<Float>(0, 0.82, 0),
            radius: 0.78,
            height: 0.14,
            segments: lod == .near ? 14 : 8,
            color: SIMD4<Float>(0.68, 0.60, 0.48, 1),
            material: SIMD4<Float>(0.42, 0.05, 0.0, 0.0))
        mesh.addCylinder(
            center: center + table + SIMD3<Float>(0, 0.42, 0),
            radius: 0.10,
            height: 0.78,
            segments: 8,
            color: SIMD4<Float>(0.10, 0.10, 0.11, 1),
            material: SIMD4<Float>(0.45, 0.6, 0.0, 0.0))
        for chairOffset in [
            SIMD3<Float>(-1.15, 0, 0),
            SIMD3<Float>(1.15, 0, 0),
            SIMD3<Float>(0, 0, -1.15),
            SIMD3<Float>(0, 0, 1.15),
        ] {
            mesh.addBox(
                center: center + table + chairOffset + SIMD3<Float>(0, 0.48, 0),
                size: SIMD3<Float>(0.62, 0.14, 0.62),
                color: SIMD4<Float>(0.12, 0.34, 0.36, 1),
                material: SIMD4<Float>(0.65, 0.0, 0.0, 0.0))
            mesh.addBox(
                center: center + table + chairOffset * 1.22 + SIMD3<Float>(0, 0.86, 0),
                size: SIMD3<Float>(0.62, 0.82, 0.14),
                color: SIMD4<Float>(0.10, 0.28, 0.30, 1),
                material: SIMD4<Float>(0.65, 0.0, 0.0, 0.0))
        }
        mesh.addBox(
            center: center + table + SIMD3<Float>(0, 3.55, 0),
            size: SIMD3<Float>(0.08, 1.55, 0.08),
            color: SIMD4<Float>(0.06, 0.06, 0.07, 1))
        mesh.addBox(
            center: center + table + SIMD3<Float>(0, 2.72, 0),
            size: SIMD3<Float>(0.52, 0.34, 0.52),
            color: warmWindowColor,
            material: SIMD4<Float>(0.3, 0.0, 2.3, 0.0))
    }

    if lod == .near {
        for plant in [SIMD3<Float>(-5.6, 0, 5.6), SIMD3<Float>(5.6, 0, 5.6), SIMD3<Float>(-5.6, 0, -5.6)] {
            mesh.addCylinder(
                center: center + plant + SIMD3<Float>(0, 0.42, 0),
                radius: 0.42,
                height: 0.84,
                segments: 10,
                color: SIMD4<Float>(0.42, 0.20, 0.10, 1))
            mesh.addCylinder(
                center: center + plant + SIMD3<Float>(0, 1.25, 0),
                radius: 0.62,
                height: 0.95,
                segments: 9,
                color: SIMD4<Float>(0.08, 0.38, 0.16, 1),
                material: SIMD4<Float>(0.9, 0.0, 0.05, 0.0))
        }
    }
}

private func makeCell(coord: CellCoord, lod: LevelOfDetail) -> [SceneVertex] {
    var mesh = MeshBuilder()
    var random = DeterministicRandom(seed: cellSeed(coord, salt: 17))
    let origin = SIMD3<Float>(Float(coord.x) * 36.0, 0.0, Float(coord.z) * 36.0)

    // Sidewalk base plus a two-axis road grid. Roads line up across cells.
    mesh.addBox(
        center: origin + SIMD3<Float>(0, -0.10, 0),
        size: SIMD3<Float>(36.0, 0.2, 36.0),
        color: sidewalkColor)
    mesh.addBox(
        center: origin + SIMD3<Float>(0, 0.015, 0),
        size: SIMD3<Float>(10.5, 0.07, 36.0),
        color: asphaltColor,
        material: SIMD4<Float>(0.62, 0.0, 0.0, 0.0))
    mesh.addBox(
        center: origin + SIMD3<Float>(0, 0.02, 0),
        size: SIMD3<Float>(36.0, 0.07, 10.5),
        color: asphaltColor,
        material: SIMD4<Float>(0.62, 0.0, 0.0, 0.0))

    if lod != .far {
        for index in -4...4 where abs(index) > 1 {
            let offset = Float(index) * 4.0
            mesh.addBox(
                center: origin + SIMD3<Float>(0, 0.075, offset),
                size: SIMD3<Float>(0.22, 0.04, 2.0),
                color: roadPaintColor,
                material: SIMD4<Float>(0.55, 0.0, 0.06, 0.0))
            mesh.addBox(
                center: origin + SIMD3<Float>(offset, 0.08, 0),
                size: SIMD3<Float>(2.0, 0.04, 0.22),
                color: roadPaintColor,
                material: SIMD4<Float>(0.55, 0.0, 0.06, 0.0))
        }
        for stripe in -3...3 {
            let lateral = Float(stripe) * 1.35
            mesh.addBox(
                center: origin + SIMD3<Float>(lateral, 0.085, 7.3),
                size: SIMD3<Float>(0.82, 0.04, 2.7),
                color: roadPaintColor)
            mesh.addBox(
                center: origin + SIMD3<Float>(lateral, 0.085, -7.3),
                size: SIMD3<Float>(0.82, 0.04, 2.7),
                color: roadPaintColor)
            mesh.addBox(
                center: origin + SIMD3<Float>(7.3, 0.09, lateral),
                size: SIMD3<Float>(2.7, 0.04, 0.82),
                color: roadPaintColor)
            mesh.addBox(
                center: origin + SIMD3<Float>(-7.3, 0.09, lateral),
                size: SIMD3<Float>(2.7, 0.04, 0.82),
                color: roadPaintColor)
        }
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
    let quadrants: [SIMD3<Float>] = [
        SIMD3<Float>(-11.5, 0, -11.5),
        SIMD3<Float>(11.5, 0, -11.5),
        SIMD3<Float>(-11.5, 0, 11.5),
        SIMD3<Float>(11.5, 0, 11.5),
    ]

    for (index, quadrant) in quadrants.enumerated() {
        if coord.x == 0 && coord.z == 0 && index == 1 {
            addCafeInterior(to: &mesh, origin: origin, lod: lod)
            continue
        }
        let width: Float = lod == .far ? 11.5 : random.range(9.5, 12.0)
        let depth: Float = lod == .far ? 11.5 : random.range(9.5, 12.0)
        let height: Float = 10.0 + random.nextFloat() * 19.0
        addBuilding(
            to: &mesh,
            center: origin + quadrant,
            size: SIMD3<Float>(width, height, depth),
            color: buildingColors[random.nextInt(upperBound: buildingColors.count)],
            signColor: signColors[random.nextInt(upperBound: signColors.count)],
            lod: lod,
            random: &random)
    }

    if lod != .far {
        for corner in [
            SIMD3<Float>(-6.1, 0, -6.1),
            SIMD3<Float>(6.1, 0, -6.1),
            SIMD3<Float>(-6.1, 0, 6.1),
            SIMD3<Float>(6.1, 0, 6.1),
        ] {
            mesh.addCylinder(
                center: origin + corner + SIMD3<Float>(0, 2.5, 0),
                radius: 0.09,
                height: 5.0,
                segments: lod == .near ? 10 : 6,
                color: SIMD4<Float>(0.08, 0.10, 0.12, 1),
                material: SIMD4<Float>(0.45, 0.65, 0.0, 0.0))
            mesh.addBox(
                center: origin + corner + SIMD3<Float>(0, 5.05, 0),
                size: SIMD3<Float>(0.46, 0.18, 0.46),
                color: warmWindowColor,
                material: SIMD4<Float>(0.3, 0.0, 2.1, 0.0))
        }
    }

    let carColors: [SIMD4<Float>] = [
        SIMD4<Float>(0.72, 0.06, 0.10, 1),
        SIMD4<Float>(0.05, 0.28, 0.72, 1),
        SIMD4<Float>(0.85, 0.62, 0.08, 1),
        SIMD4<Float>(0.10, 0.55, 0.38, 1),
        SIMD4<Float>(0.62, 0.62, 0.66, 1),
    ]
    let carCount = lod == .near ? 3 : (lod == .medium ? 2 : 1)
    for _ in 0..<carCount {
        let alongX = random.nextFloat() > 0.5
        let lane: Float = random.nextFloat() > 0.5 ? 2.65 : -2.65
        let along = random.range(-14.5, 14.5)
        let position = alongX
            ? origin + SIMD3<Float>(along, 0, lane)
            : origin + SIMD3<Float>(lane, 0, along)
        addCar(
            to: &mesh,
            center: position,
            color: carColors[random.nextInt(upperBound: carColors.count)],
            alongX: alongX,
            detailed: lod == .near)
    }

    if lod == .near {
        for index in 0..<6 {
            let sideX: Float = index % 2 == 0 ? -1.0 : 1.0
            let sideZ: Float = index % 3 == 0 ? -1.0 : 1.0
            mesh.addCylinder(
                center: origin + SIMD3<Float>(
                    sideX * random.range(6.8, 15.5),
                    0.48,
                    sideZ * random.range(6.8, 15.5)),
                radius: 0.36,
                height: 0.96,
                segments: 10,
                color: index % 3 == 0 ? neonOrange * 0.55 : SIMD4<Float>(0.12, 0.28, 0.30, 1),
                material: SIMD4<Float>(0.58, 0.35, 0.0, 0.0))
        }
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

private func mixColor(_ a: SIMD4<Float>, _ b: SIMD4<Float>, _ t: Float) -> SIMD4<Float> {
    a + (b - a) * min(max(t, 0.0), 1.0)
}

private struct EnvironmentState {
    var hour: Float
    var weather: Weather
    var skyColor: SIMD4<Float>
    var lightDirection: SIMD3<Float>
    var lightColor: SIMD4<Float>
    var ambientColor: SIMD4<Float>
    var fogColor: SIMD4<Float>
    var nightFactor: Float
}

final class Renderer: NSObject, MTKViewDelegate, UIGestureRecognizerDelegate {
    let device: MTLDevice
    var performance: PerformanceModel

    private let commandQueue: MTLCommandQueue
    private let scenePipeline: MTLRenderPipelineState
    private let shadowPipeline: MTLRenderPipelineState
    private let rainPipeline: MTLRenderPipelineState
    private let depthState: MTLDepthStencilState
    private let shadowDepthState: MTLDepthStencilState
    private let rainDepthState: MTLDepthStencilState
    private let shadowSampler: MTLSamplerState
    private let shadowMap: MTLTexture
    private let rainBuffer: MTLBuffer
    private let rainOffsets: [SIMD3<Float>]
    private let rainVertexCount: Int

    private let cellSize: Float = 36.0
    private let streamingRadius = 2
    private var loadedCells: [CellCoord: LoadedCell] = [:]
    private var currentCenterCell = CellCoord(x: 0, z: 0)
    private var framesSinceStreamingCheck = 0
    private var lastDrawCallCount = 0

    private let startTime = CACurrentMediaTime()
    private var previousFrameTime = CACurrentMediaTime()
    private var smoothedFrameTime = 1.0 / 60.0
    private var smoothedCPUTime = 0.0
    private var smoothedGPUTime = 0.0
    private var framesSincePublish = 0
    private var framesSinceResolutionAdjustment = 0
    private var renderScale: CGFloat = 1.0
    private var nativeDrawableSize = CGSize.zero

    private var cameraTarget = SIMD3<Float>(0.0, 2.4, 0.0)
    private var cameraYaw: Float = 0.42
    private var cameraPitch: Float = 0.34
    private var cameraDistance: Float = 34.0
    private var lastInteractionTime = 0.0
    private var hourOffset: Float = 0.0
    private var weatherOffset = 0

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
              let shadowVertex = library.makeFunction(name: "shadowVertex"),
              let rainVertex = library.makeFunction(name: "rainVertex"),
              let rainFragment = library.makeFunction(name: "rainFragment") else {
            fatalError("Could not load Metal renderer shaders")
        }

        let sceneDescriptor = MTLRenderPipelineDescriptor()
        sceneDescriptor.label = "Milestone 2 City District"
        sceneDescriptor.vertexFunction = sceneVertex
        sceneDescriptor.fragmentFunction = sceneFragment
        sceneDescriptor.colorAttachments[0].pixelFormat = .bgra8Unorm
        sceneDescriptor.depthAttachmentPixelFormat = .depth32Float

        let shadowDescriptor = MTLRenderPipelineDescriptor()
        shadowDescriptor.label = "Milestone 2 Shadow Map"
        shadowDescriptor.vertexFunction = shadowVertex
        shadowDescriptor.depthAttachmentPixelFormat = .depth32Float

        let rainDescriptor = MTLRenderPipelineDescriptor()
        rainDescriptor.label = "Milestone 2 Rain"
        rainDescriptor.vertexFunction = rainVertex
        rainDescriptor.fragmentFunction = rainFragment
        rainDescriptor.colorAttachments[0].pixelFormat = .bgra8Unorm
        rainDescriptor.colorAttachments[0].isBlendingEnabled = true
        rainDescriptor.colorAttachments[0].rgbBlendOperation = .add
        rainDescriptor.colorAttachments[0].alphaBlendOperation = .add
        rainDescriptor.colorAttachments[0].sourceRGBBlendFactor = .sourceAlpha
        rainDescriptor.colorAttachments[0].destinationRGBBlendFactor = .oneMinusSourceAlpha
        rainDescriptor.colorAttachments[0].sourceAlphaBlendFactor = .one
        rainDescriptor.colorAttachments[0].destinationAlphaBlendFactor = .oneMinusSourceAlpha
        rainDescriptor.depthAttachmentPixelFormat = .depth32Float

        do {
            scenePipeline = try device.makeRenderPipelineState(descriptor: sceneDescriptor)
            shadowPipeline = try device.makeRenderPipelineState(descriptor: shadowDescriptor)
            rainPipeline = try device.makeRenderPipelineState(descriptor: rainDescriptor)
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

        let rainDepthDescriptor = MTLDepthStencilDescriptor()
        rainDepthDescriptor.depthCompareFunction = .lessEqual
        rainDepthDescriptor.isDepthWriteEnabled = false
        guard let rainDepthState = device.makeDepthStencilState(descriptor: rainDepthDescriptor) else {
            fatalError("Could not create rain depth state")
        }
        self.rainDepthState = rainDepthState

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

        var rainRandom = DeterministicRandom(seed: 0x51AB3C9D)
        var offsets: [SIMD3<Float>] = []
        offsets.reserveCapacity(900)
        for _ in 0..<900 {
            offsets.append(SIMD3<Float>(
                rainRandom.range(-24.0, 24.0),
                rainRandom.range(0.0, 28.0),
                rainRandom.range(-24.0, 24.0)))
        }
        rainOffsets = offsets
        rainVertexCount = offsets.count * 2
        guard let rainBuffer = device.makeBuffer(
            length: MemoryLayout<SceneVertex>.stride * rainVertexCount,
            options: .storageModeShared) else {
            fatalError("Could not create rain vertex buffer")
        }
        rainBuffer.label = "Rain Lines"
        self.rainBuffer = rainBuffer

        self.device = device
        self.commandQueue = commandQueue
        self.performance = performance
        super.init()

        updateStreaming(force: true)
        Task { @MainActor in
            performance.gpuName = device.name
        }
    }

    func gestureRecognizer(
        _ gestureRecognizer: UIGestureRecognizer,
        shouldRecognizeSimultaneouslyWith otherGestureRecognizer: UIGestureRecognizer) -> Bool
    {
        (gestureRecognizer is UIPinchGestureRecognizer && otherGestureRecognizer is UIPanGestureRecognizer) ||
        (gestureRecognizer is UIPanGestureRecognizer && otherGestureRecognizer is UIPinchGestureRecognizer)
    }

    @objc func handleOrbitPan(_ gesture: UIPanGestureRecognizer) {
        let translation = gesture.translation(in: gesture.view)
        cameraYaw -= Float(translation.x) * 0.005
        cameraPitch = min(max(cameraPitch + Float(translation.y) * 0.004, -0.02), 1.20)
        gesture.setTranslation(.zero, in: gesture.view)
        lastInteractionTime = CACurrentMediaTime()
    }

    @objc func handleMovePan(_ gesture: UIPanGestureRecognizer) {
        let translation = gesture.translation(in: gesture.view)
        let forward = SIMD3<Float>(-sin(cameraYaw), 0.0, -cos(cameraYaw))
        let right = SIMD3<Float>(cos(cameraYaw), 0.0, -sin(cameraYaw))
        let scale = cameraDistance * 0.0016
        cameraTarget += right * (-Float(translation.x) * scale)
        cameraTarget += forward * (-Float(translation.y) * scale)
        cameraTarget.x = min(max(cameraTarget.x, -108.0), 108.0)
        cameraTarget.z = min(max(cameraTarget.z, -108.0), 108.0)
        cameraTarget.y = 2.4
        gesture.setTranslation(.zero, in: gesture.view)
        lastInteractionTime = CACurrentMediaTime()
    }

    @objc func handlePinch(_ gesture: UIPinchGestureRecognizer) {
        cameraDistance = min(max(cameraDistance / Float(gesture.scale), 4.0), 58.0)
        gesture.scale = 1.0
        lastInteractionTime = CACurrentMediaTime()
    }

    @objc func handleDoubleTap(_ gesture: UITapGestureRecognizer) {
        cameraTarget = SIMD3<Float>(0.0, 2.4, 0.0)
        cameraYaw = 0.42
        cameraPitch = 0.34
        cameraDistance = 34.0
        lastInteractionTime = CACurrentMediaTime()
    }

    @objc func handleTripleTap(_ gesture: UITapGestureRecognizer) {
        weatherOffset += 1
        lastInteractionTime = CACurrentMediaTime()
    }

    @objc func handleLongPress(_ gesture: UILongPressGestureRecognizer) {
        guard gesture.state == .began else { return }
        hourOffset += 12.0
        lastInteractionTime = CACurrentMediaTime()
    }

    func mtkView(_ view: MTKView, drawableSizeWillChange size: CGSize) {
        updateNativeDrawableSize(for: view)
    }

    func draw(in view: MTKView) {
        let frameStart = CACurrentMediaTime()
        let elapsed = Float(frameStart - startTime)
        let frameTime = max(frameStart - previousFrameTime, 0.0001)
        previousFrameTime = frameStart
        smoothedFrameTime = smoothedFrameTime * 0.92 + frameTime * 0.08
        framesSincePublish += 1
        framesSinceResolutionAdjustment += 1
        framesSinceStreamingCheck += 1

        updateNativeDrawableSize(for: view)
        adjustDynamicResolution(in: view)
        updateStreaming(force: false)

        if frameStart - lastInteractionTime > 4.0 {
            cameraYaw += Float(frameTime) * 0.035
        }

        let environment = environmentState(elapsed: elapsed)
        view.clearColor = MTLClearColor(
            red: Double(environment.skyColor.x),
            green: Double(environment.skyColor.y),
            blue: Double(environment.skyColor.z),
            alpha: 1.0)

        guard let drawable = view.currentDrawable,
              let renderPassDescriptor = view.currentRenderPassDescriptor,
              let commandBuffer = commandQueue.makeCommandBuffer() else {
            return
        }
        commandBuffer.label = "Milestone 2 Frame"

        let aspect = Float(max(view.drawableSize.width, 1) / max(view.drawableSize.height, 1))
        let cameraPosition = cameraTarget + SIMD3<Float>(
            sin(cameraYaw) * cos(cameraPitch),
            sin(cameraPitch),
            cos(cameraYaw) * cos(cameraPitch)) * cameraDistance
        let viewMatrix = lookAtMatrix(eye: cameraPosition, target: cameraTarget, up: SIMD3<Float>(0, 1, 0))
        let projection = perspectiveMatrix(
            fieldOfViewY: 58.0 * Float.pi / 180.0,
            aspectRatio: aspect,
            nearPlane: 0.05,
            farPlane: 280.0)

        let lightEye = cameraTarget + environment.lightDirection * 78.0
        let lightView = lookAtMatrix(eye: lightEye, target: cameraTarget, up: SIMD3<Float>(0, 1, 0))
        let lightProjection = orthographicMatrix(
            left: -58, right: 58, bottom: -58, top: 58, nearPlane: 1, farPlane: 170)

        var uniforms = SceneUniforms(
            viewProjection: projection * viewMatrix,
            lightViewProjection: lightProjection * lightView,
            cameraPosition: SIMD4<Float>(cameraPosition, 1),
            lightDirection: SIMD4<Float>(environment.lightDirection, 0),
            lightColor: environment.lightColor,
            ambientColor: environment.ambientColor,
            fog: SIMD4<Float>(
                environment.fogColor.x,
                environment.fogColor.y,
                environment.fogColor.z,
                environment.weather.fogDensity),
            environment: SIMD4<Float>(
                environment.nightFactor,
                environment.weather.wetness,
                elapsed,
                0))

        let cells = loadedCells.values.sorted { $0.lod.rawValue < $1.lod.rawValue }
        var drawCalls = 0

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
            shadowEncoder.setVertexBytes(
                &uniforms,
                length: MemoryLayout<SceneUniforms>.stride,
                index: 1)
            for cell in cells {
                shadowEncoder.setVertexBuffer(cell.buffer, offset: 0, index: 0)
                shadowEncoder.drawPrimitives(type: .triangle, vertexStart: 0, vertexCount: cell.vertexCount)
                drawCalls += 1
            }
            shadowEncoder.endEncoding()
        }

        if let encoder = commandBuffer.makeRenderCommandEncoder(descriptor: renderPassDescriptor) {
            encoder.label = "Streaming City District"
            encoder.setRenderPipelineState(scenePipeline)
            encoder.setDepthStencilState(depthState)
            encoder.setCullMode(.back)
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
            for cell in cells {
                encoder.setVertexBuffer(cell.buffer, offset: 0, index: 0)
                encoder.drawPrimitives(type: .triangle, vertexStart: 0, vertexCount: cell.vertexCount)
                drawCalls += 1
            }

            if environment.weather == .rain {
                updateRainBuffer(elapsed: elapsed)
                encoder.setRenderPipelineState(rainPipeline)
                encoder.setDepthStencilState(rainDepthState)
                encoder.setCullMode(.none)
                encoder.setVertexBuffer(rainBuffer, offset: 0, index: 0)
                encoder.setVertexBytes(
                    &uniforms,
                    length: MemoryLayout<SceneUniforms>.stride,
                    index: 1)
                encoder.drawPrimitives(type: .line, vertexStart: 0, vertexCount: rainVertexCount)
                drawCalls += 1
            }
            encoder.endEncoding()
        }
        lastDrawCallCount = drawCalls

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
            publish(size: view.drawableSize, environment: environment)
        }
    }

    private func cellForTarget() -> CellCoord {
        CellCoord(
            x: Int(floor((cameraTarget.x + cellSize * 0.5) / cellSize)),
            z: Int(floor((cameraTarget.z + cellSize * 0.5) / cellSize)))
    }

    private func lod(for coord: CellCoord) -> LevelOfDetail {
        let centerX = Float(coord.x) * cellSize
        let centerZ = Float(coord.z) * cellSize
        let dx = centerX - cameraTarget.x
        let dz = centerZ - cameraTarget.z
        let distance = sqrt(dx * dx + dz * dz)
        if distance <= cellSize * 1.2 {
            return .near
        }
        if distance <= cellSize * 2.2 {
            return .medium
        }
        return .far
    }

    private func updateStreaming(force: Bool) {
        let center = cellForTarget()
        let centerChanged = center != currentCenterCell
        guard force || centerChanged || framesSinceStreamingCheck >= 30 else { return }
        framesSinceStreamingCheck = 0
        currentCenterCell = center

        var desired: Set<CellCoord> = []
        for z in (center.z - streamingRadius)...(center.z + streamingRadius) {
            for x in (center.x - streamingRadius)...(center.x + streamingRadius) {
                desired.insert(CellCoord(x: x, z: z))
            }
        }

        for coord in Array(loadedCells.keys) where !desired.contains(coord) {
            loadedCells.removeValue(forKey: coord)
        }

        for coord in desired {
            let desiredLOD = lod(for: coord)
            if let existing = loadedCells[coord], existing.lod == desiredLOD {
                continue
            }
            let vertices = makeCell(coord: coord, lod: desiredLOD)
            guard !vertices.isEmpty,
                  let buffer = device.makeBuffer(
                    bytes: vertices,
                    length: MemoryLayout<SceneVertex>.stride * vertices.count,
                    options: .storageModeShared) else {
                continue
            }
            buffer.label = "Cell \(coord.x),\(coord.z) LOD \(desiredLOD.rawValue)"
            loadedCells[coord] = LoadedCell(
                buffer: buffer,
                vertexCount: vertices.count,
                lod: desiredLOD)
        }
    }

    private func environmentState(elapsed: Float) -> EnvironmentState {
        let cycleSeconds: Float = 120.0
        var hour = 20.5 + elapsed * 24.0 / cycleSeconds + hourOffset
        hour = hour.truncatingRemainder(dividingBy: 24.0)
        if hour < 0 {
            hour += 24.0
        }

        let solarAngle = (hour - 6.0) / 12.0 * Float.pi
        let elevation = sin(solarAngle)
        let daylight = min(max((elevation + 0.08) / 0.48, 0.0), 1.0)
        let sunset = exp(-abs(elevation) * 5.5) * (hour > 4.0 && hour < 21.0 ? 1.0 : 0.0)
        let azimuth = hour / 24.0 * Float.pi * 2.0
        let lightDirection = simd_normalize(SIMD3<Float>(
            cos(azimuth) * 0.58,
            max(elevation, 0.20),
            sin(azimuth) * 0.58))

        let weatherIndex = (Int(elapsed / 40.0) + weatherOffset) % Weather.allCases.count
        let weather = Weather.allCases[weatherIndex]

        var sky = mixColor(
            SIMD4<Float>(0.008, 0.016, 0.045, 1.0),
            SIMD4<Float>(0.34, 0.56, 0.82, 1.0),
            daylight)
        sky = mixColor(sky, SIMD4<Float>(0.72, 0.34, 0.18, 1.0), sunset * 0.45)
        if weather == .fog {
            sky = mixColor(sky, SIMD4<Float>(0.48, 0.52, 0.56, 1.0), 0.72)
        } else if weather == .rain {
            sky = mixColor(sky, SIMD4<Float>(0.16, 0.20, 0.26, 1.0), 0.55)
        }

        var light = mixColor(
            SIMD4<Float>(0.16, 0.22, 0.38, 1.0),
            SIMD4<Float>(1.35, 1.22, 1.02, 1.0),
            daylight)
        light = mixColor(light, SIMD4<Float>(1.25, 0.58, 0.30, 1.0), sunset * 0.55)
        if weather != .clear {
            light = light * SIMD4<Float>(0.68, 0.68, 0.72, 1.0)
        }

        let ambient = mixColor(
            SIMD4<Float>(0.10, 0.14, 0.24, 1.0),
            SIMD4<Float>(0.42, 0.48, 0.55, 1.0),
            daylight)

        return EnvironmentState(
            hour: hour,
            weather: weather,
            skyColor: sky,
            lightDirection: lightDirection,
            lightColor: light,
            ambientColor: ambient,
            fogColor: sky,
            nightFactor: 1.0 - daylight)
    }

    private func updateRainBuffer(elapsed: Float) {
        let pointer = rainBuffer.contents().bindMemory(
            to: SceneVertex.self,
            capacity: rainVertexCount)
        let color = SIMD4<Float>(0.62, 0.78, 1.0, 0.38)
        let material = SIMD4<Float>(1.0, 0.0, 0.0, 0.0)
        let normal = SIMD3<Float>(0.0, 1.0, 0.0)

        for (index, offset) in rainOffsets.enumerated() {
            var y = offset.y - elapsed * 19.0
            y = y.truncatingRemainder(dividingBy: 28.0)
            if y < 0 {
                y += 28.0
            }
            let top = SIMD3<Float>(
                cameraTarget.x + offset.x,
                y + 0.4,
                cameraTarget.z + offset.z)
            let bottom = top + SIMD3<Float>(0.32, -1.15, 0.10)
            pointer[index * 2] = SceneVertex(
                position: top,
                normal: normal,
                color: color,
                material: material)
            pointer[index * 2 + 1] = SceneVertex(
                position: bottom,
                normal: normal,
                color: color,
                material: material)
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

    private func publish(size: CGSize, environment: EnvironmentState) {
        let fps = 1.0 / smoothedFrameTime
        let frameMilliseconds = smoothedFrameTime * 1000.0
        let cpuMilliseconds = smoothedCPUTime * 1000.0
        let gpuMilliseconds = smoothedGPUTime * 1000.0
        let width = Double(size.width)
        let height = Double(size.height)
        let scale = Double(renderScale)
        let cells = Array(loadedCells.values)
        let vertexTotal = cells.reduce(0) { $0 + $1.vertexCount }
        let nearCount = cells.filter { $0.lod == .near }.count
        let mediumCount = cells.filter { $0.lod == .medium }.count
        let farCount = cells.filter { $0.lod == .far }.count
        let loadedCount = cells.count
        let drawCalls = lastDrawCallCount
        let center = currentCenterCell
        let hour = Int(environment.hour)
        let minute = Int((environment.hour - Float(hour)) * 60.0)
        let timeText = String(format: "%02d:%02d", hour, minute)
        let weatherText = environment.weather.label

        Task { @MainActor in
            performance.framesPerSecond = fps
            performance.frameTimeMilliseconds = frameMilliseconds
            performance.cpuTimeMilliseconds = cpuMilliseconds
            performance.gpuTimeMilliseconds = gpuMilliseconds
            performance.drawableWidth = width
            performance.drawableHeight = height
            performance.renderScale = scale
            performance.vertexCount = vertexTotal
            performance.loadedCellCount = loadedCount
            performance.nearCellCount = nearCount
            performance.mediumCellCount = mediumCount
            performance.farCellCount = farCount
            performance.drawCallCount = drawCalls
            performance.targetCell = "\(center.x), \(center.z)"
            performance.timeOfDay = timeText
            performance.weather = weatherText
        }
    }
}
