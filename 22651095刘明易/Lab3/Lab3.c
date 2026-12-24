// gcc -std=c11 -O2 Lab3.c -o Lab3.exe -mwindows -lopengl32 -lglu32 -lgdi32 -luser32 -lshell32
#define TITLE "OBJ Viewer"
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <GL/gl.h>
#include <GL/glext.h>
static void drop(HDROP h);
#include <GL/gl.h>
#include <GL/glu.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int width = 1280, height = 720, paused, drag, mx, my;
static double yaw, pitch = .22, zoom = 1, t;
static const double pi = 3.141592653589793;
static GLuint font;
static void setup(void), draw(void), key(int k);

static void overlay(void) {
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_LIGHTING);
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  gluOrtho2D(0, width, height, 0);
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
}
static void text(int x, int y, const char *str) {
  glColor3f(.77f, .97f, 1);
  glRasterPos2i(x, y);
  glListBase(font);
  glCallLists((GLsizei)strlen(str), GL_UNSIGNED_BYTE, str);
}
static LRESULT CALLBACK events(HWND w, UINT msg, WPARAM k, LPARAM l) {
  int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
  switch (msg) {
  case WM_DROPFILES:
    drop((HDROP)k);
    return 0;
  case WM_CLOSE:
    PostQuitMessage(0);
    return 0;
  case WM_SIZE:
    width = LOWORD(l);
    height = HIWORD(l);
    return 0;
  case WM_KEYDOWN:
    if (l & (1L << 30))
      return 0;
    if (k == VK_ESCAPE)
      PostQuitMessage(0);
    if (k == VK_SPACE)
      paused = !paused;
    if (k == 'R') {
      t = 0;
      zoom = 1;
      pitch = .22;
      paused = 0;
    }
    key((int)k);
    return 0;
  case WM_LBUTTONDOWN:
    mx = x;
    my = y;
    drag = 1;
    SetCapture(w);
    return 0;
  case WM_MOUSEMOVE:
    if (drag && (x != mx || y != my)) {
      yaw -= (x - mx) * .006;
      pitch = fmax(-1.49, fmin(1.49, pitch + (y - my) * .006));
      mx = x;
      my = y;
    }
    return 0;
  case WM_LBUTTONUP:

    drag = 0;
    ReleaseCapture();
    return 0;
  case WM_CAPTURECHANGED:
    drag = 0;
    return 0;
  case WM_MOUSEWHEEL:
    zoom =
        fmax(.24, fmin(4, zoom * pow(.89, GET_WHEEL_DELTA_WPARAM(k) / 120.)));
    return 0;
  }
  return DefWindowProcA(w, msg, k, l);
}

typedef struct {
  double x, y, z;
} V;
typedef struct {
  V a, b, c, n, color;
} Face;
typedef struct {
  char name[128];
  V color;
} Material;
static V add(V a, V b) { return (V){a.x + b.x, a.y + b.y, a.z + b.z}; }
static V mul(V v, double s) { return (V){v.x * s, v.y * s, v.z * s}; }
static V sub(V a, V b) { return add(a, mul(b, -1)); }
static V cross(V a, V b) {
  return (V){a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
             a.x * b.y - a.y * b.x};
}
static double length(V a) { return sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }
static Face *mesh;
static int count, vertices, lights[3] = {1, 1, 1}, walk, wire;
static V center, eye;
static char status[160];
static GLuint program;
static void fail(const char *why) {
  MessageBoxA(NULL, why, TITLE, MB_ICONERROR);
  exit(5);
}

