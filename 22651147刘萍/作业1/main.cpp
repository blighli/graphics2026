// 作业1：三维动画基础编程。刘萍，22651147。
#define GL_SILENCE_DEPRECATION
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr float pi = 3.14159265358979323846f;
struct Vec3 {
    float x, y, z;
    Vec3 operator+(Vec3 b) const { return {x+b.x, y+b.y, z+b.z}; }
    Vec3 operator-(Vec3 b) const { return {x-b.x, y-b.y, z-b.z}; }
    Vec3 operator*(float s) const { return {x*s, y*s, z*s}; }
};
float dot(Vec3 a, Vec3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
Vec3 cross(Vec3 a, Vec3 b) { return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x}; }
Vec3 unit(Vec3 v) { const float n=std::sqrt(dot(v,v)); return n>1e-8f?v*(1/n):Vec3{0,1,0}; }

struct Quaternion {
    float w=1, x=0, y=0, z=0;
    Quaternion operator*(Quaternion b) const {
        return {w*b.w-x*b.x-y*b.y-z*b.z, w*b.x+x*b.w+y*b.z-z*b.y,
                w*b.y-x*b.z+y*b.w+z*b.x, w*b.z+x*b.y-y*b.x+z*b.w};
    }
    Quaternion normalized() const {
        const float n=std::sqrt(w*w+x*x+y*y+z*z);
        return {w/n,x/n,y/n,z/n};
    }
    static Quaternion axisAngle(Vec3 axis, float angle) {
        axis=unit(axis); const float s=std::sin(angle/2);
        return {std::cos(angle/2),axis.x*s,axis.y*s,axis.z*s};
    }
    std::array<float,16> matrix() const {
        const auto q=normalized(); const float a=q.x,b=q.y,c=q.z,d=q.w;
        return {{1-2*b*b-2*c*c,2*a*b+2*c*d,2*a*c-2*b*d,0,
                 2*a*b-2*c*d,1-2*a*a-2*c*c,2*b*c+2*a*d,0,
                 2*a*c+2*b*d,2*b*c-2*a*d,1-2*a*a-2*b*b,0,0,0,0,1}};
    }
};

struct Vertex { Vec3 position, normal, color; };
using Mesh=std::vector<Vertex>;
Mesh cube, apple, stem, leaf;
struct State {
    int model=1, width=960, height=720;
    bool rotating=true, wire=false, dragging=false;
    float zoom=1, spin=0;
    Quaternion orientation;
    Vec3 dragStart{};
    Quaternion dragOrientation;
} state;
bool checkRequested=false;
std::string capturePath;
auto previousTick=std::chrono::steady_clock::now();

void triangle(Mesh& mesh, Vertex a, Vertex b, Vertex c) {
    if(dot(cross(b.position-a.position,c.position-a.position),
           cross(b.position-a.position,c.position-a.position))>1e-15f) {
        mesh.insert(mesh.end(),{a,b,c});
    }
}

void makeCube() {
    const Vec3 normals[]={{0,0,1},{1,0,0},{0,1,0},{-1,0,0},{0,-1,0},{0,0,-1}};
    const Vec3 horizontal[]={{1,0,0},{0,0,-1},{1,0,0},{0,0,1},{1,0,0},{-1,0,0}};
    const Vec3 colors[]={{.95f,.28f,.24f},{1,.62f,.15f},{.22f,.76f,.68f},
                         {.55f,.42f,.90f},{.93f,.77f,.25f},{.24f,.53f,.91f}};
    for(int face=0;face<6;face++) {
        const Vec3 n=normals[face],u=horizontal[face],v=cross(n,u),center=n*.72f;
        Vertex a{center-u*.72f-v*.72f,n,colors[face]};
        Vertex b{center+u*.72f-v*.72f,n,colors[face]};
        Vertex c{center+u*.72f+v*.72f,n,colors[face]};
        Vertex d{center-u*.72f+v*.72f,n,colors[face]};
        triangle(cube,a,b,c);triangle(cube,a,c,d);
    }
}

