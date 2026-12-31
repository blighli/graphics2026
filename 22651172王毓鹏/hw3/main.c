/*
 * 第三次作业：复杂三维模型显示（OBJ / MTL / STL、多光源着色器、双视点浏览）
 * 作者：22651172 王毓鹏
 * 功能说明：
 *   1. 自行解析带 MTL 材质分组的 OBJ 模型与二进制/文本 STL 模型，重建平滑顶点法向量
 *   2. 自定义顶点与片段着色器实现三光源逐像素光照：兰伯特漫反射、Blinn-Phong 高光、
 *      菲涅尔边缘反射、距离衰减、指数雾效与材质自发光
 *   3. 渐变天空、棋盘展示地面、主光源平面投影阴影与光源光晕
 *   4. 两种视点浏览方式：以模型为中心的平移旋转缩放、以视点为中心的自由场景漫游
 * 交互操作：
 *   - Tab：切换浏览模式；左键拖拽旋转/转向；右键拖拽平移；滚轮缩放/前后移动
 *   - WASD / Q / E：漫游模式六自由度移动
 *   - 1 / 2 / 3：开关三盏光源；M：切换内置模型；O：打开外部模型；C：切换展示配色；R：重置
 */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <GL/glext.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef GET_X_LPARAM
#define GET_X_LPARAM(lp) ((int)(short)LOWORD(lp))
#endif
#ifndef GET_Y_LPARAM
#define GET_Y_LPARAM(lp) ((int)(short)HIWORD(lp))
#endif
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* ---------- 着色器扩展函数指针 ---------- */
static PFNGLCREATESHADERPROC       pglCreateShader = NULL;
static PFNGLSHADERSOURCEPROC       pglShaderSource = NULL;
static PFNGLCOMPILESHADERPROC      pglCompileShader = NULL;
static PFNGLGETSHADERIVPROC        pglGetShaderiv = NULL;
static PFNGLDELETESHADERPROC       pglDeleteShader = NULL;
static PFNGLCREATEPROGRAMPROC      pglCreateProgram = NULL;
static PFNGLATTACHSHADERPROC       pglAttachShader = NULL;
static PFNGLLINKPROGRAMPROC        pglLinkProgram = NULL;
static PFNGLGETPROGRAMIVPROC       pglGetProgramiv = NULL;
static PFNGLUSEPROGRAMPROC         pglUseProgram = NULL;
static PFNGLDELETEPROGRAMPROC      pglDeleteProgram = NULL;
static PFNGLGETUNIFORMLOCATIONPROC pglGetUniformLocation = NULL;
static PFNGLUNIFORM1IPROC          pglUniform1i = NULL;
static PFNGLUNIFORM1FPROC          pglUniform1f = NULL;
static PFNGLUNIFORM3FPROC          pglUniform3f = NULL;
static PFNGLUNIFORM3FVPROC         pglUniform3fv = NULL;
static PFNGLUNIFORM1FVPROC         pglUniform1fv = NULL;
static PFNGLACTIVETEXTUREPROC      pglActiveTexture = NULL;

/* ---------- 数据结构 ---------- */
typedef struct {
    float px, py, pz;
    float nx, ny, nz;
    float u, v;
} RenderVertex;

typedef struct {
    int matIndex;
    RenderVertex *verts;
    int count;
} MeshGroup;

typedef struct {
    float kd[3], ks[3], ke[3];
    float shininess;
    float alpha;      /* 不透明度：1 为不透明，小于 1 时走半透明渲染通道 */
    float pulse;      /* 自发光呼吸幅度 */
    GLuint texId;
} Material;

typedef struct {
    MeshGroup *groups;
    int groupCount;
    Material *mats;
    int matCount;
    int totalVerts;
    float radius;
} Model;

typedef struct {
    float pos[3];
    float color[3];
    int enabled;
} Light;

static HWND g_hwnd = NULL;
static HDC g_hdc = NULL;
static HGLRC g_hglrc = NULL;
static int g_width = 1200;
static int g_height = 800;

static Model g_model = { NULL, 0, NULL, 0, 0, 2.2f };
static int g_builtinIndex = 0;
static const char *g_builtinFiles[] = {
    "models/eiffel.obj",
    "models/ferris.obj",
    "models/pavilion_dome.obj"
};
static const wchar_t *g_builtinNames[] = {
    L"埃菲尔铁塔（OBJ + MTL）",
    L"摩天轮（OBJ + MTL）",
    L"圆顶凉亭（OBJ + MTL）"
};
static const int g_builtinCount = 3;
static const float g_groundY = -2.25f;

/* 浏览模式：0 = 以模型为中心，1 = 以视点为中心 */
static int g_roamMode = 0;
static float g_orbitYaw = 36.0f;
static float g_orbitPitch = 22.0f;
static float g_orbitDist = 8.2f;
static float g_orbitTarget[3] = { 0.0f, 0.15f, 0.0f };
static float g_camPos[3] = { 0.0f, 1.8f, 7.5f };
static float g_camYaw = 0.0f;
static float g_camPitch = -12.0f;
static float g_roamSpeed = 3.4f;

static int g_dragLeft = 0, g_dragRight = 0, g_lastX = 0, g_lastY = 0;
static unsigned char g_keys[256];

static Light g_lights[3] = {
    { {  5.5f,  7.0f,  5.5f }, { 1.00f, 0.96f, 0.90f }, 1 }, /* 柔和暖白主光 */
    { { -6.5f,  3.0f, -4.0f }, { 0.78f, 0.88f, 1.00f }, 1 }, /* 淡蓝补光 */
    { {  0.0f, -1.0f,  6.0f }, { 1.00f, 0.86f, 0.72f }, 1 }  /* 暖色轮廓光 */
};

static int g_colorTint = 0;
static const float g_tintColors[4][3] = {
    { 1.00f, 1.00f, 1.00f },
    { 1.15f, 0.98f, 0.82f },
    { 0.82f, 0.96f, 1.15f },
    { 1.05f, 0.88f, 1.10f }
};

static GLuint g_shaderProgram = 0;
static int g_shaderReady = 0;
static GLint g_uLightPosView = -1, g_uLightColor = -1, g_uLightOn = -1;
static GLint g_uBaseColor = -1, g_uSpecColor = -1, g_uShininess = -1;
static GLint g_uEmissive = -1, g_uTint = -1, g_uFogDensity = -1;
static GLint g_uTexture = -1, g_uUseTexture = -1;
static GLint g_uAlpha = -1, g_uPulse = -1, g_uPulseTime = -1;
static float g_pulseTime = 0.0f;

#define MAX_LABELS 24
typedef struct { wchar_t *text; GLuint tex; } Label;
static Label g_labels[MAX_LABELS];
static int g_labelCount = 0;

/* ================= 通用工具 ================= */
static void *getGLProc(const char *name) { return (void *)(intptr_t)wglGetProcAddress(name); }

