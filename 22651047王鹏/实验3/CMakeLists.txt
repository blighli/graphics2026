cmake_minimum_required(VERSION 3.16)
project("移动城堡" LANGUAGES CXX)
find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)
add_executable(moving_castle main.cpp)
target_compile_features(moving_castle PRIVATE cxx_std_17)
set_target_properties(moving_castle PROPERTIES CXX_EXTENSIONS OFF OUTPUT_NAME "${PROJECT_NAME}")
target_link_libraries(moving_castle PRIVATE glfw OpenGL::GL)
target_compile_definitions(moving_castle PRIVATE KEEP_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
if(MSVC)
    target_compile_options(moving_castle PRIVATE /W4 /utf-8)
else()
    target_compile_options(moving_castle PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_custom_target(resources ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/shaders" "${CMAKE_CURRENT_BINARY_DIR}/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets" "${CMAKE_CURRENT_BINARY_DIR}/assets")

add_dependencies(moving_castle resources)
