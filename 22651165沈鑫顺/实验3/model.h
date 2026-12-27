#ifndef MODEL_H
#define MODEL_H
#include "resources.h"

typedef struct { float x, y, z; } Vec;
static inline Vec add(Vec a, Vec b) { return (Vec){a.x+b.x, a.y+b.y, a.z+b.z}; }
static inline Vec mul(Vec a, float k) { return (Vec){a.x*k, a.y*k, a.z*k}; }
static inline Vec cross(Vec a, Vec b)
{
    return (Vec){a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}

typedef struct {
    char name[48];
    GLuint list;
} Part;

typedef struct {
    Part parts[64];
    int count, vertices, triangles;
} Model;

int loadStation(Model *model);
void freeModel(Model *model);
#endif
