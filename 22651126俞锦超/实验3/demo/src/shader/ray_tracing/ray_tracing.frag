#version 330 core

// ============================================================
// 光照模型 B：实时光线追踪模型（延迟光照 + 二级射线）
//
// 主光线（相机 → 可见表面）仍由 G-buffer 光栅化给出，保证复杂模型的主命中
// 精确且高效；光照阶段从可见点 P 出发发射真正的光线：
//   1. 直接光照：对每个光源用 GGX 微表面 BRDF 计算高光与漫反射；
//   2. 阴影射线：向光源表面采样点发射遮挡射线（BVH + 地面），得到带软边的阴影；
//   3. 反射射线：沿反射方向求最近交点，命中模型或地面则计算一次弹射着色，
//      未命中则采天空颜色，叠加菲涅尔项形成金属/光滑表面反射；
//   4. 环境遮蔽射线：在法线半球内余弦采样，短距离遮挡形成接触阴影（AO）。
// 模型三角形与 BVH 节点存放在纹理缓冲（samplerBuffer）中，支持 GL 3.3 Core。
//
// 输出为线性 HDR 辐射度（不做色调映射），由 postprocess/denoise.frag 做
// À-Trous 小波降噪、postprocess/composite.frag 统一完成曝光 / ACES / 伽马编码。
// ============================================================

in vec2 vUv;
out vec4 FragColor;

#include "../common/lighting.glsl"

// ---- G-buffer 与公共资源 ----
uniform sampler2D uGAlbedoRoughness;  // RT0：rgb 反照率，a 粗糙度
uniform sampler2D uGNormalMetallic;   // RT1：rgb 法线，a 金属度
uniform sampler2D uGWorldPosSpecular; // RT2：xyz 世界位置，a 高光强度
uniform sampler2D uGridTexture;       // 地面网格贴图（反射命中地面时采样）
uniform mat4 uInvViewProj;

// ---- 光线追踪加速结构（Buffer Texture，每个纹素 4 个 float）----
uniform samplerBuffer uBvhNodes;      // 每个节点占 2 个纹素：[bmin.xyz, left/first], [bmax.xyz, right/-count]
uniform samplerBuffer uBvhTriangles;  // 每个三角形占 4 个纹素：v0, edge1, edge2, normal
uniform int uBvhNodeCount;

// ---- 场景与开关参数 ----
uniform float uGroundHalfSize;        // 地面半边长
uniform float uGroundUvTiles;         // 地面 UV 平铺次数（用于反射时还原网格贴图坐标）
uniform float uGroundMipBias;         // 反射命中地面时网格贴图的 LOD 偏置（抗远处走样）
uniform vec3 uModelBaseColor;         // 模型基础色（反射命中模型时的近似反照率）
uniform int uRayShadows;              // 是否启用阴影射线
uniform int uRayReflections;          // 是否启用反射射线
uniform int uRayAO;                   // 是否启用 AO 射线
uniform int uShadowSamples;           // 每个光源的阴影采样数
uniform int uAoSamples;               // AO 采样数
uniform float uAoRadius;              // AO 采样半径
uniform int uFrameIndex;              // 帧序号（扰动随机种子）

const float kPi = 3.14159265359;
const float kRayBias = 0.004;         // 射线起点沿法线的偏移，防止自相交

// ============================================================
// 伪随机数：PCG 风格的整数哈希，每像素由坐标与帧号初始化种子
// ============================================================
uint hashSeed(uint x) {
    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}

float rand01(inout uint state) {
    state = state * 747796405u + 2891336453u;
    uint word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    word = (word >> 22u) ^ word;
    return float(word) / 4294967295.0;
}

// 单位球内均匀采样（软阴影光源采样）
vec3 randomInSphere(inout uint state) {
    float z = rand01(state) * 2.0 - 1.0;
    float a = rand01(state) * 6.28318530718;
    float r = sqrt(max(0.0, 1.0 - z * z));
    return vec3(r * cos(a), r * sin(a), z);
}

