#include "render.h"
#include "asset.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void scene_reset(SceneState *s) {
    s->cam_yaw = -18.0f;
    s->cam_pitch = 25.0f;
    s->cam_dist = 52.0f;
    s->cam_target = vec3(0.0f, -0.4f, 0.0f);
    s->selected = -1;
    s->sim_time = 0.0;
    s->paused = false;
    s->lighting = true;
    s->textures = true;
    s->show_grid = true;
    s->show_orbits = true;
    solar_update(&s->solar, 0.0);
}

Vec3 scene_camera_eye(const SceneState *s) {
    float yaw = s->cam_yaw * DEG2RAD;
    float pitch = s->cam_pitch * DEG2RAD;
    float cp = cosf(pitch);
    return vec3_add(s->cam_target, vec3(
        s->cam_dist * cp * sinf(yaw),
        s->cam_dist * sinf(pitch),
        s->cam_dist * cp * cosf(yaw)
    ));
}

Mat4 scene_camera_view(const SceneState *s) {
    return mat4_look_at(scene_camera_eye(s), s->cam_target, vec3(0.0f, 1.0f, 0.0f));
}

Mat4 scene_camera_proj(const SceneState *s, int win_w, int win_h) {
    (void)s;
    float aspect = (win_w > 0 && win_h > 0) ? ((float)win_w / (float)win_h) : 1.0f;
    return mat4_perspective(42.0f * DEG2RAD, aspect, 0.1f, 300.0f);
}

static SimpleMesh make_uv_sphere(int lon_segs, int lat_segs) {
    SimpleMesh m = {0, 0, 0, 0, GL_TRIANGLES};
    int cols = lon_segs + 1;
    size_t vcount = (size_t)(lat_segs + 1) * (size_t)cols;
    size_t icount = (size_t)lon_segs * (size_t)lat_segs * 6u;

    float *verts = (float *)malloc(vcount * 8u * sizeof(float));
    unsigned int *idx = (unsigned int *)malloc(icount * sizeof(unsigned int));
    if (!verts || !idx) {
        free(verts);
        free(idx);
        return m;
    }

    size_t vi = 0;
    for (int i = 0; i <= lat_segs; ++i) {
        float v = (float)i / (float)lat_segs;
        float phi = (v - 0.5f) * PI_F;
        float sp = sinf(phi), cp = cosf(phi);
        for (int j = 0; j <= lon_segs; ++j) {
            float u = (float)j / (float)lon_segs;
            float lon = (u - 0.5f) * 2.0f * PI_F;
            float x = cp * sinf(lon), y = sp, z = cp * cosf(lon);
            verts[vi++] = x; verts[vi++] = y; verts[vi++] = z;
            verts[vi++] = x; verts[vi++] = y; verts[vi++] = z;
            verts[vi++] = u; verts[vi++] = v;
        }
    }

    size_t ii = 0;
    for (int i = 0; i < lat_segs; ++i) {
        unsigned int r0 = (unsigned int)(i * cols);
        unsigned int r1 = (unsigned int)((i + 1) * cols);
        for (int j = 0; j < lon_segs; ++j) {
            unsigned int a = r0 + (unsigned int)j;
            unsigned int b = a + 1u;
            unsigned int c = r1 + (unsigned int)j + 1u;
            unsigned int d = r1 + (unsigned int)j;
            idx[ii++] = a; idx[ii++] = b; idx[ii++] = c;
            idx[ii++] = a; idx[ii++] = c; idx[ii++] = d;
        }
    }

    glGenVertexArrays(1, &m.vao);
    glGenBuffers(1, &m.vbo);
    glGenBuffers(1, &m.ebo);
    glBindVertexArray(m.vao);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(vcount * 8u * sizeof(float)), verts, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(icount * sizeof(unsigned int)), idx, GL_STATIC_DRAW);

    GLsizei stride = (GLsizei)(8u * sizeof(float));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (const void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (const void *)(3u * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (const void *)(6u * sizeof(float)));
    glBindVertexArray(0);

    free(verts);
    free(idx);
    m.count = (GLsizei)icount;
    return m;
}

