# 星际对接 · 凌霄号空间站交会对接模拟器

浙江大学软件学院《计算机动画与人机交互》期末大作业　沈鑫顺　22651165

驾驶飞船从 32 米外接近空间站。对准前向端口，减速并消除侧向漂移，等四组锁爪完成捕获。按 **G** 即可观看全程自动对接，约 20 秒完成。按 **C** 可观察对接环和船头间隙，按 **R** 复位后可手动尝试。原理与测试见[期末大作业报告](期末大作业报告.pdf)。

![外部跟拍、对接口相机与侧向观察三个视角下的自动对接过程，约两倍速](演示.gif)

## 手动驾驶

1. 按 **H** 查看帮助。右侧青色圆圈表示相对轴线的偏移，橙色十字表示姿态偏差。用 **A / D** 左右移动、**E / Q** 升降，使圆圈回到中心。松开按键后留出减速距离。
2. 用 **← / →** 调整偏航，**↑ / ↓** 调整俯仰，使橙色十字回到中心。初始偏航为 +6°、俯仰为 −4°，可以先按左键和上键修正。
3. 按 **W** 增加目标接近速度，**S** 减速或后退，松开后维持目标速度。观察仪表上的实际接近速度。距离约 5 米时按住**空格**制动，等飞船停稳后松开。
4. 按 **F** 以 0.20 米/秒低速接近，观察四项读数。接触时若全部为绿色，锁爪将在约 1.6 秒内闭合。若碰撞或偏离通道，根据屏幕反馈按 **R** 重试。

| 操作 | 功能 |
| --- | --- |
| G | 自动引导 / 手动接管。输入平移、调速、姿态或制动指令也会接管 |
| C | 外部跟拍、对接口相机、侧向观察循环切换 |
| 左键拖动、滚轮 | 外部跟拍模式下环绕观察、调整距离 |
| P / H | 暂停与继续 / 打开与关闭帮助。查看帮助时飞行暂停 |
| R / Esc | 重新训练 / 退出 |

## 判定与实现

接触条件为接近速度 ≤ 0.30 米/秒、轴线偏移 ≤ 0.35 米、姿态偏差 ≤ 3°、侧移速度 ≤ 0.18 米/秒。飞船触及端口平面时，偏移超过 3 米判为错过端口，其余超限情况判为碰撞。飞行中偏移超过 10 米或退至 48 米以外也会结束训练。仪表保留接触或越界时的读数。规则采用端口局部坐标和简化的接触平面，用于三维交互演示。

- `flight.c` 以 1/120 秒为步长计算速度、位置和姿态，自动引导与手动输入使用相同的运动模型及判定条件。
- `main.c` 处理三种相机、飞船姿态、推进器尾焰与捕获动作。`hud.c` 使用 `labels.h` 中的字图位置绘制实时仪表、引导盘和操作提示。
- `model.c`、`resources.c` 及着色器沿用实验三的 OBJ/MTL 加载、OpenGL 初始化和多光源着色逻辑。以实验三的凌霄号为基础重新设计对接装置和来访飞船，模型共 20 个对象、16,120 个顶点、30,744 个三角形。

## 构建与运行

使用 C99、CMake 3.16 或以上、GLFW 3.3 或以上，以及支持 OpenGL 2.1 兼容功能和 GLSL 1.20 的显卡驱动。从本目录执行以下命令。

### Windows · MSYS2 UCRT64

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-glfw
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/docking.exe
```

### Ubuntu

```sh
sudo apt install build-essential cmake libglfw3-dev libgl1-mesa-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/docking
```

使用自定义 GLFW 安装路径时，在配置命令后添加 `-DCMAKE_PREFIX_PATH=安装前缀`。CMake 自动复制资源，移动可执行程序时请保留同级的 `assets` 与 `shaders` 目录。实测环境为 Windows x64、AMD Radeon Graphics、Zig 0.15.2（Clang 20.1.2）、CMake 4.2.0 和 GLFW 3.4。

## 资源与制作说明

`assets/earth.bmp` 沿用实验三的地球远景，由 [Solar System Scope](https://www.solarsystemscope.com/textures/) 的 `2k_earth_daymap.jpg` 与 `2k_earth_clouds.jpg` 合成、缩放和转码，按 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 使用。`instruments.bmp` 是程序仪表的文字图集。演示动图和报告截图由程序实际渲染。使用 Codex 辅助设计、编程、测试和报告整理。
