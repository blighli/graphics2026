#include "mesh.hpp"

Ink tint(Ink c,float a) {
    auto channel=[&](int n){return Ink(std::clamp(float((c>>n)&255u)*a,0.f,255.f))<<n;};
    return (c&0xff000000u)|channel(0)|channel(8)|channel(16);
}
void Mesh::point(Vec3 p,Vec3 n,Ink c,float u,float v) {
    vertices.push_back({local.point(p),{local.m[0]*n.x+local.m[4]*n.y+local.m[8]*n.z,
        local.m[1]*n.x+local.m[5]*n.y+local.m[9]*n.z,
        local.m[2]*n.x+local.m[6]*n.y+local.m[10]*n.z},c,u,v});
}
void Mesh::tri(Vec3 a,Vec3 b,Vec3 c,Ink ink) {
    Vec3 n=unit(cross(b-a,c-a));
    point(a,n,ink);point(b,n,ink);point(c,n,ink);
}
void Mesh::quad(Vec3 a,Vec3 b,Vec3 c,Vec3 d,Ink ink) {
    Vec3 n=unit(cross(b-a,c-a));
    for(auto p:{a,b,c,a,c,d}) point(p,n,ink);
}
void Mesh::sign(Vec3 p,Vec3 x,Vec3 y,int row) {
    Vec3 n=unit(cross(x,y));float a=(row+.008f)/8,b=(row+.992f)/8;
    auto add=[&](Vec3 v,float u,float t){point(v,n,signage|0xffffff,u,t);};
    add(p-x-y,0,b);add(p+x-y,1,b);add(p+x+y,1,a);
    add(p-x-y,0,b);add(p+x+y,1,a);add(p-x+y,0,a);
}
void Mesh::block(Vec3 p,Vec3 size,Ink ink,Vec3 x,Vec3 y,Vec3 z) {
    Vec3 d[]={x*(size.x*.5f),y*(size.y*.5f),z*(size.z*.5f)};
    for (int i=0;i<3;++i) {
        Vec3 u=d[(i+1)%3],v=d[(i+2)%3],c=p+d[i];
        quad(c-u-v,c+u-v,c+u+v,c-u+v,ink);
        c=p-d[i];
        quad(c-u-v,c-u+v,c+u+v,c+u-v,ink);
    }
}
void Mesh::beam(Vec3 a,Vec3 b,float w,float h,Ink ink,Vec3 up) {
    Vec3 x=unit(b-a);
    if (std::abs(dot(x,up))>.999f) up=std::abs(x.x)<.9f ? X : Z;
    Vec3 z=unit(cross(x,up));
    block((a+b)*.5f,{length(b-a),h,w},ink,x,cross(z,x),z);
}
void Mesh::cone(Vec3 a,Vec3 b,float r1,float r2,Ink ink,int sides,bool smoothNormals) {
    Vec3 axis=unit(b-a),u=unit(cross(axis,std::abs(axis.y)<.95f?Y:Z)),v=cross(axis,u);
    float slope=(r1-r2)/length(b-a);
    Vec3 p=u;
    for (int i=1;i<=sides;i++) {
        float angle=2*pi*i/sides;
        Vec3 q=u*std::cos(angle)+v*std::sin(angle);
        Vec3 m=a+p*r1,n=a+q*r1,h=b+q*r2,j=b+p*r2;
        Vec3 np=unit(p+axis*slope), nq=unit(q+axis*slope);
        if (!smoothNormals) np=nq=unit(cross(n-m,h-m));
        point(m,np,ink);point(n,nq,ink);point(h,nq,ink);
        if(r2>0) {point(m,np,ink);point(h,nq,ink);point(j,np,ink);}
        if(r1>0) tri(a,n,m,ink);
        if(r2>0) tri(b,j,h,ink);
        p=q;
    }
}
void Mesh::oval(Vec3 p,Vec3 size,Ink ink,int sides,int bands,float tilt) {
    auto at=[&](int j,int i) {
        if(i==0) return p-Y*size.y;
        if(i==bands) return p+Y*size.y;
        float a=pi*(float(i)/bands-.5f),t=(j+(i%2)*.44f)*2*pi/sides+tilt;
        return p+Vec3{std::cos(t)*std::cos(a)*size.x,std::sin(a)*size.y,std::sin(t)*std::cos(a)*size.z};
    };
    for (int i=0;i<bands;i++) for (int j=0;j<sides;j++) {
        Vec3 a=at(j,i),b=at(j+1,i),c=at(j+1,i+1),d=at(j,i+1);
        if(i>0) tri(a,c,b,ink);
        if(i<bands-1) tri(a,d,c,ink);
    }
}