static int loadShaderFunctions(void)
{
    pglCreateShader       = (PFNGLCREATESHADERPROC)getGLProc("glCreateShader");
    pglShaderSource       = (PFNGLSHADERSOURCEPROC)getGLProc("glShaderSource");
    pglCompileShader      = (PFNGLCOMPILESHADERPROC)getGLProc("glCompileShader");
    pglGetShaderiv        = (PFNGLGETSHADERIVPROC)getGLProc("glGetShaderiv");
    pglDeleteShader       = (PFNGLDELETESHADERPROC)getGLProc("glDeleteShader");
    pglCreateProgram      = (PFNGLCREATEPROGRAMPROC)getGLProc("glCreateProgram");
    pglAttachShader       = (PFNGLATTACHSHADERPROC)getGLProc("glAttachShader");
    pglLinkProgram        = (PFNGLLINKPROGRAMPROC)getGLProc("glLinkProgram");
    pglGetProgramiv       = (PFNGLGETPROGRAMIVPROC)getGLProc("glGetProgramiv");
    pglUseProgram         = (PFNGLUSEPROGRAMPROC)getGLProc("glUseProgram");
    pglDeleteProgram      = (PFNGLDELETEPROGRAMPROC)getGLProc("glDeleteProgram");
    pglGetUniformLocation = (PFNGLGETUNIFORMLOCATIONPROC)getGLProc("glGetUniformLocation");
    pglUniform1i          = (PFNGLUNIFORM1IPROC)getGLProc("glUniform1i");
    pglUniform1f          = (PFNGLUNIFORM1FPROC)getGLProc("glUniform1f");
    pglUniform3f          = (PFNGLUNIFORM3FPROC)getGLProc("glUniform3f");
    pglUniform3fv         = (PFNGLUNIFORM3FVPROC)getGLProc("glUniform3fv");
    pglUniform1fv         = (PFNGLUNIFORM1FVPROC)getGLProc("glUniform1fv");
    pglActiveTexture      = (PFNGLACTIVETEXTUREPROC)getGLProc("glActiveTexture");
    return (pglCreateShader && pglShaderSource && pglCompileShader && pglGetShaderiv &&
            pglDeleteShader && pglCreateProgram && pglAttachShader && pglLinkProgram &&
            pglGetProgramiv && pglUseProgram && pglDeleteProgram && pglGetUniformLocation &&
            pglUniform1i && pglUniform1f && pglUniform3f && pglUniform3fv && pglUniform1fv &&
            pglActiveTexture) ? 1 : 0;
}

static char *readTextFile(const char *path)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (size <= 0) { fclose(fp); return NULL; }
    char *buf = (char *)malloc((size_t)size + 1);
    if (!buf) { fclose(fp); return NULL; }
    if (fread(buf, 1, (size_t)size, fp) != (size_t)size) { free(buf); fclose(fp); return NULL; }
    buf[size] = '\0';
    fclose(fp);
    return buf;
}

static GLuint compileShaderFromFile(GLenum type, const char *path)
{
    char *src = readTextFile(path);
    if (!src) return 0;
    GLuint shader = pglCreateShader(type);
    const GLchar *ptr = src;
    pglShaderSource(shader, 1, &ptr, NULL);
    pglCompileShader(shader);
    free(src);
    GLint ok = 0;
    pglGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) { pglDeleteShader(shader); return 0; }
    return shader;
}

static void initShaders(void)
{
    if (!loadShaderFunctions()) { g_shaderReady = 0; return; }
    GLuint vs = compileShaderFromFile(GL_VERTEX_SHADER, "shaders/multi_light.vert");
    GLuint fs = compileShaderFromFile(GL_FRAGMENT_SHADER, "shaders/multi_light.frag");
    if (!vs || !fs) {
        if (vs) pglDeleteShader(vs);
        if (fs) pglDeleteShader(fs);
        g_shaderReady = 0;
        return;
    }
    g_shaderProgram = pglCreateProgram();
    pglAttachShader(g_shaderProgram, vs);
    pglAttachShader(g_shaderProgram, fs);
    pglLinkProgram(g_shaderProgram);
    pglDeleteShader(vs);
    pglDeleteShader(fs);
    GLint linked = 0;
    pglGetProgramiv(g_shaderProgram, GL_LINK_STATUS, &linked);
    if (!linked) { pglDeleteProgram(g_shaderProgram); g_shaderProgram = 0; g_shaderReady = 0; return; }
    g_uLightPosView = pglGetUniformLocation(g_shaderProgram, "uLightPosView");
    g_uLightColor   = pglGetUniformLocation(g_shaderProgram, "uLightColor");
    g_uLightOn      = pglGetUniformLocation(g_shaderProgram, "uLightOn");
    g_uBaseColor    = pglGetUniformLocation(g_shaderProgram, "uBaseColor");
    g_uSpecColor    = pglGetUniformLocation(g_shaderProgram, "uSpecColor");
    g_uShininess    = pglGetUniformLocation(g_shaderProgram, "uShininess");
    g_uEmissive     = pglGetUniformLocation(g_shaderProgram, "uEmissive");
    g_uTint         = pglGetUniformLocation(g_shaderProgram, "uTint");
    g_uFogDensity   = pglGetUniformLocation(g_shaderProgram, "uFogDensity");
    g_uTexture      = pglGetUniformLocation(g_shaderProgram, "uTexture");
    g_uUseTexture   = pglGetUniformLocation(g_shaderProgram, "uUseTexture");
    g_uAlpha        = pglGetUniformLocation(g_shaderProgram, "uAlpha");
    g_uPulse        = pglGetUniformLocation(g_shaderProgram, "uPulse");
    g_uPulseTime    = pglGetUniformLocation(g_shaderProgram, "uPulseTime");
    g_shaderReady = 1;
}

static void vecCross(const float a[3], const float b[3], float out[3])
{
    out[0] = a[1]*b[2] - a[2]*b[1];
    out[1] = a[2]*b[0] - a[0]*b[2];
    out[2] = a[0]*b[1] - a[1]*b[0];
}
static void vecNormalize(float v[3])
{
    float len = sqrtf(v[0]*v[0] + v[1]*v[1] + v[2]*v[2]);
    if (len > 1e-8f) { v[0] /= len; v[1] /= len; v[2] /= len; }
    else { v[0] = 0; v[1] = 1; v[2] = 0; }
}

/* ---------- 材质库（名称与参数） ---------- */
typedef struct {
    char name[64];
    Material mat;
} NamedMaterial;

static NamedMaterial *g_mtlLib = NULL;
static int g_mtlCount = 0;

/* 加载 24 位无压缩 BMP 贴图 */
static GLuint loadBmpTexture(const char *path)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0;
    unsigned char header[54];
    if (fread(header, 1, 54, fp) != 54 || header[0] != 'B' || header[1] != 'M') {
        fclose(fp); return 0;
    }
    unsigned int offset = *(unsigned int *)(header + 10);
    int width = *(int *)(header + 18);
    int height = *(int *)(header + 22);
    unsigned short bpp = *(unsigned short *)(header + 28);
    if (width <= 0 || height <= 0 || bpp != 24) { fclose(fp); return 0; }

    int stride = (width * 3 + 3) & ~3;
    unsigned char *raw = (unsigned char *)malloc((size_t)stride * (size_t)height);
    unsigned char *rgb = (unsigned char *)malloc((size_t)width * (size_t)height * 3);
    if (!raw || !rgb) { free(raw); free(rgb); fclose(fp); return 0; }
    fseek(fp, (long)offset, SEEK_SET);
    if (fread(raw, 1, (size_t)stride * (size_t)height, fp) != (size_t)stride * (size_t)height) {
        free(raw); free(rgb); fclose(fp); return 0;
    }
    fclose(fp);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            unsigned char *src = raw + y * stride + x * 3;
            unsigned char *dst = rgb + ((height - 1 - y) * width + x) * 3;
            dst[0] = src[2]; dst[1] = src[1]; dst[2] = src[0];
        }
    }
    free(raw);
    GLuint texId = 0;
    glGenTextures(1, &texId);
    glBindTexture(GL_TEXTURE_2D, texId);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, rgb);
    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, width, height, GL_RGB, GL_UNSIGNED_BYTE, rgb);
    free(rgb);
    return texId;
}