static SimpleMesh make_ring(float inner_r, float outer_r, int segs) {
    SimpleMesh m = {0, 0, 0, 0, GL_TRIANGLE_STRIP};
    size_t vcount = (size_t)(segs + 1) * 2u;
    float *verts = (float *)malloc(vcount * 8u * sizeof(float));
    if (!verts) return m;

    size_t vi = 0;
    for (int i = 0; i <= segs; ++i) {
        float ang = (float)i / (float)segs * 2.0f * PI_F;
        float ca = cosf(ang), sa = sinf(ang);
        verts[vi++] = inner_r * ca; verts[vi++] = 0.0f; verts[vi++] = inner_r * sa;
        verts[vi++] = 0.0f; verts[vi++] = 1.0f; verts[vi++] = 0.0f;
        verts[vi++] = 0.0f; verts[vi++] = 0.5f;

        verts[vi++] = outer_r * ca; verts[vi++] = 0.0f; verts[vi++] = outer_r * sa;
        verts[vi++] = 0.0f; verts[vi++] = 1.0f; verts[vi++] = 0.0f;
        verts[vi++] = 1.0f; verts[vi++] = 0.5f;
    }

    glGenVertexArrays(1, &m.vao);
    glGenBuffers(1, &m.vbo);
    glBindVertexArray(m.vao);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(vcount * 8u * sizeof(float)), verts, GL_STATIC_DRAW);
    GLsizei stride = (GLsizei)(8u * sizeof(float));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (const void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (const void *)(3u * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (const void *)(6u * sizeof(float)));
    glBindVertexArray(0);

    free(verts);
    m.count = (GLsizei)vcount;
    return m;
}

static SimpleMesh make_pos3_mesh(const float *verts, size_t vcount, GLenum mode) {
    SimpleMesh m = {0, 0, 0, 0, mode};
    if (!verts || vcount == 0) return m;
    glGenVertexArrays(1, &m.vao);
    glGenBuffers(1, &m.vbo);
    glBindVertexArray(m.vao);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(vcount * 3u * sizeof(float)), verts, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, (GLsizei)(3u * sizeof(float)), (const void *)0);
    glBindVertexArray(0);
    m.count = (GLsizei)vcount;
    return m;
}

static SimpleMesh make_grid(float extent, float step, float y) {
    int n = (int)floorf(extent / step + 0.5f);
    size_t vcount = (size_t)(2 * n + 1) * 4u;
    float *v = (float *)malloc(vcount * 3u * sizeof(float));
    if (!v) {
        SimpleMesh empty = {0, 0, 0, 0, GL_LINES};
        return empty;
    }
    size_t k = 0;
    for (int i = -n; i <= n; ++i) {
        float c = (float)i * step;
        v[k++] = c; v[k++] = y; v[k++] = -extent;
        v[k++] = c; v[k++] = y; v[k++] =  extent;
        v[k++] = -extent; v[k++] = y; v[k++] = c;
        v[k++] =  extent; v[k++] = y; v[k++] = c;
    }
    SimpleMesh m = make_pos3_mesh(v, vcount, GL_LINES);
    free(v);
    return m;
}

static SimpleMesh make_circle(int segs) {
    float *v = (float *)malloc((size_t)segs * 3u * sizeof(float));
    if (!v) {
        SimpleMesh empty = {0, 0, 0, 0, GL_LINE_LOOP};
        return empty;
    }
    for (int i = 0; i < segs; ++i) {
        float ang = (float)i / (float)segs * 2.0f * PI_F;
        v[i * 3 + 0] = cosf(ang);
        v[i * 3 + 1] = 0.0f;
        v[i * 3 + 2] = sinf(ang);
    }
    SimpleMesh m = make_pos3_mesh(v, (size_t)segs, GL_LINE_LOOP);
    free(v);
    return m;
}

static SimpleMesh make_sel_ribbon(float inner_r, float outer_r, int segs) {
    size_t vcount = (size_t)(segs + 1) * 2u;
    float *v = (float *)malloc(vcount * 3u * sizeof(float));
    if (!v) {
        SimpleMesh empty = {0, 0, 0, 0, GL_TRIANGLE_STRIP};
        return empty;
    }
    size_t k = 0;
    for (int i = 0; i <= segs; ++i) {
        float ang = (float)i / (float)segs * 2.0f * PI_F;
        float ca = cosf(ang), sa = sinf(ang);
        v[k++] = inner_r * ca; v[k++] = 0.0f; v[k++] = inner_r * sa;
        v[k++] = outer_r * ca; v[k++] = 0.0f; v[k++] = outer_r * sa;
    }
    SimpleMesh m = make_pos3_mesh(v, vcount, GL_TRIANGLE_STRIP);
    free(v);
    return m;
}

static SimpleMesh make_quad2d(void) {
    static const float q[6 * 4] = {
        0, 0, 0, 0,  0, 1, 0, 1,  1, 1, 1, 1,
        0, 0, 0, 0,  1, 1, 1, 1,  1, 0, 1, 0
    };
    SimpleMesh m = {0, 0, 0, 6, GL_TRIANGLES};
    glGenVertexArrays(1, &m.vao);
    glGenBuffers(1, &m.vbo);
    glBindVertexArray(m.vao);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)sizeof(q), q, GL_STATIC_DRAW);
    GLsizei stride = (GLsizei)(4u * sizeof(float));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, (const void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (const void *)(2u * sizeof(float)));
    glBindVertexArray(0);
    return m;
}

