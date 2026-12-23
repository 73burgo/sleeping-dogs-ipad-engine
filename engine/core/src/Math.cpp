#include "sdie/Math.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace sdie {

Vec3 Vec3::operator+(Vec3 other) const noexcept {
    return {x + other.x, y + other.y, z + other.z};
}

Vec3 Vec3::operator-(Vec3 other) const noexcept {
    return {x - other.x, y - other.y, z - other.z};
}

Vec3 Vec3::operator*(float scale) const noexcept {
    return {x * scale, y * scale, z * scale};
}

float dot(Vec3 left, Vec3 right) noexcept {
    return left.x * right.x + left.y * right.y + left.z * right.z;
}

Vec3 cross(Vec3 left, Vec3 right) noexcept {
    return {
        left.y * right.z - left.z * right.y,
        left.z * right.x - left.x * right.z,
        left.x * right.y - left.y * right.x,
    };
}

float length(Vec3 value) noexcept {
    return std::sqrt(dot(value, value));
}

Vec3 normalize(Vec3 value) noexcept {
    const float magnitude = length(value);
    if (magnitude <= 0.000001F) {
        return {};
    }
    return value * (1.0F / magnitude);
}

Mat4 Mat4::identity() noexcept {
    Mat4 result;
    result.elements = {
        1.0F, 0.0F, 0.0F, 0.0F,
        0.0F, 1.0F, 0.0F, 0.0F,
        0.0F, 0.0F, 1.0F, 0.0F,
        0.0F, 0.0F, 0.0F, 1.0F,
    };
    return result;
}

Mat4 Mat4::perspective(float verticalFieldOfViewRadians,
                       float aspectRatio,
                       float nearPlane,
                       float farPlane) noexcept {
    Mat4 result;
    const float safeAspect = std::max(aspectRatio, 0.01F);
    const float safeNear = std::max(nearPlane, 0.001F);
    const float safeFar = std::max(farPlane, safeNear + 0.001F);
    const float focalLength = 1.0F / std::tan(verticalFieldOfViewRadians * 0.5F);

    result.elements[0] = focalLength / safeAspect;
    result.elements[5] = focalLength;
    result.elements[10] = safeFar / (safeNear - safeFar);
    result.elements[11] = -1.0F;
    result.elements[14] = (safeFar * safeNear) / (safeNear - safeFar);
    return result;
}

Mat4 Mat4::orthographic(float left,
                        float right,
                        float bottom,
                        float top,
                        float nearPlane,
                        float farPlane) noexcept {
    Mat4 result = identity();
    result.elements[0] = 2.0F / (right - left);
    result.elements[5] = 2.0F / (top - bottom);
    result.elements[10] = 1.0F / (nearPlane - farPlane);
    result.elements[12] = -(right + left) / (right - left);
    result.elements[13] = -(top + bottom) / (top - bottom);
    result.elements[14] = nearPlane / (nearPlane - farPlane);
    return result;
}

Mat4 Mat4::lookAt(Vec3 eye, Vec3 target, Vec3 up) noexcept {
    const Vec3 forward = normalize(target - eye);
    const Vec3 right = normalize(cross(forward, up));
    const Vec3 correctedUp = cross(right, forward);

    Mat4 result = identity();
    result.elements[0] = right.x;
    result.elements[1] = correctedUp.x;
    result.elements[2] = -forward.x;
    result.elements[4] = right.y;
    result.elements[5] = correctedUp.y;
    result.elements[6] = -forward.y;
    result.elements[8] = right.z;
    result.elements[9] = correctedUp.z;
    result.elements[10] = -forward.z;
    result.elements[12] = -dot(right, eye);
    result.elements[13] = -dot(correctedUp, eye);
    result.elements[14] = dot(forward, eye);
    return result;
}

Mat4 Mat4::translation(Vec3 offset) noexcept {
    Mat4 result = identity();
    result.elements[12] = offset.x;
    result.elements[13] = offset.y;
    result.elements[14] = offset.z;
    return result;
}

Mat4 Mat4::rotationY(float radians) noexcept {
    Mat4 result = identity();
    const float cosine = std::cos(radians);
    const float sine = std::sin(radians);
    result.elements[0] = cosine;
    result.elements[2] = -sine;
    result.elements[8] = sine;
    result.elements[10] = cosine;
    return result;
}

Mat4 Mat4::scale(Vec3 factors) noexcept {
    Mat4 result = identity();
    result.elements[0] = factors.x;
    result.elements[5] = factors.y;
    result.elements[10] = factors.z;
    return result;
}

Mat4 Mat4::operator*(const Mat4& other) const noexcept {
    Mat4 result;
    for (int column = 0; column < 4; ++column) {
        for (int row = 0; row < 4; ++row) {
            float value = 0.0F;
            for (int index = 0; index < 4; ++index) {
                value += elements[static_cast<std::size_t>(index * 4 + row)] *
                         other.elements[static_cast<std::size_t>(column * 4 + index)];
            }
            result.elements[static_cast<std::size_t>(column * 4 + row)] = value;
        }
    }
    return result;
}

Vec3 Mat4::transformPoint(Vec3 point) const noexcept {
    const float x = elements[0] * point.x + elements[4] * point.y + elements[8] * point.z + elements[12];
    const float y = elements[1] * point.x + elements[5] * point.y + elements[9] * point.z + elements[13];
    const float z = elements[2] * point.x + elements[6] * point.y + elements[10] * point.z + elements[14];
    const float w = elements[3] * point.x + elements[7] * point.y + elements[11] * point.z + elements[15];
    if (std::abs(w) <= 0.000001F) {
        return {x, y, z};
    }
    return {x / w, y / w, z / w};
}

} // namespace sdie
