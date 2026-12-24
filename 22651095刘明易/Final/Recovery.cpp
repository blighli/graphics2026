#include "scene.hpp"
GLuint earth;
constexpr int steel = 0x45637c, white = 0xe9f1fa, red = 0xdb3029,
              dark = 0x182939, gold = 0xffb02e;
float times[] = {0, 2, 5, 13, 20, 27, 34, 41, 47, 52, 57};
int phase() {
  int i = 0;
  while (i < 10 && t >= times[i + 1])
    i++;
  return i;
}
void setup() {
  paused = true;
  earth = texture("earth");
  glfwSetWindowTitle(win, "TIDE   /   Offshore recovery");
}
void key(int k) {
  if (k == 'R') {
    paused = true;
    mode = 0;
  }
  if (k == 32 && t >= 60) {
    t = 0;
    paused = false;
  }
  if (k == GLFW_KEY_LEFT || k == GLFW_KEY_RIGHT)
    t = times[clamp(phase() + (k == GLFW_KEY_LEFT ? -1 : 1), 0, 10)];
  if (k == 'C')
    mode = (mode + 1) % 3;
  if (k == '1')
    speed = .25;
  if (k == '2')
    speed = 1;
  if (k == '3')
    speed = 3;
  if (k == 'H') {
    t = 47;
    paused = false;
    mode = 1;
  }
}
void click(float x, float y) {
  if (y > 625 && y < 680)
    t = 60 * sat((x - 50) / 1180);
  else {
    paused = !paused;
    key(32);
  }
}
float sag() {
  float d = max(0.f, t - 52);
  return 1.5f * (1 - exp(-1.45f * d) * cos(4 * d));
}
void tower(float x, float z, float h) {
  push({x, 0, z});
  for (int j = 0; j < 4; j++) {
    rot(90);
    for (int i = 0; i < 10; i++) {
      float y = h * i / 10;
      tube({-.65, y, .65}, {.65, y + h / 10, .65}, .061, white);
      tube({-.65, y, .65}, {.65, y, .65}, .071, steel);
    }
    tube({.65, 0, .65}, {.65, h, .65}, .145, white);
  }
  box({0, h, 0}, {1.8, .65, 1.8}, red);
  box({0, h + .47, 0}, {1.6, .35, 1.6}, white);
  glDisable(GL_LIGHTING);
  sphere({0, h + .88, 0}, .16, 0xff5620, 10);
  glEnable(GL_LIGHTING);
  pop();
}
void ship() {
  box({0, -1, 0}, {25, 1.9, 31}, dark);
  box({0, -1.75, 0}, {24.8, .8, 30.8}, red);
  box({0, 0, 0}, {25.3, .25, 31.4}, steel);
  for (int i : {-1, 1}) {
    for (int j : {-1, 1})
      tower(i * 9, j * 9, 20);
    box({i * 11, .2, 0}, {.15, .06, 30}, gold);
    box({0, .2, i * 10}, {21, .06, .14}, white);
    for (int k = -6; k <= 6; k++)
      box({i * 12, .35, k * 2.f}, {.6, .48, 1.1}, white);
  }
  box({0, 1, -13}, {16, 2, 4}, white);
  box({0, 2.6, -13}, {9, 1.3, 3.6}, dark);
  box({0, 3.35, -13}, {10, .24, 4}, white);
  sphere({3, 4, -13}, .7, white);
  for (int j = 0; j < 4; j++) {
    push();
    rot(90 * j);
    tube({-9, 20, 9}, {9, 20, 9}, .23, steel);
    for (int s : {-1, 1}) {
      box({s * 3.f, 20, 9}, {.78, .88, .85}, gold);
      tube({s * 9.f, 20, 3}, {0, 20 - sag(), 3}, .084, gold);
    }
    box({0, .18, 6}, {12, .03, .12}, white);
    pop();
  }
}
void ocean(float y) {
  float fade = 1 - smooth(40, 230, y);
  glDepthMask(false);
  push({0, -2 - min(y, 470.f), 0});
  glDisable(GL_LIGHTING);
  glEnable(GL_FOG);
  float fog[] = {.45, .66, .82, 1};
  glFogfv(GL_FOG_COLOR, fog);
  glFogi(GL_FOG_MODE, GL_LINEAR);
  glFogf(GL_FOG_START, 45);
  glFogf(GL_FOG_END, 430);
  if (y > 150)
    glFogf(GL_FOG_END, 430 + 2 * y);
  glBegin(GL_TRIANGLE_FAN);
  color(0x225579, fade);
  vertex({0, -.35, 0});
  for (int j = 0; j <= 96; j++) {
    float a = j * pi / 48;
    color(0x639fca, 0);
    vertex({900 * cos(a), -.35, 900 * sin(a)});
  }
  glEnd();
  glDepthMask(true);
  for (int j = -74; j < 74; j++) {
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = -74; i <= 74; i++)
      for (int k : {0, 1}) {
        float x = i * (.63f + .019f * abs(i)),
              z = (j + k) * (.63f + .019f * abs(j + k));
        float w = sin(x * .81 + z * 1.41 + t * 1.6) +
                  .6 * sin(z * 3.1 - x * .33 + t * 2) +
                  .3 * cos(x * 4 + z * 4 + t);
        float v = .5 + .25 * w;
        glColor4f(.018 + .12 * v, .19 + .28 * v, .32 + .29 * v,
                  fade * (1 - smooth(72, 145, sqrt(x * x + z * z))));
        glVertex3f(x, .17 * w, z);
      }
    glEnd();
  }
  glDisable(GL_FOG);
  glEnable(GL_LIGHTING);
  pop();
}
void plume(float length) {
  if (length <= 0)
    return;
  glDisable(GL_LIGHTING);
  glDepthMask(false);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE);
  for (int i = 0; i < 7; i++) {
    float a = i * pi / 3;
    V p = i == 6 ? V(0) : V(.67 * cos(a), 0, .67 * sin(a));
    float l = length * (.95 + .08 * sin(33 * t + i));
    tube(p, p - V(0, l, 0), .38, 0xff5421, .01, 14, .56);
    tube(p, p - V(0, l * .58, 0), .28, 0xffcf78, .03, 14, .9);
  }
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glDepthMask(true);
  glEnable(GL_LIGHTING);
}
void rocket() {
  auto section = [](float a, float b, float r, int c, float end = -1) {
    tube({0, a, 0}, {0, b, 0}, r, c, end, 56);
  };
  section(.73, 18, 1.21, white);
  section(.72, 1.66, 1.23, steel);
  for (float y : {2.f, 14.1f, 16.8f})
    section(y, y + .27, 1.225, red);
  section(17.4, 18.02, 1.23, dark);
  for (int j = 0; j < 6; j++) {
    push();
    rot(j * 60);
    tube({0, 0, .69}, {0, .78, .69}, .32, dark, .19);
    pop();
  }
  section(0, .78, .32, dark, .19);
  for (int j = 0; j < 4; j++) {
    push();
    rot(j * 90);
    box({0, 7, 1.2}, {.115, 10, .085}, steel);
    box({0, 15.2, 1.22}, {.45, .73, .35}, dark);
    float open = smooth(47, 50.5, t);
    push({0, 15.23, 1.28});
    rot(90 * (1 - open), {1, 0, 0});
    box({0, 0, 1.23}, {.32, .3, 2.46}, red);
    box({0, -.27, 2.28}, {.32, .66, .27}, dark);
    tube({0, .6, 0}, {0, .12, 1.75}, .07, steel);
    pop();
    pop();
  }
  push();
  rot(30);
  box({0, 12.46, 1.21}, {.94, .62, .04}, red);
  box({-.24, 12.55, 1.24}, {.15, .15, .03}, gold);
  glEnable(GL_TEXTURE_2D);
  glBindTexture(GL_TEXTURE_2D, labels);
  glEnable(GL_ALPHA_TEST);
  glAlphaFunc(GL_GREATER, .25);
  color(0x13304a);
  for (int i = 0; i < 4; i++) {
    float v = 11.84f - i * .95f, u = i * 44.f / 1024;
    glBegin(GL_QUADS);
    glTexCoord2f(u, .75);
    glVertex3f(-.36, v, 1.22);
    glTexCoord2f(u + 44.f / 1024, .75);
    glVertex3f(.36, v, 1.22);
    glTexCoord2f(u + 44.f / 1024, .8125);
    glVertex3f(.36, v - 1, 1.22);
    glTexCoord2f(u, .8125);
    glVertex3f(-.36, v - 1, 1.22);
    glEnd();
  }
  glDisable(GL_ALPHA_TEST);
  glDisable(GL_TEXTURE_2D);
  pop();
  float sep = max(0.f, t - 20);
  if (sep < 9) {
    push({0, sep * sep * 1.8f, 0});
    section(18.03, 24, 1.21, white);
    section(21.8, 22.2, 1.23, red);
    section(24, 25, 1.21, white, 1.47);
    section(25, 27, 1.47, white);
    section(27, 29, 1.47, white, .84);
    section(29, 30.2, .84, white, .08);
    if (sep > 0) {
      float nozzle = 18 - .85f * smooth(0, .8, sep);
      section(nozzle, 18.02, .54, dark, .31);
      push({0, nozzle, 0});
      plume(5 * smooth(21, 23, t));
      pop();
    }
    pop();
  }
  plume(9 * smooth(2, 4, t) * (1 - smooth(18, 20, t)) +
        5 * smooth(34, 36, t) * (1 - smooth(50, 52, t)));
}
// Keep the horizon independent of the tracking camera's framing changes.
void earthBackdrop(float altitude) {
  float opacity = smooth(55, 280, altitude);
  if (opacity <= 0)
    return;
  // Compress the flight altitude for the backdrop. At greater heights the
  // globe is farther away and the tangent to its upper edge moves down.
  float height = sat((sqrt(altitude) - 8.f) / 27.5f);
  push();
  glLoadIdentity();
  glTranslatef(0, -595 - 156 * height, -325 - 265 * height);
  rot(115 + t * .35f);
  rot(-53, {1, 0, 0});
  glEnable(GL_TEXTURE_2D);
  glBindTexture(GL_TEXTURE_2D, earth);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_FRONT); // sphere() uses clockwise exterior winding.
  glBlendColor(0, 0, 0, opacity);
  glBlendFunc(GL_CONSTANT_ALPHA, GL_ONE_MINUS_CONSTANT_ALPHA);
  sphere({}, 640, 0xffffff, 192);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glCullFace(GL_BACK);
  glDisable(GL_CULL_FACE);
  glDisable(GL_TEXTURE_2D);
  pop();
  glClear(GL_DEPTH_BUFFER_BIT);
}
void draw() {
  if (t >= 60) {
    t = 60;
    paused = true;
  }
  float space = smooth(11, 20, t) * (1 - smooth(29, 40, t));
  float rise = max(0.f, t - 5), left = max(0.f, 52 - t);
  float altitude = t < 20   ? 1.3 + rise * rise * (1.1f + rise * .3f)
                   : t < 41 ? 5.004 + 121.0 + 1135.296 * (1 - smooth(20, 41, t))
                            : 5.004 + left * left - sag();
  float h = altitude;
  V blue(.045, .28, .55), mist(.87, .95, 1);
  sky(glm::mix(blue, V(.003, .008, .036), space),
      glm::mix(mist, V(.035, .082, .17), space));
  stars(space);
  float center = 15.6 - 7 * smooth(10, 20, t) - 4 * smooth(42, 52, t);
  float distance = 63 - 16 * smooth(20, 26, t) + 20 * smooth(40, 49, t);
  float close = mode == 1 ? smooth(41, 46, t) : 0;
  center = glm::mix(center, 15.f, close);
  distance = glm::mix(distance, 14.f, close);
  float old = pitch;
  pitch += .19f * smooth(39, 50, t);
  if (mode == 2)
    pitch = 1.24;
  camera({0, center, 0}, distance);
  pitch = old;
  earthBackdrop(h);
  if (h < 230)
    ocean(h);
  push({0, -h, 0});
  if (t < 14) {
    box({0, -1, 0}, {42, 2, 36}, 0x848d91);
    box({0, .56, 0}, {6, 1.3, 6}, dark);
    tower(-5, -2, 30);
    for (int j = 1; j <= 4; j++) {
      push({-5, j * 6.f, -2});
      rot(-60 * smooth(2, 5, t) - 25);
      box({2, 0, 0}, {4, .62, .65}, gold);
      pop();
    }
    if (t > 2) {
      glDisable(GL_LIGHTING);
      for (int i = 0; i < 80; i++) {
        float a = i * 2.4, q = fmod(t - 2 + i * .03, 2.4) * min(1.f, t - 2);
        sphere({cos(a) * q * 4, q * .55f, sin(a) * q * 4}, q * .86, 0xbac5cb,
               10);
      }
      glEnable(GL_LIGHTING);
    }
  }
  if (t > 33 && h < 400)
    ship();
  pop();
  push();
  rot(-39 * smooth(8, 19, t) * (1 - smooth(24, 34, t)), {0, 0, 1});
  rocket();
  // Soft additive re-entry glow around the base of the first stage.
  float heat = smooth(28, 32, t) * (1 - smooth(34, 38, t));
  if (heat > 0) {
    glDisable(GL_LIGHTING);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(false);
    for (int i = 0; i < 12; i++)
      tube({0, -.2, 0}, {0, 3 + i * .55f, 0}, 1.15 + i * .045, 0xff4c12,
           1.28 + i * .14, 32, heat * .09);
    glDepthMask(true);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  }

  pop();
  hud();
  int mint = 0x73f4dc;
  rect(0, 0, 1280, 78, 0x031321, .86);
  label(0, 40, 14, 44);
  text(939, 23, "TIDE   /   FLIGHT SIM   01", 20, mint);
  rect(34, 105, 249, 126, 0x031321, .8);
  rect(34, 105, 4, 126, mint);
  char s[128];
  sprintf(s, "SEQ %02d / 11", phase() + 1);
  text(54, 116, s, 17, mint);
  label(phase() + 1, 52, 145, 33);
  sprintf(s, "T %06.2f s   %.2fx", t, speed);
  text(54, 191, s, 17);
  if (t == 0 || t >= 57) {
    rect(470, 551, 340, 51, 0x031321, .88);
    label(t == 0 ? 13 : 14, 498, 560, 33, mint);
  }
  rect(0, 617, 1280, 103, 0x031321, .91);
  rect(50, 649, 1180, 3, 0x577284);
  rect(50, 649, 1180 * t / 60, 3, mint);
  for (float q : times)
    rect(48 + 1180 * q / 60, 645, 4, 11, q <= t ? mint : 0x9ebccd);
  rect(46 + 1180 * t / 60, 643, 8, 15, 0xffffff);
  text(49, 677,
       "SPACE  Play / Pause     < >  Stage     H  Catch     C  Camera     1 2 "
       "3  Speed     R  Reset     Drag / Wheel",
       18);
  text(1143, 622, paused ? "PAUSED" : "PLAYING", 15, mint);
}