static void destroy_mesh(SimpleMesh *m) {
    if (m->ebo) glDeleteBuffers(1, &m->ebo);
    if (m->vbo) glDeleteBuffers(1, &m->vbo);
    if (m->vao) glDeleteVertexArrays(1, &m->vao);
    m->vao = m->vbo = m->ebo = 0;
    m->count = 0;
}

static GLuint load_prog(const char *root, const char *vrel, const char *frel) {
    char vp[512], fp[512];
    if (!asset_join_path(root, vrel, vp, sizeof(vp)) ||
        !asset_join_path(root, frel, fp, sizeof(fp))) {
        return 0;
    }
    return asset_load_shader(vp, fp);
}

bool render_init(Renderer *r, const char *root_dir, const SolarSystem *sys) {
    memset(r, 0, sizeof(*r));

    r->planet_prog = load_prog(root_dir, "shaders/planet.vert", "shaders/planet.frag");
    r->ring_prog = load_prog(root_dir, "shaders/ring.vert", "shaders/ring.frag");
    r->line_prog = load_prog(root_dir, "shaders/line.vert", "shaders/line.frag");
    r->label_prog = load_prog(root_dir, "shaders/label.vert", "shaders/label.frag");
    if (!r->planet_prog || !r->ring_prog || !r->line_prog || !r->label_prog) {
        render_destroy(r);
        return false;
    }

    for (int i = 0; i < BODY_COUNT; ++i) {
        char rel[128], full[512];
        snprintf(rel, sizeof(rel), "assets/%s", sys->bodies[i].tex_file);
        if (!asset_join_path(root_dir, rel, full, sizeof(full))) {
            render_destroy(r);
            return false;
        }
        r->body_tex[i] = asset_load_bmp_texture(full, true, true);
        if (!r->body_tex[i]) {
            render_destroy(r);
            return false;
        }
    }

    char p_ring[512], p_lbl[512];
    if (!asset_join_path(root_dir, "assets/saturn_ring.bmp", p_ring, sizeof(p_ring)) ||
        !asset_join_path(root_dir, "assets/labels.bmp", p_lbl, sizeof(p_lbl))) {
        render_destroy(r);
        return false;
    }
    r->ring_tex = asset_load_bmp_texture(p_ring, false, true);
    r->label_tex = asset_load_bmp_texture(p_lbl, false, false);
    if (!r->ring_tex || !r->label_tex) {
        render_destroy(r);
        return false;
    }

    r->sphere = make_uv_sphere(96, 48);
    r->ring = make_ring(SATURN_RING_INNER, SATURN_RING_OUTER, 128);
    r->grid = make_grid(34.0f, 2.0f, GRID_Y);
    r->circle = make_circle(128);
    r->sel_ribbon = make_sel_ribbon(0.984f, 1.016f, 128);
    r->quad2d = make_quad2d();
    return true;
}

static void draw_line(GLuint prog, const SimpleMesh *m, Mat4 model, Mat4 view, Mat4 proj,
                      float cr, float cg, float cb, float ca, float f0, float f1) {
    float col[4] = {cr, cg, cb, ca};
    glUniformMatrix4fv(glGetUniformLocation(prog, "uModel"), 1, GL_FALSE, model.m);
    glUniformMatrix4fv(glGetUniformLocation(prog, "uView"), 1, GL_FALSE, view.m);
    glUniformMatrix4fv(glGetUniformLocation(prog, "uProj"), 1, GL_FALSE, proj.m);
    glUniform4fv(glGetUniformLocation(prog, "uColor"), 1, col);
    glUniform1f(glGetUniformLocation(prog, "uFadeStart"), f0);
    glUniform1f(glGetUniformLocation(prog, "uFadeEnd"), f1);
    glBindVertexArray(m->vao);
    glDrawArrays(m->mode, 0, m->count);
}