static void loadMtlFile(const char *path)
{
    free(g_mtlLib); g_mtlLib = NULL; g_mtlCount = 0;
    char *text = readTextFile(path);
    if (!text) return;
    char line[512];
    char *p = text;
    while (*p) {
        char *eol = strchr(p, '\n');
        size_t len = eol ? (size_t)(eol - p) : strlen(p);
        if (len >= sizeof(line)) len = sizeof(line) - 1;
        memcpy(line, p, len); line[len] = '\0';
        p = eol ? eol + 1 : p + len;

        if (strncmp(line, "newmtl ", 7) == 0) {
            g_mtlLib = (NamedMaterial *)realloc(g_mtlLib, (size_t)(g_mtlCount + 1) * sizeof(NamedMaterial));
            NamedMaterial *nm = &g_mtlLib[g_mtlCount++];
            memset(nm, 0, sizeof(*nm));
            sscanf(line + 7, "%63s", nm->name);
            nm->mat.kd[0] = nm->mat.kd[1] = nm->mat.kd[2] = 0.72f;
            nm->mat.ks[0] = nm->mat.ks[1] = nm->mat.ks[2] = 0.30f;
            nm->mat.shininess = 40.0f;
            nm->mat.alpha = 1.0f;
            nm->mat.pulse = 0.0f;
        } else if (g_mtlCount > 0) {
            Material *mt = &g_mtlLib[g_mtlCount - 1].mat;
            char texRel[256];
            if (sscanf(line, "map_Kd %255s", texRel) == 1) {
                char full[512];
                snprintf(full, sizeof(full), "models/%s", texRel);
                mt->texId = loadBmpTexture(full);
                continue;
            }
            if (sscanf(line, "Kd %f %f %f", &mt->kd[0], &mt->kd[1], &mt->kd[2]) == 3) continue;
            if (sscanf(line, "Ks %f %f %f", &mt->ks[0], &mt->ks[1], &mt->ks[2]) == 3) continue;
            if (sscanf(line, "Ke %f %f %f", &mt->ke[0], &mt->ke[1], &mt->ke[2]) == 3) continue;
            if (sscanf(line, "d %f", &mt->alpha) == 1) continue;
            if (sscanf(line, "Pulse %f", &mt->pulse) == 1) continue;
            sscanf(line, "Ns %f", &mt->shininess);
        }
    }
    free(text);
}

static int findMaterial(const char *name, Material *out)
{
    for (int i = 0; i < g_mtlCount; ++i) {
        if (strcmp(g_mtlLib[i].name, name) == 0) {
            *out = g_mtlLib[i].mat;
            return 1;
        }
    }
    return 0;
}

/* ---------- 三角缓冲与分组 ---------- */
typedef struct {
    float *pos, *nor, *uv;
    int count, cap;
    int matId;
} TriBuffer;

static void triBufPush(TriBuffer *tb, const float v[3][3], const float n[3][3], const float uv[3][2])
{
    if (tb->count >= tb->cap) {
        tb->cap = tb->cap ? tb->cap * 2 : 512;
        tb->pos = (float *)realloc(tb->pos, (size_t)tb->cap * 9 * sizeof(float));
        tb->nor = (float *)realloc(tb->nor, (size_t)tb->cap * 9 * sizeof(float));
        tb->uv  = (float *)realloc(tb->uv,  (size_t)tb->cap * 6 * sizeof(float));
    }
    for (int k = 0; k < 3; ++k) {
        memcpy(tb->pos + (tb->count*3 + k)*3, v[k], 3 * sizeof(float));
        memcpy(tb->nor + (tb->count*3 + k)*3, n[k], 3 * sizeof(float));
        if (uv) memcpy(tb->uv + (tb->count*3 + k)*2, uv[k], 2 * sizeof(float));
        else {
            tb->uv[(tb->count*3 + k)*2] = 0.0f;
            tb->uv[(tb->count*3 + k)*2 + 1] = 0.0f;
        }
    }
    ++tb->count;
}

static int parseObjIndex(const char *tok, int vCount)
{
    int idx = atoi(tok);
    if (idx > 0) return idx - 1;
    if (idx < 0) return vCount + idx;
    return -1;
}

static void finalizeModel(Model *m, TriBuffer *bufs, int bufCount)
{
    float minX = 1e9f, minY = 1e9f, minZ = 1e9f;
    float maxX = -1e9f, maxY = -1e9f, maxZ = -1e9f;
    int total = 0;
    for (int b = 0; b < bufCount; ++b) {
        total += bufs[b].count * 3;
        for (int i = 0; i < bufs[b].count * 3; ++i) {
            float *v = bufs[b].pos + i*3;
            if (v[0] < minX) minX = v[0];
            if (v[0] > maxX) maxX = v[0];
            if (v[1] < minY) minY = v[1];
            if (v[1] > maxY) maxY = v[1];
            if (v[2] < minZ) minZ = v[2];
            if (v[2] > maxZ) maxZ = v[2];
        }
    }
    if (total == 0) return;

    float cx = (minX + maxX) * 0.5f;
    float cy = (minY + maxY) * 0.5f;
    float cz = (minZ + maxZ) * 0.5f;
    float extent = maxX - minX;
    if (maxY - minY > extent) extent = maxY - minY;
    if (maxZ - minZ > extent) extent = maxZ - minZ;
    float scale = (extent > 1e-6f) ? (4.2f / extent) : 1.0f;
    float centerY = 0.45f;

    (void)centerY;
    m->radius = 2.2f;
    m->totalVerts = total;
    m->groupCount = 0;
    m->groups = (MeshGroup *)calloc((size_t)bufCount, sizeof(MeshGroup));

    for (int b = 0; b < bufCount; ++b) {
        if (bufs[b].count <= 0) continue;
        int n = bufs[b].count * 3;
        MeshGroup *g = &m->groups[m->groupCount];
        g->matIndex = bufs[b].matId;
        g->count = n;
        g->verts = (RenderVertex *)malloc((size_t)n * sizeof(RenderVertex));
        for (int i = 0; i < n; ++i) {
            float *vp = bufs[b].pos + i*3;
            float *np = bufs[b].nor + i*3;
            float nn[3] = { np[0], np[1], np[2] };
            vecNormalize(nn);
            g->verts[i].px = (vp[0] - cx) * scale;
            g->verts[i].py = (vp[1] - cy) * scale + centerY;
            g->verts[i].pz = (vp[2] - cz) * scale;
            g->verts[i].nx = nn[0]; g->verts[i].ny = nn[1]; g->verts[i].nz = nn[2];
            g->verts[i].u = bufs[b].uv[i*2];
            g->verts[i].v = bufs[b].uv[i*2 + 1];
        }
        ++m->groupCount;
        free(bufs[b].pos);
        free(bufs[b].nor);
        free(bufs[b].uv);
    }
    free(bufs);
}

