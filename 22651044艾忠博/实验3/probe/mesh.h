#ifndef MESH_H
#define MESH_H

#include <stdbool.h>

typedef struct { float p[3], n[3]; } Vertex;
typedef struct { char name[64]; float kd[3], ks[3], ke[3], ns; } Material;
typedef struct { int first, count, material; char name[64]; } Part;
typedef struct {
    Vertex *vertices;
    int count;
    Part *parts;
    int partCount;
    Material *materials;
    int materialCount;
    int positionCount;
} Mesh;

// Each part is a contiguous range of triangle vertices with one material.
bool loadMesh(const char *path, Mesh *mesh);
void freeMesh(Mesh *mesh);

#endif
