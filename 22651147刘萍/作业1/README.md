# 作业1：三维动画基础编程

刘萍　22651147

使用 C++17、OpenGL 和 GLUT 绘制彩色立方体与三维苹果。立方体的六个面分别着色；苹果由参数曲面、弯曲果柄和叶片组成。支持自动旋转、鼠标轨迹球旋转、缩放和线框显示。

## 编译运行

macOS 安装 Xcode Command Line Tools 后，在本目录执行，无需额外下载图形库：

```bash
clang++ -std=c++17 -O2 -Wall -Wextra -Wpedantic main.cpp -framework OpenGL -framework GLUT -o /tmp/homework1
/tmp/homework1
```

也可使用 CMake。Windows/Linux 需先安装编译器、CMake、OpenGL 和 FreeGLUT 开发库；macOS 使用系统 OpenGL/GLUT：

```bash
cmake -S . -B build
cmake --build build --config Release
```

运行 `build/homework1`，Windows 的 Visual Studio 构建运行 `build/Release/homework1.exe`，并确保 FreeGLUT DLL 位于程序旁或 PATH 中。

## 操作

| 操作 | 功能 |
| --- | --- |
| 1 / 2，或点击左上角按钮 | 切换彩色立方体 / 苹果 |
| 鼠标左键拖动 | 绕轨迹球旋转，拖动时暂停自动旋转 |
| Space | 开启或暂停自动旋转 |
| 滚轮，或 + / - | 放大、缩小；系统 GLUT 不响应滚轮时使用按键 |
| F | 切换实体与三角线框 |
| R | 恢复当前模型的默认视角、缩放和动画 |
| Esc | 退出 |

## 实现

立方体由 12 个三角形构成，每个面使用独立法线与颜色。苹果通过经纬参数构造，调整肩部宽度、顶部凹陷和底部形状，用有限差分求曲面法线；果柄为弯曲的渐细圆柱，叶片为带中央隆起的双面曲面。模型在程序启动时生成，不依赖外部模型或图片。

使用透视投影、深度测试与固定管线光照表现三维结构。鼠标坐标投影到虚拟球面，以四元数组合旋转，避免欧拉角旋转的万向锁；动画按实际秒时间差推进，窗口调整时更新投影宽高比。

