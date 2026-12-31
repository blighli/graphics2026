#include "shadow.h"

static GLuint metal, stand, turn;
static GLint uGlow, uClock, uPower, uFlex, uInk;

void setMetalShader(GLuint program)
{
    metal = program;
    uGlow = glGetUniformLocation(metal, "glow");
    uClock = glGetUniformLocation(metal, "clock");
    uPower = glGetUniformLocation(metal, "power");
    uFlex = glGetUniformLocation(metal, "flex");
    uInk = glGetUniformLocation(metal, "inkWash");
}

void feather(double flex, double wash)
{
    glUniform1f(uFlex, (float)flex);
    glUniform1f(uInk, (float)wash);
}

void beginMetal(void)
{
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_BLEND);
    glUseProgram(metal);
    feather(0, 0);
    glUniform3f(uGlow, RGB(CH.glow));
    glUniform1f(uClock, (float)game.time);
    glUniform1f(uPower, (float)ease(doneTime() / .65));
}
void endMetal(void)
{
    glUseProgram(0);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}
void surface(Finish m)
{
    static const Color colors[] = {0x9b4e25, 0xe0c899, 0x178675, 0x114865,
                                   0xbe3520, 0x0a1a25, 0x0b2429, 0xd99948};
    double shine = (m == BRASS || m == GILT) ? .95 : m == LACQUER ? .68 : .32;
    glColor4d(RGB(colors[m]), shine);
}

static void gem(double x, double y, double z, double rx, double ry, double rz, Finish m)
{
    glPushMatrix();
    glTranslated(x, y, z);
    glScaled(rx, ry, rz);
    surface(m);
    int n = rx > 10 ? 24 : 10;
    for (int j = 0; j < n / 2; j++) {
        glBegin(GL_QUAD_STRIP);
        for (int k = 0; k <= n; k++)
            for (int f = 0; f <= 1; f++) {
                double a = 2 * PI * k / n, b = 2 * PI * (j + f) / n - PI / 2;
                double dx = cos(a) * cos(b), dy = sin(b), dz = sin(a) * cos(b);
                glNormal3d(dx, dy, dz);
                glVertex3d(dx, dy, dz);
            }
        glEnd();
    }
    glPopMatrix();
}

static void lathe(double a, double ra, double b, double rb, Finish material)
{
    surface(material);
    int n = ra > 60 ? 128 : 32;
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= n; i++) {
        double x = cos(2 * PI * i / n), z = sin(2 * PI * i / n);
        glNormal3d(x * fabs(b - a), b > a ? ra - rb : rb - ra, z * fabs(b - a));
        glVertex3d(ra * x, a, ra * z);
        glVertex3d(rb * x, b, rb * z);
    }
    glEnd();
}

// 环形车削件。角度 0 在顶部，90 度在右侧。
static void hoop(double radius, double tube, double start, double end, Finish material)
{
    surface(material);
    int n = (int)clamp((end - start) * radius / 275, 28, 172);
    for (int j = 0; j < 10; j++) {
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= n; i++) {
            double a = mix(start, end, (double)i / n) * RAD, x = sin(a), y = -cos(a);
            for (int k = j; k <= j + 1; k++) {
                double b = k * 2 * PI / 10, r = radius + tube * cos(b);
                glNormal3d(x * cos(b), y * cos(b), sin(b));
                glVertex3d(r * x, r * y, tube * sin(b));
            }
        }
        glEnd();
    }
}

static void roundel(double x, double y, double z, double r, Finish stone)
{
    glPushMatrix();
    glTranslated(x, y, z);
    gem(0, 0, 0, r, r, .45 * r, BRASS);
    hoop(.87 * r, .075 * r, 0, 360, GILT);
    gem(0, 0, .33 * r, .61 * r, .61 * r, .32 * r, stone);
    glPopMatrix();
}

