#include "shadow.h"
#include <OpenGL/OpenGL.h>
#include <mach-o/dyld.h>
#include <limits.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

static int last;
static bool visible = true;
static bool matchingButton;

static void display(void)
{
    render();
    glutSwapBuffers();
}

static void resize(int w, int h)
{
    width = w > 0 ? w : 1;
    height = h > 0 ? h : 1;
    glutPostRedisplay();
}

static Pt position(int x, int y)
{
    double s = fmin(width / 1440., height / 900.);
    return (Pt){720 + (x - width * .5) / s, 450 + (y - height * .5) / s};
}

static void mouse(int button, int state, int x, int y)
{
    Pt p = position(x, y);
    if (state == GLUT_DOWN) {
        int id = hit(p.x, p.y);
        bool secondary = button == GLUT_RIGHT_BUTTON || (glutGetModifiers() & GLUT_ACTIVE_SHIFT);
        if (secondary && p.y > 92 && p.y < 747 && !game.help)
            id = VIEW;
        else if (button != GLUT_LEFT_BUTTON)
            return;
        matchingButton = true;
        press(id, p.x, p.y);
    } else if (matchingButton) {
        release();
        matchingButton = false;
        game.hover = hit(p.x, p.y);
    }
    glutPostRedisplay();
}

static void pointer(int x, int y)
{
    Pt p = position(x, y);
    motion(p.x, p.y);
    glutPostRedisplay();
}

static void keyboard(unsigned char k, int x, int y)
{
    (void)x;
    (void)y;
    if (k == 27 && !game.help && !game.photo && !game.demo) exit(0);
    keyInput(k);
    glutPostRedisplay();
}

static void arrow(int k, int x, int y)
{
    switch (k) {
        case GLUT_KEY_LEFT: keyboard('a', x, y); break;
        case GLUT_KEY_RIGHT: keyboard('d', x, y); break;
        case GLUT_KEY_UP: keyboard('w', x, y); break;
        case GLUT_KEY_DOWN: keyboard('s', x, y); break;
    }
}

static void tick(int unused)
{
    (void)unused;
    int t = glutGet(GLUT_ELAPSED_TIME);
    if (visible && !game.paused && !game.help) {
        update(clamp((t - last) * .001, 0, .08));
        glutPostRedisplay();
    }
    last = t;
    glutTimerFunc(visible ? 16 : 100, tick, 0);
}

static void visibility(int state)
{
    visible = state == GLUT_VISIBLE;
    last = glutGet(GLUT_ELAPSED_TIME);
}

int main(int argc, char **argv)
{
    char path[PATH_MAX], dir[PATH_MAX];
    uint32_t len = sizeof path;
    if (_NSGetExecutablePath(path, &len) || !realpath(path, dir) || !strrchr(dir, '/')) return 1;
    *strrchr(dir, '/') = 0;
    // 命令行版本从可执行文件旁加载；应用包从 Contents/Resources 加载。
    const char *tail = strrchr(dir, '/');
    if (tail && !strcmp(tail, "/MacOS") && strlen(dir) + 15 < sizeof dir) {
        char inside[PATH_MAX];
        snprintf(inside, sizeof inside, "%s/../Resources", dir);
        if (realpath(inside, path)) strcpy(dir, path);
    }
    if (argc > 1 && !strcmp(argv[1], "--check")) return verify(dir);
    bool demo = argc > 1 && !strcmp(argv[1], "--demo");
    srand((unsigned)time(NULL));
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_MULTISAMPLE);
    if (!glutGet(GLUT_DISPLAY_MODE_POSSIBLE)) glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    int sw = glutGet(GLUT_SCREEN_WIDTH), sh = glutGet(GLUT_SCREEN_HEIGHT);
    double scale = fmin(1, fmin((sw - 64.) / 1440., (sh - 125.) / 900.));
    if (scale > .2) {
        width = (int)(1440 * scale);
        height = (int)(900 * scale);
    }
    glutInitWindowSize(width, height);
    glutInitWindowPosition((sw - width) / 2, (sh - height) / 2);
    glutCreateWindow("Jie Ying  |  Shadow Atelier");
    initialize(dir);
    if (demo) action(PLAY);
    glutDisplayFunc(display);
    glutReshapeFunc(resize);
    glutMouseFunc(mouse);
    glutMotionFunc(pointer);
    glutPassiveMotionFunc(pointer);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(arrow);
    glutVisibilityFunc(visibility);
    last = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16, tick, 0);
    glutMainLoop();
    return 0;
}

