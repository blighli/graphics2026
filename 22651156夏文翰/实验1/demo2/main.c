#include <GLFW/glfw3.h>
#include <math.h>
#include <stdio.h>

static double yaw = -30.0, pitch = 20.0, zoom = 1.0;
static int dragging = 0;
static double lastX = 0.0, lastY = 0.0;

static void house(void)
{
    glBegin(GL_QUADS);
        // 前墙 (+Z)
        glColor3f(0.95f, 0.90f, 0.80f);
        glVertex3f(-0.60f, -0.70f,  0.50f);
        glVertex3f( 0.60f, -0.70f,  0.50f);
        glVertex3f( 0.60f,  0.10f,  0.50f);
        glVertex3f(-0.60f,  0.10f,  0.50f);

        // 右墙 (+X)
        glColor3f(0.86f, 0.80f, 0.70f);
        glVertex3f( 0.60f, -0.70f,  0.50f);
        glVertex3f( 0.60f, -0.70f, -0.50f);
        glVertex3f( 0.60f,  0.10f, -0.50f);
        glVertex3f( 0.60f,  0.10f,  0.50f);

        // 左墙 (-X)
        glColor3f(0.82f, 0.76f, 0.66f);
        glVertex3f(-0.60f, -0.70f, -0.50f);
        glVertex3f(-0.60f, -0.70f,  0.50f);
        glVertex3f(-0.60f,  0.10f,  0.50f);
        glVertex3f(-0.60f,  0.10f, -0.50f);

        // 后墙 (-Z)
        glColor3f(0.76f, 0.70f, 0.60f);
        glVertex3f( 0.60f, -0.70f, -0.50f);
        glVertex3f(-0.60f, -0.70f, -0.50f);
        glVertex3f(-0.60f,  0.10f, -0.50f);
        glVertex3f( 0.60f,  0.10f, -0.50f);

        // 墙体底面 (-Y)
        glColor3f(0.50f, 0.46f, 0.42f);
        glVertex3f(-0.60f, -0.70f, -0.50f);
        glVertex3f( 0.60f, -0.70f, -0.50f);
        glVertex3f( 0.60f, -0.70f,  0.50f);
        glVertex3f(-0.60f, -0.70f,  0.50f);

        // 屋檐底面
        glColor3f(0.46f, 0.20f, 0.14f);
        glVertex3f(-0.72f,  0.10f, -0.62f);
        glVertex3f( 0.72f,  0.10f, -0.62f);
        glVertex3f( 0.72f,  0.10f,  0.62f);
        glVertex3f(-0.72f,  0.10f,  0.62f);

        // 正面木门（略微前移避免与前墙重合产生深度冲突）
        glColor3f(0.45f, 0.27f, 0.14f);
        glVertex3f(-0.18f, -0.70f,  0.505f);
        glVertex3f( 0.18f, -0.70f,  0.505f);
        glVertex3f( 0.18f, -0.16f,  0.505f);
        glVertex3f(-0.18f, -0.16f,  0.505f);
    glEnd();

    // 四棱锥屋顶的四个三角形坡面
    glBegin(GL_TRIANGLES);
        glColor3f(0.82f, 0.34f, 0.24f);
        glVertex3f(-0.72f, 0.10f,  0.62f);
        glVertex3f( 0.72f, 0.10f,  0.62f);
        glVertex3f( 0.00f, 0.75f,  0.00f);

        glColor3f(0.74f, 0.29f, 0.20f);
        glVertex3f( 0.72f, 0.10f,  0.62f);
        glVertex3f( 0.72f, 0.10f, -0.62f);
        glVertex3f( 0.00f, 0.75f,  0.00f);

        glColor3f(0.68f, 0.26f, 0.18f);
        glVertex3f(-0.72f, 0.10f, -0.62f);
        glVertex3f(-0.72f, 0.10f,  0.62f);
        glVertex3f( 0.00f, 0.75f,  0.00f);

        glColor3f(0.62f, 0.23f, 0.16f);
        glVertex3f( 0.72f, 0.10f, -0.62f);
        glVertex3f(-0.72f, 0.10f, -0.62f);
        glVertex3f( 0.00f, 0.75f,  0.00f);
    glEnd();
}

static void myDisplay(GLFWwindow *window)
{
    int w, h;
    glfwGetFramebufferSize(window, &w, &h);
    if (w <= 0 || h <= 0) return;

    glViewport(0, 0, w, h);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    double unit = 1.65 / (zoom * (w < h ? w : h));
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-w * unit, w * unit, -h * unit, h * unit, -10.0, 10.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotated(pitch, 1.0, 0.0, 0.0);
    glRotated(yaw, 0.0, 1.0, 0.0);
    house();
    glfwSwapBuffers(window);
}

static void mouseButton(GLFWwindow *w, int button, int action, int mods)
{
    (void)mods;
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;
    dragging = (action == GLFW_PRESS);
    glfwGetCursorPos(w, &lastX, &lastY);
}

static void mouseMove(GLFWwindow *w, double x, double y)
{
    (void)w;
    if (!dragging) return;
    yaw += (x - lastX) * 0.4;
    pitch = fmax(-80.0, fmin(80.0, pitch + (y - lastY) * 0.4));
    lastX = x;
    lastY = y;
}

static void scroll(GLFWwindow *w, double dx, double dy)
{
    (void)w;
    (void)dx;
    zoom = fmax(0.5, fmin(3.0, zoom * pow(1.1, dy)));
}

static void onKey(GLFWwindow *w, int key, int scan, int action, int mods)
{
    (void)scan;
    (void)mods;
    if (action != GLFW_PRESS) return;
    if (key == GLFW_KEY_ESCAPE) {
        glfwSetWindowShouldClose(w, GLFW_TRUE);
    } else if (key == GLFW_KEY_R) {
        yaw = -30.0;
        pitch = 20.0;
        zoom = 1.0;
    }
}

static GLFWwindow *myInit(void)
{
    if (!glfwInit()) return NULL;
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    glfwWindowHint(GLFW_SAMPLES, 4);
    GLFWwindow *w = glfwCreateWindow(760, 760, "Demo 2 | House", NULL, NULL);
    if (!w) {
        glfwTerminate();
        return NULL;
    }
    glfwMakeContextCurrent(w);
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.12f, 0.16f, 0.22f, 1.0f);
    glfwSetMouseButtonCallback(w, mouseButton);
    glfwSetCursorPosCallback(w, mouseMove);
    glfwSetScrollCallback(w, scroll);
    glfwSetKeyCallback(w, onKey);
    return w;
}

static void myClose(GLFWwindow *w)
{
    glfwDestroyWindow(w);
    glfwTerminate();
}

int main(void)
{
    GLFWwindow *w = myInit();
    if (!w) {
        fprintf(stderr, "Cannot open the house demo\n");
        return 1;
    }
    while (!glfwWindowShouldClose(w)) {
        myDisplay(w);
        glfwWaitEvents();
    }
    myClose(w);
    return 0;
}
