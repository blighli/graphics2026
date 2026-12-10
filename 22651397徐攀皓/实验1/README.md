# 实验一：基础正方形与彩色立方体

姓名：徐攀皓　学号：22651397

## 内容

- `square/main.c`：黑色背景上的白色正方形，改变窗口大小时保持等比显示。
- `cube/main.c`：六面不同颜色的立方体，支持鼠标左键拖动旋转。
- `build.ps1`：Windows GCC 编译脚本。
- `实验报告.pdf`：两页实验报告；`实验报告.md` 为可编辑文字稿。
- `screenshots/`：实际运行截图。

## 编译与运行

本机验证环境：Windows x64，MinGW-w64 GCC 8.1.0，GLFW 3.5.1，OpenGL 2.1 兼容上下文。

1. 安装或准备 Windows 64 位 GCC，并确认 `gcc --version` 可运行。
2. 从 https://www.glfw.org/download.html 下载 64 位 Windows 二进制包并解压。找到同时含有 `include` 和 `lib-mingw-w64` 的目录。
3. 在当前“实验1”文件夹打开 PowerShell，执行（替换 GLFW 路径）：

```powershell
.\build.ps1 -GlfwRoot 'D:\tools\glfw-3.5.1.bin.WIN64'
.\build\square.exe
.\build\cube.exe
```

如果 PowerShell 的现有策略不允许运行脚本，也可以在当前目录直接执行以下编译命令：

```powershell
$glfw = 'D:\tools\glfw-3.5.1.bin.WIN64'
New-Item -ItemType Directory -Path build -Force
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -static-libgcc -mwindows square/main.c "-I$glfw/include" "-L$glfw/lib-mingw-w64" -lglfw3 -lopengl32 -lgdi32 -lm -o build/square.exe
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -static-libgcc -mwindows cube/main.c "-I$glfw/include" "-L$glfw/lib-mingw-w64" -lglfw3 -lopengl32 -lgdi32 -lm -o build/cube.exe
```

这里静态链接 GLFW 和 GCC 运行库；生成的 exe 不需要额外放置 GLFW DLL，但需要系统支持 OpenGL。

## 操作

| 操作 | 结果 |
| --- | --- |
| 在立方体窗口按住鼠标左键并移动 | 水平移动改变左右旋转角度，竖直移动改变上下旋转角度 |
| 松开鼠标左键 | 停在当前姿态 |
| R | 立方体恢复初始视角 |
| Esc | 退出当前程序 |
| 拖动窗口边框 | 调整窗口大小，图形保持比例 |

使用 R 快捷键时先切换至英文输入，并确认程序窗口处于焦点状态。立方体使用正交投影和每面一种颜色，未添加光照、纹理或自动旋转。

## 提交说明

将 `22651397徐攀皓` 整个目录放到自己的课程仓库中，仅提交个人目录。`build/` 是本地生成的程序，已通过本目录的 `.gitignore` 排除。编译依赖位于个人目录外，不需要提交。
