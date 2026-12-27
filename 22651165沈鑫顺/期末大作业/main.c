#include "model.h"
#include "hud.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define RAD .01745329252f
static Model model;
static GLuint program, earth, atlas;
static Flight flight;
static int paused, help, view, dragging;
static float yaw, pitch, zoom;
static double mouseX, mouseY;

static void reset(void)
{
    flight = initialFlight();
    paused = help = view = dragging = 0;
    yaw = 35;
    pitch = 19;
    zoom = 1;
}

static void key(GLFWwindow *window, int code, int scan, int action, int mods)
{
    (void)scan; (void)mods;
    if (action != GLFW_PRESS) return;
    if (code == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(window, 1);
    if (code == GLFW_KEY_R) { reset(); return; }
    if (code == GLFW_KEY_H) { help = !help; return; }
    if (help) return;
    if (code == GLFW_KEY_C) view = (view+1)%3;
    if (code == GLFW_KEY_P && flight.stage < DOCKED) paused = !paused;
    if (code == GLFW_KEY_F && flight.stage == APPROACH && !paused) {
        flight.automatic = 0;
        flight.targetSpeed = .20f;
    }
    if (code == GLFW_KEY_G && flight.stage == APPROACH && !paused) {
        flight.automatic = !flight.automatic;
        flight.targetSpeed = flight.speed;
    }
}

static void button(GLFWwindow *window, int code, int action, int mods)
{
    (void)mods;
    if (code != GLFW_MOUSE_BUTTON_LEFT) return;
    dragging = action == GLFW_PRESS;
    glfwGetCursorPos(window,&mouseX,&mouseY);
}

static void drag(GLFWwindow *window, double x, double y)
{
    (void)window;
    if (dragging && view == 0 && !help) {
        yaw -= .25f*(float)(x-mouseX);
        pitch = fminf(83, fmaxf(-65,pitch+.25f*(float)(y-mouseY)));
    }
    mouseX = x;
    mouseY = y;
}

static void scroll(GLFWwindow *window, double x, double y)
{
    (void)window; (void)x;
    if (!view && !help) zoom = fminf(2.4f,fmaxf(.38f,zoom*powf(.9f,(float)y)));
}

static int axis(GLFWwindow *w, int plus, int minus)
{
    return glfwGetKey(w,plus) - glfwGetKey(w,minus);
}

static Input controls(GLFWwindow *w)
{
    return (Input){.horizontal=axis(w,GLFW_KEY_D,GLFW_KEY_A),
                   .vertical=axis(w,GLFW_KEY_E,GLFW_KEY_Q),
                   .throttle=axis(w,GLFW_KEY_W,GLFW_KEY_S),
                   .yaw=axis(w,GLFW_KEY_RIGHT,GLFW_KEY_LEFT),
                   .pitch=axis(w,GLFW_KEY_UP,GLFW_KEY_DOWN),
                   .brake=glfwGetKey(w,GLFW_KEY_SPACE)};
}

/* One geometry unit corresponds to four metres in the approach corridor. */
static Vec nose(void)
{
    float residual = 1-flight.latch;
    return (Vec){.25f*flight.x*residual,.25f*flight.y*residual,2.654f+.25f*flight.range};
}

static void camera(int width, int height)
{
    Vec ship = nose();
    float aspect = (float)width/height;
    float v = view == 1 ? .54f : .42f, u = aspect*v;
    float near = .045f;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-u*.83f*near,u*1.17f*near,-v*1.09f*near,v*.91f*near,near,240);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    if (view == 1) {
        glRotatef(-flight.pitch*(1-flight.latch),1,0,0);
        glRotatef(flight.yaw*(1-flight.latch),0,1,0);
        glTranslatef(-ship.x,-ship.y,-ship.z-.94f);
        return;
    }
    float distance = (12.1f + .21f*flight.range)*zoom;
    float yAngle = yaw, xAngle = pitch;
    Vec focus = {ship.x*.42f,ship.y*.46f,ship.z*.51f+.53f};
    if (view == 2) {
        distance = 4.7f + flight.range*.32f;
        yAngle = 85;
        xAngle = 8;
        focus.z = (ship.z+2.654f)*.5f+.85f;
    }
    glTranslatef(0,0,-distance*fmaxf(1,1.55f/aspect));
    glRotatef(xAngle,1,0,0);
    glRotatef(-yAngle,0,1,0);
    glTranslatef(-focus.x,-focus.y,-focus.z);
}

static void direction(const char *name, Vec d, const float *m)
{
    d=mul(d,1/sqrtf(d.x*d.x+d.y*d.y+d.z*d.z));
    gpu.Uniform3f(gpu.GetUniformLocation(program,name),
                  d.x*m[0]+d.y*m[4]+d.z*m[8],
                  d.x*m[1]+d.y*m[5]+d.z*m[9],
                  d.x*m[2]+d.y*m[6]+d.z*m[10]);
}

static void craftPose(void)
{
    Vec ship = nose();
    glTranslatef(ship.x,ship.y,ship.z);
    glRotatef(-flight.yaw*(1-flight.latch),0,1,0);
    glRotatef(flight.pitch*(1-flight.latch),1,0,0);
}

