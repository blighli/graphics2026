#pragma once
#include "World.hpp"
#include <random>

namespace town {
// Snapshot all beds before harvesting. Removing an earlier crop must not
// invalidate the intercropping bonus of its neighbours in the same batch.
struct Bed {
    Point position;
    int crop; // -1 = empty
    bool watered;
    bool tilled;
    bool ripe;
};
std::vector<int> yields(std::span<const Bed> beds, bool ripeOnly);

// UI code owns the cards and labels. A round's answers, progress and
// completion are owned by the game, independent of the view's button state.
class Festival {
  public:
    enum class Result { None, Reveal, Match, Miss, Advance, Replay, NextRound, Weigh, WrongSize, Complete };
    explicit Festival(unsigned seed = std::random_device{}()) : random(seed) {}
    void start(int season);
    Result pick(int button);
    void endPreview() { preview = false; }
    int season = -1;
    std::array<int, 6> pairs{0, 0, 1, 1, 2, 2};
    std::array<int, 5> weights{2, 3, 4, 6, 8};
    std::vector<int> fireworks;
    int target{}, total{}, round{}, step{};
    unsigned matched{}, turned{}, selected{};
    bool preview{}, won{};

  private:
    std::mt19937 random;
    int first = -1;
    void startPreview();
    Result finish();
};
} // namespace town