Vec3 applePoint(float latitude, float longitude) {
    const float s=std::sin(latitude),c=std::cos(latitude);
    const float lobes=1+.035f*std::cos(5*longitude)*s*s;
    const float radius=.86f*s*(1+.13f*c)*lobes;
    const float top=latitude/.28f,bottom=(pi-latitude)/.24f;
    return {radius*std::cos(longitude),
            .86f*c-.18f*std::exp(-top*top)+.09f*std::exp(-bottom*bottom),
            radius*std::sin(longitude)};
}
Vertex appleVertex(float latitude,float longitude) {
    Vec3 normal;
    if(latitude<.0001f) normal={0,1,0};
    else if(latitude>pi-.0001f) normal={0,-1,0};
    else {
        constexpr float h=.0005f;
        normal=unit(cross(applePoint(latitude,longitude+h)-applePoint(latitude,longitude-h),
                          applePoint(latitude+h,longitude)-applePoint(latitude-h,longitude)));
    }
    const float stripe=.5f+.5f*std::sin(13*longitude+2*std::sin(latitude*3));
    const float blush=std::sin(latitude)*stripe;
    return {applePoint(latitude,longitude),normal,{.73f+.14f*blush,.045f+.045f*blush,.045f+.012f*blush}};
}
Vec3 leafPoint(float u,float v) {
    const float width=.145f*std::sin(pi*u);
    return {.065f+.58f*u,.94f+.15f*u+.065f*std::sin(pi*u)*(1-v*v),
            -.02f+.11f*u+width*v};
}
Vertex leafVertex(float u,float v) {
    constexpr float h=.0005f;
    const Vec3 du=leafPoint(u+h,v)-leafPoint(u-h,v),dv=leafPoint(u,v+h)-leafPoint(u,v-h);
    const Vec3 n=std::abs(std::sin(pi*u))<.0001f?Vec3{0,1,0}:unit(cross(dv,du));
    const float vein=std::exp(-v*v*100);
    return {leafPoint(u,v),n,{.13f+.12f*vein,.40f+.17f*vein+.08f*u,.065f}};
}
void makeApple() {
    constexpr int rings=48,slices=96;
    for(int j=0;j<rings;j++) for(int i=0;i<slices;i++) {
        const float p=pi*j/rings,q=pi*(j+1)/rings,t=2*pi*i/slices,s=2*pi*(i+1)/slices;
        const Vertex a=appleVertex(p,t),b=appleVertex(p,s),c=appleVertex(q,s),d=appleVertex(q,t);
        triangle(apple,a,b,c);triangle(apple,a,c,d);
    }
    // A slightly bent, tapered stem; each ring has its own local tangent.
    auto stemVertex=[](float u,float angle) {
        const Vec3 center{.09f*u*u,.66f+.39f*u,-.025f*u};
        const Vec3 tangent=unit({.18f*u,.39f,-.025f});
        const Vec3 radial{std::cos(angle),0,std::sin(angle)};
        const Vec3 normal=unit(radial-tangent*dot(tangent,radial));
        return Vertex{center+normal*(.043f-.018f*u),normal,{.29f,.14f,.055f}};
    };
    for(int j=0;j<8;j++) for(int i=0;i<24;i++) {
        const float u=j/8.f,v=(j+1)/8.f,a=2*pi*i/24,b=2*pi*(i+1)/24;
        const Vertex p=stemVertex(u,a),q=stemVertex(u,b),r=stemVertex(v,b),s=stemVertex(v,a);
        triangle(stem,p,s,r);triangle(stem,p,r,q);
    }
    const Vec3 capCenter{.09f,1.05f,-.025f},capNormal=unit({.18f,.39f,-.025f});
    for(int i=0;i<24;i++) {
        Vertex a=stemVertex(1,2*pi*i/24),b=stemVertex(1,2*pi*(i+1)/24);
        a.normal=capNormal;b.normal=capNormal;
        triangle(stem,{capCenter,capNormal,{.35f,.19f,.08f}},b,a);
    }
    for(int i=0;i<32;i++) for(int j=0;j<8;j++) {
        const float u=i/32.f,v=(i+1)/32.f,a=-1+j/4.f,b=-1+(j+1)/4.f;
        const Vertex p=leafVertex(u,a),q=leafVertex(v,a),r=leafVertex(v,b),s=leafVertex(u,b);
        triangle(leaf,p,s,r);triangle(leaf,p,r,q);
    }
}

