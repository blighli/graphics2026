#pragma once
#include <glm/glm.hpp>
#include <vector>

struct RoomMesh {
    struct Point { glm::vec3 p,n; glm::vec2 uv; float surface; };
    std::vector<Point> vertices;
    void box(glm::vec3 center,glm::vec3 size,int surface,float tilt=0);
    void bevel(glm::vec3 center,glm::vec3 size,int surface,float radius);
    void lamp(float x,float z);
};
