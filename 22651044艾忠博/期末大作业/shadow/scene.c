#include "shadow.h"
#include <stdlib.h>
#include <string.h>

int width = 1440, height = 900;
static GLuint target, actual, fbo, softGlow, silk, focus, pickBuffer;
static int tracedBefore = -1;
static unsigned char ref[SIZE * SIZE], mask[SIZE * SIZE];
static int pattern = -1;

static void fail(const char *msg)
{
    fprintf(stderr, "OpenGL: %s\n", msg);
    exit(EXIT_FAILURE);
}

static GLuint compile(GLenum type, const char *dir, const char *file)
{
    char path[4096], buf[32768];
    if (snprintf(path, sizeof path, "%s/%s", dir, file) >= (int)sizeof path) fail(file);
    FILE *f = fopen(path, "rb");
    if (!f) fail(path);
    buf[fread(buf, 1, sizeof buf - 1, f)] = 0;
    if (!feof(f)) fail(file);
    fclose(f);
    const char *source = buf;
    GLuint obj = glCreateShader(type);
    glShaderSource(obj, 1, &source, NULL);
    glCompileShader(obj);
    GLint ok;
    glGetShaderiv(obj, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        glGetShaderInfoLog(obj, sizeof buf, NULL, buf);
        fprintf(stderr, "%s\n", buf);
        fail(file);
    }
    return obj;
}

static GLuint program(const char *dir, const char *vs, const char *fs)
{
    GLuint a = compile(GL_VERTEX_SHADER, dir, vs), b = compile(GL_FRAGMENT_SHADER, dir, fs);
    GLuint obj = glCreateProgram();
    glAttachShader(obj, a);
    glAttachShader(obj, b);
    glLinkProgram(obj);
    glDeleteShader(a);
    glDeleteShader(b);
    GLint ok;
    glGetProgramiv(obj, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[4096];
        glGetProgramInfoLog(obj, sizeof log, NULL, log);
        fail(log);
    }
    return obj;
}

static GLuint texture(int w, int h, const unsigned char *data)
{
    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    return id;
}

// 投影只受光源和机构控制，观察相机、装饰架和吊线不参与谜题。
static void expose(GLuint tex, unsigned char *out, bool goal, double anim, double t)
{
    GLint old;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING_EXT, &old);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, fbo);
    glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_TEXTURE_2D, tex, 0);
    if (glCheckFramebufferStatusEXT(GL_FRAMEBUFFER_EXT) != GL_FRAMEBUFFER_COMPLETE_EXT)
        fail("shadow framebuffer");
    glViewport(0, 0, SIZE, SIZE);
    glUseProgram(0);
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-RADIUS, RADIUS, RADIUS, -RADIUS, -600, 600);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslated(0, game.p.level == 2 ? 34 : game.p.level == 0 ? 15 : 0, 0);
    glRotated(diff(LIGHT), 1, 0, 0);
    glRotated(diff(YAW), 0, 1, 0);
    if (anim > 0 && game.p.level == 1) {
        glTranslated(10 * sin(t * 2.5) * anim, -13 * sin(t * 3) * anim, 0);
        glRotated(5 * sin(2.2 * t) * anim, 0, 0, 1);
    }
    glColor4f(1, 1, 1, 1);
    if (tex == focus) {
        const Piece *p = &parts[game.traced];
        glPushMatrix();
        transformPiece(p, 0, 0);
        glCallList(p->body);
        glCallList(p->trim);
        glPopMatrix();
    } else
        drawFigure(true, goal ? 0 : anim, t, 0);
    if (out) glReadPixels(0, 0, SIZE, SIZE, GL_RED, GL_UNSIGNED_BYTE, out);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, (GLuint)old);
}

