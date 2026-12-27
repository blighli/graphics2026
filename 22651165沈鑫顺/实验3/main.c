#include "model.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define RAD 0.01745329252f
static const float halfHeight = .344328f; /* tan(38 degrees / 2) */
static Model model;
static GLuint program, earth, atlas;
static int width, height;
static struct {
    Vec target, eye;
    float yaw, pitch, distance;
    int fly, button;
    double x, y;
} camera;
static struct {
    int light[3], folded, separated, motor;
    float fold, gap, phase;
} state;

static float limit(float x, float lo, float hi)
{
    return fminf(hi, fmaxf(lo, x));
}

static Vec forward(void)
{
    float a = RAD*camera.yaw, b = RAD*camera.pitch;
    return (Vec){-sinf(a)*cosf(b), -sinf(b), -cosf(a)*cosf(b)};
}

static Vec right(void)
{
    return (Vec){cosf(RAD*camera.yaw), 0, -sinf(RAD*camera.yaw)};
}

static Vec viewOrigin(void)
{
    if (camera.fly) return camera.eye;
    return add(camera.target, mul(forward(), -camera.distance));
}

static void reset(void)
{
    memset(&camera, 0, sizeof camera);
    camera.button = -1;
    camera.yaw = 24;
    camera.pitch = 21;
    camera.target = (Vec){.6f, -.22f, -.27f};
    camera.distance = fmaxf(17.8f, 25.5f * height / fmaxf(width, 1));
    memset(&state, 0, sizeof state);
    for (int i = 0; i < 3; ++i) state.light[i] = 1;
}

static void key(GLFWwindow *window, int code, int scan, int action, int mods)
{
    (void)scan; (void)mods;
    if (action != GLFW_PRESS) return;
    if (code >= GLFW_KEY_1 && code <= GLFW_KEY_3) {
        int i = code - GLFW_KEY_1;
        state.light[i] = !state.light[i];
    }
    switch (code) {
    case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(window, GLFW_TRUE); break;
    case GLFW_KEY_R: reset(); break;
    case GLFW_KEY_P: state.folded = !state.folded; break;
    case GLFW_KEY_X: state.separated = !state.separated; break;
    case GLFW_KEY_M: state.motor = !state.motor; break;
    case GLFW_KEY_F:
        camera.fly = 0;
        camera.target = (Vec){0, .18f, 2.9f + 1.8f*state.gap};
        camera.distance = 6.6f;
        camera.yaw = 34;
        camera.pitch = 20;
        break;
    case GLFW_KEY_TAB:
        if (camera.fly) {
            camera.target = add(camera.eye, mul(forward(), camera.distance));
        } else {
            camera.eye = viewOrigin();
        }
        camera.fly = !camera.fly;
        break;
    }
}

static void button(GLFWwindow *window, int code, int action, int mods)
{
    (void)mods;
    if (action == GLFW_PRESS) {
        camera.button = code;
        glfwGetCursorPos(window, &camera.x, &camera.y);
    } else if (camera.button == code) camera.button = -1;
}

static void drag(GLFWwindow *window, double x, double y)
{
    float dx = (float)(x - camera.x), dy = (float)(y - camera.y);
    camera.x = x;
    camera.y = y;
    if (camera.button == GLFW_MOUSE_BUTTON_LEFT) {
        float sensitivity = camera.fly ? -.18f : -.32f;
        camera.yaw += dx*sensitivity;
        camera.pitch = limit(camera.pitch + dy*(camera.fly ? .18f : .32f), -89, 89);
    } else if (camera.button == GLFW_MOUSE_BUTTON_RIGHT && !camera.fly) {
        int w, h;
        glfwGetWindowSize(window, &w, &h);
        if (h < 1) return;
        float scale = 2*halfHeight*camera.distance / h;
        Vec up = cross(right(), forward());
        camera.target = add(camera.target, add(mul(right(), -dx*scale), mul(up, dy*scale)));
    }
}

static void scroll(GLFWwindow *window, double horizontal, double steps)
{
    (void)window; (void)horizontal;
    if (camera.fly) camera.eye = add(camera.eye, mul(forward(), .42f*(float)steps));
    else camera.distance = limit(camera.distance*powf(.89f, (float)steps), .8f, 60);
}

