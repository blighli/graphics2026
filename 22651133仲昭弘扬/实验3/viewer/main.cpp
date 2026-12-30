#include <windows.h>
#include <GLFW/glfw3.h>
#include <GL/glext.h>
#include <GL/glu.h>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <vector>

namespace fs = std::filesystem;
using namespace std;

struct Vec {
    double x, y, z;
    Vec operator+(Vec b) const { return {x+b.x, y+b.y, z+b.z}; }
    Vec operator-(Vec b) const { return {x-b.x, y-b.y, z-b.z}; }
    Vec operator*(double k) const { return {x*k, y*k, z*k}; }
};

Vec cross(Vec a, Vec b) {
    return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}

Vec unit(Vec v) {
    double length = sqrt(v.x*v.x + v.y*v.y + v.z*v.z);
    return length > 0 ? v*(1/length) : Vec{0,1,0};
}

struct Material {
    Vec diffuse{.6,.6,.6}, specular{.04,.04,.04};
    double gloss = 24;
};

struct Vertex { Vec p, n; Material material; };

map<string, Material> materials(const fs::path& path) {
    ifstream file(path);
    map<string, Material> palette;
    string line, key, name;
    while (getline(file, line)) {
        istringstream row(line);
        if (!(row >> key)) continue;
        if (key == "newmtl") row >> name;
        if (name.empty()) continue;
        Material& m = palette[name];
        if (key == "Ns") row >> m.gloss;
        if (key == "Kd" || key == "Ks") {
            Vec& c = key == "Kd" ? m.diffuse : m.specular;
            row >> c.x >> c.y >> c.z;
        }
    }
    return palette;
}

vector<Vertex> loadObj(const fs::path& path) {
    ifstream file(path);
    vector<Vec> points, normals;
    vector<Vertex> mesh;
    map<string, Material> palette;
    Material material;
    string line, key, name;
    while (getline(file, line)) {
        istringstream row(line);
        if (!(row >> key)) continue;
        if (key == "v" || key == "vn") {
            Vec v;
            if (!(row >> v.x >> v.y >> v.z)) throw runtime_error("Invalid vertex");
            (key == "v" ? points : normals).push_back(v);
        } else if (key == "mtllib" && row >> name) {
            palette = materials(path.parent_path()/name);
        } else if (key == "usemtl" && row >> name) {
            material = palette[name];
        } else if (key == "f") {
            vector<Vertex> face;
            string token;
            while (row >> token && token[0] != '#') {
                int i = stoi(token);
                Vec p = points.at(i > 0 ? i-1 : points.size()+i);
                Vec n{};
                auto slash = token.rfind('/');
                if (slash != token.find('/') && slash+1 < token.size()) {
                    int j = stoi(token.substr(slash+1));
                    n = normals.at(j > 0 ? j-1 : normals.size()+j);
                }
                face.push_back({p,n,material});
            }
            for (size_t i=2; i<face.size(); ++i) {
                Vec n = unit(cross(face[i-1].p-face[0].p, face[i].p-face[0].p));
                for (auto v : {face[0], face[i-1], face[i]}) {
                    if (!v.n.x && !v.n.y && !v.n.z) v.n = n;
                    mesh.push_back(v);
                }
            }
        }
    }
    if (mesh.empty()) throw runtime_error("Cannot read OBJ faces");
    Vec lo=mesh.front().p, hi=lo;
    for (auto& v : mesh) {
        lo = {min(lo.x,v.p.x), min(lo.y,v.p.y), min(lo.z,v.p.z)};
        hi = {max(hi.x,v.p.x), max(hi.y,v.p.y), max(hi.z,v.p.z)};
    }
    Vec size = hi-lo;
    double extent = max({size.x,size.y,size.z});
    if (!extent) throw runtime_error("Zero size model");
    for (auto& v : mesh) {
        v.p = (v.p-(lo+hi)*.5)*(8/extent);
        v.p.y += size.y*4/extent - 1.5;
    }
    return mesh;
}

