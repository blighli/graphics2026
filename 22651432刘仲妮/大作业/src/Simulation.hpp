#pragma once
#include "World.hpp"
#include <map>
#include <string>
namespace town {
struct Calendar {
    int day, hour, season, date, weather, next;
    bool festival, wet;
};
Calendar dateAt(double minutes);
std::vector<int> fishPool(int place, int hour, bool wet, int weather, int season);
bool canTend(int stage, bool tilled, int tool);
struct Bite {
    double power, alarm, progress;
    bool balanced = false, lost = false;
    void reel(double dt, double time, int fish, bool pulling, bool teaching, bool withFriend);
};
struct Recipe {
    static double heat(int recipe, double t);
    static double target(int recipe);
    static int grade(double temperature, double ideal);
    static std::array<int, 5> finish(int available, int cooked, int stock, int leaves, int best, int rank);
};
struct Relation {
    double score{}, remaining{};
    bool friends = false;
    Relation(double visits, double gifts, double shared);
};
struct Movement {
    Point position;
    double rotation, travel;
};
Movement move(const Navigation& nav, Point, double rotation, double dx, double dz, double speed, double dt);
struct Visit {
    Point position;
    double angle{}, speed{};
    bool travelling{};
};
struct Stop {
    Point from, to, focus;
    int resident;
    double elapsed, remaining, speed, scale;
    bool first, last, indoor, bridge, skate, attentive;
};
// A route is sampled by in-game time, so skipping hours and reloading saves
// need no simulation of the intervening frames.
class Schedule {
    struct Segment {
        Point start, dir;
        double offset, end;
    };
    struct Route {
        std::vector<Segment> parts;
        double length = 0;
    };
    std::map<std::array<double, 4>, Route> cache;
    const Route& route(Navigation&, Point, Point);

  public:
    Visit sample(Navigation&, const Stop&);
};
} // namespace town