static float approach(float value, int goal, float step)
{
    return value + limit(goal-value, -step, step);
}

static void advance(GLFWwindow *window, float dt)
{
    state.fold = approach(state.fold, state.folded, dt*.72f);
    state.gap = approach(state.gap, state.separated, dt*.85f);
    if (state.motor) state.phase = fmodf(state.phase + dt*1.25f, 6.2831853f);
    if (!camera.fly) return;
    float step = dt * (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) ? 7 : 2.5f);
    int longitudinal = glfwGetKey(window, GLFW_KEY_W) - glfwGetKey(window, GLFW_KEY_S);
    int lateral = glfwGetKey(window, GLFW_KEY_D) - glfwGetKey(window, GLFW_KEY_A);
    int lift = glfwGetKey(window, GLFW_KEY_E) - glfwGetKey(window, GLFW_KEY_Q);
    camera.eye = add(camera.eye, mul(forward(), step*longitudinal));
    camera.eye = add(camera.eye, mul(right(), step*lateral));
    camera.eye.y += step*lift;
}

static float ease(float t) { return t*t*(3-2*t); }

static void hinge(float x, float y, float angle)
{
    glTranslatef(x, y, 0);
    glRotatef(angle, 0, 0, 1);
    glTranslatef(-x, -y, 0);
}

static void pose(const char *name)
{
    float gap = ease(state.gap);
    if (!strncmp(name, "wing", 4) && strlen(name) == 6) {
        int sign = name[4] == 'U' ? 1 : -1;
        int section = name[5] - '0';
        float angle = ease(state.fold)*83;
        // Successive segments fold in opposite directions, sharing the same edge.
        float reach = section*1.12f*cosf(angle*RAD);
        float offset = (section%2)*1.12f*sinf(angle*RAD);
        glTranslatef(0, sign*(.25f+reach), offset);
        glRotatef(sign*(section%2 ? -angle : angle), 1, 0, 0);
        glTranslatef(0, -sign*(.25f+section*1.12f), 0);
    } else if (!strcmp(name, "ferry")) glTranslatef(0, 0, gap*1.8f);
    else if (!strcmp(name, "service")) glTranslatef(0, 0, -gap*1.65f);
    else if (!strcmp(name, "labWest") || !strcmp(name, "antenna")) glTranslatef(-gap*1.3f, 0, 0);
    else if (!strcmp(name, "labEast")) glTranslatef(gap*1.3f, 0, 0);
    else if (!strcmp(name, "upperArm") || !strcmp(name, "forearm")) {
        glTranslatef(gap*1.3f, 0, 0);
        float bend = .5f*(1-cosf(state.phase));
        hinge(1.28f, .42f, -28*bend);
        if (!strcmp(name, "forearm")) hinge(1.96f, 1.96f, -39*bend);
    }
}

static void label(int row, float x, float y, int style)
{
    if (style == 1) glColor3ub(93, 224, 219);
    else if (style == 2) glColor3ub(133, 149, 172);
    else glColor3ub(226, 235, 249);
    float top = 1-row/17.f, bottom = 1-(row+1)/17.f;
    glBegin(GL_QUADS);
    glTexCoord2f(0, top); glVertex2f(x, y);
    glTexCoord2f(1, top); glVertex2f(x+320, y);
    glTexCoord2f(1, bottom); glVertex2f(x+320, y+40);
    glTexCoord2f(0, bottom); glVertex2f(x, y+40);
    glEnd();
}

static void overlay(void)
{
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float scale = fminf(width/1080.f, height/650.f);
    float w = width/scale, h = height/scale;
    glOrtho(0, w, h, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4ub(4, 12, 27, 217);
    glRectf(0, 0, w, 56);
    glRectf(0, h-52, w, h);
    glBlendFunc(GL_ONE, GL_ONE);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, atlas);
    label(0, 18, 8, 0);
    label(camera.fly ? 2 : 1, 284, 8, 1);
    for (int i = 0; i < 3; ++i) label(3+i, w-312+99*i, 8, state.light[i] ? 1 : 2);
    label(camera.fly ? 7 : 6, 18, h-46, 0);
    label(camera.fly ? 9 : 8, w-710, h-46, 0);
    label(16, w-589, h-46, 0);
    label(state.folded ? 11 : 10, w-458, h-46, state.folded);
    label(12, w-317, h-46, state.motor);
    label(state.separated ? 14 : 13, w-190, h-46, state.separated);
    label(15, w-86, h-46, 0);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
}