template<class T> T entry(const char* name) {
    auto fn = glfwGetProcAddress(name);
    if (!fn) throw runtime_error(name);
    return reinterpret_cast<T>(fn);
}

GLuint shader(GLenum type, const fs::path& file) {
    ifstream in(file);
    string source((istreambuf_iterator<char>(in)), {});
    const char* code = source.c_str();
    auto id = entry<PFNGLCREATESHADERPROC>("glCreateShader")(type);
    entry<PFNGLSHADERSOURCEPROC>("glShaderSource")(id,1,&code,nullptr);
    entry<PFNGLCOMPILESHADERPROC>("glCompileShader")(id);
    GLint ok;
    entry<PFNGLGETSHADERIVPROC>("glGetShaderiv")(id,GL_COMPILE_STATUS,&ok);
    if (!ok) {
        char log[2048]{};
        entry<PFNGLGETSHADERINFOLOGPROC>("glGetShaderInfoLog")(id,sizeof log,nullptr,log);
        throw runtime_error(log);
    }
    return id;
}

void box(double x, double y, double z, double w, double h, double d, Vec color) {
    Vec corners[8];
    for (int i=0; i<8; i++)
        corners[i]={x+(i&1 ? w : -w)/2, y+(i&2 ? h : -h)/2, z+(i&4 ? d : -d)/2};
    const int faces[][4]={{0,2,3,1},{4,5,7,6},{0,4,6,2},{1,3,7,5},{0,1,5,4},{2,6,7,3}};
    glColor3d(color.x,color.y,color.z);
    glBegin(GL_QUADS);
    for (auto& face : faces) {
        auto n=unit(cross(corners[face[1]]-corners[face[0]],corners[face[2]]-corners[face[0]]));
        glNormal3d(n.x,n.y,n.z);
        for (int i : face) glVertex3d(corners[i].x,corners[i].y,corners[i].z);
    }
    glEnd();
}

void hangar() {
    Vec wall{.31,.35,.40}, door{.17,.23,.28}, steel{.08,.10,.13};
    glTexCoord1d(0);
    box(0,-1.6,0,24,.2,28,{.33,.35,.37});
    box(0,7.1,0,24,.2,28,wall);
    for (int side : {-1,1}) {
        box(12*side,2.8,0,.1,8.6,28,wall);
        box(0,2.8,14*side,24,8.6,.1,wall);
        box(3.53*side,1.4,-13.85,7,5.8,.12,door);
    }
    box(0,4.38,-13.8,14.4,.16,.22,steel);

    box(-1.8,-1.44,3.35,.6,.12,.48,steel);
    box(-1.8,-.76,3.35,.065,1.32,.065,steel);
    box(-1.8,-.04,3.35,.55,.38,.22,steel);
    glTexCoord1d(1);
    box(-4.77,6.96,4.93,10,.05,9,{1,.87,.68});
    glTexCoord1d(2);
    box(-1.8,-.04,3.22,.57,.39,.09,{.4,.76,1});
    glTexCoord1d(3);
    box(2.1,4.84,-13.86,8,.59,.12,{.72,.83,1});
}

struct Camera {
    Vec target{};
    double yaw=.69, pitch=.46, distance=11.6;
    bool fly=false;
    Vec direction() const {
        return {-sin(yaw)*cos(pitch), -sin(pitch), -cos(yaw)*cos(pitch)};
    }
    Vec right() const { return {cos(yaw),0,-sin(yaw)}; }
    Vec eye() const { return target-direction()*distance; }
} cam;
float lights[] = {1,1,1};

