#include "shadow.h"
#include <stdlib.h>
#include <string.h>

// 裁片使用自身的平面坐标和深度。M/L/Q/C/Z 分别为起笔、直线、二次和三次曲线、闭合。
// 同一裁片内的多个轮廓按奇偶规则镂空，左右翅共用镜像路径。
Piece parts[MAX_PIECES];
int count;
static GLUtesselator *tess;
static GLdouble path[4096][3], extra[512][3];
static int starts[48], n, loops, added;
static double mirror;
static const char *input;

static void badPath(void)
{
    fprintf(stderr, "Invalid outline on piece %d\n", count);
    exit(EXIT_FAILURE);
}

static double number(void)
{
    char *end;
    while (*input == ' ' || *input == ',') ++input;
    double x = strtod(input, &end);
    if (end == input) badPath();
    input = end;
    return x;
}

static Pt point(void)
{
    double x = number();
    return (Pt){x * mirror, number()};
}

static void add(Pt p)
{
    if (!loops || n >= 4096) badPath();
    if (n > starts[loops - 1] && hypot(path[n - 1][0] - p.x, path[n - 1][1] - p.y) < .08) return;
    path[n][0] = p.x;
    path[n][1] = p.y;
    n++;
}

static void flatten(const char *s)
{
    n = loops = 0;
    input = s;
    Pt p = {0};
    while (*input) {
        const char c = *input++;
        if (c == ' ' || c == '\n') continue;
        if (c == 'M') {
            if (loops >= 47) badPath();
            starts[loops++] = n;
            p = point();
            add(p);
        } else if (c == 'L') {
            p = point();
            add(p);
        } else if (c == 'C' || c == 'Q') {
            Pt a = point(), b = point(), q = c == 'Q' ? b : point();
            double length =
                hypot(a.x - p.x, a.y - p.y) + hypot(b.x - a.x, b.y - a.y) + hypot(q.x - b.x, q.y - b.y);
            int steps = (int)clamp(ceil(length / 5.), 6, 42);
            for (int i = 1; i <= steps; i++) {
                double t = (double)i / steps, u = 1 - t;
                double w0 = u * u, w1 = 2 * t * u, w2 = t * t, w3 = 0;
                if (c == 'C') {
                    w0 *= u;
                    w1 = 3 * t * u * u;
                    w2 = 3 * t * t * u;
                    w3 = t * t * t;
                }
                add((Pt){p.x * w0 + a.x * w1 + b.x * w2 + q.x * w3,
                         p.y * w0 + a.y * w1 + b.y * w2 + q.y * w3});
            }
            p = q;
        } else if (c == 'Z') {
            if (!loops) badPath();
            int f = starts[loops - 1];
            if (hypot(path[f][0] - path[n - 1][0], path[f][1] - path[n - 1][1]) < .1) n--;
            if (n - f < 3) badPath();
        } else
            badPath();
    }
    if (!loops || n - starts[loops - 1] < 3) badPath();
    starts[loops] = n;
}

static void combine(GLdouble v[3], void *data[4], GLfloat weight[4], void **out)
{
    (void)data;
    (void)weight;
    if (added >= 512) badPath();
    *out = memcpy(extra[added++], v, 3 * sizeof(double));
}
static void tessError(GLenum err)
{
    fprintf(stderr, "GLU: %s\n", gluErrorString(err));
    badPath();
}

static void face(double z)
{
    added = 0;
    glNormal3d(0, 0, z > 0 ? 1 : -1);
    gluTessBeginPolygon(tess, NULL);
    for (int c = 0; c < loops; c++) {
        gluTessBeginContour(tess);
        for (int j = starts[c]; j < starts[c + 1]; j++) {
            path[j][2] = z;
            gluTessVertex(tess, path[j], path[j]);
        }
        gluTessEndContour(tess);
    }
    gluTessEndPolygon(tess);
}

