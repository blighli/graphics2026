# 实验 3 · 复杂三维模型显示

刘锦垚　22651124　|　计算机动画与人机交互

用 C++17、GLFW 和 OpenGL 3.3 Core 展示“青岚号”蒸汽机车。运行时从本地加载 OBJ 和 MTL，用自定义 GLSL 着色器计算四盏灯的光照。建模过程、运行画面与测试结果见 [实验报告](实验报告.pdf)。

## 在 Windows 上运行

需要支持 OpenGL 3.3 Core 的显卡驱动。用 MSYS2 UCRT64 开发时，安装 `mingw-w64-ucrt-x86_64-gcc` 和 `mingw-w64-ucrt-x86_64-glfw`。在本目录打开 PowerShell，执行以下两行。

```powershell
.\build_win.cmd
.\build-win\qinglan.exe
```

脚本优先查找 `C:\msys64\ucrt64\bin`，也支持已加入 PATH 的 MinGW-w64 工具链。程序、`assets` 和 `shaders` 会一起放在 `build-win` 下，移动程序时请保留这两个目录。运行无需联网或安装 Python。

## 快速体验

1. 左键拖动观察机车，右键平移，滚轮缩放。双击任意零件可以靠近，按 `R` 回到初始画面。
2. 按 `F` 靠近车轮，按空格启动连杆，再按 `V` 观察三角网格。动画演示车轮原地转动和滑块往复运动。
3. 按 `G` 观察车尾，按 `Tab` 切换到漫游模式。按 `C` 可以直接进入驾驶室，用 `4` 对比顶灯开关前后的表盘。
4. 对比外部照明时，先按 `R`，再依次按 `4`、`3`、`2`，只留主光。依次按 `2`、`3` 加回补光与轮廓光。

| 操作 | 效果 |
| --- | --- |
| `Tab` | 在环绕和自由漫游之间切换，保留当前视点和朝向 |
| 左键拖动 | 环绕时绕目标旋转，漫游时原地转向 |
| 右键拖动 / 滚轮 | 环绕时平移 / 缩放，漫游时滚轮沿视线前后移动 |
| `W A S D`、`Q E`、左 `Shift` | 漫游时前后左右移动、下降与上升、加速 |
| `1`、`2`、`3`、`4` | 分别切换平行主光、冷色补光、暖色轮廓光、驾驶室顶灯 |
| `B`、`F`、`G`、`C` | 跳转到车头、轮系、车尾、驾驶室 |
| `V`、`K` | 叠加三角网格、切换屏幕空间环境遮蔽 |
| 空格、`R`、`Esc` | 启停轮系、恢复初始状态、退出 |

可把其他 OBJ 拖入窗口，或在命令行指定路径，例如 `.\build-win\qinglan.exe "D:\Models\sample.obj"`。按 `Home` 返回机车。外部模型保留三盏外部灯和两种相机，驾驶室灯、预设视角与轮系动画只用于随附机车。自由漫游允许穿过几何表面，以便检查内部结构。

## CMake 构建与测试

需 CMake、Ninja、C++17 编译器和 GLFW 3.3 或更高版本的开发文件。以下命令在实验目录中执行。若 GLFW 安装在非标准位置，配置时用 `-DCMAKE_PREFIX_PATH` 指定安装前缀。

```powershell
cmake -S . -B build -G Ninja -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
.\build\qinglan.exe
```

`tests/verify.cpp` 检查 OBJ 索引与材质、无效输入、中文路径、法线、初始构图、相机运动、射线选择和连杆约束。若要复现报告中的图片，可在支持 OpenGL 的图形桌面上运行 `.\build\qinglan.exe --shots shots`。该命令会在隐藏窗口中绘制并保存 14 张 BMP 图片，然后退出。

## 文件与实现

| 文件 | 内容 |
| --- | --- |
| `assets/qinglan.obj`、`assets/qinglan.mtl` | 74,833 个位置顶点，65,958 个原始面，三角化后共 142,264 个三角形，23 个对象组，21 种材质 |
| `tools/build_model.py` | 从截面旋转、弯管和倒角构件生成机车。需要重新生成时，用 Python 3.9 及以上版本执行 `python tools/build_model.py` |
| `src/model.cpp` | 读取 OBJ、MTL，处理正负索引、三角化、法线补全及包围盒归一化 |
| `src/camera.hpp`、`src/pick.hpp` | 环绕与漫游相机，按最近射线交点聚焦 |
| `src/motion.hpp` | 计算曲柄、连杆、滑块和各轴车轮的刚体变换 |
| `src/renderer.cpp`、`shaders/` | 主光深度图、相机深度图、逐片元 Blinn-Phong 光照及网格叠加 |
| `src/main.cpp` | 窗口、键鼠事件、文件拖放和截图 |

读取器支持 `v`、`v/vt`、`v//vn`、`v/vt/vn` 四种面顶点写法。多边形按三角扇拆分，凹面应先三角化。颜色取自 MTL 的 `Kd`、`Ks`、`Ke` 和 `Ns` 参数，不采样外部纹理图片。模型资源完全由随附脚本生成。

实测环境为 Windows 10 x64、MSYS2 UCRT64、GCC 15.2.0、GLFW 3.5.1 和 AMD Radeon Graphics。
