cmake_minimum_required(VERSION 3.10)
project(hw3_model_viewer C)

set(CMAKE_C_STANDARD 99)
add_executable(hw3 main.c)
target_link_libraries(hw3 opengl32 glu32 gdi32 user32 comdlg32)
set_target_properties(hw3 PROPERTIES WIN32_EXECUTABLE TRUE)
