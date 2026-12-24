// 仅显式指定 --stress 或 --profile 时使用，正常漫游不采样、不读回。
struct Verification {
    bool stress,profile;
    int step=0,phase=0;
    double start=0,last=0;
    std::vector<double> times;
    const Exhibit* cached=nullptr;
    explicit Verification(const std::string& option):stress(option=="--stress"),profile(option=="--profile") {}
    bool enabled() const {return stress || profile;}

    static void key(GLFWwindow* window,int code) {
        auto callback=glfwSetKeyCallback(window,nullptr);
        glfwSetKeyCallback(window,callback);
        callback(window,code,0,GLFW_PRESS,0);
    }
    static void memory() {
#ifdef __APPLE__
        mach_task_basic_info_data_t info{};
        mach_msg_type_number_t count=MACH_TASK_BASIC_INFO_COUNT;
        if(task_info(mach_task_self(),MACH_TASK_BASIC_INFO,reinterpret_cast<task_info_t>(&info),&count)==KERN_SUCCESS)
            std::cout<<" RSS_MiB="<<double(info.resident_size)/1048576;
#endif
        std::cout<<std::endl;
    }
    static void require(bool ok,const char* reason) {
        if(!ok) throw std::runtime_error(reason);
    }
    void before(GLFWwindow* w,Gallery& g,MuseumUI& ui) {
        auto press=[&](int code){key(w,code);};
        if(stress) {
            if(step==0) {
                require(mode==Mode::Gallery,"启动模式错误");
                auto pose=walk.view();
                glfwIconifyWindow(w);
                for(int i=0;i<12 && !glfwGetWindowAttrib(w,GLFW_ICONIFIED);++i) glfwWaitEventsTimeout(.05);
                std::cout<<"iconified="<<glfwGetWindowAttrib(w,GLFW_ICONIFIED);
                glfwRestoreWindow(w); glfwFocusWindow(w);
                for(int i=0;i<20 && (glfwGetWindowAttrib(w,GLFW_ICONIFIED)||!glfwGetWindowAttrib(w,GLFW_FOCUSED));++i)
                    glfwWaitEventsTimeout(.05);
                std::cout<<" restored="<<!glfwGetWindowAttrib(w,GLFW_ICONIFIED)<<std::endl;
                require(walk.view()==pose,"恢复窗口后视角改变");
                released=false; walk.capture(w,true);
                ui.start(glfwGetTime()-1);
                return;
            }
            if(step%2==1) {
                press(GLFW_KEY_TAB);
                require(mode==Mode::Inspection,"未进入鉴赏");
                press(GLFW_KEY_RIGHT);
                require(g.current().id==1+(step/2+1)%3,"展品顺序错误");
                if(camera.scroll) {
                    auto t=glfwGetTime();
                    bool old=g.complete;
                    press(GLFW_KEY_F);
                    require(g.fullScroll && g.complete!=old,"长卷切换失败");
                    std::cout<<"scroll_ms="<<(glfwGetTime()-t)*1000<<std::endl;
                    if(!cached) cached=g.fullScroll.get();
                    require(cached==g.fullScroll.get(),"完整长卷被重新创建");
                    auto btn=glfwSetMouseButtonCallback(w,nullptr); glfwSetMouseButtonCallback(w,btn);
                    auto pos=glfwSetCursorPosCallback(w,nullptr); glfwSetCursorPosCallback(w,pos);
                    glfwSetCursorPos(w,400,300);
                    btn(w,1,GLFW_PRESS,0);pos(w,camera.x+15,camera.y);
                    btn(w,1,GLFW_RELEASE,0);
                    require(camera.yaw!=0 && camera.target==glm::vec3(0),"画卷右键旋转错误");
                    press(GLFW_KEY_R);
                }
                press(GLFW_KEY_A); require(g.running(),"自动旋转失败");
                press(GLFW_KEY_SPACE); require(!g.running(),"暂停失败");
                press(GLFW_KEY_SPACE); require(g.running(),"恢复失败");
                press(GLFW_KEY_A);
                press(GLFW_KEY_I);require(panel.clean,"沉浸模式失败");
                press(GLFW_KEY_I);
                press(GLFW_KEY_F1);require(panel.help,"F1 失败");press(GLFW_KEY_F1);
                press(GLFW_KEY_B);press(GLFW_KEY_B);
                press(GLFW_KEY_1+step/2%4);
                press(GLFW_KEY_L);
                panel.lightUntil=0;
            } else {
                press(GLFW_KEY_ESCAPE);
                require(mode==Mode::Gallery,"未返回展厅");
                press(GLFW_KEY_H);
                require(shadowsEnabled==(step%4==0),"阴影开关错误");
            }
            return;
        }
        if(times.empty()) {
            if(phase==1) press(GLFW_KEY_H);
            if(phase==2) {press(GLFW_KEY_TAB);press(GLFW_KEY_A);}
            if(phase==3) press(GLFW_KEY_LEFT);
            if(phase==4) {
                press(GLFW_KEY_A);press(GLFW_KEY_LEFT);press(GLFW_KEY_F);
                require(g.complete,"未加载完整长卷");
                camera.zoom=10; panel.expanded=false;panel.info=0;
            }
            ui.start(glfwGetTime()-9);
            glFinish();
            start=last=glfwGetTime();
        }
        float t=float(glfwGetTime()-start);
        if(phase<2) {
            walk.yaw=.12f*std::sin(2.1f*t);
            walk.position.z=5.6f-.65f*std::sin(t);
        } else if(phase==4) camera.target.x=.80f*std::sin(t);
    }