// 厚度由侧壁连接两片封盖。沿轮廓切线扫掠小半圆形成实体包金边。
static void edging(double depth)
{
    for (int k = 0; k < loops; k++) {
        int s = starts[k], e = starts[k + 1];
        double area = 0;
        for (int i = s; i < e; i++) {
            const double *a = path[i], *b = path[i + 1 < e ? i + 1 : s];
            area += a[0] * b[1] - b[0] * a[1];
        }
        double sign = (area < 0 ? -1 : 1) * (k == 0 ? 1 : -1);
        glBegin(GL_QUAD_STRIP);
        for (int j = s; j <= e; j++) {
            int i = j == e ? s : j;
            const double *p = path[i], *a = path[i == s ? e - 1 : i - 1],
                         *b = path[i == e - 1 ? s : i + 1];
            glNormal3d(sign * (b[1] - a[1]), sign * (a[0] - b[0]), 0);
            glVertex3d(p[0], p[1], depth);
            glVertex3d(p[0], p[1], -depth);
        }
        glEnd();
        for (int side = -1; side <= 1; side += 2) {
            double r = k == 0 ? 1.7 : .9;
            for (int m = 0; m < 4; m++) {
                glBegin(GL_QUAD_STRIP);
                for (int j = s; j <= e; j++) {
                    int i = j == e ? s : j;
                    const double *p = path[i], *a = path[i == s ? e - 1 : i - 1],
                                 *b = path[i == e - 1 ? s : i + 1];
                    double h = atan2(a[0] - b[0], b[1] - a[1]);
                    for (int f = m; f <= m + 1; f++) {
                        double t = PI * f / 4, dx = cos(h) * cos(t), dy = sin(h) * cos(t),
                               dz = side * sin(t);
                        glNormal3d(dx, dy, dz);
                        glVertex3d(p[0] + r * dx, p[1] + r * dy, side * depth + r * dz);
                    }
                }
                glEnd();
            }
        }
    }
}

static void piece(int side, int group, double z, double depth, Finish finish, const char *s)
{
    if (count >= MAX_PIECES) badPath();
    mirror = side == 0 ? 1 : side;
    flatten(s);
    Piece *p = &parts[count++];
    // 用最外层轮廓的最高点作为吊线末端。
    double top = 1e6;
    for (int i = 0; i < starts[1]; i++) {
        if (path[i][1] < top) {
            top = path[i][1];
            p->hookX = path[i][0];
        }
    }
    p->hookY = top;
    p->z = z;
    p->side = side;
    p->group = group;
    p->finish = finish;
    p->body = glGenLists(2);
    p->trim = p->body + 1;
    glNewList(p->body, GL_COMPILE);
    face(depth);
    face(-depth);
    glEndList();
    glNewList(p->trim, GL_COMPILE);
    edging(depth);
    glEndList();
}

static void rabbit(void)
{
    piece(0, 1, 74, 4, JADE,
          "M 14 -85 C -37 -108 -90 -148 -92 -190 C -43 -190 3 -145 27 -104 Z "
          "M -75 -178 C -44 -168 -20 -142 -9 -124 Q -52 -143 -75 -178 Z");
    piece(0, 1, -70, 6, IVORY,
          "M 18 -98 C -1 -136 -12 -189 6 -215 C 43 -197 53 -142 42 -102 Z "
          "M 10 -201 Q 35 -175 29 -130 Q 9 -161 10 -201 Z");
    piece(0, 2, 19, 7, CINNABAR,
          "M 2 -49 C -10 -80 3 -108 32 -115 C 60 -124 76 -111 88 -101 "
          "Q 102 -98 115 -88 Q 127 -84 119 -76 L 115 -68 "
          "C 113 -49 94 -43 71 -40 L 39 -22 Z "
          "M 65 -88 C 72 -96 82 -92 83 -85 C 78 -78 66 -79 65 -88 Z");
    piece(0, 0, -110, 6, BRASS,
          "M 8 -68 Q 40 -48 76 -49 C 60 -17 90 -4 80 36 Q 77 52 55 75 L 11 50 L -20 -5 Z");
    piece(0, 0, 104, 6, JADE,
          "M 12 -51 C -1 -14 -63 -14 -91 36 C -107 68 -91 122 -56 134 "
          "Q 1 154 46 124 C 87 96 67 34 36 9 L 50 -25 Z");
    piece(0, 3, -50, 5, IVORY,
          "M 79 44 Q 98 44 115 21 Q 132 3 138 11 C 149 31 118 67 80 68 Q 55 66 50 61 L 57 28 Z");
    piece(0, 0, 40, 7, LAPIS,
          "M -117 89 C -111 30 -43 8 -6 45 C 17 68 11 103 -5 123 Q 19 119 51 141 "
          "Q 65 160 43 161 L -58 161 C -88 158 -126 135 -117 89 Z");
    piece(0, 0, -128, 5, CINNABAR,
          "M -61 145 Q -16 125 37 135 C 80 130 100 166 73 168 L -35 168 Q -63 165 -61 145 Z");
    piece(0, 0, 138, 5, IVORY,
          "M -111 95 C -142 77 -175 111 -155 138 Q -140 164 -108 143 Q -95 131 -100 112 Z");
    piece(0, 3, 125, 4, BRASS, "M 71 32 Q 100 37 112 13 Q 126 1 130 16 Q 123 44 87 53 L 61 47 Z");
    piece(0, 0, -7, 5, JADE, "M 44 40 Q 86 62 72 94 Q 59 114 66 152 L 8 149 Q -3 102 44 40 Z");
}

