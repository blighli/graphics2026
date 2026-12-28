#include "model.hpp"
#include "path_util.hpp"

#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

namespace {

int g_failures = 0;

bool approx(float a, float b, float eps = 1e-3f) {
    return std::isfinite(a) && std::isfinite(b) && std::fabs(a - b) <= eps;
}

void check(bool cond, const char *name) {
    if (!cond) {
        std::cerr << "FAIL: " << name << "\n";
        ++g_failures;
    } else {
        std::cout << "PASS: " << name << "\n";
    }
}

void test_neg_quad_obj(const fs::path &root) {
    gm::ModelData data;
    std::string err;
    bool ok = gm::load_model(root / "tests/neg_quad.obj", data, err);
    check(ok, "neg_quad_loads");
    check(data.triangle_count == 2, "neg_quad_two_triangles");
    check(approx(data.bounds_min.y, 0.0f), "neg_quad_min_y_zero");
    gm::Vec3 ext = data.bounds_max - data.bounds_min;
    float longest = std::max(ext.x, std::max(ext.y, ext.z));
    check(approx(longest, 4.0f), "neg_quad_normalized_longest_4");
}

void test_broken_index_keeps_previous(const fs::path &root) {
    gm::ModelData data;
    std::string err;
    check(gm::load_model(root / "tests/neg_quad.obj", data, err), "setup_valid_model");
    std::string fail_err;
    bool ok = gm::load_model(root / "tests/broken_index.obj", data, fail_err);
    check(!ok, "broken_index_rejected");
    check(!fail_err.empty(), "broken_index_reports_error");
    check(data.triangle_count == 2, "broken_index_preserves_previous_model");
}

void test_binary_stl_with_solid_header(const fs::path &root) {
    gm::ModelData data;
    std::string err;
    bool ok = gm::load_model(root / "tests/sample_prism.stl", data, err);
    check(ok, "binary_stl_solid_header_loads");
    check(data.triangle_count == 8, "binary_stl_eight_triangles");
    bool normals_ok = !data.batches.empty();
    for (const auto &b : data.batches) {
        for (const auto &v : b.vertices) {
            if (!approx(gm::length(v.normal), 1.0f, 1e-2f)) normals_ok = false;
        }
    }
    check(normals_ok, "binary_stl_unit_normals");
}

void test_ascii_stl_crlf(const fs::path &root) {
    gm::ModelData data;
    std::string err;
    bool ok = gm::load_model(root / "tests/sample_ascii.stl", data, err);
    check(ok, "ascii_stl_loads");
    check(data.triangle_count == 4, "ascii_stl_four_triangles");
    bool normals_ok = !data.batches.empty();
    for (const auto &b : data.batches) {
        for (const auto &v : b.vertices) {
            // 4th face had 0 0 0 normal in STL, must be auto-recomputed!
            if (!approx(gm::length(v.normal), 1.0f, 1e-2f)) normals_ok = false;
        }
    }
    check(normals_ok, "ascii_stl_recomputes_zero_normal");
}

void test_external_legacy_obj_bom_and_mtl(const fs::path &root) {
    gm::ModelData data;
    std::string err;
    bool ok = gm::load_model(root / "tests/external_legacy.obj", data, err);
    check(ok, "external_legacy_bom_crlf_loads");
    check(data.triangle_count == 2, "external_legacy_two_triangles");
    bool found_legacy = false;
    for (const auto &m : data.materials) {
        if (m.name == "legacy_stone") {
            found_legacy = true;
            check(m.roughness >= 0.08f && m.roughness <= 0.95f, "legacy_mtl_derives_roughness");
            check(!m.albedo_map.empty() && fs::exists(m.albedo_map),
                  "legacy_mtl_resolves_relative_texture_path");
        }
    }
    check(found_legacy, "legacy_mtl_material_found");
}

void test_corrupt_nan_stl_rejected(const fs::path &root) {
    gm::ModelData data;
    std::string err;
    check(gm::load_model(root / "tests/neg_quad.obj", data, err), "setup_before_nan_stl");
    std::string fail_err;
    bool ok = gm::load_model(root / "tests/nan_corrupt.stl", data, fail_err);
    check(!ok, "nan_stl_rejected");
    check(!fail_err.empty(), "nan_stl_reports_error");
    check(data.triangle_count == 2, "nan_stl_preserves_previous_model");
}

void test_mtl_edge_cases_and_spaced_mtllib(const fs::path &root) {
    gm::ModelData data;
    std::string err;
    bool ok = gm::load_model(root / "tests/spaced_mtl.obj", data, err);
    check(ok, "spaced_mtllib_loads");
    check(data.triangle_count == 2, "spaced_mtllib_two_triangles");
    bool saw_default = false;
    bool saw_tricky = false;
    for (const auto &m : data.materials) {
        if (m.name == "default") {
            saw_default = true;
            // Ns=36 -> sqrt(2/38) ~= 0.2294, must not stay at untouched 0.55 fallback!
            check(m.roughness < 0.30f, "newmtl_default_derives_roughness_from_ns");
        } else if (m.name == "tricky_tex") {
            saw_tricky = true;
            check(!m.albedo_map.empty() && fs::exists(m.albedo_map), "mtl_two_arg_scale_preserves_map_kd");
            check(!m.normal_map.empty() && fs::exists(m.normal_map), "mtl_lowercase_map_bump_parsed");
            check(approx(m.albedo.x, 1.0f) && approx(m.albedo.y, 1.0f) && approx(m.albedo.z, 1.0f),
                  "mtl_zero_kd_with_map_kd_promoted_to_white");
        }
    }
    check(saw_default && saw_tricky, "spaced_mtllib_materials_present");
}

void test_gramophone_obj(const fs::path &root) {
    gm::ModelData data;
    std::string err;
    bool ok = gm::load_model(root / "assets/gramophone.obj", data, err);
    if (!ok) std::cerr << "gramophone err: " << err << "\n";
    check(ok, "gramophone_obj_loads");
    check(data.triangle_count == 50270, "gramophone_zero_degenerate_triangles");
    check(data.has_turntable, "gramophone_has_turntable_group");
    check(data.materials.size() == 11, "gramophone_exact_11_materials");
    bool tangents_ok = true;
    for (const auto &b : data.batches) {
        for (const auto &v : b.vertices) {
            float tlen = gm::length({v.tangent.x, v.tangent.y, v.tangent.z});
            if (!approx(tlen, 1.0f, 1e-2f) || !std::isfinite(v.tangent.w)) {
                tangents_ok = false;
                break;
            }
        }
        if (!tangents_ok) break;
    }
    check(tangents_ok, "gramophone_unit_finite_tangents");
}

}  // namespace

int main(int argc, char **argv) {
    fs::path root = (argc >= 2) ? gm::path_from_utf8_or_native(argv[1]) : fs::current_path();
    test_neg_quad_obj(root);
    test_broken_index_keeps_previous(root);
    test_binary_stl_with_solid_header(root);
    test_ascii_stl_crlf(root);
    test_external_legacy_obj_bom_and_mtl(root);
    test_corrupt_nan_stl_rejected(root);
    test_mtl_edge_cases_and_spaced_mtllib(root);
    test_gramophone_obj(root);
    if (g_failures > 0) {
        std::cerr << g_failures << " test(s) failed\n";
        return 1;
    }
    std::cout << "All model loader tests passed.\n";
    return 0;
}
