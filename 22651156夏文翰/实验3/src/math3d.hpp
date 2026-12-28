#pragma once

#include <algorithm>
#include <cmath>

namespace gm {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kDegToRad = kPi / 180.0f;

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct Vec4 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 0.0f;
};

struct Mat3 {
    float m[9] = {
        1.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 1.0f
    };
};

struct Mat4 {
    float m[16] = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };
};

inline Vec2 operator+(Vec2 a, Vec2 b) { return {a.x + b.x, a.y + b.y}; }
inline Vec2 operator-(Vec2 a, Vec2 b) { return {a.x - b.x, a.y - b.y}; }
inline Vec2 operator*(Vec2 a, float s) { return {a.x * s, a.y * s}; }

inline Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator-(Vec3 a) { return {-a.x, -a.y, -a.z}; }
inline Vec3 operator*(Vec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline Vec3 operator*(float s, Vec3 a) { return {a.x * s, a.y * s, a.z * s}; }
inline Vec3 operator/(Vec3 a, float s) { return {a.x / s, a.y / s, a.z / s}; }
inline Vec3 &operator+=(Vec3 &a, Vec3 b) { a.x += b.x; a.y += b.y; a.z += b.z; return a; }
inline Vec3 &operator-=(Vec3 &a, Vec3 b) { a.x -= b.x; a.y -= b.y; a.z -= b.z; return a; }

inline float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

inline Vec3 cross(Vec3 a, Vec3 b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

inline float length_sq(Vec3 v) { return dot(v, v); }
inline float length(Vec3 v) { return std::sqrt(length_sq(v)); }

inline Vec3 normalize(Vec3 v) {
    float len = length(v);
    if (len > 1e-8f) {
        return v * (1.0f / len);
    }
    return {0.0f, 0.0f, 0.0f};
}

inline Vec3 min_v(Vec3 a, Vec3 b) {
    return {std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)};
}

inline Vec3 max_v(Vec3 a, Vec3 b) {
    return {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)};
}

inline Mat4 mat4_identity() {
    return Mat4{};
}

inline Mat4 mat4_mul(const Mat4 &a, const Mat4 &b) {
    Mat4 r{};
    for (int i = 0; i < 16; ++i) r.m[i] = 0.0f;
    for (int c = 0; c < 4; ++c) {
        for (int row = 0; row < 4; ++row) {
            r.m[c * 4 + row] =
                a.m[0 * 4 + row] * b.m[c * 4 + 0] +
                a.m[1 * 4 + row] * b.m[c * 4 + 1] +
                a.m[2 * 4 + row] * b.m[c * 4 + 2] +
                a.m[3 * 4 + row] * b.m[c * 4 + 3];
        }
    }
    return r;
}

inline Mat4 mat4_translate(Vec3 t) {
    Mat4 r = mat4_identity();
    r.m[12] = t.x;
    r.m[13] = t.y;
    r.m[14] = t.z;
    return r;
}

inline Mat4 mat4_scale(Vec3 s) {
    Mat4 r{};
    for (int i = 0; i < 16; ++i) r.m[i] = 0.0f;
    r.m[0] = s.x;
    r.m[5] = s.y;
    r.m[10] = s.z;
    r.m[15] = 1.0f;
    return r;
}

inline Mat4 mat4_rotate_x(float rad) {
    float c = std::cos(rad);
    float s = std::sin(rad);
    Mat4 r = mat4_identity();
    r.m[5] = c;
    r.m[6] = s;
    r.m[9] = -s;
    r.m[10] = c;
    return r;
}

inline Mat4 mat4_rotate_y(float rad) {
    float c = std::cos(rad);
    float s = std::sin(rad);
    Mat4 r = mat4_identity();
    r.m[0] = c;
    r.m[2] = -s;
    r.m[8] = s;
    r.m[10] = c;
    return r;
}

inline Mat4 mat4_rotate_z(float rad) {
    float c = std::cos(rad);
    float s = std::sin(rad);
    Mat4 r = mat4_identity();
    r.m[0] = c;
    r.m[1] = s;
    r.m[4] = -s;
    r.m[5] = c;
    return r;
}

inline Mat4 mat4_perspective(float fovy_rad, float aspect, float znear, float zfar) {
    float a = (aspect > 1e-4f) ? aspect : 1.0f;
    float f = 1.0f / std::tan(fovy_rad * 0.5f);
    Mat4 r{};
    for (int i = 0; i < 16; ++i) r.m[i] = 0.0f;
    r.m[0] = f / a;
    r.m[5] = f;
    r.m[10] = (zfar + znear) / (znear - zfar);
    r.m[11] = -1.0f;
    r.m[14] = (2.0f * zfar * znear) / (znear - zfar);
    return r;
}