void key(GLFWwindow* w, int k, int, int action, int) {
    if (action != GLFW_PRESS) return;
    if (k == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w,1);
    if (k == GLFW_KEY_R) cam = Camera{};
    if (k == GLFW_KEY_TAB) {
        if (cam.fly) {
            Vec p = cam.eye();
            double range = sqrt(p.x*p.x + p.y*p.y + p.z*p.z);
            if (range < .2) cam = Camera{};
            else {
                cam.distance = range;
                cam.yaw = atan2(p.x,p.z);
                cam.pitch = asin(clamp(p.y/range,-.999,.999));
                cam.target = {};
            }
            cam.fly = false;
        } else cam.fly = true;
    }
    if (k=='W' || k=='A' || k=='S' || k=='D' || k=='Q' || k=='E') cam.fly=true;
    if (k >= GLFW_KEY_1 && k <= GLFW_KEY_3) lights[k-GLFW_KEY_1] = !lights[k-GLFW_KEY_1];
    glfwSetWindowTitle(w,cam.fly ? "Walk | WASD: move | QE: down/up | Left: look | Tab: Orbit" : "Orbit | Left: rotate | Right: pan | Wheel: zoom | WASD: Walk");
}

void drag(GLFWwindow* w,double x,double y) {
    static double lastX=x,lastY=y;
    double dx=x-lastX, dy=y-lastY;
    lastX=x;
    lastY=y;
    if (glfwGetMouseButton(w,GLFW_MOUSE_BUTTON_LEFT)) {
        Vec eye=cam.eye();
        cam.yaw -= dx*.005;
        cam.pitch = clamp(cam.pitch+dy*.005,-1.54,1.54);
        if (cam.fly) cam.target = eye + cam.direction()*cam.distance;
    } else if (glfwGetMouseButton(w,GLFW_MOUSE_BUTTON_RIGHT)) {
        Vec up = cross(cam.right(),cam.direction());
        cam.target = cam.target+(up*dy-cam.right()*dx)*(.0014*cam.distance);
    }
}

void scroll(GLFWwindow*,double,double delta) {
    if (cam.fly) cam.target = cam.target + cam.direction()*(delta*.45);
    else cam.distance = clamp(cam.distance*exp(-delta*.12),.4,20.);
}

