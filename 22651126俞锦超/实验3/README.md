# 实验 3：复杂三维模型显示

基于 **OpenGL 3.3 Core + GLFW + GLEW + GLM + Assimp + Dear ImGui** 的第三次作业实现。
同一份复杂人头模型 `WaltHead` 以 **OBJ / 3DS / STL** 三种格式存放在 `assets/models/`，
统一由 **Open Asset Import Library (Assimp)** 导入；渲染采用“G-buffer 几何通道 + 可切换光照通道”的
延迟渲染结构，可在 ImGui 面板中一键切换 **Blinn-Phong 多光源** 与 **光线追踪（阴影 / 反射 / AO 射线）**
两种着色器程序，并支持 **以模型为中心的轨道浏览** 与 **以视点为中心的场景漫游** 两种视点浏览方式。

![默认画面：光线追踪 + ImGui 控制面板](docs/images/01_ray_tracing_ui.png)

## 作业要求对照

| 作业要求 | 实现位置 | 说明 |
| --- | --- | --- |
| 1. 支持 OBJ / 3DS / STL 至少 1 种（本项目 3 种全支持） | `src/model/`、`assets/models/`、`src/lib/assimp/` | 同一模型的三种格式各一份；Assimp 导入后经归一化、3DS 轴向转换、STL 平滑法线重建，最终得到完全一致的网格（8146 顶点 / 16160 三角形） |
| 2. 多个光源的光照效果，使用着色器渲染 | `src/lighting/`、`src/shader/` | 默认 3 盏灯：暖色点光源主光 + 冷色平行光补光 + 洋红聚光灯轮廓光；支持平行光 / 点光源 / 聚光灯，可增删、开关并实时调节颜色、强度、位置、方向、锥角；Blinn-Phong 与光线追踪共用同一套光源数据 |
| 2（扩展）. 控件切换顶点/片段着色器实现不同光照效果 | `src/shader/blinn_phong/`、`src/shader/ray_tracing/`、`src/ui/ControlPanel` | ImGui 面板“光照”页 / 快捷键 `1` `2` 实时切换 Blinn-Phong 与 Ray Tracing 两套 `.vert` + `.frag` 程序 |
| 3. 多种视点浏览方式：模型中心平移 / 旋转 / 缩放 | `src/interaction/OrbitCamera.*` | 左键拖动旋转、右键/中键拖动平移、滚轮缩放，`R` 重置 |
| 3. 多种视点浏览方式：视点中心场景漫游 | `src/interaction/WalkCamera.*` | 第一人称漫游：WASD 移动、Q/E 升降、Shift 加速、拖动鼠标环视、滚轮推拉 |
| 使用 ImGui 按钮 / 标签 / 表单控件 | `src/ui/` | 三标签页面板：单选按钮、复选框、下拉框、滑块、颜色选择器、折叠面板、按钮、文字标签与提示 |
| 库文件放在 `src/lib` | `src/lib/imgui/`、`src/lib/assimp/` | Dear ImGui 1.92.9b 源码；Assimp 6.0.4 头文件 + 共享库及依赖（详见 `src/lib/*/README.md`） |
| CMake + Ninja 管理 | `CMakeLists.txt`、`src/CMakeLists.txt` | 支持 `cmake -S src -B build -G Ninja` 或根目录 `cmake -S . -B build -G Ninja` |

## 构建与运行

### 依赖

系统依赖（Ubuntu / WSL，与实验 2 相同基础上增加 Ninja）：

```bash
sudo apt install cmake ninja-build g++ libglfw3-dev libglew-dev libglm-dev zlib1g-dev libgl1-mesa-dev
```

Assimp 与 Dear ImGui **不需要另外安装**：

* `src/lib/imgui/` 为 Dear ImGui v1.92.9b 源码（核心文件 + GLFW/OpenGL3 后端），CMake 直接编成静态库；
* `src/lib/assimp/` 为 Assimp 6.0.4 的安装头文件与预编译共享库（含传递依赖 libdraco / libminizip / libpugixml），
  编译期只链接 `libassimp.so.6`，运行时通过 `DT_RPATH` 定位到 `src/lib/assimp/lib`。

