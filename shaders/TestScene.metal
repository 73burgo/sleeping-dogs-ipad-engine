#include <metal_stdlib>
using namespace metal;

struct VertexOutput {
    float4 position [[position]];
    float3 color;
};

vertex VertexOutput testSceneVertex(
    uint vertexID [[vertex_id]],
    constant float& elapsed [[buffer(0)]],
    constant float& aspect [[buffer(1)]])
{
    const float2 positions[3] = {
        float2(0.0, 0.62),
        float2(-0.58, -0.48),
        float2(0.58, -0.48)
    };

    const float3 colors[3] = {
        float3(0.15, 0.75, 1.0),
        float3(1.0, 0.25, 0.35),
        float3(1.0, 0.78, 0.18)
    };

    float angle = elapsed * 0.65;
    float2 rotation = float2(cos(angle), sin(angle));
    float2 point = positions[vertexID];
    float2 rotated = float2(
        point.x * rotation.x - point.y * rotation.y,
        point.x * rotation.y + point.y * rotation.x);

    if (aspect > 1.0) {
        rotated.x /= aspect;
    } else if (aspect > 0.0) {
        rotated.y *= aspect;
    }

    VertexOutput output;
    output.position = float4(rotated, 0.0, 1.0);
    output.color = colors[vertexID];
    return output;
}

fragment float4 testSceneFragment(VertexOutput input [[stage_in]]) {
    return float4(input.color, 1.0);
}