// 单位圆盘内均匀采样（平行光的角直径抖动）
vec2 randomInDisk(inout uint state) {
    float a = rand01(state) * 6.28318530718;
    float r = sqrt(rand01(state));
    return vec2(cos(a) * r, sin(a) * r);
}

// ============================================================
// BVH 遍历与光线求交
// ============================================================
float safeComponent(float v) {
    // 保留方向符号，只把过小的分量钳制到 1e-8，避免 1/0 产生 Inf/NaN。
    if (abs(v) >= 1e-8) {
        return v;
    }
    return v < 0.0 ? -1e-8 : 1e-8;
}

// 射线与轴对齐包围盒的 slab 测试；命中时返回进入距离 tNear。
bool slabTest(vec3 ro, vec3 invRd, vec3 bmin, vec3 bmax, float tMax, out float tNear) {
    vec3 t0 = (bmin - ro) * invRd;
    vec3 t1 = (bmax - ro) * invRd;
    vec3 tSmall = min(t0, t1);
    vec3 tBig = max(t0, t1);
    float enter = max(max(tSmall.x, tSmall.y), max(tSmall.z, 0.0));
    float exitT = min(min(tBig.x, tBig.y), tBig.z);
    tNear = enter;
    return exitT >= enter && enter < tMax;
}

// Möller-Trumbore 射线-三角形求交（双面）。
bool intersectTriangle(int triIndex, vec3 ro, vec3 rd, float tMax, out float tHit) {
    int base = triIndex * 4;
    vec3 v0 = texelFetch(uBvhTriangles, base).xyz;
    vec3 e1 = texelFetch(uBvhTriangles, base + 1).xyz;
    vec3 e2 = texelFetch(uBvhTriangles, base + 2).xyz;

    vec3 pv = cross(rd, e2);
    float det = dot(e1, pv);
    if (abs(det) < 1e-8) {
        return false;
    }
    float invDet = 1.0 / det;
    vec3 tv = ro - v0;
    float u = dot(tv, pv) * invDet;
    if (u < 0.0 || u > 1.0) {
        return false;
    }
    vec3 qv = cross(tv, e1);
    float v = dot(rd, qv) * invDet;
    if (v < 0.0 || u + v > 1.0) {
        return false;
    }
    tHit = dot(e2, qv) * invDet;
    return tHit > 0.001 && tHit < tMax;
}

// 在模型 BVH 中追踪一条射线。
// anyHit = true 时命中任意三角形立即返回（阴影 / AO 只需要“是否遮挡”）；
// anyHit = false 时返回最近交点（hitT 与 hitTri）。
bool traceModel(vec3 ro, vec3 rd, float tMax, bool anyHit, out float hitT, out int hitTri) {
    hitT = tMax;
    hitTri = -1;
    if (uBvhNodeCount <= 0) {
        return false;
    }

    vec3 invRd = 1.0 / vec3(safeComponent(rd.x), safeComponent(rd.y), safeComponent(rd.z));

    // 显式栈：中位数划分的 BVH 深度约为 log2(N)，48 层足够容纳万级到百万级三角形。
    int stack[48];
    int stackSize = 0;
    stack[stackSize++] = 0;

    while (stackSize > 0) {
        int nodeIndex = stack[--stackSize];
        vec4 nodeMin = texelFetch(uBvhNodes, nodeIndex * 2);
        vec4 nodeMax = texelFetch(uBvhNodes, nodeIndex * 2 + 1);

        float tNear;
        if (!slabTest(ro, invRd, nodeMin.xyz, nodeMax.xyz, hitT, tNear)) {
            continue;
        }

        if (nodeMax.w < 0.0) {
            // 叶子节点：nodeMin.w = 首个三角形编号，nodeMax.w = -三角形数量
            int first = int(nodeMin.w + 0.5);
            int count = int(-nodeMax.w + 0.5);
            for (int i = 0; i < count; ++i) {
                float t;
                if (intersectTriangle(first + i, ro, rd, hitT, t)) {
                    hitT = t;
                    hitTri = first + i;
                    if (anyHit) {
                        return true;
                    }
                }
            }
        } else {
            // 内部节点：nodeMin.w = 左孩子，nodeMax.w = 右孩子
            int left = int(nodeMin.w + 0.5);
            int right = int(nodeMax.w + 0.5);
            stack[stackSize++] = left;
            stack[stackSize++] = right;
        }
    }
    return hitTri >= 0;
}

