import Metal
import MetalKit
import SwiftUI

/// Draws one decoded real game texture with Metal. RGBA data is uploaded as
/// rgba8Unorm; BC7 blocks are uploaded natively as bc7_rgbaUnorm.
struct RealTexturePreviewView: UIViewRepresentable {
    let preview: RealTexturePreview

    func makeCoordinator() -> Coordinator { Coordinator() }

    func makeUIView(context: Context) -> MTKView {
        let view = MTKView()
        view.device = context.coordinator.device
        view.delegate = context.coordinator
        view.colorPixelFormat = .bgra8Unorm
        view.clearColor = MTLClearColor(red: 0.02, green: 0.02, blue: 0.03, alpha: 1)
        view.preferredFramesPerSecond = 30
        view.isPaused = false
        view.enableSetNeedsDisplay = false
        context.coordinator.setPreview(preview)
        return view
    }

    func updateUIView(_ uiView: MTKView, context: Context) {
        context.coordinator.setPreview(preview)
    }

    final class Coordinator: NSObject, MTKViewDelegate {
        let device = MTLCreateSystemDefaultDevice()
        private var queue: MTLCommandQueue?
        private var pipeline: MTLRenderPipelineState?
        private var texture: MTLTexture?
        private var currentKey: String?

        override init() {
            super.init()
            guard let device else { return }
            queue = device.makeCommandQueue()
            let source = """
            #include <metal_stdlib>
            using namespace metal;
            struct VertexOut { float4 position [[position]]; float2 uv; };
            vertex VertexOut textureVertex(uint id [[vertex_id]]) {
                float2 positions[4] = {float2(-1,-1), float2(1,-1), float2(-1,1), float2(1,1)};
                float2 uvs[4] = {float2(0,1), float2(1,1), float2(0,0), float2(1,0)};
                VertexOut out;
                out.position = float4(positions[id], 0, 1);
                out.uv = uvs[id];
                return out;
            }
            fragment float4 textureFragment(VertexOut in [[stage_in]],
                                            texture2d<float> image [[texture(0)]]) {
                constexpr sampler linearSampler(mag_filter::linear, min_filter::linear);
                return image.sample(linearSampler, in.uv);
            }
            """
            guard let library = try? device.makeLibrary(source: source, options: nil),
                  let vertex = library.makeFunction(name: "textureVertex"),
                  let fragment = library.makeFunction(name: "textureFragment")
            else { return }
            let descriptor = MTLRenderPipelineDescriptor()
            descriptor.vertexFunction = vertex
            descriptor.fragmentFunction = fragment
            descriptor.colorAttachments[0].pixelFormat = .bgra8Unorm
            pipeline = try? device.makeRenderPipelineState(descriptor: descriptor)
        }

        func setPreview(_ preview: RealTexturePreview) {
            let key = "\(preview.archivePath)#\(preview.entryIndex)#\(preview.hashHex)"
            guard key != currentKey, let device else { return }
            currentKey = key
            texture = nil

            let descriptor = MTLTextureDescriptor.texture2DDescriptor(
                pixelFormat: preview.bc7Data != nil ? .bc7_rgbaUnorm : .rgba8Unorm,
                width: preview.width,
                height: preview.height,
                mipmapped: false)
            descriptor.usage = .shaderRead
            descriptor.storageMode = .shared
            guard let created = device.makeTexture(descriptor: descriptor) else {
                return
            }
            if let bc7 = preview.bc7Data {
                let bytesPerRow = ((preview.width + 3) / 4) * 16
                bc7.withUnsafeBytes { buffer in
                    created.replace(
                        region: MTLRegionMake2D(0, 0, preview.width, preview.height),
                        mipmapLevel: 0,
                        withBytes: buffer.baseAddress!,
                        bytesPerRow: bytesPerRow)
                }
            } else if let rgba = preview.rgbaData {
                rgba.withUnsafeBytes { buffer in
                    created.replace(
                        region: MTLRegionMake2D(0, 0, preview.width, preview.height),
                        mipmapLevel: 0,
                        withBytes: buffer.baseAddress!,
                        bytesPerRow: preview.width * 4)
                }
            } else {
                return
            }
            texture = created
        }

        func mtkView(_ view: MTKView, drawableSizeWillChange size: CGSize) {}

        func draw(in view: MTKView) {
            guard let queue, let pipeline, let texture,
                  let descriptor = view.currentRenderPassDescriptor,
                  let drawable = view.currentDrawable,
                  let commandBuffer = queue.makeCommandBuffer(),
                  let encoder = commandBuffer.makeRenderCommandEncoder(descriptor: descriptor)
            else { return }
            encoder.setRenderPipelineState(pipeline)
            encoder.setFragmentTexture(texture, index: 0)
            encoder.drawPrimitives(type: .triangleStrip, vertexStart: 0, vertexCount: 4)
            encoder.endEncoding()
            commandBuffer.present(drawable)
            commandBuffer.commit()
        }
    }
}
