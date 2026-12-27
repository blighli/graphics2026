#pragma once
#include "lighting.hpp"
#include "exhibit.hpp"
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <stdexcept>

// 复用当前帧矩阵，仅读回后缓冲，避免相机或自动旋转影响比较。
inline void testLights(GLuint program,const Exhibit& e,int width,int height) {
    const size_t size=size_t(width)*height;
    std::vector<GLubyte> pixels(size*4);
    std::vector<float> depth(size);
    int left=width,right=0;
    const int masks[]={15,1,0,14,13,11,7,2,4,8};
    double baseline=0;
    for (int mask:masks) {
        Lighting test;
        for (int i=0;i<4;i++) if (!(mask&(1<<i))) test.key(GLFW_KEY_1+i);
        test.upload(program,e,true);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        e.draw(program,true);
        if (mask==15) {
            glReadPixels(0,0,width,height,GL_DEPTH_COMPONENT,GL_FLOAT,depth.data());
            for (size_t i=0;i<size;i++) if (depth[i]<1) {
                int x=int(i%width);
                left=std::min(left,x);
                right=std::max(right,x);
            }
            if (left>=right) throw std::runtime_error("无有效深度");
        }
        glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        if (glGetError()!=GL_NO_ERROR) throw std::runtime_error("光照读回失败");
        double sum[4]{};
        int count[4]{};
        for (size_t i=0;i<size;i++) if (depth[i]<1) {
            const auto* p=&pixels[4*i];
            double y=.2126*p[0]+.7152*p[1]+.0722*p[2];
            int zone=1+3*(int(i%width)-left)/(right-left+1);
            sum[0]+=y; count[0]++;
            sum[zone]+=y; count[zone]++;
        }
        std::cout<<"MEAN "<<e.path.stem()<<" "<<mask<<" "<<count[0];
        for (int i=0;i<4;i++) std::cout<<" "<<sum[i]/std::max(1,count[i]);
        std::cout<<'\n';
        if (mask==15) baseline=sum[0];
        else if (sum[0]>=baseline) throw std::runtime_error("关灯后未变暗");
    }
}
