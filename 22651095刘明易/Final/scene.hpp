#pragma once
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <map>
#include <sstream>
#include <vector>
#include <windows.h>
using namespace std;
using V = glm::vec3;
constexpr float pi = 3.14159265f;
int W = 1280, H = 720, mode = 0;
float t = 0, yaw = .52f, pitch = .22f, zoom = 1, speed = 1;
bool paused = false, drag = false, moved = false;
double mx, my;
GLFWwindow *win;
GLuint font, labels;
void key(int);
void click(float, float);
void draw();
void setup();
float sat(float x) { return clamp(x, 0.f, 1.f); }
float smooth(float a, float b, float x) {
  float q = sat((x - a) / (b - a));
  return q * q * (3 - 2 * q);
}
void color(int c, float a = 1) { glColor4ub(c >> 16, c >> 8, c, 255 * sat(a)); }
void vertex(V p) { glVertex3fv(&p.x); }
void normal(V p) { glNormal3fv(&p.x); }
void push(V p = {}) {
  glPushMatrix();
  glTranslatef(p.x, p.y, p.z);
}
void pop() { glPopMatrix(); }
void rot(float angle, V axis = {0, 1, 0}) {
  glRotatef(angle, axis.x, axis.y, axis.z);
}
void box(V p, V size, int c) {
  push(p);
  glScalef(size.x, size.y, size.z);
  color(c);
  glBegin(GL_QUADS);
  for (int k = 0; k < 3; k++)
    for (float s : {-1.f, 1.f}) {
      V v(0);
      v[k] = s;
      normal(v);
      v *= .5f;
      for (int i : {0, 1, 3, 2}) {
        v[(k + 1) % 3] = (i & 1) ? .5 : -.5;
        v[(k + 2) % 3] = (i & 2) ? .5 : -.5;
        vertex(v);
      }
    }
  glEnd();
  pop();
}
// Endpoints define the axis of a capped frustum.
void tube(V a, V b, float r, int c, float top = -1, int n = 16,
          float alpha = 1) {
  if (glm::length(b - a) < .00001)
    return;
  if (top < 0)
    top = r;
  V u = glm::normalize(b - a),
    x = glm::normalize(glm::cross(u, abs(u.y) < .9 ? V(0, 1, 0) : V(1, 0, 0))),
    z = glm::cross(u, x);
  color(c, alpha);
  glBegin(GL_QUAD_STRIP);
  for (int i = 0; i <= n; i++) {
    float q = i * 2 * pi / n;
    V d = x * cos(q) + z * sin(q);
    normal(glm::normalize(d + u * ((r - top) / glm::length(b - a))));
    vertex(a + d * r);
    vertex(b + d * top);
  }
  glEnd();
  for (int j = 0; j < 2; j++) {
    normal(j ? u : -u);
    glBegin(GL_POLYGON);
    for (int i = 0; i < n; i++) {
      float q = i * 2 * pi / n;
      vertex((j ? b : a) + (x * cos(q) + z * sin(q)) * (j ? top : r));
    }
    glEnd();
  }
}
void sphere(V p, float r, int c, int n = 48) {
  push(p);
  color(c);
  for (int j = 0; j < n / 2; j++) {
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= n; i++)
      for (int k : {0, 1}) {
        float a = 2 * pi * i / n, b = pi * (.5f - 2.f * (j + k) / n);
        V d(cos(a) * cos(b), sin(b), sin(a) * cos(b));
        normal(d);
        glTexCoord2f(float(i) / n, 2.f * (j + k) / n);
        vertex(d * r);
      }
    glEnd();
  }
  pop();
}
GLuint texture(string name, bool mask = false) {
  ifstream in("assets/" + name + ".ppm", ios::binary);
  int w, h, m;
  string fmt;
  if (!(in >> fmt >> w >> h >> m))
    throw runtime_error(name);
  in.get();
  vector<unsigned char> d(w * h * 3);
  in.read((char *)d.data(), d.size());
  GLuint id;
  glGenTextures(1, &id);
  glBindTexture(GL_TEXTURE_2D, id);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  if (mask) {
    for (int i = 0; i < w * h; i++)
      d[i] = d[3 * i];
    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, w, h, 0, GL_ALPHA,
                 GL_UNSIGNED_BYTE, d.data());
  } else
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE,
                 d.data());
  return id;
}
void hud() {
  glDisable(GL_LIGHTING);
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_FOG);
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  glOrtho(0, 1280, 720, 0, -1, 1);
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
}
void rect(float x, float y, float w, float h, int c, float a = 1, float u = 0,
          float v = 0, float du = 1, float dv = 1) {
  color(c, a);
  glBegin(GL_QUADS);
  glTexCoord2f(u, v);
  glVertex2f(x, y);
  glTexCoord2f(u + du, v);
  glVertex2f(x + w, y);
  glTexCoord2f(u + du, v + dv);
  glVertex2f(x + w, y + h);
  glTexCoord2f(u, v + dv);
  glVertex2f(x, y + h);
  glEnd();
}
void text(float x, float y, string s, float size = 18, int c = 0xffffff) {
  glEnable(GL_TEXTURE_2D);
  glBindTexture(GL_TEXTURE_2D, font);
  for (unsigned char ch : s) {
    rect(x, y, size * 1.45, size * 1.45, c, 1, (ch % 16) / 16.f,
         (ch / 16) / 8.f, 1.f / 16, 1.f / 8);
    x += size * .55;
  }
  glDisable(GL_TEXTURE_2D);
}
void label(int i, float x, float y, float h, int c = 0xffffff) {
  glEnable(GL_TEXTURE_2D);
  glBindTexture(GL_TEXTURE_2D, labels);
  rect(x, y, h * 16, h, c, 1, 0, i / 16.f, 1, 1.f / 16);
  glDisable(GL_TEXTURE_2D);
}
void sky(V top, V bottom) {
  hud();
  glBegin(GL_QUADS);
  glColor3fv(&top.x);
  glVertex2i(0, 0);
  glVertex2i(1280, 0);
  glColor3fv(&bottom.x);
  glVertex2i(1280, 720);
  glVertex2i(0, 720);
  glEnd();
}
void stars(float a) {
  unsigned seed = 702;
  auto randf = [&]() {
    seed = seed * 1664525 + 1013904223;
    return (seed >> 8) / 16777216.f;
  };
  glPointSize(1.6);
  glBegin(GL_POINTS);
  for (int i = 0; i < 1400; i++) {
    color(0xe3f3ff, a * randf());
    glVertex2f(randf() * 1280, randf() * 720);
  }
  glEnd();
}
void light(int i, V dir, V rgb) {
  GLfloat p[] = {dir.x, dir.y, dir.z, 0}, c[] = {rgb.x, rgb.y, rgb.z, 1};
  glEnable(GL_LIGHT0 + i);
  glLightfv(GL_LIGHT0 + i, GL_POSITION, p);
  glLightfv(GL_LIGHT0 + i, GL_DIFFUSE, c);
}
void camera(V target, float d) {
  glEnable(GL_DEPTH_TEST);
  glMatrixMode(GL_PROJECTION);
  auto P = glm::perspective(glm::radians(41.f), float(W) / H, .04f, 3000.f);
  glLoadMatrixf(&P[0][0]);
  glMatrixMode(GL_MODELVIEW);
  auto M = glm::lookAt(
      target + d * zoom *
                   V(sin(yaw) * cos(pitch), sin(pitch), cos(yaw) * cos(pitch)),
      target, V(0, 1, 0));
  glLoadMatrixf(&M[0][0]);
  glEnable(GL_LIGHTING);
  glEnable(GL_COLOR_MATERIAL);
  glEnable(GL_NORMALIZE);
  GLfloat amb[] = {.29, .33, .4, 1};
  glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
  light(0, {-5, 8, 4}, {.93, .83, .72});
  light(1, {3, 3, -4}, {.4, .56, .72});
}
void controls(string title, string keys) {
  hud();
  rect(0, 0, 1280, 62, 0x061324, .88);
  text(30, 14, title, 24, 0x77efda);
  text(1120, 17, paused ? "PAUSED" : "LIVE", 20);
  rect(0, 669, 1280, 51, 0x061324, .9);
  text(30, 681, keys);
}
void saveFrame(string file) {
  vector<unsigned char> p(W * H * 3);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, W, H, GL_RGB, GL_UNSIGNED_BYTE, p.data());
  ofstream out(file, ios::binary);
  out << "P6\n" << W << " " << H << "\n255\n";
  for (int i = H - 1; i >= 0; i--)
    out.write((char *)p.data() + i * W * 3, W * 3);
}
GLuint shader(int type, const char *source) {
  GLuint id = glCreateShader(type);
  glShaderSource(id, 1, &source, nullptr);
  glCompileShader(id);
  GLint ok;
  glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char buf[2048];
    glGetShaderInfoLog(id, sizeof buf, nullptr, buf);
    throw runtime_error(buf);
  }
  return id;
}
int main(int argc, char **argv) try {
  wchar_t path[32768];
  GetModuleFileNameW(nullptr, path, 32768);
  filesystem::current_path(filesystem::path(path).parent_path());
  bool test = argc >= 3 && string(argv[1]) == "--frames";
  if (!glfwInit())
    return 1;
  glfwWindowHint(GLFW_VISIBLE, !test);
  glfwWindowHint(GLFW_SAMPLES, 4);
  win = glfwCreateWindow(W, H, "OpenGL   /   Ocean Flight", nullptr, nullptr);
  if (win)
    glfwMakeContextCurrent(win);
  if (!win || !gladLoadGLLoader((GLADloadproc)glfwGetProcAddress) ||
      !GLAD_GL_VERSION_2_1)
    throw runtime_error("OpenGL 2.1 required");
  glfwSwapInterval(1);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  font = texture("type", true);
  labels = texture("labels", true);
  setup();
  glfwSetKeyCallback(win, [](GLFWwindow *, int k, int, int act, int) {
    if (act != GLFW_PRESS)
      return;
    if (k == 256)
      glfwSetWindowShouldClose(win, true);
    if (k == 32)
      paused = !paused;
    if (k == 'R') {
      t = 0;
      zoom = 1;
      yaw = .52;
      pitch = .22;
      speed = 1;
    }
    key(k);
  });
  glfwSetScrollCallback(win, [](GLFWwindow *, double, double y) {
    zoom = clamp(zoom * float(pow(.89, y)), .22f, 4.f);
  });
  glfwSetMouseButtonCallback(win, [](GLFWwindow *, int b, int a, int) {
    if (b)
      return;
    glfwGetCursorPos(win, &mx, &my);
    drag = a == 1;
    if (drag)
      moved = false;
    else if (!moved)
      click(mx / W * 1280, my / H * 720);
  });
  glfwSetCursorPosCallback(win, [](GLFWwindow *, double x, double y) {
    if (drag) {
      yaw -= (x - mx) * .006;
      pitch = clamp(pitch + float(y - my) * .006f, -1.49f, 1.49f);
      moved = true;
    }
    mx = x;
    my = y;
  });
  double last = glfwGetTime();
  int frame = 2;
  while (!glfwWindowShouldClose(win)) {
    glfwPollEvents();
    double now = glfwGetTime();
    if (!paused)
      t += min(.1, now - last) * speed;
    last = now;
    glfwGetFramebufferSize(win, &W, &H);
    if (!W || !H) {
      glfwWaitEvents();
      continue;
    }
    glViewport(0, 0, W, H);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (test) {
      string code = argv[frame];
      t = stof(code);
      auto at = code.find('@');
      if (at != string::npos)
        key(code.at(at + 1));
    }
    if (test && string(argv[frame]).find(',') != string::npos) {
      draw();
      float x, y;
      if (sscanf(argv[frame], "%*f,%f,%f", &x, &y) == 2)
        click(x, y);
      glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }
    draw();
    if (test) {
      saveFrame(
          string(argv[0]).substr(string(argv[0]).find_last_of("/\\") + 1) +
          "-" + argv[frame] + ".ppm");
      if (glGetError())
        return 4;
      if (++frame == argc)
        break;
    }
    glfwSwapBuffers(win);
  }
  glfwTerminate();
  return 0;
} catch (exception &e) {
  ofstream("error.log") << e.what();
  if (argc == 1)
    MessageBoxA(nullptr, e.what(), "Error", 0);
  return 2;
}