inline Mat4 mat4_ortho(float left, float right, float bottom, float top, float znear, float zfar) {
    Mat4 r{};
    for (int i = 0; i < 16; ++i) r.m[i] = 0.0f;
    r.m[0] = 2.0f / (right - left);
    r.m[5] = 2.0f / (top - bottom);
    r.m[10] = -2.0f / (zfar - znear);
    r.m[12] = -(right + left) / (right - left);
    r.m[13] = -(top + bottom) / (top - bottom);
    r.m[14] = -(zfar + znear) / (zfar - znear);
    r.m[15] = 1.0f;
    return r;
}

inline Mat4 mat4_look_at(Vec3 eye, Vec3 target, Vec3 up) {
    Vec3 f = normalize(target - eye);
    Vec3 s = normalize(cross(f, up));
    Vec3 u = cross(s, f);
    Mat4 r = mat4_identity();
    r.m[0] = s.x;  r.m[4] = s.y;  r.m[8]  = s.z;
    r.m[1] = u.x;  r.m[5] = u.y;  r.m[9]  = u.z;
    r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z;
    r.m[12] = -dot(s, eye);
    r.m[13] = -dot(u, eye);
    r.m[14] = dot(f, eye);
    return r;
}

inline Vec4 mat4_mul_vec4(const Mat4 &m, Vec4 v) {
    return {
        m.m[0] * v.x + m.m[4] * v.y + m.m[8]  * v.z + m.m[12] * v.w,
        m.m[1] * v.x + m.m[5] * v.y + m.m[9]  * v.z + m.m[13] * v.w,
        m.m[2] * v.x + m.m[6] * v.y + m.m[10] * v.z + m.m[14] * v.w,
        m.m[3] * v.x + m.m[7] * v.y + m.m[11] * v.z + m.m[15] * v.w
    };
}

inline Vec3 mat4_mul_point(const Mat4 &m, Vec3 p) {
    Vec4 r = mat4_mul_vec4(m, {p.x, p.y, p.z, 1.0f});
    if (std::fabs(r.w) > 1e-8f) {
        return {r.x / r.w, r.y / r.w, r.z / r.w};
    }
    return {r.x, r.y, r.z};
}

inline Vec3 mat4_mul_dir(const Mat4 &m, Vec3 d) {
    Vec4 r = mat4_mul_vec4(m, {d.x, d.y, d.z, 0.0f});
    return {r.x, r.y, r.z};
}

inline Vec3 mat3_mul_vec3(const Mat3 &m, Vec3 v) {
    return {
        m.m[0] * v.x + m.m[3] * v.y + m.m[6] * v.z,
        m.m[1] * v.x + m.m[4] * v.y + m.m[7] * v.z,
        m.m[2] * v.x + m.m[5] * v.y + m.m[8] * v.z
    };
}

inline Mat3 mat4_normal_matrix(const Mat4 &model) {
    // Upper-left 3x3: columns are c0=(m0,m1,m2), c1=(m4,m5,m6), c2=(m8,m9,m10).
    // Inverse-transpose in column-major has columns equal to cofactors / det.
    const float a00 = model.m[0], a01 = model.m[4], a02 = model.m[8];
    const float a10 = model.m[1], a11 = model.m[5], a12 = model.m[9];
    const float a20 = model.m[2], a21 = model.m[6], a22 = model.m[10];

    const float c00 = a11 * a22 - a12 * a21;
    const float c01 = -(a10 * a22 - a12 * a20);
    const float c02 = a10 * a21 - a11 * a20;

    const float c10 = -(a01 * a22 - a02 * a21);
    const float c11 = a00 * a22 - a02 * a20;
    const float c12 = -(a00 * a21 - a01 * a20);

    const float c20 = a01 * a12 - a02 * a11;
    const float c21 = -(a00 * a12 - a02 * a10);
    const float c22 = a00 * a11 - a01 * a10;

    const float det = a00 * c00 + a01 * c01 + a02 * c02;
    if (std::fabs(det) < 1e-10f) {
        return Mat3{};
    }
    const float inv = 1.0f / det;
    // Column-major storage of cofactor matrix divided by det (= inverse transpose):
    // row i, col j -> index j*3 + i -> c_{i,j} * inv
    Mat3 r{};
    r.m[0] = c00 * inv; r.m[3] = c01 * inv; r.m[6] = c02 * inv;
    r.m[1] = c10 * inv; r.m[4] = c11 * inv; r.m[7] = c12 * inv;
    r.m[2] = c20 * inv; r.m[5] = c21 * inv; r.m[8] = c22 * inv;
    return r;
}

}  // namespace gm