    bool after(GLFWwindow* w,int width,int height) {
        if(stress) {
            if(!step) saveFrame(captures/"fresh.tga",width,height);
            // 抽样检测全黑帧，同时由 draw(verify) 检查 GPU 对象与纹理绑定。
            unsigned char brightest=0;
            for(int i=1;i<=9;i++) {
                unsigned char p[4]{};
                glReadPixels(width*i/10,height/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);
                brightest=std::max({brightest,p[0],p[1],p[2]});
            }
            require(brightest>20,"疑似空白帧");
        }
        glfwSwapBuffers(w);
        glfwPollEvents();
        require(glGetError()==GL_NO_ERROR,"验证期间出现 OpenGL 错误");
        if(stress) {
            if(step%20==0){std::cout<<"stress frame="<<step;memory();}
            if(++step<=120) return false;
            require(shadowsEnabled && cached,"状态未复原");
            std::cout<<"120 mode / 60 exhibit / 20 scroll switches OK\n";
            return true;
        }
        double now=glfwGetTime();
        if(now-start>=6.1) {glFinish();now=glfwGetTime();}
        times.push_back((now-last)*1000);last=now;
        if(now-start<6.1) return false;
        std::sort(times.begin(),times.end());
        auto percentile=[&](double q){return times[size_t(std::ceil(q*times.size()))-1];};
        const char* labels[]={"hall_on","hall_off","bell","jar","scroll10x"};
        std::cout<<labels[phase]<<" "<<width<<"x"<<height<<" seconds="<<now-start
                 <<" fps="<<times.size()/(now-start)<<" mean_ms="<<(now-start)*1000/times.size()
                 <<" p95_ms="<<percentile(.95)<<" p99_ms="<<percentile(.99);
        memory();
        times.clear();
        if(++phase<5) return false;
        auto begin=glfwGetTime();
        auto cpu=std::clock();
        int wakeups=0;
        while(glfwGetTime()-begin<2) {
            glfwWaitEventsTimeout(std::max(.001,2-(glfwGetTime()-begin)));
            ++wakeups;
        }
        std::cout<<"idle_wait_s="<<glfwGetTime()-begin<<" wakeups="<<wakeups
                 <<" process_cpu_s="<<double(std::clock()-cpu)/CLOCKS_PER_SEC<<std::endl;
        return true;
    }
};
