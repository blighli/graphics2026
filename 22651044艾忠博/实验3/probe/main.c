#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <mach-o/dyld.h>
#include <ctype.h>
#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mesh.h"

#define RAD (3.141592653589793/180)
enum { SHADOW_SIZE=2048 };
typedef struct { double x,y,z; } Vec;
typedef struct { Vec point; double yaw,pitch; } Camera;
static int width=1080, height=640, drag=-1, lastX, lastY, lastTime;
static const double fov=36;
static Camera orbit, viewer;
static double distanceToModel, phase;
static bool roaming, down[256], rotating, lighting, lights[3], wire, backdrop, sample;
static Mesh mesh;
static GLuint model, sky, buffer, earth, shadowTex, fbo;
static GLfloat lightVP[16];
static Vec axis, keyDir;
static char directory[PATH_MAX];

static Vec move(Vec p,Vec v,double d)
{
    return (Vec){p.x+d*v.x,p.y+d*v.y,p.z+d*v.z};
}

static Vec cross(Vec a,Vec b)
{
    return (Vec){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}

static Vec unit(Vec v)
{
    return move((Vec){0},v,1/sqrt(v.x*v.x+v.y*v.y+v.z*v.z));
}

static Vec forward(Camera c)
{
    double a=c.yaw*RAD, b=c.pitch*RAD;
    return (Vec){-sin(a)*cos(b),-sin(b),-cos(a)*cos(b)};
}

static Vec rightOf(Vec front)
{
    return unit(cross(front,(Vec){0,1,0}));
}

static Camera camera(void)
{
    if (roaming) return viewer;
    Camera c=orbit;
    Vec front=forward(c);
    c.point=move(c.point,front,-distanceToModel);
    // Compensate for the perspective of the nearer wing in the wide shot.
    if (sample) {
        double offset=.61*sin(2*c.yaw*RAD)*cos(c.pitch*RAD);
        c.point=move(c.point,rightOf(front),offset*fmin(distanceToModel/6.45,1));
    }
    return c;
}

static void reset(void)
{
    orbit=(Camera){{0},31,22};
    distanceToModel=sample?6.45:16.9;
    phase=0;
    lighting=lights[0]=lights[1]=lights[2]=true;
    backdrop=sample;
    rotating=wire=roaming=false;
    drag=-1;
    memset(down,0,sizeof down);
}

static void title(void)
{
    char text[180];
    snprintf(text,sizeof text,"%s  |  %s  |  %s%s%s%s%s%s",
             sample?"Orbital Probe":"OBJ Viewer",roaming?"Free flight":"Orbit",
             lighting?"Lights ":"Unlit",lighting && lights[0]?"1 ":"",
             lighting && lights[1]?"2 ":"",lighting && lights[2]?"3 ":"",
             wire?"  |  Mesh":"",rotating?"  |  Tracking":"");
    glutSetWindowTitle(text);
}

static void fail(const char *name)
{
    fprintf(stderr,"Cannot initialize %s\n",name);
    exit(EXIT_FAILURE);
}

static const char *asset(const char *name)
{
    static char path[PATH_MAX];
    if (snprintf(path,sizeof path,"%s%s",directory,name)>=(int)sizeof path) fail(name);
    return path;
}

static GLuint shader(GLenum type,const char *file)
{
    FILE *fp=fopen(asset(file),"rb");
    if (!fp) fail(file);
    char source[16384];
    size_t len=fread(source,1,sizeof source-1,fp);
    if (!feof(fp)) fail(file);
    fclose(fp);
    source[len]=0;
    const char *code=source;
    GLuint id=glCreateShader(type);
    glShaderSource(id,1,&code,NULL);
    glCompileShader(id);
    GLint ok;
    glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
    if (!ok) {
        char log[4096];
        glGetShaderInfoLog(id,sizeof log,NULL,log);
        fprintf(stderr,"%s\n",log);
        fail(file);
    }
    return id;
}

static GLuint program(const char *vert,const char *frag)
{
    GLuint id=glCreateProgram();
    GLuint v=shader(GL_VERTEX_SHADER,vert), f=shader(GL_FRAGMENT_SHADER,frag);
    glAttachShader(id,v);
    glAttachShader(id,f);
    glLinkProgram(id);
    glDeleteShader(v);
    glDeleteShader(f);
    GLint ok;
    glGetProgramiv(id,GL_LINK_STATUS,&ok);
    if (!ok) {
        char log[4096];
        glGetProgramInfoLog(id,sizeof log,NULL,log);
        fprintf(stderr,"%s\n",log);
        fail(frag);
    }
    return id;
}

static GLuint loadTexture(const char *file)
{
    const char *path=asset(file);
    CFURLRef url=CFURLCreateFromFileSystemRepresentation(NULL,(const UInt8 *)path,strlen(path),false);
    CGImageSourceRef src=CGImageSourceCreateWithURL(url,NULL);
    CFRelease(url);
    if (!src) fail(file);
    CGImageRef image=CGImageSourceCreateImageAtIndex(src,0,NULL);
    CFRelease(src);
    if (!image) fail(file);
    size_t w=CGImageGetWidth(image), h=CGImageGetHeight(image);
    CGColorSpaceRef rgb=CGColorSpaceCreateDeviceRGB();
    CGContextRef ctx=CGBitmapContextCreate(NULL,w,h,8,4*w,rgb,kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(rgb);
    if (!ctx) fail(file);
    CGContextDrawImage(ctx,CGRectMake(0,0,w,h),image);
    CGImageRelease(image);
    GLuint id;
    glGenTextures(1,&id);
    glBindTexture(GL_TEXTURE_2D,id);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    gluBuild2DMipmaps(GL_TEXTURE_2D,GL_RGBA,(int)w,(int)h,GL_RGBA,GL_UNSIGNED_BYTE,CGBitmapContextGetData(ctx));
    CGContextRelease(ctx);
    return id;
}

static void initShadow(void)
{
    keyDir=unit((Vec){-.65,.88,.74});
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // Every recentered mesh fits inside a sphere of radius 3*sqrt(3).
    double range=sample?4:5.3;
    glOrtho(-range,range,-range,range,1,15);
    gluLookAt(8*keyDir.x,8*keyDir.y,8*keyDir.z,0,0,0,0,1,0);
    glGetFloatv(GL_PROJECTION_MATRIX,lightVP);

    glGenTextures(1,&shadowTex);
    glBindTexture(GL_TEXTURE_2D,shadowTex);
    glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,SHADOW_SIZE,SHADOW_SIZE,
                 0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,NULL);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_R_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);

    glGenFramebuffersEXT(1,&fbo);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT,fbo);
    glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT,GL_DEPTH_ATTACHMENT_EXT,GL_TEXTURE_2D,shadowTex,0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    if (glCheckFramebufferStatusEXT(GL_FRAMEBUFFER_EXT)!=GL_FRAMEBUFFER_COMPLETE_EXT)
        fail("shadow map");
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT,0);
}