/* ---------- OBJ 加载 ---------- */
static int loadObjModel(const char *path, Model *m)
{
    char *text = readTextFile(path);
    if (!text) return 0;

    int capV = 8192, capVT = 16384, capT = 16384;
    float *pos = (float *)malloc((size_t)capV * 3 * sizeof(float));
    float *nor = (float *)malloc((size_t)capV * 3 * sizeof(float));
    float *uvs = (float *)malloc((size_t)capVT * 2 * sizeof(float));
    int *tIdx = (int *)malloc((size_t)capT * 3 * sizeof(int));
    int *tUV  = (int *)malloc((size_t)capT * 3 * sizeof(int));
    int *faceMat = (int *)malloc((size_t)capT * sizeof(int));
    int vCount = 0, vtCount = 0, tCount = 0;
    if (!pos || !nor || !uvs || !tIdx || !tUV || !faceMat) {
        free(pos); free(nor); free(uvs); free(tIdx); free(tUV); free(faceMat); free(text); return 0;
    }

    int matCap = 16, matCount = 1;
    char (*matNames)[64] = (char (*)[64])calloc((size_t)matCap, 64);
    Material *mats = (Material *)malloc(sizeof(Material));
    memset(mats, 0, sizeof(Material));
    mats[0].kd[0] = 0.72f; mats[0].kd[1] = 0.74f; mats[0].kd[2] = 0.78f;
    mats[0].ks[0] = 0.35f; mats[0].ks[1] = 0.35f; mats[0].ks[2] = 0.35f;
    mats[0].shininess = 48.0f;
    int curMat = 0;

    char line[1024];
    char *p = text;
    while (*p) {
        char *eol = strchr(p, '\n');
        size_t len = eol ? (size_t)(eol - p) : strlen(p);
        if (len >= sizeof(line)) len = sizeof(line) - 1;
        memcpy(line, p, len); line[len] = '\0';
        p = eol ? eol + 1 : p + len;

        if (strncmp(line, "mtllib ", 7) == 0) {
            char mtlPath[512];
            snprintf(mtlPath, sizeof(mtlPath), "models/%s", line + 7);
            size_t ml = strlen(mtlPath);
            while (ml > 0 && (mtlPath[ml-1] == '\r' || mtlPath[ml-1] == ' ')) mtlPath[--ml] = '\0';
            loadMtlFile(mtlPath);
        } else if (strncmp(line, "usemtl ", 7) == 0) {
            char nm[64];
            sscanf(line + 7, "%63s", nm);
            int found = -1;
            for (int i = 0; i < matCount; ++i) {
                if (strcmp(nm, matNames[i]) == 0) { found = i; break; }
            }
            if (found < 0) {
                if (matCount >= matCap) {
                    matCap *= 2;
                    matNames = (char (*)[64])realloc(matNames, (size_t)matCap * 64);
                }
                found = matCount++;
                snprintf(matNames[found], 64, "%s", nm);
                mats = (Material *)realloc(mats, (size_t)matCount * sizeof(Material));
                memset(&mats[found], 0, sizeof(Material));
                if (!findMaterial(nm, &mats[found])) {
                    mats[found] = mats[0];
                    mats[found].texId = 0;
                }
            }
            curMat = found;
        } else if (line[0] == 'v' && (line[1] == ' ' || line[1] == '\t')) {
            float x, y, z;
            if (sscanf(line + 2, "%f %f %f", &x, &y, &z) == 3) {
                if (vCount >= capV) {
                    capV *= 2;
                    pos = (float *)realloc(pos, (size_t)capV * 3 * sizeof(float));
                    nor = (float *)realloc(nor, (size_t)capV * 3 * sizeof(float));
                }
                pos[vCount*3] = x; pos[vCount*3+1] = y; pos[vCount*3+2] = z;
                nor[vCount*3] = nor[vCount*3+1] = nor[vCount*3+2] = 0;
                ++vCount;
            }
        } else if (line[0] == 'v' && line[1] == 't' && (line[2] == ' ' || line[2] == '\t')) {
            float u, v;
            if (sscanf(line + 3, "%f %f", &u, &v) == 2) {
                if (vtCount >= capVT) {
                    capVT *= 2;
                    uvs = (float *)realloc(uvs, (size_t)capVT * 2 * sizeof(float));
                }
                uvs[vtCount*2] = u; uvs[vtCount*2+1] = v;
                ++vtCount;
            }
        } else if (line[0] == 'f' && (line[1] == ' ' || line[1] == '\t')) {
            int idx[64], tidx[64], n = 0;
            char *tok = strtok(line + 2, " \t\r\n");
            while (tok && n < 64) {
                idx[n] = parseObjIndex(tok, vCount);
                char *slash = strchr(tok, '/');
                if (slash && slash[1] != '/' && slash[1] != '\0') {
                    tidx[n] = parseObjIndex(slash + 1, vtCount);
                } else {
                    tidx[n] = -1;
                }
                ++n;
                tok = strtok(NULL, " \t\r\n");
            }
            for (int k = 1; k + 1 < n; ++k) {
                int a = idx[0], b = idx[k], c = idx[k+1];
                if (a < 0 || b < 0 || c < 0 || a >= vCount || b >= vCount || c >= vCount) continue;
                if (tCount >= capT) {
                    capT *= 2;
                    tIdx = (int *)realloc(tIdx, (size_t)capT * 3 * sizeof(int));
                    tUV  = (int *)realloc(tUV,  (size_t)capT * 3 * sizeof(int));
                    faceMat = (int *)realloc(faceMat, (size_t)capT * sizeof(int));
                }
                tIdx[tCount*3] = a; tIdx[tCount*3+1] = b; tIdx[tCount*3+2] = c;
                tUV[tCount*3] = tidx[0]; tUV[tCount*3+1] = tidx[k]; tUV[tCount*3+2] = tidx[k+1];
                faceMat[tCount] = curMat;
                float u[3] = { pos[b*3]-pos[a*3], pos[b*3+1]-pos[a*3+1], pos[b*3+2]-pos[a*3+2] };
                float v[3] = { pos[c*3]-pos[a*3], pos[c*3+1]-pos[a*3+1], pos[c*3+2]-pos[a*3+2] };
                float fn[3]; vecCross(u, v, fn);
                int ids[3] = { a, b, c };
                for (int q = 0; q < 3; ++q) {
                    nor[ids[q]*3] += fn[0];
                    nor[ids[q]*3+1] += fn[1];
                    nor[ids[q]*3+2] += fn[2];
                }
                ++tCount;
            }
        }
    }
    free(text);
    free(matNames);

    TriBuffer *bufs = (TriBuffer *)calloc((size_t)matCount, sizeof(TriBuffer));
    for (int i = 0; i < matCount; ++i) bufs[i].matId = i;
    for (int i = 0; i < tCount; ++i) {
        int mid = faceMat[i];
        if (mid < 0 || mid >= matCount) mid = 0;
        float v[3][3], n[3][3], uv[3][2];
        int hasUV = 1;
        for (int k = 0; k < 3; ++k) {
            int id = tIdx[i*3 + k];
            memcpy(v[k], pos + id*3, 3 * sizeof(float));
            memcpy(n[k], nor + id*3, 3 * sizeof(float));
            int uid = tUV[i*3 + k];
            if (uid >= 0 && uid < vtCount) {
                uv[k][0] = uvs[uid*2]; uv[k][1] = uvs[uid*2+1];
            } else {
                hasUV = 0;
            }
        }
        triBufPush(&bufs[mid], v, n, hasUV ? uv : NULL);
    }
    free(pos); free(nor); free(uvs); free(tIdx); free(tUV); free(faceMat);

    m->mats = mats;
    m->matCount = matCount;
    finalizeModel(m, bufs, matCount);
    return m->totalVerts > 0;
}

/* ---------- STL 加载（二进制 + 文本，哈希焊接平滑法向） ---------- */
#define STL_HASH_SIZE 16384
typedef struct { int next; float x, y, z; float nx, ny, nz; } HashNode;

static int hashPosition(float x, float y, float z)
{
    int ix = (int)floorf(x * 1000.0f);
    int iy = (int)floorf(y * 1000.0f);
    int iz = (int)floorf(z * 1000.0f);
    unsigned int h = (unsigned int)(ix * 73856093 ^ iy * 19349663 ^ iz * 83492791);
    return (int)(h % STL_HASH_SIZE);
}

