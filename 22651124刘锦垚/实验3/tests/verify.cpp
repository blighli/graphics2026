#include "pick.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
bool close(Vec3 a, Vec3 b) { return length(a-b) < 2.e-5f; }

void parserTests() {
    auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    auto folder = fs::current_path()/fs::u8path(u8"中文路径 "+std::to_string(stamp));
    check(fs::create_directory(folder), "cannot create fixture directory");
    auto file = folder/"sample.obj";
    auto mtl = folder/"color.mtl";
    std::ofstream(mtl) << "newmtl test\nKd 0.3 0.8 0.7\nNs 47\n";
    std::ofstream(file) <<
        "mtllib color.mtl\no quad\nusemtl test\n"
        "v 1 1 2\nv 3 1 2\nv 3 3 2\nv 1 3 2\n"
        "vn 0 0 2\nvt 0 0\n"
        "f -4 -3 -2 -1  # a convex quad without normals\n"
        "g mixed\nf 1/1 2/1 3/1\nf 1//1 2//1 3//1\nf -4/1/-1 -3/1/-1 -2/1/-1\n"
        "f 1 1 1\n";
    auto m=loadObj(file);
    check(m.vertices.size()==15 && m.skipped==1 && m.batches.size()==2, "polygon or group parsing");
    for (const auto& v:m.vertices) check(close(v.normal,{0,0,1}), "normal reconstruction");
    check(close(m.center,{2,2,2}) && close(m.world({2,2,2}),{}), "centering");
    check(m.materials.size()==1 && m.materials[0].gloss==47 &&
          close(m.materials[0].diffuse,{.3f,.8f,.7f}), "material parsing");
    Camera view; view.aim({0,0,9}, {}, 40, false);
    check(focusAt(view,m,false,0,0,0,1) && close(view.target(),{}), "triangle picking");
    for (const char* bad : {"f 0 1 2", "f -4 1 2", "f 1 2 4", "f 1 2",
                            "f 1//2 2 3", "f 1/9 2 3", "f 1 1 1", "f 1 2 x", ""}) {
        std::ofstream(file) << "v 0 0 0\nv 1 0 0\nv 0 1 0\n" << bad << "\n";
        bool failed = false;
        try { loadObj(file); } catch (const std::runtime_error&) { failed = true; }
        check(failed, "malformed model accepted");
    }
    fs::remove(file); fs::remove(mtl); fs::remove(folder);
    std::cout << "OBJ: 4 index forms, negative indices, MTL, Unicode, 9 invalid inputs OK\n";
}

void cameraTests(const Model& model) {
    Camera cam;
    for (float aspect : {.56f, 1.f, 1.6f, 2.39f}) {
        cam.home(model,aspect);
        for (const auto& v : model.vertices) {
            Vec3 delta=model.world(v.position)-cam.eye;
            float d=dot(delta,cam.forward())*std::tan(.5f*cam.fovy);
            check(std::abs(dot(delta,cam.up()))<=d && std::abs(dot(delta,cam.right()))<=d*aspect,
                  "camera clips object");
        }
    }
    cam.home(model,1.6f);
    Vec3 center=cam.target();
    float dist=cam.distance;
    cam.turn(159,-35); cam.pan(45,90,800); cam.zoom(2);
    check(close(cam.target(),center) && cam.distance<dist, "orbit pivot did not stay fixed");
    cam.fly=true;
    Vec3 initial=cam.eye;
    cam.turn(-70,200);
    check(close(initial,cam.eye), "turning in fly mode moved eye");
    cam.walk({1,1,1},.75f);
    check(std::abs(length(cam.eye-initial)-.75f)<.0001f, "fly step length");
    cam.home(model,1.6f);
    check(!focusAt(cam,model,true,0,-.98f,.98f,1.6f), "empty background hit");
    check(focusAt(cam,model,true,.32f,0,0,1.6f), "model center was not selectable");
    std::cout << "Camera: 4 aspect ratios, orbit, pan, zoom, fly, pick OK\n";
}

void joints() {
    using namespace motion;
    float maxError=0;
    for (int i=0; i<720; ++i) {
        float phase = radians(.5f*i);
        for (std::string side : {"A","B"}) {
            auto drive=transform("Driver1",phase), bar=transform("Rod"+side,phase);
            auto coupling=transform("Coupler"+side,phase), slide=transform("Slide"+side,phase);
            Vec3 pin = side=="A" ? Vec3{crank,0,0} : Vec3{0,crank,0};
            Vec3 slider=hub-Vec3{rod,0,0};
            maxError=std::max({maxError, length(bar.point(hub)-drive.point(hub+pin)),
                length(bar.point(hub)-coupling.point(hub)), length(bar.point(slider)-slide.point(slider)),
                std::abs(length(bar.point(slider)-bar.point(hub))-rod)});
        }
    }
    check(maxError<.00001f, "broken crank constraint");
    std::cout << "Mechanism: 720 phases per side, max joint/length error " << maxError << '\n';
}
}

int main() {
    try {
        // 直接验证随可执行文件分发的资源，避免 Windows 窄字符命令行损坏中文目录。
        auto model=loadObj(fs::current_path()/"assets"/"qinglan.obj");
        std::set<std::string> groups;
        for (const auto& batch:model.batches) groups.insert(batch.group);
        check(model.positions==74833 && model.faces==65958 && model.vertices.size()/3==142264 &&
              model.skipped==0 && groups.size()==23 && model.materials.size()==21, "asset statistics");
        for (const auto& v:model.vertices)
            check(std::abs(length(v.normal)-1)<.0001f, "invalid vertex normal");
        parserTests();
        cameraTests(model);
        joints();
        std::cout << "All checks passed\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
