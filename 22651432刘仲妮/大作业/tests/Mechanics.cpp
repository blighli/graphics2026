#include "Simulation.hpp"
#include "Activities.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace {
using namespace town;
void check(bool value, const char* description) {
    if (!value)
        throw std::runtime_error(description);
}
void routes() {
    constexpr double a = 0.7071067811865476;
    Navigation town({-8, 8, -6, 6}, .25, {{0, 0, 1, 0, 0, 0, 1}, {4, 2, 0, 1.2, .4, a, a}},
                    {{-6, -2, 6, -2, 1.8}, {-6, 0, -6, -2, 1.5}, {6, -2, 6, 0, 1.5}});
    Point start{-6, 0}, finish{6, 0};
    check(town.clear(start) && !town.clear({0, 0}) && !town.clear({8.1, 0}), "bounds and circle");
    check(!town.clear({4.7, 1.3}) && town.clear({4.7, 2.7}), "rotated rectangle");
    check(!town.straight(start, finish), "obstructed segment");
    for (bool roads : {false, true}) {
        auto path = town.path(start, finish, roads);
        check(!path.empty() && path.back().distance(finish) < .001, "reach destination");
        Point previous = start;
        for (auto p : path) {
            check(town.straight(previous, p), "every path segment clears the obstacles");
            previous = p;
        }
    }
    auto along = move(town, {-1.3, 0}, 0, 1, 1, 3, .06);
    check(along.position.x == -1.3 && along.position.z > 0, "slide along wall");
    auto diagonal = move(town, start, 0, 1, 1, 4, .05);
    check(std::abs(diagonal.travel - .2) < 1e-6, "diagonal motion");
    Schedule people;
    Stop visit{start, finish, {}, 0, 0, 90, 1, 1, false, false, true, false, false, false};
    for (int i = 0; i < 40; i++) {
        visit.elapsed = i * .5;
        visit.remaining = 90 - visit.elapsed;
        auto s = people.sample(town, visit);
        check(town.clear(s.position), "resident path");
        check(people.sample(town, visit).position.distance(s.position) < 1e-7, "deterministic time jump");
    }
    check(people.sample(town, visit).position.distance(finish) < .001, "enter house");
}
void activities() {
    const std::vector<Bed> beds{{{0, 0}, 0, true, true, true},
                                {{1.96, 0}, 1, true, false, true},
                                {{6, 6}, 0, true, false, true},
                                {{6, 8}, 1, false, false, false}};
    check(yields(beds, true) == std::vector<int>({3, 2, 1, 0}), "batch harvest bonuses");
    Festival game(47);
    using R = Festival::Result;
    game.start(0);
    game.pick(0);
    check(game.pick(0) == R::None && game.round == 0, "do not match a card to itself");
    for (int i = 1; i < 6; i++)
        if (game.pairs[i] != game.pairs[0]) {
            check(game.pick(i) == R::Miss, "pair mismatch");
            break;
        }
    for (int id = 0; id < 3; id++)
        for (int i = 0; i < 6; i++)
            if (game.pairs[i] == id)
                game.pick(i);
    check(game.won && game.matched == 63, "spring");
    game.start(1);
    check(game.pick(0) == R::None, "summer preview");
    game.endPreview();
    check(game.pick((game.fireworks[0] + 1) % 4) == R::Replay, "replay fireworks");
    for (int n = 0; n < 3; n++) {
        game.endPreview();
        auto colors = game.fireworks;
        check(colors.size() == 3 + n, "sequence length");
        for (int c : colors)
            game.pick(c);
    }
    check(game.won, "summer");
    game.start(2);
    game.pick(2);
    game.pick(2);
    check(!game.total && !game.selected, "undo selection");
    for (int mask = 1; mask < 32; mask++) {
        int sum = 0;
        for (int i = 0; i < 5; i++)
            if (mask & (1 << i))
                sum += game.weights[i];
        if (sum != game.target)
            continue;
        for (int i = 0; i < 5; i++)
            if (mask & (1 << i))
                game.pick(i);
        break;
    }
    check(game.won, "autumn");
    game.start(3);
    check(game.pick(0) == R::WrongSize && !game.round, "snowball size");
    for (int i : {2, 1, 0})
        game.pick(i);
    check(game.won && game.pick(0) == R::None, "winter, no duplicate prize");
}
void life() {
    for (int day = 0; day < 32; day++) {
        auto d = dateAt(day * 1440 + 9 * 60);
        check(d.day == day + 1 && d.hour == 9 && d.date == day % 4 + 1 && d.season == day / 4 % 4,
              "calendar");
        check(d.festival == (day % 4 == 3), "festival day");
    }
    check(dateAt(540 + 1440).wet && dateAt(540 + 15 * 1440).weather == 3, "rain and snow");
    check(nextTime(21 * 60, 0) == 1800 && nextTime(720, 1) == 2160, "skip to next day");
    check(climate(720).light > .99 && climate(1290).night > .99, "daylight");
    check(growth(20, 0).stage == 2 && growth(20, 14).stage == 3 && growth(20, 20).stage == 4, "growth");
    check(canTend(0, false, 1) && !canTend(0, true, 1) && canTend(4, true, 4), "tending");
    check(Relation(3, 2, 2).friends && !Relation(3, 2, 1).friends, "friendship");
    auto pool = fishPool(1, 20, false, 3, 3);
    check(std::count(pool.begin(), pool.end(), 4) == 2 && std::count(pool.begin(), pool.end(), 7) == 2,
          "fish pool");
    for (int fish = 0; fish < 8; fish++) {
        Bite bite{.38, 0, 0};
        for (int i = 0; i < 99; i++)
            bite.reel(.04, i * .04, fish, bite.power < .48, false, false);
        check(!bite.lost && bite.progress == 1, "land fish");
    }
    Bite escaped{1, 0, 0};
    for (int i = 0; i < 40; i++)
        escaped.reel(.05, i * .05, 1, true, false, false);
    check(escaped.lost && !escaped.progress, "line break");
    for (int recipe = 0; recipe < 9; recipe++) {
        const auto t = Recipe::target(recipe);
        check(Recipe::grade(t, t) == 3 && Recipe::grade(0, t) == 1, "baking score");
    }
    check(Recipe::finish(2, 5, 1, 8, 2, 3) == std::array{1, 6, 2, 10, 3}, "cooking inventory");
    check(Recipe::finish(0, 5, 1, 8, 2, 3) == std::array{0, 5, 1, 8, 2}, "no ingredients");
}
} // namespace
int main() {
    try {
        routes();
        life();
        activities();
        std::cout << "Town mechanics passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Failed: " << e.what() << "\n";
        return 1;
    }
}