static int loadStlModel(const char *path, Model *m)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0;
    fseek(fp, 0, SEEK_END);
    long fileSize = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (fileSize < 84) { fclose(fp); return 0; }
    unsigned char header[84];
    if (fread(header, 1, 84, fp) != 84) { fclose(fp); return 0; }
    unsigned int triCount = 0;
    memcpy(&triCount, header + 80, 4);
    int isBinary = (fileSize >= 84 + (long)triCount * 50);
    fclose(fp);

    m->matCount = 1;
    m->mats = (Material *)malloc(sizeof(Material));
    m->mats[0].kd[0] = 0.78f; m->mats[0].kd[1] = 0.80f; m->mats[0].kd[2] = 0.84f;
    m->mats[0].ks[0] = 0.55f; m->mats[0].ks[1] = 0.55f; m->mats[0].ks[2] = 0.55f;
    m->mats[0].ke[0] = m->mats[0].ke[1] = m->mats[0].ke[2] = 0.0f;
    m->mats[0].shininess = 56.0f;

    TriBuffer *bufs = (TriBuffer *)calloc(1, sizeof(TriBuffer));
    bufs[0].matId = 0;

    if (isBinary && triCount > 0 && triCount < 1000000) {
        fp = fopen(path, "rb");
        fseek(fp, 84, SEEK_SET);
        int *head = (int *)malloc(STL_HASH_SIZE * sizeof(int));
        HashNode *nodes = (HashNode *)malloc((size_t)triCount * 3 * sizeof(HashNode));
        int *mapIdx = (int *)malloc((size_t)triCount * 3 * sizeof(int));
        float *outPos = (float *)malloc((size_t)triCount * 9 * sizeof(float));
        if (!head || !nodes || !mapIdx || !outPos) {
            fclose(fp); free(head); free(nodes); free(mapIdx); free(outPos); free(bufs); return 0;
        }
        for (int i = 0; i < STL_HASH_SIZE; ++i) head[i] = -1;
        int nodeCount = 0, actual = 0;
        for (unsigned int i = 0; i < triCount; ++i) {
            float rec[12]; unsigned short attr;
            if (fread(rec, 4, 12, fp) != 12 || fread(&attr, 2, 1, fp) != 1) break;
            float n[3] = { rec[0], rec[1], rec[2] };
            vecNormalize(n);
            float vs[3][3] = {
                { rec[3], rec[4], rec[5] },
                { rec[6], rec[7], rec[8] },
                { rec[9], rec[10], rec[11] }
            };
            for (int k = 0; k < 3; ++k) {
                int h = hashPosition(vs[k][0], vs[k][1], vs[k][2]);
                int found = -1;
                for (int cur = head[h]; cur >= 0; cur = nodes[cur].next) {
                    if (fabsf(nodes[cur].x - vs[k][0]) < 0.0005f &&
                        fabsf(nodes[cur].y - vs[k][1]) < 0.0005f &&
                        fabsf(nodes[cur].z - vs[k][2]) < 0.0005f) { found = cur; break; }
                }
                if (found < 0) {
                    found = nodeCount++;
                    nodes[found].next = head[h];
                    head[h] = found;
                    nodes[found].x = vs[k][0]; nodes[found].y = vs[k][1]; nodes[found].z = vs[k][2];
                    nodes[found].nx = nodes[found].ny = nodes[found].nz = 0;
                }
                nodes[found].nx += n[0]; nodes[found].ny += n[1]; nodes[found].nz += n[2];
                mapIdx[actual*3 + k] = found;
                memcpy(outPos + (actual*3+k)*3, vs[k], 3 * sizeof(float));
            }
            ++actual;
        }
        fclose(fp);
        for (int i = 0; i < actual; ++i) {
            float v[3][3], n[3][3];
            for (int k = 0; k < 3; ++k) {
                memcpy(v[k], outPos + (i*3+k)*3, 3 * sizeof(float));
                int id = mapIdx[i*3 + k];
                n[k][0] = nodes[id].nx; n[k][1] = nodes[id].ny; n[k][2] = nodes[id].nz;
                vecNormalize(n[k]);
            }
            triBufPush(&bufs[0], v, n, NULL);
        }
        free(head); free(nodes); free(mapIdx); free(outPos);
        finalizeModel(m, bufs, 1);
        return m->totalVerts > 0;
    }

    /* 文本 STL */
    char *text = readTextFile(path);
    if (!text) { free(bufs); return 0; }
    char line[512], *p = text;
    float n[3] = { 0, 1, 0 }, v[3][3];
    int vIdx = 0;
    while (*p) {
        char *eol = strchr(p, '\n');
        size_t len = eol ? (size_t)(eol - p) : strlen(p);
        if (len >= sizeof(line)) len = sizeof(line) - 1;
        memcpy(line, p, len); line[len] = '\0';
        p = eol ? eol + 1 : p + len;
        if (sscanf(line, " facet normal %f %f %f", &n[0], &n[1], &n[2]) == 3) {
            vIdx = 0; vecNormalize(n);
        } else if (sscanf(line, " vertex %f %f %f", &v[vIdx][0], &v[vIdx][1], &v[vIdx][2]) == 3) {
            ++vIdx;
            if (vIdx == 3) {
                float nn[3][3] = { {n[0],n[1],n[2]}, {n[0],n[1],n[2]}, {n[0],n[1],n[2]} };
                triBufPush(&bufs[0], v, nn, NULL);
                vIdx = 0;
            }
        }
    }
    free(text);
    finalizeModel(m, bufs, 1);
    return m->totalVerts > 0;
}

static void freeModel(Model *m)
{
    for (int i = 0; i < m->groupCount; ++i) free(m->groups[i].verts);
    free(m->groups);
    for (int i = 0; i < m->matCount; ++i) {
        if (m->mats[i].texId) {
            glDeleteTextures(1, &m->mats[i].texId);
        }
    }
    free(m->mats);
    m->groups = NULL; m->mats = NULL;
    m->groupCount = 0; m->matCount = 0; m->totalVerts = 0;
}

static int loadModelFile(const char *path, Model *m)
{
    memset(m, 0, sizeof(*m));
    size_t len = strlen(path);
    if (len >= 4 && _stricmp(path + len - 4, ".obj") == 0) return loadObjModel(path, m);
    if (len >= 4 && _stricmp(path + len - 4, ".stl") == 0) return loadStlModel(path, m);
    return 0;
}

/* ================= 中文叠加文字 ================= */
static GLuint createChineseLabel(const wchar_t *text, int w, int h)
{
    BITMAPINFO bmi;
    ZeroMemory(&bmi, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    unsigned char *bits = NULL;
    HDC memDC = CreateCompatibleDC(g_hdc);
    HBITMAP bmp = CreateDIBSection(memDC, &bmi, DIB_RGB_COLORS, (void **)&bits, NULL, 0);
    HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, bmp);
    ZeroMemory(bits, (size_t)w * (size_t)h * 4);

    HFONT font = CreateFontW(-19, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        GB2312_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY, FF_DONTCARE | DEFAULT_PITCH, L"Microsoft YaHei");
    HFONT oldFont = (HFONT)SelectObject(memDC, font);
    SetBkMode(memDC, TRANSPARENT);
    SetTextColor(memDC, RGB(255, 255, 255));
    RECT rc = { 4, 0, w, h };
    DrawTextW(memDC, text, -1, &rc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    unsigned char *rgba = (unsigned char *)malloc((size_t)w * (size_t)h * 4);
    for (int i = 0; i < w * h; ++i) {
        unsigned char a = bits[i * 4 + 1];
        rgba[i * 4 + 0] = 232; rgba[i * 4 + 1] = 238; rgba[i * 4 + 2] = 248;
        rgba[i * 4 + 3] = a;
    }
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);

    free(rgba);
    SelectObject(memDC, oldFont); DeleteObject(font);
    SelectObject(memDC, oldBmp); DeleteObject(bmp); DeleteDC(memDC);
    return tex;
}

