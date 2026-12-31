#include "shadow.h"
#include <ctype.h>
#include <string.h>
#include <stdlib.h>

Game game;
// 各关的起点、目标角度和场景色板。三个角度依次表示转盘、灯高和双翼。
const Chapter chapters[3] = {
    {"玉兔望月", "月出东山", {-34}, {23},
     0x081e29, 0x56928d, 0x163d48, 0xffcb77, 0x52c8b7, 0xffedbd, 0xc98445},
    {"蝶舞花间", "花开蝶至", {42, -19}, {-21, 13},
     0x211731, 0xba7890, 0x543451, 0xffc997, 0xe6aabe, 0xffead3, 0xc6706c},
    {"鹤归云海", "云开鹤归", {-33, 19, -31}, {29, -12, 22},
     0x081b31, 0x688ca9, 0x193652, 0xffcf82, 0x91d9e7, 0xfff4d8, 0xab936b}
};
const double limits[3] = {85, 42, 55};
static double demoStart[3];
static int visited = -1;
static bool autoTour;

Region2 control(int id)
{
    const int n = game.p.level + 1;
    if (id >= YAW && id <= WING) {
        double span = 795. / n;
        return (Region2){223 + id * span, 780, span - 40, 78};
    }
    if (id >= CHAPTER && id < CHAPTER + 3) return (Region2){442 + (id - CHAPTER) * 180, 23, 175, 56};
    switch (id) {
        case SHUFFLE: return (Region2){318, 25, 107, 48};
        case PLAY: return (Region2){1100, 24, 133, 50};
        case RESET: return (Region2){1254, 24, 51, 50};
        case HELP: return (Region2){1325, 24, 51, 50};
        case HINT: return (Region2){1033, 786, 151, 60};
        case GUIDE: return (Region2){1203, 786, 176, 60};
        case REPLAY: return (Region2){896, 788, 184, 59};
        case NEXT: return (Region2){1101, 788, 276, 59};
        case CLOSE: return (Region2){1051, 174, 62, 55};
        case CONTINUE: return (Region2){596, 626, 248, 54};
        default: return (Region2){0, 0, 0, 0};
    }
}

int hit(double x, double y)
{
    Game *g = &game;
    if (g->help) return inside(control(CONTINUE), x, y) ? CONTINUE : CLOSE;
    if (g->photo) return NONE;
    if (inside(control(SHUFFLE), x, y)) return SHUFFLE;
    for (int k = CHAPTER; k <= HELP; k++)
        if (inside(control(k), x, y)) return k;
    if (g->solved) {
        if (inside(control(NEXT), x, y)) return NEXT;
        if (inside(control(REPLAY), x, y)) return REPLAY;
    } else {
        if (inside(control(HINT), x, y)) return HINT;
        if (inside(control(GUIDE), x, y)) return GUIDE;
        for (int k = 0; k <= g->p.level; k++)
            if (inside(control(k), x, y)) return k;
        if (y > 92 && y < 748 && x >= 0 && x <= 1440) return MOVE;
    }
    return NONE;
}

void startChapter(int level)
{
    Game *g = &game;
    int cleared = g->cleared;
    double t = g->time;
    memset(g, 0, sizeof(*g));
    g->p.level = level;
    g->guide = true;
    g->zoom = 1;
    g->time = t;
    g->cleared = cleared;
    g->hover = g->drag = g->hint = g->traced = NONE;
    g->dirty = true;
    memcpy(g->p.value, CH.start, sizeof CH.start);
    memcpy(g->goal, CH.goal, sizeof g->goal);
    autoTour = false;
    if (visited != level) {
        buildFigure(level);
        makePaint(level);
        visited = level;
    }
    measure();
}

static void manual(void)
{
    game.demo = autoTour = false;
    game.paused = false;
}

static void setAngle(int k, double x)
{
    if (k < 0 || k > game.p.level) return;
    x = clamp(x, -limits[k], limits[k]);
    if (game.p.value[k] != x) {
        game.p.value[k] = x;
        game.dirty = true;
    }
}