// 射线与有限大小地面（y = 0 平面）求交。
bool intersectGround(vec3 ro, vec3 rd, float tMax, out float tHit) {
    tHit = 0.0;
    if (abs(rd.y) < 1e-6) {
        return false;
    }
    float t = -ro.y / rd.y;
    if (t <= 0.001 || t >= tMax) {
        return false;
    }
    vec3 hitPoint = ro + rd * t;
    if (abs(hitPoint.x) > uGroundHalfSize || abs(hitPoint.z) > uGroundHalfSize) {
        return false;
    }
    tHit = t;
    return true;
}

struct RayHit {
    float t;
    vec3 pos;
    vec3 normal;
    int material;  // 0 = 未命中, 1 = 模型, 2 = 地面
};

// 场景最近交点：同时考虑模型 BVH 与地面平面。
bool traceScene(vec3 ro, vec3 rd, out RayHit hit) {
    hit.t = 0.0;
    hit.pos = vec3(0.0);
    hit.normal = vec3(0.0, 1.0, 0.0);
    hit.material = 0;

    float modelT;
    int modelTri;
    bool modelHit = traceModel(ro, rd, 1e9, false, modelT, modelTri);

    float groundT;
    bool groundHit = intersectGround(ro, rd, modelHit ? modelT : 1e9, groundT);
    if (groundHit) {
        hit.t = groundT;
        hit.pos = ro + rd * groundT;
        hit.normal = vec3(0.0, 1.0, 0.0);
        hit.material = 2;
        return true;
    }
    if (modelHit) {
        vec3 n = normalize(texelFetch(uBvhTriangles, modelTri * 4 + 3).xyz);
        hit.t = modelT;
        hit.pos = ro + rd * modelT;
        hit.normal = dot(n, rd) > 0.0 ? -n : n;  // 双面：法线始终朝向射线来向
        hit.material = 1;
        return true;
    }
    return false;
}

// ============================================================
// 阴影射线：对光源表面随机采样，平均可见性得到软阴影系数 [0,1]
// ============================================================
float visibilityForLight(int lightIndex, vec3 P, vec3 N, inout uint rng) {
    if (uRayShadows == 0) {
        return 1.0;
    }
    int samples = clamp(uShadowSamples, 1, 8);
    vec3 origin = P + N * kRayBias;
    float visible = 0.0;

    for (int s = 0; s < samples; ++s) {
        float dummyT;
        int dummyTri;
        bool blocked = false;

        if (uLights[lightIndex].type == LIGHT_DIRECTIONAL) {
            // 平行光：在指向光源的方向附近做小圆盘抖动，产生半影。
            vec3 L = normalize(-uLights[lightIndex].direction);
            vec3 up = abs(L.y) > 0.95 ? vec3(1.0, 0.0, 0.0) : vec3(0.0, 1.0, 0.0);
            vec3 tangent = normalize(cross(up, L));
            vec3 bitangent = cross(L, tangent);
            vec2 disc = randomInDisk(rng) * max(uLights[lightIndex].sourceRadius, 0.0) * 0.06;
            vec3 dir = normalize(L + tangent * disc.x + bitangent * disc.y);
            blocked = traceModel(origin, dir, 1e9, true, dummyT, dummyTri);
        } else {
            // 点光源 / 聚光灯：在光源位置周围的小球内取采样点。
            vec3 jitter = randomInSphere(rng) * max(uLights[lightIndex].sourceRadius, 0.0);
            vec3 toLight = uLights[lightIndex].position + jitter - origin;
            float dist = length(toLight);
            float maxDist = dist - 0.03;
            if (maxDist <= 0.0) {
                visible += 1.0;
                continue;
            }
            vec3 dir = toLight / max(dist, 1e-5);
            blocked = traceModel(origin, dir, maxDist, true, dummyT, dummyTri);
        }

        if (!blocked) {
            visible += 1.0;
        }
    }
    return visible / float(samples);
}