void drawMesh(const Mesh& mesh) {
    glEnableClientState(GL_VERTEX_ARRAY);glEnableClientState(GL_NORMAL_ARRAY);glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(3,GL_FLOAT,sizeof(Vertex),&mesh[0].position);
    glNormalPointer(GL_FLOAT,sizeof(Vertex),&mesh[0].normal);
    glColorPointer(3,GL_FLOAT,sizeof(Vertex),&mesh[0].color);
    glDrawArrays(GL_TRIANGLES,0,static_cast<GLsizei>(mesh.size()));
    glDisableClientState(GL_VERTEX_ARRAY);glDisableClientState(GL_NORMAL_ARRAY);glDisableClientState(GL_COLOR_ARRAY);
}
void label(float x,float y,const std::string& text,void* font=GLUT_BITMAP_HELVETICA_12) {
    glRasterPos2f(x,y);
    for(unsigned char c:text)glutBitmapCharacter(font,c);
}
void drawInterface() {
    glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);glDisable(GL_LIGHTING);glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,state.width,0,state.height,-1,1);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    const float top=static_cast<float>(state.height);
    glColor3f(.53f,.66f,.72f);label(27,top-30,"HOMEWORK 1  /  BASIC 3D ANIMATION");
    glColor3f(.91f,.95f,.97f);label(27,top-58,state.model==1?"Colored Cube":"Apple",GLUT_BITMAP_HELVETICA_18);
    for(int i=1;i<=2;i++) {
        const float x=27.f+(i-1)*112;
        glColor3f(i==state.model?.13f:.09f,i==state.model?.37f:.16f,i==state.model?.37f:.22f);
        glBegin(GL_QUADS);glVertex2f(x,top-103);glVertex2f(x+100,top-103);glVertex2f(x+100,top-76);glVertex2f(x,top-76);glEnd();
        glColor3f(.88f,.95f,.94f);label(x+13,top-94,i==1?"1  CUBE":"2  APPLE");
    }
    glColor3f(.45f,.76f,.69f);label(27,77,state.rotating?"AUTO ROTATION  /  SPACE to pause":"PAUSED  /  SPACE to animate");
    glColor3f(.66f,.74f,.80f);label(27,50,"Drag: rotate   Scroll / +/-: zoom   F: wireframe   R: reset   Esc: exit");
    glColor3f(.43f,.55f,.63f);label(27,25,"Liu Ping  /  22651147");
    glEnable(GL_DEPTH_TEST);
}
void render() {
    glViewport(0,0,state.width,state.height);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glEnable(GL_LIGHTING);glEnable(GL_DEPTH_TEST);
    glPolygonMode(GL_FRONT_AND_BACK,state.wire?GL_LINE:GL_FILL);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();
    const double aspect=static_cast<double>(state.width)/state.height;
    const double halfHeight=.1*std::tan(38*pi/360)*std::max(1.0,1.0/aspect);
    glFrustum(-halfHeight*aspect,halfHeight*aspect,-halfHeight,halfHeight,.1,30);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    const GLfloat mainLight[]={-3,4,5,0};glLightfv(GL_LIGHT0,GL_POSITION,mainLight);
    glTranslatef(0,-.04f,-5.0f);glScalef(state.zoom,state.zoom,state.zoom);
    const auto rotation=(state.orientation*Quaternion::axisAngle({0,1,0},state.spin)).matrix();
    glMultMatrixf(rotation.data());
    if(state.model==1)drawMesh(cube);
    else {drawMesh(apple);drawMesh(stem);drawMesh(leaf);}
    drawInterface();
}
void reset() {
    state.orientation=Quaternion::axisAngle({1,0,0},.27f)*Quaternion::axisAngle({0,1,0},-.48f);
    state.zoom=1;state.spin=0;state.wire=false;state.dragging=false;state.rotating=true;
    glutPostRedisplay();
}
void chooseModel(int model) {
    state.model=model;reset();
    glutSetWindowTitle(model==1?"22651147 Liu Ping - Homework 1 - Cube":"22651147 Liu Ping - Homework 1 - Apple");
}
void keyboard(unsigned char key,int,int) {
    switch(key) {
        case 27:glutDestroyWindow(glutGetWindow());std::exit(0);
        case '1':chooseModel(1);break;
        case '2':chooseModel(2);break;
        case ' ':state.rotating=!state.rotating;break;
        case 'f':case 'F':state.wire=!state.wire;break;
        case 'r':case 'R':reset();break;
        case '+':case '=':state.zoom=std::min(1.7f,state.zoom*1.1f);break;
        case '-':case '_':state.zoom=std::max(.45f,state.zoom/1.1f);break;
        default:break;
    }
    glutPostRedisplay();
}
Vec3 trackball(int x,int y) {
    const float size=static_cast<float>(std::min(state.width,state.height));
    Vec3 p{(2*x-state.width)/size,(state.height-2*y)/size,0};
    const float r=dot(p,p);p.z=r<1?std::sqrt(1-r):0;
    return unit(p);
}
void mouse(int button,int action,int x,int y) {
    if(action==GLUT_DOWN&&(button==3||button==4)) {
        keyboard(button==3?'+':'-',x,y);return;
    }
    if(button!=GLUT_LEFT_BUTTON)return;
    if(action==GLUT_DOWN) {
        if(y>=76&&y<=103) {
            if(x>=27&&x<=127){chooseModel(1);return;}
            if(x>=139&&x<=239){chooseModel(2);return;}
        }
        state.orientation=(state.orientation*Quaternion::axisAngle({0,1,0},state.spin)).normalized();
        state.spin=0;state.rotating=false;state.dragging=true;
        state.dragStart=trackball(x,y);state.dragOrientation=state.orientation;
    } else state.dragging=false;
    glutPostRedisplay();
}
void motion(int x,int y) {
    if(!state.dragging)return;
    const Vec3 end=trackball(x,y),axis=cross(state.dragStart,end);
    Quaternion turn{1+dot(state.dragStart,end),axis.x,axis.y,axis.z};
    if(turn.w<.00001f&&dot(axis,axis)<.00001f) {
        const Vec3 perpendicular=unit(cross(state.dragStart,std::abs(state.dragStart.x)<.9f?Vec3{1,0,0}:Vec3{0,1,0}));
        turn={0,perpendicular.x,perpendicular.y,perpendicular.z};
    }
    state.orientation=(turn.normalized()*state.dragOrientation).normalized();
    glutPostRedisplay();
}
void reshape(int width,int height) {
    state.width=std::max(width,1);state.height=std::max(height,1);glutPostRedisplay();
}
void timer(int) {
    const auto now=std::chrono::steady_clock::now();
    const float dt=std::min(std::chrono::duration<float>(now-previousTick).count(),.25f);previousTick=now;
    if(state.rotating) {state.spin=std::fmod(state.spin+dt*.34f,2*pi);glutPostRedisplay();}
    glutTimerFunc(16,timer,0);
}