static void plume(float radius, float length)
{
    glBegin(GL_TRIANGLE_STRIP);
    for (int i=0; i<=32; ++i) {
        float a=i*.19634954f;
        glColor4ub(100,219,255,168);
        glVertex3f(radius*cosf(a),radius*sinf(a),0);
        glColor4ub(25,87,255,0);
        glVertex3f(radius*.12f*cosf(a),radius*.12f*sinf(a),length);
    }
    glEnd();
}

static void exhaust(void)
{
    if (view == 1 || fabsf(flight.thrust)<.01f) return;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE);
    glDepthMask(GL_FALSE);
    glPushMatrix();
    craftPose();
    float length = (.79f+.13f*sinf(68*flight.elapsed))*fminf(1,fabsf(flight.thrust));
    if (flight.thrust > 0) {
        glTranslatef(0,0,2.224f);
        plume(.19f,length*1.65f);
        plume(.12f,length);
    } else {
        for (int i=0; i<4; ++i) {
            glPushMatrix();
            glRotatef(90.f*i,0,0,1);
            glTranslatef(.53f,0,.83f);
            glRotatef(157,0,1,0);
            plume(.075f,length*.85f);
            glPopMatrix();
        }
    }
    glPopMatrix();
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

static void render(GLFWwindow *window)
{
    int width,height;
    glfwGetFramebufferSize(window,&width,&height);
    if (width<1 || height<1) return;
    glViewport(0,0,width,height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    camera(width,height);
    gpu.UseProgram(program);
    GLint sky=gpu.GetUniformLocation(program,"sky");
    gpu.Uniform1i(sky,1);
    gpu.Uniform1f(gpu.GetUniformLocation(program,"time"),flight.elapsed);
    float v = view == 1 ? .54f : .42f;
    gpu.Uniform3f(gpu.GetUniformLocation(program,"field"),v*width/height,v,0);
    glBindTexture(GL_TEXTURE_2D,earth);
    glDisable(GL_DEPTH_TEST);
    glRectf(-1,-1,1,1);
    glEnable(GL_DEPTH_TEST);
    gpu.Uniform1i(sky,0);
    float m[16];
    glGetFloatv(GL_MODELVIEW_MATRIX,m);
    direction("keyDir",(Vec){-.63f,.87f,.69f},m);
    direction("fillDir",(Vec){.84f,-.50f,.56f},m);
    direction("rimDir",(Vec){.37f,.35f,-.91f},m);
    gpu.Uniform3f(gpu.GetUniformLocation(program,"enabled"),1,1,1);
    for (int i=0; i<model.count; ++i) {
        const Part *part=&model.parts[i];
        glPushMatrix();
        if (!strcmp(part->name,"craft")) {
            if (view==1) { glPopMatrix(); continue; }
            craftPose();
        } else if (!strncmp(part->name,"lock",4)) {
            float angle=(part->name[4]-'0')*90*RAD;
            float travel=-.052f*flight.latch;
            glTranslatef(travel*cosf(angle),travel*sinf(angle),0);
        }
        glCallList(part->list);
        glPopMatrix();
    }
    gpu.UseProgram(0);
    exhaust();
    drawHud(&flight,atlas,width,height,view,paused,help);
}

static int initialize(GLFWwindow *window)
{
    if (!loadGL()) return 0;
    reset();
    glfwSetKeyCallback(window,key);
    glfwSetCursorPosCallback(window,drag);
    glfwSetMouseButtonCallback(window,button);
    glfwSetScrollCallback(window,scroll);
    program = loadProgram();
    earth = loadBitmap("assets/earth.bmp");
    atlas = loadBitmap("assets/instruments.bmp");
    return program && earth && atlas && loadStation(&model);
}

static void cleanup(void)
{
    freeModel(&model);
    if (program) gpu.DeleteProgram(program);
    glDeleteTextures(1,&earth);
    glDeleteTextures(1,&atlas);
}

static void error(int code, const char *message)
{
    fprintf(stderr,"GLFW %d: %s\n",code,message);
}

int main(int argc, char **argv)
{
    if (argc) useDataDirectory(argv[0]);
    glfwSetErrorCallback(error);
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_SAMPLES,4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,1);
    GLFWwindow *window=glfwCreateWindow(1280,800,"Rendezvous | Lingxiao",NULL,NULL);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetWindowSizeLimits(window,880,530,GLFW_DONT_CARE,GLFW_DONT_CARE);
    int ready=initialize(window);
    double last=glfwGetTime(), carry=0;
    while (ready && !glfwWindowShouldClose(window)) {
        double now=glfwGetTime();
        int active=!paused && !help && flight.stage<DOCKED && !glfwGetWindowAttrib(window,GLFW_ICONIFIED);
        if (active) {
            carry+=fmin(.15,now-last);
            Input input=controls(window);
            while (carry>=STEP) {
                stepFlight(&flight,input);
                carry-=STEP;
            }
        }
        last=now;
        render(window);
        glfwSwapBuffers(window);
        if (active) glfwPollEvents();
        else { glfwWaitEvents(); last=glfwGetTime(); }
    }
    cleanup();
    glfwDestroyWindow(window);
    glfwTerminate();
    return ready ? 0 : 1;
}
