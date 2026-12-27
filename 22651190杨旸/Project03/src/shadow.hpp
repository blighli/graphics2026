#pragma once
#include <glm/glm.hpp>
class Gallery;
class ShadowMaps {
    unsigned depth[2]{}, fbo=0;
    glm::mat4 vp[2];
    glm::vec3 lamps[2];
public:
    ShadowMaps()=default;
    ShadowMaps(const ShadowMaps&)=delete;
    ShadowMaps& operator=(const ShadowMaps&)=delete;
    ~ShadowMaps();
    void build(unsigned shader,const Gallery&,const glm::mat4* worlds,
               unsigned vao,int start,int count);
    void bind(unsigned shader,bool enabled) const;
};
