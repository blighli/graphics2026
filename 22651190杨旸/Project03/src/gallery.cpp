#include "ui.hpp"
#include "gallery.hpp"
#include "geometry.hpp"
#include <glad/gl.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <stdexcept>
#include <iostream>

namespace {
void architecture(RoomMesh& m) {
    m.box({0,-.06,0},{12,.12,14},1);
    m.box({0,4.55,0},{12,.10,14},3);
    m.box({0,2.25,7.06},{12,4.5,.12},2);
    m.box({0,2.25,-7.06},{12,4.5,.12},2);
    for (float s:{-1.f,1.f}) {
        m.box({6.06*s,2.25,0},{.12,4.5,14},2);
        m.box({5.972*s,.068,0},{.056,.136,14},3);
        m.box({5.95*s,4.21,0},{.1,.22,14},3);
        m.box({0,.068,s>0 ? 6.97 : -6.61},{12,.136,.06},3);
        for (float z:{-6.56f,-3.35f,3.35f,6.92f})
            m.box({5.969*s,2.14,z},{.062,4.28,.055},3);
        m.box({0,4.21,s>0 ? 6.94 : -6.58},{12,.22,.12},3);
    }
    for (int i=-39;i<=39;i++) m.box({i*.15,4.335,0},{.063,.23,14},12);
    for (float z:{-5.05f,-2.5f,1.02f,4.8f})
        for (float x:{-4.65f,-standX,0.f,standX,4.65f}) m.lamp(z==1.02f && std::abs(x)==standX ? x+.86f*glm::sign(x) : x,z);

    // 前墙分块留出真实深度的壁龛，画卷背面离内衬约一厘米。
    for (float s:{-1.f,1.f}) {
        m.box({s*5.10,2.25,-6.82},{1.8,4.5,.36},2);
        m.box({s*4.155,2,-6.798},{.09,2.22,.394},3);
        m.box({s*4.095,2,-6.81},{.03,2.10,.32},6);
        m.box({0,2+s*1.075,-6.798},{8.22,.07,.394},3);
        m.box({0,2+s*1.03,-6.81},{8.19,.02,.32},6);
    }
    m.box({0,.445,-6.82},{8.4,.89,.36},2);
    m.box({0,3.805,-6.82},{8.4,1.39,.36},2);
    m.box({0,2,-6.975},{8.25,2.12,.05},9);
    // 说明牌位于壁龛右下角外侧，正面朝向 +Z。
    m.box({3.63,.674,-6.611},{.576,.336,.058},3);
    m.box({3.63,.674,-6.578},{.55,.309375,.009},13);
    m.box({0,3.009,-6.76},{8.10,.012,.06},7);
}

void plinth(RoomMesh& m,float x) {
    m.box({x,.038,0},{1.01,.076,1.01},3);
    m.bevel({x,.303,0},{1.10,.47,1.10},5,.012f);
    m.box({x,.534,0},{1.18,.028,1.18},7);
    m.bevel({x,.575,0},{1.33,.066,1.33},3,.007f);
    m.bevel({x,.694,0},{1.64,.178,1.64},4,.009f);
    m.bevel({x,.7965,0},{1.64,.027,1.64},10,.005f);
    float px=x+.55f;
    m.box({px,.823,.633},{.29,.026,.17},3);
    m.box({px,.859,.637},{.303,.023,.18},3,.37f);
    m.box({px,.871,.642},{.29,.005,.164},11,.37f);

}
}

Hall::Hall(unsigned shader):program(shader) {
    RoomMesh mesh;
    architecture(mesh);
    standStart=int(mesh.vertices.size());
    for (float x:{-standX,standX}) plinth(mesh,x);
    count=int(mesh.vertices.size());
    glGenVertexArrays(1,&vao);
    glBindVertexArray(vao);
    glGenBuffers(1,&vbo);
    glBindBuffer(GL_ARRAY_BUFFER,vbo);
    using V=RoomMesh::Point;
    glBufferData(GL_ARRAY_BUFFER,count*sizeof(V),mesh.vertices.data(),GL_STATIC_DRAW);
    auto attr=[](int index,int n,size_t offset) {
        glEnableVertexAttribArray(index);
        glVertexAttribPointer(index,n,GL_FLOAT,GL_FALSE,sizeof(V),reinterpret_cast<void*>(offset));
    };
    attr(0,3,offsetof(V,p)); attr(1,3,offsetof(V,n));
    attr(2,2,offsetof(V,uv)); attr(3,1,offsetof(V,surface));
    std::cout<<"Hall static triangles="<<count/3<<" draws=1\n";
}

Hall::~Hall() {
    glDeleteTextures(1,&plaques);
    glDeleteBuffers(1,&vbo);
    glDeleteVertexArrays(1,&vao);
}

void Hall::setup(const Gallery& gallery,unsigned depthProgram,Interaction& interaction) {
    plaques=loadMask("plaques.png");
    for (int i=0;i<3;i++) {
        const auto& e=gallery.permanent(i);
        // 已有矩阵保留镈钟轴向校正和居中；用变换后包围盒恢复展厅尺度。
        auto extent=glm::abs(glm::mat3(e.transform)*(e.high-e.low));
        float height=i==0 ? 1.22f : .85f;
        float scale=i==1 ? 7.94f/extent.x : height/extent.y;
        if(!std::isfinite(scale) || scale<=0) throw std::runtime_error("展品尺度无效 "+e.chinese);
        glm::vec3 center=i==1 ? glm::vec3(0,2,-6.94f+extent.z*scale/2)
            : glm::vec3(i==0 ? -standX : standX,standTop+height/2,0);
        auto world=glm::scale(glm::translate(glm::mat4(1),center),glm::vec3(scale))*e.transform;
        {
            auto half=glm::abs(glm::mat3(world)*(e.high-e.low))*.5f;
            interaction.boxes[i]={center-half,center+half};
            if (i==1 ? (center.z-half.z < -6.95f || center.z+half.z > -6.64f || half.y>1.02f)
                     : (std::abs(center.y-half.y-standTop)>.0001f || half.x>standHalf || half.z>standHalf))
                throw std::runtime_error("展品边界异常");
        }
        worlds[i]=world;
    }
    shadow.build(depthProgram,gallery,worlds,vao,standStart,count-standStart);
}

void Hall::render(const Gallery& gallery,const WalkCamera& camera,float aspect,bool verify,bool shadows) const {
    glUseProgram(program);
    shadow.bind(program,shadows);
    auto loc=[&](const char* n){return glGetUniformLocation(program,n);};
    auto matrix=[&](const char* n,const glm::mat4& m){glUniformMatrix4fv(loc(n),1,GL_FALSE,glm::value_ptr(m));};
    matrix("vp",glm::perspective(glm::radians(hallFov),aspect,.045f,35.f)*camera.view());
    glUniform3fv(loc("eye"),1,glm::value_ptr(camera.position));
    glUniform1f(loc("standX"),standX);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D,plaques);
    glUniform1i(loc("plaques"),3);
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(loc("objectID"),0);
    matrix("model",glm::mat4(1));
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES,0,count);
    for(int i=0;i<3;i++) {
        const auto& e=gallery.permanent(i);
        matrix("model",worlds[i]);
        glUniform1i(loc("objectID"),e.id);
        e.draw(program,verify);
    }
}