> 随项目分发的 Assimp 共享库为 **x86-64 Linux（Ubuntu 26.04 / glibc / GCC 15）** 构建。
> 若要在其他平台/发行版编译，安装对应的 Assimp 开发包并把头文件与 `libassimp.so.*` 替换到
> `src/lib/assimp/{include,lib}` 即可，CMake 不需要改动。

### 编译

在 `实验3/` 目录下（推荐）：

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/main
```

也可以直接把 `src/` 当作工程根目录（骨架里 `src/CMakeLists.txt` 的设计方式）：

```bash
cmake -S src -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/main
```

两种入口生成的程序都在 `build/main`。着色器目录与资源目录在编译期写成源码树绝对路径，
因此从任意工作目录启动都能找到 `assets/` 与 `src/shader/`；修改 GLSL 后无需重新构建，重启程序即可生效。

> WSLg 下若出现 `libEGL warning`、`ZINK: failed to choose pdev`、`GLEW_ERROR_NO_GLX_DISPLAY`
> 属于软件渲染（llvmpipe）与 EGL 环境的正常提示，程序已兼容并继续运行。
> 窗口默认 1360×820；光线追踪在软件渲染下默认以 0.65× 内部分辨率运行，切换 Blinn-Phong 或连接真实 GPU 会明显更快。
> 在 HiDPI / Wayland 环境下帧缓冲会按缩放因子放大（例如 2× 即 2720×1640），llvmpipe 的帧率会相应下降，
> 此时可在面板中调低“追踪分辨率”或缩小窗口；真实 GPU 上不受影响。

## 操作方式

### 鼠标 / 键盘

| 操作 | 轨道浏览（模型中心） | 场景漫游（视点中心） |
| --- | --- | --- |
| 左键拖动 | 绕模型旋转（球面轨道） | 环视（改变相机 yaw / pitch） |
| 右键 / 中键拖动 | 在相机平面内平移模型中心 | 右键拖动同样可环视 |
| 滚轮 | 拉近 / 推远（缩放） | 沿视线方向前后推拉 |
| `W` `A` `S` `D` | — | 前 / 左 / 后 / 右移动 |
| `Q` / `E`（或 `Ctrl` / `空格`） | — | 下降 / 上升 |
| `Shift` | — | 移动加速 |

| 快捷键 | 功能 |
| --- | --- |
| `V` | 切换视点浏览方式（模型中心 ↔ 视点中心） |
| `R` | 重置当前浏览模式的视角 |
| `1` / `2` | 切换 Blinn-Phong / 光线追踪光照模型 |
| `F1` | 显示 / 隐藏 ImGui 控制面板 |
| `F12` | 保存当前画面到 `screenshot_001.png`（依次递增，含面板） |
| `Esc` | 退出 |

鼠标位于控制面板上时，平移/旋转/缩放/滚轮动作由 ImGui 消费，不会带动相机；
在面板输入控件（如拖动滑块）期间，相机快捷键也会被屏蔽。

### ImGui 控制面板

面板固定停靠在左上角，分为三个标签页：

| 标签页 | 截图 | 内容 |
| --- | --- | --- |
| 模型与材质 | ![01](docs/images/01_ray_tracing_ui.png) | OBJ / 3DS / STL 单选按钮即时切换模型；重新加载当前模型；模型信息（格式、文件名、顶点/三角形数、原始统计、导入耗时、归一化包围盒、加载状态）；材质表单（基础色、粗糙度、金属度、高光强度） |
| 光照（上） | ![02](docs/images/02_lighting_panel.png) | 光照着色器单选：Blinn-Phong 多光源 / 光线追踪；曝光、环境光；光线追踪开关（阴影射线、反射射线、AO 射线）、采样数、AO 半径、追踪分辨率 |
| 光照（下） | ![02b](docs/images/02b_lights_panel.png) | 多光源列表：每盏灯可折叠编辑（启用、移除、类型、颜色、强度、位置 / 传播方向、范围、聚光内外锥角、光源半径）；添加点光源 / 聚光灯 / 平行光（上限 8 盏）；恢复默认三灯布光 |
| 视点与系统 | ![08](docs/images/08_view_panel.png) | 视点浏览方式单选；当前模式操作提示与相机参数；重置当前 / 全部视角；隐藏面板、退出程序、快捷键说明 |

## 光照模型与着色器

### 渲染管线总览

```
Scene（模型 Mesh + 地面 Mesh + 材质 + 网格贴图）
        │
        ▼
