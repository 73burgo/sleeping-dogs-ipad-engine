import Metal
import MetalKit
import SwiftUI
import UIKit

@MainActor
final class PerformanceModel: ObservableObject {
    @Published var gpuName = "Metal device"
    @Published var framesPerSecond = 0.0
    @Published var frameTimeMilliseconds = 0.0
    @Published var drawableWidth = 0.0
    @Published var drawableHeight = 0.0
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
        view.clearColor = MTLClearColor(red: 0.015, green: 0.025, blue: 0.055, alpha: 1.0)
        view.preferredFramesPerSecond = 60
        view.enableSetNeedsDisplay = false
        view.isPaused = false
        return view
    }

    func updateUIView(_ uiView: MTKView, context: Context) {
        context.coordinator.performance = performance
    }
}

final class Renderer: NSObject, MTKViewDelegate {
    let device: MTLDevice
    var performance: PerformanceModel

    private let commandQueue: MTLCommandQueue
    private let pipelineState: MTLRenderPipelineState
    private let startTime = CACurrentMediaTime()
    private var previousFrameTime = CACurrentMediaTime()
    private var smoothedFrameTime = 1.0 / 60.0
    private var framesSincePublish = 0

    init(performance: PerformanceModel) {
        guard let device = MTLCreateSystemDefaultDevice() else {
            fatalError("Metal is not available on this device")
        }
        guard let commandQueue = device.makeCommandQueue() else {
            fatalError("Could not create Metal command queue")
        }
        guard let library = device.makeDefaultLibrary(),
              let vertexFunction = library.makeFunction(name: "testSceneVertex"),
              let fragmentFunction = library.makeFunction(name: "testSceneFragment") else {
            fatalError("Could not load Metal test scene shaders")
        }

        let descriptor = MTLRenderPipelineDescriptor()
        descriptor.label = "Milestone 0 Test Scene"
        descriptor.vertexFunction = vertexFunction
        descriptor.fragmentFunction = fragmentFunction
        descriptor.colorAttachments[0].pixelFormat = .bgra8Unorm
        descriptor.depthAttachmentPixelFormat = .depth32Float

        do {
            pipelineState = try device.makeRenderPipelineState(descriptor: descriptor)
        } catch {
            fatalError("Could not create Metal pipeline: \(error)")
        }

        self.device = device
        self.commandQueue = commandQueue
        self.performance = performance
        super.init()

        Task { @MainActor in
            performance.gpuName = device.name
        }
    }

    func mtkView(_ view: MTKView, drawableSizeWillChange size: CGSize) {
        publish(size: size)
    }

    func draw(in view: MTKView) {
        let now = CACurrentMediaTime()
        let frameTime = max(now - previousFrameTime, 0.0001)
        previousFrameTime = now
        smoothedFrameTime = smoothedFrameTime * 0.92 + frameTime * 0.08
        framesSincePublish += 1

        if framesSincePublish >= 15 {
            framesSincePublish = 0
            publish(size: view.drawableSize)
        }

        guard let drawable = view.currentDrawable,
              let renderPassDescriptor = view.currentRenderPassDescriptor,
              let commandBuffer = commandQueue.makeCommandBuffer(),
              let encoder = commandBuffer.makeRenderCommandEncoder(descriptor: renderPassDescriptor) else {
            return
        }

        var elapsed = Float(now - startTime)
        var aspect = Float(max(view.drawableSize.width, 1) / max(view.drawableSize.height, 1))

        encoder.label = "Milestone 0 Triangle"
        encoder.setRenderPipelineState(pipelineState)
        encoder.setVertexBytes(&elapsed, length: MemoryLayout<Float>.stride, index: 0)
        encoder.setVertexBytes(&aspect, length: MemoryLayout<Float>.stride, index: 1)
        encoder.drawPrimitives(type: .triangle, vertexStart: 0, vertexCount: 3)
        encoder.endEncoding()

        commandBuffer.present(drawable)
        commandBuffer.commit()
    }

    private func publish(size: CGSize) {
        let fps = 1.0 / smoothedFrameTime
        let milliseconds = smoothedFrameTime * 1000.0
        let width = Double(size.width)
        let height = Double(size.height)

        Task { @MainActor in
            performance.framesPerSecond = fps
            performance.frameTimeMilliseconds = milliseconds
            performance.drawableWidth = width
            performance.drawableHeight = height
        }
    }
}
