#pragma once

#include <algorithm>
#include <cmath>

struct Vec3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    Vec3 operator+(const Vec3& rhs) const { return {x + rhs.x, y + rhs.y, z + rhs.z}; }
    Vec3 operator-(const Vec3& rhs) const { return {x - rhs.x, y - rhs.y, z - rhs.z}; }
    Vec3 operator*(float value) const { return {x * value, y * value, z * value}; }
    Vec3& operator+=(const Vec3& rhs) { x += rhs.x; y += rhs.y; z += rhs.z; return *this; }
};

inline float dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline float length(const Vec3& value) { return std::sqrt(dot(value, value)); }
inline Vec3 normalize(const Vec3& value) {
    const float magnitude = length(value);
    return magnitude > 1.0e-6f ? value * (1.0f / magnitude) : Vec3{};
}

struct Mat4 {
    float m[16]{};
    static Mat4 identity() {
        Mat4 result;
        result.m[0] = result.m[5] = result.m[10] = result.m[15] = 1.0f;
        return result;
    }
};

inline Mat4 operator*(const Mat4& a, const Mat4& b) {
    Mat4 result;
    for (int column = 0; column < 4; ++column) {
        for (int row = 0; row < 4; ++row) {
            for (int k = 0; k < 4; ++k) {
                result.m[column * 4 + row] += a.m[k * 4 + row] * b.m[column * 4 + k];
            }
        }
    }
    return result;
}

inline Mat4 perspective(float fovRadians, float aspect, float nearPlane, float farPlane) {
    Mat4 result{};
    const float scale = 1.0f / std::tan(fovRadians * 0.5f);
    result.m[0] = scale / aspect;
    result.m[5] = scale;
    result.m[10] = (farPlane + nearPlane) / (nearPlane - farPlane);
    result.m[11] = -1.0f;
    result.m[14] = (2.0f * farPlane * nearPlane) / (nearPlane - farPlane);
    return result;
}

inline Mat4 lookAt(const Vec3& eye, const Vec3& target, const Vec3& worldUp) {
    const Vec3 forward = normalize(target - eye);
    const Vec3 side = normalize(cross(forward, worldUp));
    const Vec3 up = cross(side, forward);
    Mat4 result = Mat4::identity();
    result.m[0] = side.x; result.m[4] = side.y; result.m[8] = side.z;
    result.m[1] = up.x; result.m[5] = up.y; result.m[9] = up.z;
    result.m[2] = -forward.x; result.m[6] = -forward.y; result.m[10] = -forward.z;
    result.m[12] = -dot(side, eye);
    result.m[13] = -dot(up, eye);
    result.m[14] = dot(forward, eye);
    return result;
}
