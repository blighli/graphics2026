void previewPose(int i) {
    if(i==0) walk=WalkCamera{};
    if(i==1) walk.lookAt({-1.99,1.6,2.48},{-standX,1.07,0});
    if(i==2) walk.lookAt({1.94,1.6,2.38},{standX,.98,0});
    if(i==3) walk.lookAt({0,1.6,-.45},{0,2,-6.8});
    if(i==4) walk.lookAt({-5.45,1.6,4.42},{.52,1.42,-1.7});
}

void uiPose(int i) {
    walk=WalkCamera{};
    if(i==1) walk.lookAt({-2.15,1.6,2.33},{-standX,1.115,0});
    if(i==2) walk.lookAt({2.28,1.6,1.97},{standX,.96,0});
    if(i==3) walk.lookAt({0,1.6,-3.43},{0,1.84,-6.8});
    if(i==4 || i==5) {
        float x=(i==4 ? -standX : standX)+.55f;
        walk.lookAt({x,1.6,1.075},{x,.871,.642});
    }
    if(i==6) walk.lookAt({3.63,1.6,-5.53},{3.63,.674,-6.58});
}

void saveFrame(const fs::path& file,int width,int height) {
    fs::create_directories(file.parent_path());
    std::vector<unsigned char> pixels(size_t(width)*height*4);
    glReadPixels(0,0,width,height,GL_BGRA,GL_UNSIGNED_BYTE,pixels.data());
    unsigned char header[18]={0,0,2};
    header[12]=width&255; header[13]=width>>8;
    header[14]=height&255; header[15]=height>>8;
    header[16]=32;
    std::ofstream out(file,std::ios::binary);
    out.write(reinterpret_cast<char*>(header),sizeof header);
    out.write(reinterpret_cast<char*>(pixels.data()),pixels.size());
    if(!out) throw std::runtime_error("截图写入失败");
}

// 限定十帧，调用和手动操作相同的按键、命中与定位逻辑。
void inspectionFrame(GLFWwindow* w,int frame,int& width,int& height) {
    auto& gallery=galleryOf(w);
    auto callback=glfwSetKeyCallback(w,nullptr);
    glfwSetKeyCallback(w,callback);
    auto key=[&](int code){callback(w,code,0,GLFW_PRESS,0);};
    auto require=[](bool ok){if(!ok) throw std::runtime_error("鉴赏输入验证失败");};
    Layout l(width,height,camera.scroll,panel.clean,panel.reveal());
    if(frame==1 || frame==2) {
        pressUI(w,{l,{l.w-127,l.h-46}});
        panel.release();
        require(gallery.current().id==(frame==1?3:2));
    }
    if(frame==3) {
        require(!gallery.fullScroll);
        key(GLFW_KEY_F);
        require(gallery.complete);
    }
    if(frame==4) {
        pressUI(w,{l,{l.bar.x+.53f*l.bar.w,l.bar.y+l.bar.h*.5f}});
        require(panel.drag && panel.consume && camera.zoom>4);
        panel.release();
        camera.zoom=10;
    }
    if(frame==5) {
        key(GLFW_KEY_F);
        require(!gallery.complete);
        pressUI(w,{l,{l.bar.x+.77f*l.bar.w,l.bar.y+l.bar.h*.5f}});
        require(gallery.complete && panel.drag);
        navigate(w,l,{.27f,.5f},false);
        auto map=camera.map(true,l.aspect);
        require(std::abs(map.center(camera.target).x-.27f)<.001f);
        panel.release();
    }
    if(frame==6) {
        camera.zoom=48;
        auto m=camera.map(true,l.aspect);
        navigate(w,l,{0,0},true);
        auto left=m.window(camera.target);
        require(std::abs(left.x)<.0001f && std::abs(left.y)<.0001f);
        navigate(w,l,{1,1},false);
        auto right=m.window(camera.target);
        require(std::abs(right.x+right.w-1)<.0001f && std::abs(right.y+right.h-1)<.0001f);
        panel.release();
        camera.yaw=.3f;
        require(!camera.front(gallery.angle));
        key(GLFW_KEY_R);
        require(camera.front(gallery.angle) && camera.zoom==1);
        std::cout<<"48x corners / rotation reset OK\n";
        key(GLFW_KEY_LEFT);
        auto pose=camera.rotation(); float zoom=camera.zoom;
        key(GLFW_KEY_I);
        require(panel.clean && camera.rotation()==pose && camera.zoom==zoom);
    }
    if(frame==7) {
        key(GLFW_KEY_I);
        require(!panel.clean);
        key(GLFW_KEY_I);
        key(GLFW_KEY_RIGHT);
        key(GLFW_KEY_F);
        require(!gallery.complete && panel.clean);
        camera.zoom=1.9f;
    }
    if(frame==8) {
        key(GLFW_KEY_I); key(GLFW_KEY_RIGHT); key(GLFW_KEY_F1);
        require(!panel.clean && panel.help && !showHelp);
    }
    if(frame==9) {
        key(GLFW_KEY_F1);
        glfwSetWindowSize(w,820,660);
        glfwPollEvents();
        glfwGetFramebufferSize(w,&width,&height);
        glViewport(0,0,width,height);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    }
}

