# 作业2：日地月系统

刘萍　22651147

使用 C++17、OpenGL 2.1、GLUT 和 GLSL 1.20 实现日地月系统。

- **光照**：太阳位于原点，作为唯一点光源；太阳表面自发光，地球和月球具有昼夜明暗变化。
- **图片纹理**：从文件加载太阳、地球、月球三张图片，按经纬 UV 映射到球面。
- **自编着色器**：`body.vert` 和 `body.frag` 完成坐标、法线变换与逐片元 Blinn-Phong 光照。
- **鼠标选择**：点击球体显示 SUN（太阳）、EARTH（地球）、MOON（月球），选中球体外显示圆环；空白处取消。使用射线求交，重叠时选择最近表面。
- 地球绕太阳公转并自转，月球绕地球公转；半径、距离和速度为演示比例。

默认相机观察日地月系统的移动中心，让完整公转过程中三个天体均保持在视野中。

## 编译运行

macOS 安装 Xcode Command Line Tools 后，在本目录执行：

```bash
clang++ -std=c++17 -O2 -Wall -Wextra -Wpedantic main.cpp -framework OpenGL -framework GLUT -o /tmp/homework2
/tmp/homework2
```

或使用 CMake。Windows/Linux 需要编译器、CMake、OpenGL 和 FreeGLUT 开发库：

```bash
cmake -S . -B build
cmake --build build --config Release
```

运行 `build/homework2`，Visual Studio 构建运行 `build/Release/homework2.exe`。Windows 需确保 FreeGLUT DLL 位于程序旁或 PATH 中。CMake 构建会复制着色器与图片到程序目录；移动程序时保留 `body.vert`、`body.frag` 和 `textures/`。也可用 `--assets 路径` 指定资源目录。

## 操作

| 操作 | 功能 |
| --- | --- |
| 左键点击球体 / 空白处 | 选中并显示天体名称 / 取消 |
| 右键拖动 | 旋转观察视角 |
| 滚轮，或 + / - | 拉近 / 拉远；系统 GLUT 不响应滚轮时使用按键 |
| Space | 暂停 / 继续公转、自转 |
| L / T | 开关太阳光照 / 图片纹理 |
| O | 显示 / 隐藏轨道 |
| R / Esc | 恢复默认状态 / 退出 |

左上角按钮也可切换光照、纹理、播放状态和复位。关光照时以无光照底色显示球面，便于对照；太阳自发光不受此开关影响。场景未实现日食、月食遮挡，太阳外晕为透明混合效果。

