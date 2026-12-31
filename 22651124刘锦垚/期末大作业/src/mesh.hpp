#pragma once
#include "math3d.hpp"
#include <cstdint>
#include <string>
#include <vector>

// 0xMMRRGGBB。最高字节选择着色方式，RGB 是便于调色的 sRGB 值。
using Ink=std::uint32_t;
constexpr Ink metal=1u<<24, enamel=2u<<24, windowLit=3u<<24, glow=4u<<24;
constexpr Ink signage=5u<<24, turf=6u<<24, stone=7u<<24, wood=8u<<24;
constexpr Ink foliage=9u<<24, clouds=10u<<24, lamp=11u<<24;
constexpr Ink cream=0xffebbf, gold=0xf5b845|metal, red=0xb63a30, dark=0x293b40;
constexpr Ink trunk=0x724735|wood, timber=0x945633|wood, brass=0xce8a3c|metal;
constexpr Ink steel=0x697b83|metal, iron=0x26333d|metal, ivory=0xfff5d9;
constexpr Ink glass=0x305e6a|windowLit;
constexpr float sea=-6.f;

struct Point {
    Vec3 p,n;
    Ink color;
    float u=0,v=0;
};
struct RNG {
    uint32_t value;
    float next() {value=1664525u*value+1013904223u;return float(value>>8)/16777216.f;}
    float range(float a,float b) {return mix(a,b,next());}
    int index(int count) {return int(next()*count);}
};

Ink tint(Ink color,float amount);
struct Mesh {
    std::vector<Point> vertices;
    Mat4 local{};
    void point(Vec3 p,Vec3 n,Ink c,float u=0,float v=0);
    void tri(Vec3 a,Vec3 b,Vec3 c,Ink ink);
    void quad(Vec3 a,Vec3 b,Vec3 c,Vec3 d,Ink ink);
    void sign(Vec3 center,Vec3 horizontal,Vec3 up,int row);
    void block(Vec3 p,Vec3 size,Ink ink,Vec3 x=X,Vec3 y=Y,Vec3 z=Z);
    void beam(Vec3 a,Vec3 b,float width,float height,Ink ink,Vec3 up=Y);
    void cone(Vec3 a,Vec3 b,float r1,float r2,Ink ink,int sides=10,bool smooth=false);
    void rod(Vec3 a,Vec3 b,float radius,Ink ink,int sides=10) {cone(a,b,radius,radius,ink,sides,true);}
    void oval(Vec3 p,Vec3 size,Ink ink,int sides=8,int bands=4,float tilt=0);
};
struct Bounds {
    Vec3 center;
    float radius;
};
struct Shape { std::string name; int start,count; Bounds bounds; };
struct Instance { Shape shape; Mat4 pose; };
