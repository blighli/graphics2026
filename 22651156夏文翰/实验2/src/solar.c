#include "solar.h"

#include <float.h>
#include <math.h>
#include <string.h>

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
    float r, g, b;
} PlanetDef;

/* Visual demonstration scale: keeps all 10 bodies and Saturn's ring well separated. */
static const PlanetDef k_defs[BODY_COUNT] = {
    {BODY_SUN,     -1,         "Sun",     "太阳",   "sun.bmp",     2.20f,  0.00f,  0.0f,   8.0f,   7.25f, 0.0f,    0.0f, 0.00f,  1.0f, 1.00f, 0.56f, 0.18f},
    {BODY_MERCURY, BODY_SUN,   "Mercury", "水星",   "mercury.bmp", 0.28f,  3.80f, 42.0f,  12.0f,   0.03f, 0.0f,   -8.0f, 0.06f, 16.0f, 0.66f, 0.63f, 0.59f},
    {BODY_VENUS,   BODY_SUN,   "Venus",   "金星",   "venus.bmp",   0.42f,  5.40f, 31.0f,  -6.0f, 177.40f, 0.0f, -118.0f, 0.14f, 24.0f, 0.85f, 0.72f, 0.46f},
    {BODY_EARTH,   BODY_SUN,   "Earth",   "地球",   "earth.bmp",   0.50f,  7.60f, 22.0f,  55.0f,  23.40f, 0.0f,   28.0f, 0.36f, 48.0f, 0.22f, 0.48f, 0.82f},
    {BODY_MOON,    BODY_EARTH, "Moon",    "月球",   "moon.bmp",    0.17f,  1.25f, 95.0f,  95.0f,   6.70f, 5.1f,  -20.0f, 0.05f, 12.0f, 0.74f, 0.74f, 0.76f},
    {BODY_MARS,    BODY_SUN,   "Mars",    "火星",   "mars.bmp",    0.36f, 10.20f, 16.0f,  50.0f,  25.20f, 0.0f,   74.0f, 0.08f, 16.0f, 0.78f, 0.36f, 0.24f},
    {BODY_JUPITER, BODY_SUN,   "Jupiter", "木星",   "jupiter.bmp", 1.15f, 14.00f, 10.0f,  85.0f,   3.10f, 0.0f, -135.0f, 0.16f, 28.0f, 0.82f, 0.68f, 0.52f},
    {BODY_SATURN,  BODY_SUN,   "Saturn",  "土星",   "saturn.bmp",  0.95f, 18.60f,  7.2f,  75.0f,  26.70f, 0.0f,   16.0f, 0.15f, 24.0f, 0.86f, 0.76f, 0.54f},
    {BODY_URANUS,  BODY_SUN,   "Uranus",  "天王星", "uranus.bmp",  0.62f, 23.20f,  4.8f, -45.0f,  97.80f, 0.0f,  -55.0f, 0.18f, 32.0f, 0.54f, 0.82f, 0.86f},
    {BODY_NEPTUNE, BODY_SUN,   "Neptune", "海王星", "neptune.bmp", 0.60f, 27.20f,  3.6f,  48.0f,  28.30f, 0.0f, -152.0f, 0.20f, 32.0f, 0.28f, 0.44f, 0.88f},
};

void solar_init(SolarSystem *sys) {
    memset(sys, 0, sizeof(*sys));
    for (int i = 0; i < BODY_COUNT; ++i) {
        const PlanetDef *d = &k_defs[i];
        Planet *b = &sys->bodies[i];
        b->id = d->id;
        b->parent_id = d->parent_id;
        b->name_en = d->name_en;
        b->name_zh = d->name_zh;
        b->tex_file = d->tex_file;
        b->radius = d->radius;
        b->orbit_radius = d->orbit_radius;
        b->orbit_speed = d->orbit_speed;
        b->spin_speed = d->spin_speed;
        b->axial_tilt = d->axial_tilt;
        b->orbit_inc = d->orbit_inc;
        b->phase0 = d->phase0;
        b->spec_strength = d->spec_strength;
        b->shininess = d->shininess;
        b->base_color = vec3(d->r, d->g, d->b);
    }
    solar_update(sys, 0.0);
}

void solar_update(SolarSystem *sys, double sim_time) {
    for (int i = 0; i < BODY_COUNT; ++i) {
        Planet *b = &sys->bodies[i];
        if (b->parent_id < 0 || b->orbit_radius <= 0.0f) {
            b->position = vec3(0.0f, 0.0f, 0.0f);
        } else {
            Vec3 parent = sys->bodies[b->parent_id].position;
            float ang = (b->phase0 + (float)(sim_time * b->orbit_speed)) * DEG2RAD;
            float lx = b->orbit_radius * cosf(ang);
            float lz = b->orbit_radius * sinf(ang);
            float inc = b->orbit_inc * DEG2RAD;
            b->position = vec3_add(parent, vec3(lx, lz * sinf(inc), lz * cosf(inc)));
        }

        Mat4 t = mat4_translate(b->position);
        Mat4 tilt = mat4_rotate_z(b->axial_tilt * DEG2RAD);
        Mat4 spin = mat4_rotate_y((float)(sim_time * b->spin_speed) * DEG2RAD);
        Mat4 sc = mat4_scale(vec3(b->radius, b->radius, b->radius));
        b->model = mat4_mul(mat4_mul(t, tilt), mat4_mul(spin, sc));
        b->normal_mat = mat4_normal_matrix(b->model);
    }

    const Planet *sat = &sys->bodies[BODY_SATURN];
    sys->saturn_ring_model = mat4_mul(mat4_translate(sat->position),
                                      mat4_rotate_z(sat->axial_tilt * DEG2RAD));
}

int solar_pick(const SolarSystem *sys, double mx, double my, int win_w, int win_h, Mat4 view, Mat4 proj) {
    if (!sys || win_w <= 0 || win_h <= 0) {
        return -1;
    }

    float ndc_x = (float)(2.0 * mx / (double)win_w - 1.0);
    float ndc_y = (float)(1.0 - 2.0 * my / (double)win_h);

    Mat4 inv_vp;
    if (!mat4_inverse(mat4_mul(proj, view), &inv_vp)) {
        return -1;
    }

    Vec4 p0 = mat4_mul_vec4(inv_vp, (Vec4){ndc_x, ndc_y, -1.0f, 1.0f});
    Vec4 p1 = mat4_mul_vec4(inv_vp, (Vec4){ndc_x, ndc_y, 1.0f, 1.0f});
    if (fabsf(p0.w) < 1e-6f || fabsf(p1.w) < 1e-6f) {
        return -1;
    }

    Vec3 origin = vec3(p0.x / p0.w, p0.y / p0.w, p0.z / p0.w);
    Vec3 far_pt = vec3(p1.x / p1.w, p1.y / p1.w, p1.z / p1.w);
    Vec3 dir = vec3_norm(vec3_sub(far_pt, origin));

    int best_id = -1;
    float best_t = FLT_MAX;
    for (int i = 0; i < BODY_COUNT; ++i) {
        const Planet *b = &sys->bodies[i];
        Vec3 oc = vec3_sub(origin, b->position);
        float half_b = vec3_dot(oc, dir);
        float c = vec3_dot(oc, oc) - b->radius * b->radius;
        float disc = half_b * half_b - c;
        if (disc < 0.0f) continue;

        float root = sqrtf(disc);
        float t = -half_b - root;
        if (t <= 0.0f) t = -half_b + root;
        if (t > 0.0f && t < best_t) {
            best_t = t;
            best_id = b->id;
        }
    }
    return best_id;
}