// 内置四旋翼由六圈截面的旋转体组成，生成后与外部文件共用 OBJ 解析器。
typedef struct {
  const char *material;
  double x, y, z, r, h, stretch, angle;
  int horizontal;
} Part;
static const Part parts[] = {
    {"shell", 0, 0, 0, 0.76, 0.28, 1.48, 0, 0},
    {"rubber", 0, 0.25, 0, 0.57, 0.13, 1.45, 0, 0},
    {"amber", 0, 0.395, 0, 0.12, 0.018, 3, 0, 0},
    {"metal", 0, 0.41, -0.27, 0.09, 0.01, 0.14, 0, 0},
    {"metal", 0, 0.41, -0.18, 0.09, 0.01, 0.14, 0, 0},
    {"metal", 0, 0.41, -0.09, 0.09, 0.01, 0.14, 0, 0},
    {"metal", 0, 0.41, 0, 0.09, 0.01, 0.14, 0, 0},
    {"metal", 0, 0.41, 0.09, 0.09, 0.01, 0.14, 0, 0},
    {"metal", 0, 0.41, 0.18, 0.09, 0.01, 0.14, 0, 0},
    {"metal", 0, 0.41, 0.27, 0.09, 0.01, 0.14, 0, 0},
    {"rubber", 0, -0.25, 0.93, 0.37, 0.3, 1, 0, 1},
    {"metal", 0, -0.25, 1.23, 0.29, 0.04, 1, 0, 1},
    {"rubber", 0, -0.25, 1.286, 0.242, 0.04, 1, 0, 1},
    {"blue", 0, -0.25, 1.342, 0.194, 0.04, 1, 0, 1},
    {"glass", 0, -0.25, 1.398, 0.146, 0.04, 1, 0, 1},
    {"rubber", -0.57, -0.54, 0, 0.064, 0.34, 1, 0, 0},
    {"metal", -0.57, -0.85, 0, 0.07, 0.75, 1, 0, 1},
    {"metal", -0.925, 0, -0.79, 1.29, 0.12, 0.115, -2.434749705, 0},
    {"rubber", -1.85, 0, -1.58, 0.245, 0.21, 1, 0, 0},
    {"blue", -1.85, 0.08, -1.58, 0.255, 0.064, 1, 0, 0},
    {"metal", -1.85, 0.23, -1.58, 0.177, 0.074, 1, 0, 0},
    {"rubber", -1.85, 0.34, -1.58, 0.135, 0.095, 1, 0, 0},
    {"rubber", -1.978762221, 0.33, -2.186481896, 0.61, 0.023, 0.19, -1.78, 0},
    {"amber", -2.084679532, 0.33, -2.685362166, 0.091, 0.024, 0.69, -1.78, 0},
    {"rubber", -1.26039016, 0.33, -1.388270406, 0.61, 0.023, 0.19, 0.3143951024,
     0},
    {"amber", -0.7753885182, 0.33, -1.230557353, 0.091, 0.024, 0.69,
     0.3143951024, 0},
    {"rubber", -2.310847619, 0.33, -1.165247697, 0.61, 0.023, 0.19, 2.408790205,
     0},
    {"amber", -2.68993195, 0.33, -0.8240804809, 0.091, 0.024, 0.69, 2.408790205,
     0},
    {"metal", -0.925, 0, 0.79, 1.29, 0.12, 0.115, 2.434749705, 0},
    {"rubber", -1.85, 0, 1.58, 0.245, 0.21, 1, 0, 0},
    {"amber", -1.85, 0.08, 1.58, 0.255, 0.064, 1, 0, 0},
    {"metal", -1.85, 0.23, 1.58, 0.177, 0.074, 1, 0, 0},
    {"rubber", -1.85, 0.34, 1.58, 0.135, 0.095, 1, 0, 0},
    {"rubber", -1.244943581, 0.33, 1.444697634, 0.61, 0.023, 0.19, -0.22, 0},
    {"amber", -0.7472358823, 0.33, 1.333400526, 0.091, 0.024, 0.69, -0.22, 0},
    {"rubber", -2.035352923, 0.33, 2.171645412, 0.61, 0.023, 0.19, 1.874395102,
     0},
    {"amber", -2.18782065, 0.33, 2.658321477, 0.091, 0.024, 0.69, 1.874395102,
     0},
    {"rubber", -2.269703496, 0.33, 1.123656954, 0.61, 0.023, 0.19, 3.968790205,
     0},
    {"amber", -2.614943468, 0.33, 0.7482779967, 0.091, 0.024, 0.69, 3.968790205,
     0},
    {"rubber", 0.57, -0.54, 0, 0.064, 0.34, 1, 0, 0},
    {"metal", 0.57, -0.85, 0, 0.07, 0.75, 1, 0, 1},
    {"metal", 0.925, 0, -0.79, 1.29, 0.12, 0.115, -0.7068429481, 0},
    {"rubber", 1.85, 0, -1.58, 0.245, 0.21, 1, 0, 0},
    {"blue", 1.85, 0.08, -1.58, 0.255, 0.064, 1, 0, 0},
    {"metal", 1.85, 0.23, -1.58, 0.177, 0.074, 1, 0, 0},
    {"rubber", 1.85, 0.34, -1.58, 0.135, 0.095, 1, 0, 0},
    {"rubber", 2.455056419, 0.33, -1.444697634, 0.61, 0.023, 0.19, 0.22, 0},
    {"amber", 2.952764118, 0.33, -1.333400526, 0.091, 0.024, 0.69, 0.22, 0},
    {"rubber", 1.430296504, 0.33, -1.123656954, 0.61, 0.023, 0.19, 2.314395102,
     0},
    {"amber", 1.085056532, 0.33, -0.7482779967, 0.091, 0.024, 0.69, 2.314395102,
     0},
    {"rubber", 1.664647077, 0.33, -2.171645412, 0.61, 0.023, 0.19, 4.408790205,
     0},
    {"amber", 1.51217935, 0.33, -2.658321477, 0.091, 0.024, 0.69, 4.408790205,
     0},
    {"metal", 0.925, 0, 0.79, 1.29, 0.12, 0.115, 0.7068429481, 0},
    {"rubber", 1.85, 0, 1.58, 0.245, 0.21, 1, 0, 0},
    {"amber", 1.85, 0.08, 1.58, 0.255, 0.064, 1, 0, 0},
    {"metal", 1.85, 0.23, 1.58, 0.177, 0.074, 1, 0, 0},
    {"rubber", 1.85, 0.34, 1.58, 0.135, 0.095, 1, 0, 0},
    {"rubber", 1.721237779, 0.33, 2.186481896, 0.61, 0.023, 0.19, 1.78, 0},
    {"amber", 1.615320468, 0.33, 2.685362166, 0.091, 0.024, 0.69, 1.78, 0},
    {"rubber", 1.389152381, 0.33, 1.165247697, 0.61, 0.023, 0.19, 3.874395102,
     0},
    {"amber", 1.01006805, 0.33, 0.8240804809, 0.091, 0.024, 0.69, 3.874395102,
     0},
    {"rubber", 2.43960984, 0.33, 1.388270406, 0.61, 0.023, 0.19, 5.968790205,
     0},
    {"amber", 2.924611482, 0.33, 1.230557353, 0.091, 0.024, 0.69, 5.968790205,
     0}};
