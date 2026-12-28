# 实验三 · 复古木箱黄铜号角留声机三维显示与交互

夏文翰 · 22651156

## 概述

本项目使用 **C++17 + OpenGL 3.3 Core + GLSL 330 + GLFW 3.3+** 实现复杂三维模型查看器，除系统 OpenGL 与 GLFW 外，仅随工程内置单个公有领域/MIT 图像解码头文件 `third_party/stb/stb_image.h`，不依赖 Assimp、GLM、GLEW、GLAD 或 ImGui。

默认示例模型为程序化脚本原创生成的**复古木箱黄铜号角留声机**（`assets/gramophone.obj`、`assets/gramophone.mtl` 及 `assets/textures/` 下 12 张写实 PBR 贴图），共 **29,140 个位置顶点**、**50,270 个三角形**、**11 种材质**，运行时无需 Python。

## 编译与运行

### 本机实测环境（Windows MSYS2 UCRT64）

Windows x64、MSYS2 UCRT64（GCC 16.2.0、GLFW 3.5.1、CMake 4.5.2、Ninja 1.13.2）：

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/gramophone.exe
```

### 通用构建（Windows / Linux / macOS）

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

构建后 CMake 会自动把 `assets/` 与 `shaders/` 复制到可执行文件旁；程序也支持从当前目录、可执行文件目录或父目录查找资源。运行自动化校验：

```sh
ctest --test-dir build --output-on-failure
```

### 导入外部模型与校验模式

- 启动加载外部模型：`./build/gramophone.exe path/to/your_model.obj` 或 `.stl`（也可在窗口运行时直接将 `.obj` / `.stl` 文件拖入窗口）。
- 无窗口渲染自检：`./build/gramophone.exe --check [model_path]`。
- 固定机位无损截图：`./build/gramophone.exe --capture build/captures`（输出 1600×1000 二进制 `.ppm` 帧，供报告同机位对照与像素校验）。

## 交互操作

| 操作 | 环绕模式（默认） | 漫游模式 |
| --- | --- | --- |
| 左键拖动 | 绕观察目标旋转 | 原地转动视线 |
| 右键拖动 / `Shift` + 左键拖动 | 沿观察平面平移目标 | — |
| 滚轮 | 缩放观察距离 | 调节视场角 FOV（18°～80°） |
| `W` / `S`、`A` / `D`、`Q` / `E` | — | 前后、左右、升降移动 |
| 左 `Shift` | — | 漫游移动加速 |
| `Tab` | 在环绕与漫游之间无缝切换（保持相机位置与朝向） | 同左 |
| `1` / `2` / `3` | 分别开关暖白主光 / 冷蓝补光 / 暖金轮廓光 | 同左 |
| `4` 或 `H` | 开关主光 2048×2048 PCF 软阴影 | 同左 |
| `F` | 开关实体表面线框叠加 | 同左 |
| `Space` | 启停转盘与黑胶唱片匀速旋转（仅内置留声机模型生效） | 同左 |
| `R` / `Esc` | 恢复初始视角与全部灯光状态 / 退出程序 | 同左 |
| 拖入 `.obj` / `.stl` | 运行时切换外部模型并自动居中归一化；异常文件自动回退 | 同左 |

## 模型与贴图复现

- 重新生成模型与全部 12 张贴图（需 Python 3、`numpy`、`Pillow`，固定随机种子 `2026`）：
  ```sh
  python tools/build_gramophone.py
  python tests/verify_assets.py
  ```
- 解析器支持 `OBJ/MTL`（`v`/`vt`/`vn`/`f` 四种写法、正负索引、凸多边形扇形三角化、缺法线自动补算、切线计算、标准 `Kd`/`Ks`/`Ke`/`Ns`/`map_Kd`/`map_Bump` 及 PBR `Pm`/`Pr`/`map_Pr`/`map_Pm`）与 `STL`（优先按文件长度识别二进制 STL，其次解析 ASCII STL）。
- **已知局限**：OBJ 解析器对多边形采用扇形三角化（凹多边形请先三角化）；着色器中的影棚柔光箱金属环境反射为解析近似而非真实光线追踪；漫游模式未做几何碰撞检测，若穿入模型内部可按 `R` 复位。

## 代码结构

- `src/gl_api.[hc]pp`：通过 `glfwGetProcAddress` 动态加载 OpenGL 3.3 Core 函数。
- `src/math3d.hpp`：三维向量、列主序 4×4/3×3 矩阵、透视/正交/观察与法线矩阵运算。
- `src/camera.hpp`：环绕（Orbit）与自由漫游（Roam）双模式摄像机与无缝切换。
- `src/path_util.hpp`：跨平台 UTF-8/Windows 宽字符路径转换，兼容中文路径与拖放文件。
- `src/model.[hc]pp`：OBJ/MTL 与二进制/ASCII STL 解析器、切线正交化、包围盒归一化与按材质/对象分批。
- `src/renderer.[hc]pp`：着色器与贴图管理、2048×2048 阴影通道、GGX PBR 主通道、展台、线框叠加与 `.ppm` 截图。
- `src/main.cpp`：GLFW 窗口、键鼠与拖放回调、`--check` 自检及 `--capture` 对照截图。
- `shaders/`：`depth`、`backdrop`、`stage`、`model` 四组 GLSL 330 着色器。
- `third_party/stb/`：`stb_image.h`（v2.34，Sean Barrett，MIT / Public Domain，见目录内 `LICENSE.txt`）。