static void direction(const char *name, Vec dir, const float *view)
{
    float norm = sqrtf(dir.x*dir.x + dir.y*dir.y + dir.z*dir.z);
    Vec d = mul(dir, 1/norm);
    gpu.Uniform3f(gpu.GetUniformLocation(program, name),
                  d.x*view[0]+d.y*view[4]+d.z*view[8],
                  d.x*view[1]+d.y*view[5]+d.z*view[9],
                  d.x*view[2]+d.y*view[6]+d.z*view[10]);
}

static void render(GLFWwindow *window)
{
    glfwGetFramebufferSize(window, &width, &height);
    if (width <= 0 || height <= 0) return;
    float halfWidth = halfHeight*width/height;
    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-halfWidth*.04, halfWidth*.04, -halfHeight*.04, halfHeight*.04, .04, 200);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotatef(camera.pitch, 1, 0, 0);
    glRotatef(-camera.yaw, 0, 1, 0);
    Vec eye = viewOrigin();
    glTranslatef(-eye.x, -eye.y, -eye.z);
    gpu.UseProgram(program);
    GLint sky = gpu.GetUniformLocation(program, "sky");
    gpu.Uniform1i(sky, 1);
    gpu.Uniform3f(gpu.GetUniformLocation(program, "field"), halfWidth, halfHeight, 0);
    glBindTexture(GL_TEXTURE_2D, earth);
    glDisable(GL_DEPTH_TEST);
    glRectf(-1, -1, 1, 1);
    glEnable(GL_DEPTH_TEST);
    gpu.Uniform1i(sky, 0);
    float view[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, view);
    direction("keyDir", (Vec){-.63f, .87f, .69f}, view);
    direction("fillDir", (Vec){.84f, -.50f, .56f}, view);
    direction("rimDir", (Vec){.37f, .35f, -.91f}, view);
    gpu.Uniform3f(gpu.GetUniformLocation(program, "enabled"), state.light[0], state.light[1], state.light[2]);
    for (int i = 0; i < model.count; ++i) {
        glPushMatrix();
        pose(model.parts[i].name);
        glCallList(model.parts[i].list);
        glPopMatrix();
    }
    gpu.UseProgram(0);
    overlay();
}

static int initialize(GLFWwindow *window)
{
    glfwGetFramebufferSize(window, &width, &height);
    if (width <= 0 || height <= 0 || !loadGL()) return 0;
    reset();
    glfwSetKeyCallback(window, key);
    glfwSetCursorPosCallback(window, drag);
    glfwSetMouseButtonCallback(window, button);
    glfwSetScrollCallback(window, scroll);
    program = loadProgram();
    earth = loadBitmap("assets/earth.bmp");
    atlas = loadBitmap("assets/ui.bmp");
    return program && earth && atlas && loadStation(&model);
}

static void cleanup(void)
{
    freeModel(&model);
    if (program) gpu.DeleteProgram(program);
    glDeleteTextures(1, &earth);
    glDeleteTextures(1, &atlas);
}

static void error(int code, const char *message)
{
    fprintf(stderr, "GLFW %d: %s\n", code, message);
}

int main(int argc, char **argv)
{
    if (argc) useDataDirectory(argv[0]);
    glfwSetErrorCallback(error);
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    GLFWwindow *window = glfwCreateWindow(1200, 750, "Lingxiao | Orbital Station", NULL, NULL);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetWindowSizeLimits(window, 820, 510, GLFW_DONT_CARE, GLFW_DONT_CARE);
    int ready = initialize(window);
    double last = glfwGetTime();
    while (ready && !glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        advance(window, (float)fmin(.08, now-last));
        last = now;
        render(window);
        glfwSwapBuffers(window);
        int moving = camera.fly || state.motor || state.fold != state.folded || state.gap != state.separated;
        if (!moving || glfwGetWindowAttrib(window, GLFW_ICONIFIED)) {
            glfwWaitEvents();
            last = glfwGetTime();
        } else glfwPollEvents();
    }
    cleanup();
    glfwDestroyWindow(window);
    glfwTerminate();
    return ready ? 0 : 1;
}
