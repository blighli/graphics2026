# 复杂三维模型显示系统（Modern OpenGL 3.3 Core + Assimp）

本系统基于 **C++17**、**OpenGL 3.3 Core Profile**、**Assimp** 与 **Dear ImGui** 构建，完整支持 **OBJ / 3DS / STL** 三种三维模型格式加载、**多光源可编程着色器（Blinn-Phong / Phong）实时渲染**，以及**以模型为中心（旋转 / 平移 / 缩放）**与**以视点为中心（自由场景漫游）**双视点交互浏览模式。

---

## 效果演示

![ModelViewer 主界面，左侧为模型与光照控制面板，右侧为航海座钟](images/viewer.png)

以下四张图截自 ModelViewer 的实时渲染画面。按 `H` 隐藏控制面板，即可查看模型细节。

| 航海座钟 · OBJ | 海岛灯塔 · 3DS |
| :---: | :---: |
| ![航海座钟的罗马数字表盘和金属镶边](images/meridian.png) | ![海岛灯塔的分层塔身、环形护栏与灯室](images/northlight.png) |
| **绽放雕塑 · Binary STL** | **离心叶轮 · ASCII STL** |
| ![多光源下层叠花瓣的曲面高光](images/bloom.png) | ![俯视角度下的弧形叶片与轮毂倒角](images/vortex.png) |

---

## 1. 核心功能特性

### 1.1 全格式三维模型加载（Assimp）
- **支持格式**：同时完整支持 **OBJ**（含 `.mtl` 材质与外部/内嵌贴图）、**3DS**（支持层级节点变换与多材质）以及 **STL**（同时支持 **Binary 二进制** 与 **ASCII 文本** 编码）。
- **智能网格处理**：
  - 自动三角化（`aiProcess_Triangulate`）、翻转 UV 适配 OpenGL（`aiProcess_FlipUVs`）、合并重复顶点（`aiProcess_JoinIdenticalVertices`）并计算切线空间（`aiProcess_CalcTangentSpace`）。
  - 针对缺少顶点法线或仅含平面法线的 **STL** 模型，自动移除粗糙面法线、焊接共享顶点并按 60° 折痕角阈值生成高质量平滑法线（曲面柔滑、机械硬边锐利）。
  - 递归遍历 `aiScene->mRootNode`，完整累积节点变换矩阵 `node->mTransformation`。
- **自动包围盒（AABB）居中与归一化**：无论原始模型尺度多大，均自动归一化至统一可视尺寸（最大边长 `2.6` 单位），水平居中且底部贴齐地面 `y = 0`，同时在 HUD 中展示原始包围盒、顶点数、三角面数、材质/纹理数与加载耗时。
- **材质与纹理兜底**：支持漫反射贴图（sRGB 线性化）、高光贴图、法线贴图及 Assimp 内嵌纹理（`*0`, `*1`）；无贴图/无 UV 模型（如 STL）自动平滑回退至雕塑级中性材质，不会出现全黑或闪退。
- **多种导入方式**：
  - 命令行启动：`./build/ModelViewer path/to/model.obj`
  - 窗口文件拖放：直接将本地 `.obj` / `.3ds` / `.stl` 文件拖入窗口即时切换
  - 控制面板：下拉切换内置模型或输入自定义路径加载

### 1.2 多光源着色器渲染（GLSL 330 Core）
- 全程使用现代可编程管线（VAO / VBO / EBO + GLSL 330 Core），零固定管线调用。
- 顶点着色器使用法线矩阵将模型表面的法线转换到世界空间，并将其归一化。
- 片段着色器在世界空间线性光照下实现完整 **Blinn-Phong** 与 **经典 Phong**（可实时切换对比）多光源累加：
  - **1 盏方向光（Directional Light）**：全局主光，可调开关、颜色、强度与方向；
  - **4 盏点光源（Point Lights）** 默认开启暖金主光、冷蓝轮廓光和暖橙补光，可另行开启翠绿点缀光。光照强度随距离增加而衰减。按 `L` 键可让光源绕模型公转，按 `M` 键可显示或隐藏光源位置指示球。
  - **1 盏聚光灯（Spot Light）**：带内外锥角平滑衰减，支持「绑定相机（手电筒模式）」与「固定场景舞台聚光灯」自由切换（`F` 键开关）；
  - 内置 **Studio Default / Vivid RGB / Gallery White** 一键灯光预设，以及 **ACES Filmic 色调映射 + Gamma 校正**。
