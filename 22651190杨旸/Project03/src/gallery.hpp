#pragma once
#include "camera.hpp"
#include "interaction.hpp"
#include "shadow.hpp"
#include "exhibit.hpp"

inline constexpr float hallFov=49.f;
inline constexpr float standX=2.65f,standHalf=.82f,standTop=.81f;
class Hall {
    unsigned vao=0,vbo=0,program,plaques=0;
    int count=0,standStart=0;
    ShadowMaps shadow;
    glm::mat4 worlds[3];
public:
    void setup(const Gallery&,unsigned depthProgram,Interaction&);
    explicit Hall(unsigned shader);
    ~Hall();
    Hall(const Hall&)=delete;
    Hall& operator=(const Hall&)=delete;
    void render(const Gallery&,const WalkCamera&,float aspect,bool verify,bool shadows) const;
};
