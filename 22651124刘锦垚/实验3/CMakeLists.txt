cmake_minimum_required(VERSION 3.16)
project(Qinglan24 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)
add_executable(qinglan src/main.cpp src/model.cpp src/renderer.cpp)
target_link_libraries(qinglan PRIVATE glfw OpenGL::GL)
if(WIN32)
    target_link_libraries(qinglan PRIVATE shell32)
    if(MINGW)
        target_link_options(qinglan PRIVATE -static -s)
    endif()
    get_target_property(glfw_type glfw TYPE)
    if(glfw_type STREQUAL "SHARED_LIBRARY")
        add_custom_command(TARGET qinglan POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:glfw> $<TARGET_FILE_DIR:qinglan>)
    endif()
endif()

# 构建单个目标时也带上运行资源。Ninja/Make 能检测资源变化并重新复制。
file(GLOB scene_files CONFIGURE_DEPENDS "assets/*" "shaders/*")
set_property(TARGET qinglan APPEND PROPERTY LINK_DEPENDS "${scene_files}")
add_custom_command(TARGET qinglan POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:qinglan>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/shaders" "$<TARGET_FILE_DIR:qinglan>/shaders"
    VERBATIM)

option(BUILD_TESTING "Build the model and camera verification program" OFF)
if(BUILD_TESTING)
    enable_testing()
    add_executable(qinglan_test tests/verify.cpp src/model.cpp)
    target_include_directories(qinglan_test PRIVATE src)
    if(MINGW)
        target_link_options(qinglan_test PRIVATE -static -s)
    endif()
    add_dependencies(qinglan_test qinglan)
    add_test(NAME geometry_and_controls COMMAND qinglan_test
             WORKING_DIRECTORY "$<TARGET_FILE_DIR:qinglan>")
endif()
