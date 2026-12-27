#include <OpenGL/gl.h>
#include <OpenGL/glu.h>
#include <GLUT/glut.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <fstream>

constexpr float PI=3.14159265358979323846f;
constexpr int CORE_COUNT=8, SENTRY_COUNT=4;
struct Vec3 {float x=0,y=0,z=0;};
Vec3 operator+(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
Vec3 operator-(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
Vec3 operator*(Vec3 a,float s){return {a.x*s,a.y*s,a.z*s};}
float length2(Vec3 p){return p.x*p.x+p.y*p.y+p.z*p.z;}
float clampf(float v,float lo,float hi){return std::max(lo,std::min(v,hi));}
struct Core {Vec3 p; bool taken=false;};
std::array<Core,CORE_COUNT> cores={{{{-11,1.7f,-9},false},{{-2,1.7f,-12},false},{{9,1.7f,-11},false},{{12,1.7f,-2},false},{{10,1.7f,10},false},{{1,1.7f,12},false},{{-10,1.7f,8},false},{{-12,1.7f,0},false}}};
bool keys[256]={}; int w=1280,h=800,camMode=0,score=0,lives=3;
float elapsed=0,invincible=0,heading=0,shipX=0,shipZ=0,shipBank=0,shipSpeed=0;
bool paused=false,showHelp=true,won=false,lost=false;
int lastTick=0;

void material(float r,float g,float b,float shine=30) {
    GLfloat a[4]={r*.16f,g*.16f,b*.16f,1},d[4]={r,g,b,1},s[4]={.35f,.35f,.35f,1};
    glMaterialfv(GL_FRONT_AND_BACK,GL_AMBIENT,a);glMaterialfv(GL_FRONT_AND_BACK,GL_DIFFUSE,d);
    glMaterialfv(GL_FRONT_AND_BACK,GL_SPECULAR,s);glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,shine);
    glColor3f(r,g,b);
}
void cube(float sx,float sy,float sz) {glPushMatrix();glScalef(sx,sy,sz);glutSolidCube(1);glPopMatrix();}
void sphere(float r,int slices=20,int stacks=14){glutSolidSphere(r,slices,stacks);}
void cylinder(float radius,float height,int slices=24){
    GLUquadric* q=gluNewQuadric();gluCylinder(q,radius,radius,height,slices,1);gluDeleteQuadric(q);
}
void ring(float major,float tube,float rotation=0){glPushMatrix();glRotatef(rotation,0,1,0);glutSolidTorus(tube,major,10,48);glPopMatrix();}
void boxAt(float x,float y,float z,float sx,float sy,float sz,float r,float g,float b){
    glPushMatrix();glTranslatef(x,y,z);material(r,g,b);cube(sx,sy,sz);glPopMatrix();
}
void drawFloor(){
    material(.06f,.13f,.22f);boxAt(0,-.35f,0,34,.7f,34,.06f,.13f,.22f);
    glDisable(GL_LIGHTING);glLineWidth(1.3f);glBegin(GL_LINES);
    for(int i=-16;i<=16;i+=2){glColor3f(.08f,.39f,.54f);glVertex3f((float)i,.015f,-16);glVertex3f((float)i,.015f,16);
        glVertex3f(-16,.015f,(float)i);glVertex3f(16,.015f,(float)i);}
    glEnd();glEnable(GL_LIGHTING);
    // Four docking pylons frame the arena.
    for(int x:{-15,15})for(int z:{-15,15}){
        boxAt(x,1,z,1.4f,2,1.4f,.19f,.29f,.36f);
        boxAt(x,2.1f,z,1.7f,.22f,1.7f,.14f,.72f,.88f);
        glPushMatrix();glTranslatef(x,2.6f,z);material(.34f,.83f,1);sphere(.3f);glPopMatrix();
    }
    // A central hub supplies strong depth cues without blocking the pilot.
    boxAt(0,.25f,0,3.8f,.5f,3.8f,.22f,.32f,.39f);
    glPushMatrix();glTranslatef(0,.8f,0);material(.13f,.57f,.76f);glRotatef(90,1,0,0);ring(1.25f,.11f);glPopMatrix();
    for(int i=0;i<8;i++){
        float a=i*2*PI/8,x=14*std::sin(a),z=14*std::cos(a);
        glPushMatrix();glTranslatef(x,.35f,z);material(.23f,.31f,.41f);sphere(.6f,12,8);glPopMatrix();
    }
}
void drawCore(const Core& core,int id){
    if(core.taken)return;
    float bob=.22f*std::sin(elapsed*3+id*.7f);
    glPushMatrix();glTranslatef(core.p.x,core.p.y+bob,core.p.z);glRotatef(elapsed*95+id*31,0,1,0);
    material(.15f,.85f,1,80);glutSolidOctahedron();
    material(.93f,.83f,.31f,72);glPushMatrix();glScalef(.52f,.52f,.52f);glutSolidOctahedron();glPopMatrix();
    glDisable(GL_LIGHTING);glColor3f(.21f,.85f,1);ring(.93f,.045f,90);glEnable(GL_LIGHTING);glPopMatrix();
    glPushMatrix();glTranslatef(core.p.x,.04f,core.p.z);glDisable(GL_LIGHTING);
    glColor3f(.08f,.47f,.66f);ring(.8f,.035f,90);glEnable(GL_LIGHTING);glPopMatrix();
}
Vec3 sentryPos(int i){
    float a=elapsed*(.47f+i*.1f)+i*PI*.5f;
    float radius=(i%2)?9.0f:5.8f;
    return {radius*std::cos(a),1.6f+.4f*std::sin(elapsed*2+i),radius*std::sin(a)};
}
void drawSentry(int i){
    Vec3 p=sentryPos(i);glPushMatrix();glTranslatef(p.x,p.y,p.z);glRotatef(elapsed*110,0,1,0);
    material(.72f,.22f,.28f);sphere(.42f);
    material(.18f,.24f,.34f);glPushMatrix();glScalef(1.6f,.28f,1.6f);sphere(.5f);glPopMatrix();
    glDisable(GL_LIGHTING);glColor3f(1,.3f,.24f);ring(.8f,.06f,90);glEnable(GL_LIGHTING);
    for(int k=0;k<4;k++){float a=k*PI/2;glPushMatrix();glTranslatef(std::cos(a)*.8f,0,std::sin(a)*.8f);
        material(1,.45f,.25f);sphere(.13f);glPopMatrix();}
    glPopMatrix();
}
void drawShip(){
    if(invincible>0 && ((int)(elapsed*12)%2)==0)return;
    glPushMatrix();glTranslatef(shipX,1.55f+.08f*std::sin(elapsed*6),shipZ);
    glRotatef(heading,0,1,0);glRotatef(shipBank,0,0,1);
    material(.73f,.78f,.84f,80);glPushMatrix();glScalef(.62f,.3f,1.2f);sphere(1);glPopMatrix();
    material(.17f,.69f,.83f,90);glPushMatrix();glTranslatef(0,.21f,-.25f);glScalef(.44f,.23f,.6f);sphere(1);glPopMatrix();
    for(int side:{-1,1}){
        glPushMatrix();glTranslatef(side*.77f,-.05f,.23f);material(.37f,.48f,.61f);cube(.9f,.11f,.5f);glPopMatrix();
        glPushMatrix();glTranslatef(side*1.15f,-.06f,.55f);material(.21f,.79f,1);sphere(.15f);glPopMatrix();
    }
    material(.94f,.64f,.23f);glPushMatrix();glTranslatef(0,0,.99f);glRotatef(90,1,0,0);ring(.3f,.08f);glPopMatrix();
    glDisable(GL_LIGHTING);glColor3f(.17f,.85f,1);
    glBegin(GL_TRIANGLES);glVertex3f(-.23f,-.03f,1);glVertex3f(.23f,-.03f,1);glVertex3f(0,-.06f,1.45f+.18f*std::sin(elapsed*22));glEnd();
    glEnable(GL_LIGHTING);glPopMatrix();
}
void bitmap(int x,int y,const std::string& s,void* font=GLUT_BITMAP_HELVETICA_18){
    glRasterPos2i(x,y);for(unsigned char c:s)glutBitmapCharacter(font,c);
}
void hud(){
    glDisable(GL_LIGHTING);glDisable(GL_DEPTH_TEST);glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();gluOrtho2D(0,w,0,h);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    glColor3f(.87f,.96f,1);bitmap(20,h-34,"STARPORT RESCUE",GLUT_BITMAP_HELVETICA_18);
    char line[160];std::snprintf(line,sizeof(line),"CORES  %d/%d      HULL  %d      TIME  %03d      CAMERA  %s",score,CORE_COUNT,lives,std::max(0,120-(int)elapsed),camMode==0?"CHASE":"TOP");
    bitmap(20,h-64,line,GLUT_BITMAP_HELVETICA_18);
    if(showHelp){
        glColor3f(.65f,.84f,.93f);bitmap(20,38,"W/S: forward/back   A/D: turn   Q/E: strafe   C: camera   P: pause   R: restart   H: help",GLUT_BITMAP_HELVETICA_12);
        bitmap(20,20,"Collect 8 energy cores. Avoid red sentries. Finish before the 120-second timer expires.",GLUT_BITMAP_HELVETICA_12);
    }
    if(paused||won||lost){
        const char* title=won?"MISSION COMPLETE":lost?"MISSION FAILED":"PAUSED";
        const char* sub=won?"All energy cores recovered. Press R to play again.":lost?"Press R to retry.":"Press P to resume.";
        int cx=w/2-160,cy=h/2;
        glColor3f(1,.83f,.42f);bitmap(cx,cy,title,GLUT_BITMAP_TIMES_ROMAN_24);
        glColor3f(.9f,.95f,1);bitmap(cx,cy-32,sub,GLUT_BITMAP_HELVETICA_18);
    }
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glEnable(GL_DEPTH_TEST);glEnable(GL_LIGHTING);
}
void captureIfRequested(){
    static bool done=false;const char* file=std::getenv("GRAPHICS_CAPTURE");
    if(done||!file)return;done=true;
    std::vector<unsigned char> pixels((size_t)w*h*3);
    glPixelStorei(GL_PACK_ALIGNMENT,1);glReadBuffer(GL_BACK);
    glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
    std::ofstream out(file,std::ios::binary);out<<"P6\n"<<w<<" "<<h<<"\n255\n";
    for(int y=h-1;y>=0;--y)out.write((char*)pixels.data()+(size_t)y*w*3,(size_t)w*3);
    out.close();std::printf("Captured %s\n",file);std::exit(0);
}
void display(){
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glMatrixMode(GL_PROJECTION);glLoadIdentity();
    gluPerspective(65,(double)w/h,.1,120);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    float a=heading*PI/180,fx=std::sin(a),fz=-std::cos(a);
    if(camMode==0){float cx=shipX-fx*7,cz=shipZ-fz*7;gluLookAt(cx,6.2,cz,shipX+fx*2,1.1,shipZ+fz*2,0,1,0);}
    else gluLookAt(shipX,25,shipZ+3,shipX,0,shipZ,0,0,-1);
    GLfloat ambient[]={.16f,.19f,.25f,1};glLightModelfv(GL_LIGHT_MODEL_AMBIENT,ambient);
    GLfloat p0[]={-8,16,8,1},d0[]={1,.83f,.64f,1};glLightfv(GL_LIGHT0,GL_POSITION,p0);glLightfv(GL_LIGHT0,GL_DIFFUSE,d0);
    GLfloat p1[]={10,7,-10,1},d1[]={.24f,.55f,1,1};glLightfv(GL_LIGHT1,GL_POSITION,p1);glLightfv(GL_LIGHT1,GL_DIFFUSE,d1);
    drawFloor();for(int i=0;i<CORE_COUNT;i++)drawCore(cores[i],i);
    for(int i=0;i<SENTRY_COUNT;i++)drawSentry(i);drawShip();hud();captureIfRequested();glutSwapBuffers();
}
void reset(){score=0;lives=3;elapsed=0;invincible=0;heading=0;shipX=shipZ=shipBank=shipSpeed=0;paused=won=lost=false;
    for(auto& c:cores)c.taken=false;}
void tick(int){
    int now=glutGet(GLUT_ELAPSED_TIME);float dt=clampf((now-lastTick)/1000.f,0,.05f);lastTick=now;
    if(!paused&&!won&&!lost){
        elapsed+=dt;invincible=std::max(0.f,invincible-dt);
        auto down=[](char c){return keys[(unsigned char)c];};
        float steer=(down('d')||down('D')?1.f:0.f)-(down('a')||down('A')?1.f:0.f);
        heading+=steer*115*dt;shipBank+=(-steer*18-shipBank)*std::min(1.f,dt*7);
        float move=(down('w')||down('W')?1.f:0.f)-(down('s')||down('S')?1.f:0.f);
        shipSpeed+=(move*8-shipSpeed)*std::min(1.f,dt*5);
        float strafe=(down('e')||down('E')?1.f:0.f)-(down('q')||down('Q')?1.f:0.f);
        float a=heading*PI/180;
        shipX+=dt*(std::sin(a)*shipSpeed+std::cos(a)*strafe*5);
        shipZ+=dt*(-std::cos(a)*shipSpeed+std::sin(a)*strafe*5);
        shipX=clampf(shipX,-15.5f,15.5f);shipZ=clampf(shipZ,-15.5f,15.5f);
        Vec3 ship={shipX,1.55f,shipZ};
        for(auto& c:cores)if(!c.taken&&length2(ship-c.p)<1.45f*1.45f){c.taken=true;score++;}
        if(invincible<=0)for(int i=0;i<SENTRY_COUNT;i++)if(length2(ship-sentryPos(i))<1.05f*1.05f){lives--;invincible=2.5f;break;}
        if(score==CORE_COUNT)won=true;if(lives<=0||elapsed>=120)lost=true;
    }
    glutPostRedisplay();glutTimerFunc(16,tick,0);
}
void keyDown(unsigned char key,int,int){
    keys[key]=true;if(key==27)exit(0);if(key=='c'||key=='C')camMode=1-camMode;
    if(key=='p'||key=='P')paused=!paused;if(key=='h'||key=='H')showHelp=!showHelp;
    if(key=='r'||key=='R')reset();glutPostRedisplay();
}
void keyUp(unsigned char key,int,int){keys[key]=false;}
void reshape(int width,int height){w=std::max(width,1);h=std::max(height,1);glViewport(0,0,w,h);}
int main(int argc,char** argv){
    if(std::getenv("GRAPHICS_TOP_CAMERA"))camMode=1;
    glutInit(&argc,argv);glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGBA|GLUT_DEPTH);glutInitWindowSize(w,h);
    glutCreateWindow("Starport Rescue - 3D Interactive Animation");
    glClearColor(.018f,.028f,.068f,1);glEnable(GL_DEPTH_TEST);glEnable(GL_LIGHTING);glEnable(GL_LIGHT0);glEnable(GL_LIGHT1);
    glEnable(GL_COLOR_MATERIAL);glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_NORMALIZE);glEnable(GL_CULL_FACE);
    glutDisplayFunc(display);glutReshapeFunc(reshape);glutKeyboardFunc(keyDown);glutKeyboardUpFunc(keyUp);
    lastTick=glutGet(GLUT_ELAPSED_TIME);glutTimerFunc(16,tick,0);glutMainLoop();
}