void measure(void)
{
    // 变阵只改角度零点。同一关的目标投影始终对应三个相对角都为零。
    if (pattern != game.p.level) {
        Pose p = game.p;
        memcpy(game.p.value, game.goal, sizeof game.goal);
        expose(target, ref, true, 0, 0);
        game.p = p;
        pattern = p.level;
    }
    expose(actual, mask, false, 0, 0);
    int both = 0, total = 0;
    // 圆幕外的像素不可见；逐行限定计数范围，避免方形纹理四角干扰。
    for (int y = 0; y < SIZE; y++) {
        double d = y + .5 - SIZE * .5;
        int span = (int)round(sqrt(SIZE * SIZE * .25 - d * d)), mid = y * SIZE + SIZE / 2;
        for (int i = mid - span; i < mid + span; i++) {
            // 离屏纹理的红通道只取 0 或 255，取最高位即可得到二值掩码。
            both += (ref[i] & mask[i]) >> 7;
            total += (ref[i] | mask[i]) >> 7;
        }
    }
    if (!total) fail("empty silhouette");
    game.score = (double)both / total;
    game.dirty = false;
    tracedBefore = -1;
}

// 把鼠标下一个逻辑像素投影到 1 × 1 的颜色与深度附件。
// 红通道保存编号，深度测试选出最前一片；镂空处可以点到背后的裁片。
int pickPart(double x, double y)
{
    if (fabs(x - CX) > 310 || fabs(y - CY) > 278) return NONE;
    GLint old;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING_EXT, &old);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, pickBuffer);
    glViewport(0, 0, 1, 1);
    glUseProgram(0);
    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_DITHER);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(x - .5, x + .5, y + .5, y - .5, -2000, 2000);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    modelBase();
    carousel(true);
    for (int i = 0; i < count; i++) {
        glPushMatrix();
        transformPiece(&parts[i], 0, 0);
        glColor3ub((GLubyte)(i + 1), 0, 0);
        glCallList(parts[i].body);
        glCallList(parts[i].trim);
        glPopMatrix();
    }
    GLubyte p[4] = {0};
    glReadPixels(0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, p);
    glEnable(GL_DITHER);
    glDisable(GL_DEPTH_TEST);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, (GLuint)old);
    return p[0] > 0 && p[0] <= count ? p[0] - 1 : NONE;
}

static void pickingBuffer(void)
{
    GLint old;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING_EXT, &old);
    glGenFramebuffersEXT(1, &pickBuffer);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, pickBuffer);
    GLuint ids[2];
    glGenRenderbuffersEXT(2, ids);
    for (int i = 0; i < 2; i++) {
        glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, ids[i]);
        glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, i ? GL_DEPTH_COMPONENT24 : GL_RGBA8, 1, 1);
        glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT,
                                     i ? GL_DEPTH_ATTACHMENT_EXT : GL_COLOR_ATTACHMENT0_EXT,
                                     GL_RENDERBUFFER_EXT, ids[i]);
    }
    if (glCheckFramebufferStatusEXT(GL_FRAMEBUFFER_EXT) != GL_FRAMEBUFFER_COMPLETE_EXT)
        fail("picking framebuffer");
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, (GLuint)old);
}

void initialize(const char *directory)
{
    silk = program(directory, "flat.vert", "silk.frag");
    setMetalShader(program(directory, "metal.vert", "metal.frag"));
    glGenFramebuffersEXT(1, &fbo);
    actual = texture(SIZE, SIZE, NULL);
    target = texture(SIZE, SIZE, NULL);
    focus = texture(SIZE, SIZE, NULL);
    pickingBuffer();
    unsigned char v[128 * 128 * 4];
    for (int i = 0; i < 128 * 128; i++) {
        double x = (i % 128 - 63.5) / 63.5, y = (i / 128 - 63.5) / 63.5, q = x * x + y * y;
        v[4 * i] = v[4 * i + 1] = v[4 * i + 2] = 255;
        v[4 * i + 3] = (unsigned char)(255 * exp(-4.2 * q) * clamp((1 - q) * 4, 0, 1));
    }
    softGlow = texture(128, 128, v);
    glEnable(GL_NORMALIZE);
    buildStand();
    startChapter(0);
}

static void stage(void)
{
    double scale = fmin(width / 1440., height / 900.);
    double w = width / scale, h = height / scale;
    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(720 - w * .5, 720 + w * .5, 450 + h * .5, 450 - h * .5, -2000, 2000);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);
    glUseProgram(0);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void quad(double x, double y, double w, double h)
{
    glBegin(GL_QUADS);
    glTexCoord2f(0, 1);
    glVertex2d(x, y);
    glTexCoord2f(1, 1);
    glVertex2d(x + w, y);
    glTexCoord2f(1, 0);
    glVertex2d(x + w, y + h);
    glTexCoord2f(0, 0);
    glVertex2d(x, y + h);
    glEnd();
}
void box(double x, double y, double w, double h, Color c, double a)
{
    color(c, a);
    quad(x, y, w, h);
}
void tile(GLuint tex, double x, double y, double w, double h, double a)
{
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, tex);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glColor4d(a, a, a, a);
    quad(x, y, w, h);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}