// Save an actual framebuffer as PNG, without an image library. RGB rows are
// encoded using uncompressed DEFLATE blocks; normal use needs no screenshot flag.
void append32(std::vector<std::uint8_t>& out,std::uint32_t n) {
    for(int shift:{24,16,8,0})out.push_back(static_cast<std::uint8_t>(n>>shift));
}
void pngChunk(std::vector<std::uint8_t>& out,const char* kind,const std::vector<std::uint8_t>& data) {
    append32(out,static_cast<std::uint32_t>(data.size()));const auto start=out.size();
    out.insert(out.end(),kind,kind+4);out.insert(out.end(),data.begin(),data.end());
    std::uint32_t crc=0xffffffffu;
    for(std::size_t i=start;i<out.size();i++) {
        crc^=out[i];for(int bit=0;bit<8;bit++)crc=(crc>>1)^((crc&1)?0xedb88320u:0u);
    }
    append32(out,crc^0xffffffffu);
}
std::vector<std::uint8_t> pixels() {
    std::vector<std::uint8_t> rgb(static_cast<std::size_t>(state.width)*state.height*3);
    glPixelStorei(GL_PACK_ALIGNMENT,1);glReadBuffer(GL_BACK);glFinish();
    glReadPixels(0,0,state.width,state.height,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());return rgb;
}
void savePNG(const std::string& path,const std::vector<std::uint8_t>& rgb) {
    std::vector<std::uint8_t> raw;
    for(int y=state.height-1;y>=0;y--) {
        raw.push_back(0);const auto start=rgb.begin()+static_cast<std::ptrdiff_t>(y)*state.width*3;
        raw.insert(raw.end(),start,start+state.width*3);
    }
    std::vector<std::uint8_t> zlib{0x78,0x01};
    for(std::size_t i=0;i<raw.size();) {
        const std::size_t size=std::min<std::size_t>(65535,raw.size()-i);
        zlib.push_back(i+size==raw.size()?1:0);
        for(const auto n:{static_cast<std::uint16_t>(size),static_cast<std::uint16_t>(~size)}) {
            zlib.push_back(static_cast<std::uint8_t>(n));zlib.push_back(static_cast<std::uint8_t>(n>>8));
        }
        zlib.insert(zlib.end(),raw.begin()+static_cast<std::ptrdiff_t>(i),raw.begin()+static_cast<std::ptrdiff_t>(i+size));i+=size;
    }
    std::uint32_t a=1,b=0;for(auto value:raw){a=(a+value)%65521;b=(b+a)%65521;}append32(zlib,(b<<16)|a);
    std::vector<std::uint8_t> png{137,80,78,71,13,10,26,10},header;
    append32(header,static_cast<std::uint32_t>(state.width));append32(header,static_cast<std::uint32_t>(state.height));
    header.insert(header.end(),{8,2,0,0,0});pngChunk(png,"IHDR",header);pngChunk(png,"IDAT",zlib);pngChunk(png,"IEND",{});
    std::ofstream file(path,std::ios::binary);file.write(reinterpret_cast<const char*>(png.data()),static_cast<std::streamsize>(png.size()));
    if(!file)throw std::runtime_error("Cannot save screenshot: "+path);
}
void require(bool condition,const char* text) { if(!condition)throw std::runtime_error(text); }
void check() {
    for(const auto* mesh:{&cube,&apple,&stem,&leaf}) {
        require(!mesh->empty()&&mesh->size()%3==0,"Incomplete mesh");
        for(const auto& v:*mesh) {
            require(std::isfinite(dot(v.position,v.position)),"Invalid position");
            require(std::abs(dot(v.normal,v.normal)-1)<.002f,"Invalid normal");
        }
    }
    auto signature=[](const std::vector<std::uint8_t>& image) {
        std::uint64_t sum=0;std::size_t colored=0;
        // Exclude the interface and only inspect the central model region.
        for(int y=150;y<state.height-150;y++) for(int x=state.width/4;x<3*state.width/4;x++) {
            const auto i=(static_cast<std::size_t>(y)*state.width+x)*3;
            sum+=image[i]+image[i+1]*3u+image[i+2]*7u;
            if(image[i]>65||image[i+1]>65||image[i+2]>65)colored++;
        }
        require(colored>10000,"Model did not render");return sum;
    };
    chooseModel(1);state.rotating=false;render();const auto cubeImage=pixels();const auto cubeSum=signature(cubeImage);
    keyboard('2',0,0);state.rotating=false;render();const auto appleImage=pixels();const auto appleSum=signature(appleImage);
    require(cubeSum!=appleSum,"Model switching failed");
    keyboard('f',0,0);require(state.wire,"Wireframe switch failed");render();
    require(pixels()!=appleImage,"Wireframe did not change the rendered image");
    keyboard('r',0,0);require(!state.wire&&state.zoom==1,"Reset failed");
    mouse(GLUT_LEFT_BUTTON,GLUT_DOWN,state.width/2,state.height/2);
    const auto oldMatrix=state.orientation.matrix();motion(state.width/2+100,state.height/2+40);
    mouse(GLUT_LEFT_BUTTON,GLUT_UP,state.width/2+100,state.height/2+40);
    require(oldMatrix!=state.orientation.matrix()&&!state.rotating,"Trackball drag failed");
    mouse(3,GLUT_DOWN,0,0);require(state.zoom>1,"Wheel zoom failed");
    keyboard(' ',0,0);require(state.rotating,"Animation toggle failed");
    const float oldSpin=state.spin;previousTick=std::chrono::steady_clock::now()-std::chrono::milliseconds(100);timer(0);
    require(state.spin>oldSpin,"Animation did not advance");
    mouse(GLUT_LEFT_BUTTON,GLUT_DOWN,50,90);require(state.model==1,"Clickable cube button failed");
    mouse(GLUT_LEFT_BUTTON,GLUT_DOWN,160,90);require(state.model==2,"Clickable apple button failed");
    const int originalWidth=state.width,originalHeight=state.height;
    auto modelWidth=[](int width,int height) {
        reshape(width,height);render();const auto image=pixels();
        int left=width,right=-1;
        for(int y=120;y<height-120;y++)for(int x=0;x<width;x++) {
            const auto i=(static_cast<std::size_t>(y)*width+x)*3;
            if(image[i]>65||image[i+1]>65||image[i+2]>65) {left=std::min(left,x);right=std::max(right,x);}
        }
        require(left>0&&right<width-1,"Model clipped by viewport");return right-left;
    };
    const int landscape=modelWidth(640,480),portrait=modelWidth(480,640);
    require(std::abs(landscape-portrait)<=2,"Resize changed model proportions");
    reshape(originalWidth,originalHeight);
    state.rotating=false;render();
    require(glGetError()==GL_NO_ERROR,"OpenGL error");
    if(!capturePath.empty())savePNG(capturePath,pixels());
    std::cout<<"PASS: geometry, cube/apple rendering, model buttons, trackball, zoom, wireframe, reset, animation, landscape/portrait resize; OpenGL error = 0.\n";
}
void display() {
    render();
    if(checkRequested) {
        try {check();glutDestroyWindow(glutGetWindow());std::exit(0);}
        catch(const std::exception& error){std::cerr<<"CHECK FAILED: "<<error.what()<<'\n';std::exit(1);}
    }
    glutSwapBuffers();
}
} // namespace

