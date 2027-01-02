#include "World.hpp"
#include <algorithm>
#include <numbers>
#include <limits>
#include <stdexcept>
namespace town {
using std::abs;
using std::cos;
using std::sin;

Navigation::Navigation(Bounds b, double r, std::vector<Wall> walls, const std::vector<Road>& roads)
    : bounds(b), radius(r), step(roads.empty() ? .29 : .348), cols(int((b.x2 - b.x1) / step) + 1),
      rows(int((b.z2 - b.z1) / step) + 1), hasRoad(!roads.empty()) {
    if (cols < 1 || rows < 1 || cols > 4096 || rows > 4096 || cols * rows > 2000000)
        throw std::runtime_error("Invalid map bounds");
    barriers.resize(zone(b.x2) + 1);
    for (auto a : walls) {
        const double dx = a.s ? abs(a.c) * (a.w + r) + abs(a.s) * (a.d + r) : (a.r ? a.r : a.w) + r;
        for (int i = std::max(0, zone(a.x - dx)); i <= std::min(int(barriers.size()) - 1, zone(a.x + dx));
             ++i)
            barriers[i].push_back(a);
    }
    grid.reserve(size_t(cols) * rows);
    for (int j = 0; j < rows; j++)
        for (int i = 0; i < cols; i++) {
            Point p{b.x1 + i * step, b.z1 + j * step};
            grid.push_back({p, clear(p)});
        }
    // Project onto each centreline once. Keep the lower cost where two lanes overlap.
    for (auto [x, z, u, v, width] : roads) {
        const double dx = u - x, dz = v - z, rr = width / 2, len = dx * dx + dz * dz;
        if (len == 0 || rr <= 0)
            continue;
        for (int i = std::max(0, col(std::min(x, u) - rr));
             i <= std::min(cols - 1, col(std::max(x, u) + rr)); i++)
            for (int j = std::max(0, row(std::min(z, v) - rr));
                 j <= std::min(rows - 1, row(std::max(z, v) + rr)); j++) {
                auto& target = grid[j * cols + i];
                double px = target.p.x - x, pz = target.p.z - z;
                const auto t = std::clamp((px * dx + pz * dz) / len, 0., 1.);
                px -= t * dx;
                pz -= t * dz;
                const auto squared = (px * px + pz * pz) / (rr * rr);
                if (squared <= 1)
                    target.cost = std::min(target.cost, 1 + squared * .55);
            }
    }
}
bool Navigation::clear(Point p) const {
    if (!(p.x >= bounds.x1 && p.x <= bounds.x2 && p.z >= bounds.z1 && p.z <= bounds.z2))
        return false;
    for (auto a : barriers[zone(p.x)]) {
        double x = a.x - p.x, z = a.z - p.z;
        if (a.r) {
            if (x * x + z * z < (a.r + radius) * (a.r + radius))
                return false;
        } else if (abs(x * a.c - z * a.s) < a.w + radius && abs(z * a.c + x * a.s) < a.d + radius)
            return false;
    }
    return true;
}
bool Navigation::straight(Point a, Point b) const {
    if (!clear(b))
        return false;
    const double dx = b.x - a.x, dz = b.z - a.z, len = dx * dx + dz * dz;
    if (!len)
        return true;
    const int first = std::max(0, zone(std::min(a.x, b.x))),
              last = std::min(int(barriers.size()) - 1, zone(std::max(a.x, b.x)));
    for (int k = first; k <= last; k++)
        for (auto w : barriers[k]) {
            double x = w.x - a.x, z = w.z - a.z;
            if (w.r) {
                auto t = std::clamp((x * dx + z * dz) / len, 0., 1.);
                x -= t * dx;
                z -= t * dz;
                if (x * x + z * z < (w.r + radius) * (w.r + radius))
                    return false;
            } else {
                // Separating axes of a rotated rectangle and a finite movement segment.
                const double u = w.w + radius, v = w.d + radius, mx = x - dx / 2, mz = z - dz / 2;
                const double along = abs(dx * w.c - dz * w.s), across = abs(dz * w.c + dx * w.s);
                if (abs(mx * w.c - mz * w.s) >= u + along / 2 || abs(mz * w.c + mx * w.s) >= v + across / 2)
                    continue;
                if (abs(dx * z - dz * x) < along * v + across * u)
                    return false;
            }
        }
    return true;
}
std::vector<Point> Navigation::path(Point a, Point b, bool preferRoads) {
    const bool follow = hasRoad && preferRoads && a.distance(b) > 5;
    if (!follow && straight(a, b))
        return {b};
    int start = -1;
    double shortest = 1;
    for (int x = col(a.x) - 2; x <= col(a.x) + 2; x++)
        for (int z = row(a.z) - 2; z <= row(a.z) + 2; z++) {
            if (x < 0 || x >= cols || z < 0 || z >= rows)
                continue;
            const int k = z * cols + x;
            auto& q = grid[k];
            auto d = q.p.distance(a);
            if (q.pass && d < shortest && straight(a, q.p)) {
                start = k;
                shortest = d;
            }
        }
    if (start < 0)
        return {};
    const int delta[] = {1, -1, cols, -cols, cols + 1, -cols - 1, cols - 1, 1 - cols};
    const double inf = std::numeric_limits<double>::infinity();
    int best = start;
    double score = inf;
    std::vector<double> cost(grid.size(), inf);
    std::vector<int> prev(grid.size(), -1);
    std::vector<bool> done(grid.size());
    // Keep the same tie ordering as the authored paths. This affects which side
    // of a building two residents use when meeting at the end of the street.
    struct Entry {
        int index;
        double f;
    };
    std::vector<Entry> heap;
    auto push = [&](int index, double f) {
        size_t k = heap.size();
        heap.emplace_back();
        while (k && heap[(k - 1) / 2].f > f) {
            heap[k] = heap[(k - 1) / 2];
            k = (k - 1) / 2;
        }
        heap[k] = {index, f};
    };
    auto pop = [&]() {
        int index = heap.front().index;
        auto item = heap.back();
        heap.pop_back();
        if (!heap.empty()) {
            size_t k = 0;
            while (2 * k + 1 < heap.size()) {
                size_t i = k * 2 + 1;
                if (i + 1 < heap.size() && heap[i + 1].f < heap[i].f)
                    i++;
                if (heap[i].f >= item.f)
                    break;
                heap[k] = heap[i];
                k = i;
            }
            heap[k] = item;
        }
        return index;
    };
    cost[start] = 0;
    push(start, 0);
    while (!heap.empty()) {
        int k = pop();
        if (done[k])
            continue;
        done[k] = true;
        auto& node = grid[k];
        double d = node.p.distance(b);
        if (d < score) {
            best = k;
            score = d;
        }
        if (d <= step * 1.06 && straight(node.p, b)) {
            best = k;
            break;
        }
        for (int j = 0; j < 8; j++) {
            int i = k + delta[j];
            if (i < 0 || i >= int(grid.size()) || done[i])
                continue;
            auto& q = grid[i];
            if (!q.pass || abs(q.p.x - node.p.x) > step * 1.1)
                continue;
            double total = cost[k] + step * (j < 4 ? 1. : std::numbers::sqrt2) *
                                         (follow ? (node.cost + q.cost) / 2 : 1.);
            if (cost[i] <= total)
                continue;
            if (!node.edge[j])
                node.edge[j] = q.edge[j ^ 1] = straight(node.p, q.p) ? 1 : -1;
            if (node.edge[j] < 0)
                continue;
            cost[i] = total;
            prev[i] = k;
            push(i, total + q.p.distance(b));
        }
    }
    std::vector<Point> raw, result;
    for (int i = best; i != -1; i = prev[i])
        raw.push_back(grid[i].p);
    std::reverse(raw.begin(), raw.end());
    if (straight(grid[best].p, b))
        raw.push_back(b);
    // Keep bends near roads and never simplify through walls.
    for (size_t j = 0; j < raw.size();) {
        auto end = j;
        for (size_t k = j + 1; k < raw.size(); k++) {
            auto q = raw[k];
            if (follow && (a.distance(q) > 5 ||
                           raw[(k + j) / 2].distance({(q.x + a.x) * .5, (q.z + a.z) * .5}) > .57))
                break;
            if (!straight(a, q))
                break;
            end = k;
        }
        a = raw[end];
        result.push_back(a);
        j = end + 1;
    }
    return result;
}

Daylight climate(double m) {
    const double h = std::fmod(m, 1440.) / 60.;
    auto blend = [&](double a, double b) {
        double q = std::clamp((h - a) / (b - a), 0., 1.);
        return q * q * (3 - 2 * q);
    };
    const double light = blend(4.93, 7.621) * (1 - blend(16.77, 19.653));
    return {h, 1 + std::floor(m / 1440), light, 1 - light,
            std::max({0., 1 - abs(h - 6.25) / 1.79, 1 - abs(h - 18.1) / 1.81})};
}
double nextTime(double m, int slot) {
    const int times[] = {360, 720, 1080, 1260};
    int target = times[std::clamp(slot, 0, 3)];
    return std::floor(m / 1440) * 1440 + target + (std::fmod(m, 1440.) >= target ? 1440 : 0);
}
Crop growth(double seconds, double elapsed) {
    double left = std::max(0., std::ceil(seconds - elapsed));
    return {left ? (left <= seconds * .55 ? 3 : 2) : 4, left};
}
void Gait::update(double speed, double dt) {
    const double w = std::min(1., std::sqrt(speed / 3.6));
    amount += (w - amount) * (1 - std::exp(-13 * dt));
    if (speed > 0)
        phase = std::fmod(phase + dt * (2.4 + speed * 1.65), 2 * std::numbers::pi);
}
Pose animate(const Skeleton& a) {
    const auto [t, walk, wave, stridePhase, riding, response, lively, phase, tilt, spread, stride,
                holding] = a;
    double talk = std::clamp(response - t, 0., 1.), ping = talk * sin((response - t) * 9.7);
    double breath = sin(t * 2.46 + phase), step = sin(stridePhase), heel = cos(stridePhase);
    double eyes = (1 + .128 * talk) *
                  (1 - .94 * std::pow(std::max(0., cos(t * (1.391 + .197 * lively) + phase)), 190));
    Pose p{1 + abs(ping) * .583,
           -.276 - .011 * abs(ping),
           .055 * walk * walk,
           .062 * step * walk,
           breath * .012 + walk * abs(heel) * .053,
           -.022 + breath * .021 + walk * .049 + ping * .087,
           sin(t * 1.47 + phase) * .048,
           tilt + .038 * sin(t * 1.67 + phase) + wave * lively * .099,
           eyes,
           -.125 * (1 - eyes)};
    for (int i = 0; i < 2; i++) {
        int s = i * 2 - 1, j = 10 + i * 5;
        p[j] = step * .64 * s * walk - .095 - (!i && holding ? .286 : 0);
        p[j + 1] = s * (spread + .034 * breath + (i ? wave * (1.31 + lively * .6 + sin(t * 12) * .26) : 0));
        p[j + 2] = riding ? -.422 : -step * stride * s * walk;
        p[j + 3] = riding ? s * .867 : 0;
        p[j + 4] = .559 + walk * .073 * std::max(0., s * heel);
    }
    return p;
}
} // namespace town
