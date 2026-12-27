cmake_minimum_required(VERSION 3.16)
project(Homework2 LANGUAGES CXX)

find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)
add_executable(homework2 main.cpp)
target_compile_features(homework2 PRIVATE cxx_std_17)
target_link_libraries(homework2 PRIVATE OpenGL::GL GLUT::GLUT)
target_compile_definitions(homework2 PRIVATE HOMEWORK2_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
if(MSVC)
    target_compile_options(homework2 PRIVATE /W4 /utf-8)
else()
    target_compile_options(homework2 PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_custom_command(TARGET homework2 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/body.vert" "${CMAKE_CURRENT_SOURCE_DIR}/body.frag"
        "$<TARGET_FILE_DIR:homework2>"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/textures" "$<TARGET_FILE_DIR:homework2>/textures")