static void drawChineseLabel(const wchar_t *text, int x, int y, int w, int h, int darkText)
{
    GLuint tex = 0;
    int key = darkText ? 1 : 0;
    for (int i = 0; i < g_labelCount; ++i) {
        if (wcscmp(g_labels[i].text, text) == 0 && g_labels[i].tex) {
            tex = g_labels[i].tex;
            break;
        }
    }
    (void)key;
    if (!tex) {
        if (g_labelCount >= MAX_LABELS) return;
        tex = createChineseLabel(text, w, h);
        g_labels[g_labelCount].text = _wcsdup(text);
        g_labels[g_labelCount].tex = tex;
        ++g_labelCount;
    }
    glMatrixMode(GL_PROJECTION);
    glPushMatrix(); glLoadIdentity();
    glOrtho(0, g_width, 0, g_height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix(); glLoadIdentity();

    glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D); glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBindTexture(GL_TEXTURE_2D, tex);
    if (darkText) glColor4f(0.12f, 0.18f, 0.24f, 0.92f);
    else          glColor4f(1, 1, 1, 0.92f);
    float fx = (float)x, fy = (float)y;
    glBegin(GL_QUADS);
        glTexCoord2f(0, 1); glVertex2f(fx, fy);
        glTexCoord2f(1, 1); glVertex2f(fx + w, fy);
        glTexCoord2f(1, 0); glVertex2f(fx + w, fy + h);
        glTexCoord2f(0, 0); glVertex2f(fx, fy + h);
    glEnd();
    glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

/* ================= 相机与场景绘制 ================= */
static void getForwardVector(float out[3])
{
    float yaw = g_camYaw * (float)(M_PI / 180.0);
    float pitch = g_camPitch * (float)(M_PI / 180.0);
    out[0] = sinf(yaw) * cosf(pitch);
    out[1] = sinf(pitch);
    out[2] = -cosf(yaw) * cosf(pitch);
}

static void applyCamera(void)
{
    if (!g_roamMode) {
        float yaw = g_orbitYaw * (float)(M_PI / 180.0);
        float pitch = g_orbitPitch * (float)(M_PI / 180.0);
        float cx = g_orbitTarget[0] + g_orbitDist * cosf(pitch) * sinf(yaw);
        float cy = g_orbitTarget[1] + g_orbitDist * sinf(pitch);
        float cz = g_orbitTarget[2] + g_orbitDist * cosf(pitch) * cosf(yaw);
        gluLookAt(cx, cy, cz,
                  g_orbitTarget[0], g_orbitTarget[1], g_orbitTarget[2],
                  0.0, 1.0, 0.0);
    } else {
        float fwd[3]; getForwardVector(fwd);
        gluLookAt(g_camPos[0], g_camPos[1], g_camPos[2],
                  g_camPos[0] + fwd[0], g_camPos[1] + fwd[1], g_camPos[2] + fwd[2],
                  0.0, 1.0, 0.0);
    }
}

static void switchViewMode(int toRoam)
{
    if (toRoam == g_roamMode) return;
    if (toRoam) {
        float yaw = g_orbitYaw * (float)(M_PI / 180.0);
        float pitch = g_orbitPitch * (float)(M_PI / 180.0);
        g_camPos[0] = g_orbitTarget[0] + g_orbitDist * cosf(pitch) * sinf(yaw);
        g_camPos[1] = g_orbitTarget[1] + g_orbitDist * sinf(pitch);
        g_camPos[2] = g_orbitTarget[2] + g_orbitDist * cosf(pitch) * cosf(yaw);
        float dx = g_orbitTarget[0] - g_camPos[0];
        float dy = g_orbitTarget[1] - g_camPos[1];
        float dz = g_orbitTarget[2] - g_camPos[2];
        float horiz = sqrtf(dx*dx + dz*dz);
        g_camYaw = atan2f(dx, -dz) * (180.0f / (float)M_PI);
        g_camPitch = atan2f(dy, horiz) * (180.0f / (float)M_PI);
        g_roamMode = 1;
    } else {
        float dx = g_camPos[0] - g_orbitTarget[0];
        float dy = g_camPos[1] - g_orbitTarget[1];
        float dz = g_camPos[2] - g_orbitTarget[2];
        float dist = sqrtf(dx*dx + dy*dy + dz*dz);
        if (dist < 1.0f) dist = 1.0f;
        g_orbitDist = dist;
        g_orbitPitch = asinf(dy / dist) * (180.0f / (float)M_PI);
        g_orbitYaw = atan2f(dx, dz) * (180.0f / (float)M_PI);
        g_roamMode = 0;
    }
}

static void drawSkyDome(void)
{
    /* 干净浅蓝棚拍背景（参考展示图配色） */
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix(); glLoadIdentity();
    glOrtho(0, g_width, 0, g_height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix(); glLoadIdentity();
    glBegin(GL_QUADS);
        glColor3f(0.80f, 0.88f, 0.93f); glVertex2f(0, g_height);
        glColor3f(0.80f, 0.88f, 0.93f); glVertex2f(g_width, g_height);
        glColor3f(0.84f, 0.90f, 0.94f); glVertex2f(g_width, 0);
        glColor3f(0.84f, 0.90f, 0.94f); glVertex2f(0, 0);
    glEnd();
    glPopMatrix();
    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_DEPTH_TEST);
}

static void drawGroundAndShadow(void) { (void)g_groundY; }

static int g_showHud = 0;

static void drawLightMarkers(void)
{
    if (!g_showHud) return;
    glDisable(GL_LIGHTING);
    GLUquadric *q = gluNewQuadric();
    for (int i = 0; i < 3; ++i) {
        glPushMatrix();
        glTranslatef(g_lights[i].pos[0], g_lights[i].pos[1], g_lights[i].pos[2]);
        if (g_lights[i].enabled) {
            glColor3fv(g_lights[i].color);
            gluSphere(q, 0.13, 16, 12);
            /* 光晕 */
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            glColor4f(g_lights[i].color[0] * 0.45f, g_lights[i].color[1] * 0.45f,
                      g_lights[i].color[2] * 0.45f, 0.28f);
            gluSphere(q, 0.30, 12, 8);
            glDisable(GL_BLEND);
        } else {
            glColor3f(0.20f, 0.22f, 0.26f);
            gluSphere(q, 0.09, 10, 8);
        }
        glPopMatrix();
    }
    gluDeleteQuadric(q);
}

static void applyMaterialsToShader(void)
{
    GLfloat viewPos[9], colors[9], on[3];
    GLfloat mv[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, mv);
    for (int i = 0; i < 3; ++i) {
        float x = g_lights[i].pos[0], y = g_lights[i].pos[1], z = g_lights[i].pos[2];
        viewPos[i*3+0] = mv[0]*x + mv[4]*y + mv[8]*z  + mv[12];
        viewPos[i*3+1] = mv[1]*x + mv[5]*y + mv[9]*z  + mv[13];
        viewPos[i*3+2] = mv[2]*x + mv[6]*y + mv[10]*z + mv[14];
        colors[i*3+0] = g_lights[i].color[0];
        colors[i*3+1] = g_lights[i].color[1];
        colors[i*3+2] = g_lights[i].color[2];
        on[i] = g_lights[i].enabled ? 1.0f : 0.0f;
    }
    pglUseProgram(g_shaderProgram);
    pglUniform3fv(g_uLightPosView, 3, viewPos);
    pglUniform3fv(g_uLightColor, 3, colors);
    pglUniform1fv(g_uLightOn, 3, on);
    pglUniform3fv(g_uTint, 1, g_tintColors[g_colorTint]);
    pglUniform1f(g_uFogDensity, 0.018f);
    pglUniform1i(g_uTexture, 0);
    pglUniform1f(g_uPulseTime, g_pulseTime);
}

static void renderScene(void)
{
    if (g_width <= 0 || g_height <= 0) return;
    glViewport(0, 0, g_width, g_height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    drawSkyDome();

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(42.0, (double)g_width / (double)g_height, 0.05, 200.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    applyCamera();

    if (g_showHud) {
        drawGroundAndShadow();
        drawLightMarkers();
    }

    if (g_model.groupCount > 0) {
        if (g_shaderReady) {
            applyMaterialsToShader();
        } else {
            /* 固定管线后备 */
            for (int i = 0; i < 3; ++i) {
                GLfloat lp[] = { g_lights[i].pos[0], g_lights[i].pos[1], g_lights[i].pos[2], 1.0f };
                GLfloat lc[] = { g_lights[i].color[0], g_lights[i].color[1], g_lights[i].color[2], 1.0f };
                GLenum li = (GLenum)(GL_LIGHT0 + i);
                glLightfv(li, GL_POSITION, lp);
                glLightfv(li, GL_DIFFUSE, lc);
                if (g_lights[i].enabled) glEnable(li);
                else glDisable(li);
            }
            glEnable(GL_LIGHTING);
            glEnable(GL_COLOR_MATERIAL);
            glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
        }

        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_NORMAL_ARRAY);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        if (g_shaderReady) pglActiveTexture(GL_TEXTURE0);
        /* 两遍绘制：先不透明材质，再半透明材质（玻璃、晶体） */
        for (int pass = 0; pass < 2; ++pass) {
            if (pass == 1) {
                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                glDepthMask(GL_FALSE);
            }
            for (int g = 0; g < g_model.groupCount; ++g) {
                MeshGroup *mg = &g_model.groups[g];
                Material mt = (mg->matIndex >= 0 && mg->matIndex < g_model.matCount)
                    ? g_model.mats[mg->matIndex] : g_model.mats[0];
                int isTransparent = (mt.alpha < 0.999f);
                if ((pass == 0 && isTransparent) || (pass == 1 && !isTransparent)) {
                    continue;
                }
                if (g_shaderReady) {
                    pglUniform3fv(g_uBaseColor, 1, mt.kd);
                    pglUniform3fv(g_uSpecColor, 1, mt.ks);
                    pglUniform1f(g_uShininess, mt.shininess);
                    pglUniform3fv(g_uEmissive, 1, mt.ke);
                    pglUniform1f(g_uAlpha, mt.alpha);
                    pglUniform1f(g_uPulse, mt.pulse);
                    if (mt.texId) {
                        pglUniform1i(g_uUseTexture, 1);
                        glBindTexture(GL_TEXTURE_2D, mt.texId);
                        if (g_colorTint == 0) {
                            /* 贴图自带色彩，基色置白避免二次着色 */
                            GLfloat white[3] = { 1.0f, 1.0f, 1.0f };
                            pglUniform3fv(g_uBaseColor, 1, white);
                        }
                    } else {
                        pglUniform1i(g_uUseTexture, 0);
                        glBindTexture(GL_TEXTURE_2D, 0);
                    }
                } else {
                    glColor4f(mt.kd[0], mt.kd[1], mt.kd[2], mt.alpha);
                    if (mt.texId) {
                        glEnable(GL_TEXTURE_2D);
                        glBindTexture(GL_TEXTURE_2D, mt.texId);
                    } else {
                        glDisable(GL_TEXTURE_2D);
                    }
                }
                glVertexPointer(3, GL_FLOAT, sizeof(RenderVertex), &mg->verts[0].px);
                glNormalPointer(GL_FLOAT, sizeof(RenderVertex), &mg->verts[0].nx);
                glTexCoordPointer(2, GL_FLOAT, sizeof(RenderVertex), &mg->verts[0].u);
                glDrawArrays(GL_TRIANGLES, 0, mg->count);
            }
        }
        if (g_shaderReady) {
            pglUniform1f(g_uAlpha, 1.0f);
            pglUniform1f(g_uPulse, 0.0f);
        }
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glDisableClientState(GL_TEXTURE_COORD_ARRAY);
        glDisableClientState(GL_VERTEX_ARRAY);
        glDisableClientState(GL_NORMAL_ARRAY);
        glBindTexture(GL_TEXTURE_2D, 0);
        if (g_shaderReady) pglUseProgram(0);
        else glDisable(GL_LIGHTING);
    }

    if (!g_showHud) {
        SwapBuffers(g_hdc);
        return;
    }
    wchar_t buf[256], num[64];
    wcscpy(buf, L"模型：");
    wcscat(buf, (g_builtinIndex < g_builtinCount) ? g_builtinNames[g_builtinIndex] : L"外部模型文件");
    wcscat(buf, L"    顶点数：");
    swprintf(num, 64, L"%d", g_model.totalVerts);
    wcscat(buf, num);
    drawChineseLabel(buf, 18, g_height - 38, 620, 32, 1);

    wcscpy(buf, L"浏览方式：");
    wcscat(buf, g_roamMode ? L"以视点为中心的场景漫游" : L"以模型为中心的平移旋转缩放");
    wcscat(buf, L"    （Tab 键切换）");
    drawChineseLabel(buf, 18, g_height - 72, 600, 32, 1);

    wcscpy(buf, L"光源：主光 ");
    wcscat(buf, g_lights[0].enabled ? L"开" : L"关");
    wcscat(buf, L"    补光 ");
    wcscat(buf, g_lights[1].enabled ? L"开" : L"关");
    wcscat(buf, L"    轮廓光 ");
    wcscat(buf, g_lights[2].enabled ? L"开" : L"关");
    wcscat(buf, L"    （数字键 1 / 2 / 3 开关）");
    drawChineseLabel(buf, 18, g_height - 106, 640, 32, 1);

    if (g_roamMode) {
        drawChineseLabel(L"漫游：左键转向，右键平移，滚轮前后，WASD 移动，Q / E 升降", 18, 14, 740, 32, 1);
    } else {
        drawChineseLabel(L"环绕：左键旋转，右键平移，滚轮缩放；M 换模型，O 打开，C 换配色，R 重置", 18, 14, 800, 32, 1);
    }
    SwapBuffers(g_hdc);
}

/* ================= 初始化与消息 ================= */
static int initOpenGL(HWND hwnd)
{
    PIXELFORMATDESCRIPTOR pfd;
    ZeroMemory(&pfd, sizeof(pfd));
    pfd.nSize = sizeof(pfd); pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32; pfd.cDepthBits = 24;
    pfd.iLayerType = PFD_MAIN_PLANE;

    g_hdc = GetDC(hwnd);
    if (!g_hdc) return -1;
    int pf = ChoosePixelFormat(g_hdc, &pfd);
    if (pf == 0 || !SetPixelFormat(g_hdc, pf, &pfd)) return -1;
    g_hglrc = wglCreateContext(g_hdc);
    if (!g_hglrc || !wglMakeCurrent(g_hdc, g_hglrc)) return -1;

    glClearColor(0.86f, 0.91f, 0.95f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glShadeModel(GL_SMOOTH);
    glEnable(GL_NORMALIZE);
    glClearDepth(1.0);
    glEnable(GL_MULTISAMPLE);

    initShaders();
    if (!loadModelFile(g_builtinFiles[0], &g_model)) {
        MessageBoxW(hwnd, L"无法加载默认模型 models/pavilion.obj", L"错误", MB_OK);
    }
    return 0;
}

static void cleanupOpenGL(void)
{
    freeModel(&g_model);
    free(g_mtlLib); g_mtlLib = NULL; g_mtlCount = 0;
    for (int i = 0; i < g_labelCount; ++i) {
        if (g_labels[i].tex) glDeleteTextures(1, &g_labels[i].tex);
        free(g_labels[i].text);
    }
    g_labelCount = 0;
    if (g_shaderProgram && pglDeleteProgram) pglDeleteProgram(g_shaderProgram);
    if (g_hglrc) { wglMakeCurrent(NULL, NULL); wglDeleteContext(g_hglrc); g_hglrc = NULL; }
    if (g_hdc && g_hwnd) { ReleaseDC(g_hwnd, g_hdc); g_hdc = NULL; }
}

static void updateWindowTitleText(void)
{
    const wchar_t *names[] = { L"埃菲尔铁塔（OBJ + MTL）", L"摩天轮（OBJ + MTL）", L"圆顶凉亭（OBJ + MTL）" };
    wchar_t title[256];
    if (g_builtinIndex < 3) {
        wcscpy(title, names[g_builtinIndex]);
        wcscat(title, L" - 按 M 切换模型，Tab 切换浏览，H 开关提示");
    } else {
        wcscpy(title, L"外部模型 - 按 M 切换模型，Tab 切换浏览，H 开关提示");
    }
    SetWindowTextW(g_hwnd, title);
}

static void switchBuiltinModel(int index)
{
    Model temp;
    memset(&temp, 0, sizeof(temp));
    if (loadModelFile(g_builtinFiles[index], &temp)) {
        freeModel(&g_model);
        g_model = temp;
        g_builtinIndex = index;
        /* 为每个模型适配最佳初始视角与观察距离 */
        g_orbitYaw = 30.0f; g_orbitPitch = 12.0f; g_orbitDist = 9.2f;
        g_orbitTarget[0] = 0.0f; g_orbitTarget[1] = 0.0f; g_orbitTarget[2] = 0.0f;
        updateWindowTitleText();
    } else {
        freeModel(&temp);
    }
}

static void openModelDialog(void)
{
    wchar_t file[MAX_PATH] = { 0 };
    OPENFILENAMEW ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hwnd;
    ofn.lpstrFilter = L"三维模型文件 (*.obj;*.stl)\0*.obj;*.stl\0OBJ 模型 (*.obj)\0*.obj\0STL 模型 (*.stl)\0*.stl\0所有文件 (*.*)\0*.*\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) {
        char ansiPath[MAX_PATH];
        WideCharToMultiByte(CP_ACP, 0, file, -1, ansiPath, MAX_PATH, NULL, NULL);
        Model temp;
        memset(&temp, 0, sizeof(temp));
        if (loadModelFile(ansiPath, &temp)) {
            wchar_t msg[512];
            swprintf(msg, 512, L"已加载模型：%s\n顶点数：%d\n材质组数：%d", file, temp.totalVerts, temp.groupCount);
            MessageBoxW(g_hwnd, msg, L"加载成功", MB_OK);
            freeModel(&g_model);
            g_model = temp;
            g_builtinIndex = 99;
        } else {
            MessageBoxW(g_hwnd, L"模型加载失败，仅支持 OBJ 与 STL 格式", L"错误", MB_OK);
            freeModel(&temp);
        }
    }
}

static LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_SIZE:
        g_width = LOWORD(lParam); g_height = HIWORD(lParam);
        return 0;

    case WM_LBUTTONDOWN:
        g_dragLeft = 1; g_lastX = GET_X_LPARAM(lParam); g_lastY = GET_Y_LPARAM(lParam);
        SetCapture(hwnd); return 0;
    case WM_LBUTTONUP:
        g_dragLeft = 0; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN:
        g_dragRight = 1; g_lastX = GET_X_LPARAM(lParam); g_lastY = GET_Y_LPARAM(lParam);
        SetCapture(hwnd); return 0;
    case WM_RBUTTONUP:
        g_dragRight = 0; ReleaseCapture(); return 0;

    case WM_MOUSEMOVE:
        if (g_dragLeft || g_dragRight) {
            int x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);
            int dx = x - g_lastX, dy = y - g_lastY;
            g_lastX = x; g_lastY = y;
            if (!g_roamMode) {
                if (g_dragLeft) {
                    g_orbitYaw += dx * 0.45f;
                    g_orbitPitch -= dy * 0.40f;
                    if (g_orbitPitch > 85.0f) g_orbitPitch = 85.0f;
                    if (g_orbitPitch < -85.0f) g_orbitPitch = -85.0f;
                } else if (g_dragRight) {
                    float yaw = g_orbitYaw * (float)(M_PI / 180.0);
                    float factor = g_orbitDist * 0.0022f;
                    g_orbitTarget[0] -= (cosf(yaw) * dx + sinf(yaw) * dy * 0.3f) * factor;
                    g_orbitTarget[1] += dy * factor;
                    g_orbitTarget[2] += (sinf(yaw) * dx - cosf(yaw) * dy * 0.3f) * factor;
                }
            } else if (g_dragLeft) {
                g_camYaw += dx * 0.30f;
                g_camPitch -= dy * 0.30f;
                if (g_camPitch > 85.0f) g_camPitch = 85.0f;
                if (g_camPitch < -85.0f) g_camPitch = -85.0f;
            } else if (g_dragRight) {
                float yaw = g_camYaw * (float)(M_PI / 180.0);
                float rx = cosf(yaw), rz = sinf(yaw);
                float step = 0.010f * (g_orbitDist > 1.8f ? g_orbitDist : 1.8f);
                g_camPos[0] -= rx * dx * step;
                g_camPos[2] -= rz * dx * step;
                g_camPos[1] += dy * step;
            }
        }
        return 0;

    case WM_MOUSEWHEEL: {
        short delta = GET_WHEEL_DELTA_WPARAM(wParam);
        if (!g_roamMode) {
            g_orbitDist -= (float)delta / 260.0f;
            if (g_orbitDist < 2.2f) g_orbitDist = 2.2f;
            if (g_orbitDist > 28.0f) g_orbitDist = 28.0f;
        } else {
            float fwd[3]; getForwardVector(fwd);
            float step = (float)delta / 120.0f * 0.45f;
            g_camPos[0] += fwd[0] * step;
            g_camPos[1] += fwd[1] * step;
            g_camPos[2] += fwd[2] * step;
        }
        return 0;
    }

    case WM_KEYDOWN:
        g_keys[wParam & 0xFF] = 1;
        switch (wParam) {
        case VK_ESCAPE: PostQuitMessage(0); break;
        case VK_TAB: switchViewMode(!g_roamMode); break;
        case '1': g_lights[0].enabled = !g_lights[0].enabled; break;
        case '2': g_lights[1].enabled = !g_lights[1].enabled; break;
        case '3': g_lights[2].enabled = !g_lights[2].enabled; break;
        case 'C': g_colorTint = (g_colorTint + 1) % 4; break;
        case 'H': g_showHud = !g_showHud; break;
        case 'O': openModelDialog(); break;
        case 'M': switchBuiltinModel((g_builtinIndex + 1) % g_builtinCount); break;
        case 'R':
            g_orbitYaw = 36.0f; g_orbitPitch = 22.0f; g_orbitDist = 8.2f;
            g_orbitTarget[0] = 0.0f; g_orbitTarget[1] = 0.15f; g_orbitTarget[2] = 0.0f;
            g_camPos[0] = 0.0f; g_camPos[1] = 1.8f; g_camPos[2] = 7.5f;
            g_camYaw = 0.0f; g_camPitch = -12.0f;
            for (int i = 0; i < 3; ++i) g_lights[i].enabled = 1;
            break;
        default: break;
        }
        return 0;

    case WM_KEYUP:
        g_keys[wParam & 0xFF] = 0;
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
}

