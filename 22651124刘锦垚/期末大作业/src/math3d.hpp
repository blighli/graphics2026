#pragma once
#include <algorithm>
#include <cmath>

constexpr float pi = 3.14159265358979323846f;
constexpr float radians(float x) { return x * pi / 180.0f; }

struct Vec3 {
    float x = 0, y = 0, z = 0;
    Vec3 operator+(Vec3 b) const { return {x+b.x, y+b.y, z+b.z}; }
    Vec3 operator-(Vec3 b) const { return {x-b.x, y-b.y, z-b.z}; }
    Vec3 operator*(float a) const { return {x*a, y*a, z*a}; }
};

inline float dot(Vec3 a, Vec3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}
inline float length(Vec3 v) { return std::sqrt(dot(v, v)); }
inline Vec3 unit(Vec3 v) {
    float len = length(v);
    return len > 0 ? v * (1.f/len) : Vec3{};
}

// OpenGL 列主序，使用列向量，A * B * p 先做 B 再做 A。
struct Mat4 {
    float m[16] = {1,0,0,0,  0,1,0,0,  0,0,1,0,  0,0,0,1};
    Mat4 operator*(const Mat4& b) const {
        Mat4 out;
        for (int c=0; c<4; ++c)
            for (int r=0; r<4; ++r) {
                float f = 0;
                for (int k=0; k<4; ++k) f += m[k*4+r] * b.m[c*4+k];
                out.m[c*4+r] = f;
            }
        return out;
    }
    Vec3 point(Vec3 v) const {
        return {m[0]*v.x+m[4]*v.y+m[8]*v.z+m[12],
                m[1]*v.x+m[5]*v.y+m[9]*v.z+m[13],
                m[2]*v.x+m[6]*v.y+m[10]*v.z+m[14]};
    }
};

inline Mat4 translate(Vec3 v) {
    Mat4 t;
    t.m[12] = v.x; t.m[13] = v.y; t.m[14] = v.z;
    return t;
}
inline Mat4 scale(float k) {
    Mat4 t;
    t.m[0] = t.m[5] = t.m[10] = k;
    return t;
}
inline Mat4 aroundZ(Vec3 pivot, float a) {
    float c = std::cos(a), s = std::sin(a);
    Mat4 r{{c,s,0,0, -s,c,0,0, 0,0,1,0, 0,0,0,1}};
    return translate(pivot) * r * translate(pivot * -1);
}
inline Mat4 lookAt(Vec3 eye, Vec3 at, Vec3 worldUp = {0,1,0}) {
    Vec3 f = unit(at-eye), r = unit(cross(f, worldUp)), u = cross(r, f);
    return {{r.x, u.x, -f.x, 0,
             r.y, u.y, -f.y, 0,
             r.z, u.z, -f.z, 0,
             -dot(r,eye), -dot(u,eye), dot(f,eye), 1}};
}
inline Mat4 perspective(float fovy, float aspect, float zn, float zf) {
    float y = 1 / std::tan(fovy*.5f);
    return {{y/aspect,0,0,0,   0,y,0,0,   0,0,(zf+zn)/(zn-zf),-1,
             0,0,2*zf*zn/(zn-zf),0}};
}
inline Mat4 ortho(float halfWidth, float zn, float zf) {
    float s = 1.f/halfWidth;
    return {{s,0,0,0, 0,s,0,0, 0,0,2/(zn-zf),0, 0,0,(zf+zn)/(zn-zf),1}};
}

constexpr Vec3 X{1,0,0}, Y{0,1,0}, Z{0,0,1};
inline Vec3 operator-(Vec3 p) { return p*(-1); }
inline Vec3 operator/(Vec3 v,float k) { return v*(1.f/k); }
inline Vec3 operator*(float k,Vec3 v) { return v*k; }
inline Vec3& operator+=(Vec3& a,Vec3 b) { a=a+b; return a; }
inline float clamp01(float v) { return std::clamp(v,0.f,1.f); }
inline float mix(float a, float b, float t) { return a+(b-a)*t; }
inline Vec3 mix(Vec3 a,Vec3 b,float t) { return a+(b-a)*t; }
inline float smooth(float a,float b,float v) {
    float t=clamp01((v-a)/(b-a)); return t*t*(3.f-2.f*t);
}
inline Mat4 basis(Vec3 o,Vec3 x,Vec3 y,Vec3 z) {
    return {{x.x,x.y,x.z,0, y.x,y.y,y.z,0, z.x,z.y,z.z,0, o.x,o.y,o.z,1}};
}
inline Mat4 yawMatrix(float angle) {
    float c=std::cos(angle),s=std::sin(angle);
    return basis({}, {c,0,-s}, Y, {s,0,c});
}
inline Mat4 spinX(float angle) {
    float c=std::cos(angle),s=std::sin(angle);
    return basis({}, X, {0,c,s}, {0,-s,c});
}
inline Vec3 dir(const Mat4& m, Vec3 p) { return m.point(p)-m.point({}); }