static void butterfly(void)
{
    for (int s = -1; s <= 1; s += 2) {
        piece(s, 1, s * 86, 5, JADE,
              "M 4 -19 C 49 -89 126 -143 205 -154 C 213 -125 201 -108 193 -89 "
              "Q 212 -73 189 -53 C 163 -14 87 13 7 11 Z "
              "M 25 -19 C 59 -63 115 -104 172 -132 Q 124 -83 25 -19 Z "
              "M 106 -55 Q 150 -91 179 -100 C 182 -64 146 -54 106 -55 Z "
              "M 185 -139 Q 191 -146 198 -139 Q 195 -123 185 -125 Z "
              "M 159 -34 Q 166 -49 178 -45 Q 176 -30 159 -34 Z");
        piece(s, 1, -s * 126, 4, CINNABAR,
              "M 4 -1 Q 63 1 125 -29 L 187 -64 Q 204 -23 164 -16 "
              "C 164 3 145 10 116 10 Q 54 32 8 15 Z "
              "M 38 6 Q 88 -12 124 -16 Q 105 1 38 6 Z "
              "M 147 -14 Q 149 -27 158 -27 Q 161 -15 147 -14 Z");
        piece(s, 2, -s * 57, 6, LAPIS,
              "M 5 2 Q 84 14 126 4 Q 152 11 145 39 Q 161 73 126 76 "
              "Q 121 108 97 92 Q 67 128 51 98 Q 25 97 10 47 Z "
              "M 35 21 C 85 9 127 32 109 55 Q 83 73 35 21 Z "
              "M 20 22 Q 49 62 68 76 Q 33 83 20 22 Z "
              "M 119 33 Q 133 25 137 39 Q 133 54 119 46 Z");
        piece(s, 2, s * 145, 3.8, BRASS,
              "M 83 85 Q 111 64 127 60 Q 102 125 149 156 Q 157 174 134 168 C 106 144 113 114 83 85 Z");
        piece(s, 3, s * 110, 2.2, IVORY,
              "M 1 -32 C 9 -74 20 -103 50 -112 C 59 -116 67 -105 57 -100 "
              "Q 52 -98 48 -106 C 25 -95 16 -69 7 -30 Z");
    }
    piece(0, 0, -12, 7, CINNABAR,
          "M -6 -28 Q -16 -44 0 -48 Q 17 -44 6 -28 Q 18 -12 10 17 Q 8 67 0 79 "
          "Q -10 66 -10 15 Q -18 -10 -6 -28 Z");
}

static void crane(void)
{
    // group 1/2 的铰点都在肩部，羽片按前后两翼分组。
    piece(0, 2, -54, 4, JADE,
          "M -33 15 Q -77 -14 -92 -73 L -116 -173 Q -84 -155 -68 -106 "
          "Q -78 -144 -74 -161 Q -49 -136 -45 -99 Q -49 -129 -39 -144 "
          "C -20 -118 -22 -88 11 -33 L 30 12 Z");
    piece(0, 2, -136, 4, BRASS,
          "M -49 10 Q -100 -16 -126 -85 Q -103 -68 -89 -55 Q -104 -92 -132 -132 "
          "Q -111 -134 -74 -97 L -24 22 Z");
    piece(0, 1, 96, 5, IVORY,
          "M -42 18 Q -17 -55 13 -91 C 54 -139 64 -175 71 -196 "
          "Q 84 -186 73 -139 L 107 -179 Q 116 -145 82 -95 Q 102 -119 130 -146 "
          "Q 133 -99 79 -54 L 24 17 Z "
          "M 3 -56 C 17 -83 43 -109 61 -135 Q 41 -88 3 -56 Z");
    piece(0, 1, 34, 4, CINNABAR,
          "M -10 15 Q 42 -83 96 -95 Q 126 -105 146 -118 Q 138 -74 88 -48 "
          "Q 126 -59 161 -82 Q 146 -33 73 -20 L 17 26 Z "
          "M 39 -32 Q 79 -64 119 -82 Q 102 -58 39 -32 Z");
    piece(0, 1, -110, 5, LAPIS,
          "M -17 21 L 55 -29 Q 113 -29 169 -51 Q 143 -17 94 -8 Q 130 -7 159 -22 "
          "Q 141 6 80 12 L 12 30 Z");
    piece(0, 0, 2, 7, IVORY,
          "M -104 7 C -74 13 -51 -9 -14 -12 Q 52 -10 86 27 "
          "C 47 55 -25 55 -65 35 Q -86 30 -104 20 Z");
    piece(0, 0, 124, 4, JADE,
          "M -167 -8 Q -145 -18 -117 0 Q -98 14 -49 3 L -58 33 "
          "C -119 30 -117 -2 -162 7 L -169 5 Z");
    piece(0, 4, -81, 4, CINNABAR,
          "M -193 -5 Q -178 -25 -156 -13 Q -138 -5 -152 3 Q -166 11 -196 3 Z "
          "M -183 -5 Q -178 -13 -173 -5 Q -178 3 -183 -5 Z");
    piece(0, 5, 79, 2.5, BRASS, "M -188 -5 L -242 10 L -184 4 Z");
    piece(0, 6, -27, 4, INK, "M 45 16 Q 94 9 136 51 Q 119 45 102 44 L 123 60 Q 85 57 37 42 Z");
    piece(0, 3, 153, 2.6, LAPIS,
          "M 59 30 Q 108 43 157 68 L 201 81 L 178 80 L 191 89 L 155 73 L 61 40 Z");
    piece(0, 3, -144, 2.7, IVORY,
          "M 39 33 Q 77 56 136 86 L 183 108 L 157 102 L 167 113 L 134 92 L 36 44 Z");
}