void disk(double x, double y, double r, Color c, double a)
{
    int n = (int)clamp(r * 1.4, 12, 160);
    color(c, a);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2d(x, y);
    for (int i = 0; i <= n; i++) glVertex2d(x + r * cos(i * 2 * PI / n), y + r * sin(i * 2 * PI / n));
    glEnd();
}
void line(double x, double y, double u, double v, double w, Color c, double a)
{
    double d = hypot(u - x, v - y);
    if (d < 1e-6) return;
    double dx = (y - v) * w * .5 / d, dy = (u - x) * w * .5 / d;
    color(c, a);
    glBegin(GL_QUADS);
    glVertex2d(x + dx, y + dy);
    glVertex2d(u + dx, v + dy);
    glVertex2d(u - dx, v - dy);
    glVertex2d(x - dx, y - dy);
    glEnd();
}
void ring(double x, double y, double r, double w, Color c, double a)
{
    int n = (int)clamp(r * 1.6, 24, 220);
    color(c, a);
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= n; i++) {
        double dx = cos(2 * PI * i / n), dy = sin(2 * PI * i / n);
        glVertex2d(x + (r - w * .5) * dx, y + (r - w * .5) * dy);
        glVertex2d(x + (r + w * .5) * dx, y + (r + w * .5) * dy);
    }
    glEnd();
}
void bloom(double x, double y, double w, double h, Color c, double a)
{
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, softGlow);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    color(c, a);
    quad(x - w, y - h, w * 2, h * 2);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}
void spark(double x, double y, double r, Color c, double a)
{
    color(c, a);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2d(x, y);
    for (int i = 0; i <= 8; i++) {
        double h = i % 2 ? .16 : 1;
        glVertex2d(x + r * h * cos(i * PI / 4), y + r * h * sin(i * PI / 4));
    }
    glEnd();
}

static void silkScreen(double hide)
{
    double t = game.time, w = doneTime();
    bloom(MX, MY, 514, 502, CH.glow, .57);
    bloom(MX, MY + 60, 430, 390, CH.glow, .34);
    glUseProgram(silk);
    const GLuint textures[] = {art[PAPER], actual, target, focus};
    const char *names[] = {"paper", "shadow", "target", "selection"};
    glUniform1f(glGetUniformLocation(silk, "picked"), game.traced >= 0 ? 1.f : 0.f);
    for (int i = 0; i < 4; i++) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, textures[i]);
        glUniform1i(glGetUniformLocation(silk, names[i]), i);
    }
    glUniform1f(glGetUniformLocation(silk, "pixel"), 1.f / SIZE);
    glUniform1f(glGetUniformLocation(silk, "guide"), game.guide ? (float)(1 - ease(w / .4)) : 0);
    glUniform1f(glGetUniformLocation(silk, "clock"), (float)t);
    glUniform1f(glGetUniformLocation(silk, "ending"), (float)ease(w / .55));
    glUniform1f(glGetUniformLocation(silk, "vanish"), (float)hide);
    glUniform3f(glGetUniformLocation(silk, "accent"), RGB(CH.glow));
    quad(MX - RADIUS, MY - RADIUS, 2 * RADIUS, 2 * RADIUS);
    for (int i = 3; i >= 0; i--) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    glUseProgram(0);
    tile(art[BEZEL], MX - 321, MY - 321, 642, 642, 1);
    double a = t * .17;
    for (int j = 0; j < 3; j++) {
        double x = MX + 295 * cos(a + j * PI * .667), y = MY + 295 * sin(a + j * PI * .667);
        bloom(x, y, 49, 39, CH.glow, .34);
        spark(x, y, 9 + 3 * sin(2 * t + j), 0xffefbd, .94);
    }
}

