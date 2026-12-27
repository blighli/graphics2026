// 22651180 秦翎峰 | Lab 3 - LUMI 62
#include "obj.hpp"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>

GLuint program(std::string base) {
  GLuint p = glCreateProgram();
  GLint ok;
  char log[4096];
  for (auto type : {GL_VERTEX_SHADER, GL_FRAGMENT_SHADER}) {
    auto file =
        "shaders/" + base + (type == GL_VERTEX_SHADER ? ".vert" : ".frag");
    std::ifstream stream(file);
    if (!stream)
      throw std::runtime_error("Missing " + file);
    std::stringstream buffer;
    buffer << stream.rdbuf();
    auto src = buffer.str();
    auto ptr = src.c_str();
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &ptr, nullptr);
    glCompileShader(shader);
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
      glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
      throw std::runtime_error(file + log);
    }
    glAttachShader(p, shader);
    glDeleteShader(shader);
  }
  glLinkProgram(p);
  glGetProgramiv(p, GL_LINK_STATUS, &ok);
  if (!ok) {
    glGetProgramInfoLog(p, sizeof(log), nullptr, log);
    throw std::runtime_error(log);
  }
  return p;
}
struct Camera {
  vec3 target{0}, eye{0};
  float yaw = .49f, pitch = .235f, distance = 8.35f, fov = 35;
  bool fly = false;
  vec3 front() const {
    return vec3(-sin(yaw) * cos(pitch), -sin(pitch), -cos(yaw) * cos(pitch));
  }
  vec3 right() const {
    return glm::normalize(glm::cross(front(), vec3(0, 1, 0)));
  }
  vec3 up() const { return glm::cross(right(), front()); }
  vec3 position() const { return fly ? eye : target - distance * front(); }
  void toggle() {
    if (!fly)
      eye = position();
    else
      target = eye + distance * front();
    fly = !fly;
  }
  void drag(float dx, float dy, bool pan, int height) {
    if (pan && !fly)
      target += (-dx * right() + dy * up()) *
                (2.f * distance * tanf(glm::radians(fov * .5f)) /
                 std::max(1, height));
    else {
      yaw -= dx * .005f;
      pitch = std::clamp(pitch + dy * (fly ? .005f : -.005f), -1.55f, 1.55f);
    }
  }
  void zoom(float steps) {
    if (fly)
      fov = std::clamp(fov - steps * 2, 18.f, 85.f);
    else
      distance = std::clamp(distance * expf(-steps * .12f), .25f, 60.f);
  }
} cam;
vec3 lights(1);
bool wire = false;
double lastX, lastY;
void cursor(GLFWwindow *w, double x, double y) {
  int width, height;
  glfwGetWindowSize(w, &width, &height);
  bool pan = glfwGetMouseButton(w, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
  if (glfwGetMouseButton(w, GLFW_MOUSE_BUTTON_LEFT) || (pan && !cam.fly))
    cam.drag(float(x - lastX), float(y - lastY), pan, height);
  lastX = x;
  lastY = y;
}
void key(GLFWwindow *w, int k, int, int action, int) {
  if (action != GLFW_PRESS)
    return;
  if (k == GLFW_KEY_ESCAPE)
    glfwSetWindowShouldClose(w, 1);
  if (k == GLFW_KEY_TAB)
    cam.toggle();
  if (k == GLFW_KEY_R) {
    cam = Camera{};
    lights = vec3(1);
    wire = false;
  }
  if (k == GLFW_KEY_F)
    wire = !wire;
  if (k >= GLFW_KEY_1 && k <= GLFW_KEY_3) {
    auto &l = lights[k - GLFW_KEY_1];
    l = 1 - l;
  }
}
void moveCamera(GLFWwindow *w, float dt) {
  if (!cam.fly)
    return;
  auto held = [&](int k) { return float(glfwGetKey(w, k) == GLFW_PRESS); };
  vec3 dir = cam.front() * (held('W') - held('S')) +
             cam.right() * (held('D') - held('A')) +
             vec3(0, held('E') - held('Q'), 0);
  cam.eye += dir / std::max(1.f, glm::length(dir)) * dt *
             (held(GLFW_KEY_LEFT_SHIFT) ? 5.f : 1.7f);
}
void saveFrame(int w, int h, int index) {
  std::vector<unsigned char> rgb(w * h * 3);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
  std::ofstream f("frame" + std::to_string(index) + ".ppm", std::ios::binary);
  f << "P6\n" << w << " " << h << "\n255\n";
  for (int y = h - 1; y >= 0; y--)
    f.write(reinterpret_cast<char *>(rgb.data() + y * w * 3), w * 3);
  if (!f)
    throw std::runtime_error("Cannot save frame");
}
void run(GLFWwindow *w, fs::path file, bool capture) {
  auto mesh = loadObj(file);
  std::cout << glGetString(GL_RENDERER) << " | " << glGetString(GL_VERSION)
            << " | " << mesh.size() / 3 << " triangles\n";
  GLuint model = program("model"), bg = program("studio"), vao, vbo;
  glGenVertexArrays(1, &vao);
  glBindVertexArray(vao);
  glGenBuffers(1, &vbo);
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  glBufferData(GL_ARRAY_BUFFER, mesh.size() * sizeof(Vertex), mesh.data(),
               GL_STATIC_DRAW);
  const size_t offsets[] = {offsetof(Vertex, p), offsetof(Vertex, n),
                            offsetof(Vertex, mat),
                            offsetof(Vertex, mat) + offsetof(Material, spec)};
  for (int i = 0; i < 4; i++) {
    glEnableVertexAttribArray(i);
    glVertexAttribPointer(i, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void *>(offsets[i]));
  }
  glfwGetCursorPos(w, &lastX, &lastY);
  glfwSetCursorPosCallback(w, cursor);
  glfwSetKeyCallback(w, key);
  glfwSetScrollCallback(
      w, [](GLFWwindow *, double, double y) { cam.zoom(float(y)); });
  double prev = glfwGetTime();
  int frame = 0;
  std::string oldTitle;
  while (!glfwWindowShouldClose(w)) {
    glfwPollEvents();
    double now = glfwGetTime();
    moveCamera(w, float(std::min(now - prev, .05)));
    prev = now;
    int width, height;
    glfwGetFramebufferSize(w, &width, &height);
    if (!width || !height) {
      glfwWaitEvents();
      continue;
    }
    if (capture) {
      if (frame == 1) {
        key(w, '2', 0, GLFW_PRESS, 0);
        key(w, '3', 0, GLFW_PRESS, 0);
      }
      if (frame == 2) {
        key(w, 'R', 0, GLFW_PRESS, 0);
        cam.drag(272, -65, false, height);
        cam.drag(95, -10, true, height);
        cam.zoom(.30f);
      }
      if (frame == 3) {
        cam = Camera{};
        cam.toggle();
        cam.eye = vec3(.99f, .93f, 4.52f);
        cam.yaw = .28f;
        cam.pitch = .15f;
        cam.zoom(1);
      }
      if (frame == 4) {
        key(w, 'R', 0, GLFW_PRESS, 0);
        wire = true;
      }
    }
    std::string title =
        std::string("LUMI 62  |  ") +
        (cam.fly ? "FLY  WASD QE" : "ORBIT  drag / pan / scroll") +
        "  |  TAB mode  |  lights ";
    for (int i = 0; i < 3; i++)
      title += lights[i] ? char('1' + i) : '-';
    title += "  |  F mesh  R reset  |  " + std::to_string(mesh.size() / 3) +
             " triangles";
    if (oldTitle != title) {
      glfwSetWindowTitle(w, title.c_str());
      oldTitle = title;
    }
    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glUseProgram(bg);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glEnable(GL_DEPTH_TEST);
    glUseProgram(model);
    auto pos = cam.position();
    auto vp = glm::perspective(glm::radians(cam.fov), float(width) / height,
                               .015f, 200.f) *
              glm::lookAt(pos, pos + cam.front(), cam.up());
    glUniformMatrix4fv(glGetUniformLocation(model, "vp"), 1, GL_FALSE,
                       glm::value_ptr(vp));
    glUniform3fv(glGetUniformLocation(model, "eye"), 1, glm::value_ptr(pos));
    glUniform3fv(glGetUniformLocation(model, "lights"), 1,
                 glm::value_ptr(lights));
    if (wire)
      glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glDrawArrays(GL_TRIANGLES, 0, GLsizei(mesh.size()));
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    if (capture) {
      saveFrame(width, height, frame++);
      if (glGetError() != GL_NO_ERROR)
        throw std::runtime_error("OpenGL capture error");
      if (frame == 5)
        break;
    }
    glfwSwapBuffers(w);
  }
  glDeleteBuffers(1, &vbo);
  glDeleteVertexArrays(1, &vao);
  glDeleteProgram(model);
  glDeleteProgram(bg);
}
int main(int argc, char **argv) {
  try {
    bool capture = false;
    fs::path file = "models/camera.obj";
    for (int i = 1; i < argc; i++) {
      if (std::string(argv[i]) == "--capture")
        capture = true;
      else
        file = fs::absolute(argv[i]);
    }
    if (!fs::exists("shaders/model.vert"))
      fs::current_path(fs::absolute(argv[0]).parent_path());
    glfwSetErrorCallback(
        [](int, const char *msg) { std::cerr << msg << "\n"; });
    if (!glfwInit())
      return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_VISIBLE, !capture);
    auto w = glfwCreateWindow(1200, 900, "LUMI 62", nullptr, nullptr);
    if (!w)
      throw std::runtime_error("OpenGL 3.3 required");
    glfwMakeContextCurrent(w);
    glfwSwapInterval(1);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK)
      throw std::runtime_error("GLEW failed");
    glGetError();
    run(w, file, capture);
    glfwDestroyWindow(w);
    glfwTerminate();
  } catch (const std::exception &e) {
    std::cerr << e.what() << "\n";
    glfwTerminate();
    return 1;
  }
  return 0;
}