static Material defaults[] = {
    {"shell", {0.8745098039215686, 0.8980392156862745, 0.9333333333333333}},
    {"rubber", {0.09411764705882353, 0.13725490196078433, 0.1803921568627451}},
    {"blue", {0.1411764705882353, 0.6078431372549019, 0.8666666666666667}},
    {"glass", {0.09411764705882353, 0.34509803921568627, 0.5333333333333333}},
    {"metal", {0.4666666666666667, 0.5294117647058824, 0.6}},
    {"amber", {1.0, 0.4666666666666667, 0.12941176470588237}}};
static int sample(char *line, size_t cap, int index) {
  int id = index / 353, step = index % 353;
  if (id >= (int)(sizeof(parts) / sizeof(parts[0])))
    return 0;
  Part p = parts[id];
  if (!step)
    snprintf(line, cap, "usemtl %s", p.material);
  else if (step <= 192) {
    double heights[] = {-1, -1, -.8, .8, 1, 1},
           radii[] = {0, .93, 1, 1, .93, 0};
    int ring = (step - 1) / 32;
    double a = (step - 1) % 32 * pi / 16, r = p.r * radii[ring],
           y = p.h * heights[ring];
    double x = r * cos(a), z = r * sin(a) * p.stretch;
    double u = x * cos(p.angle) - z * sin(p.angle),
           v = x * sin(p.angle) + z * cos(p.angle);
    snprintf(line, cap, "v %.5f %.5f %.5f", p.x + u,
             p.y + (p.horizontal ? v : y), p.z + (p.horizontal ? y : v));
  } else {
    int k = step - 193, i = id * 192 + k + 1, j = k % 32 == 31 ? i - 31 : i + 1;
    if (p.horizontal)
      snprintf(line, cap, "f %d %d %d %d", j, j + 32, i + 32, i);
    else
      snprintf(line, cap, "f %d %d %d %d", i, i + 32, j + 32, j);
  }
  return 1;
}
// 只读取 OBJ 同目录下的材质库。
static int readMtl(const wchar_t *path, const char *filename, Material *pal) {
  if (!filename || strpbrk(filename, "/\\:"))
    return 0;
  wchar_t buf[2048];
  wcscpy(buf, path);
  for (wchar_t *ch = buf; *ch; ++ch)
    if (*ch == L'/')
      *ch = L'\\';
  wchar_t *base = wcsrchr(buf, L'\\');
  base = base ? base + 1 : buf;
  if (!MultiByteToWideChar(CP_UTF8, 0, filename, -1, base,
                           2048 - (int)(base - buf)))
    return 0;
  FILE *f = _wfopen(buf, L"rb");
  if (!f)
    return 0;
  char line[512], word[32], name[128];
  int n = 0;
  while (fgets(line, sizeof line, f)) {
    if (sscanf(line, "%31s", word) != 1)
      continue;
    if (!strcmp(word, "newmtl")) {
      if (n == 128)
        break;
      if (sscanf(line, "%*s %127s", name) == 1) {
        strcpy(pal[n].name, name);
        pal[n++].color = (V){1, 1, 1};
      }
    } else if (n && !strcmp(word, "Kd")) {
      V v;
      if (sscanf(line, "%*s %lf %lf %lf", &v.x, &v.y, &v.z) == 3)
        pal[n - 1].color = v;
    }
  }
  fclose(f);
  return n;
}
static int load(const wchar_t *path) {
  FILE *f = path ? _wfopen(path, L"rb") : NULL;
  if (path && !f)
    return 0;
  Material pal[128];
  int nm = 0;
  if (!path) {
    memcpy(pal, defaults, sizeof defaults);
    nm = sizeof defaults / sizeof defaults[0];
  }
  V *points = NULL, lo = {1e30, 1e30, 1e30}, hi = {-1e30, -1e30, -1e30},
    color = {1, 1, 1};
  Face *faces = NULL;
  int nv = 0, nf = 0, pc = 0, fc = 0, index = 0;
  char line[16384];
  const char *sep = " \t\r\n";
  while (f ? fgets(line, sizeof line, f) != NULL
           : sample(line, sizeof line, index++)) {
    if (f && !strchr(line, '\n') && !feof(f))
      goto bad;
    char *op = strtok(line, sep);
    if (!op)
      continue;
    if (!strcmp(op, "mtllib") && path)
      nm = readMtl(path, strtok(NULL, sep), pal);
    if (!strcmp(op, "usemtl")) {
      char *name = strtok(NULL, sep);
      color = (V){1, 1, 1};
      for (int i = 0; i < nm; i++)
        if (name && !strcmp(name, pal[i].name))
          color = pal[i].color;
    }
    if (!strcmp(op, "v")) {
      V v;
      double *c[] = {&v.x, &v.y, &v.z};
      for (int i = 0; i < 3; i++) {
        char *s = strtok(NULL, sep), *end;
        if (!s)
          goto bad;
        *c[i] = strtod(s, &end);
        if (end == s || *end || !isfinite(*c[i]) || fabs(*c[i]) > 1e25)
          goto bad;
      }
      if (nv == pc) {
        if (pc >= 4194304)
          goto bad;
        pc = pc ? pc * 2 : 1024;
        V *tmp = realloc(points, pc * sizeof(V));
        if (!tmp)
          goto bad;
        points = tmp;
      }
      points[nv++] = v;
      lo = (V){fmin(lo.x, v.x), fmin(lo.y, v.y), fmin(lo.z, v.z)};
      hi = (V){fmax(hi.x, v.x), fmax(hi.y, v.y), fmax(hi.z, v.z)};
    }
    if (!strcmp(op, "f")) {
      // 兼容 v/vt/vn 和负索引，以第一个顶点为扇心。
      V a = {0}, b = {0};
      int side = 0;
      char *s;
      while ((s = strtok(NULL, sep)) && *s != '#') {
        char *end;
        long k = strtol(s, &end, 10);
        if ((*end && *end != '/') || !k || k > nv || k < -nv)
          goto bad;
        V v = points[k < 0 ? nv + k : k - 1];
        if (side == 0)
          a = v;
        if (side >= 2) {
          V n = cross(sub(b, a), sub(v, a));
          double len = length(n);
          if (len > 1e-9) {
            if (nf == fc) {
              if (fc >= 2097152)
                goto bad;
              fc = fc ? fc * 2 : 1024;
              Face *tmp = realloc(faces, fc * sizeof(Face));
              if (!tmp)
                goto bad;
              faces = tmp;
            }
            faces[nf++] = (Face){a, b, v, mul(n, 1 / len), color};
          }
        }
        b = v;
        side++;
      }
      if (side < 3)
        goto bad;
    }
  }
  if (!nf || (f && ferror(f)))
    goto bad;
  V mid = mul(add(lo, hi), .5);
  double scale = 7 / length(sub(hi, lo));
  for (int i = 0; i < nf; i++) {
    Face *q = faces + i;
    q->a = mul(sub(q->a, mid), scale);
    q->b = mul(sub(q->b, mid), scale);
    q->c = mul(sub(q->c, mid), scale);
  }
  free(mesh);
  mesh = faces;
  vertices = nv;
  count = nf;
  free(points);
  if (f)
    fclose(f);
  snprintf(status, sizeof status, "%d vertices    %d triangles", nv, nf);
  return 1;
bad:
  free(faces);
  free(points);
  if (f)
    fclose(f);
  return 0;
}
static void drop(HDROP h) {
  wchar_t path[2048];
  UINT len = DragQueryFileW(h, 0, NULL, 0);
  if (len && len < 2048 && DragQueryFileW(h, 0, path, 2048) && load(path))
    key('R');
  else
    strcpy(status, "Invalid OBJ - previous mesh retained");
  DragFinish(h);
}
static PFNGLCREATESHADERPROC glCreateShader;
static PFNGLSHADERSOURCEPROC glShaderSource;
static PFNGLCOMPILESHADERPROC glCompileShader;
static PFNGLGETSHADERIVPROC glGetShaderiv;
static PFNGLGETSHADERINFOLOGPROC glGetShaderInfoLog;
static PFNGLATTACHSHADERPROC glAttachShader;
static PFNGLDELETESHADERPROC glDeleteShader;
static PFNGLCREATEPROGRAMPROC glCreateProgram;
static PFNGLLINKPROGRAMPROC glLinkProgram;
static PFNGLGETPROGRAMIVPROC glGetProgramiv;
static PFNGLGETUNIFORMLOCATIONPROC glGetUniformLocation;
static PFNGLUSEPROGRAMPROC glUseProgram;
static PFNGLUNIFORM3FPROC glUniform3f;
static const char vs[] = "#version 120\n"
                         " varying vec3 N,base,P;\n"
                         " void main(){\n"
                         " P=vec3(gl_ModelViewMatrix*gl_Vertex);\n"
                         " N=gl_NormalMatrix*gl_Normal;\n"
                         " base=gl_Color.rgb;\n"
                         " gl_Position=gl_ProjectionMatrix*vec4(P,1.);\n"
                         " }\n";
