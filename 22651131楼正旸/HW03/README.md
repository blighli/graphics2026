# 实验三 · 星穹天文台

这是一个用 C++17、GLFW 和 OpenGL 实现的 OBJ 模型浏览器。默认场景由双穹顶天文台、折射望远镜、浑仪、入口台阶、廊灯和雪松组成。可以环绕建筑观察，也可以从正门进入观测厅。

## 编译与运行

已在 Apple M5、macOS 26.6.2、Apple Clang 21、CMake 4.5.1、GLFW 3.5.1 上验证。需要 C++17 编译器、CMake 3.16 以上和 GLFW 3.3 以上。在 macOS 上安装 Xcode Command Line Tools 后，可用 `brew install cmake glfw` 补齐依赖。

在 `HW03` 目录执行

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/Summit
```

默认直接读取 `assets/summit.obj` 和同目录内的 `summit.mtl`，无需联网或运行建模脚本。程序依赖源码目录下的模型和着色器，移动工程后需重新配置并构建。

macOS 申请 OpenGL 4.1 Core 上下文，以 CoreText 绘制中文提示。其他平台的构建分支使用 OpenGL 3.3 Core，Windows 另需 GLEW。非 macOS 版本使用窗口标题和键盘操作，未在对应系统实测。

## 演示顺序

1. 在全景中左键拖动旋转，右键拖动平移，用滚轮拉近穹顶。按 `V` 查看三角网格，再按一次恢复。
2. 按 `R` 复位，依次按 `3`、`2`，保留主光和环境光。按 `J` 开关主光阴影，比较穹顶下方、台阶和雪地。按 `R` 恢复。
3. 按 `X` 到达楼梯前，按住 `W` 沿视线进入大门。按 `C` 观察浑仪，按 `3` 比较暖灯关闭和开启的效果。按 `B` 查看望远镜，按 `Z` 返回全景。
4. 将 `tests/pyramid.obj` 拖入窗口检查外部模型加载，或执行 `./build/Summit tests/pyramid.obj`。按 `O` 重新载入天文台。

| 操作 | 功能 |
| --- | --- |
| `Tab` | 在环绕和自由漫游之间切换，保留当前视线 |
| 左键拖动 | 环绕模式绕目标旋转，漫游模式原地转向 |
| 右键拖动或左 Shift + 左键拖动 | 在相机平面平移 |
| 滚轮 | 环绕时调整距离，漫游时沿视线前后移动 |
| `W/S`、`A/D`、`Q/E` | 漫游时前后、左右、下降和上升，按住左 Shift 加速 |
| `1`、`2`、`3` | 分别开关主光、轮廓光、暖色点光源组及对应的自发光 |
| `J`、`V`、`H` | 主光阴影、线框、中文提示层（macOS） |
| `Z`、`X`、`C`、`B` | 全景、入口、厅内和镜筒。后三个机位只用于天文台 |
| `R`、`O`、`Esc` | 重置当前视图和灯光、重新载入天文台、退出 |

漫游采用自由飞行，不做碰撞检测。穿过墙体后可用 `Z` 找回模型。拖入文件时读取首个路径，遇到索引越界等错误时保留原场景，详细信息输出到终端。

## 模型、光照与自检

- [src/model.cpp](src/model.cpp) 读取 Wavefront OBJ 的顶点、法线、正负索引和凸多边形。支持 `v`、`v/vt`、`v//vn`、`v/vt/vn` 面引用，材质读取 `Kd`、`Ks`、`Ke`、`Ns`。使用材质色，不采样图片贴图。凹多边形需事先三角化。
- [src/camera.hpp](src/camera.hpp) 实现透视投影、环绕和漫游。外部模型根据包围盒中心和包围球半径自动取景。
- [src/render.cpp](src/render.cpp) 和 [shaders/model.frag](shaders/model.frag) 实现两盏方向光、七盏点光源和 Blinn-Phong 光照。主光使用 2048 × 2048 深度图和 3 × 3 PCF。天空和远山由着色器生成。
- [tools/build_model.py](tools/build_model.py) 是本项目的建模脚本。使用 Python 3 标准库生成天文台，固定随机种子。运行 `python3 tools/build_model.py` 将重写两份同名模型资源。
- 执行 `(cd build && ctest --output-on-failure)` 在隐藏窗口检查场景、相机、灯光及外部四棱锥。需要可创建 OpenGL 上下文的桌面会话。完整过程和实测截图见 [实验报告](实验报告.pdf)。