static void rosette(double x, double y, double z, double size)
{
    glPushMatrix();
    glTranslated(x, y, z);
    glScaled(size, size, size);
    for (int i = 0; i < 8; i++) {
        glRotated(45, 0, 0, 1);
        gem(0, -.6, 0, .16, .41, .115, GILT);
        gem(0, -.56, .047, .104, .278, .107, (i % 2) ? JADE : LAPIS);
    }
    roundel(0, 0, .05, .345, CINNABAR);
    glPopMatrix();
}

static void pillar(int side)
{
    glPushMatrix();
    glTranslated(253 * side, -7, -44);
    lathe(-13, 9, 227, 11, BRASS);
    lathe(-8, 11, 197, 13, LACQUER);
    for (int j = 0; j < 5; j++) {
        double y = (double[]){10, 16, 160, 177, 213}[j];
        lathe(y, 15, y + 4, 15, GILT);
    }
    lathe(182, 12, 212, 18, BRASS);
    lathe(211, 20, 229, 24, LACQUER);
    lathe(229, 26, 233, 27, GILT);
    lathe(233, 27, 243, 32, BRASS);
    lathe(243, 32, 248, 32, GILT);
    roundel(0, 0, 0, 23, LACQUER);
    rosette(0, 0, 13, 24);
    glPopMatrix();
}

static void base(void)
{
    lathe(202, 28, 235, 48, BRASS);
    lathe(213, 30, 221, 43, GILT);
    lathe(219, 4, 224, 153, LACQUER);
    lathe(224, 153, 226, 165, GILT);
    lathe(226, 165, 232, 170, BRASS);
    lathe(232, 170, 235, 168, GILT);
    lathe(235, 168, 250, 168, LACQUER);
    lathe(250, 168, 254, 181, GILT);
    lathe(254, 181, 265, 195, BRASS);
    lathe(265, 195, 270, 197, GILT);
    lathe(270, 197, 278, 197, LACQUER);
    lathe(278, 197, 280, 191, BRASS);
    for (int i = 0; i < 52; i++) {
        glPushMatrix();
        glRotated(360. * i / 52., 0, 1, 0);
        gem(0, 242.5, 168, 6, 2.2, 1.8, GILT);
        gem(0, 259, 189, 3, 5, 1.6, LACQUER);
        glPopMatrix();
    }
    glPushMatrix();
    glTranslated(0, 246, 185);
    gem(0, 0, 0, 45, 19, 9, BRASS);
    gem(0, 0, 4, 38, 15, 7, LACQUER);
    rosette(0, 0, 12, 24);
    for (int k = -1; k <= 1; k += 2) gem(23 * k, 0, 12, 7, 2.8, 3, GILT);
    glPopMatrix();
}

