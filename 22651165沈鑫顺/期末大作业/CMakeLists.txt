cmake_minimum_required(VERSION 3.16)
project(Rendezvous LANGUAGES C)
find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)
add_executable(docking main.c flight.c hud.c model.c resources.c)
target_compile_features(docking PRIVATE c_std_99)
target_link_libraries(docking PRIVATE glfw OpenGL::GL)
if(UNIX)
    target_link_libraries(docking PRIVATE m)
endif()
if(MSVC)
    target_compile_options(docking PRIVATE /utf-8)
endif()
# Keep data next to the executable, including multi-configuration builds.
add_custom_target(docking_data ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:docking>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/shaders" "$<TARGET_FILE_DIR:docking>/shaders"
    DEPENDS docking VERBATIM)