┌────────────────────────────────────────────────────────────┐
│ 几何通道  shader/gbuffer/gbuffer.vert / gbuffer.frag       │
│ 关闭背面剔除、双面法线、线性空间写入三张浮点 G-buffer：    │
│   RT0 反照率(RGB) + 粗糙度(A)                              │
│   RT1 世界法线(RGB) + 金属度(A)                            │
│   RT2 世界位置(RGB) + 高光强度(A，<=0 表示背景)            │
└────────────────────────────────────────────────────────────┘
        │  全屏三角形 + 按 RenderSettings::lightingModel 切换
        ├──────────────────────────────────────────────┐
        ▼                                              ▼
┌─────────────────────────────┐      ┌────────────────────────────────────┐
│ blinn_phong/blinn_phong.*   │      │ ray_tracing/ray_tracing.*          │
│ 每像素遍历 uLights：         │      │ 每像素遍历 uLights：               │
│   Lambert 漫反射             │      │   GGX 高光 + 阴影射线（软阴影）    │
│   Blinn-Phong 半程向量高光   │      │   反射射线（一次弹射）             │
│   距离/锥角衰减              │      │   AO 射线（半球余弦采样）          │
│   ACES 色调映射 + 曝光       │      │   模型 BVH + 地面解析求交          │
└─────────────────────────────┘      └────────────────────────────────────┘
        │                                              │
        └──────────────► 默认帧缓冲（RGB8）◄───────────┘
                               │
                     glBlitFramebuffer 放大（仅 RT 降分辨率时）
                               │
                     Dear ImGui 面板叠加绘制
```

* 两个光照通道的顶点着色器（`blinn_phong.vert` / `ray_tracing.vert`）都用 `gl_VertexID` 生成全屏大三角形，
  真正的逐像素光照全部在片段着色器中完成；公共光源结构、衰减、天空与色调映射抽到
  `shader/common/lighting.glsl`，由 `Shader` 在编译前展开 `#include` 内联（GLSL 3.30 本身没有 `#include`）。
* 输出端不使用 `GL_FRAMEBUFFER_SRGB`，而是在着色器里做 ACES 色调映射 + 2.2 伽马编码，
  ImGui 直接输出 sRGB 颜色，互不干扰。

### A. Blinn-Phong 多光源（`shader/blinn_phong/`）

* 从 G-buffer 读取反照率、粗糙度、世界法线和位置；对每盏启用光源计算 `radiance * max(N·L, 0) * (diffuse + specular)`。
* 漫反射为 Lambert；高光使用半程向量 `H = normalize(L + V)`，指数由粗糙度映射（光滑→180，粗糙→6），
  并乘归一化系数避免不同粗糙度下高光能量剧烈变化。
* 所有光源类型共用 `evaluateLight()`：平行光无衰减；点光源与聚光灯使用平方反比 + 平滑范围窗口；
  聚光灯额外乘 `smoothstep(outerCos, innerCos, cosAngle)` 的锥角衰减。
* 无阴影/反射/AO 计算，用于快速交互并观察多光源叠加。

### B. 光线追踪（`shader/ray_tracing/` + `src/raytrace/`）

主光线（相机 → 首个可见表面）仍由 G-buffer 光栅化得到，保证复杂模型主命中精确、开销恒定；
从可见点 `P` 出发再发射真正的光线，覆盖传统光栅化难以实现的效果：

1. **直接光照**：GGX 微表面 BRDF（法线分布 D、Smith 几何项 G、Schlick 菲涅尔 F）计算每个光源的漫反射与高光；
2. **阴影射线（软阴影）**：对每个光源的光源表面随机采样（点/聚光灯在 `sourceRadius` 球内抖动，平行光做角直径圆盘抖动），
   向采样点发射遮挡射线，对模型 BVH 做 any-hit 遍历，平均得到 `[0,1]` 可见性；
