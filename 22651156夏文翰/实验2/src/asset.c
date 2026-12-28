#include "asset.h"

#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint16_t u16_le(const unsigned char *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t u32_le(const unsigned char *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static bool file_exists(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return false;
    fclose(fp);
    return true;
}

bool asset_join_path(const char *root, const char *rel, char *out, size_t out_cap) {
    if (!root || !rel || !out || out_cap == 0) return false;
    int n;
    if (root[0] == '\0' || strcmp(root, ".") == 0) {
        n = snprintf(out, out_cap, "%s", rel);
    } else {
        size_t len = strlen(root);
        char last = root[len - 1];
        if (last == '/' || last == '\\') {
            n = snprintf(out, out_cap, "%s%s", root, rel);
        } else {
            n = snprintf(out, out_cap, "%s/%s", root, rel);
        }
    }
    return n > 0 && (size_t)n < out_cap;
}

static void dir_of(const char *path, char *out, size_t cap) {
    const char *s1 = path ? strrchr(path, '/') : NULL;
    const char *s2 = path ? strrchr(path, '\\') : NULL;
    const char *last = s1;
    if (s2 && (!last || s2 > last)) last = s2;
    if (!last) {
        snprintf(out, cap, ".");
        return;
    }
    size_t len = (size_t)(last - path);
    if (len == 0) {
        snprintf(out, cap, "/");
        return;
    }
    if (len >= cap) len = cap - 1;
    memcpy(out, path, len);
    out[len] = '\0';
}

bool asset_find_root(const char *argv0, char *out_root, size_t out_cap) {
    char exe_dir[512], exe_parent[512];
    dir_of(argv0, exe_dir, sizeof(exe_dir));
    asset_join_path(exe_dir, "..", exe_parent, sizeof(exe_parent));

    const char *candidates[4] = {".", exe_dir, "..", exe_parent};
    for (int i = 0; i < 4; ++i) {
        char p1[512], p2[512];
        if (asset_join_path(candidates[i], "shaders/planet.vert", p1, sizeof(p1)) &&
            asset_join_path(candidates[i], "assets/sun.bmp", p2, sizeof(p2)) &&
            file_exists(p1) && file_exists(p2)) {
            snprintf(out_root, out_cap, "%s", candidates[i]);
            return true;
        }
    }
    return false;
}

static char *read_text(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        fprintf(stderr, "Cannot open file: %s\n", path);
        return NULL;
    }
    if (fseek(fp, 0, SEEK_END) != 0) { fclose(fp); return NULL; }
    long len = ftell(fp);
    if (len < 0) { fclose(fp); return NULL; }
    rewind(fp);

    char *buf = (char *)malloc((size_t)len + 1u);
    if (!buf) { fclose(fp); return NULL; }
    size_t got = fread(buf, 1, (size_t)len, fp);
    fclose(fp);
    if (got != (size_t)len) { free(buf); return NULL; }
    buf[len] = '\0';
    return buf;
}

static GLuint compile_stage(GLenum type, const char *path) {
    char *src = read_text(path);
    if (!src) return 0;
    GLuint s = glCreateShader(type);
    const GLchar *csrc = src;
    glShaderSource(s, 1, &csrc, NULL);
    glCompileShader(s);
    free(src);

    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(s, (GLsizei)sizeof(log), NULL, log);
        fprintf(stderr, "Shader compile error (%s):\n%s\n", path, log);
        glDeleteShader(s);
        return 0;
    }
    return s;
}

GLuint asset_load_shader(const char *vert_path, const char *frag_path) {
    GLuint vs = compile_stage(GL_VERTEX_SHADER, vert_path);
    if (!vs) return 0;
    GLuint fs = compile_stage(GL_FRAGMENT_SHADER, frag_path);
    if (!fs) { glDeleteShader(vs); return 0; }

    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint ok = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(prog, (GLsizei)sizeof(log), NULL, log);
        fprintf(stderr, "Shader link error:\n%s\n", log);
        glDeleteProgram(prog);
        return 0;
    }
    return prog;
}

GLuint asset_load_bmp_texture(const char *bmp_path, bool repeat_u, bool mipmap) {
    FILE *fp = fopen(bmp_path, "rb");
    if (!fp) {
        fprintf(stderr, "Cannot open BMP: %s\n", bmp_path);
        return 0;
    }
    if (fseek(fp, 0, SEEK_END) != 0) { fclose(fp); return 0; }
    long file_len = ftell(fp);
    if (file_len < 54) { fclose(fp); return 0; }
    rewind(fp);

    unsigned char h[54];
    if (fread(h, 1, 54, fp) != 54 || h[0] != 'B' || h[1] != 'M') {
        fclose(fp);
        return 0;
    }

    uint32_t off = u32_le(h + 10);
    uint32_t dib = u32_le(h + 14);
    int32_t width = (int32_t)u32_le(h + 18);
    int32_t raw_h = (int32_t)u32_le(h + 22);
    uint16_t planes = u16_le(h + 26);
    uint16_t bpp = u16_le(h + 28);
    uint32_t comp = u32_le(h + 30);

    if (raw_h == INT32_MIN) { fclose(fp); return 0; }
    bool top_down = (raw_h < 0);
    int32_t height = top_down ? -raw_h : raw_h;

    if (dib < 40 || planes != 1 || comp != 0 || (bpp != 24 && bpp != 32) ||
        width <= 0 || height <= 0 || width > 16384 || height > 16384) {
        fclose(fp);
        return 0;
    }

    size_t bpp_bytes = (size_t)(bpp / 8);
    size_t stride = ((size_t)width * bpp_bytes + 3u) & ~3u;
    size_t data_bytes = stride * (size_t)height;
    if ((size_t)off < 54u || (size_t)off + data_bytes > (size_t)file_len) {
        fclose(fp);
        return 0;
    }

    unsigned char *raw = (unsigned char *)malloc(data_bytes);
    unsigned char *rgba = (unsigned char *)malloc((size_t)width * (size_t)height * 4u);
    if (!raw || !rgba || fseek(fp, (long)off, SEEK_SET) != 0 ||
        fread(raw, 1, data_bytes, fp) != data_bytes) {
        free(raw);
        free(rgba);
        fclose(fp);
        return 0;
    }
    fclose(fp);

    for (int y = 0; y < height; ++y) {
        int dst_y = top_down ? (height - 1 - y) : y;
        const unsigned char *sr = raw + (size_t)y * stride;
        unsigned char *dr = rgba + (size_t)dst_y * (size_t)width * 4u;
        for (int x = 0; x < width; ++x) {
            const unsigned char *s = sr + (size_t)x * bpp_bytes;
            unsigned char *d = dr + (size_t)x * 4u;
            d[0] = s[2];
            d[1] = s[1];
            d[2] = s[0];
            d[3] = (bpp == 32) ? s[3] : 255u;
        }
    }
    free(raw);

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, repeat_u ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    if (mipmap) {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glGenerateMipmap(GL_TEXTURE_2D);
    } else {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    free(rgba);
    return tex;
}
