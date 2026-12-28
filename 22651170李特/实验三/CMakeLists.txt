cmake_minimum_required(VERSION 3.16)
project(GraphicsLab3 LANGUAGES CXX)

set(GLFW_ROOT "" CACHE PATH "Optional path to the GLFW MinGW binary package")
find_package(OpenGL REQUIRED)

if(GLFW_ROOT AND WIN32 AND MINGW)
    find_path(GLFW_HEADERS GLFW/glfw3.h HINTS "${GLFW_ROOT}/include"
              NO_DEFAULT_PATH)
    find_file(GLFW_ARCHIVE libglfw3.a
              HINTS "${GLFW_ROOT}/lib" "${GLFW_ROOT}/lib-mingw-w64"
              NO_DEFAULT_PATH)
    if(NOT GLFW_HEADERS OR NOT GLFW_ARCHIVE)
        message(FATAL_ERROR "GLFW_ROOT must point to an extracted GLFW MinGW package.")
    endif()
    add_library(glfw STATIC IMPORTED)
    set_target_properties(glfw PROPERTIES
        IMPORTED_LOCATION "${GLFW_ARCHIVE}"
        INTERFACE_INCLUDE_DIRECTORIES "${GLFW_HEADERS}"
        INTERFACE_LINK_LIBRARIES gdi32)
else()
    find_package(glfw3 3.3 CONFIG REQUIRED)
endif()

add_executable(SkyMart main.cpp)
target_compile_features(SkyMart PRIVATE cxx_std_17)
target_link_libraries(SkyMart PRIVATE glfw OpenGL::GL OpenGL::GLU gdi32)
if(MINGW)
    target_link_options(SkyMart PRIVATE -static-libgcc -static-libstdc++)
endif()


foreach(asset market.obj market.mtl garden.vert garden.frag screen.vert screen.frag)
    add_custom_command(TARGET SkyMart POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/${asset}" "$<TARGET_FILE_DIR:SkyMart>")
endforeach()


