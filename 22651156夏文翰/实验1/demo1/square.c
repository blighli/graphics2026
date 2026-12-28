#include <GLFW/glfw3.h>
#include <stdio.h>

static void onKey(GLFWwindow *window, int key, int scancode, int action, int mods)
{
    (void)scancode;
    (void)mods;
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GLFW_TRUE);
}

static GLFWwindow *myInit(void)
{
    if (!glfwInit()) return NULL;
    GLFWwindow *window = glfwCreateWindow(640, 480, "Demo 1 | Square", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return NULL;
    }
    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, onKey);
    glClearColor(0, 0, 0, 1);
    return window;
}

static void myDisplay(GLFWwindow *window)
{
    int w, h;
    glfwGetFramebufferSize(window, &w, &h);
    if (w <= 0 || h <= 0) return;

    int side = w < h ? w : h;
    glViewport((w - side) / 2, (h - side) / 2, side, side);
    glClear(GL_COLOR_BUFFER_BIT);

    glColor3f(1, 1, 1);
    glBegin(GL_QUADS);
        glVertex2f(-0.5f, -0.5f);
        glVertex2f( 0.5f, -0.5f);
        glVertex2f( 0.5f,  0.5f);
        glVertex2f(-0.5f,  0.5f);
    glEnd();
    glfwSwapBuffers(window);
}

static void myClose(GLFWwindow *window)
{
    glfwDestroyWindow(window);
    glfwTerminate();
}

int main(void)
{
    GLFWwindow *window = myInit();
    if (!window) {
        fprintf(stderr, "Cannot open the square demo\n");
        return 1;
    }
    while (!glfwWindowShouldClose(window)) {
        myDisplay(window);
        glfwWaitEvents();
    }
    myClose(window);
    return 0;
}
