#ifndef MATH3D_H
#define MATH3D_H

#include <stdbool.h>

#define PI_F 3.14159265358979323846f
#define DEG2RAD (PI_F / 180.0f)

typedef struct { float x, y, z; } Vec3;
typedef struct { float x, y, z, w; } Vec4;
typedef struct { float m[16]; } Mat4;
typedef struct { float m[9]; } Mat3;

Vec3 vec3(float x, float y, float z);
Vec3 vec3_add(Vec3 a, Vec3 b);
Vec3 vec3_sub(Vec3 a, Vec3 b);
Vec3 vec3_scale(Vec3 v, float s);
float vec3_dot(Vec3 a, Vec3 b);
Vec3 vec3_cross(Vec3 a, Vec3 b);
float vec3_len(Vec3 v);
Vec3 vec3_norm(Vec3 v);

Mat4 mat4_identity(void);
Mat4 mat4_mul(Mat4 a, Mat4 b);
Mat4 mat4_translate(Vec3 t);
Mat4 mat4_scale(Vec3 s);
Mat4 mat4_rotate_x(float rad);
Mat4 mat4_rotate_y(float rad);
Mat4 mat4_rotate_z(float rad);
Mat4 mat4_perspective(float fovy_rad, float aspect, float znear, float zfar);
Mat4 mat4_look_at(Vec3 eye, Vec3 target, Vec3 up);
Vec4 mat4_mul_vec4(Mat4 m, Vec4 v);
bool mat4_inverse(Mat4 in, Mat4 *out);
Mat3 mat4_normal_matrix(Mat4 model);

#endif
