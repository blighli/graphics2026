#include "shadow.h"
#include <CoreGraphics/CoreGraphics.h>
#include <CoreText/CoreText.h>
#include <string.h>
#include <stdlib.h>

GLuint art[PAINT_COUNT];
static CGContextRef ctx;
static CGColorSpaceRef space;
static uint32_t seed;
static double rand01(void)
{
    seed = 1664525u * seed + 1013904223u;
    return (seed >> 8) / 16777216.;
}
static double between(double a, double b)
{
    return mix(a, b, rand01());
}
static void begin(int width, int height, double scale)
{
    if (!space) space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    size_t w = (size_t)ceil(width * scale), h = (size_t)ceil(height * scale);
    ctx = CGBitmapContextCreate(NULL, w, h, 8, w * 4, space, kCGImageAlphaPremultipliedLast);
    if (!ctx) {
        fprintf(stderr, "Cannot create paint surface.\n");
        exit(EXIT_FAILURE);
    }
    CGContextTranslateCTM(ctx, 0, h);
    CGContextScaleCTM(ctx, scale, -scale);
    CGContextSetLineJoin(ctx, kCGLineJoinRound);
    CGContextSetLineCap(ctx, kCGLineCapRound);
}
static void upload(GLuint *id, bool noise)
{
    int w = (int)CGBitmapContextGetWidth(ctx), h = (int)CGBitmapContextGetHeight(ctx);
    unsigned char *p = CGBitmapContextGetData(ctx);
    unsigned char *data = malloc((size_t)w * h * 4);
    if (!data) exit(EXIT_FAILURE);
    for (int r = 0; r < h; r++) memcpy(data + (h - 1 - r) * 4 * w, p + r * 4 * w, w * 4);
    if (noise) {
        for (int i = 0; i < w * h; i++) {
            double change = between(-3.5, 3.5);
            for (int j = 0; j < 3; j++)
                data[i * 4 + j] = (unsigned char)clamp(data[i * 4 + j] + change, 0, 255);
        }
    }
    if (!*id) glGenTextures(1, id);
    glBindTexture(GL_TEXTURE_2D, *id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    free(data);
    CGContextRelease(ctx);
}

typedef struct {
    GLuint id;
    char s[152];
    double size, w, h;
    int face;
} Label;
static Label labels[196];
static int cursor;
static Label *getLabel(const char *text, double size, int face)
{
    for (int j = 0; j < 196; j++) {
        Label *p = &labels[j];
        if (p->id && p->size == size && p->face == face && !strcmp(p->s, text)) return p;
    }
    Label *label = &labels[cursor++ % 196];
    label->size = size;
    label->face = face;
    snprintf(label->s, sizeof label->s, "%s", text);
    CFStringRef fontName = face == SONG   ? CFSTR("Songti SC Bold")
                           : face == NUM  ? CFSTR("Baskerville")
                           : face == BOLD ? CFSTR("PingFangSC-Semibold")
                                          : CFSTR("PingFangSC-Regular");
    CTFontRef font = CTFontCreateWithName(fontName, size, NULL);
    const void *keys[] = {kCTFontAttributeName, kCTForegroundColorFromContextAttributeName};
    const void *values[] = {font, kCFBooleanTrue};
    CFDictionaryRef attrs = CFDictionaryCreate(NULL, keys, values, 2, &kCFTypeDictionaryKeyCallBacks,
                                               &kCFTypeDictionaryValueCallBacks);
    CFStringRef s = CFStringCreateWithCString(NULL, text, kCFStringEncodingUTF8);
    CFAttributedStringRef str = CFAttributedStringCreate(NULL, s, attrs);
    CTLineRef textLine = CTLineCreateWithAttributedString(str);
    double ascent, descent;
    double len = CTLineGetTypographicBounds(textLine, &ascent, &descent, NULL);
    int w = (int)ceil(len + 8), h = (int)ceil(ascent + descent + 8);
    label->w = w;
    label->h = h;
    begin(w, h, 2);
    CGContextSetRGBFillColor(ctx, 1, 1, 1, 1);
    CGContextScaleCTM(ctx, 1, -1);
    CGContextSetTextMatrix(ctx, CGAffineTransformIdentity);
    CGContextSetTextPosition(ctx, 4, -4 - ascent);
    CTLineDraw(textLine, ctx);
    upload(&label->id, false);
    CFRelease(textLine);
    CFRelease(str);
    CFRelease(s);
    CFRelease(attrs);
    CFRelease(font);
    return label;
}

void textAt(const char *s, double x, double y, double size, Color c, double a, int align, int face)
{
    Label *p = getLabel(s, size, face);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, p->id);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glColor4d((c >> 16 & 255) * a / 255., (c >> 8 & 255) * a / 255., (c & 255) * a / 255., a);
    quad(x - p->w * (align + 1) * .5, y - p->h * .5, p->w, p->h);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

static void fill(Color c, double a)
{
    CGContextSetRGBFillColor(ctx, RGB(c), a);
}
static void stroke(Color c, double a, double w)
{
    CGContextSetRGBStrokeColor(ctx, RGB(c), a);
    CGContextSetLineWidth(ctx, w);
}
static void rect(double x, double y, double w, double h, Color c, double a)
{
    fill(c, a);
    CGContextFillRect(ctx, CGRectMake(x, y, w, h));
}
static void oval(double x, double y, double w, double h, Color c, double a)
{
    fill(c, a);
    CGContextFillEllipseInRect(ctx, CGRectMake(x - w, y - h, w * 2, h * 2));
}
static void circle(double x, double y, double r, double w, Color c, double a)
{
    stroke(c, a, w);
    CGContextStrokeEllipseInRect(ctx, CGRectMake(x - r, y - r, r * 2, r * 2));
}
static void start(double x, double y)
{
    CGContextBeginPath(ctx);
    CGContextMoveToPoint(ctx, x, y);
}
static void to(double x, double y)
{
    CGContextAddLineToPoint(ctx, x, y);
}
static void curve(double x, double y, double u, double v)
{
    CGContextAddQuadCurveToPoint(ctx, x, y, u, v);
}
static void pathfill(Color c, double a)
{
    fill(c, a);
    CGContextFillPath(ctx);
}
static void tracePath(Color c, double a, double w)
{
    stroke(c, a, w);
    CGContextStrokePath(ctx);
}
static void draw(double x, double y, double u, double v, double w, Color c, double a)
{
    start(x, y);
    to(u, v);
    tracePath(c, a, w);
}
static void push(double x, double y, double angle, double sx, double sy)
{
    CGContextSaveGState(ctx);
    CGContextTranslateCTM(ctx, x, y);
    CGContextRotateCTM(ctx, angle);
    CGContextScaleCTM(ctx, sx, sy);
}
static void pop(void)
{
    CGContextRestoreGState(ctx);
}
static void fade(double x, double y, double w, double h, Color c, double a)
{
    CGFloat values[] = {RGB(c), a, RGB(c), a * .36, RGB(c), 0};
    CGFloat stops[] = {0, .43, 1};
    CGGradientRef g = CGGradientCreateWithColorComponents(space, values, stops, 3);
    push(x, y, 0, w, h);
    CGContextDrawRadialGradient(ctx, g, CGPointZero, 0, CGPointZero, 1, 0);
    pop();
    CGGradientRelease(g);
}
static void wash(double x, double y, double w, double h, Color c, Color d, double a, double b)
{
    CGFloat values[] = {RGB(c), a, RGB(d), b};
    CGGradientRef g = CGGradientCreateWithColorComponents(space, values, NULL, 2);
    CGContextSaveGState(ctx);
    CGContextClipToRect(ctx, CGRectMake(x, y, w, h));
    CGContextDrawLinearGradient(ctx, g, CGPointMake(0, y), CGPointMake(0, y + h), 0);
    pop();
    CGGradientRelease(g);
}

// 远山的轮廓由多尺度波形和有界随机扰动叠成；水面用短笔触留白。
static void mountain(double x, double y, double w, double h, int phase, Color c, double a)
{
    int count = (int)w / 2;
    double u = phase;
    start(x, y);
    double jag = 0;
    for (int i = 0; i <= count; i++) {
        double t = (double)i / count;
        jag = .83 * jag + between(-.013, .013);
        double r = (.74 + .14 * sin(13 * t + u) + .095 * cos(27 * t + u * .32) +
                    .051 * cos(62 * t - u * 3) + .019 * sin(150 * t + u) + jag) *
                   pow(sin(PI * t), .63);
        to(x + t * w, y - h * r);
    }
    to(x + w, y + 7);
    to(x, y + 7);
    pathfill(c, a);
}

static void pine(double x, double y, double h, Color ink, double alpha)
{
    draw(x, y, x - 1, y - h, h * .035, ink, alpha);
    for (int i = 0; i < 12; i++) {
        double a = (i + 1) / 13., rx = a * h * between(.17, .36);
        start(x - 1, y - h + a * h * .69);
        to(x - rx, y - h + a * h * .94);
        to(x, y - h + a * h * .86);
        to(x + rx * .73, y - h + a * h * .92);
        pathfill(ink, alpha);
    }
}

static void tower(double x, double y, double s, Color ink, Color lamp)
{
    push(x, y, 0, s, s);
    draw(0, -109, 0, -152, 2, ink, 1);
    oval(0, -142, 2, 3, ink, 1);
    for (int j = 0; j < 6; j++) {
        double w = 36 - j * 3;
        push(0, -19 * j, 0, 1, 1);
        rect(-w * .53, -21, w * 1.06, 22, ink, 1);
        for (int k = -2; k <= 2; k++) rect(k * w * .18 - 1.5, -12, 2.8, 6.4, lamp, between(.27, .86));
        start(-w, -20);
        curve(-w * .55, -17, -w * .2, -29);
        to(.2 * w, -29);
        curve(.5 * w, -18, w, -20);
        to(.83 * w, -15);
        to(-.83 * w, -15);
        pathfill(ink, 1);
        draw(-.78 * w, -15, .78 * w, -15, .84, lamp, .63);
        pop();
    }
    pop();
}

static void cloud(double x, double y, double s, Color c, double a)
{
    push(x, y, 0, s, s);
    start(-90, 8);
    curve(-76, 0, -44, 1);
    curve(-43, -13, -25, -12);
    curve(-24, -35, 4, -32);
    CGContextAddCurveToPoint(ctx, 24, -29, 21, -7, 4, -9);
    CGContextAddCurveToPoint(ctx, -8, -14, 2, -23, 8, -17);
    tracePath(c, a, 1.35);
    start(15, -25);
    curve(40, -32, 43, -14);
    curve(73, -16, 74, 0);
    to(116, 5);
    to(-30, 5);
    tracePath(c, a, 1.25);
    draw(-45, 11, 58, 11, 1, c, a);
    pop();
}

static void landscape(void)
{
    begin(1440, 900, 1.4);
    Color dark = blend(CH.sky, 0x030910, .67);
    wash(0, 0, 1440, 530, dark, CH.haze, 1, 1);
    wash(0, 530, 1440, 370, CH.haze, dark, 1, 1);
    fade(801, 426, 680, 294, 0xfad694, .34);
    fade(290, 205, 452, 360, CH.jade, .09);
    for (int i = 0; i < 430; i++) {
        double x = between(0, 1440), y = between(0, 430), r = between(.23, 1.35);
        oval(x, y, r, r, 0xffe5b1, between(.08, .69));
    }
    for (int j = 0; j < 4; j++) {
        double horizon = 481 + j * 25;
        Color stone = blend(CH.haze, CH.ridge, .33 + j * .17);
        mountain(-346 + j * 8, horizon, 1185 - j * 74, 345 - j * 39, 47 + j, stone, .91);
        mountain(562 + j * 25, horizon, 1100, 344 - j * 34, 22 + j * 4, stone, .88);
        rect(0, horizon, 1440, 665 - horizon, stone, .91);
        for (int m = 0; m < 18; m++) {
            double w = between(140, 520);
            fade(between(-100, 1480), horizon - between(8, 67), w, between(12, 66), CH.haze, .18);
        }
    }
    for (int i = 0; i < 50; i++) {
        double x = between(-110, 1300), y = between(281, 521);
        draw(x, y, x + between(40, 240), y, .6, CH.haze, .27);
    }
    Color ink = blend(CH.ridge, 0x051623, .68);
    mountain(482, 561, 385, 80, 14, ink, .96);
    tower(694, 491, .63, ink, 0xffcf79);
    for (int i = 0; i < 50; i++) {
        double x = between(528, 776);
        pine(x, 547 - 37 * sin((x - 528) / 248 * PI), between(12, 36), ink, 1);
    }
    for (int i = 0; i < 118; i++) {
        double x = between(250, 1200), y = between(532, 561);
        oval(x, y, between(.5, 1.9), 1, 0xffd998, between(.19, .89));
    }
    wash(0, 562, 1440, 149, blend(CH.haze, CH.ridge, .54), dark, 1, 1);
    for (int i = 0; i < 750; i++) {
        double x = between(0, 1440), y = between(562, 669);
        draw(x, y, x + between(1, 46), y, between(.3, 2), CH.haze, between(.08, .3));
    }
    for (int j = 0; j < 38; j++) {
        double y = between(562, 651), x = between(666, 717);
        draw(x, y, x + between(4, 29), y, .95, CH.glow, between(.12, .52));
    }
    for (int i = 0; i < 60; i++) {
        double x = between(-52, 157);
        pine(x, between(585, 686), between(51, 170), dark, .91);
        pine(1440 - x, between(585, 686), between(47, 205), dark, .96);
    }
    for (int j = 0; j < 6; j++)
        cloud(144 + j * 242, between(130, 260), between(.43, 1.18), CH.glow, .18);
    wash(0, 0, 1440, 254, dark, dark, .78, 0);
    fade(CX, CY, 410, 380, dark, .98);
    fade(CX, CY + 40, 313, 276, dark, .82);
    fade(0, 400, 155, 646, dark, .75);
    fade(1440, 400, 143, 728, dark, .74);
    wash(0, 585, 1440, 315, dark, dark, 0, .84);
    upload(&art[LANDSCAPE], true);
}

static void blossom(double x, double y, double scale, double ang, Color petal, Color centre)
{
    push(x, y, ang, scale, scale);
    for (int j = 0; j < 5; j++) {
        CGContextRotateCTM(ctx, 2 * PI / 5);
        oval(0, -4.6, 3.6, 4.9, petal, .94);
        oval(0, -5.2, 1.5, 3.5, blend(petal, 0xffeed7, .65), .5);
    }
    for (int j = 0; j < 7; j++) {
        CGContextRotateCTM(ctx, 2 * PI / 7);
        draw(0, 0, 0, -3.9, .48, centre, 1);
        oval(0, -3.9, .82, .82, centre, 1);
    }
    oval(0, 0, 2.2, 2.2, centre, 1);
    pop();
}
static void twig(double x, double y, double a, double len, double width, int depth, Color wood,
                 Color petal)
{
    double b = a + between(-.54, .54), xx = x + cos(a) * len, yy = y + sin(a) * len;
    double mx = (x + xx) * .5 + len * .13 * cos(b + 1.57),
           my = (y + yy) * .5 + len * .13 * sin(b + 1.57);
    start(x, y);
    curve(mx, my, xx, yy);
    tracePath(wood, .95, width);
    start(x, y - 1);
    curve(mx, my - width * .34, xx, yy - 1);
    tracePath(0xe5a967, .34, width * .16);
    if (depth < 3) {
        for (int j = 0; j < (depth == 0 ? 3 : 2); j++) {
            double u = rand01(), px = mix(x, xx, u) + between(-9, 9),
                   py = mix(y, yy, u) + between(-10, 10);
            Color c = blend(petal, 0xffedc9, between(0, .55));
            if (rand01() > .52)
                blossom(px, py, between(.42, 1.15), b, c, 0xffdc89);
            else {
                push(px, py, b, 1, 1);
                oval(0, 0, between(2, 5), between(1.5, 3), c, .9);
                pop();
            }
        }
    }
    if (depth == 0) return;
    twig(xx, yy, b - .36, len * .76, width * .65, depth - 1, wood, petal);
    twig(xx, yy, b + .61, len * .68, width * .54, depth - 1, wood, petal);
}
static void branches(void)
{
    begin(485, 370, 1.7);
    Color c = game.p.level == 0 ? 0xe88c48 : game.p.level == 1 ? 0xe8798a : 0xb4d9d2;
    Color wood = blend(0x190f12, CH.sky, .48);
    twig(-34, 258, -1.04, 98, 18, 5, wood, c);
    twig(-32, 161, -.4, 111, 14, 5, wood, c);
    twig(0, 83, .13, 84, 11, 4, wood, c);
    upload(&art[BRANCH], false);
}

static void paper(void)
{
    begin(560, 560, 2);
    Color gold = CH.silk, umber = CH.shade;
    rect(0, 0, 560, 560, blend(gold, umber, .48), 1);
    fade(260, 244, 324, 323, 0xfffcdf, 1);
    fade(308, 269, 244, 247, 0xfff9cf, .69);
    for (int i = 0; i < 3; i++) {
        Color c = blend(umber, 0x693923, i * .18);
        mountain(-229 + 21 * i, 449 + i * 25, 596, 111 + i * 12, i + 14, c, .22 + i * .07);
        mountain(251 + 24 * i, 439 + i * 31, 563, 165 + i * 10, i + 7, c, .21 + i * .06);
        wash(0, 433 + i * 28, 560, 26, CH.silk, CH.silk, 0, .62);
    }
    for (int j = 0; j < 127; j++) {
        double x = between(70, 457), y = between(436, 558);
        draw(x, y, x + between(8, 91), y, .8, rand01() > .6 ? 0xfff5ce : umber, between(.13, .43));
    }
    for (int k = 0; k < 3; k++) cloud(77 + k * 221, between(87, 158), between(.57, .81), umber, .36);
    for (int k = 0; k < 4; k++) {
        push(364 + k * 24, 85 + sin(k * 4) * 10, .08, .78 - k * .08, .78 - k * .08);
        start(-12, -4);
        curve(-5, -4, 0, 2);
        curve(4, -6, 11, -4);
        curve(6, -3, 0, 5);
        curve(-7, -1, -12, -4);
        pathfill(0x864422, .74);
        pop();
    }
    if (game.p.level == 1) {
        push(-33, 415, -.48, 1.05, .82);
        twig(0, 74, 0, 64, 6, 4, 0x8d4b4c, 0xe57e82);
        pop();
        push(566, 524, -1.2, 1, .8);
        twig(0, -12, 0, 70, 6, 4, 0x8d4b4c, 0xe57e82);
        pop();
    } else {
        for (int i = 0; i < 35; i++) {
            pine(between(394, 555), between(490, 532), between(14, 74), 0x975435, .35);
            pine(between(15, 158), between(432, 496), between(14, 71), 0x88472e, .35);
        }
        if (game.p.level == 0)
            tower(102, 437, .56, 0x995130, 0xffdc91);
        else
            tower(439, 466, .48, 0x965b3d, 0xffdc91);
    }
    for (int i = 0; i < 3200; i++) {
        double x = between(0, 560), y = between(0, 560);
        draw(x, y, x + between(-9, 12), y + between(-3, 4), between(.3, .79), umber, between(.035, .22));
    }
    upload(&art[PAPER], true);
}

static void bezel(void)
{
    begin(642, 642, 1.85);
    push(321, 321, 0, 1, 1);
    Color light = 0xffdb91, mid = 0xba8245, dark = 0x392117;
    circle(0, 0, 282, 31, dark, 1);
    circle(0, 0, 284, 25, 0x955734, 1);
    circle(0, 0, 284, 21, blend(CH.ridge, 0x091a22, .6), 1);
    circle(0, 0, 304, 1.65, mid, 1);
    circle(0, 0, 300, 1, light, .91);
    circle(0, 0, 295, 3.2, mid, 1);
    circle(0, 0, 294, 1, light, 1);
    circle(0, 0, 274, 5.8, 0x854623, 1);
    circle(0, 0, 272, 1.6, light, 1);
    circle(0, 0, 269, 2.8, dark, 1);
    circle(0, 0, 267, 1.5, 0xe7ac61, 1);
    circle(0, 0, 262, .9, 0xab6739, .76);
    for (int i = 0; i < 180; i++) {
        push(0, 0, i * PI / 90, 1, 1);
        draw(0, -296, 0, -(i % 5 ? 299 : 304), i % 5 ? .94 : 1.8, light, .95);
        if (i % 5 == 0) {
            start(-23, -277);
            curve(-8, -277, 0, -291);
            curve(8, -277, 23, -277);
            tracePath(mid, .97, 1.3);
            start(-21, -291);
            curve(-9, -291, 0, -277);
            curve(9, -291, 21, -291);
            tracePath(light, .9, 1);
            oval(0, -284, 2.55, 2.8, light, .9);
        }
        pop();
    }
    for (int j = 0; j < 8; j++) {
        push(0, 0, j * PI / 4, 1, 1);
        start(0, -312);
        to(16, -288);
        to(0, -266);
        to(-16, -288);
        to(0, -312);
        pathfill(0xbd8043, 1);
        start(0, -308);
        to(12, -288);
        to(0, -270);
        to(-12, -288);
        pathfill(0x173943, 1);
        blossom(0, -288, .97, PI / 2, 0xf3b860, 0xbc4b2a);
        if (j % 2 == 0) {
            for (int k = -1; k <= 1; k += 2) {
                push(0, -288, 0, k, 1);
                start(5, -12);
                curve(28, -28, 55, -13);
                curve(20, -18, 11, 3);
                tracePath(light, 1, 2);
                oval(34, -17, 3, 3, mid, 1);
                pop();
            }
        }
        pop();
    }
    pop();
    upload(&art[BEZEL], false);
}

static void lantern(void)
{
    begin(110, 275, 2);
    draw(55, 0, 55, 71, 1.6, 0xc29454, 1);
    for (int k = 0; k < 3; k++)
        oval(55, 35 + 12 * k, 4, k == 1 ? 7 : 4, k == 1 ? 0x9a4927 : 0xf7c977, 1);
    oval(55, 124, 42, 52, 0xac3722, 1);
    fade(55, 124, 46, 56, 0xffab47, 1);
    fade(55, 124, 32, 44, 0xffeb9b, .8);
    for (int i = -4; i <= 4; i++) {
        start(55 + 4 * i, 76);
        curve(55 + i * 15, 124, 55 + 4 * i, 170);
        tracePath(0x5e2118, .75, 1.52);
    }
    for (int i = -1; i <= 1; i += 2) {
        double y = 124 + i * 44;
        rect(34, y - 5, 42, 10, 0x42211b, 1);
        rect(34, y - 5, 42, 2, 0xc38a46, 1);
        rect(37, y - 10, 36, 3, 0xfad582, .87);
    }
    blossom(55, 124, 1.6, 0, 0x9e371d, 0xffe498);
    draw(55, 173, 55, 208, 3, 0xe6973f, 1);
    oval(55, 186, 6, 9, 0xc84121, 1);
    oval(55, 199, 6, 5, 0xfaae4a, 1);
    for (int j = -5; j <= 5; j++)
        draw(55 + j * .6, 204, 55 + j * 1.19, 252 + between(-4, 4), 1.65, j % 2 ? 0xb4401d : 0xf17733,
             .97);
    upload(&art[LANTERN], false);
}

static void floorPaint(void)
{
    begin(1440, 285, 1.45);
    Color near = blend(CH.sky, 0x060d12, .72), top = blend(CH.ridge, 0x7e4b37, .36);
    wash(0, 0, 1440, 285, top, near, 1, 1);
    for (int i = 0; i < 1750; i++) {
        double x = between(-90, 1440), y = between(0, 285), l = between(14, 150);
        draw(x, y, x + l, y + between(-.7, .7), between(.29, 1.2), rand01() > .55 ? 0xfabb71 : 0x140e0b,
             between(.02, .11));
    }
    for (int i = -7; i <= 7; i++) draw(720 + i * 119, 0, 720 + i * 188, 285, 1.5, 0x07080a, .54);
    for (int i = 0; i < 5; i++) {
        double y = i * i * 13;
        draw(0, y, 1440, y, 1.2, 0x07080a, .84);
        draw(0, y + 2, 1440, y + 2, .86, 0xf1b76a, .32);
    }
    wash(0, 57, 1440, 228, near, near, .05, .95);
    fade(1030, 17, 423, 130, 0xf8ab57, .43);
    fade(358, 19, 373, 111, 0xd99755, .26);
    upload(&art[FLOOR], true);
}

void makePaint(int level)
{
    seed = 360 + level * 17;
    landscape();
    paper();
    bezel();
    branches();
    floorPaint();
    if (!art[LANTERN]) lantern();
}