- **多渲染模式**：实体光照（`1`）、线框模式（`2`）、实体+线框叠加（`3`，`glPolygonOffset` 防深度冲突）、世界空间法线调试视图（`4`）。

### 1.3 双视点浏览方式（无跳变一键切换）
- **模式 A：以模型为中心（Model-Centric / Orbit）**
  - **旋转**：鼠标左键拖拽围绕锚点平滑轨道旋转（俯仰角钳制在 `[-89°, +89°]` 防止万向节翻转）；
  - **平移**：鼠标右键拖拽、中键拖拽，或 **`Shift + 左键拖拽`**（针对 macOS 触控板优化），平移灵敏度与视距自适应匹配；
  - **缩放**：鼠标滚轮 / 触控板双指滚动按当前距离指数式平滑缩放，带近远距安全夹紧；
  - 另在面板中提供对象空间平移/旋转/缩放与自转动画控制，便于观察模型相对固定光源转动的效果。
- **模式 B：以视点为中心（Viewpoint-Centric / First-Person Fly）**
  - **原地环顾**：鼠标左/右键拖拽（或按 `C` 键锁定鼠标指针）围绕当前视点转动偏航角（Yaw）与俯仰角（Pitch）；
  - **六自由度漫游**：`W / A / S / D`（或方向键）沿视线前后左右移动，`E / Space` 上升、`Q / Left Ctrl` 下降，`Shift` 按住 `2.5x` 加速，滚轮调节飞行速度或 FOV；
  - 搭配渐变地面参考网格与 RGB 世界坐标轴，空间位移与深度感清晰直观。
- **无缝切换与输入隔离**：按 `Tab` 键或在 HUD 中点击按钮即可在双模式间切换，严格保持相机世界坐标与视线方向连续（零画面跳变）；所有键鼠输入均检查 `ImGui::GetIO().WantCaptureMouse / WantCaptureKeyboard`，不与 UI 操作冲突。

---

## 2. 内置演示模型资产（`models/`）

| 文件名 | 格式 | 特征与演示重点 |
| :--- | :--- | :--- |
| `models/meridian.obj` | **OBJ + MTL + PNG** | 默认航海座钟，71,628 三角面、6 种材质。罗马数字表盘与八角罗盘纹使用两张 1024×1024 漫反射和高光贴图。 |
| `models/silk_bloom.stl` | **Binary STL** | 绽放雕塑，62,104 三角面。三层共 24 枚扭转花瓣展示平滑法线与冷暖轮廓光。 |
| `models/northlight.3ds` | **Autodesk 3DS** | 海岛灯塔，63,160 三角面、22 个子网格、28 个节点、9 种材质。可用 `assimp info models/northlight.3ds -ptv` 核对应用层级变换后的包围盒。 |
| `models/vortex_ascii.stl` | **ASCII STL** | 离心叶轮，11,460 三角面。15 枚渐薄叶片展示倒角与折痕。 |

在项目根目录使用 Blender 5.3.1 运行 `blender --background --python scripts/build_models_blender.py` 可重新生成全部模型与贴图。脚本会重置 Blender 当前场景，请在独立后台进程中运行。

---

## 3. 快速编译与运行

### 3.1 macOS（推荐一键启动）

1. **安装系统依赖**（通过 Homebrew安装预编译包构建）：
   ```bash
   brew install cmake glfw assimp
   ```
   > 工程已在 `third_party/` 中内置 **GLAD (OpenGL 3.3 Core)**、**GLM**、**Dear ImGui** 与 **stb_image**，无需额外配置；若本机未安装 `glfw` 或 `assimp`，CMake 也会自动通过 `FetchContent` 拉取源码构建。

2. **一键编译并运行**：
   ```bash
   ./build_and_run_mac.sh
   ```
   - 仅编译不启动：`./build_and_run_mac.sh --build-only`
   - 启动时指定模型：`./build_and_run_mac.sh models/northlight.3ds`

3. **手动 CMake 构建**：
   ```bash
   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build --parallel
   ./build/ModelViewer
   ```

### 3.2 Windows（MSVC / Visual Studio 或 MinGW）

```powershell
# 如已安装 vcpkg，可附加 -DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake
# 否则 CMake 会自动通过 FetchContent 拉取 GLFW 与 Assimp
cmake -S . -B build
cmake --build build --config Release --parallel
.\build\Release\ModelViewer.exe
```

> CMake 构建后会自动通过 `POST_BUILD` 将 `shaders/` 和 `models/` 复制到可执行文件输出目录，且程序内置跨平台可执行文件路径解析，从源码根目录或 `build/` 目录启动均可准确找到全部资源。

