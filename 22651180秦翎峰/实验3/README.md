# 实验三 · 复杂三维模型显示

22651180 秦翎峰 ｜ 三维动画与交互技术 ｜ LUMI 62 双镜头相机

C++17、OpenGL 3.3 Core 和 GLSL 330。GLFW 管理窗口与输入，GLEW 加载函数，GLM 负责矩阵运算。示例模型为自行编写脚本生成的 OBJ，包含 36,204 个三角形和 8 种材质。运行无需 Python。

## 编译运行

在本 README 所在目录执行。需要 CMake 3.16 或以上、支持 OpenGL 3.3 的图形环境。

### Ubuntu / WSLg

```bash
sudo apt install build-essential cmake libgl-dev libglfw3-dev libglew-dev libglm-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/lumi
```

### Windows / Visual Studio 2022

在已配置 VCPKG_ROOT 的开发者 PowerShell 中执行，需安装 C++ 桌面开发组件。

```powershell
& "$env:VCPKG_ROOT/vcpkg.exe" install glfw3:x64-windows glew:x64-windows glm:x64-windows
cmake -S . -B build-win -A x64 "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build-win --config Release
./build-win/Release/lumi.exe
```

构建后 models 和 shaders 会复制到可执行文件旁。可从源码目录或程序所在目录运行。若仅改动资源，从源码目录启动即可读取更新。

## 操作

| 操作 | 环绕模式（默认） | 漫游模式 |
| --- | --- | --- |
| 左键拖动 | 绕目标旋转 | 原地转头 |
| 右键拖动 | 平移观察中心 | — |
| 滚轮 | 改变相机距离 | 改变视场角 |
| W / S、A / D | — | 沿视线前后、向左右移动 |
| Q / E、左 Shift | — | 下降 / 上升、按住加速 |

Tab 在两种模式间切换，1、2、3 分别控制暖色主光、冷色补光、后方轮廓光。F 切换线框，R 恢复默认视角与灯光，Esc 退出。窗口标题显示模式、已开启的灯和三角形数量。

建议按 R 后依次按 2、3，比较右侧拨轮和顶部边框的亮度。再次按 R，右键平移并用左键旋转查看侧面。按 Tab 后按住 W 靠近镜头，左键拖动观察刻度和按钮。漫游没有碰撞检测，若穿入机身可按 R 复位。

## 模型与复现

- `./build/lumi your.obj` 可加载其他 OBJ。支持 v、vn、f、mtllib、usemtl、正负索引和常用斜线写法。仅对凸多边形使用扇形三角化，凹面请先三角化。支持 Kd、Ks（取首分量）和 Ns，忽略 UV 与贴图，缺少法线时使用面法线。材质库请使用无空格文件名。
- `python3 models/build_camera.py` 可重新生成相机模型和材质。glass 和 leather 为本例保留的材质名，分别启用针对镜片位置设计的镀膜效果和程序化颗粒。镀膜是视觉近似，未计算透射与真实反射。
- `./build/lumi --capture` 在隐藏窗口中重现三灯、单灯、环绕、漫游、线框五种状态，将 frame0.ppm 至 frame4.ppm 写入当前工作目录。需可用图形显示服务。报告使用前四帧。
- `main.cpp` 管理输入、视图矩阵和渲染循环，`obj.hpp` 解析模型，`shaders/model.*` 负责逐片元光照，`shaders/studio.*` 绘制背景。