int main(int argc,char** argv) try {
    wchar_t exe[32768];
    GetModuleFileNameW(nullptr,exe,32768);
    auto dir=fs::path(exe).parent_path();
    auto mesh=loadObj(argc>1 ? fs::path(argv[1]) : dir/"plane.obj");
    if (!glfwInit()) throw runtime_error("GLFW init failed");
    glfwWindowHint(GLFW_STENCIL_BITS,8);
    glfwWindowHint(GLFW_SAMPLES,8);
    int left, top, width, height;
    glfwGetMonitorWorkarea(glfwGetPrimaryMonitor(), &left, &top, &width, &height);
    double scale = min({1.0, width*.92/1800, height*.89/1224});
    auto w=glfwCreateWindow(int(1800*scale),int(1224*scale),"Orbit | WASD: Walk | Tab: Switch | R: Reset",nullptr,nullptr);
    if (!w) throw runtime_error("OpenGL context failed");
    glfwMakeContextCurrent(w);
    glfwSwapInterval(1);
    glEnable(GL_MULTISAMPLE);
    GLint samples = 0;
    glGetIntegerv(GL_SAMPLES, &samples);
    int pixelWidth, pixelHeight;
    glfwGetFramebufferSize(w, &pixelWidth, &pixelHeight);
    cout << pixelWidth << " x " << pixelHeight << ", MSAA samples: " << samples << endl;
    glfwSetKeyCallback(w,key);
    glfwSetCursorPosCallback(w,drag);
    glfwSetScrollCallback(w,scroll);
    GLuint program=entry<PFNGLCREATEPROGRAMPROC>("glCreateProgram")();
    auto attach=entry<PFNGLATTACHSHADERPROC>("glAttachShader");
    attach(program,shader(GL_VERTEX_SHADER,dir/"model.vert"));
    attach(program,shader(GL_FRAGMENT_SHADER,dir/"model.frag"));
    entry<PFNGLLINKPROGRAMPROC>("glLinkProgram")(program);
    GLint linked;
    entry<PFNGLGETPROGRAMIVPROC>("glGetProgramiv")(program,GL_LINK_STATUS,&linked);
    if (!linked) throw runtime_error("Shader link failed");
    entry<PFNGLUSEPROGRAMPROC>("glUseProgram")(program);
    auto setLights=entry<PFNGLUNIFORM3FVPROC>("glUniform3fv");
    GLint loc=entry<PFNGLGETUNIFORMLOCATIONPROC>("glGetUniformLocation")(program,"enabled");
    auto setPass=entry<PFNGLUNIFORM1IPROC>("glUniform1i");
    auto pass=entry<PFNGLGETUNIFORMLOCATIONPROC>("glGetUniformLocation")(program,"pass");
    glEnable(GL_DEPTH_TEST);
    glClearColor(.065,.095,.135,1);
    GLuint list=glGenLists(1);
    glNewList(list,GL_COMPILE);
    glBegin(GL_TRIANGLES);
    for (auto& v : mesh) {
        glNormal3d(v.n.x,v.n.y,v.n.z);
        const auto& m = v.material;
        glColor3d(m.diffuse.x, m.diffuse.y, m.diffuse.z);
        glTexCoord4d(m.specular.x, m.specular.y, m.specular.z, m.gloss);
        glVertex3d(v.p.x,v.p.y,v.p.z);
    }
    glEnd();
    glEndList();
    GLuint room=glGenLists(1);
    glNewList(room,GL_COMPILE);
    hangar();
    glEndList();
    double last=glfwGetTime();
    while (!glfwWindowShouldClose(w)) {
        double now=glfwGetTime(), step=3*min(.1,now-last);
        last=now;
        if (cam.fly) {
            auto axis=[&](int a,int b){ return step*(glfwGetKey(w,a)-glfwGetKey(w,b)); };
            Vec forward{-sin(cam.yaw),0,-cos(cam.yaw)};
            cam.target=cam.target+forward*axis('W','S')+cam.right()*axis('D','A');
            cam.target.y+=axis('E','Q');
        }
        auto inside = [](Vec p) {
            return Vec{clamp(p.x,-11.6,11.6),clamp(p.y,-1.15,6.65),clamp(p.z,-13.55,13.55)};
        };
        if (cam.fly) cam.target = inside(cam.eye()) + cam.direction()*cam.distance;
        else {
            cam.target.x=clamp(cam.target.x,-10.,10.);
            cam.target.y=clamp(cam.target.y,-1.,6.);
            cam.target.z=clamp(cam.target.z,-12.,12.);
        }
        int width,height;
        glfwGetFramebufferSize(w,&width,&height);
        if (width && height) {
            glViewport(0,0,width,height);
            glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
            glMatrixMode(GL_PROJECTION);
            glLoadIdentity();
            gluPerspective(42,double(width)/height,.04,160);
            glMatrixMode(GL_MODELVIEW);
            glLoadIdentity();
            Vec p=inside(cam.eye()), t=cam.target;
            gluLookAt(p.x,p.y,p.z,t.x,t.y,t.z,0,1,0);
            setLights(loc,1,lights);
            setPass(pass,1);
            glCallList(room);
            if (lights[0]) {
                setPass(pass,2);
                glEnable(GL_STENCIL_TEST);
                glStencilFunc(GL_EQUAL,0,0xff);
                glStencilOp(GL_KEEP,GL_KEEP,GL_INCR);
                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
                glDepthMask(GL_FALSE);
                glCallList(list);
                glDepthMask(GL_TRUE);
                glDisable(GL_BLEND);
                glDisable(GL_STENCIL_TEST);
            }
            setPass(pass,0);
            glCallList(list);
            glfwSwapBuffers(w);
        }
        glfwWaitEventsTimeout(.016);
    }
    glfwTerminate();
    return 0;
} catch (const exception& e) {
    cerr << e.what() << endl;
    glfwTerminate();
    return 1;
}
