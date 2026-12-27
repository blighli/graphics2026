#pragma once
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <glm/glm.hpp>
#include <map>
#include <sstream>
#include <stdexcept>
#include <vector>
namespace fs = std::filesystem;
using glm::vec3;
struct Material {
  vec3 color{.45f, .52f, .58f};
  float spec = .35f, power = 32, finish = 0;
};
struct Vertex {
  vec3 p, n;
  Material mat;
};
inline void readMtl(fs::path path, std::map<std::string, Material> &materials) {
  std::ifstream in(path);
  std::string line, key, name;
  while (std::getline(in, line)) {
    std::istringstream s(line);
    if (!(s >> key))
      continue;
    if (key == "newmtl")
      s >> name;
    auto &m = materials[name];
    if (key == "Kd")
      s >> m.color.x >> m.color.y >> m.color.z;
    if (key == "Ks")
      s >> m.spec;
    if (key == "Ns")
      s >> m.power;
    m.finish = name == "glass" ? 1 : name == "leather" ? 2 : 0;
  }
}
inline int indexOf(const std::string &token, int size) {
  int i = std::stoi(token);
  int idx = i > 0 ? i - 1 : size + i;
  if (idx < 0 || idx >= size)
    throw std::runtime_error("invalid OBJ index");
  return idx;
}
inline std::vector<Vertex> loadObj(fs::path path) {
  std::ifstream in(path);
  if (!in)
    throw std::runtime_error("Cannot open OBJ: " + path.string());
  std::map<std::string, Material> materials;
  std::vector<vec3> points, normals;
  std::vector<Vertex> mesh;
  std::string line, key, arg;
  Material mat;
  struct Corner {
    int p, n;
  };
  while (std::getline(in, line)) {
    std::istringstream s(line);
    if (!(s >> key))
      continue;
    if (key == "v" || key == "vn") {
      vec3 v;
      if (!(s >> v.x >> v.y >> v.z))
        throw std::runtime_error("Invalid vector");
      (key == "v" ? points : normals).push_back(v);
    } else if (key == "mtllib") {
      while (s >> arg)
        readMtl(path.parent_path() / fs::u8path(arg), materials);
    } else if (key == "usemtl") {
      s >> arg;
      mat = materials[arg];
    } else if (key == "f") {
      std::vector<Corner> face;
      while (s >> arg && arg[0] != '#') {
        auto slash = arg.find('/'), last = arg.rfind('/');
        int n = -1;
        if (last != slash && last + 1 < arg.size())
          n = indexOf(arg.substr(last + 1), int(normals.size()));
        face.push_back({indexOf(arg.substr(0, slash), int(points.size())), n});
      }
      // Triangle fan for convex polygons. Degenerate faces have no usable
      // normal.
      for (size_t i = 2; i < face.size(); ++i) {
        auto a = face[0], b = face[i - 1], c = face[i];
        vec3 normal =
            glm::cross(points[b.p] - points[a.p], points[c.p] - points[a.p]);
        if (glm::length(normal) < 1e-14f)
          continue;
        for (auto v : {a, b, c}) {
          vec3 n = v.n >= 0 ? normals[v.n] : normal;
          mesh.push_back({points[v.p],
                          glm::normalize(glm::length(n) > 0 ? n : normal),
                          mat});
        }
      }
    }
  }
  if (mesh.empty())
    throw std::runtime_error("No valid triangles");
  vec3 lo = mesh.front().p, hi = lo;
  for (auto &v : mesh) {
    lo = glm::min(lo, v.p);
    hi = glm::max(hi, v.p);
  }
  vec3 d = hi - lo;
  for (auto &v : mesh)
    v.p = (v.p - (hi + lo) * .5f) * (4.f / std::max({d.x, d.y, d.z}));
  return mesh;
}
