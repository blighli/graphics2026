# 实验三 · 凌霄号轨道空间站

浙江大学软件学院《计算机动画与人机交互》　沈鑫顺　22651165

用 OpenGL 展示一座带有分段式太阳能翼和双关节机械臂的空间站。按 `P` 观察折叠过程，按 `M` 启动机械臂，按 `X` 查看各舱段的连接方式。模型结构、光照对照和交互测试见[实验报告](实验报告.pdf)。

## 构建与运行

需要 C99 编译器、CMake 3.16 或以上、GLFW 3.3 或以上及支持 OpenGL 2.1 兼容功能和 GLSL 1.20 的显卡驱动。在本目录中执行以下命令。

### Windows · MSYS2 UCRT64

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-glfw
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/station.exe
```

### Ubuntu

```sh
sudo apt install build-essential cmake libglfw3-dev libgl1-mesa-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/station
```

GLFW 安装在自定义路径时可在配置命令后添加 `-DCMAKE_PREFIX_PATH=安装前缀`。CMake 会把 `assets` 和 `shaders` 复制到程序旁边，移动程序时请带上这两个目录。模型已随源码提交，可直接构建运行。

## 操作与复现

| 按键或鼠标 | 作用 |
| --- | --- |
| 左键拖动、右键拖动、滚轮 | 环绕观察时旋转、平移、缩放 |
| Tab | 在环绕与自由漫游之间切换，保留相机位置和朝向 |
| WASD、Q / E、左 Shift | 漫游时前后左右移动、下降 / 上升、加速 |
| 漫游时左键拖动、滚轮 | 环顾、前后移动 |
| F | 转到飞船对接近景，进入环绕模式 |
| 1 / 2 / 3 | 分别切换主光、补光、轮廓光，顶部青色表示开启 |
| P | 折叠或展开太阳能翼，可在运动途中反向 |
| M | 开始或暂停机械臂的周期运动 |
| X | 分解或组合实验舱、服务舱与飞船 |
| R / Esc | 恢复初始全景与全部光源 / 退出程序 |

按 `R`、`F`，每次只关闭一盏灯，观察飞船锥面和核心舱边沿，再按相同数字键恢复光照。按 `Tab` 和 `W` 靠近对接环，再按 `Tab` 切回环绕模式。自由漫游允许穿过模型表面，便于查看组装位置。

## 程序与资源

- `tools/build_station.py` 通过标准库生成 `assets/station.obj` 和 `assets/station.mtl`。需要重新建模时运行 `python tools/build_station.py`，再执行构建。模型共 15 个运动分组、12 种材质、14,752 个位置顶点，三角化后为 28,356 个三角形。
- `model.c` 加载配套的 OBJ 和 MTL 文件，读取位置、对象分组、材质切换和面索引，支持正负索引。加载器按凸多边形拆分三角形，使用几何面法线。各部件以 OBJ 的对象名绑定动画。
- `main.c` 负责两种相机、分段铰链、机械臂层次变换和舱段平移。翼板的栅线在模型局部坐标中计算。`shaders/station.vert` 和 `shaders/station.frag` 在观察空间完成三路平行光的 Blinn–Phong 着色。地球和星空作为远景绘制。
- `resources.c` 和 `resources.h` 沿用实验二的 OpenGL 入口加载、程序目录定位、着色器编译和 BMP 读取逻辑。`ui.bmp` 为本程序的中文操作文字图集。
- 地球背景来自 [Solar System Scope](https://www.solarsystemscope.com/textures/) 的 `2k_earth_daymap.jpg` 与 `2k_earth_clouds.jpg`，按 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 使用。将云层灰度作为混合权重叠加到地表图，缩放至 1536 × 768 后转为 `earth.bmp`。

实测平台为 Windows x64、Zig 0.15.2（Clang 20.1.2）、CMake 4.2.0、GLFW 3.4 和 AMD Radeon Graphics。使用 Codex 辅助设计模型、编写程序、执行测试和整理报告。
