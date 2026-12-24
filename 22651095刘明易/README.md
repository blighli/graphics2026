# 计算机动画与人机交互 · 课程作业

刘明易　22651095　｜　[查看实验报告 PDF](实验报告.pdf)

## 期末大作业 · 潮汐

[火箭一级海上网系回收 · 源码、运行说明与演示 GIF](Final/README.md)

## 实验一至三的编译与运行

在 Windows x64 上安装 MinGW-w64，将其 `bin` 目录加入 PATH。测试使用 GCC 12.2.0、C11 和支持 OpenGL 2.1 兼容模式及 GLSL 1.20 的显卡驱动。

在仓库根目录打开 PowerShell，先进入个人目录。三份程序均可独立编译。实验二已嵌入图片，实验三自带四旋翼示例。

```powershell
cd .\22651095刘明易
gcc --version
```

### 实验一 · 正方形与四旋翼

[Lab1.c](Lab1/Lab1.c) 启动后先显示正方形，**按 Tab 切换到四旋翼**。

```powershell
gcc -std=c11 -O2 .\Lab1\Lab1.c -o Lab1.exe -mwindows -lopengl32 -lglu32 -lgdi32 -luser32
.\Lab1.exe
```

![四旋翼悬停、旋翼转动和视角变化](Lab1/rotor.gif)

| 操作 | 效果 |
| --- | --- |
| Tab | 在正方形和四旋翼之间切换 |
| 空格 | 正方形界面切换 Hello World，四旋翼界面暂停或继续 |
| F | 固定或恢复旋翼，机身仍可起伏 |
| 左键拖动、滚轮 | 旋转视角、缩放 |
| R、Esc | 复位当前演示、退出程序 |

![正方形与 Hello World 切换](Lab1/square.gif)

### 实验二 · 日地月系统

[Lab2.c](Lab2/Lab2.c) 使用太阳中心作为点光源。可以先按空格暂停，再逐个单击天体查看名称。

```powershell
gcc -std=c11 -O2 .\Lab2\Lab2.c -o Lab2.exe -mwindows -lopengl32 -lglu32 -lgdi32 -luser32 -lole32 -luuid -lwindowscodecs -lshlwapi -lcrypt32
.\Lab2.exe
```

![日地月点选、公转、日食和月食演示](Lab2/orbit.gif)

| 操作 | 效果 |
| --- | --- |
| 单击球体、单击空白 | 显示天体名称、取消选择 |
| E | 依次切换日食、月食和正常运行 |
| 空格 | 暂停或继续 |
| 左键拖动、滚轮 | 旋转视角、缩放 |
| R、Esc | 恢复初始状态、退出程序 |

如果 PowerShell 找不到 `gcc`，检查 PATH 后重新打开终端。如果实验二提示缺少 OpenGL 函数，请检查显卡驱动。两条编译命令的链接库参数要保留在源文件之后。

太阳纹理由噪声生成。地球日景、夜景及月球纹理取自 [Three.js 示例贴图](https://github.com/mrdoob/three.js/tree/dev/examples/textures/planets)，缩小并转成 JPEG 后嵌入源码。

### 实验三 · 复杂三维模型显示

[Lab3.c](Lab3/Lab3.c) 启动后自动显示四旋翼。可将其他 OBJ 文件拖入窗口，若有 MTL 材质库，请将它和 OBJ 放在同一目录，并在 OBJ 中用 `mtllib` 引用文件名。

```powershell
gcc -std=c11 -O2 .\Lab3\Lab3.c -o Lab3.exe -mwindows -lopengl32 -lglu32 -lgdi32 -luser32 -lshell32
.\Lab3.exe
```

![模型旋转、三盏灯逐个开关、线框和漫游](Lab3/viewer.gif)

| 操作 | 效果 |
| --- | --- |
| 左键拖动、滚轮、方向键 | 观察模式下绕模型旋转、缩放、平移 |
| Tab | 在观察和漫游模式间切换 |
| WASD、Q / E、左键拖动 | 漫游模式下移动、下降或上升、转动视线 |
| 1 / 2 / 3 | 分别开关主光、补光和轮廓光 |
| L、空格 | 切换线框、暂停或继续模型自转 |
| R、Esc | 重置视角和光源、退出 |

支持 OBJ 顶点、正负面索引、凸多边形拆分和 MTL 的 Kd 漫反射颜色。法线按三角面计算，不加载外部纹理。按空格固定模型角度后再切换光源，便于对比明暗变化。
