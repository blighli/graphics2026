# 潮汐 · 火箭一级海上网系回收

刘明易　22651095　｜　计算机动画与人机交互期末大作业

程序用 60 秒展示从待发、点火、升空、级间分离到一级再入、挂索和悬停的过程。飞行轨迹和绳索形变采用分段动画，用于演示回收过程，不能用于预测实际飞行或绳索受力。

![火箭升空、分离和海上挂索回收演示](flight.gif)

## 编译与运行

在 Windows x64 上安装 MinGW-w64（含 gcc 和 g++，支持 C++17），把工具链的 bin 目录加入 PATH。显卡驱动需要支持 OpenGL 2.1 兼容模式。

下载完整的 Final 文件夹，在该文件夹内打开 PowerShell，依次执行以下命令。

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1
.\Recovery.exe
```

首次编译时，脚本会在当前目录解压 vendor.zip，使用随附的 GLFW 3.4 静态库、GLAD 和 GLM 1.0.1，无需联网。再次运行时直接双击 Recovery.exe 即可，请保留同级的 assets 文件夹。若启动失败，可查看同目录下的 error.log。

## 操作

程序启动后停在发射台。按空格开始播放。要观察挂索细节，按 H 跳到第 47 秒，再按 1 切换到四分之一速，观察第 52 秒开始的绳索下沉与回弹。

| 操作 | 功能 |
| --- | --- |
| 空格 | 播放、暂停或在结束后重播 |
| 左右方向键、单击进度条 | 切换阶段、跳到指定时间 |
| H | 从第 47 秒播放回收近景 |
| C | 切换跟随、回收近景和俯视视角 |
| 左键拖动、滚轮 | 旋转视角、缩放 |
| 1、2、3 | 切换至 0.25 倍、正常、3 倍速度 |
| R、Esc | 回到发射台、退出程序 |

## 源码与资源

[Recovery.cpp](Recovery.cpp) 实现飞行阶段、火箭与回收平台建模、绳索动画和镜头控制。[scene.hpp](scene.hpp) 负责窗口、输入、纹理和基础绘制。assets 包含地球、文字和界面标签贴图。

地球贴图取自 [Three.js 示例](https://github.com/mrdoob/three.js/tree/dev/examples/textures/planets)，GLAD 取自 [LearnOpenGL](https://github.com/JoeyDeVries/LearnOpenGL)。GLFW 和 GLM 许可见解压后的 vendor/LICENSE.md 和 vendor/glm/copying.txt。
