cmake_minimum_required(VERSION 3.16)
project(Homework1 LANGUAGES CXX)

find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)

add_executable(homework1 main.cpp)
target_compile_features(homework1 PRIVATE cxx_std_17)
target_link_libraries(homework1 PRIVATE OpenGL::GL GLUT::GLUT)
if(MSVC)
    target_compile_options(homework1 PRIVATE /W4 /utf-8)
else()
    target_compile_options(homework1 PRIVATE -Wall -Wextra -Wpedantic)
endif()
