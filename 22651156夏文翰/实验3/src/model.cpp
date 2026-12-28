#include "model.hpp"
#include "path_util.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <limits>
#include <map>
#include <sstream>
#include <unordered_map>

namespace fs = std::filesystem;

namespace gm {
namespace {

std::string strip_bom_and_cr(std::string s, bool is_first_line) {
    if (is_first_line && s.size() >= 3 &&
        static_cast<unsigned char>(s[0]) == 0xEF &&
        static_cast<unsigned char>(s[1]) == 0xBB &&
        static_cast<unsigned char>(s[2]) == 0xBF) {
        s.erase(0, 3);
    }
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) {
        s.pop_back();
    }
    return s;
}

std::string trim(const std::string &s) {
    std::size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) ++start;
    std::size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) --end;
    return s.substr(start, end - start);
}

std::string to_lower_ascii(std::string s) {
    for (char &ch : s) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return s;
}

std::string rest_of_line(const std::string &line, const std::string &key) {
    std::size_t pos = line.find(key);
    if (pos == std::string::npos) return {};
    std::string rest = trim(line.substr(pos + key.size()));
    // Strip trailing inline comment if present (preceded by space)
    std::size_t hash_pos = rest.find(" #");
    if (hash_pos != std::string::npos) {
        rest = trim(rest.substr(0, hash_pos));
    }
    return rest;
}

bool is_numeric_token(const std::string &tok) {
    if (tok.empty()) return false;
    char *endptr = nullptr;
    (void)std::strtod(tok.c_str(), &endptr);
    return endptr && *endptr == '\0';
}

// Strip optional MTL map options (e.g., "-bm 1.0 textures/foo.png", "-s 2.0 2.0 diffuse.png")
std::string extract_mtl_map_path(const std::string &raw) {
    std::string s = trim(raw);
    while (!s.empty() && s[0] == '-') {
        std::istringstream iss(s);
        std::string opt;
        iss >> opt;
        std::string opt_l = to_lower_ascii(opt);
        int max_nums = 1;
        if (opt_l == "-o" || opt_l == "-s" || opt_l == "-t") {
            max_nums = 3;
        } else if (opt_l == "-mm") {
            max_nums = 2;
        } else if (opt_l == "-blendu" || opt_l == "-blendv" || opt_l == "-clamp" || opt_l == "-imfchan") {
            std::string arg;
            iss >> arg;
            max_nums = 0;
        }
        std::string tail;
        std::getline(iss, tail);
        s = trim(tail);
        for (int k = 0; k < max_nums; ++k) {
            std::istringstream nss(s);
            std::string tok;
            if (!(nss >> tok) || !is_numeric_token(tok)) break;
            std::string rem;
            std::getline(nss, rem);
            s = trim(rem);
        }
    }
    return s;
}

fs::path safe_path_from_text(const std::string &s) {
    return path_from_utf8_or_native(s);
}

std::string safe_path_label(const fs::path &p) {
    return path_to_utf8(p);
}

fs::path resolve_rel_path(const fs::path &base_dir, const std::string &rel) {
    if (rel.empty()) return {};
    fs::path p = safe_path_from_text(rel);
    if (p.is_relative()) {
        p = base_dir / p;
    }
    std::error_code ec;
    fs::path canon = fs::weakly_canonical(p, ec);
    return ec ? p : canon;
}

Vec4 orthogonal_tangent(Vec3 n, Vec3 raw_t, Vec3 raw_b) {
    Vec3 t = raw_t - n * dot(n, raw_t);
    float len = length(t);
    if (len > 1e-6f) {
        t = t * (1.0f / len);
        float handed = (dot(cross(n, t), raw_b) < 0.0f) ? -1.0f : 1.0f;
        return {t.x, t.y, t.z, handed};
    }
    // Fallback stable orthogonal tangent when UVs are degenerate or absent
    Vec3 ref = (std::fabs(n.y) < 0.9f) ? Vec3{0.0f, 1.0f, 0.0f} : Vec3{1.0f, 0.0f, 0.0f};
    Vec3 ft = normalize(cross(ref, n));
    if (length(ft) < 1e-6f) ft = {1.0f, 0.0f, 0.0f};
    return {ft.x, ft.y, ft.z, 1.0f};
}