static void lanternAt(double x, double y, double s, double phase)
{
    double drift = .052 * sin(game.time * 1.03 + phase);
    double k = .35 + .05 * sin(game.time * 3 + phase);
    glPushMatrix();
    glTranslated(x, y, 0);
    glRotated(drift / RAD, 0, 0, 1);
    glScaled(s, s, 1);
    bloom(0, 120, 151, 176, 0xff823e, k);
    tile(art[LANTERN], -55, 0, 110, 275, 1);
    bloom(0, 122, 66, 76, 0xffb957, .27 + k);
    glPopMatrix();
}

static void fallen(double x, double y, double s, double rot, double a)
{
    Color petal = (Color[]){0xffce75, 0xff9eaa, 0xb2e5f6}[game.p.level];
    glPushMatrix();
    glTranslated(x, y, 0);
    glRotated(rot, 0, 0, 1);
    glScaled(s, .31 * s, 1);
    disk(0, 0, 1.5, petal, a);
    glPopMatrix();
}

static void stageArt(void)
{
    const double t = game.time;
    tile(art[LANDSCAPE], 0, 0, 1440, 900, 1);
    tile(art[FLOOR], 0, 615, 1440, 285, 1);
    tile(art[BRANCH], -65, 49, 395, 290, 1);
    tile(art[BRANCH], 1501, 46, -355, 271, 1);
    lanternAt(69, 72, .82, 0);
    lanternAt(1371, 57, .73, 1.5);
    lanternAt(123, 61, .44, 2.3);
    for (int j = 0; j < 28; j++) {
        double x = fmod(j * 393.7 + 93, 1440), y = 635 + fmod(j * 319.7, 109);
        fallen(x, y, 2 + j % 4, j * 48, .69);
    }
    // 两座独立的木座，暗部接地，金色沿木纹反射。
    glPushMatrix();
    glTranslated(CX, 682, 0);
    glScaled(1, .122, 1);
    disk(0, 0, 239, 0x100f12, .69);
    ring(0, 0, 233, 3.1, CH.glow, .73);
    glPopMatrix();
    glPushMatrix();
    glTranslated(MX, 696, 0);
    glScaled(1, .113, 1);
    disk(0, 0, 227, 0x0c1215, .82);
    ring(0, 0, 227, 3, CH.glow, .54);
    glPopMatrix();
    for (int k = -1; k <= 1; k += 2) {
        int x = MX + k * 159;
        box(x - 14, 634, 28, 58, 0x45291e, 1);
        box(x - 10, 635, 20, 56, 0x173039, 1);
        line(x - 10, 640, x - 10, 690, 2.4, 0xdf9f54, 1);
        for (int i = 0; i < 3; i++) {
            double w = 31 + i * 8;
            box(x - w * .5, 674 + 6 * i, w, 7, 0x733d21, 1);
            box(x - w * .5, 674 + 6 * i, w, 2.5, 0xe8ad64, 1);
        }
    }
    for (int j = 0; j < 86; j++) {
        double x = fmod(372.3 * j + t * 7, 1470) - 15,
               y = fmod(67 + 83.79 * j + t * (2 + j % 4), 535) + 103;
        double s = .5 + .47 * sin(t * .9 + 25.7 * j);
        disk(x, y, s * 1.6 + .3, 0xffe5a4, .81 * s);
        if (j % 3 == 1) bloom(x, y, 13, 13, CH.glow, .21 * s);
    }
}

