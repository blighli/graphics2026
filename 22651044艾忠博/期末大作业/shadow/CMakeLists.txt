cmake_minimum_required(VERSION 3.16)
project(shadow LANGUAGES C)
find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)

add_executable(shadow main.c game.c figures.c model.c paint.c scene.c ui.c)
set_target_properties(shadow PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)
target_compile_options(shadow PRIVATE -Wall -Wextra)
target_link_libraries(shadow PRIVATE OpenGL::GL GLUT::GLUT
    "-framework CoreText" "-framework CoreGraphics" "-framework CoreFoundation")
foreach(asset metal.vert metal.frag flat.vert silk.frag)
    configure_file(${asset} ${asset} COPYONLY)
    if(CMAKE_CONFIGURATION_TYPES)
        add_custom_command(TARGET shadow POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_BINARY_DIR}/${asset}" "$<TARGET_FILE_DIR:shadow>")
    endif()
endforeach()
enable_testing()
add_test(NAME projection COMMAND shadow --check)
