#include <metal_stdlib>
using namespace metal;

struct SceneVertex {
    float3 position;
    float3 normal;
    float4 color;
    float4 material; // roughness, metalness, emissive strength, unused
};

struct SceneUniforms {
    float4x4 viewProjection;
    float4x4 lightViewProjection;
    float4 cameraPosition;
    float4 lightDirection; // direction toward the light
    float4 lightColor;
    float4 ambientColor;
    float4 fog; // rgb color, density
    float4 environment; // night factor, wetness, elapsed time, unused
};

struct VertexOutput {
    float4 position [[position]];
    float3 worldPosition;
    float3 normal;
    float4 color;
    float4 material;
    float4 shadowPosition;
};

vertex VertexOutput sceneVertex(
    const device SceneVertex* vertices [[buffer(0)]],
    constant SceneUniforms& uniforms [[buffer(1)]],
    uint vertexID [[vertex_id]])
{
    SceneVertex input = vertices[vertexID];
    VertexOutput output;
    output.position = uniforms.viewProjection * float4(input.position, 1.0);
    output.worldPosition = input.position;
    output.normal = input.normal;
    output.color = input.color;
    output.material = input.material;
    output.shadowPosition = uniforms.lightViewProjection * float4(input.position, 1.0);
    return output;
}

vertex float4 shadowVertex(
    const device SceneVertex* vertices [[buffer(0)]],
    constant SceneUniforms& uniforms [[buffer(1)]],
    uint vertexID [[vertex_id]])
{
    return uniforms.lightViewProjection * float4(vertices[vertexID].position, 1.0);
}

static float shadowVisibility(
    float4 shadowPosition,
    float3 normal,
    float3 lightDirection,
    depth2d<float> shadowMap,
    sampler shadowSampler)
{
    float3 projected = shadowPosition.xyz / shadowPosition.w;
    float2 uv = projected.xy * 0.5 + 0.5;
    uv.y = 1.0 - uv.y;

    if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0 || projected.z > 1.0) {
        return 1.0;
    }

    float bias = max(0.0015 * (1.0 - dot(normal, lightDirection)), 0.00035);
    float referenceDepth = projected.z - bias;
    float2 texelSize = 1.0 / float2(shadowMap.get_width(), shadowMap.get_height());
    float visibility = 0.0;

    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            float2 offset = float2(float(x), float(y)) * texelSize;
            visibility += shadowMap.sample_compare(shadowSampler, uv + offset, referenceDepth);
        }
    }
    return visibility / 9.0;
}

fragment float4 sceneFragment(
    VertexOutput input [[stage_in]],
    constant SceneUniforms& uniforms [[buffer(1)]],
    depth2d<float> shadowMap [[texture(0)]],
    sampler shadowSampler [[sampler(0)]])
{
    float3 normal = normalize(input.normal);
    float3 lightDirection = normalize(uniforms.lightDirection.xyz);
    float3 viewDirection = normalize(uniforms.cameraPosition.xyz - input.worldPosition);
    float3 halfway = normalize(lightDirection + viewDirection);

    float roughness = clamp(input.material.x, 0.05, 1.0);
    float metalness = clamp(input.material.y, 0.0, 1.0);
    float emissiveStrength = max(input.material.z, 0.0);

    float diffuseAmount = max(dot(normal, lightDirection), 0.0);
    float specularPower = mix(180.0, 10.0, roughness);
    float specularAmount = pow(max(dot(normal, halfway), 0.0), specularPower);
    float fresnel = pow(1.0 - max(dot(normal, viewDirection), 0.0), 5.0);
    float visibility = shadowVisibility(
        input.shadowPosition, normal, lightDirection, shadowMap, shadowSampler);

    float3 albedo = input.color.rgb;
    float3 diffuse = albedo * diffuseAmount * (1.0 - metalness * 0.75);
    float3 specularColor = mix(float3(0.04), albedo, metalness);
    float wetness = clamp(uniforms.environment.y, 0.0, 1.0);
    float3 specular = specularColor * specularAmount * (0.35 + fresnel) * (1.0 + wetness * 0.8);
    float3 direct = (diffuse + specular) * uniforms.lightColor.rgb * visibility;
    float3 ambient = albedo * uniforms.ambientColor.rgb;
    float nightBoost = 1.0 + clamp(uniforms.environment.x, 0.0, 1.0) * 0.85;
    float3 emissive = albedo * emissiveStrength * nightBoost;
    float3 color = ambient + direct + emissive;

    float distanceToCamera = length(uniforms.cameraPosition.xyz - input.worldPosition);
    float fogFactor = 1.0 - exp(-distanceToCamera * uniforms.fog.w);
    color = mix(color, uniforms.fog.rgb, clamp(fogFactor, 0.0, 0.82));

    // Gentle filmic-style roll-off; the drawable is not HDR.
    color = color / (color + 0.72);
    return float4(pow(color, float3(0.92)), 1.0);
}

struct RainVertexOutput {
    float4 position [[position]];
    float4 color;
};

vertex RainVertexOutput rainVertex(
    const device SceneVertex* vertices [[buffer(0)]],
    constant SceneUniforms& uniforms [[buffer(1)]],
    uint vertexID [[vertex_id]])
{
    SceneVertex input = vertices[vertexID];
    RainVertexOutput output;
    output.position = uniforms.viewProjection * float4(input.position, 1.0);
    output.color = input.color;
    return output;
}

fragment float4 rainFragment(RainVertexOutput input [[stage_in]])
{
    return input.color;
}
