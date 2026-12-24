#pragma once
#include <array>
#include <glm/glm.hpp>

struct Interaction {
    struct Bounds { glm::vec3 low,high; };
    std::array<Bounds,3> boxes{};
    int target=0;
    int detect(glm::vec3 eye,glm::vec3 direction) const;
};
void checkInteraction();