static bool isWing(Part *part)
{
    return sample && (!strcmp(part->name,"WingL") || !strcmp(part->name,"WingR"));
}

static void init(const char *path)
{
    char exe[PATH_MAX];
    uint32_t size=sizeof exe;
    if (_NSGetExecutablePath(exe,&size) || !realpath(exe,directory)) fail("executable path");
    strrchr(directory,'/')[1]=0;
    sample=!path;
    if (!loadMesh(path?path:asset("models/probe.obj"),&mesh)) exit(EXIT_FAILURE);
    printf("%d positions, %d triangles, %d material batches\n",
           mesh.positionCount,mesh.count/3,mesh.partCount);

    // Find the common hinge axis after the loader has centered and scaled the OBJ.
    double low=1e6, high=-1e6, back=1e6, front=-1e6;
    for (int i=0;i<mesh.partCount;i++) {
        Part *p=mesh.parts+i;
        if (!isWing(p)) continue;
        for (int j=p->first;j<p->first+p->count;j++) {
            float *v=mesh.vertices[j].p;
            low=fmin(low,v[1]); high=fmax(high,v[1]);
            back=fmin(back,v[2]); front=fmax(front,v[2]);
        }
    }
    axis=(Vec){0,(low+high)/2,(back+front)/2};
    glGenBuffers(1,&buffer);
    glBindBuffer(GL_ARRAY_BUFFER,buffer);
    glBufferData(GL_ARRAY_BUFFER,mesh.count*sizeof(Vertex),mesh.vertices,GL_STATIC_DRAW);
    glVertexPointer(3,GL_FLOAT,sizeof(Vertex),(const void *)offsetof(Vertex,p));
    glNormalPointer(GL_FLOAT,sizeof(Vertex),(const void *)offsetof(Vertex,n));
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);

    model=program("model.vert","model.frag");
    sky=program("sky.vert","sky.frag");
    earth=loadTexture("earth_daymap.jpg");
    initShadow();
    glEnable(GL_DEPTH_TEST);
    glClearColor(.035,.052,.081,1);
    reset();
    title();
}