static const char fs[] =
    "#version 120\n"
    " varying vec3 N,base,P;\n"
    " uniform vec3 enabled;\n"
    " vec3 lamp(vec3 dir,vec3 power){\n"
    " vec3 l=normalize(dir),n=normalize(N),v=normalize(-P);\n"
    " float d=max(dot(n,l),0.);\n"
    " float spec=pow(max(dot(normalize(l+v),n),0.),36.);\n"
    " return power*(base*d+.32*spec);\n"
    " }\n"
    " void main(){\n"
    " vec3 rgb=base*.20;\n"
    " rgb+=enabled.x*lamp(vec3(-4,6,3),vec3(1.,.9,.78));\n"
    " rgb+=enabled.y*lamp(vec3(4,2,2),vec3(.35,.48,.58));\n"
    " rgb+=enabled.z*lamp(vec3(1,2,-4),vec3(.35,.6,.94));\n"
    " gl_FragColor=vec4(rgb,1.);\n"
    " }\n";
static void attach(GLenum kind, const char *src) {
  GLuint id = glCreateShader(kind);
  glShaderSource(id, 1, &src, NULL);
  glCompileShader(id);
  GLint ok;
  glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char why[1024];
    glGetShaderInfoLog(id, sizeof why, NULL, why);
    fail(why);
  }
  glAttachShader(program, id);
  glDeleteShader(id);
}
static void setup(void) {
  key('R');
  if (!load(NULL))
    fail("Sample model");
  glCreateShader = (PFNGLCREATESHADERPROC)wglGetProcAddress("glCreateShader");
  if (!glCreateShader)
    fail("Missing glCreateShader");
  glShaderSource = (PFNGLSHADERSOURCEPROC)wglGetProcAddress("glShaderSource");
  if (!glShaderSource)
    fail("Missing glShaderSource");
  glCompileShader =
      (PFNGLCOMPILESHADERPROC)wglGetProcAddress("glCompileShader");
  if (!glCompileShader)
    fail("Missing glCompileShader");
  glGetShaderiv = (PFNGLGETSHADERIVPROC)wglGetProcAddress("glGetShaderiv");
  if (!glGetShaderiv)
    fail("Missing glGetShaderiv");
  glGetShaderInfoLog =
      (PFNGLGETSHADERINFOLOGPROC)wglGetProcAddress("glGetShaderInfoLog");
  if (!glGetShaderInfoLog)
    fail("Missing glGetShaderInfoLog");
  glAttachShader = (PFNGLATTACHSHADERPROC)wglGetProcAddress("glAttachShader");
  if (!glAttachShader)
    fail("Missing glAttachShader");
  glDeleteShader = (PFNGLDELETESHADERPROC)wglGetProcAddress("glDeleteShader");
  if (!glDeleteShader)
    fail("Missing glDeleteShader");
  glCreateProgram =
      (PFNGLCREATEPROGRAMPROC)wglGetProcAddress("glCreateProgram");
  if (!glCreateProgram)
    fail("Missing glCreateProgram");
  glLinkProgram = (PFNGLLINKPROGRAMPROC)wglGetProcAddress("glLinkProgram");
  if (!glLinkProgram)
    fail("Missing glLinkProgram");
  glGetProgramiv = (PFNGLGETPROGRAMIVPROC)wglGetProcAddress("glGetProgramiv");
  if (!glGetProgramiv)
    fail("Missing glGetProgramiv");
  glGetUniformLocation =
      (PFNGLGETUNIFORMLOCATIONPROC)wglGetProcAddress("glGetUniformLocation");
  if (!glGetUniformLocation)
    fail("Missing glGetUniformLocation");
  glUseProgram = (PFNGLUSEPROGRAMPROC)wglGetProcAddress("glUseProgram");
  if (!glUseProgram)
    fail("Missing glUseProgram");
  glUniform3f = (PFNGLUNIFORM3FPROC)wglGetProcAddress("glUniform3f");
  if (!glUniform3f)
    fail("Missing glUniform3f");
  program = glCreateProgram();
  attach(GL_VERTEX_SHADER, vs);
  attach(GL_FRAGMENT_SHADER, fs);
  glLinkProgram(program);
  GLint ok;
  glGetProgramiv(program, GL_LINK_STATUS, &ok);
  if (!ok)
    fail("GLSL link failed");
}
static V back(void) {
  return (V){sin(yaw) * cos(pitch), sin(pitch), cos(yaw) * cos(pitch)};
}
static void key(int k) {
  if (k >= '1' && k <= '3')
    lights[k - '1'] ^= 1;
  if (k == 'L')
    wire = !wire;
  if (k == 'R') {
    center = (V){0};
    walk = wire = 0;
    zoom = 1;
    pitch = .49;
    yaw = .52;
    lights[0] = lights[1] = lights[2] = 1;
  }
  if (k == VK_TAB) {
    V offset = mul(back(), 8 * zoom);
    if (walk)
      center = sub(eye, offset);
    else
      eye = add(center, offset);
    walk = !walk;
  }
}
static int held(int k) { return (GetKeyState(k) & 0x8000) != 0; }
static void moveCamera(double dt) {
  V right = {cos(yaw), 0, -sin(yaw)}, up = cross(back(), right);
  if (walk) {
    V delta = add(mul(right, held('D') - held('A')),
                  mul(back(), held('S') - held('W')));
    delta.y += held('E') - held('Q');
    eye = add(eye, mul(delta, dt * 3));
  } else {
    V delta = add(mul(right, held(VK_RIGHT) - held(VK_LEFT)),
                  mul(up, held(VK_UP) - held(VK_DOWN)));
    center = add(center, mul(delta, dt * 3 * zoom));
  }
}
static void draw(void) {
  overlay();
  glBegin(GL_QUADS);
  glColor3f(.03, .065, .12);
  glVertex2i(0, 0);
  glVertex2i(width, 0);
  glColor3f(.16, .24, .32);
  glVertex2i(width, height);
  glVertex2i(0, height);
  glEnd();
  glEnable(GL_DEPTH_TEST);
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  gluPerspective(41, (double)width / height, .04, 200);
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
  V from = walk ? eye : add(center, mul(back(), 8 * zoom)),
    to = walk ? sub(eye, back()) : center;
  gluLookAt(from.x, from.y, from.z, to.x, to.y, to.z, 0, 1, 0);
  glRotated(8 * t, 0, 1, 0);
  glUseProgram(program);
  glUniform3f(glGetUniformLocation(program, "enabled"), lights[0], lights[1],
              lights[2]);
  glPolygonMode(GL_FRONT_AND_BACK, wire ? GL_LINE : GL_FILL);
  glBegin(GL_TRIANGLES);
  for (int i = 0; i < count; i++) {
    Face *f = mesh + i;
    glColor3d(f->color.x, f->color.y, f->color.z);
    glNormal3d(f->n.x, f->n.y, f->n.z);
    glVertex3d(f->a.x, f->a.y, f->a.z);
    glVertex3d(f->b.x, f->b.y, f->b.z);
    glVertex3d(f->c.x, f->c.y, f->c.z);
  }
  glEnd();
  glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
  glUseProgram(0);
  overlay();
  char line[128];
  snprintf(line, sizeof line, "%s    LIGHTS  %c %c %c    %s",
           walk ? "WALK" : "ORBIT", lights[0] ? '1' : '-',
           lights[1] ? '2' : '-', lights[2] ? '3' : '-',
           paused ? "PAUSED" : "");
  text(20, 32, line);
  text(20, 60, status);
  text(20, height - 20,
       walk ? "Tab: orbit    WASD: move    Q/E: height    Drag: look    L: "
              "wire    R: reset"
            : "Drop OBJ   Tab: walk   Arrows: pan   Drag / wheel   L: wire   "
              "Space: pause   R: reset");
}

