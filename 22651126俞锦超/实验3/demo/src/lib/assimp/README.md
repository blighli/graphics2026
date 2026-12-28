# Assimp 6.0.4（随项目分发的本地副本）

本目录存放 Open Asset Import Library（Assimp）的头文件与运行库，供 `src/model/AssimpImporter.cpp` 导入
OBJ / 3DS / STL 模型使用，无需在系统中额外安装 Assimp。

## 来源与版本

- 上游项目：<https://github.com/assimp/assimp>（BSD-3-Clause，许可证见 `LICENSE-assimp.txt`）
- 版本：**6.0.4**（Ubuntu 26.04 软件包 `libassimp-dev / libassimp6 6.0.4+ds-1build1`，x86-64）
- 打包日期：2026-02-23（软件包构建时间）

## 文件说明

| 路径 | 来源软件包 | 说明 |
| --- | --- | --- |
| `include/assimp/` | `libassimp-dev` | 导入器头文件（`Importer.hpp`、`scene.h`、`postprocess.h`、`material.h` 等） |
| `lib/libassimp.so.6*` | `libassimp6` | Assimp 主共享库（含 OBJ / 3DS / STL 等内置导入器） |
| `lib/libdraco.so.9*` | `libdraco9` | `libassimp.so.6` 的传递依赖 |
| `lib/libminizip.so.1*` | `libminizip1t64` | `libassimp.so.6` 的传递依赖 |
| `lib/libpugixml.so.1*` | `libpugixml1v5` | `libassimp.so.6` 的传递依赖 |

`src/CMakeLists.txt` 通过 imported target 链接 `lib/libassimp.so.6`，并以
`DT_RPATH = src/lib/assimp/lib`（`-Wl,--disable-new-dtags`）让主库及其传递依赖都能在运行时被加载，
不依赖 `LD_LIBRARY_PATH` 或系统安装路径。

## 移植到其他平台

随项目分发的共享库是为 **x86-64 Linux（glibc / GCC 15）** 构建的。若在其他平台或发行版上构建，
请在系统中安装 Assimp 开发包，并把对应版本的头文件与 `libassimp.so.*` 及依赖库复制到本目录的
`include/` 与 `lib/` 下；CMake 配置不需要修改。也可以自行从源码编译 Assimp 6.0.4，仅启用
`OBJ / 3DS / STL` 导入器与共享库选项。
