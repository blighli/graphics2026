#include "Simulation.hpp"
#include <algorithm>

namespace town {
using std::cos;
using std::sin;
Calendar dateAt(double m) {
    static constexpr int weather[4][4] = {{1, 0, 0, 1}, {2, 2, 1, 0}, {0, 0, 2, 1}, {1, 0, 0, 0}};
    if (!std::isfinite(m) || m < 0)
        m = 0;
    auto dayIndex = static_cast<int>(std::min(2.e9, std::floor(m / 1440)));
    const int h = int(std::fmod(m, 1440.) / 60), s = dayIndex / 4 % 4, d = dayIndex % 4;
    int w = weather[d][h / 6];
    if (s == 3 && (w == 2 || d == 3))
        w = 3;
    return {dayIndex + 1, h, s, d + 1, w, dayIndex + 4 - d, d == 3, w == 2};
}
std::vector<int> fishPool(int place, int hour, bool wet, int weather, int season) {
    bool night = hour < 6 || hour >= 18;
    std::vector<int> pool{0, place ? (night ? 6 : 5) : (night ? 3 : 1)};
    if (!place && wet)
        pool.insert(pool.end(), {2, 2});
    if (place && weather >= 2)
        pool.insert(pool.end(), {4, 4});
    if (season == 3)
        pool.insert(pool.end(), {7, 7});
    return pool;
}
bool canTend(int stage, bool tilled, int tool) {
    if (!stage)
        return tool == 2 || (tool == 1 && !tilled);
    return (tool == 3 && stage == 1) || (tool == 4 && stage == 4);
}
void Bite::reel(double dt, double elapsed, int fish, bool pulling, bool teaching, bool withFriend) {
    power = std::clamp(power + dt * ((pulling ? .5 : -.406) + .145 * sin(elapsed * 4.12 + fish)), 0., 1.);
    balanced = power >= .24 && power <= .76;
    alarm = power > .94 || power < .06 ? alarm + dt : 0;
    if (balanced)
        progress = std::min(1., progress + dt * .292);
    lost = alarm > (teaching ? 4. : withFriend ? 1.86 : 1.22);
}
double Recipe::heat(int recipe, double t) {
    return .5 - .5 * cos(t * (1.86 + recipe * .089));
}
double Recipe::target(int recipe) {
    constexpr double center[] = {.6, .48, .68, .54, .38, .51, .63, .44, .56};
    return center[std::clamp(recipe, 0, 8)];
}
int Recipe::grade(double temp, double ideal) {
    double e = std::abs(temp - ideal);
    return e < .105 ? 3 : e < .24 ? 2 : 1;
}
std::array<int, 5> Recipe::finish(int available, int cooked, int stock, int leaves, int best, int rank) {
    if (available <= 0 || rank < 1 || rank > 3)
        return {available, cooked, stock, leaves, best};
    return {available - 1, cooked + 1, stock + 1, leaves + rank - 1, std::max(best, rank)};
}
Relation::Relation(double visits, double gifts, double shared) {
    auto count = [](double n) { return n > 0 && n <= 9007199254740991. && std::floor(n) == n ? n : 0.; };
    score = count(visits) + count(gifts) * 2 + count(shared);
    remaining = std::max(0., 9 - score);
    friends = score >= 9;
}
Movement move(const Navigation& nav, Point p, double rot, double dx, double dz, double speed, double dt) {
    const double length = std::hypot(dx, dz);
    if (length < .0001)
        return {p, rot, 0};
    double factor = dt * speed / length;
    dx *= factor;
    dz *= factor;
    const Point old = p;
    if (nav.clear({p.x + dx, p.z + dz})) {
        p.x += dx;
        p.z += dz;
    } else if (nav.clear({p.x + dx, p.z}))
        p.x += dx;
    else if (nav.clear({p.x, p.z + dz}))
        p.z += dz;
    double angle = std::atan2(dx, dz) - rot;
    rot += std::atan2(sin(angle), cos(angle)) * (1 - std::exp(-16 * dt));
    return {p, rot, p.distance(old)};
}
const Schedule::Route& Schedule::route(Navigation& nav, Point a, Point b) {
    auto [it, inserted] = cache.try_emplace(std::array{a.x, a.z, b.x, b.z});
    auto& r = it->second;
    if (!inserted)
        return r;
    for (auto p : nav.path(a, b, true)) {
        double d = a.distance(p);
        if (d > 1.e-5) {
            r.parts.push_back({a, {(p.x - a.x) / d, (p.z - a.z) / d}, r.length, r.length + d});
            r.length += d;
        }
        a = p;
    }
    return r;
}
Visit Schedule::sample(Navigation& nav, const Stop& stop) {
    const auto [from, to, focus, i, elapsed, remaining, speed, scale, first, last, indoor, bridge, skate,
                attentive] = stop;
    double duration = 0.;
    if (!first) {
        const Route& r = route(nav, from, to);
        duration = std::min(r.length * scale / speed, elapsed + remaining - (last ? 0 : 16));
        if (elapsed < duration && !r.parts.empty()) {
            double distance = r.length * elapsed / duration;
            auto it = std::lower_bound(r.parts.begin(), r.parts.end(), distance,
                                       [](const Segment& s, double d) { return s.end < d; });
            const auto& a = it == r.parts.end() ? r.parts.back() : *it;
            double dx = distance - a.offset;
            return {{a.start.x + a.dir.x * dx, a.start.z + a.dir.z * dx},
                    std::atan2(a.dir.x, a.dir.z),
                    r.length / duration,
                    true};
        }
    }
    Visit v{to, sin(i * 2.723) * .78};
    if (indoor)
        return v;
    const double t = elapsed - duration, phase = .39 * (t + i * 3.17), amplitude = skate ? 1.49 : .48;
    double offset = amplitude * sin(phase) * std::min({1., t / 3, remaining / 3});
    Point next{to.x + (bridge ? 0 : offset), to.z + (bridge ? offset : .29 * offset)};
    if (nav.straight(to, next)) {
        v.position = next;
        v.speed = std::abs(cos(phase)) * amplitude * .39;
    }
    if (skate)
        v.angle = cos(phase) * 1.34;
    else if (attentive) {
        double aim = std::atan2(focus.x - to.x + (i % 2 ? .31 : -.31), focus.z - 1.6 - to.z);
        double weight = (sin(phase * .53) + 1) * .338;
        v.angle = v.angle * (1 - weight) + aim * weight;
    }
    return v;
}
} // namespace town