void checkModes(GLFWwindow* window,Gallery& gallery,bool preview,bool uiTest) {
    if (preview) {
        // 通过实际按键回调检查模式隔离和漫游姿态恢复。
        auto key=glfwSetKeyCallback(window,nullptr);
        glfwSetKeyCallback(window,key);
        walk.lookAt({1,1.6,3},{0,1,-2});
        auto before=walk.view();
        key(window,GLFW_KEY_TAB,0,GLFW_PRESS,0);
        key(window,GLFW_KEY_H,0,GLFW_PRESS,0);
        if (!shadowsEnabled) throw std::runtime_error("鉴赏模式错误响应 H");
        if (mode!=Mode::Inspection) throw std::runtime_error("Tab 进入失败");
        key(window,GLFW_KEY_ESCAPE,0,GLFW_PRESS,0);
        if (mode!=Mode::Gallery || before!=walk.view()) throw std::runtime_error("漫游姿态未恢复");
        key(window,GLFW_KEY_TAB,0,GLFW_PRESS,0);
        key(window,GLFW_KEY_TAB,0,GLFW_PRESS,0);
        if (mode!=Mode::Gallery || before!=walk.view()) throw std::runtime_error("Tab 返回失败");
        walk.capture(window,false);
        std::cout<<"Tab / Esc / pose OK\n";
    }
    if(uiTest) {
        auto key=glfwSetKeyCallback(window,nullptr);
        glfwSetKeyCallback(window,key);
        key(window,GLFW_KEY_E,0,GLFW_PRESS,0);
        if(mode!=Mode::Gallery) throw std::runtime_error("远处误触发");
        for(int i=1;i<=3;i++) {
            uiPose(i);
            int expected=i==1?1:i==2?3:2;
            auto before=walk.view();
            key(window,GLFW_KEY_E,0,GLFW_PRESS,0);
            if(mode!=Mode::Inspection || gallery.current().id!=expected)
                throw std::runtime_error("E 未选中目标");
            key(window,i==2?GLFW_KEY_TAB:GLFW_KEY_ESCAPE,0,GLFW_PRESS,0);
            if(mode!=Mode::Gallery || walk.view()!=before)
                throw std::runtime_error("返回未恢复相机");
            walk.capture(window,false);
            std::cout<<"E / return OK "<<expected<<'\n';
        }
    }
}
void benchmarkHall(GLFWwindow* window,Gallery& gallery,Hall& hall) {
        // 三帧预热，最多三秒或 360 帧；计时包含交换与最后的 GPU 排空。
        int w,h;
        glfwGetFramebufferSize(window,&w,&h);
        if (!w || !h) throw std::runtime_error("无可用帧缓冲");
        glViewport(0,0,w,h);
        auto draw=[&](){
            glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            hall.render(gallery,walk,float(w)/h,false,true);
            glfwSwapBuffers(window);
            glfwPollEvents();
        };
        for(int i=0;i<3;i++) draw();
        glFinish();
        int frames=0;
        double start=glfwGetTime();
        while(frames<360 && glfwGetTime()-start<3.0 && !glfwWindowShouldClose(window)) {
            walk.yaw=.12f*std::sin(2.1*(glfwGetTime()-start));
            draw();
            ++frames;
        }
        glFinish();
        double elapsed=glfwGetTime()-start;
        if (!frames || glGetError()!=GL_NO_ERROR) throw std::runtime_error("性能测试异常");
        std::cout<<"Benchmark "<<w<<"x"<<h<<" swapInterval=0 frames="<<frames
                 <<" elapsed="<<elapsed<<" fps="<<frames/elapsed<<" ms="<<elapsed*1000/frames<<'\n';
        glUseProgram(0);
}
