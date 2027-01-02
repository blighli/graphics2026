#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include <span>

namespace town {
struct Point {
    double x{}, z{};
    double distance(Point b) const { return std::hypot(x - b.x, z - b.z); }
};
struct Bounds {
    double x1, x2, z1, z2;
};
struct Wall {
    double x, z, r, w, d, s, c;
}; // either circle or oriented box, with half extents
struct Road {
    double x, z, u, v, width;
};

class Navigation {
  public:
    Navigation(Bounds, double, std::vector<Wall>, const std::vector<Road>&);
    bool clear(Point p) const;
    bool straight(Point a, Point b) const;
    std::vector<Point> path(Point from, Point to, bool preferRoads);

  private:
    struct Node {
        Point p;
        bool pass;
        double cost = 2.36;
        std::array<int8_t, 8> edge{};
    };
    Bounds bounds;
    double radius, step;
    int cols, rows;
    bool hasRoad;
    std::vector<std::vector<Wall>> barriers;
    std::vector<Node> grid;
    int zone(double x) const { return int(std::floor((x - bounds.x1) / 5)); }
    int col(double x) const { return int(std::floor((x - bounds.x1) / step + .5)); }
    int row(double z) const { return int(std::floor((z - bounds.z1) / step + .5)); }
};
struct Daylight {
    double hour, day, light, night, orange;
};
Daylight climate(double minutes);
double nextTime(double minutes, int slot);
struct Crop {
    int stage;
    double left;
};
Crop growth(double seconds, double elapsed);
struct Gait {
    double phase, amount;
    void update(double speed, double dt);
};
struct Skeleton {
    double t, walk, wave, stridePhase, riding, response, lively, phase, tilt, spread, stride, holding;
};
// Mouth, torso, head, eyelids and five values for each pair of limbs.
using Pose = std::array<double, 20>;
Pose animate(const Skeleton&);
} // namespace town
