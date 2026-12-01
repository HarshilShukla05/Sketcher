cmake_minimum_required(VERSION 3.16)
project(SketcherGeometryTests LANGUAGES CXX)
enable_testing()
set(CMAKE_CXX_STANDARD 17)
add_executable(sketcher-geometry-tests geometry.cpp
    ../SketcherGUI/src/polygon_boolean.cpp
    ../SketcherGUI/src/ExtrudeUtils.cpp
    ../SketcherGUI/src/clipper.cpp)
target_include_directories(sketcher-geometry-tests PRIVATE ../SketcherGUI/include)
if(EMSCRIPTEN)
    set_property(TARGET sketcher-geometry-tests PROPERTY CROSSCOMPILING_EMULATOR node)
endif()
add_test(NAME polygon-geometry COMMAND sketcher-geometry-tests)