void compute_triangle_tangents(Vertex &v0, Vertex &v1, Vertex &v2) {
    Vec3 e1 = v1.pos - v0.pos;
    Vec3 e2 = v2.pos - v0.pos;
    Vec2 d1 = v1.uv - v0.uv;
    Vec2 d2 = v2.uv - v0.uv;
    float det = d1.x * d2.y - d2.x * d1.y;
    Vec3 raw_t{0.0f, 0.0f, 0.0f};
    Vec3 raw_b{0.0f, 0.0f, 0.0f};
    if (std::fabs(det) > 1e-8f) {
        float inv = 1.0f / det;
        raw_t = (e1 * d2.y - e2 * d1.y) * inv;
        raw_b = (e2 * d1.x - e1 * d2.x) * inv;
    }
    v0.tangent = orthogonal_tangent(v0.normal, raw_t, raw_b);
    v1.tangent = orthogonal_tangent(v1.normal, raw_t, raw_b);
    v2.tangent = orthogonal_tangent(v2.normal, raw_t, raw_b);
}

struct MtlBuildState {
    Material mat;
    Vec3 ks{0.25f, 0.25f, 0.25f};
    float ns = 32.0f;
    bool has_kd = false;
    bool has_pm = false;
    bool has_pr = false;
};

void finalize_mtl_defaults(MtlBuildState &st) {
    // External non-PBR exporters (Maya/3ds Max) often omit Kd or write Kd 0 0 0 when map_Kd is set.
    if (!st.mat.albedo_map.empty()) {
        bool zero_kd = (st.mat.albedo.x <= 1e-6f && st.mat.albedo.y <= 1e-6f && st.mat.albedo.z <= 1e-6f);
        if (!st.has_kd || zero_kd) {
            st.mat.albedo = {1.0f, 1.0f, 1.0f};
        }
    }
    if (!st.has_pr) {
        float r = std::sqrt(2.0f / (std::max(st.ns, 1.0f) + 2.0f));
        st.mat.roughness = std::clamp(r, 0.08f, 0.95f);
    } else {
        st.mat.roughness = std::clamp(st.mat.roughness, 0.04f, 1.0f);
    }
    if (!st.has_pm) {
        float ks_luma = 0.2126f * st.ks.x + 0.7152f * st.ks.y + 0.0722f * st.ks.z;
        st.mat.metallic = (ks_luma > 0.65f && st.ns > 40.0f) ? 0.55f : 0.0f;
    } else {
        st.mat.metallic = std::clamp(st.mat.metallic, 0.0f, 1.0f);
    }
}