int main(int argc,char** argv) {
    if(argc>1) {
        if(std::string(argv[1])!="--check"||argc>3) {
            std::cout<<"Usage: homework1 [--check [screenshot.png]]\n";return 1;
        }
        checkRequested=true;if(argc==3)capturePath=argv[2];
    }
    // Consume our own arguments before GLUT processes platform-specific options.
    int glutArgc=1;char* glutArgv[]={argv[0],nullptr};glutInit(&glutArgc,glutArgv);
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB|GLUT_DEPTH|GLUT_MULTISAMPLE);
    glutInitWindowSize(state.width,state.height);glutInitWindowPosition(100,80);
    glutCreateWindow("22651147 Liu Ping - Homework 1 - Cube");
    glClearColor(.045f,.075f,.115f,1);glEnable(GL_DEPTH_TEST);glEnable(GL_NORMALIZE);
    glEnable(GL_COLOR_MATERIAL);glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE,GL_TRUE);glEnable(GL_LIGHT0);
    const GLfloat ambient[]={.20f,.22f,.25f,1},diffuse[]={.95f,.91f,.84f,1},specular[]={.65f,.65f,.65f,1};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT,ambient);glLightfv(GL_LIGHT0,GL_DIFFUSE,diffuse);
    glMaterialfv(GL_FRONT_AND_BACK,GL_SPECULAR,specular);glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,56);
    makeCube();makeApple();reset();
    std::cout<<"22651147 Liu Ping | Homework 1\nOpenGL: "<<glGetString(GL_VERSION)
             <<"\nRenderer: "<<glGetString(GL_RENDERER)<<"\n1 Cube, 2 Apple, Space animation, drag rotate, +/- zoom, F wireframe, R reset, Esc exit.\n";
    glutDisplayFunc(display);glutReshapeFunc(reshape);glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);glutMotionFunc(motion);glutTimerFunc(16,timer,0);glutMainLoop();
    return 0;
}
