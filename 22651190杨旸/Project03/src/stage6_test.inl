// 仅 --stage6a 使用。通过已注册的 GLFW 回调验证输入，保留实际的绘制和资源路径。
constexpr const char* stageFrames[]={
    "01_entrance","02_released","03_gallery_help","04_bell","05_jar","06_story",
    "07_browse","08_complete","09_navigation","10_object_help","11_scroll_help",
    "12_clean","13_lights","14_small","16_wide","17_narrow","18_small_help","19_narrow_entrance"
};
void stageFrame(GLFWwindow* w,int frame,MuseumUI& ui) {
    auto k=glfwSetKeyCallback(w,nullptr); glfwSetKeyCallback(w,k);
    auto mouse=glfwSetMouseButtonCallback(w,nullptr); glfwSetMouseButtonCallback(w,mouse);
    auto move=glfwSetCursorPosCallback(w,nullptr); glfwSetCursorPosCallback(w,move);
    auto wheel=glfwSetScrollCallback(w,nullptr); glfwSetScrollCallback(w,wheel);
    auto key=[&](int code){k(w,code,0,GLFW_PRESS,0);};
    auto button=[&](int b,int action){mouse(w,b,action,0);};
    auto check=[&](bool ok){if(!ok) throw std::runtime_error("Stage 6A frame "+std::to_string(frame+1));};
    auto size=[&](int width,int height){
        glfwSetWindowSize(w,width,height); glfwPollEvents();
    };
    auto& gallery=galleryOf(w);
    static auto pose=walk.view();
    if(frame==0) ui.start(glfwGetTime()-1);
    if(frame==1) {
        pose=walk.view();
        key(GLFW_KEY_ESCAPE);
        check(released && !walk.captured);
        key(GLFW_KEY_TAB); check(mode==Mode::Gallery && released);
        auto start=glfwGetTime();
        while(glfwGetTime()-start<10) glfwWaitEventsTimeout(.25);
        move(w,100,150);
        check(released && pose==walk.view());
        std::cout<<"Released for "<<glfwGetTime()-start<<" seconds, pose OK\n";
    }
    if(frame==2) { key(GLFW_KEY_F1); check(showHelp); }
    if(frame==3) {
        key(GLFW_KEY_F1); button(0,GLFW_PRESS); move(w,10,17);
        check(!released && walk.captured && pose==walk.view());
        key(GLFW_KEY_TAB);
        glfwSetCursorPos(w,300,350);
        button(0,GLFW_PRESS);
        float yaw=camera.yaw;
        move(w,camera.x+24,camera.y);
        check(camera.yaw!=yaw && camera.target==glm::vec3(0));
        button(0,GLFW_RELEASE); yaw=camera.yaw;
        move(w,camera.x+23,camera.y+7);
        check(camera.yaw==yaw);
        button(1,GLFW_PRESS); move(w,camera.x+30,camera.y);
        check(camera.yaw==yaw && camera.target!=glm::vec3(0));
        button(1,GLFW_RELEASE); key(GLFW_KEY_R);
        std::cout<<"Capture / rotation / pan / release OK\n";
    }
    if(frame==4) {
        glfwSetCursorPos(w,1153,754);
        button(0,GLFW_PRESS);
        float yaw=camera.yaw;
        move(w,200,100);
        check(gallery.current().id==3 && panel.consume && camera.yaw==yaw);
        button(0,GLFW_RELEASE);
    }
    if(frame==5) {key(GLFW_KEY_LEFT); check(camera.scroll && panel.expanded);}
    if(frame==6) {
        glfwSetCursorPos(w,980,65);
        button(0,GLFW_PRESS); move(w,300,200);
        check(panel.consume && !panel.expanded && camera.target==glm::vec3(0));
        button(0,GLFW_RELEASE);
        key(GLFW_KEY_T); check(panel.expanded);
        key(GLFW_KEY_I); key(GLFW_KEY_F); key(GLFW_KEY_I);
        check(panel.expanded && gallery.complete && !panel.clean);
        key(GLFW_KEY_F); wheel(w,0,1);
        check(!panel.expanded && camera.zoom>1);
        key(GLFW_KEY_R);
        key(GLFW_KEY_T); glfwSetCursorPos(w,400,300);
        button(0,GLFW_PRESS); move(w,camera.x+16,camera.y);
        check(!panel.expanded && camera.target!=glm::vec3(0));
        button(0,GLFW_RELEASE); key(GLFW_KEY_R);
    }
    if(frame==7) {key(GLFW_KEY_F); check(gallery.complete);}
    if(frame==8) {
        key(GLFW_KEY_T);
        glfwSetCursorPos(w,946,668);
        button(0,GLFW_PRESS); check(panel.drag && !panel.expanded);
        move(w,799,668); button(0,GLFW_RELEASE);
        check(camera.zoom>4 && camera.target.x>0 && !panel.drag);
        std::cout<<"Arrow / T / I / F / auto fold / navigation OK\n";
    }
    if(frame==9) {
        key(GLFW_KEY_RIGHT); key(GLFW_KEY_F1); key(GLFW_KEY_LEFT); wheel(w,0,3);
        check(panel.help && gallery.current().id==3 && camera.zoom==1);
    }
    if(frame==10) {key(GLFW_KEY_F1);key(GLFW_KEY_LEFT);key(GLFW_KEY_F1);}
    if(frame==11) {key(GLFW_KEY_F1);key(GLFW_KEY_I);}
    if(frame==12) {key(GLFW_KEY_I);key(GLFW_KEY_LEFT);key(GLFW_KEY_2);key(GLFW_KEY_RIGHT_BRACKET);}
    if(frame==13) {key(GLFW_KEY_L);panel.lightUntil=0;key(GLFW_KEY_LEFT);size(640,400);}
    if(frame==14) {size(960,540);key(GLFW_KEY_LEFT);key(GLFW_KEY_F);key(GLFW_KEY_T);}
    if(frame==15) size(820,660);
    if(frame==16) {size(640,400);key(GLFW_KEY_F1);}
    if(frame==17) {
        key(GLFW_KEY_F1);key(GLFW_KEY_ESCAPE);
        check(mode==Mode::Gallery && walk.view()==pose);
        size(820,660);
        check(walk.view()==pose);
        key(GLFW_KEY_R);
        check(walk.position.z>5.6f && walk.position.z<=6.68f);
        std::cout<<"Narrow entrance z="<<walk.position.z<<std::endl;
        ui.start(glfwGetTime()-1);
    }
    panel.info=panel.expanded?1:0;
    panel.clickUntil=0;
}
bool stageCapture(GLFWwindow* w,int& frame,int width,int height) {
    saveFrame(captures/"stage6a"/(std::string(stageFrames[frame])+".tga"),width,height);
    if(glGetError()!=GL_NO_ERROR) throw std::runtime_error("Stage 6A GL error");
    std::cout<<stageFrames[frame]<<" "<<width<<"x"<<height<<std::endl;
    glfwSwapBuffers(w);glfwPollEvents();
    return ++frame==int(std::size(stageFrames));
}
