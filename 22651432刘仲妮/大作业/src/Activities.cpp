#include "Activities.hpp"
#include <algorithm>

namespace town {
std::vector<int> yields(std::span<const Bed> beds, bool ripeOnly) {
    std::vector<int> result;
    result.reserve(beds.size());
    for (const auto& bed : beds) {
        if (bed.crop < 0 || (ripeOnly && !bed.ripe)) {
            result.push_back(0);
            continue;
        }
        bool mixed = std::any_of(beds.begin(), beds.end(), [&](const Bed& other) {
            return other.watered && other.crop >= 0 && other.crop != bed.crop &&
                   bed.position.distance(other.position) < 2.05;
        });
        result.push_back(1 + int(mixed) + int(bed.tilled));
    }
    return result;
}
void Festival::start(int which) {
    season = which;
    preview = won = false;
    step = round = total = 0;
    matched = turned = selected = 0;
    first = -1;
    fireworks.clear();
    std::shuffle(pairs.begin(), pairs.end(), random);
    std::shuffle(weights.begin(), weights.end(), random);
    auto order = weights;
    std::shuffle(order.begin(), order.end(), random);
    target = order[0] + order[1] + order[2];
    if (season == 1)
        startPreview();
}
void Festival::startPreview() {
    preview = true;
    step = 0;
    fireworks.resize(3 + round);
    std::uniform_int_distribution<int> color(0, 3);
    for (auto& slot : fireworks)
        slot = color(random);
}
Festival::Result Festival::finish() {
    won = true;
    return Result::Complete;
}
Festival::Result Festival::pick(int i) {
    constexpr int counts[]{6, 4, 5, 3};
    if (season < 0 || season > 3 || i < 0 || i >= counts[season] || won || preview)
        return Result::None;
    const unsigned bit = 1u << i;
    switch (season) {
    case 0: {
        if ((matched & bit) || i == first)
            return Result::None;
        if (first < 0) {
            turned = bit;
            first = i;
            return Result::Reveal;
        }
        turned |= bit;
        bool equal = pairs[first] == pairs[i];
        first = -1;
        if (!equal)
            return Result::Miss;
        matched |= turned;
        turned = 0;
        return ++round == 3 ? finish() : Result::Match;
    }
    case 1:
        if (fireworks[step] != i) {
            startPreview();
            return Result::Replay;
        }
        if (++step < int(fireworks.size()))
            return Result::Advance;
        if (++round == 3)
            return finish();
        startPreview();
        return Result::NextRound;
    case 2:
        selected ^= bit;
        total += (selected & bit) ? weights[i] : -weights[i];
        return total == target ? finish() : Result::Weigh;
    case 3:
        if (i != 2 - round)
            return Result::WrongSize;
        return ++round == 3 ? finish() : Result::Advance;
    default:
        return Result::None;
    }
}
} // namespace town