3. **反射射线（一次弹射）**：沿 `reflect(-V, N)` 求最近交点（模型 BVH + 地面平面），
   命中模型用其基础色、命中地面按网格贴图 UV 采样，叠加一次简化 Lambert 光照；未命中则采样程序化天空。
   菲涅尔项采用带粗糙度修正的 Schlick 近似，粗糙度越低反射越清晰、越强；
4. **环境遮蔽（AO）**：在法线半球内做余弦加权采样，短距离 `aoRadius` 内被模型或地面遮挡的比例形成接触阴影，
   使凹缝与模型底部自然变暗；
5. **输出**：`directDiffuse + directSpecular + indirectDiffuse + reflection + 环境高光` 经曝光与 ACES 映射后伽马编码。

**加速结构（`src/raytrace/`）**：

* `Bvh`（纯 CPU）：把模型三角形变换到世界空间，预计算 `v0 / edge1 / edge2 / normal`，
  以质心最长轴做中位规划分构建满二叉树，叶子最多 4 个三角形；叶子内三角形重排为连续数组。
  节点用两个 `vec4` 打包包围盒与孩子/三角形下标（叶子 `bmax.w = -count` 区分内部节点），
  避免额外索引数组。
* `RayTraceScene`：把节点与三角形数组上传为 **RGBA32F 纹理缓冲（Buffer Texture）**，
  光照通道用 `samplerBuffer` + `texelFetch` 读取；这样整套光线追踪保持在 OpenGL 3.3 Core 下，
  不依赖 GL 4.3 的 SSBO。绑定在纹理单元 4 / 5，地面贴图在 3，G-buffer 在 0 / 1 / 2。
* 模型格式切换后 `Scene::revision()` 递增，`Renderer` 在下一帧自动调用 `RayTraceScene::init()` 重建 BVH，
  不需要 Scene 持有渲染器指针。

光线追踪通道可按 `rayResolutionScale`（0.50–1.00）降低内部分辨率，再经 `glBlitFramebuffer` 双线性放大到窗口；
面板中可分别开关阴影 / 反射 / AO 并调节采样数与 AO 半径。光线追踪结果会随采样数增减而出现轻微随机噪声，
默认 3 采样/0.65× 兼顾软件渲染下的交互速度。

### 两种模型对比（同一视角、同一组光源）

| Blinn-Phong 多光源 | 光线追踪（阴影 / 反射 / AO） |
| --- | --- |
| ![Blinn-Phong](docs/images/03_blinn_phong.png) | ![Ray Tracing](docs/images/04_ray_tracing.png) |
| 没有遮挡、镜面反射与接触阴影；地面只有直接高光 | 头部在光滑展台上形成镜像反射，模型底部与地面接触处出现 AO 与软阴影；地面高光为 GGX 微表面分布 |

### 以视点为中心的漫游

![场景漫游](docs/images/05_walk_mode.png)

`--view walk` 或按 `V` 进入：相机站在模型正前方，`W/S/A/D` 沿视线方向移动，
拖动鼠标在相机当前位置环视；光线追踪下同样保留模型反射、软阴影与 AO。

## 模型导入与处理

### 资源文件

`assets/models/` 下是**同一个模型**（three.js 示例模型 `WaltHead`，由 Blender 导出的头部半身像）的三种格式：

| 文件 | 格式 | 说明 |
| --- | --- | --- |
| `WaltHead.obj` + `WaltHead.mtl` | Wavefront OBJ | 文本格式，自带逐顶点法线（8146 顶点 / 16160 三角形） |
| `WaltHead.3ds` | 3D Studio 3DS | 二进制格式，由 Assimp 命令行从同一 OBJ 导出 |
| `WaltHead.stl` | Stereolithography STL | 只含三角面片（48480 个独立顶点），由 Assimp 命令行从同一 OBJ 导出 |

转换脚本见 `tools/convert_models.sh`（需要系统安装 `assimp` 命令行工具；本环境使用 Assimp 6.0.4 的 `assimp export` 生成）。
OBJ 原始模型来源：<https://github.com/mrdoob/three.js/blob/dev/examples/models/obj/walt/WaltHead.obj>。

