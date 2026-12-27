cmake_minimum_required(VERSION 3.16)
project(probe LANGUAGES C)

find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)

add_executable(probe main.c mesh.c)
set_target_properties(probe PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)
target_compile_options(probe PRIVATE -Wall -Wextra)
target_link_libraries(probe PRIVATE OpenGL::GL GLUT::GLUT
    "-framework ImageIO" "-framework CoreGraphics" "-framework CoreFoundation")
foreach(asset model.vert model.frag sky.vert sky.frag
              models/probe.obj models/probe.mtl earth_daymap.jpg)
    configure_file(${asset} ${asset} COPYONLY)
endforeach()
