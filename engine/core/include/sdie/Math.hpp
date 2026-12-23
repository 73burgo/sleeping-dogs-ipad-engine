#pragma once

#include <array>

namespace sdie {

struct Vec3 {
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;

    [[nodiscard]] Vec3 operator+(Vec3 other) const noexcept;
    [[nodiscard]] Vec3 operator-(Vec3 other) const noexcept;
    [[nodiscard]] Vec3 operator*(float scale) const noexcept;
};

[[nodiscard]] float dot(Vec3 left, Vec3 right) noexcept;
[[nodiscard]] Vec3 cross(Vec3 left, Vec3 right) noexcept;
[[nodiscard]] float length(Vec3 value) noexcept;
[[nodiscard]] Vec3 normalize(Vec3 value) noexcept;

// Column-major 4x4 matrix, matching Metal/simd_float4x4 memory layout.
struct Mat4 {
    std::array<float, 16> elements{};

    [[nodiscard]] static Mat4 identity() noexcept;
    [[nodiscard]] static Mat4 perspective(float verticalFieldOfViewRadians,
                                          float aspectRatio,
                                          float nearPlane,
                                          float farPlane) noexcept;
    [[nodiscard]] static Mat4 orthographic(float left,
                                           float right,
                                           float bottom,
                                           float top,
                                           float nearPlane,
                                           float farPlane) noexcept;
    [[nodiscard]] static Mat4 lookAt(Vec3 eye, Vec3 target, Vec3 up) noexcept;
    [[nodiscard]] static Mat4 translation(Vec3 offset) noexcept;
    [[nodiscard]] static Mat4 rotationY(float radians) noexcept;
    [[nodiscard]] static Mat4 scale(Vec3 factors) noexcept;

    [[nodiscard]] Mat4 operator*(const Mat4& other) const noexcept;
    [[nodiscard]] Vec3 transformPoint(Vec3 point) const noexcept;
};

} // namespace sdie