### 处理流水线

```
文件路径
  │
  ▼
model/AssimpImporter        Assimp::Importer 读取
  │   flags: Triangulate | SortByPType | JoinIdenticalVertices | GenSmoothNormals
  │          | FlipUVs | ImproveCacheLocality | FindInvalidData
  │          STL 额外使用 ForceGenNormals：合并重复顶点后重新生成平滑法线
  │   递归遍历节点树，把变换烘焙进顶点，过滤非三角形图元
  ▼
model/ModelLoader           记录格式、耗时；3DS 额外执行轴向转换
  │   3DS 为 Z-up 且导入后高度轴向下：绕 X 轴 +90° 旋转 (x, y, z) -> (x, -z, y)，
  │   使其与 OBJ / STL 的 Y-up、正面 +Z 完全一致
  ▼
model/ModelProcessor        归一化与法线保障
  │   等比缩放使最大边长 = 2.0，包围盒中心移到 (0, 1, 0)（底部贴合地面 y = 0）
  │   法线逐顶点归一化；发现零长度/非法法线时按面积加权重算平滑法线
  ▼
ModelData（CPU 端顶点 + 索引 + 统计 + 包围盒）
  ├─► scene/Mesh::upload()      上传 VAO/VBO/EBO 用于 G-buffer 几何通道
  └─► raytrace/RayTraceScene    构建 BVH 并上传纹理缓冲
```

三种格式最终都得到 **8146 顶点 / 16160 三角形 / 包围盒 1.43 × 2.00 × 1.46**，在场景中完全重合；
`docs/images/06_model_3ds.png` 与 `docs/images/07_model_stl.png` 是 3DS、STL 的 Blinn-Phong 渲染结果。
面板“模型”页会显示原始顶点/三角形数（STL 导入时是 48480 个顶点，合并后回到 8146）与加载耗时。

## 视点浏览实现

* **`OrbitCamera`（模型中心）**：用 `target + 球坐标(yaw, pitch) * distance` 表示相机位置；
  `orbit()` 改 yaw / pitch 并限制俯仰避免穿地；`pan()` 用目标深度处的“像素→世界”比例在相机平面内移动 target；
  `zoom()` 用指数缩放并限制最小/最大距离；`reset(center, radius)` 按模型包围球 `r / sin(fov/2) * 1.15` 计算初始距离。
* **`WalkCamera`（视点中心）**：保存 `position / yaw / pitch / fov`；`forward()` 含俯仰分量，`right()` 只与 yaw 有关（FPS 手感）；
  `move()` 按时间步长平移并限制在 24m 地面范围与 0.25–8m 高度内；`look()` 改变 yaw / pitch 并钳制俯仰 ±83°；`dolly()` 用于滚轮沿视线推拉。
* **`InteractionController`**：统一接收鼠标按键、移动、滚轮、按键状态，按当前 `ViewMode` 与 `DragMode` 分发给对应相机；
  左键旋转 / 右键平移与左键环视通过 4 像素阈值之外的状态机区分（按下即锁定本次拖动用途）；
  `update(dt)` 只在漫游模式下把按下的 `WASD/QE/Shift` 转为移动向量。相机类本身不依赖 GLFW / OpenGL，仅做数学运算。

## 多光源数据约定

`lighting/Lighting` 保存 `std::vector<Light>`（最多 `kMaxLights = 8`），`upload()` 只把 `enabled` 的光源压缩到连续下标，
写入 GLSL 结构数组 `uLights[i].{type, position, direction, color, intensity, range, innerCos, outerCos, sourceRadius}`
以及 `uLightCount / uAmbient / uSkyTop / uSkyHorizon / uExposure`：

| 类型 | 字段 | 着色器行为 |
| --- | --- | --- |
| 平行光 | `direction`（传播方向）、`color`、`intensity` | `L = normalize(-direction)`，无衰减 |
| 点光源 | `position`、`color`、`intensity`、`range` | 距离衰减 `window²/(d²+0.35)` |
| 聚光灯 | 点光源字段 + `direction`、`innerConeDeg`、`outerConeDeg` | 额外乘内外锥角 `smoothstep` |