void parse_mtl_file(
    const fs::path &mtl_path,
    std::vector<Material> &materials,
    std::unordered_map<std::string, int> &name_to_idx
) {
    std::ifstream in(mtl_path, std::ios::binary);
    if (!in) return;

    const fs::path mtl_dir = mtl_path.parent_path();
    std::string line;
    bool first = true;
    int current_idx = -1;
    std::vector<MtlBuildState> states(materials.size());
    for (std::size_t i = 0; i < materials.size(); ++i) {
        states[i].mat = materials[i];
        states[i].has_kd = true;
        states[i].has_pm = true;
        states[i].has_pr = true;
    }

    while (std::getline(in, line)) {
        line = strip_bom_and_cr(std::move(line), first);
        first = false;
        std::string trimmed = trim(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;

        std::istringstream iss(trimmed);
        std::string raw_key;
        iss >> raw_key;
        std::string key = to_lower_ascii(raw_key);
        if (key == "newmtl") {
            std::string name = rest_of_line(trimmed, raw_key);
            if (name.empty()) continue;
            auto it = name_to_idx.find(name);
            if (it == name_to_idx.end()) {
                current_idx = static_cast<int>(states.size());
                name_to_idx[name] = current_idx;
                MtlBuildState st;
                st.mat.name = name;
                states.push_back(st);
            } else {
                current_idx = it->second;
                MtlBuildState fresh;
                fresh.mat.name = name;
                states[static_cast<std::size_t>(current_idx)] = fresh;
            }
            continue;
        }
        if (current_idx < 0) continue;
        MtlBuildState &st = states[static_cast<std::size_t>(current_idx)];

        if (key == "kd") {
            if (iss >> st.mat.albedo.x >> st.mat.albedo.y >> st.mat.albedo.z) st.has_kd = true;
        } else if (key == "ks") {
            iss >> st.ks.x >> st.ks.y >> st.ks.z;
        } else if (key == "ke") {
            iss >> st.mat.emissive.x >> st.mat.emissive.y >> st.mat.emissive.z;
        } else if (key == "ns") {
            iss >> st.ns;
        } else if (key == "pm") {
            if (iss >> st.mat.metallic) st.has_pm = true;
        } else if (key == "pr") {
            if (iss >> st.mat.roughness) st.has_pr = true;
        } else if (key == "map_kd") {
            std::string rel = extract_mtl_map_path(rest_of_line(trimmed, raw_key));
            st.mat.albedo_map = resolve_rel_path(mtl_dir, rel);
        } else if (key == "map_bump" || key == "bump") {
            std::string rel = extract_mtl_map_path(rest_of_line(trimmed, raw_key));
            st.mat.normal_map = resolve_rel_path(mtl_dir, rel);
        } else if (key == "map_pr" || key == "map_roughness") {
            std::string rel = extract_mtl_map_path(rest_of_line(trimmed, raw_key));
            st.mat.roughness_map = resolve_rel_path(mtl_dir, rel);
        } else if (key == "map_pm" || key == "map_metallic") {
            std::string rel = extract_mtl_map_path(rest_of_line(trimmed, raw_key));
            st.mat.metallic_map = resolve_rel_path(mtl_dir, rel);
        }
    }

    materials.clear();
    materials.reserve(states.size());
    for (auto &st : states) {
        finalize_mtl_defaults(st);
        materials.push_back(std::move(st.mat));
    }
}

bool resolve_obj_index(const std::string &tok, int count, int &out_idx) {
    if (tok.empty()) return false;
    try {
        std::size_t pos = 0;
        int val = std::stoi(tok, &pos);
        if (pos != tok.size() || val == 0) return false;
        int idx = (val > 0) ? (val - 1) : (count + val);
        if (idx < 0 || idx >= count) return false;
        out_idx = idx;
        return true;
    } catch (...) {
        return false;
    }
}

bool is_finite_vec3(Vec3 v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

bool normalize_model(ModelData &data, std::string &err) {
    if (data.triangle_count == 0) {
        err = "Model contains no valid triangles.";
        return false;
    }
    const float kBig = std::numeric_limits<float>::max();
    Vec3 lo{kBig, kBig, kBig};
    Vec3 hi{-kBig, -kBig, -kBig};
    Vec3 tt_lo{kBig, kBig, kBig};
    Vec3 tt_hi{-kBig, -kBig, -kBig};
    bool has_tt = false;

    for (const auto &batch : data.batches) {
        for (const auto &v : batch.vertices) {
            if (!is_finite_vec3(v.pos) || !is_finite_vec3(v.normal)) {
                err = "Model contains non-finite vertex or normal coordinates.";
                return false;
            }
            lo = min_v(lo, v.pos);
            hi = max_v(hi, v.pos);
            if (batch.is_turntable) {
                has_tt = true;
                tt_lo = min_v(tt_lo, v.pos);
                tt_hi = max_v(tt_hi, v.pos);
            }
        }
    }

    Vec3 extent = hi - lo;
    float longest = std::max(extent.x, std::max(extent.y, extent.z));
    if (!std::isfinite(longest) || longest <= 1e-7f) {
        err = "Model bounding box is degenerate.";
        return false;
    }

    float scale = 4.0f / longest;
    Vec3 shift{(lo.x + hi.x) * 0.5f, lo.y, (lo.z + hi.z) * 0.5f};

    Vec3 new_lo{kBig, kBig, kBig};
    Vec3 new_hi{-kBig, -kBig, -kBig};
    for (auto &batch : data.batches) {
        for (auto &v : batch.vertices) {
            v.pos = (v.pos - shift) * scale;
            new_lo = min_v(new_lo, v.pos);
            new_hi = max_v(new_hi, v.pos);
        }
    }

    data.bounds_min = new_lo;
    data.bounds_max = new_hi;
    data.has_turntable = has_tt;
    if (has_tt) {
        Vec3 tt_center{(tt_lo.x + tt_hi.x) * 0.5f, (tt_lo.y + tt_hi.y) * 0.5f, (tt_lo.z + tt_hi.z) * 0.5f};
        data.turntable_pivot = (tt_center - shift) * scale;
    } else {
        data.turntable_pivot = {0.0f, 0.0f, 0.0f};
    }
    return true;
}

bool load_obj(const fs::path &path, ModelData &out, std::string &err) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        err = "Cannot open OBJ file: " + safe_path_label(path);
        return false;
    }

    ModelData tmp;
    tmp.source_name = safe_path_label(path.filename());

    std::unordered_map<std::string, int> mtl_map;
    auto ensure_default_mtl = [&]() -> int {
        auto it = mtl_map.find("default");
        if (it != mtl_map.end()) return it->second;
        int idx = static_cast<int>(tmp.materials.size());
        Material default_mat;
        default_mat.name = "default";
        tmp.materials.push_back(default_mat);
        mtl_map["default"] = idx;
        return idx;
    };

    std::vector<Vec3> positions;
    std::vector<Vec2> uvs;
    std::vector<Vec3> normals;

    using BatchKey = std::pair<std::string, int>;
    std::map<BatchKey, std::size_t> batch_map;
    auto get_batch = [&](const std::string &group, int mat_idx) -> MeshBatch & {
        if (mat_idx < 0) mat_idx = ensure_default_mtl();
        BatchKey key{group, mat_idx};
        auto it = batch_map.find(key);
        if (it == batch_map.end()) {
            std::size_t idx = tmp.batches.size();
            batch_map[key] = idx;
            MeshBatch b;
            b.material_index = mat_idx;
            b.group_name = group;
            b.is_turntable = (to_lower_ascii(group) == "turntable");
            tmp.batches.push_back(std::move(b));
            return tmp.batches.back();
        }
        return tmp.batches[it->second];
    };

    std::string cur_group = "default";
    int cur_mtl = -1;
    const fs::path obj_dir = path.parent_path();

    struct CornerIdx {
        int v = -1;
        int t = -1;
        int n = -1;
    };

    std::string line;
    bool first = true;
    std::size_t lineno = 0;
    while (std::getline(in, line)) {
        ++lineno;
        line = strip_bom_and_cr(std::move(line), first);
        first = false;
        std::string trimmed = trim(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;

        std::istringstream iss(trimmed);
        std::string key;
        iss >> key;

        if (key == "v") {
            Vec3 p{};
            if (!(iss >> p.x >> p.y >> p.z) || !std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) {
                err = "Invalid vertex position at line " + std::to_string(lineno);
                return false;
            }
            positions.push_back(p);
        } else if (key == "vt") {
            Vec2 uv{};
            if (!(iss >> uv.x >> uv.y) || !std::isfinite(uv.x) || !std::isfinite(uv.y)) {
                err = "Invalid texture coordinate at line " + std::to_string(lineno);
                return false;
            }
            uvs.push_back(uv);
        } else if (key == "vn") {
            Vec3 n{};
            if (!(iss >> n.x >> n.y >> n.z) || !std::isfinite(n.x) || !std::isfinite(n.y) || !std::isfinite(n.z)) {
                err = "Invalid vertex normal at line " + std::to_string(lineno);
                return false;
            }
            normals.push_back(n);
        } else if (key == "mtllib") {
            std::string rel = rest_of_line(trimmed, "mtllib");
            if (!rel.empty()) {
                fs::path mp = safe_path_from_text(rel);
                if (mp.is_relative()) mp = obj_dir / mp;
                parse_mtl_file(mp, tmp.materials, mtl_map);
            }
        } else if (key == "usemtl") {
            std::string name = rest_of_line(trimmed, "usemtl");
            auto it = mtl_map.find(name);
            cur_mtl = (it != mtl_map.end()) ? it->second : -1;
        } else if (key == "o" || key == "g") {
            std::string gname;
            if (iss >> gname) cur_group = gname;
        } else if (key == "f") {
            std::vector<CornerIdx> face;
            std::string tok;
            while (iss >> tok) {
                if (tok[0] == '#') break;
                CornerIdx c{};
                std::size_t s1 = tok.find('/');
                if (s1 == std::string::npos) {
                    if (!resolve_obj_index(tok, static_cast<int>(positions.size()), c.v)) {
                        err = "Out-of-range vertex index '" + tok + "' at line " + std::to_string(lineno);
                        return false;
                    }
                } else {
                    std::size_t s2 = tok.find('/', s1 + 1);
                    std::string v_tok = tok.substr(0, s1);
                    if (!resolve_obj_index(v_tok, static_cast<int>(positions.size()), c.v)) {
                        err = "Out-of-range vertex index '" + tok + "' at line " + std::to_string(lineno);
                        return false;
                    }
                    if (s2 == std::string::npos) {
                        std::string t_tok = tok.substr(s1 + 1);
                        if (!t_tok.empty() && !resolve_obj_index(t_tok, static_cast<int>(uvs.size()), c.t)) {
                            err = "Out-of-range UV index '" + tok + "' at line " + std::to_string(lineno);
                            return false;
                        }
                    } else {
                        std::string t_tok = tok.substr(s1 + 1, s2 - s1 - 1);
                        std::string n_tok = tok.substr(s2 + 1);
                        if (!t_tok.empty() && !resolve_obj_index(t_tok, static_cast<int>(uvs.size()), c.t)) {
                            err = "Out-of-range UV index '" + tok + "' at line " + std::to_string(lineno);
                            return false;
                        }
                        if (!n_tok.empty() && !resolve_obj_index(n_tok, static_cast<int>(normals.size()), c.n)) {
                            err = "Out-of-range normal index '" + tok + "' at line " + std::to_string(lineno);
                            return false;
                        }
                    }
                }
                face.push_back(c);
            }
            if (face.size() < 3) continue;
            ++tmp.raw_faces;

            MeshBatch &batch = get_batch(cur_group, cur_mtl);
            for (std::size_t i = 2; i < face.size(); ++i) {
                const CornerIdx corners[3] = {face[0], face[i - 1], face[i]};
                Vec3 p0 = positions[static_cast<std::size_t>(corners[0].v)];
                Vec3 p1 = positions[static_cast<std::size_t>(corners[1].v)];
                Vec3 p2 = positions[static_cast<std::size_t>(corners[2].v)];
                Vec3 face_n = cross(p1 - p0, p2 - p0);
                float area2 = length(face_n);
                if (area2 < 1e-12f) continue;  // skip degenerate triangles
                face_n = face_n * (1.0f / area2);

                Vertex verts[3];
                for (int k = 0; k < 3; ++k) {
                    verts[k].pos = positions[static_cast<std::size_t>(corners[k].v)];
                    verts[k].uv = (corners[k].t >= 0) ? uvs[static_cast<std::size_t>(corners[k].t)] : Vec2{0.0f, 0.0f};
                    if (corners[k].n >= 0) {
                        Vec3 vn = normals[static_cast<std::size_t>(corners[k].n)];
                        float nlen = length(vn);
                        verts[k].normal = (nlen > 1e-6f) ? (vn * (1.0f / nlen)) : face_n;
                    } else {
                        verts[k].normal = face_n;
                    }
                }
                compute_triangle_tangents(verts[0], verts[1], verts[2]);
                batch.vertices.push_back(verts[0]);
                batch.vertices.push_back(verts[1]);
                batch.vertices.push_back(verts[2]);
                ++tmp.triangle_count;
            }
        }
    }

    tmp.raw_positions = positions.size();
    if (!normalize_model(tmp, err)) {
        return false;
    }
    out = std::move(tmp);
    return true;
}

float read_f32_le(const unsigned char *p) {
    float v = 0.0f;
    std::memcpy(&v, p, sizeof(float));
    return v;
}

std::uint32_t read_u32_le(const unsigned char *p) {
    return static_cast<std::uint32_t>(p[0]) |
           (static_cast<std::uint32_t>(p[1]) << 8u) |
           (static_cast<std::uint32_t>(p[2]) << 16u) |
           (static_cast<std::uint32_t>(p[3]) << 24u);
}

bool load_stl(const fs::path &path, ModelData &out, std::string &err) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in) {
        err = "Cannot open STL file: " + safe_path_label(path);
        return false;
    }
    const std::streamsize file_size = in.tellg();
    if (file_size < 15) {
        err = "STL file is too small: " + safe_path_label(path);
        return false;
    }
    in.seekg(0, std::ios::beg);
    std::vector<unsigned char> buf(static_cast<std::size_t>(file_size));
    if (!in.read(reinterpret_cast<char *>(buf.data()), file_size)) {
        err = "Failed to read STL file: " + safe_path_label(path);
        return false;
    }

    ModelData tmp;
    tmp.source_name = safe_path_label(path.filename());
    Material mat;
    mat.name = "stl_default";
    mat.albedo = {0.76f, 0.74f, 0.70f};
    mat.metallic = 0.0f;
    mat.roughness = 0.52f;
    tmp.materials.push_back(mat);

    MeshBatch batch;
    batch.material_index = 0;
    batch.group_name = "stl";
    batch.is_turntable = false;

    auto push_tri = [&](Vec3 n_in, Vec3 p0, Vec3 p1, Vec3 p2) -> bool {
        if (!is_finite_vec3(p0) || !is_finite_vec3(p1) || !is_finite_vec3(p2)) {
            err = "Corrupt STL: non-finite vertex coordinate.";
            return false;
        }
        Vec3 cross_n = cross(p1 - p0, p2 - p0);
        float area2 = length(cross_n);
        if (!std::isfinite(area2) || area2 < 1e-12f) return true;
        Vec3 face_n = cross_n * (1.0f / area2);
        Vec3 n = face_n;
        if (is_finite_vec3(n_in)) {
            float nlen = length(n_in);
            if (std::isfinite(nlen) && nlen > 1e-5f) {
                n = n_in * (1.0f / nlen);
            }
        }
        Vertex v0{p0, n, {0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 1.0f}};
        Vertex v1{p1, n, {1.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 1.0f}};
        Vertex v2{p2, n, {0.0f, 1.0f}, {1.0f, 0.0f, 0.0f, 1.0f}};
        compute_triangle_tangents(v0, v1, v2);
        batch.vertices.push_back(v0);
        batch.vertices.push_back(v1);
        batch.vertices.push_back(v2);
        ++tmp.triangle_count;
        return true;
    };

    // Binary STL check takes priority over ASCII "solid" prefix (handles binary headers starting with "solid").
    bool is_binary = false;
    if (buf.size() >= 84) {
        std::uint32_t tri_count = read_u32_le(buf.data() + 80);
        std::uint64_t expected_size = 84ULL + static_cast<std::uint64_t>(tri_count) * 50ULL;
        if (tri_count > 0 && expected_size == static_cast<std::uint64_t>(buf.size())) {
            is_binary = true;
            batch.vertices.reserve(static_cast<std::size_t>(tri_count) * 3u);
            for (std::uint32_t i = 0; i < tri_count; ++i) {
                const unsigned char *rec = buf.data() + 84u + static_cast<std::size_t>(i) * 50u;
                Vec3 n{read_f32_le(rec + 0), read_f32_le(rec + 4), read_f32_le(rec + 8)};
                Vec3 p0{read_f32_le(rec + 12), read_f32_le(rec + 16), read_f32_le(rec + 20)};
                Vec3 p1{read_f32_le(rec + 24), read_f32_le(rec + 28), read_f32_le(rec + 32)};
                Vec3 p2{read_f32_le(rec + 36), read_f32_le(rec + 40), read_f32_le(rec + 44)};
                if (!push_tri(n, p0, p1, p2)) return false;
            }
            tmp.raw_faces = tri_count;
            tmp.raw_positions = static_cast<std::size_t>(tri_count) * 3u;
        }
    }

    if (!is_binary) {
        std::string text(reinterpret_cast<const char *>(buf.data()), buf.size());
        std::istringstream ss(text);
        std::string line;
        bool first = true;
        Vec3 cur_n{0.0f, 0.0f, 0.0f};
        std::vector<Vec3> loop_pts;
        while (std::getline(ss, line)) {
            line = strip_bom_and_cr(std::move(line), first);
            first = false;
            std::string trimmed = trim(line);
            if (trimmed.empty()) continue;
            std::istringstream iss(trimmed);
            std::string kw;
            iss >> kw;
            if (kw == "facet") {
                std::string nkw;
                cur_n = {0.0f, 0.0f, 0.0f};
                if (iss >> nkw && nkw == "normal") {
                    iss >> cur_n.x >> cur_n.y >> cur_n.z;
                }
                loop_pts.clear();
            } else if (kw == "vertex") {
                Vec3 p{};
                if (iss >> p.x >> p.y >> p.z) {
                    loop_pts.push_back(p);
                }
            } else if (kw == "endfacet") {
                if (loop_pts.size() >= 3) {
                    ++tmp.raw_faces;
                    for (std::size_t i = 2; i < loop_pts.size(); ++i) {
                        if (!push_tri(cur_n, loop_pts[0], loop_pts[i - 1], loop_pts[i])) return false;
                    }
                }
                loop_pts.clear();
            }
        }
        tmp.raw_positions = tmp.triangle_count * 3u;
    }

    tmp.batches.push_back(std::move(batch));
    if (!normalize_model(tmp, err)) {
        return false;
    }
    out = std::move(tmp);
    return true;
}

}  // namespace

bool load_model(const fs::path &path, ModelData &out, std::string &err) {
    std::string ext = to_lower_ascii(safe_path_label(path.extension()));
    if (ext == ".obj") {
        return load_obj(path, out, err);
    }
    if (ext == ".stl") {
        return load_stl(path, out, err);
    }
    err = "Unsupported model format (expected .obj or .stl): " + safe_path_label(path);
    return false;
}

}  // namespace gm