// 在真实 CGL 上下文中重放输入，检验投影、相机独立性、判定和结尾动画。
#define CHECK(x)                                                                                        \
    do {                                                                                                \
        if (!(x)) {                                                                                     \
            fprintf(stderr, "Check failed at %d: %s\n", __LINE__, #x);                                  \
            return 1;                                                                                   \
        }                                                                                               \
    } while (0)
int verify(const char *dir)
{
    CGLPixelFormatAttribute attr[] = {kCGLPFAAccelerated, (CGLPixelFormatAttribute)0};
    CGLPixelFormatObj fmt;
    CGLContextObj device;
    GLint n;
    CHECK(!CGLChoosePixelFormat(attr, &fmt, &n) && n);
    CHECK(!CGLCreateContext(fmt, NULL, &device));
    CGLDestroyPixelFormat(fmt);
    CHECK(!CGLSetCurrentContext(device));
    printf("Renderer: %s / %s\n", glGetString(GL_RENDERER), glGetString(GL_VERSION));
    GLuint fb, rb[2];
    width = 864;
    height = 540;
    glGenFramebuffersEXT(1, &fb);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, fb);
    glGenRenderbuffersEXT(2, rb);
    for (int i = 0; i < 2; i++) {
        glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, rb[i]);
        glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, i ? GL_DEPTH_COMPONENT24 : GL_RGBA8, width,
                                 height);
        glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT,
                                     i ? GL_DEPTH_ATTACHMENT_EXT : GL_COLOR_ATTACHMENT0_EXT,
                                     GL_RENDERBUFFER_EXT, rb[i]);
    }
    CHECK(glCheckFramebufferStatusEXT(GL_FRAMEBUFFER_EXT) == GL_FRAMEBUFFER_COMPLETE_EXT);
    initialize(dir);
    for (int i = 0; i < 3; i++) {
        startChapter(i);
        render();
        printf("%s  %d pieces  initial %.4f", CH.name, count, game.score);
        double score = game.score;
        const Pt anchors[] = {{315, 460}, {345, 381}, {446, 349}};
        motion(anchors[i].x, anchors[i].y);
        CHECK(game.traced >= 0 && game.traced < count);
        render();
        CHECK(game.score == score);
        if (i == 2) {
            CHECK(isWing());
            press(MOVE, anchors[i].x, anchors[i].y);
            motion(anchors[i].x + 100, anchors[i].y);
            release();
            CHECK(fabs(game.p.value[2] - CH.start[2] - 27) < 1e-8 && game.p.value[0] == CH.start[0]);
            startChapter(i);
        }
        motion(720, 730);
        CHECK(game.traced == NONE);
        CHECK(score > 0 && score < .94 && count > 0);
        press(VIEW, CX, CY);
        motion(CX + 130, CY - 30);
        release();
        measure();
        CHECK(game.score == score && game.view == 52);
        keyInput('v');
        CHECK(game.view == 0);
        keyInput('h');
        CHECK(game.hints == 1 && game.hint >= 0);
        action(HELP);
        update(1);
        CHECK(game.help && game.hintTime == 5);
        action(CONTINUE);
        for (int a = 0; a <= i; a++) {
            Region2 b = control(a);
            double x = b.x + b.w * (.5 + CH.goal[a] / (2 * limits[a]));
            CHECK(hit(x, b.y + 50) == a);
            press(a, b.x, b.y + 50);
            motion(x, b.y + 50);
            update(.6);
            CHECK(!game.solved);
            release();
        }
        measure();
        CHECK(game.score > .9999);
        printf("  exact %.4f", game.score);
        for (int a = 0; a <= i; a++) {
            game.p.value[a] += 2;
            measure();
            CHECK(game.score < .9999);
            printf("  %s +2 deg %.4f", a == 0 ? "yaw" : a == 1 ? "light" : "wing", game.score);
            game.p.value[a] -= 2;
        }
        puts("");
        measure();
        update(.2);
        CHECK(!game.solved);
        update(.13);
        CHECK(game.solved);
        update(.7);
        CHECK(game.score == 1.);
        render();
        update(2.4);
        render();
        CHECK(glGetError() == GL_NO_ERROR);
        action(REPLAY);
        CHECK(game.winTime < .6);
        keyInput('r');
        CHECK(!game.solved && game.score == score);
        for (int a = 0; a <= i; a++) {
            double shift = CH.goal[a] - game.p.value[a];
            for (int j = 0; j < (int)fabs(shift); j++) keyInput((shift < 0 ? "asq" : "dwe")[a]);
        }
        update(.35);
        CHECK(game.solved);
    }
    CHECK(game.cleared == 7);
    printf("All three puzzles cleared using mouse and keyboard.\n");

    // 隐藏界面时仍可打开帮助；暂停、缩放和金线开关都不改变投影。
    startChapter(0);
    double score = game.score, stamp = game.time;
    keyInput('f');
    keyInput('?');
    render();
    CHECK(game.photo && game.help);
    keyInput(27);
    keyInput(27);
    CHECK(!game.help && !game.photo);
    keyInput('t');
    update(1.);
    CHECK(game.time == stamp);
    keyInput('t');
    keyInput(' ');
    keyInput('+');
    render();
    CHECK(!game.guide && game.zoom > 1 && game.score == score);
    keyInput('v');
    keyInput('D');
    CHECK(fabs(game.p.value[0] - CH.start[0] - .2) < 1e-8);
    // 用非整数帧长检查临界停留判定。在阈值附近重新拖动时，计时必须清零。
    startChapter(0);
    for (int j = 0; j < 55; j++) keyInput('d');
    update(.28);
    CHECK(game.score >= .94 && game.score < 1 && !game.solved);
    press(MOVE, 800, 400);
    release();
    update(.07);
    CHECK(!game.solved);
    update(.26);
    CHECK(game.solved);
    update(.6);
    CHECK(game.score == 1.);
    keyInput(13);
    CHECK(game.p.level == 1 && !game.solved);
    action(PLAY);
    update(1.);
    keyInput('s');
    CHECK(!game.demo);
    puts("Pause, help, fine movement, interrupted alignment and demo takeover verified.");

    for (int i = 0; i < 3; i++) {
        startChapter(i);
        for (int j = 0; j < 5; j++) {
            action(SHUFFLE);
            CHECK(game.shuffled && game.score < .94);
            action(PLAY);
            game.demoTime = 8;
            update(.01);
            CHECK(game.score == 1.);
            action(PLAY);
        }
    }
    startChapter(0);
    game.cleared = 0;
    action(PLAY);
    for (int n = 0; n < 420 && game.demo; n++) update(.1);
    CHECK(game.p.level == 2 && game.solved && !game.demo && game.cleared == 0);
    CHECK(glGetError() == GL_NO_ERROR);
    puts("Picking, 15 shuffled layouts and continuous demo verified.");
    glDeleteRenderbuffersEXT(2, rb);
    glDeleteFramebuffersEXT(1, &fb);
    CGLSetCurrentContext(NULL);
    CGLDestroyContext(device);
    return 0;
}
