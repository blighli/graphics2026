#include "shadow.h"
#include <string.h>

static const Color rich = 0xe6b36b, bright = 0xffe4ae, ivory = 0xfff2d2, soft = 0xc0cecc;
static const char *axisName[3] = {"转盘", "灯高", "双翼"};
static const char *keys[3] = {"A   D", "S   W", "Q   E"};

static void gradient(double y, double h, Color c, double top, double bottom)
{
    glBegin(GL_QUADS);
    color(c, top);
    glVertex2d(0, y);
    glVertex2d(1440, y);
    color(c, bottom);
    glVertex2d(1440, y + h);
    glVertex2d(0, y + h);
    glEnd();
}
static void diamond(double x, double y, double r, Color c, double a)
{
    color(c, a);
    glBegin(GL_QUADS);
    glVertex2d(x, y - r);
    glVertex2d(x + r, y);
    glVertex2d(x, y + r);
    glVertex2d(x - r, y);
    glEnd();
}

static void panel(Region2 b, double cut, Color c, double alpha, Color border, double opacity)
{
    double x = b.x, y = b.y, w = b.w, h = b.h, r = cut;
    Pt p[] = {{x + r, y},     {x + w - r, y}, {x + w, y + r}, {x + w, y + h - r}, {x + w - r, y + h},
              {x + r, y + h}, {x, y + h - r}, {x, y + r},     {x + r, y}};
    color(c, alpha);
    glBegin(GL_POLYGON);
    for (int i = 0; i < 8; i++) glVertex2d(p[i].x, p[i].y);
    glEnd();
    if (opacity > 0)
        for (int i = 0; i < 8; i++) line(p[i].x, p[i].y, p[i + 1].x, p[i + 1].y, 1.3, border, opacity);
}

static void drawSeal(double x, double y, double s, const char *label, double a)
{
    panel((Region2){x - s * .5, y - s * .5, s, s}, 4, 0xb03621, a, 0xf07b4a, .93 * a);
    panel((Region2){x - s * .5 + 3, y - s * .5 + 3, s - 6, s - 6}, 2, 0, 0, 0xffd899, .83 * a);
    textAt(label, x, y, s * .69, ivory, a, 0, SONG);
}
static void chevron(double x, double y, int dir, Color c)
{
    line(x - dir * 4, y - 6, x + dir * 2, y, 1.9, c, 1);
    line(x + dir * 2, y, x - dir * 4, y + 6, 1.9, c, 1);
}
static void button(int id, const char *label, bool primary)
{
    Region2 b = control(id);
    bool lit = game.hover == id;
    Color bg = primary ? (lit ? 0xffe4a0 : 0xeabc76) : (lit ? blend(CH.ridge, rich, .22) : 0x0f2329);
    panel(b, 9, bg, .98, primary ? 0xffe7b3 : rich, lit ? .98 : .63);
    double x = b.x + b.w * .5, y = b.y + b.h * .5;
    textAt(label, x, y, 21, primary ? 0x211e1c : ivory, 1, 0, primary ? BOLD : SANS);
    if (primary) chevron(b.x + b.w - 21, y, 1, 0x34271b);
}

