cmake_minimum_required(VERSION 3.16)
project(OpenGL_HW3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenGL REQUIRED)

if(MINGW)
    get_filename_component(CXX_BIN "${CMAKE_CXX_COMPILER}" DIRECTORY)
    find_file(GLFW_STATIC libglfw3.a HINTS "${CXX_BIN}/../lib")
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

function(apply_strict_warnings target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_library(gramophone_core STATIC
    src/gl_api.cpp
    src/model.cpp
    src/renderer.cpp
)
target_include_directories(gramophone_core PUBLIC src)
target_include_directories(gramophone_core SYSTEM PRIVATE third_party/stb)
target_link_libraries(gramophone_core PUBLIC ${GLFW_TARGET} OpenGL::GL)
if(MINGW)
    target_link_libraries(gramophone_core PUBLIC gdi32)
endif()
apply_strict_warnings(gramophone_core)

add_executable(gramophone src/main.cpp)
target_link_libraries(gramophone PRIVATE gramophone_core)
apply_strict_warnings(gramophone)

add_custom_command(TARGET gramophone POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
        "$<TARGET_FILE_DIR:gramophone>/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:gramophone>/assets"
)

enable_testing()

add_executable(test_math_camera tests/test_math_camera.cpp)
target_include_directories(test_math_camera PRIVATE src)
apply_strict_warnings(test_math_camera)
add_test(NAME test_math_camera COMMAND test_math_camera)

add_executable(test_model_loader tests/test_model_loader.cpp src/model.cpp)
target_include_directories(test_model_loader PRIVATE src)
apply_strict_warnings(test_model_loader)
add_test(NAME test_model_loader COMMAND test_model_loader "${CMAKE_CURRENT_SOURCE_DIR}")

add_test(NAME check_gramophone COMMAND gramophone --check)
add_test(NAME check_neg_quad COMMAND gramophone --check "${CMAKE_CURRENT_SOURCE_DIR}/tests/neg_quad.obj")
add_test(NAME check_stl COMMAND gramophone --check "${CMAKE_CURRENT_SOURCE_DIR}/tests/sample_prism.stl")
add_test(NAME check_broken_fails COMMAND gramophone --check "${CMAKE_CURRENT_SOURCE_DIR}/tests/broken_index.obj")
set_tests_properties(check_broken_fails PROPERTIES WILL_FAIL TRUE)
add_test(
    NAME check_from_build_dir
    COMMAND gramophone --check
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
)