默认三灯布光：
1. **暖色主光**：点光源，位置 (3.4, 3.5, 1.4)，暖橙色，强度 30，范围 18；
2. **冷色补光**：平行光，从模型左前上方入射，冷蓝色，强度 0.65；
3. **洋红轮廓光**：聚光灯，位置 (-2.4, 3.1, -3.0) 指向模型中心，洋红色，强度 55，内/外锥角 18° / 34°。

## 目录结构

```
实验3/
├── CMakeLists.txt                 # 顶层入口（add_subdirectory(src)）
├── assets/
│   ├── models/                    # 同一模型 WaltHead 的 OBJ(+MTL) / 3DS / STL
│   ├── fonts/wqy-microhei.ttc     # ImGui 中文字体（文泉驿微米黑）与许可证
│   └── grid.png                   # 地面网格贴图（运行时由 tools/gen_textures.py 生成）
├── docs/images/                   # README 截图
├── tools/
│   ├── gen_textures.py            # 纯 Python 生成 assets/grid.png
│   └── convert_models.sh          # 记录 OBJ -> 3DS / STL 的 Assimp 转换命令
└── src/
    ├── CMakeLists.txt             # 也可作为工程根：cmake -S src -B build -G Ninja
    ├── main.cpp                   # 窗口 / GL / 事件回调 / 主循环 / UI 命令应用 / 截图
    ├── model/
    │   ├── ModelData.h            # CPU 端顶点、材质、统计、包围盒
    │   ├── AssimpImporter.h/.cpp  # 仅负责 Assimp 导入与节点树合并
    │   ├── ModelProcessor.h/.cpp  # 归一化、3DS 轴向转换、法线重算
    │   └── ModelLoader.h/.cpp     # 对外入口：格式列表 + 导入 + 后处理 + 计时
    ├── scene/
    │   ├── Mesh.h/.cpp            # VAO/VBO/EBO 封装与地面网格
    │   └── Scene.h/.cpp           # 模型 / 地面 / 材质 / 贴图 / 包围球 / revision
    ├── raytrace/
    │   ├── Bvh.h/.cpp             # CPU 端中位数划分 BVH
    │   └── RayTraceScene.h/.cpp   # 世界空间三角形 + BVH -> 纹理缓冲上传/绑定
    ├── interaction/
    │   ├── OrbitCamera.h/.cpp     # 模型中心：旋转 / 平移 / 缩放
    │   ├── WalkCamera.h/.cpp      # 视点中心：第一人称漫游
    │   └── InteractionController.h/.cpp  # 输入状态机与模式分发
    ├── lighting/Lighting.h/.cpp   # 多光源数据结构与 uniform 上传
    ├── render/
    │   ├── RenderSettings.h       # 光照模型枚举、光线追踪参数、渲染分辨率计算
    │   └── Renderer.h/.cpp        # G-buffer / Blinn-Phong / Ray Tracing / 缩放输出
    ├── shader/
    │   ├── Shader.h/.cpp          # GLSL 编译链接、#include 展开、uniform 缓存
    │   ├── common/lighting.glsl   # 光源结构、衰减、天空、ACES、伽马
    │   ├── gbuffer/gbuffer.vert/.frag
    │   ├── blinn_phong/blinn_phong.vert/.frag
    │   └── ray_tracing/ray_tracing.vert/.frag
    ├── texture/
    │   ├── ImageLoader.h/.cpp     # 复用实验 2 的 zlib PNG 编解码
    │   └── Texture.h/.cpp         # sRGB 纹理上传、mipmap、各向异性过滤
    ├── ui/
    │   ├── UiLayer.h/.cpp         # Dear ImGui 上下文 / 主题 / 字体 / 后端
    │   └── ControlPanel.h/.cpp    # 三标签页控件面板与 UiCommands
    └── lib/
        ├── imgui/                 # Dear ImGui v1.92.9b 源码（core + GLFW/OpenGL3 后端）
        └── assimp/                # Assimp 6.0.4 include/ + lib/(libassimp + 依赖共享库)
```

### 模块解耦约定