static void setVec(GLuint id,const char *name,Vec v)
{
    glUniform3f(glGetUniformLocation(id,name),v.x,v.y,v.z);
}

// Preserve the wide shot when the window is taller than the initial 1080 x 640.
static double halfHeight(void)
{
    return tan(fov*RAD/2)*fmax(1,(1080.0/640.0)*height/width);
}

static void background(Vec front,Vec right,Vec up)
{
    double h=halfHeight();
    glDisable(GL_DEPTH_TEST);
    glUseProgram(sky);
    glBindTexture(GL_TEXTURE_2D,earth);
    setVec(sky,"forward",front);
    setVec(sky,"right",move((Vec){0},right,h*width/height));
    setVec(sky,"up",move((Vec){0},up,h));
    glBegin(GL_QUADS);
    glVertex2f(-1,-1); glVertex2f(1,-1);
    glVertex2f(1,1); glVertex2f(-1,1);
    glEnd();
    glUseProgram(0);
    glEnable(GL_DEPTH_TEST);
}

// Share the part transforms across the shadow, color and wireframe passes.
static void geometry(bool applyMaterial)
{
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    for (int i=0;i<mesh.partCount;i++) {
        Part *p=&mesh.parts[i];
        if (applyMaterial) {
            Material *m=&mesh.materials[p->material];
            glUniform3fv(glGetUniformLocation(model,"kd"),1,m->kd);
            glUniform3fv(glGetUniformLocation(model,"ks"),1,m->ks);
            glUniform3fv(glGetUniformLocation(model,"ke"),1,m->ke);
            glUniform1f(glGetUniformLocation(model,"ns"),m->ns);
        }
        glPushMatrix();
        if (isWing(p)) {
            glTranslated(0,axis.y,axis.z);
            glRotated(58*sin(phase),1,0,0);
            glTranslated(0,-axis.y,-axis.z);
        }
        glDrawArrays(GL_TRIANGLES,p->first,p->count);
        glPopMatrix();
    }
}

static void draw(void)
{
    Camera c=camera();
    Vec eye=c.point, front=forward(c), right=rightOf(front), up=cross(right,front);
    if (lighting && lights[0]) {
        glBindTexture(GL_TEXTURE_2D,0);
        glBindFramebufferEXT(GL_FRAMEBUFFER_EXT,fbo);
        glViewport(0,0,SHADOW_SIZE,SHADOW_SIZE);
        glClear(GL_DEPTH_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION);
        glLoadMatrixf(lightVP);
        geometry(false);
        glBindFramebufferEXT(GL_FRAMEBUFFER_EXT,0);
    }

    glViewport(0,0,width,height);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    if (backdrop) background(front,right,up);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(2*atan(halfHeight())/RAD,(double)width/height,.015,100);
    Vec target=move(eye,front,1);
    gluLookAt(eye.x,eye.y,eye.z,target.x,target.y,target.z,up.x,up.y,up.z);

    glUseProgram(model);
    glBindTexture(GL_TEXTURE_2D,shadowTex);
    setVec(model,"eye",eye);
    setVec(model,"keyDir",keyDir);
    glUniform3f(glGetUniformLocation(model,"lights"),lights[0],lights[1],lights[2]);
    glUniform1i(glGetUniformLocation(model,"lighting"),lighting);
    glUniform1f(glGetUniformLocation(model,"texel"),1.f/SHADOW_SIZE);
    glUniformMatrix4fv(glGetUniformLocation(model,"lightVP"),1,GL_FALSE,lightVP);
    geometry(true);
    glUseProgram(0);
    if (wire) {
        glEnable(GL_POLYGON_OFFSET_LINE);
        glPolygonOffset(-1,-1);
        glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(.21,.86,1,.41);
        geometry(false);
        glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
        glDisable(GL_BLEND);
        glDisable(GL_POLYGON_OFFSET_LINE);
    }
    glutSwapBuffers();
}

static void zoom(double amount)
{
    if (roaming) viewer.point=move(viewer.point,forward(viewer),amount*.18);
    else distanceToModel=fmax(.25,fmin(40,distanceToModel*exp(-amount*.12)));
}