int main(void) {
  WNDCLASSA wc = {0};
  wc.style = CS_OWNDC;
  wc.lpfnWndProc = events;
  wc.hInstance = GetModuleHandleA(NULL);
  wc.hCursor = LoadCursor(NULL, IDC_ARROW);
  wc.lpszClassName = "OpenGLLab";
  if (!RegisterClassA(&wc))
    return 1;
  HWND w =
      CreateWindowA(wc.lpszClassName, TITLE, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT,
                    CW_USEDEFAULT, 1280, 760, NULL, NULL, wc.hInstance, NULL);
  if (!w)
    return 1;
  HDC dc = GetDC(w);
  PIXELFORMATDESCRIPTOR pf = {0};
  pf.nSize = sizeof(pf);
  pf.nVersion = 1;
  pf.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
  pf.iPixelType = PFD_TYPE_RGBA;
  pf.cColorBits = 32;
  pf.cDepthBits = 24;
  int index = ChoosePixelFormat(dc, &pf);
  if (!index || !SetPixelFormat(dc, index, &pf))
    return 2;
  HGLRC context = wglCreateContext(dc);
  if (!context || !wglMakeCurrent(dc, context))
    return 3;
  HFONT face = CreateFontA(-21, 0, 0, 0, FW_NORMAL, 0, 0, 0, ANSI_CHARSET, 0, 0,
                           0, 0, "Consolas");
  HGDIOBJ prev = SelectObject(dc, face);
  font = glGenLists(128);
  if (!wglUseFontBitmapsA(dc, 0, 128, font))
    return 4;
  SelectObject(dc, prev);
  DeleteObject(face);
  setup();
  DragAcceptFiles(w, TRUE);
  ShowWindow(w, SW_SHOW);
  LARGE_INTEGER freq, now, old;
  QueryPerformanceFrequency(&freq);
  QueryPerformanceCounter(&old);
  MSG m = {0};
  while (m.message != WM_QUIT) {
    while (PeekMessageA(&m, NULL, 0, 0, PM_REMOVE)) {
      if (m.message == WM_QUIT)
        break;
      TranslateMessage(&m);
      DispatchMessageA(&m);
    }
    if (m.message == WM_QUIT)
      break;
    if (!width || !height) {
      WaitMessage();
      continue;
    }
    QueryPerformanceCounter(&now);
    double dt = fmin(.1, (double)(now.QuadPart - old.QuadPart) / freq.QuadPart);
    old = now;
    moveCamera(dt);
    if (!paused)
      t += dt;
    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    draw();
    SwapBuffers(dc);
    Sleep(8);
  }
  free(mesh);
  wglMakeCurrent(NULL, NULL);
  wglDeleteContext(context);
  ReleaseDC(w, dc);
  DestroyWindow(w);
  return 0;
}
