#include "shadow.hpp"
#include "gallery.hpp"
#include <glad/gl.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <stdexcept>

ShadowMaps::~ShadowMaps() {
    glDeleteTextures(2,depth);
    glDeleteFramebuffers(1,&fbo);
}

void ShadowMaps::build(unsigned shader,const Gallery& gallery,const glm::mat4* worlds,
                       unsigned vao,int start,int count) {
    constexpr int size=2048;
    GLint viewport[4],previous,previousTexture,drawFbo,readFbo,oldVao;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&drawFbo);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&readFbo);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&oldVao);
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&previousTexture);
    glGetIntegerv(GL_VIEWPORT,viewport);
    glGetIntegerv(GL_CURRENT_PROGRAM,&previous);
    glGenTextures(2,depth);
    glGenFramebuffers(1,&fbo);
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glViewport(0,0,size,size);
    glUseProgram(shader);
    auto model=glGetUniformLocation(shader,"model");
    for(int i=0;i<2;i++){
        float s=i==0 ? -1.f : 1.f;
        lamps[i]={s*(standX+.86f),4.164f,1.02f};
        glm::vec3 aim(s*standX,1.22f,0);
        // 半角 28° 包住光锥及 PCF 边界；紧凑的近远平面提高深度精度。
        vp[i]=glm::perspective(glm::radians(56.f),1.f,1.55f,5.45f)*
              glm::lookAt(lamps[i],aim,{0,0,-1});
        glBindTexture(GL_TEXTURE_2D,depth[i]);
        glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,size,size,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,depth[i],0);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("阴影 FBO 不完整");
        glClear(GL_DEPTH_BUFFER_BIT);
        glUniformMatrix4fv(glGetUniformLocation(shader,"lightVP"),1,GL_FALSE,glm::value_ptr(vp[i]));
        glUniformMatrix4fv(model,1,GL_FALSE,glm::value_ptr(glm::mat4(1)));
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES,start,count);
        glUniformMatrix4fv(model,1,GL_FALSE,glm::value_ptr(worlds[2*i]));
        gallery.permanent(2*i).drawDepth();
        if(glGetError()!=GL_NO_ERROR) throw std::runtime_error("阴影生成失败");
        std::cout<<"Shadow "<<i+1<<" FBO complete "<<size<<"x"<<size<<" D24\n";
    }
    glBindTexture(GL_TEXTURE_2D,previousTexture);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,drawFbo);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,readFbo);
    glBindVertexArray(oldVao);
    glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);
    glUseProgram(previous);
}

void ShadowMaps::bind(unsigned shader,bool enabled) const {
    glUniform1i(glGetUniformLocation(shader,"shadows"),enabled);
    glUniformMatrix4fv(glGetUniformLocation(shader,"lightVP[0]"),2,GL_FALSE,glm::value_ptr(vp[0]));
    glUniform3fv(glGetUniformLocation(shader,"lamps[0]"),2,glm::value_ptr(lamps[0]));
    for(int i=0;i<2;i++){
        glActiveTexture(GL_TEXTURE1+i);
        glBindTexture(GL_TEXTURE_2D,depth[i]);
        glUniform1i(glGetUniformLocation(shader,i ? "rightDepth" : "leftDepth"),1+i);
    }
    glActiveTexture(GL_TEXTURE0);
}