static void mouse(int button,int state,int x,int y)
{
    if (state==GLUT_DOWN) {
        if (button==3 || button==4) zoom(button==3?1:-1);
        else {
            drag=button;
            if (button==GLUT_LEFT_BUTTON && (glutGetModifiers()&GLUT_ACTIVE_SHIFT))
                drag=GLUT_RIGHT_BUTTON;
            lastX=x; lastY=y;
        }
    } else drag=-1;
    glutPostRedisplay();
}

static void motion(int x,int y)
{
    if (drag<0) return;
    int dx=x-lastX, dy=y-lastY;
    lastX=x; lastY=y;
    Camera *c=roaming?&viewer:&orbit;
    if (drag==GLUT_LEFT_BUTTON) {
        c->yaw-=.32*dx;
        c->pitch=fmax(-89,fmin(89,c->pitch+.32*dy));
    } else if (drag==GLUT_RIGHT_BUTTON) {
        Vec front=forward(*c), right=rightOf(front), up=cross(right,front);
        double scale=2*(roaming?1:distanceToModel)*halfHeight()/height;
        c->point=move(move(c->point,right,-dx*scale),up,dy*scale);
    } else zoom(-dy*.06);
    glutPostRedisplay();
}

static void advance(double dt)
{
    if (rotating) phase+=dt*30*RAD;
    if (roaming) {
        Vec front=forward(viewer);
        Vec v=move((Vec){0},front,down['w']-down['s']);
        v=move(v,rightOf(front),down['d']-down['a']);
        v.y+=down['e']-down['q'];
        if (v.x || v.y || v.z) viewer.point=move(viewer.point,unit(v),dt*1.5);
    }
}

static void update(void)
{
    int now=glutGet(GLUT_ELAPSED_TIME);
    advance(fmin(.10,(now-lastTime)/1000.));
    lastTime=now;
}

static void key(unsigned char k,int x,int y)
{
    (void)x; (void)y;
    update();
    k=(unsigned char)tolower(k);
    switch (k) {
        case '\t':
            if (!roaming) viewer=camera();
            roaming=!roaming;
            memset(down,0,sizeof down);
            break;
        case 'w': case 's': case 'a': case 'd': case 'q': case 'e':
            if (roaming) down[k]=true;
            break;
        case 'f':
            if (sample) {
                viewer=(Camera){{.78,.22,1.85},24,13};
                roaming=true;
            }
            break;
        case '+': case '=': zoom(1); break;
        case '-': zoom(-1); break;
        case '1': case '2': case '3': lights[k-'1']=!lights[k-'1']; break;
        case 'l': lighting=!lighting; break;
        case 'b': backdrop=!backdrop; break;
        case 'm': wire=!wire; break;
        case ' ': if (sample) rotating=!rotating; break;
        case 'r': reset(); break;
        case 27: freeMesh(&mesh); exit(0);
    }
    title();
    glutPostRedisplay();
}

static void release(unsigned char k,int x,int y)
{
    (void)x; (void)y;
    update();
    down[tolower(k)]=false;
    glutPostRedisplay();
}

static void visibility(int state)
{
    if (state!=GLUT_VISIBLE) memset(down,0,sizeof down);
    lastTime=glutGet(GLUT_ELAPSED_TIME);
}

static void timer(int unused)
{
    (void)unused;
    update();
    if (rotating || (roaming && (down['w'] || down['a'] || down['s'] ||
                                 down['d'] || down['q'] || down['e'])))
        glutPostRedisplay();
    glutTimerFunc(16,timer,0);
}

static void resize(int w,int h)
{
    width=w>0?w:1;
    height=h>0?h:1;
    glutPostRedisplay();
}

int main(int argc,char **argv)
{
    glutInit(&argc,argv);
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB|GLUT_DEPTH|GLUT_MULTISAMPLE);
    if (!glutGet(GLUT_DISPLAY_MODE_POSSIBLE))
        glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB|GLUT_DEPTH);
    glutInitWindowSize(width,height);
    glutCreateWindow("Orbital Probe");
    init(argc>1?argv[1]:NULL);
    glutDisplayFunc(draw);
    glutReshapeFunc(resize);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutIgnoreKeyRepeat(1);
    glutKeyboardFunc(key);
    glutKeyboardUpFunc(release);
    glutVisibilityFunc(visibility);
    lastTime=glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16,timer,0);
    glutMainLoop();
    return 0;
}