static void rays(void)
{
    double h = game.p.value[LIGHT] * 1.9;
    double source = CY + h;
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    for (int j = 0; j < 2; j++) {
        glBegin(GL_QUADS);
        color(0xf9b254, 0);
        glVertex2d(490, source - 38);
        glVertex2d(490, source + 38);
        color(0xffca67, .105);
        glVertex2d(843, MY + 181 - j * 69);
        glVertex2d(843, MY - 181 + j * 69);
        glEnd();
    }
    for (int j = -4; j <= 4; j++) {
        double d = j * 41 + 15 * sin(game.time * .43 + j);
        line(559, source + d * .34, 821, MY + d, .95, CH.glow, .12);
    }
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

static void effects(void)
{
    double t = game.time, w = doneTime();
    for (int j = 0; j < 17; j++) {
        double x = fmod(81 + j * 251.91 + cos(t * .64 + j) * 34 + t * 9, 1518) - 39;
        double y = 104 + fmod(j * 142.64 + t * (22 + j % 5), 525);
        if (hypot(x - MX, y - MY) > 255)
            fallen(x, y, 2.3 + 2.7 * cos(t + j) * cos(t + j), t * 53 + j * 22, .6);
    }
    if (!game.solved) return;
    for (int j = 0; j < 76; j++) {
        double z = fmod(w * .42 + .0813 * j, 1.), a = j * 2.399963 + t * .25;
        double r = 254 + z * 115;
        double x = MX + r * cos(a), y = MY + r * sin(a);
        double k = sin(PI * z) * ease(w / .68);
        if (y < 726 && y > 92) {
            bloom(x, y, 20, 20, CH.glow, k * .49);
            spark(x, y, k * (3 + j % 7), 0xffebbf, k);
        }
    }
    double k = sin(PI * clamp((w - .24) / .86, 0, 1));
    if (k > 0) bloom(MX, MY, 420, 420, CH.silk, k * .61);
}

// 鹤影沿三次贝塞尔轨迹飞离纸幕，前后翼绕肩轴以相反方向扇动。
static Pt route(double u)
{
    double v = 1 - u;
    return (Pt){MX * v * v * v + 3 * 1000 * u * v * v + 3 * 490 * u * u * v - 370 * u * u * u,
                (MY + 34) * v * v * v + 3 * 384 * u * v * v + 3 * 331 * u * u * v + 356 * u * u * u};
}

static void flight(double u)
{
    Pt p = route(u);
    double t = doneTime(), h = ease(u * 5.5);
    double size = 1 + .415 * sin(PI * clamp(u * .78, 0, 1));
    for (int i = 0; i < 119; i++) {
        double b = fmod(i * .0843 + t * .35, 1.);
        Pt r = route(clamp(u - .35 * b, 0, 1));
        double a = sin(b * PI) * h * ease((1 - u) / .2);
        double x = r.x + 117 + 90 * sin(i * 5.85),
               y = r.y + 24 + 103 * b * sin(1.7 * i) + sin(t * 3 + i) * 12;
        bloom(x, y, 17, 16, CH.glow, .29 * a);
        spark(x, y, 2 + i % 7, 0xffedba, a);
    }
    bloom(p.x, p.y, 247 * size, 130 * size, CH.silk, .245 * h);
    glPushMatrix();
    glTranslated(p.x, p.y + 16 * h * sin(t * 4.9 + .7), 0);
    glScaled(size, size, size);
    glRotated(h * (13 - 18 * u), 0, 0, 1);
    glRotated(-h * 15, 0, 1, 0);
    beginMetal();
    drawFigure(false, 1, u * 5, 1);
    endMetal();
    glPopMatrix();
}

void render(void)
{
    const double w = doneTime();
    if (game.dirty) measure();
    if (game.solved && game.p.level < 2 && w > .6) {
        double a = ease((w - .6) / .48);
        expose(actual, NULL, false, a, w - .6);
    }
    if (game.traced >= 0 && game.traced != tracedBefore) {
        expose(focus, NULL, false, 0, 0);
        tracedBefore = game.traced;
    }
    stage();
    Color dark = blend(CH.sky, 0x01060a, .64);
    glClearColor(RGB(dark), 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    double s = fmin(width / 1440., height / 900.);
    int sw = (int)round(1440 * s), sh = (int)round(900 * s);
    glEnable(GL_SCISSOR_TEST);
    glScissor((width - sw) / 2, (height - sh) / 2, sw, sh);
    stageArt();
    rays();
    instrument();
    double u = (w - 1.25) / 5.;
    bool fly = game.p.level == 2 && u >= 0 && u <= 1.19;
    silkScreen(fly ? ease(u * 17) * (1 - ease((u - .91) * 4)) : 0);
    effects();
    if (fly && u <= 1.) {
        double d = ease(u / .35) * ease((1 - u) / .23);
        box(0, 0, 1440, 900, 0x051328, .39 * d);
        flight(u);
    }
    if (game.intro < .34) box(0, 0, 1440, 900, dark, .52 * (1 - ease(game.intro / .34)));
    if (!game.photo || game.help) drawHUD();
    glDisable(GL_SCISSOR_TEST);
}