* `model/` 只产出 CPU 数据 `ModelData`，不接触 OpenGL；`AssimpImporter` 与 `ModelProcessor` 可分开测试/替换。
* `scene/Scene` 只描述“场景里有什么”，不处理输入，也不直接绘制；`Renderer` 只读 Scene / Lighting / settings。
* `interaction/` 的相机类只做矩阵数学，不依赖 GLFW/OpenGL；GLFW 的整型事件码只出现在 `InteractionController.cpp`
  与 `main.cpp` 的回调转发处。
* `render/Renderer` 与 `raytrace/RayTraceScene` 通过 `Scene::revision()` 感知模型变化，不需要 Scene 回调渲染器。
* `ui/UiLayer` 只负责 ImGui 后端与输入捕获；`ui/ControlPanel` 只读取 `UiContext` 中的状态指针并返回 `UiCommands`
  （加载格式、重置视角、退出），由 `main.cpp` 统一执行，因此 UI 不直接操作窗口或渲染器。
* 所有 GL 资源在 `main()` 内的 `AppState` 作用域中构造/析构，保证在 `glfwDestroyWindow` 之前释放。

## 贴图与字体资源

* `assets/grid.png` 由 `tools/gen_textures.py` 用纯 Python 标准库生成（512×512，深蓝灰展台 + 主/次网格线与交点高亮），
  以 `GL_SRGB8_ALPHA8` 上传、`GL_REPEAT` 平铺 12 次（每 2m 一条主网格线）。重新生成：`python3 tools/gen_textures.py`。
* 中文字体 `assets/fonts/wqy-microhei.ttc`（文泉驿微米黑，TTC 第 0 个字面）随项目提供，许可证见同目录
  `LICENSE-wqy-microhei.txt`；`UiLayer` 加载完整中文范围，ImGui 1.92 按需动态生成字形图集。

## 调试与验证选项

```bash
# 渲染 4 帧后保存截图并退出（含 ImGui 面板）
./build/main --screenshot out.png --frames 4

# 指定启动模型格式、光照模型、视点浏览方式并隐藏面板
./build/main --model 3ds --lighting blinn --view orbit --no-ui --screenshot 3ds.png
./build/main --model stl --lighting ray --view walk --no-ui --screenshot stl.png

# 查看全部选项
./build/main --help
```

| 选项 | 含义 |
| --- | --- |
| `--model <obj|3ds|stl>` | 启动时通过 Assimp 加载对应格式（默认 `obj`） |
| `--lighting <blinn|ray>` | 启动时的光照着色器（默认 `ray`） |
| `--view <orbit|walk>` | 启动时的视点浏览方式（默认 `orbit`） |
| `--no-ui` / `--ui` | 启动时隐藏 / 显示 ImGui 面板（`F1` 可随时切换） |
| `--screenshot <out.png>` | 渲染 `--frames N` 帧（默认 3）后保存 PNG 并退出 |
| `--frames <N>` | 截图前渲染帧数（让 ImGui 字体图集与首帧状态稳定） |

`F12` 在交互运行时可随时保存 `screenshot_001.png`、`screenshot_002.png`……

## 说明与已知限制

* 光线追踪的反射为 **一次弹射**：反射命中模型时用该模型的基础色近似其着色（不再递归发射阴影/AO 射线），
  G-buffer 的材质参数（粗糙度、金属度、基础色）对所有物体生效；这是实时演示在性能与效果之间的取舍。
* 光线追踪采用逐像素随机采样，低采样数下软阴影与 AO 会有可见颗粒；提高阴影采样 / AO 采样或追踪分辨率可明显改善。
* 降分辨率光线追踪使用 `glBlitFramebuffer` 线性放大到窗口，窗口未开启默认帧缓冲 MSAA；如手动放得很大，
  光线追踪边缘会比 Blinn-Phong 的全分辨率结果略软。
* G-buffer 使用 `RGBA16F + RGBA16F + RGBA32F` 浮点颜色附件，需要 OpenGL 3.3 及支持浮点渲染目标的驱动
  （Mesa llvmpipe、Intel / NVIDIA / AMD 桌面驱动均满足）。
* 随项目分发的 Assimp 共享库仅适用于 x86-64 Linux；跨平台使用时替换 `src/lib/assimp/` 下的库文件即可。
