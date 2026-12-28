cmake_minimum_required(VERSION 3.16)
project(OpenGL_HW2 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(OpenGL REQUIRED)

if(MINGW)
    get_filename_component(GCC_BIN "${CMAKE_C_COMPILER}" DIRECTORY)
    find_file(GLFW_STATIC libglfw3.a HINTS "${GCC_BIN}/../lib")
endif()

if(MINGW AND GLFW_STATIC)
    add_library(glfw STATIC IMPORTED)
    set_target_properties(glfw PROPERTIES IMPORTED_LOCATION "${GLFW_STATIC}")
    set(GLFW_TARGET glfw)
else()
    find_package(glfw3 3.3 QUIET)
    if(TARGET glfw)
        set(GLFW_TARGET glfw)
    else()
        find_package(PkgConfig REQUIRED)
        pkg_check_modules(GLFW REQUIRED IMPORTED_TARGET glfw3)
        set(GLFW_TARGET PkgConfig::GLFW)
    endif()
endif()

add_executable(solar_system
    src/main.c
    src/gl_api.c
    src/math3d.c
    src/asset.c
    src/solar.c
    src/render.c
)

target_include_directories(solar_system PRIVATE src)
target_link_libraries(solar_system PRIVATE ${GLFW_TARGET} OpenGL::GL)
if(MINGW)
    target_link_libraries(solar_system PRIVATE gdi32)
endif()
if(NOT MSVC)
    target_link_libraries(solar_system PRIVATE m)
    target_compile_options(solar_system PRIVATE -Wall -Wextra -Wpedantic)
else()
    target_compile_options(solar_system PRIVATE /W4 /utf-8)
endif()

add_custom_command(TARGET solar_system POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
        "$<TARGET_FILE_DIR:solar_system>/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:solar_system>/assets"
)
