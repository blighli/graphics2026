#ifndef SOLAR_H
#define SOLAR_H

#include "math3d.h"

#include <stdbool.h>

#define BODY_COUNT 10
#define GRID_Y (-2.80f)
#define SATURN_RING_INNER 1.25f
#define SATURN_RING_OUTER 2.25f

enum {
    BODY_SUN = 0,
    BODY_MERCURY,
    BODY_VENUS,
    BODY_EARTH,
    BODY_MOON,
    BODY_MARS,
    BODY_JUPITER,
    BODY_SATURN,
    BODY_URANUS,
    BODY_NEPTUNE
};

typedef struct {
    int id;
    int parent_id;
    const char *name_en;
    const char *name_zh;
    const char *tex_file;
    float radius;
    float orbit_radius;
    float orbit_speed;
    float spin_speed;
    float axial_tilt;
    float orbit_inc;
    float phase0;
    float spec_strength;
    float shininess;
    Vec3 base_color;

    Vec3 position;
    Mat4 model;
    Mat3 normal_mat;
} Planet;

typedef struct {
    Planet bodies[BODY_COUNT];
    Mat4 saturn_ring_model;
} SolarSystem;

void solar_init(SolarSystem *sys);
void solar_update(SolarSystem *sys, double sim_time);
int solar_pick(const SolarSystem *sys, double mx, double my, int win_w, int win_h, Mat4 view, Mat4 proj);

#endif
