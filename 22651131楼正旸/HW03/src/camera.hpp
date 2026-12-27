#pragma once
#include <algorithm>
#include <cmath>

// 列主序，与 GLSL 的 mat4 和列向量相乘约定一致。
struct Vec {
    float x=0, y=0, z=0;
    Vec operator+(Vec b) const { return {x+b.x,y+b.y,z+b.z}; }
    Vec operator-(Vec b) const { return {x-b.x,y-b.y,z-b.z}; }
    Vec operator*(float t) const { return {x*t,y*t,z*t}; }
};
inline float dot(Vec a,Vec b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline Vec cross(Vec a, Vec b) {
    return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}
inline float length(Vec v) { return std::sqrt(dot(v,v)); }
inline Vec unit(Vec v) { return v*(1/std::max(1e-15f,length(v))); }

struct Matrix {
    float m[16]{};
    Matrix operator*(const Matrix& b) const {
        Matrix c;
        for(int j=0;j<4;j++)
            for(int i=0;i<4;i++)
                for(int k=0;k<4;k++)
                    c.m[4*j+i]+=m[4*k+i]*b.m[4*j+k];
        return c;
    }
};
inline Matrix look(Vec eye, Vec f) {
    Vec r=unit(cross(f,{0,1,0})), u=cross(r,f);
    return {{r.x,u.x,-f.x,0, r.y,u.y,-f.y,0, r.z,u.z,-f.z,0,
             -dot(eye,r),-dot(eye,u),dot(eye,f),1}};
}
inline Matrix perspective(float aspect, float tanHalfFov, float near, float far) {
    return {{1/(aspect*tanHalfFov),0,0,0, 0,1/tanHalfFov,0,0,
             0,0,(near+far)/(near-far),-1, 0,0,2*near*far/(near-far),0}};
}

struct Camera {
    Vec center{}, eye{};
    float radius=1, yaw=0, pitch=0, distance=1;
    bool fly=false;

    Vec forward() const {
        return {std::sin(yaw)*std::cos(pitch),std::sin(pitch),-std::cos(yaw)*std::cos(pitch)};
    }
    Vec right() const { return unit(cross(forward(),{0,1,0})); }
    Vec up() const { return cross(right(),forward()); }
    static float tangent(float aspect) { return .355f*std::max(1.f,1.35f/aspect); }
    Matrix vp(float aspect) const {
        return perspective(aspect,tangent(aspect),.002f*radius,100*radius)*look(eye,forward());
    }
    void orbit() { eye=center-forward()*distance; }
    void fit(Vec c,float r) {
        center=c; radius=r; yaw=.34f; pitch=-.245f;
        distance=3.2f*r; fly=false; orbit();
    }
    void visit(Vec pos,Vec point) {
        eye=pos; center=point; fly=true;
        Vec f=unit(point-pos);
        distance=length(point-pos);
        yaw=std::atan2(f.x,-f.z);
        pitch=std::asin(f.y);
    }
    // 两种模式在切换瞬间共用同一条视线，随后分别绕眼睛或目标点旋转。
    void switchMode() {
        fly=!fly;
        center=eye+forward()*distance;
    }
    void rotate(float dx,float dy) {
        yaw+=dx*.005f;
        pitch=std::clamp(pitch-dy*.005f,-1.55f,1.55f);
        if(fly) center=eye+forward()*distance;
        else orbit();
    }
    void pan(float dx,float dy,float aspect,float height) {
        float scale=2*distance*tangent(aspect)/height;
        Vec delta=(up()*dy-right()*dx)*scale;
        center=center+delta; eye=eye+delta;
    }
    void zoom(float dy) {
        if(fly) {
            eye=eye+forward()*(radius*.035f*dy);
            center=eye+forward()*distance;
        } else {
            distance=std::clamp(distance*std::exp(-.1f*dy),.045f*radius,20*radius);
            orbit();
        }
    }
    void move(float lateral,float vertical,float forwardSpeed,float seconds,bool fast) {
        if(!fly) return;
        Vec v=right()*lateral+Vec{0,vertical,0}+forward()*forwardSpeed;
        if(length(v)>0) {
            eye=eye+unit(v)*(seconds*radius*(fast?1.1f:.31f));
            center=eye+forward()*distance;
        }
    }
};