void buildStand(void)
{
    stand = glGenLists(2);
    turn = stand + 1;
    glNewList(stand, GL_COMPILE);
    base();
    pillar(1);
    pillar(-1);
    glPushMatrix();
    glTranslated(0, -7, -44);
    hoop(253, 11, -91, 91, BRASS);
    hoop(254, 7.2, -89, 89, LACQUER);
    hoop(244, 2, -90, 90, GILT);
    hoop(263, 2.2, -90, 90, GILT);
    hoop(238, 1.35, -86, 86, GILT);
    for (int i = -16; i <= 16; i++) {
        glPushMatrix();
        glRotated(i * 5.25, 0, 0, 1);
        gem(0, -254, 10, i % 4 ? 2.7 : 5, 5.3, 2, GILT);
        if (i % 4 == 0) roundel(0, -254, 13, 9, JADE);
        glPopMatrix();
    }
    for (int i = -1; i <= 1; i += 2) {
        glPushMatrix();
        glRotated(36 * i, 0, 0, 1);
        rosette(0, -254, 15, 20);
        glPopMatrix();
    }
    glPopMatrix();
    lathe(-260, 4, -223, 4, GILT);
    gem(0, -235, 0, 12, 15, 12, LACQUER);
    lathe(-231, 8, -222, 23, GILT);
    rosette(0, -265, 2, 29);
    glEndList();

    glNewList(turn, GL_COMPILE);
    lathe(-230, 3, -222, 59, LACQUER);
    lathe(-222, 59, -219, 62, BRASS);
    lathe(-219, 62, -214, 58, GILT);
    lathe(-214, 58, -209, 18, LACQUER);
    glPushMatrix();
    glTranslated(0, -214, 0);
    glRotated(90, 1, 0, 0);
    hoop(198, 3, 0, 360, GILT);
    hoop(204, 1.3, 0, 360, BRASS);
    hoop(159, 1.7, 0, 360, BRASS);
    for (int j = 0; j < 24; j++) {
        glRotated(15, 0, 0, 1);
        gem(0, 199, 0, 3, 4, 3.7, GILT);
        if (j % 3 == 0) gem(0, 126, 0, 1.4, 75, 1.65, BRASS);
    }
    glPopMatrix();
    glPushMatrix();
    glTranslated(0, 193, 0);
    glRotated(90, 1, 0, 0);
    hoop(166, 2.7, 0, 360, BRASS);
    hoop(171, 1.4, 0, 360, GILT);
    for (int j = 0; j < 48; j++) {
        glRotated(7.5, 0, 0, 1);
        gem(0, 166, 0, j % 4 == 0 ? 4 : 2, 4, 2.5, j % 4 == 0 ? JADE : GILT);
        if (j % 8 == 0) gem(0, 90, 0, 1.7, 76, 1.1, BRASS);
    }
    glPopMatrix();
    lathe(192, 15, 206, 28, LACQUER);
    lathe(190, 16, 194, 22, GILT);
    glEndList();
}

void modelBase(void)
{
    glTranslated(CX, CY, 0);
    glScaled(.99, .99, .99);
    glRotated(-8, 1, 0, 0);
}

void carousel(bool picking)
{
    glRotated(game.view, 0, 1, 0);
    glRotated(game.pitch, 1, 0, 0);
    glRotated((game.p.level == 1 ? 61 : -58) + diff(YAW), 0, 1, 0);
    if (!picking) glCallList(turn);
    glScaled(game.zoom * .87, game.zoom * .87, game.zoom * .87);
    if (game.p.level == 2) glTranslated(0, 17, 0);
}

void instrument(void)
{
    glPushMatrix();
    modelBase();
    beginMetal();
    glCallList(stand);
    glPushMatrix();
    carousel(false);
    for (int i = 0; i < count; i++) {
        Piece *p = &parts[i];
        // 吊点随内环转动；吊丝竖直连接上方转架。
        double x = p->hookX, y = p->hookY;
        if (game.p.level == 2 && (p->group == 1 || p->group == 2)) {
            double t = (p->group == 1 ? 1 : -.62) * diff(WING) * RAD;
            x = -23 + (p->hookX + 23) * cos(t) - (p->hookY - 2) * sin(t);
            y = 2 + (p->hookX + 23) * sin(t) + (p->hookY - 2) * cos(t);
        }
        double top = -214 / (game.zoom * .87) - (game.p.level == 2 ? 17 : 0);
        glPushMatrix();
        glTranslated(x, 0, p->z);
        lathe(top, .54, y, .54, GILT);
        gem(0, y - 2, 0, 3.05, 4, 3.05, BRASS);
        gem(0, top, 0, 3.3, 4, 3.3, GILT);
        glPopMatrix();
    }
    drawFigure(false, 0, 0, 0);
    glPopMatrix();
    endMetal();
    glPopMatrix();
    bloom(CX, CY + 268, 38, 35, CH.glow, .35 + .1 * sin(game.time * 3));
    bloom(CX, CY - 269, 65, 65, CH.glow, .29);
    spark(CX - 7, CY - 272, 11, 0xffedbe, .93);
}
