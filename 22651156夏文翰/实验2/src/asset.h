#ifndef ASSET_H
#define ASSET_H

#include "gl_api.h"

#include <stdbool.h>
#include <stddef.h>

bool asset_find_root(const char *argv0, char *out_root, size_t out_cap);
bool asset_join_path(const char *root, const char *rel, char *out, size_t out_cap);
GLuint asset_load_shader(const char *vert_path, const char *frag_path);
GLuint asset_load_bmp_texture(const char *bmp_path, bool repeat_u, bool mipmap);

#endif
