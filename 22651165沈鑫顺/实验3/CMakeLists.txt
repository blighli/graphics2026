cmake_minimum_required(VERSION 3.16)
project(OrbitLab LANGUAGES C)
find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)
add_executable(station main.c model.c resources.c)
target_compile_features(station PRIVATE c_std_99)
target_link_libraries(station PRIVATE glfw OpenGL::GL)
if(UNIX)
    target_link_libraries(station PRIVATE m)
endif()
if(MSVC)
    target_compile_options(station PRIVATE /utf-8)
endif()
# Keep data next to the executable, including multi-configuration builds.
add_custom_target(station_data ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:station>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/shaders" "$<TARGET_FILE_DIR:station>/shaders"
    DEPENDS station VERBATIM)
