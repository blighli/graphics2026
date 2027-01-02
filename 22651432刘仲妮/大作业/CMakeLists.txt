cmake_minimum_required(VERSION 3.24)
project(Town16 VERSION 1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()
if(NOT APPLE)
  message(FATAL_ERROR "The window, local UI and offscreen context currently require macOS.")
endif()
enable_language(OBJCXX)
set(CMAKE_OBJCXX_STANDARD 20)
# Use the source archive shipped with the project. Building and running are offline.
include(FetchContent)
set(THREEPP_WITH_GLFW OFF CACHE BOOL "" FORCE)
set(THREEPP_WITH_AUDIO OFF CACHE BOOL "" FORCE)
set(THREEPP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(THREEPP_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(THREEPP_BUILD_EDITOR OFF CACHE BOOL "" FORCE)
FetchContent_Declare(threepp URL "${CMAKE_CURRENT_SOURCE_DIR}/third_party/threepp-9a68803.tar.gz"
   URL_HASH SHA256=8ee5a2244b525355541e94eaee6a58f9442219704242d0ef01cb1e5cf1dbe085
   DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(threepp)
add_library(TownEngine STATIC src/Activities.cpp src/World.cpp src/Simulation.cpp src/Stage.cpp)
target_include_directories(TownEngine PUBLIC src)
target_link_libraries(TownEngine PUBLIC threepp::threepp "-framework OpenGL")
add_executable(Town16 MACOSX_BUNDLE src/Main.mm src/Bridge.mm src/Film.mm)
target_compile_options(Town16 PRIVATE -fobjc-arc -Wno-deprecated-declarations)
target_link_libraries(Town16 PRIVATE TownEngine
  "-framework Cocoa" "-framework WebKit" "-framework JavaScriptCore"
  "-framework AVFoundation" "-framework CoreVideo" "-framework CoreMedia" "-framework Accelerate")
set_target_properties(Town16 PROPERTIES MACOSX_BUNDLE_BUNDLE_NAME "十六小镇"
  MACOSX_BUNDLE_ICON_FILE Town16.icns
  MACOSX_BUNDLE_GUI_IDENTIFIER org.town16.native
  MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}" MACOSX_BUNDLE_BUNDLE_VERSION "1")
set_source_files_properties(art/Town16.icns third_party/threepp-LICENSE third_party/threepp-notices.md
  PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
target_sources(Town16 PRIVATE art/Town16.icns third_party/threepp-LICENSE third_party/threepp-notices.md)
file(GLOB_RECURSE data CONFIGURE_DEPENDS game/* shaders/*)
foreach(file IN LISTS data)
  file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}" "${file}")
  get_filename_component(dir "${rel}" DIRECTORY)
  set_source_files_properties("${file}" PROPERTIES MACOSX_PACKAGE_LOCATION "Resources/${dir}")
  target_sources(Town16 PRIVATE "${file}")
endforeach()

include(CTest)
if(BUILD_TESTING)
  add_executable(TownMechanicsTests tests/Mechanics.cpp)
  target_link_libraries(TownMechanicsTests PRIVATE TownEngine)
  add_test(NAME mechanics COMMAND TownMechanicsTests)
  foreach(suite IN ITEMS rules tour play seasons stories display film)
    add_test(NAME ${suite} COMMAND Town16 --verify
      "${CMAKE_CURRENT_BINARY_DIR}/checks/${suite}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/${suite}.js")
    set_tests_properties(${suite} PROPERTIES TIMEOUT 100 RUN_SERIAL TRUE)
  endforeach()
endif()