static void draw_name_label(const Renderer *r, int win_w, int win_h, int selected) {
    glUseProgram(r->label_prog);
    glUniform2f(glGetUniformLocation(r->label_prog, "uScreen"), (float)win_w, (float)win_h);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, r->label_tex);
    glUniform1i(glGetUniformLocation(r->label_prog, "uTexture"), 0);
    glBindVertexArray(r->quad2d.vao);

    /* Simple translucent dark backing plate in top-left corner */
    float bg_rect[4] = {16.0f, 16.0f, 344.0f, 48.0f};
    float full_uv[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    float bg_col[4] = {0.04f, 0.07f, 0.12f, 0.72f};
    glUniform4fv(glGetUniformLocation(r->label_prog, "uRect"), 1, bg_rect);
    glUniform4fv(glGetUniformLocation(r->label_prog, "uUvRect"), 1, full_uv);
    glUniform4fv(glGetUniformLocation(r->label_prog, "uColor"), 1, bg_col);
    glUniform1i(glGetUniformLocation(r->label_prog, "uUseTex"), 0);
    glDrawArrays(GL_TRIANGLES, 0, r->quad2d.count);

    /* Atlas has 11 uniform rows of 64 px (0..9 = bodies, 10 = unselected hint) */
    int row = (selected >= 0 && selected < BODY_COUNT) ? selected : 10;
    const float step = 1.0f / 11.0f;
    float v_top = 1.0f - (float)row * step;
    float v_bot = 1.0f - (float)(row + 1) * step;

    float tx_rect[4] = {20.0f, 20.0f, 320.0f, 40.0f};
    float tx_uv[4] = {0.0f, v_bot, 1.0f, v_top};
    float white[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    glUniform4fv(glGetUniformLocation(r->label_prog, "uRect"), 1, tx_rect);
    glUniform4fv(glGetUniformLocation(r->label_prog, "uUvRect"), 1, tx_uv);
    glUniform4fv(glGetUniformLocation(r->label_prog, "uColor"), 1, white);
    glUniform1i(glGetUniformLocation(r->label_prog, "uUseTex"), 1);
    glDrawArrays(GL_TRIANGLES, 0, r->quad2d.count);
}

void render_frame(const Renderer *r, const SceneState *s, int fb_w, int fb_h, int win_w, int win_h) {
    if (!r || !s || fb_w <= 0 || fb_h <= 0 || win_w <= 0 || win_h <= 0) {
        return;
    }

    Mat4 view = scene_camera_view(s);
    Mat4 proj = scene_camera_proj(s, win_w, win_h);
    Vec3 eye = scene_camera_eye(s);
    Vec3 sun_pos = s->solar.bodies[BODY_SUN].position;

    glViewport(0, 0, fb_w, fb_h);
    glDepthMask(GL_TRUE);
    glClearColor(0.02f, 0.025f, 0.04f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    /* 1. Draw all 10 opaque celestial spheres */
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);

    glUseProgram(r->planet_prog);
    glUniformMatrix4fv(glGetUniformLocation(r->planet_prog, "uView"), 1, GL_FALSE, view.m);
    glUniformMatrix4fv(glGetUniformLocation(r->planet_prog, "uProj"), 1, GL_FALSE, proj.m);
    glUniform3fv(glGetUniformLocation(r->planet_prog, "uSunPos"), 1, &sun_pos.x);
    glUniform3fv(glGetUniformLocation(r->planet_prog, "uViewPos"), 1, &eye.x);
    glUniform1i(glGetUniformLocation(r->planet_prog, "uLighting"), s->lighting ? 1 : 0);
    glUniform1i(glGetUniformLocation(r->planet_prog, "uUseTex"), s->textures ? 1 : 0);
    glUniform1i(glGetUniformLocation(r->planet_prog, "uTexture"), 0);

    glBindVertexArray(r->sphere.vao);
    for (int i = 0; i < BODY_COUNT; ++i) {
        const Planet *b = &s->solar.bodies[i];
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, r->body_tex[i]);
        glUniformMatrix4fv(glGetUniformLocation(r->planet_prog, "uModel"), 1, GL_FALSE, b->model.m);
        glUniformMatrix3fv(glGetUniformLocation(r->planet_prog, "uNormalMatrix"), 1, GL_FALSE, b->normal_mat.m);
        glUniform3fv(glGetUniformLocation(r->planet_prog, "uBaseColor"), 1, &b->base_color.x);
        glUniform1f(glGetUniformLocation(r->planet_prog, "uSpecStrength"), b->spec_strength);
        glUniform1f(glGetUniformLocation(r->planet_prog, "uShininess"), b->shininess);
        glUniform1i(glGetUniformLocation(r->planet_prog, "uIsSun"), (i == BODY_SUN) ? 1 : 0);
        glUniform1i(glGetUniformLocation(r->planet_prog, "uSelected"), (s->selected == i) ? 1 : 0);
        glDrawElements(r->sphere.mode, r->sphere.count, GL_UNSIGNED_INT, (const void *)0);
    }

    /* 2. Draw green reference grid and orbit lines */
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);

    glUseProgram(r->line_prog);
    if (s->show_grid) {
        draw_line(r->line_prog, &r->grid, mat4_identity(), view, proj,
                  0.14f, 0.78f, 0.28f, 0.44f, 20.0f, 36.0f);
    }

    if (s->show_orbits) {
        for (int i = 1; i < BODY_COUNT; ++i) {
            const Planet *b = &s->solar.bodies[i];
            if (b->orbit_radius <= 0.0f) continue;
            Mat4 m;
            if (b->parent_id == BODY_EARTH) {
                Vec3 ep = s->solar.bodies[BODY_EARTH].position;
                m = mat4_mul(mat4_translate(ep),
                             mat4_mul(mat4_rotate_x(-b->orbit_inc * DEG2RAD),
                                      mat4_scale(vec3(b->orbit_radius, 1.0f, b->orbit_radius))));
            } else {
                m = mat4_scale(vec3(b->orbit_radius, 1.0f, b->orbit_radius));
            }
            draw_line(r->line_prog, &r->circle, m, view, proj,
                      0.40f, 0.56f, 0.76f, 0.28f, 0.0f, 0.0f);
        }
    }

    /* 3. Draw translucent double-sided Saturn ring */
    {
        Mat3 rn = mat4_normal_matrix(s->solar.saturn_ring_model);
        glUseProgram(r->ring_prog);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, r->ring_tex);
        glUniformMatrix4fv(glGetUniformLocation(r->ring_prog, "uModel"), 1, GL_FALSE,
                           s->solar.saturn_ring_model.m);
        glUniformMatrix4fv(glGetUniformLocation(r->ring_prog, "uView"), 1, GL_FALSE, view.m);
        glUniformMatrix4fv(glGetUniformLocation(r->ring_prog, "uProj"), 1, GL_FALSE, proj.m);
        glUniformMatrix3fv(glGetUniformLocation(r->ring_prog, "uNormalMatrix"), 1, GL_FALSE, rn.m);
        glUniform3fv(glGetUniformLocation(r->ring_prog, "uSunPos"), 1, &sun_pos.x);
        glUniform1i(glGetUniformLocation(r->ring_prog, "uLighting"), s->lighting ? 1 : 0);
        glUniform1i(glGetUniformLocation(r->ring_prog, "uUseTex"), s->textures ? 1 : 0);
        glUniform1i(glGetUniformLocation(r->ring_prog, "uTexture"), 0);
        glBindVertexArray(r->ring.vao);
        glDrawArrays(r->ring.mode, 0, r->ring.count);
    }

    /* 4. Draw 3D selection ring (tilted for Saturn) */
    if (s->selected >= 0 && s->selected < BODY_COUNT) {
        const Planet *sb = &s->solar.bodies[s->selected];
        float rr = (sb->id == BODY_SATURN) ? (SATURN_RING_OUTER * 1.12f) : (sb->radius * 1.48f);
        Mat4 sc = mat4_scale(vec3(rr, 1.0f, rr));
        Mat4 m = (sb->id == BODY_SATURN)
            ? mat4_mul(s->solar.saturn_ring_model, sc)
            : mat4_mul(mat4_translate(sb->position), sc);
        glUseProgram(r->line_prog);
        draw_line(r->line_prog, &r->sel_ribbon, m, view, proj,
                  0.28f, 0.90f, 1.00f, 0.90f, 0.0f, 0.0f);
    }

    /* 5. Draw top-left bilingual name label */
    glDisable(GL_DEPTH_TEST);
    draw_name_label(r, win_w, win_h, s->selected);

    glBindVertexArray(0);
    glUseProgram(0);
    glDepthMask(GL_TRUE);
}

void render_destroy(Renderer *r) {
    if (!r) return;
    destroy_mesh(&r->sphere);
    destroy_mesh(&r->ring);
    destroy_mesh(&r->grid);
    destroy_mesh(&r->circle);
    destroy_mesh(&r->sel_ribbon);
    destroy_mesh(&r->quad2d);

    for (int i = 0; i < BODY_COUNT; ++i) {
        if (r->body_tex[i]) glDeleteTextures(1, &r->body_tex[i]);
    }
    if (r->ring_tex) glDeleteTextures(1, &r->ring_tex);
    if (r->label_tex) glDeleteTextures(1, &r->label_tex);
    if (r->planet_prog) glDeleteProgram(r->planet_prog);
    if (r->ring_prog) glDeleteProgram(r->ring_prog);
    if (r->line_prog) glDeleteProgram(r->line_prog);
    if (r->label_prog) glDeleteProgram(r->label_prog);
    memset(r, 0, sizeof(*r));
}
