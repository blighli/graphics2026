#include "model.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char name[48];
    Vec diffuse, emission;
    float gloss;
} Material;

static int readMaterials(Material *table, int capacity)
{
    FILE *file = fopen("assets/station.mtl", "r");
    if (!file) return 0;
    int count = 0;
    char line[256], name[48];
    Material *m = NULL;
    while (fgets(line, sizeof line, file)) {
        if (sscanf(line, "newmtl %47s", name) == 1) {
            if (count == capacity) { count = 0; break; }
            m = &table[count++];
            strcpy(m->name, name);
        } else if (m) {
            sscanf(line, "Kd %f %f %f", &m->diffuse.x, &m->diffuse.y, &m->diffuse.z);
            sscanf(line, "Ke %f %f %f", &m->emission.x, &m->emission.y, &m->emission.z);
            sscanf(line, "Ns %f", &m->gloss);
        }
    }
    fclose(file);
    return count;
}

static int triangle(Vec a, Vec b, Vec c)
{
    Vec normal = cross(add(b, mul(a, -1)), add(c, mul(a, -1)));
    float length = sqrtf(normal.x*normal.x + normal.y*normal.y + normal.z*normal.z);
    if (length < 1e-10f) return 0;
    normal = mul(normal, 1.0f/length);
    glNormal3f(normal.x, normal.y, normal.z);
    glVertex3f(a.x, a.y, a.z);
    glVertex3f(b.x, b.y, b.z);
    glVertex3f(c.x, c.y, c.z);
    return 1;
}

/* The authored faces are convex. Only the position index in v/vt/vn is needed. */
static int face(Model *model, char *line, const Vec *points)
{
    Vec first = {0}, last = {0};
    int count = 0;
    for (char *token = strtok(line, " \r\n\t"); token; token = strtok(NULL, " \r\n\t")) {
        if (*token == '#') break;
        char *end;
        long index = strtol(token, &end, 10);
        if (!index || (*end && *end != '/')) return 0;
        if (index < 0) index += model->vertices + 1;
        if (index < 1 || index > model->vertices) return 0;
        Vec next = points[index-1];
        if (count == 0) first = next;
        if (count >= 2) model->triangles += triangle(first, last, next);
        last = next;
        ++count;
    }
    return count >= 3;
}

static int startPart(Model *model, const char *name)
{
    if (model->count >= (int)(sizeof model->parts / sizeof model->parts[0])) return 0;
    if (model->count) { glEnd(); glEndList(); }
    GLuint list = model->parts[0].list + model->count;
    Part *part = &model->parts[model->count++];
    strcpy(part->name, name);
    part->list = list;
    glNewList(list, GL_COMPILE);
    glBegin(GL_TRIANGLES);
    return 1;
}

static int applyMaterial(const Material *table, int size, const char *name)
{
    for (int i = 0; i < size; ++i) {
        const Material *m = table + i;
        if (strcmp(name, m->name)) continue;
        // Encode the solar-cell mask in the fourth color channel.
        glColor4f(m->diffuse.x, m->diffuse.y, m->diffuse.z, !strcmp(name, "silicon"));
        glTexCoord4f(m->emission.x, m->emission.y, m->emission.z, m->gloss);
        return 1;
    }
    return 0;
}

int loadStation(Model *model)
{
    model->parts[0].list = glGenLists(64);
    if (!model->parts[0].list) return 0;
    Material materials[32] = {0};
    int count = readMaterials(materials, 32);
    if (!count) return 0;
    FILE *file = fopen("assets/station.obj", "r");
    if (!file) return 0;
    Vec *points = NULL;
    int capacity = 0, lineNumber = 0, ok = 1;
    char line[4096], name[48], current[48] = "porcelain";
    while (ok && fgets(line, sizeof line, file)) {
        ++lineNumber;
        if (!strchr(line, '\n') && !feof(file)) { ok = 0; break; }
        if (!strncmp(line, "v ", 2)) {
            if (capacity == model->vertices) {
                if (capacity >= 4194304) { ok = 0; break; }
                capacity = capacity ? capacity * 2 : 1024;
                Vec *next = realloc(points, capacity * sizeof *points);
                if (!next) { ok = 0; break; }
                points = next;
            }
            Vec *v = &points[model->vertices++];
            ok = sscanf(line+2, "%f %f %f", &v->x, &v->y, &v->z) == 3;
        } else if (sscanf(line, "o %47s", name) == 1) {
            ok = startPart(model, name) && applyMaterial(materials, count, current);
        } else if (sscanf(line, "usemtl %47s", current) == 1) {
            if (model->count) ok = applyMaterial(materials, count, current);
        } else if (!strncmp(line, "f ", 2)) {
            if (!model->count) ok = startPart(model, "mesh") && applyMaterial(materials, count, current);
            if (ok) ok = face(model, line+2, points);
        }
    }
    if (model->count) { glEnd(); glEndList(); }
    ok = ok && !ferror(file) && model->triangles > 0 && glGetError() == GL_NO_ERROR;
    free(points);
    fclose(file);
    if (!ok) fprintf(stderr, "Failed to load station.obj near line %d\n", lineNumber);
    return ok;
}

void freeModel(Model *model)
{
    if (model->parts[0].list) glDeleteLists(model->parts[0].list, 64);
    *model = (Model){0};
}