void buildFigure(int level)
{
    for (int i = 0; i < count; i++) glDeleteLists(parts[i].body, 2);
    count = 0;
    tess = gluNewTess();
    if (!tess) badPath();
    gluTessNormal(tess, 0, 0, 1);
    gluTessProperty(tess, GLU_TESS_WINDING_RULE, GLU_TESS_WINDING_ODD);
    gluTessCallback(tess, GLU_TESS_BEGIN, (void (*)(void))glBegin);
    gluTessCallback(tess, GLU_TESS_VERTEX, (void (*)(void))glVertex3dv);
    gluTessCallback(tess, GLU_TESS_END, (void (*)(void))glEnd);
    gluTessCallback(tess, GLU_TESS_COMBINE, (void (*)(void))combine);
    gluTessCallback(tess, GLU_TESS_ERROR, (void (*)(void))tessError);
    if (level == 0)
        rabbit();
    else if (level == 1)
        butterfly();
    else
        crane();
    gluDeleteTess(tess);
}

static void pivot(double x, double y, double d, double ax, double ay, double az)
{
    glTranslated(x, y, 0);
    glRotated(d, ax, ay, az);
    glTranslated(-x, -y, 0);
}

// 铰链都处于模型坐标系，先完成局部动作，再受同一台转盘的约束。
void transformPiece(const Piece *p, double animate, double phase)
{
    int k = p->group;
    double t = phase;
    if (game.p.level == 2 && (k == 1 || k == 2))
        pivot(-23, 2, (k == 1 ? 1 : -.62) * diff(WING), 0, 0, 1);
    if (animate > 0) {
        if (game.p.level == 0) {
            if (k == 1) pivot(24, -92, -animate * (7 + 8 * sin(4 * t)), 0, 0, 1);
            if (k == 3) pivot(66, 40, -animate * (4 + 6 * sin(4 * t)), 0, 0, 1);
        } else if (game.p.level == 1) {
            if (k == 1 || k == 2) {
                double flap = (k == 1 ? 51 : 42) * (.56 + .44 * cos(6.8 * t));
                glRotated(p->side * flap * animate, 0, 1, 0);
            }
        } else {
            if (k == 1 || k == 2) {
                double stroke = sin(4.9 * t - 1.26);
                pivot(-20, 0, (k == 1 ? 1 : -1) * (76 + 57 * stroke) * animate * ease(t / .48), 1, 0, 0);
            }
            if (k == 3) pivot(57, 38, animate * 5 * sin(4 * t), 0, 0, 1);
        }
    }
    double z = p->z * (1 - animate * .97);
    if (game.p.level == 2) {
        if (k == 4) z += animate * 16;
        if (k == 2) z -= animate * 13;
        if (k == 1) z += animate * 11;
        if (k == 3) z -= animate * 8;
    }
    glTranslated(0, 0, z);
}

void drawFigure(bool mask, double animate, double phase, double flight)
{
    for (int i = 0; i < count; i++) {
        Piece *p = &parts[i];
        glPushMatrix();
        transformPiece(p, animate, phase);
        if (!mask) {
            Finish f = p->finish;
            if (flight > 0) {
                double dir = p->group == 1 ? 1 : p->group == 2 ? -1 : 0;
                feather(.0015 * dir * cos(phase * 4.9 - 1.26) * ease(phase / .55),
                        1 - ease(phase / .58));
                if (p->group == 4)
                    f = CINNABAR;
                else if (p->group == 5)
                    f = GILT;
                else if (p->group == 3 || p->group == 6 || i == 1 || i == 4)
                    f = INK;
                else
                    f = IVORY;
            }
            if (i == game.traced && flight == 0)
                glColor4d(.99, .72, .19, .31);
            else
                surface(f);
        }
        glCallList(p->body);
        if (!mask) surface(GILT);
        glCallList(p->trim);
        glPopMatrix();
    }
}
