# 顶层包装：方便直接在本目录执行 `cmake -S . -B build -G Ninja`。
# 也可以进入 src/ 单独配置：`cmake -S src -B build -G Ninja`。
cmake_minimum_required(VERSION 3.16)
project(experiment3 LANGUAGES CXX)

add_subdirectory(src)