// ============================================================
// 环境遮蔽：法线半球余弦加权采样，短距离内被遮挡的比例
// ============================================================
float ambientOcclusion(vec3 P, vec3 N, inout uint rng) {
    if (uRayAO == 0) {
        return 1.0;
    }
    int samples = clamp(uAoSamples, 1, 8);
    vec3 up = abs(N.y) < 0.99 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0);
    vec3 tangent = normalize(cross(up, N));
    vec3 bitangent = cross(N, tangent);

    vec3 origin = P + N * (kRayBias * 1.5);
    float occluded = 0.0;

    for (int s = 0; s < samples; ++s) {
        float u1 = rand01(rng);
        float u2 = rand01(rng);
        float r = sqrt(u1);
        float phi = 6.28318530718 * u2;
        vec3 local = vec3(r * cos(phi), r * sin(phi), sqrt(max(0.0, 1.0 - u1)));
        vec3 dir = normalize(tangent * local.x + bitangent * local.y + N * local.z);

        float dummyT;
        int dummyTri;
        bool blocked = traceModel(origin, dir, uAoRadius, true, dummyT, dummyTri);
        if (!blocked && origin.y > 0.0 && dir.y < -1e-5) {
            // 模型表面向下方的采样射线可能被地面挡住：接触区域自然变暗。
            float tg = -origin.y / dir.y;
            if (tg > 0.001 && tg < uAoRadius) {
                blocked = true;
            }
        }
        if (blocked) {
            occluded += 1.0;
        }
    }
    return 1.0 - 0.9 * (occluded / float(samples));
}

// 一次弹射着色：反射射线击中模型或地面后，用简化的漫反射 + 环境光估色。
vec3 shadeReflectionHit(RayHit hit, float roughness) {
    vec3 albedo = uModelBaseColor;
    if (hit.material == 2) {
        // 地面：按与几何通道一致的 UV 映射采样网格贴图（sRGB → 线性）。
        vec2 uv = (hit.pos.xz / (2.0 * uGroundHalfSize) + 0.5) * uGroundUvTiles;
        // Mipmapping：反射射线命中地面的位置远离反射起点、或表面越粗糙，
        // 反射锥张角越大，应采样越高 mip 层级；这里用显式 textureLod（分支内无法用隐式导数），
        // 消除远处地面网格线在反射中的闪烁与摩尔纹。
        float lod = uGroundMipBias +
                    clamp(roughness * 6.0 + log2(max(hit.t, 1.0)) * 0.75, 0.0, 6.0);
        albedo = textureLod(uGridTexture, uv, lod).rgb;
    }

    vec3 irradiance = uAmbient;
    for (int i = 0; i < MAX_LIGHTS; ++i) {
        if (i >= uLightCount) {
            break;
        }
        vec3 L;
        vec3 radiance;
        float dist;
        if (!evaluateLight(i, hit.pos, L, radiance, dist)) {
            continue;
        }
        irradiance += radiance * max(dot(hit.normal, L), 0.0);
    }
    return albedo * irradiance;
}