static void updateRoamMovement(float dt)
{
    if (!g_roamMode) return;
    float fwd[3]; getForwardVector(fwd);
    float yaw = g_camYaw * (float)(M_PI / 180.0);
    float right[3] = { cosf(yaw), 0.0f, sinf(yaw) };
    float step = g_roamSpeed * dt;
    if (g_keys['W'] || g_keys[VK_UP]) {
        g_camPos[0] += fwd[0]*step; g_camPos[1] += fwd[1]*step; g_camPos[2] += fwd[2]*step;
    }
    if (g_keys['S'] || g_keys[VK_DOWN]) {
        g_camPos[0] -= fwd[0]*step; g_camPos[1] -= fwd[1]*step; g_camPos[2] -= fwd[2]*step;
    }
    if (g_keys['A'] || g_keys[VK_LEFT]) { g_camPos[0] -= right[0]*step; g_camPos[2] -= right[2]*step; }
    if (g_keys['D'] || g_keys[VK_RIGHT]) { g_camPos[0] += right[0]*step; g_camPos[2] += right[2]*step; }
    if (g_keys['Q']) g_camPos[1] -= step;
    if (g_keys['E']) g_camPos[1] += step;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    (void)hPrevInstance; (void)lpCmdLine;
    const char *className = "HW3_ModelViewer";
    WNDCLASSA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.style = CS_OWNDC; wc.lpfnWndProc = windowProc;
    wc.hInstance = hInstance; wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = className;
    if (!RegisterClassA(&wc)) return -1;

    RECT rect = { 0, 0, g_width, g_height };
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
    g_hwnd = CreateWindowA(className, "第三次作业 - 复杂三维模型显示", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top,
        NULL, NULL, hInstance, NULL);
    if (!g_hwnd) return -1;

    if (initOpenGL(g_hwnd) != 0) {
        cleanupOpenGL(); DestroyWindow(g_hwnd); return -1;
    }
    updateWindowTitleText();
    ShowWindow(g_hwnd, nCmdShow);
    UpdateWindow(g_hwnd);

    DWORD lastTick = GetTickCount();
    MSG msg;
    int running = 1;
    while (running) {
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) { running = 0; break; }
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        DWORD now = GetTickCount();
        float dt = (float)(now - lastTick) / 1000.0f;
        lastTick = now;
        g_pulseTime += dt;
        updateRoamMovement(dt);
        renderScene();
        Sleep(10);
    }
    cleanupOpenGL();
    return 0;
}