// 各轴行程不同，归一化后选择偏差最大的一个轴。
static void hint(void)
{
    Game *g = &game;
    double err = -1;
    for (int k = 0; k <= g->p.level; k++) {
        double d = fabs(diff(k)) / limits[k];
        if (d > err) {
            err = d;
            g->hint = k;
        }
    }
    g->hints++;
    g->guide = true;
    g->hintTime = 5;
}

// 演示使用和手动游戏相同的几何、投影、计分与通关状态机。
static void beginDemo(void)
{
    if (game.solved) startChapter(game.p.level);
    memcpy(demoStart, game.p.value, sizeof demoStart);
    game.demo = autoTour = true;
    game.paused = false;
    game.demoTime = 0;
    game.guide = true;
    game.hintTime = 0;
    game.drag = game.traced = NONE;
}

static void playback(double t)
{
    for (int k = 0; k <= game.p.level; k++) {
        double start = .85 + 1.8 * k;
        double u = ease((t - start) / 1.65);
        setAngle(k, mix(demoStart[k], game.goal[k], u));
        if (t > start && t < start + 1.65) game.selected = k;
    }
}

// 对每个活动轴重新标定零点。初值和解都在行程内，目标动物的轮廓不变。
static void shuffle(void)
{
    Game *g = &game;
    startChapter(g->p.level);
    for (int k = 0; k <= g->p.level; k++) {
        int maxDelta = (int)(limits[k] * .8);
        int delta = maxDelta / 2 + rand() % (maxDelta / 2 + 1);
        int s = rand() % 2 ? 1 : -1;
        g->goal[k] = s * (6 + rand() % ((int)limits[k] / 2));
        g->p.value[k] = g->goal[k] - s * delta;
    }
    g->shuffled = true;
    g->dirty = true;
    measure();
}

void action(int id)
{
    Game *g = &game;
    if (g->help) {
        if (id == CLOSE || id == HELP || id == CONTINUE) g->help = false;
        return;
    }
    if (id == HELP) {
        g->help = true;
        g->drag = g->traced = NONE;
        return;
    }
    if (id == SHUFFLE) {
        shuffle();
        return;
    }
    if (id == PLAY) {
        if (g->demo)
            manual();
        else
            beginDemo();
        return;
    }
    if (id == GUIDE && !g->solved) {
        g->guide = !g->guide;
        g->hintTime = 0;
        return;
    }
    if (id == HINT && !g->solved) {
        manual();
        hint();
        return;
    }
    if (id >= CHAPTER && id < CHAPTER + 3) {
        startChapter(id - CHAPTER);
        return;
    }
    if (id == RESET) startChapter(g->p.level);
    if (id == NEXT && g->solved) startChapter((g->p.level + 1) % 3);
    if (id == REPLAY && g->solved) {
        manual();
        g->winTime = .55;
        g->dirty = true;
    }
}

void update(double dt)
{
    Game *g = &game;
    if (g->help || g->paused) return;
    g->time += dt;
    g->intro += dt;
    g->hintTime = fmax(0, g->hintTime - dt);
    if (g->solved) {
        g->winTime += dt;
        double u = ease(g->winTime / .55);
        for (int k = 0; k <= g->p.level; k++) setAngle(k, mix(g->snap[k], g->goal[k], u));
        if (g->dirty) measure();
        if (autoTour && g->winTime > (g->p.level == 2 ? 8.5 : 4.3)) {
            if (g->p.level < 2) {
                startChapter(g->p.level + 1);
                beginDemo();
            } else
                manual();
        }
        return;
    }
    if (g->demo) {
        g->demoTime += dt;
        playback(g->demoTime);
    }
    if (!g->demo && (g->steps || g->drag != NONE)) g->playTime += dt;
    if (g->dirty) measure();
    if (g->score >= .94 && g->drag == NONE)
        g->alignTime += dt;
    else
        g->alignTime = 0;
    if (g->alignTime >= .32) {
        g->solved = true;
        g->shownByDemo = g->demo;
        g->winTime = 0;
        g->hintTime = 0;
        g->hover = g->traced = NONE;
        memcpy(g->snap, g->p.value, sizeof g->snap);
        if (!g->demo) g->cleared |= 1 << g->p.level;
    }
}