void main() {
    // 当前像素对应的相机主光线（仅用于背景天空与视线方向 V）。
    vec4 farClip = uInvViewProj * vec4(vUv * 2.0 - 1.0, 1.0, 1.0);
    vec3 rd = normalize(farClip.xyz / farClip.w - uViewPos);

    vec4 worldSample = texture(uGWorldPosSpecular, vUv);
    if (worldSample.w <= 0.0) {
        // 背景：输出线性 HDR 天空色，交由后处理统一色调映射。
        FragColor = vec4(skyColor(rd), 1.0);
        return;
    }

    // ---- 从 G-buffer 读取主命中点的几何与材质 ----
    vec3 P = worldSample.xyz;
    float specularStrength = worldSample.w;
    vec4 normalSample = texture(uGNormalMetallic, vUv);
    vec4 albedoSample = texture(uGAlbedoRoughness, vUv);

    vec3 N = normalize(normalSample.rgb);
    vec3 V = -rd;
    if (dot(N, V) < 0.0) {
        N = -N;
    }
    vec3 albedo = albedoSample.rgb;
    float roughness = clamp(albedoSample.a, 0.04, 1.0);
    float metallic = clamp(normalSample.a, 0.0, 1.0);

    // 每个像素独立的随机数种子：坐标哈希 + 帧号。
    uint rng = hashSeed(uint(gl_FragCoord.x) + 1973u * uint(gl_FragCoord.y) +
                        26699u * uint(uFrameIndex));

    vec3 F0 = mix(vec3(0.04), albedo, metallic) * specularStrength;
    float ndv = max(dot(N, V), 0.0);
    float alpha = roughness * roughness;
    float alpha2 = alpha * alpha;
    float k = (roughness + 1.0);
    k = k * k / 8.0;

    vec3 directDiffuse = vec3(0.0);
    vec3 directSpecular = vec3(0.0);

    // ---- 1. 直接光照 + 阴影射线 ----
    for (int i = 0; i < MAX_LIGHTS; ++i) {
        if (i >= uLightCount) {
            break;
        }
        vec3 L;
        vec3 radiance;
        float dist;
        if (!evaluateLight(i, P, L, radiance, dist)) {
            continue;
        }

        float ndl = dot(N, L);
        if (ndl <= 0.0) {
            continue;
        }

        float visibility = visibilityForLight(i, P, N, rng);
        if (visibility <= 0.0) {
            continue;
        }
        directDiffuse += radiance * ndl * visibility;

        // GGX 高光（Cook-Torrance）：D * G * F / (4 * N·L * N·V)
        vec3 H = normalize(L + V);
        float ndh = max(dot(N, H), 0.0);
        float vdh = max(dot(V, H), 0.0);
        float dDenom = ndh * ndh * (alpha2 - 1.0) + 1.0;
        float D = alpha2 / max(kPi * dDenom * dDenom, 1e-6);
        float G = (ndv / (ndv * (1.0 - k) + k)) * (ndl / (ndl * (1.0 - k) + k));
        vec3 F = F0 + (vec3(1.0) - F0) * pow(1.0 - vdh, 5.0);
        vec3 specular = (D * G) * F / max(4.0 * ndv * ndl, 1e-4);
        directSpecular += radiance * ndl * visibility * specular;
    }

    // ---- 2. 环境遮蔽 + 环境光 ----
    float ao = ambientOcclusion(P, N, rng);
    vec3 diffuse = albedo * (1.0 - metallic) * (directDiffuse + uAmbient * ao);
    vec3 color = diffuse + directSpecular;

    // ---- 3. 反射射线 ----
    if (uRayReflections != 0) {
        vec3 R = reflect(rd, N);
        vec3 reflectionColor = skyColor(R);

        RayHit hit;
        if (traceScene(P + N * (kRayBias * 2.0), R, hit)) {
            reflectionColor = shadeReflectionHit(hit, roughness);
        }

        // 菲涅尔（带粗糙度修正）：视线越掠射、表面越光滑，反射越强。
        float gloss = 1.0 - roughness;
        vec3 F = F0 + (max(vec3(gloss), F0) - F0) * pow(1.0 - ndv, 5.0);
        color += reflectionColor * F * gloss * (0.55 + 0.45 * ao);
    }

    // 金属/光滑表面在环境光下的一点点环境高光，避免背光侧完全死黑。
    color += F0 * uAmbient * ao * 0.5;

    // 输出线性 HDR：夹紧到有限范围，防止高光尖峰在半精度浮点中溢出为 Inf/NaN，
    // 也避免单像素萤火虫被后续降噪扩散。
    FragColor = vec4(clamp(color, vec3(0.0), vec3(64.0)), 1.0);
}