static void topBar(void)
{
    Color ink = blend(0x040d15, CH.sky, .38);
    gradient(0, 98, ink, 1, .86);
    gradient(98, 20, ink, .86, 0);
    line(55, 91, 1385, 91, 1, rich, .38);
    drawSeal(77, 48, 41, "影", 1);
    textAt("借 影 成 形", 116, 48, 35, bright, 1, -1, SONG);
    for (int i = 0; i < 3; i++) {
        int id = i + CHAPTER;
        Region2 b = control(id);
        bool active = game.p.level == i, lit = game.hover == id;
        Color c = active ? bright : lit ? ivory : soft;
        double x = b.x + b.w / 2, y = b.y + b.h / 2;
        if (i > 0) diamond(b.x - 3, y, 3.2, rich, .73);
        if (active || lit) bloom(x, y, 97, 43, CH.glow, active ? .14 : .08);
        if (active) {
            line(x - 71, 90, x - 9, 90, 2.3, rich, 1);
            line(x + 9, 90, x + 71, 90, 2.3, rich, 1);
            diamond(x, 90, 5.8, bright, 1);
        }
        if (game.cleared & (1 << i)) {
            disk(x - 53, y, 11, CH.jade, .95);
            line(x - 59, y, x - 55, y + 5, 2.2, 0x07121c, 1);
            line(x - 55, y + 5, x - 47, y - 4, 2.2, 0x07121c, 1);
        } else
            textAt((const char *[]){"01", "02", "03"}[i], x - 53, y, 22, active ? rich : c, 1, 0, NUM);
        textAt(chapters[i].name, x + 18, y - 1, 23, c, 1, 0, active ? BOLD : SANS);
    }
    Region2 q = control(SHUFFLE);
    if (game.hover == SHUFFLE) panel(q, 6, CH.ridge, .81, rich, .67);
    textAt("变阵  N", q.x + q.w * .5, 49, 18, game.shuffled ? bright : soft, 1, 0, SANS);
    Region2 b = control(PLAY);
    double x = b.x + 21, y = b.y + 25;
    if (game.hover == PLAY || game.demo) panel(b, 7, CH.ridge, .69, rich, .48);
    if (game.demo)
        box(x - 6, y - 6, 12, 12, bright, 1);
    else {
        color(rich, 1);
        glBegin(GL_TRIANGLES);
        glVertex2d(x - 5, y - 8);
        glVertex2d(x + 7, y);
        glVertex2d(x - 5, y + 8);
        glEnd();
    }
    textAt(game.demo ? "停止演示" : "自动演示", x + 60, y, 19, ivory, 1, 0, SANS);
    for (int i = RESET; i <= HELP; i++) {
        b = control(i);
        x = b.x + 25;
        if (game.hover == i) disk(x, y, 22, CH.jade, .21);
        if (i == HELP) {
            ring(x, y, 14, 1.9, bright, 1);
            textAt("?", x, y - 1, 23, bright, 1, 0, BOLD);
        } else {
            for (int j = 0; j < 34; j++) {
                double a = j * .158 - 2.28;
                line(x + 12 * cos(a), y + 12 * sin(a), x + 12 * cos(a + .158), y + 12 * sin(a + .158),
                     2.3, bright, 1);
            }
            line(x - 9, y - 16, x - 9, y - 8, 2.1, bright, 1);
            line(x - 9, y - 8, x - 2, y - 7, 2.1, bright, 1);
        }
    }
}

static void slider(int k)
{
    Region2 b = control(k);
    double x = b.x, y = b.y, w = b.w;
    bool usingIt = game.drag == k || game.hover == k || game.selected == k;
    Color c = usingIt ? bright : ivory;
    char degrees[36];
    snprintf(degrees, sizeof degrees, "%+.1f°", game.p.value[k]);
    textAt(axisName[k], x - 3, y + 14, 21, c, 1, -1, BOLD);
    textAt(keys[k], x + 55, y + 15, 15, soft, .95, -1, SANS);
    textAt(degrees, x + w + 3, y + 14, 19, bright, 1, 1, SANS);
    double q = game.p.value[k] / limits[k], v = x + w * (.5 + .5 * q);
    y += 57;
    int n = (int)round(w / 33) * 2;
    for (int j = 0; j <= n; j++) {
        double u = x + w * j / n;
        line(u, y - 4, u, y + (j == n / 2 ? 12 : j % 2 ? 3 : 6), 1.2, rich, j == n / 2 ? .94 : .46);
    }
    line(x, y, x + w, y, 2.2, 0x625448, 1);
    line(x, y, v, y, 2.7, rich, 1);
    diamond(x, y, 3.3, rich, 1);
    diamond(x + w, y, 3.3, rich, 1);
    if (game.hintTime > 0 && game.hint == k) {
        double g = x + w * (.5 + .5 * game.goal[k] / limits[k]);
        double d = sin(game.time * 5) * 2;
        bloom(g, y, 32, 40, CH.jade, .45);
        diamond(g, y - 15 + d, 6, CH.jade, 1);
        diamond(g, y + 15 - d, 6, CH.jade, 1);
    }
    bloom(v, y, 31, 29, CH.glow, usingIt ? .39 : .18);
    disk(v, y, 12, 0x372519, 1);
    ring(v, y, 11.5, 2.1, bright, 1);
    diamond(v, y, 7.2, usingIt ? CH.jade : rich, 1);
}