---

## 4. 快捷键与操作指南

| 操作 / 快捷键 | 适用模式 | 功能说明 |
| :--- | :--- | :--- |
| `Tab` | 全局 | 一键无缝切换 **Model Orbit（以模型为中心）** ⇄ **Viewpoint Fly（以视点为中心漫游）** |
| `R` | 全局 | 重置相机视角与模型变换到默认居中全景 |
| `1` / `2` / `3` / `4` | 全局 | 切换渲染模式：实体光照 / 线框 / 实体+线框叠加 / 法线调试视图 |
| `L` | 全局 | 开关点光源绕模型公转动画（默认静止固定在不同方位） |
| `F` | 全局 | 开关聚光灯（默认随相机手电筒模式，可在面板切为固定舞台聚光灯） |
| `G` | 全局 | 显示 / 隐藏地面参考网格与世界坐标轴（默认显示） |
| `M` | 全局 | 显示 / 隐藏 3D 光源位置指示球（默认隐藏） |
| `H` | 全局 | 显示 / 隐藏左侧 Dear ImGui 控制面板 |
| `鼠标左键拖拽` | 模型中心模式 | 绕模型中心旋转 |
| `右键/中键` 或 `Shift+左键拖拽` | 模型中心模式 | 平移观察锚点（完美兼容 macOS 触控板） |
| `鼠标滚轮 / 双指滚动` | 模型中心模式 | 指数式平滑缩放观察距离 |
| `鼠标拖拽` 或 `C` 键锁定指针 | 视点漫游模式 | 以当前视点为中心原地环顾四周（Yaw / Pitch） |
| `W / A / S / D`、`Q / E`、`Shift` | 视点漫游模式 | 视线前后左右平移、垂直升降、`Shift` 2.5 倍加速 |
| `拖拽文件进窗口` | 全局 | 运行期即时加载本地 `.obj` / `.3ds` / `.stl` 模型 |
| `ESC` | 全局 | 解除鼠标锁定（若已锁定）或退出程序 |

---

## 5. 目录结构

```text
hw3/
├── CMakeLists.txt                # 跨平台 CMake 构建脚本（含自动资源复制）
├── build_and_run_mac.sh          # macOS 一键编译与启动脚本
├── README.md                     # 项目说明文档
├── hw3_llm_guide.md              # 课程作业任务规范文档
├── scripts/
│   └── build_models_blender.py        # 演示模型与程序化纹理生成脚本
├── models/                       # 内置演示三维模型（OBJ + MTL + PNG / Binary STL / 3DS / ASCII STL）
│   ├── meridian.obj
│   ├── meridian.mtl
│   ├── silk_bloom.stl
│   ├── northlight.3ds
│   ├── vortex_ascii.stl
│   └── textures/
├── shaders/                      # GLSL 330 Core 着色器
│   ├── model.vert / model.frag
│   ├── light_marker.vert / light_marker.frag
│   └── grid.vert / grid.frag
├── src/                          # C++17 核心源码
│   ├── main.cpp                  # 窗口、输入隔离、文件拖放、渲染主循环与 ImGui HUD
│   ├── ResourcePath.h            # 跨平台可执行文件路径与内置模型发现工具
│   ├── Shader.h                  # 着色器加载、错误日志与 Uniform 缓存封装
│   ├── Texture.h                 # stb_image 纹理加载、去重缓存与内嵌纹理支持
│   ├── Mesh.h                    # 网格 GPU 缓冲（VAO/VBO/EBO）与材质绑定
│   ├── Model.h                   # Assimp 模型解析、节点变换遍历与 AABB 归一化
│   ├── Camera.h                  # 双视点相机控制器与无跳变模式切换
│   ├── Light.h                   # 方向光 + 4 点光源 + 聚光灯管理与 3D 指示球
│   └── SceneGrid.h               # 渐变地面参考网格与 XYZ 世界坐标轴
└── third_party/                  # 内置轻量依赖（glad / glm / imgui / stb）
```

---

## 6. 自动化渲染自测命令

程序内置了可选的无交互验证参数 `--capture-demo <输出目录>`，可自动依次加载全部内置格式（OBJ / Binary STL / 3DS / ASCII STL）、切换渲染与多光源模式、校验无缝 `Tab` 模式切换零漂移及非法路径容错，并导出帧缓冲截图以供快速回归检查：

```bash
./build/ModelViewer --capture-demo ./verify_output
```
