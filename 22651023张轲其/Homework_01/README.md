# 作业一：用 OpenGL 绘制正方形

![程序运行截图：黑色窗口中央的白色正方形](result.png)

`main.c` 使用 freeglut 创建 640 × 480 窗口。`display()` 先清屏，再按左下、左上、右上、右下的顺序将四个顶点交给 `GL_POLYGON`，绘制白色实心正方形。顶点坐标与课件一致，横、纵坐标均取 ±0.5。

窗口不是正方形，所以 `reshape()` 取窗口的短边作为正方形视口的边长，并将视口居中。默认窗口的短边是 480 像素，画出的正方形边长为 240 像素；改变窗口比例时，图形不会被拉长。

## 编译运行（Windows）

在 MSYS2 的 **UCRT64** 终端中安装依赖：

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-freeglut
```

进入 `main.c` 所在目录，执行：

```sh
gcc -std=c11 -Wall -Wextra -DFREEGLUT_STATIC main.c -static -lfreeglut -lopengl32 -lwinmm -lgdi32 -mwindows -o square.exe
./square.exe
```

点击窗口右上角的关闭按钮退出。`result.png` 是程序默认窗口的客户区截图。实测环境：Windows x64、GCC 14.2.0、freeglut 3.6.0。
