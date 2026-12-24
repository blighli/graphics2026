#include <OpenGL/gl.h>
#include <OpenGL/glu.h>
#include <GLUT/glut.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

struct Vec3 { float x=0, y=0, z=0; };
Vec3 operator+(Vec3 a, Vec3 b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
Vec3 operator-(Vec3 a, Vec3 b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
Vec3 operator*(Vec3 a, float s) { return {a.x*s,a.y*s,a.z*s}; }
float dot(Vec3 a, Vec3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
Vec3 cross(Vec3 a, Vec3 b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
Vec3 normal(Vec3 a) { float l=std::sqrt(dot(a,a)); return l>1e-7f?a*(1.f/l):Vec3{0,1,0}; }
struct Vertex { Vec3 p,n,c; };
std::vector<Vertex> mesh;
std::map<std::string,Vec3> materials;
std::string modelPath="assets/observatory.obj";
GLuint program=0;
int width=1200,height=800, lastX=0,lastY=0,dragButton=-1;
int mode=0; // 0: model transform, 1: free camera
bool lights[3]={true,true,true};
float modelYaw=25,modelPitch=-8,modelScale=1,modelX=0,modelY=0;
Vec3 camera={0,5,18}; float cameraYaw=0,cameraPitch=-9;
float orbitDistance=19;
float cameraStep=.6f;

static std::string directory(const std::string& p) {
    size_t i=p.find_last_of('/'); return i==std::string::npos?"":p.substr(0,i+1);
}
static void loadMtl(const std::string& path) {
    std::ifstream in(path); std::string line,name;
    while(std::getline(in,line)) {
        std::istringstream ss(line); std::string key; ss>>key;
        if(key=="newmtl") ss>>name;
        else if(key=="Kd" && !name.empty()) ss>>materials[name].x>>materials[name].y>>materials[name].z;
    }
}
static int indexOf(int i,int n) { return i>0?i-1:(i<0?n+i:-1); }
static bool loadObj(const std::string& path) {
    std::ifstream in(path); if(!in) return false;
    std::vector<Vec3> positions,normals; mesh.clear();
    Vec3 color={.75f,.8f,.86f}; std::string line;
    while(std::getline(in,line)) {
        std::istringstream ss(line); std::string key; ss>>key;
        if(key=="v") { Vec3 v; ss>>v.x>>v.y>>v.z; positions.push_back(v); }
        else if(key=="vn") { Vec3 n; ss>>n.x>>n.y>>n.z; normals.push_back(normal(n)); }
        else if(key=="mtllib") { std::string file; ss>>file; loadMtl(directory(path)+file); }
        else if(key=="usemtl") { std::string name; ss>>name; if(materials.count(name)) color=materials[name]; }
        else if(key=="f") {
            std::vector<Vertex> face; std::string token;
            while(ss>>token) {
                int vi=0;
                // Read the position field before the first slash (v, v/vt, or v/vt/vn).
                std::istringstream ts(token.substr(0,token.find('/'))); ts>>vi;
                int idx=indexOf(vi,(int)positions.size());
                if(idx>=0 && idx<(int)positions.size()) face.push_back({positions[idx],{},color});
            }
            for(size_t i=1;i+1<face.size();++i) {
                Vertex a=face[0],b=face[i],c=face[i+1];
                a.n=b.n=c.n=normal(cross(b.p-a.p,c.p-a.p));
                mesh.push_back(a);mesh.push_back(b);mesh.push_back(c);
            }
        }
    }
    if(mesh.empty()) return false;
    Vec3 lo=mesh[0].p,hi=lo;
    for(auto &v:mesh) { lo.x=std::min(lo.x,v.p.x);lo.y=std::min(lo.y,v.p.y);lo.z=std::min(lo.z,v.p.z);
        hi.x=std::max(hi.x,v.p.x);hi.y=std::max(hi.y,v.p.y);hi.z=std::max(hi.z,v.p.z); }
    Vec3 center=(lo+hi)*.5f; float extent=std::max({hi.x-lo.x,hi.y-lo.y,hi.z-lo.z});
    float scale=extent>0?10.f/extent:1.f;
    for(auto &v:mesh) v.p=(v.p-center)*scale;
    std::printf("Loaded %s: %zu triangles\n",path.c_str(),mesh.size()/3);
    return true;
}
static const char* vertexSource=R"GLSL(#version 120
varying vec3 P, N, C;
void main() {
    vec4 p=gl_ModelViewMatrix*gl_Vertex;
    P=p.xyz; N=normalize(gl_NormalMatrix*gl_Normal.xyz); C=gl_Color.rgb;
    gl_Position=gl_ProjectionMatrix*p;
}
)GLSL";
static const char* fragmentSource=R"GLSL(#version 120
varying vec3 P, N, C;
uniform vec3 lightPos[3], lightColor[3];
uniform int lightOn[3];
void main() {
    vec3 n=normalize(N), v=normalize(-P), sum=C*0.13;
    for(int i=0;i<3;i++) {
        if(lightOn[i]==0) continue;
        vec3 l=normalize(lightPos[i]-P);
        float d=max(dot(n,l),0.0);
        float spec=pow(max(dot(reflect(-l,n),v),0.0),32.0);
        sum+=lightColor[i]*(C*d*0.7+vec3(spec*0.23));
    }
    gl_FragColor=vec4(min(sum,vec3(1.0)),1.0);
}
)GLSL";
static GLuint shader(GLenum type,const char* src) {
    GLuint s=glCreateShader(type); glShaderSource(s,1,&src,nullptr); glCompileShader(s);
    GLint ok=0; glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
    if(!ok) { char log[4096]; glGetShaderInfoLog(s,sizeof(log),nullptr,log); std::fprintf(stderr,"Shader: %s\n",log); exit(1); }
    return s;
}
static void setupShader() {
    GLuint vs=shader(GL_VERTEX_SHADER,vertexSource),fs=shader(GL_FRAGMENT_SHADER,fragmentSource);
    program=glCreateProgram();glAttachShader(program,vs);glAttachShader(program,fs);glLinkProgram(program);
    GLint ok=0;glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if(!ok) { char log[4096];glGetProgramInfoLog(program,sizeof(log),nullptr,log);std::fprintf(stderr,"Link: %s\n",log);exit(1); }
    glDeleteShader(vs);glDeleteShader(fs);
}
static void textAt(int x,int y,const std::string& s) {
    glRasterPos2i(x,y);for(char c:s) glutBitmapCharacter(GLUT_BITMAP_8_BY_13,c);
}
static void hud() {
    glUseProgram(0);glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();gluOrtho2D(0,width,0,height);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();glColor3f(.88f,.95f,1);
    textAt(18,height-24,"OBSERVATORY | OBJ MODEL VIEWER");
    textAt(18,height-43,mode==0?"MODE: MODEL   Drag left: rotate | Drag right: pan | Wheel: scale | Arrows: translate":"MODE: CAMERA   Drag left: look | W/A/S/D: move | Q/E: down/up");
    textAt(18,height-62,"TAB: switch mode   1/2/3: toggle lights   +/-: scale or speed   R: reset   ESC: quit");
    char buf[100];std::snprintf(buf,sizeof(buf),"TRIANGLES: %zu    LIGHTS: %d %d %d",mesh.size()/3,lights[0],lights[1],lights[2]);
    textAt(18,20,buf);
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glEnable(GL_DEPTH_TEST);
}
static void grid() {
    glUseProgram(0);glDisable(GL_LIGHTING);glLineWidth(1);
    glBegin(GL_LINES);
    for(int i=-20;i<=20;i++) { glColor3f(i==0?.25f:.12f,i==0?.6f:.32f,i==0?.65f:.4f);
        glVertex3f((float)i,-5.15f,-20);glVertex3f((float)i,-5.15f,20);
        glVertex3f(-20,-5.15f,(float)i);glVertex3f(20,-5.15f,(float)i); }
    glEnd();
}
static Vec3 transformPoint(const float* m,Vec3 p) {
    return {m[0]*p.x+m[4]*p.y+m[8]*p.z+m[12],m[1]*p.x+m[5]*p.y+m[9]*p.z+m[13],m[2]*p.x+m[6]*p.y+m[10]*p.z+m[14]};
}
static void captureIfRequested() {
    static bool done=false;const char* file=std::getenv("GRAPHICS_CAPTURE");
    if(done||!file)return;done=true;
    std::vector<unsigned char> pixels((size_t)width*height*3);
    glPixelStorei(GL_PACK_ALIGNMENT,1);glReadBuffer(GL_BACK);
    glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
    std::ofstream out(file,std::ios::binary);out<<"P6\n"<<width<<" "<<height<<"\n255\n";
    for(int y=height-1;y>=0;--y)out.write((char*)pixels.data()+(size_t)y*width*3,(size_t)width*3);
    out.close();std::printf("Captured %s\n",file);std::exit(0);
}
static void display() {
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();gluPerspective(55.0,(double)width/height,.1,300);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    if(mode==0) gluLookAt(0,6,orbitDistance,0,0,0,0,1,0);
    else {
        float ya=cameraYaw*.0174532925f,pa=cameraPitch*.0174532925f;
        Vec3 forward={std::sin(ya)*std::cos(pa),std::sin(pa),-std::cos(ya)*std::cos(pa)};
        Vec3 at=camera+forward;gluLookAt(camera.x,camera.y,camera.z,at.x,at.y,at.z,0,1,0);
    }
    float view[16];glGetFloatv(GL_MODELVIEW_MATRIX,view);
    grid();glUseProgram(program);
    const Vec3 lp[3]={{-8,10,6},{7,4,-6},{0,-1,9}};
    const Vec3 lc[3]={{1,.79,.6},{.36,.61,1},{.65,1,.76}};
    for(int i=0;i<3;i++) {
        char key[40];std::snprintf(key,sizeof(key),"lightPos[%d]",i);Vec3 p=transformPoint(view,lp[i]);
        glUniform3f(glGetUniformLocation(program,key),p.x,p.y,p.z);
        std::snprintf(key,sizeof(key),"lightColor[%d]",i);glUniform3f(glGetUniformLocation(program,key),lc[i].x,lc[i].y,lc[i].z);
        std::snprintf(key,sizeof(key),"lightOn[%d]",i);glUniform1i(glGetUniformLocation(program,key),lights[i]);
    }
    glPushMatrix();glTranslatef(modelX,modelY,0);glRotatef(modelYaw,0,1,0);glRotatef(modelPitch,1,0,0);glScalef(modelScale,modelScale,modelScale);
    glBegin(GL_TRIANGLES);
    for(const auto &v:mesh) {glColor3f(v.c.x,v.c.y,v.c.z);glNormal3f(v.n.x,v.n.y,v.n.z);glVertex3f(v.p.x,v.p.y,v.p.z);}
    glEnd();glPopMatrix();hud();captureIfRequested();glutSwapBuffers();
}
static void reset() {modelYaw=25;modelPitch=-8;modelScale=1;modelX=modelY=0;camera={0,5,18};cameraYaw=0;cameraPitch=-9;orbitDistance=19;cameraStep=.6f;}
static void keyboard(unsigned char key,int,int) {
    if(key==27) exit(0);
    if(key==9) mode=1-mode;
    if(key>='1'&&key<='3') lights[key-'1']=!lights[key-'1'];
    if(key=='r'||key=='R') reset();
    if(key=='+'||key=='=') {if(mode==0)modelScale=std::min(modelScale*1.1f,5.f);else cameraStep=std::min(cameraStep*1.2f,3.f);}
    if(key=='-'||key=='_') {if(mode==0)modelScale=std::max(modelScale/1.1f,.1f);else cameraStep=std::max(cameraStep/1.2f,.1f);}
    if(mode==1) {
        float a=cameraYaw*.0174532925f;Vec3 f={std::sin(a),0,-std::cos(a)},r={std::cos(a),0,std::sin(a)};
        switch(key) {case 'w':case 'W':camera=camera+f*cameraStep;break;case 's':case 'S':camera=camera-f*cameraStep;break;
            case 'a':case 'A':camera=camera-r*cameraStep;break;case 'd':case 'D':camera=camera+r*cameraStep;break;
            case 'q':case 'Q':camera.y-=cameraStep;break;case 'e':case 'E':camera.y+=cameraStep;break;}
    }
    glutPostRedisplay();
}
static void arrows(int key,int,int) {
    if(mode==0) {if(key==GLUT_KEY_LEFT)modelX-=.3f;if(key==GLUT_KEY_RIGHT)modelX+=.3f;
        if(key==GLUT_KEY_UP)modelY+=.3f;if(key==GLUT_KEY_DOWN)modelY-=.3f;}
    glutPostRedisplay();
}
static void mouse(int button,int state,int x,int y) {
    if(state==GLUT_DOWN) {lastX=x;lastY=y;dragButton=button;
        float a=cameraYaw*.0174532925f;Vec3 forward={std::sin(a),0,-std::cos(a)};
        if(button==3) {if(mode==0)modelScale=std::min(modelScale*1.1f,5.f);else camera=camera+forward*cameraStep;}
        if(button==4) {if(mode==0)modelScale=std::max(modelScale/1.1f,.1f);else camera=camera-forward*cameraStep;}}
    else dragButton=-1;glutPostRedisplay();
}
static void motion(int x,int y) {
    int dx=x-lastX,dy=y-lastY;lastX=x;lastY=y;
    if(mode==0) {if(dragButton==GLUT_LEFT_BUTTON) {modelYaw+=dx*.5f;modelPitch+=dy*.5f;}
        else if(dragButton==GLUT_RIGHT_BUTTON) {modelX+=dx*.015f;modelY-=dy*.015f;}}
    else if(dragButton==GLUT_LEFT_BUTTON) {cameraYaw+=dx*.3f;cameraPitch=std::clamp(cameraPitch-dy*.3f,-89.f,89.f);}
    glutPostRedisplay();
}
static void reshape(int w,int h) {width=std::max(w,1);height=std::max(h,1);glViewport(0,0,width,height);glutPostRedisplay();}
int main(int argc,char** argv) {
    if(argc>1) modelPath=argv[1];
    if(!loadObj(modelPath)) {std::fprintf(stderr,"Cannot load OBJ: %s\n",modelPath.c_str());return 1;}
    glutInit(&argc,argv);glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGBA|GLUT_DEPTH);glutInitWindowSize(width,height);
    glutCreateWindow("Experiment 3 - Complex Model Viewer");glClearColor(.025f,.045f,.075f,1);glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);
    setupShader();glutDisplayFunc(display);glutReshapeFunc(reshape);glutKeyboardFunc(keyboard);
    glutSpecialFunc(arrows);glutMouseFunc(mouse);glutMotionFunc(motion);glutMainLoop();
}
