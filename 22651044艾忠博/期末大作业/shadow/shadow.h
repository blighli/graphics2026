#ifndef JIEYING_H
#define JIEYING_H

#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>

// 模型、舞台、鼠标统一使用右为 x 正、下为 y 正、朝观察者为 z 正的坐标。
#define PI 3.14159265358979323846
#define RAD (PI / 180.0)
#define CX 391
#define CY 405
#define MX 1034
#define MY 405
#define RADIUS 271
#define SIZE 768
#define MAX_PIECES 40
#define RGB(c) ((c) >> 16 & 255) / 255.f, ((c) >> 8 & 255) / 255.f, ((c) & 255) / 255.f
typedef unsigned Color;
typedef struct {
    double x, y;
} Pt;
typedef struct {
    double x, y, w, h;
} Region2;
typedef struct {
    int level;
    double value[3];
} Pose;
typedef struct {
    const char *name, *verse;
    double start[3], goal[3];
    Color sky, haze, ridge, glow, jade, silk, shade;
} Chapter;
typedef struct {
    Pose p;
    bool solved, guide, help, demo, paused, photo, shownByDemo, shuffled;
    int cleared, hover, drag, selected, steps, hints, hint, traced;
    // 总时钟、手动解谜用时和通关动画分别计时，帮助窗口冻结全部时钟。
    double score, time, playTime, winTime, intro, hintTime, alignTime;
    double dragX, dragY, goal[3], from[3], snap[3], view, pitch, zoom, fromView, fromPitch;
    double demoTime;
    bool dirty;
} Game;

extern Game game;
extern const Chapter chapters[3];
extern const double limits[3];
extern int width, height;
#define CH (chapters[game.p.level])
static inline double clamp(double x, double a, double b)
{
    return x < a ? a : x > b ? b : x;
}
static inline double mix(double a, double b, double t)
{
    return a + (b - a) * t;
}
static inline double ease(double t)
{
    t = clamp(t, 0, 1);
    return t * t * (3 - 2 * t);
}
static inline bool inside(Region2 r, double x, double y)
{
    return x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h;
}
static inline void color(Color c, double a)
{
    glColor4f(RGB(c), (GLfloat)a);
}
static inline double diff(int k)
{
    return game.p.value[k] - game.goal[k];
}
static inline double doneTime(void)
{
    return game.solved ? game.winTime : 0;
}
static inline Color blend(Color a, Color b, double t)
{
    t = clamp(t, 0, 1);
    Color c = 0;
    for (int i = 0; i <= 16; i += 8) c |= (Color)round(mix((a >> i) & 255, (b >> i) & 255, t)) << i;
    return c;
}

// 关卡状态、输入与界面命中共享布局。
enum {
    NONE = -1,
    YAW,
    LIGHT,
    WING,
    CHAPTER = 4,
    RESET = 7,
    HELP,
    GUIDE,
    HINT,
    PLAY,
    NEXT,
    REPLAY,
    CLOSE,
    VIEW,
    MOVE,
    CONTINUE,
    PINION,
    SHUFFLE
};
Region2 control(int id);
int hit(double x, double y);
void startChapter(int level);
void update(double dt);
void action(int id);
void keyInput(unsigned char key);
void press(int id, double x, double y);
void motion(double x, double y);
void release(void);

// 分片路径在构建时镶边并挤出为可旋转的实体。
typedef enum { BRASS, IVORY, JADE, LAPIS, CINNABAR, INK, LACQUER, GILT } Finish;
typedef struct {
    GLuint body, trim;
    double hookX, hookY, z;
    int side, group;
    Finish finish;
} Piece;
extern Piece parts[MAX_PIECES];
extern int count;
void buildFigure(int level);
void transformPiece(const Piece *p, double animate, double phase);
void drawFigure(bool mask, double animate, double phase, double flight);
void modelBase(void);
void carousel(bool picking);
int pickPart(double x, double y);
bool isWing(void);
void buildStand(void);
void beginMetal(void);
void surface(Finish m);
void feather(double flex, double wash);
void endMetal(void);
void setMetalShader(GLuint program);
void instrument(void);

// 绘画层由 CoreGraphics 生成，文字由 CoreText 栅格化并缓存。
enum { LANDSCAPE, PAPER, BEZEL, BRANCH, LANTERN, FLOOR, PAINT_COUNT };
extern GLuint art[PAINT_COUNT];
void makePaint(int level);
void textAt(const char *s, double x, double y, double size, Color color, double a, int align, int face);
enum { SANS, SONG, NUM, BOLD };
void drawHUD(void);
void quad(double x, double y, double w, double h);
void box(double x, double y, double w, double h, Color c, double a);
void tile(GLuint tex, double x, double y, double w, double h, double a);
void disk(double x, double y, double r, Color c, double a);
void line(double x, double y, double u, double v, double w, Color c, double a);
void ring(double x, double y, double r, double w, Color c, double a);
void spark(double x, double y, double r, Color c, double a);
void bloom(double x, double y, double w, double h, Color c, double a);
void render(void);
void initialize(const char *directory);
void measure(void);
int verify(const char *directory);
#endif
