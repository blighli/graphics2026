#include "geometry.hpp"
#include <glm/gtc/matrix_transform.hpp>

void RoomMesh::box(glm::vec3 center,glm::vec3 size,int surface,float tilt) {
    glm::mat3 rot(glm::rotate(glm::mat4(1),tilt,{1,0,0}));
    for (int i=0;i<3;i++) for (float side:{-1.f,1.f}) {
        glm::vec3 n(0),u(0),v(0);
        n[i]=side;
        u[(i+1)%3]=side;
        v[(i+2)%3]=1;
        for (int k:{0,1,3,0,3,2}) {
            auto q=.5f*size*(n+u*float(2*(k&1)-1)+v*float((k&2)-1));
            vertices.push_back({center+rot*q,rot*n,{glm::dot(q,u),glm::dot(q,v)},float(surface)});
        }
    }
}

void RoomMesh::lamp(float x,float z) {
    // 筒身、金属压圈及凹入的发光面
    for (int i=0;i<32;i++) {
        auto point=[&](int k,float r,float y) {
            float a=glm::radians(k*11.25f);
            return glm::vec3(x+r*cos(a),y,z+r*sin(a));
        };
        auto a=point(i,.132f,4.16f), b=point(i+1,.132f,4.16f);
        auto c=point(i,.132f,4.46f), d=point(i+1,.132f,4.46f);
        auto n=glm::normalize(glm::vec3(a.x-x,0,a.z-z));
        for (auto p:{a,c,b,b,c,d}) vertices.push_back({p,n,{},3});
        auto e=point(i,.084f,4.164f), f=point(i+1,.084f,4.164f);
        for(auto p:{a,b,e,e,b,f}) vertices.push_back({p,{0,-1,0},{},3});
        for(auto p:{e,f,glm::vec3(x,4.164f,z)}) vertices.push_back({p,{0,-1,0},{},8});
    }
}

// 八边形水平截面，顶部和底部各增加一圈斜面。
void RoomMesh::bevel(glm::vec3 center,glm::vec3 size,int surface,float r) {
    float h=size.y*.5f;
    auto ring=[&](int k,float inset,float y) {
        float a=size.x*.5f-inset,b=size.z*.5f-inset,t=r-.5f*inset;
        glm::vec2 xy[]={{a,b-t},{a-t,b},{-a+t,b},{-a,b-t},
                        {-a,-b+t},{-a+t,-b},{a-t,-b},{a,-b+t}};
        return glm::vec3(xy[k%8].x,y,xy[k%8].y);
    };
    auto tri=[&](glm::vec3 a,glm::vec3 b,glm::vec3 c) {
        auto n=glm::normalize(glm::cross(b-a,c-a));
        for(auto p:{a,b,c}) vertices.push_back({center+p,n,{p.x+p.z,p.y+p.z},float(surface)});
    };
    for(int i=0;i<8;i++){
        auto a=ring(i,r,-h),b=ring(i+1,r,-h);
        tri({0,-h,0},a,b);
        for(int j=0;j<3;j++) {
            float y=j==0 ? -h+r : j==1 ? h-r : h;
            auto c=ring(i,j==2?r:0,y),d=ring(i+1,j==2?r:0,y);
            tri(a,c,d); tri(a,d,b);
            a=c;b=d;
        }
        tri({0,h,0},b,a);
    }
}
