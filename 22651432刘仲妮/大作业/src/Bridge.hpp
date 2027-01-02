#pragma once
#import <JavaScriptCore/JavaScriptCore.h>
#include "Stage.hpp"
#include "Simulation.hpp"
#include "Activities.hpp"
#include <map>

namespace town {
struct Bridge {
    Stage renderer;
    Festival festival;
    std::map<int, Navigation> maps;
    std::map<int, Schedule> schedules;
    int serial = 0;
    int failures = 0;
    bool testing;
    std::filesystem::path storage;
    Bridge(const std::filesystem::path& root, const std::filesystem::path& saveDir, bool test, bool low);
    void bind(JSContext* context);
};
} // namespace town
