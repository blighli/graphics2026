#pragma once
#include "mesh.hpp"
#include <random>
inline float meadowHeight(float x, float z) {
    float radius = std::sqrt(x * x + z * z);
    // 往返路线及脚掌覆盖的网格保持平坦，向外渐变到原有山坡。
    float edge = std::max(std::abs(x) - 10.f, std::abs(z) - 5.f);
    return std::clamp(edge / 5.f, 0.f, 1.f) * std::clamp((radius - 6.f) / 21, 0.f, 1.f) *
               (1.5f * std::sin(.185f * x + .097f * z) + 1.15f * std::cos(.18f * z) - .3f) +
           std::max(radius - 35, 0.f) * .064f;
}
inline float road(float z) {
    return .34f * z + 2.6f * std::sin(.29f * z);
}
inline Geometry meadow() {
    Geometry data;
    std::mt19937 gen(712);
    auto random = [&](float a = 0, float b = 1) { return std::uniform_real_distribution<float>(a, b)(gen); };
    auto tri = [&](Vec3 a, Vec3 b, Vec3 c, Vec3 col, float k) {
        Vec3 n = unit(cross(b - a, c - a));
        for (auto p : {a, b, c})
            data.push_back({p, n, col, k});
    };
    auto pos = [](float x, float z) { return Vec3{x, meadowHeight(x, z), z}; };
    for (int i = -72; i < 72; i++)
        for (int j = -72; j < 72; j++) {
            float x = i * 1.25f, z = j * 1.25f;
            auto a = pos(x, z), b = pos(x, z + 1.25f), c = pos(x + 1.25f, z + 1.25f), d = pos(x + 1.25f, z);
            tri(a, b, c, {}, 2);
            tri(a, c, d, {}, 2);
        }
    // 草叶与花瓣分布在弯曲小径两侧。
    for (int i = 0; i < 21500; ++i) {
        float x = random(-28, 28), z = random(-28, 28);
        if ((z > -4 && std::abs(x - road(z)) < random(.92, 1.45)) || x * x + z * z < 16)
            continue;
        Vec3 p = pos(x, z) + Vec3{0, -.032, 0};
        float h = random(.105, .32), a = random(0, pi * 2);
        Vec3 u = {std::cos(a), 0, std::sin(a)}, v = cross(u, {0, 1, 0});
        Vec3 col = Vec3{.46, .67, .19} * random(.82, 1.19);
        for (auto s : {u, v}) {
            tri(p - s * .08f, p + s * .08f, p + Vec3{.10f, h, .02}, col, 3);
        }
        if (random() < .165f) {
            Vec3 petal = random() < .47f   ? Vec3{1, .97, .75}
                         : random() < .47f ? Vec3{1, .71, .14}
                                           : Vec3{1, .39, .34};
            auto c = p + Vec3{.09f, h * .87f, 0};
            for (int j = 0; j < 5; ++j) {
                float phi = 2 * pi * j / 5;
                Vec3 r{std::cos(phi), 0, std::sin(phi)}, m = cross(r, {0, 1, 0});
                Vec3 q = c + r * .083f + Vec3{0, .062f, 0};
                tri(c, q - m * .045f, q + m * .045f, petal, 4);
            }
        }
    }
    // 山坡上错落的针叶林。
    for (int i = 0; i < 535; i++) {
        float a = random(0, 2 * pi), r = random(21, 65);
        float x = r * std::cos(a), z = r * std::sin(a);
        if (std::sin(a * 7) > .27f && r < 33)
            continue;
        auto c = pos(x, z);
        float h = random(1.65, 5.05);
        for (int j = 0; j < 4; j++) {
            float y = j == 0 ? -.2f : h * (.015f + j * .195f);
            float rad = j == 0 ? .13f : h * (.24f - .032f * j);
            auto col = (j == 0 ? Vec3{.34, .27, .2} : Vec3{.075, .36, .29}) * random(.91, 1.37);
            for (int t = 0; t < 7; t++) {
                auto corner = [&](int k) {
                    float ang = k * 2 * pi / 7;
                    return c + Vec3{rad * std::cos(ang), y, rad * std::sin(ang)};
                };
                tri(corner(t), c + Vec3{0, y + h * .435f, 0}, corner(t + 1), col, 5);
            }
        }
    }
    return data;
}
