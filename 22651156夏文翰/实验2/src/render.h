#ifndef RENDER_H
#define RENDER_H

#include "gl_api.h"
#include "math3d.h"
#include "solar.h"

#include <stdbool.h>

typedef struct {
    SolarSystem solar;
    float cam_yaw;
    float cam_pitch;
    float cam_dist;
    Vec3 cam_target;
    int selected;
    double sim_time;
    bool paused;
    bool lighting;
    bool textures;
    bool show_grid;
    bool show_orbits;
} SceneState;

typedef struct {
    GLuint vao;
    GLuint vbo;
    GLuint ebo;
    GLsizei count;
    GLenum mode;
} SimpleMesh;

typedef struct {
    GLuint planet_prog;
    GLuint ring_prog;
    GLuint line_prog;
    GLuint label_prog;

    GLuint body_tex[BODY_COUNT];
    GLuint ring_tex;
    GLuint label_tex;

    SimpleMesh sphere;
    SimpleMesh ring;
    SimpleMesh grid;
    SimpleMesh circle;
    SimpleMesh sel_ribbon;
    SimpleMesh quad2d;
} Renderer;

void scene_reset(SceneState *s);
Vec3 scene_camera_eye(const SceneState *s);
Mat4 scene_camera_view(const SceneState *s);
Mat4 scene_camera_proj(const SceneState *s, int win_w, int win_h);

bool render_init(Renderer *r, const char *root_dir, const SolarSystem *sys);
void render_frame(const Renderer *r, const SceneState *s, int fb_w, int fb_h, int win_w, int win_h);
void render_destroy(Renderer *r);

#endif
