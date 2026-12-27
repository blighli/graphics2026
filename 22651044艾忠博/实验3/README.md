# 实验三 · 复杂三维模型显示

在 macOS 上使用 Clang、C11 和 CMake 3.16 或更高版本。OpenGL 和 GLUT 负责绘制与交互，ImageIO 和 CoreGraphics 解码地球贴图，均使用系统框架。以下命令从本目录（实验3）执行。

## probe · 轨道探测器

```sh
cmake -S probe -B probe/build
cmake --build probe/build
./probe/build/probe
```

构建时 CMake 将着色器、模型、材质和地球贴图复制到构建目录。程序按可执行文件所在路径加载资源，无需联网。若未安装 CMake，可从实验3目录直接用系统 Clang 构建并运行。

```sh
cd probe
mkdir -p build
cp model.vert model.frag sky.vert sky.frag earth_daymap.jpg build/
cp -R models build/
clang -std=c11 -Wall -Wextra main.c mesh.c -framework OpenGL -framework GLUT \
  -framework CoreGraphics -framework ImageIO -framework CoreFoundation -o build/probe
./build/probe
```

| 操作 | 效果 |
| --- | --- |
| 左键拖动 | 环绕模型观察，漫游时原地转头 |
| 右键拖动 / Shift + 左键拖动 | 沿画面左右、上下平移 |
| + / − | 拉近或拉远，漫游时沿视线前进或后退 |
| Tab | 从当前视点进入自由漫游，再按一次返回原来的模型视角 |
| W / S、A / D、Q / E | 漫游时前进、后退，向左、向右平移，下降、上升 |
| F | 切到探测器镜头和散热片的近景，进入漫游模式 |
| 1 / 2 / 3 | 分别开关主光、补光和轮廓光 |
| L / M / B | 分别切换光照、三角网格和地球星空背景 |
| 空格 | 启动或暂停太阳翼转动 |
| R / Esc | 恢复初始状态 / 退出 |

## 观察光照与交互

按 R 复位后按 F。按 2、3 只保留左上方的主光，观察镜头外圈和右侧散热片。再按 2、3，补光照亮舱体右侧，轮廓光使散热片边缘更清晰。窗口标题显示当前相机模式和开启的光源编号。

- 报告中的图 2、图 3 均取自 1080 × 640 的渲染画面。以左上角为原点，取 670 ≤ x < 780、270 ≤ y < 410 的像素，按 0.299R + 0.587G + 0.114B 四舍五入至 8 位灰度后求平均。仅开主光时为 32.8，三灯全开时为 100.3。
- model.vert 将各部件的顶点和法线变换到世界坐标系，model.frag 用 Blinn-Phong 模型逐灯着色。主光使用 2048 × 2048 的深度图和 3 × 3 邻域采样，补光是随距离衰减的点光源。
- 按 Tab 返回全景后按空格。翼板和支架共用连接轴，最大偏角为 58°，往复周期为 12 秒。按 M 观察网格，按 B 切换到纯色背景。漫游相机可穿过几何体，迷失方向时按 R 复位。

## 模型与贴图

探测器为本次实验建模。models/probe.obj 含 22,098 个位置顶点，三角化后共 33,512 个三角形。models/probe.mtl 定义 20 种材质。天线使用顶点法线，舱体表面的金色隔热膜使用面法线。实验3目录的 `.gitignore` 单独保留 Wavefront 模型，避免仓库的 `*.obj` 规则将其忽略。

也可从实验3目录运行 `./probe/build/probe "/路径/模型.obj"`。mesh.c 支持正负索引、四种常用面索引写法、凸多边形和同目录 MTL 的 Kd、Ks、Ke、Ns。凹多边形请先三角化。程序校验纹理坐标索引，模型着色使用材质颜色，不读取外部模型的图片贴图。F 和空格仅用于默认探测器。

背景沿用实验二的 [地球日间贴图](https://www.solarsystemscope.com/textures/download/2k_earth_daymap.jpg)，来自 [Solar System Scope](https://www.solarsystemscope.com/textures/)，按 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 授权。原图未修改，星空和地球边缘的大气光晕由 sky.frag 实时计算。