void keyInput(unsigned char key)
{
    Game *g = &game;
    int c = tolower(key);
    if (c == '?' || c == '/' || (key == 27 && g->help)) {
        action(HELP);
        return;
    }
    if (g->help) {
        if (key == 13 || key == ' ') action(CONTINUE);
        return;
    }
    if (c == 'f' || (key == 27 && g->photo)) {
        g->photo = !g->photo;
        g->drag = g->traced = NONE;
        return;
    }
    if (key == 27) {
        manual();
        return;
    }
    if (c >= '1' && c <= '3') {
        action(CHAPTER + c - '1');
        return;
    }
    if (c == 'n') {
        action(SHUFFLE);
        return;
    }
    if (c == 'r') {
        action(RESET);
        return;
    }
    if (c == 'p') {
        action(PLAY);
        return;
    }
    if (c == 'h') {
        action(HINT);
        return;
    }
    if (c == ' ') {
        action(g->solved ? REPLAY : GUIDE);
        return;
    }
    if (c == 13 || c == 10) {
        action(NEXT);
        return;
    }
    if (c == 'v') {
        g->view = g->pitch = 0;
        g->zoom = 1;
        return;
    }
    if (c == '+' || c == '=' || c == '-') {
        g->zoom = clamp(g->zoom + (c == '-' ? -.08 : .08), .72, 1.18);
        return;
    }
    if (c == 't') {
        g->paused = !g->paused;
        return;
    }
    if (g->solved) return;
    int k = NONE, s = 0;
    if (c == 'a' || c == 'd') {
        k = YAW;
        s = c == 'a' ? -1 : 1;
    }
    if (c == 'w' || c == 's') {
        k = LIGHT;
        s = c == 'w' ? 1 : -1;
    }
    if (c == 'q' || c == 'e') {
        k = WING;
        s = c == 'q' ? -1 : 1;
    }
    if (k != NONE && k <= g->p.level) {
        manual();
        g->selected = k;
        g->steps++;
        setAngle(k, g->p.value[k] + s * (isupper(key) ? .2 : 1));
    }
}

bool isWing(void)
{
    if (game.p.level != 2 || game.traced < 0) return false;
    int group = parts[game.traced].group;
    return group == 1 || group == 2;
}

void press(int id, double x, double y)
{
    Game *g = &game;
    if (id == NONE) return;
    if ((id >= YAW && id <= g->p.level) || id == MOVE || id == VIEW) {
        if (id != VIEW) {
            manual();
            g->steps++;
        }
        g->traced = id == MOVE ? pickPart(x, y) : NONE;
        if (id == MOVE && isWing()) id = PINION;
        g->alignTime = 0;
        g->drag = id;
        g->dragX = x;
        g->dragY = y;
        g->fromView = g->view;
        g->fromPitch = g->pitch;
        memcpy(g->from, g->p.value, sizeof g->from);
        motion(x, y);
    } else
        action(id);
}

void motion(double x, double y)
{
    Game *g = &game;
    int id = g->drag;
    double dx = x - g->dragX, dy = y - g->dragY;
    if (id >= YAW && id <= WING) {
        Region2 r = control(id);
        setAngle(id, ((x - r.x) / r.w * 2 - 1) * limits[id]);
        g->selected = id;
    } else if (id == MOVE) {
        setAngle(YAW, g->from[0] + dx * .3);
        setAngle(LIGHT, g->from[1] - dy * .21);
        g->selected = (g->p.level > 0 && fabs(dy) > fabs(dx)) ? LIGHT : YAW;
    } else if (id == PINION) {
        setAngle(WING, g->from[WING] + dx * .27);
        g->selected = WING;
    } else if (id == VIEW) {
        g->view = fmod(g->fromView + dx * .4, 360);
        g->pitch = clamp(g->fromPitch + dy * .28, -52, 49);
    } else {
        g->hover = hit(x, y);
        g->traced = (g->hover == MOVE && !g->demo) ? pickPart(x, y) : NONE;
    }
}

void release(void)
{
    game.drag = game.traced = NONE;
}