static void prompt(void)
{
    Game *g = &game;
    const char *info;
    char buf[144];
    if (g->help) return;
    if (g->paused)
        info = "动画已暂停    ·    按 T 继续";
    else if (g->demo)
        info = g->solved ? "自动演示    ·    按 P 停止" : "演示中    ·    按 P 停止，随时拖动接管";
    else if (g->hover == SHUFFLE)
        info = "重新设置起始角与目标角，挑战同一个剪影";
    else if (g->hover == RESET)
        info = "重新布置本关    ·    R";
    else if (g->hover == HELP)
        info = "查看操作说明    ·    ?";
    else if (g->solved)
        info = g->p.level == 2 ? "按空格重看仙鹤飞出灯幕" : "按空格重播    ·    按回车进入下一关";
    else if (g->score >= .94)
        info = g->drag == NONE ? "已对齐    ·    稍作停留" : "已对齐    ·    松开鼠标，稍作停留";
    else if (g->hintTime > 0) {
        int k = g->hint;
        if (fabs(diff(k)) < .45)
            snprintf(buf, sizeof buf, "%s已到位    ·    按 H 查看下一步", axisName[k]);
        else
            snprintf(buf, sizeof buf, "将%s滑块向%s移动，靠近发光的菱形", axisName[k],
                     diff(k) > 0 ? "左" : "右");
        info = buf;
    } else if (g->drag == VIEW)
        info = "观察视角    ·    按 V 返回正面，投影保持不变";
    else if (isWing())
        info = "这片飞羽已在灯幕上标红    ·    左右拖动它来开合双翼";
    else if (g->traced >= 0)
        info = "红色是这片金属的投影    ·    拖动观察它的变化";
    else
        info = (const char *[]){"左右拖动转盘，让影子与金线重合",
                                "左右转动，上下调节灯高，让蝶翼与金线重合",
                                "转动并调整灯高，再用双翼滑块让飞羽对齐"}[g->p.level];
    textAt(info, 720, 731, 18, ivory, 1, 0, SANS);
}

static void bottomBar(void)
{
    gradient(694, 56, 0x051116, 0, .93);
    box(0, 750, 1440, 150, 0x041017, .91);
    gradient(750, 150, CH.ridge, .32, .05);
    line(58, 754, 1382, 754, 1.2, rich, .51);
    diamond(50, 754, 4, rich, .89);
    diamond(1390, 754, 4, rich, .89);
    prompt();
    Game *g = &game;
    if (!g->solved) {
        char pct[22];
        double percent = round(g->score * 1000) * .1;
        if (g->score < .94) percent = fmin(93.9, percent);
        snprintf(pct, sizeof pct, "%.1f%%", percent);
        textAt("轮廓重合度", 62, 793, 18, soft, 1, -1, SANS);
        textAt(pct, 59, 835, 39, g->score >= .94 ? CH.jade : bright, 1, -1, NUM);
        line(183, 784, 183, 858, 1, rich, .47);
        for (int i = 0; i <= g->p.level; i++) slider(i);
        button(HINT, "提示   H", false);
        button(GUIDE, g->guide ? "隐藏金线" : "显示金线", false);
    } else {
        drawSeal(92, 820, 57, "合", 1);
        textAt(CH.verse, 139, 818, 35, bright, 1, -1, SONG);
        char stats[150];
        if (g->shownByDemo)
            snprintf(stats, sizeof stats, "演示完成     ·     按 R 亲手试一试");
        else
            snprintf(stats, sizeof stats, "重合度 %d%%     ·     用时 %.1f 秒     ·     提示 %d 次",
                     (int)round(g->score * 100), g->playTime, g->hints);
        textAt(stats, 326, 819, 20, ivory, 1, -1, SANS);
        button(REPLAY, "重播动画", false);
        button(NEXT, g->p.level < 2 ? "进入下一关" : "回到第一关", true);
    }
}

static void helpWindow(void)
{
    box(0, 0, 1440, 900, 0x010609, .74);
    panel((Region2){316, 171, 808, 545}, 20, 0x0b2028, 1, rich, .93);
    panel((Region2){326, 181, 788, 525}, 16, 0, 0, rich, .32);
    drawSeal(391, 229, 44, "引", 1);
    textAt("光影机关", 431, 227, 33, bright, 1, -1, SONG);
    line(369, 265, 1071, 265, 1, rich, .57);
    textAt("悬停可查看单片投影。重合度达到 94% 后松开鼠标，稍作停留。", 368, 304, 22, ivory, 1, -1,
           SANS);
    const char *rows[5][2] = {{"左键拖动", "左右转动，上下调灯。第三关拖动飞羽可展翼"},
                              {"A / D　S / W　Q / E", "依次微调转盘、灯高和双翼，按住 Shift 更精细"},
                              {"右键或 Shift 拖动", "环绕装置观察。+ / − 缩放，V 恢复视角"},
                              {"H　空格　R　N", "提示、切换金线或重播、复位、随机布置本关"},
                              {"1 / 2 / 3　P　F　T", "切换关卡、自动演示、隐藏界面、暂停或继续"}};
    for (int i = 0; i < 5; i++) {
        double y = 361 + i * 49;
        textAt(rows[i][0], 367, y, 19, rich, 1, -1, BOLD);
        textAt(rows[i][1], 586, y, 20, ivory, 1, -1, SANS);
    }
    line(1073, 201, 1091, 219, 2, bright, 1);
    line(1073, 219, 1091, 201, 2, bright, 1);
    button(CONTINUE, "返回灯幕", true);
}
void drawHUD(void)
{
    topBar();
    bottomBar();
    if (game.help) helpWindow();
}
