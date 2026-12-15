cmake_minimum_required(VERSION 3.16)
project(utdraw VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(utdraw_core
    shared/engine/FrameStore.cpp
    shared/engine/CanvasEngine.cpp
    shared/engine/SkiaCanvas.cpp
    shared/brush/BrushPresets.cpp
    shared/brush/DabGenerator.cpp
    shared/model/UnifiedTimeline.cpp
    shared/engine/PlaybackEngine.cpp
    shared/engine/OnionSkin.cpp
)
target_include_directories(utdraw_core PUBLIC shared)

# Phase 1B: Skia is opt-in. Default OFF = CPU raster fallback (CI/tests).
# -DSKIA_DIR=<root>  uses ${SKIA_DIR}/include + ${SKIA_DIR}/lib (prebuilt drop-in)
# (no SKIA_DIR)       uses a system Skia (e.g. apt install libskia-dev on Ubuntu)
option(UT_DRAW_ENABLE_SKIA "Build with Skia backend" OFF)
if(UT_DRAW_ENABLE_SKIA)
    target_compile_definitions(utdraw_core PUBLIC UT_DRAW_HAS_SKIA=1)
    if(SKIA_DIR)
        target_include_directories(utdraw_core PUBLIC "${SKIA_DIR}/include")
        target_link_directories(utdraw_core PUBLIC "${SKIA_DIR}/lib")
        target_link_libraries(utdraw_core PUBLIC skia)
    else()
        find_path(UT_SKIA_INCLUDE_DIR NAMES core/SkSurface.h PATH_SUFFIXES skia)
        find_library(UT_SKIA_LIBRARY NAMES skia)
        if(NOT UT_SKIA_INCLUDE_DIR OR NOT UT_SKIA_LIBRARY)
            message(FATAL_ERROR "System Skia not found: apt-get install libskia-dev, or pass -DSKIA_DIR=<root>")
        endif()
        target_include_directories(utdraw_core PUBLIC "${UT_SKIA_INCLUDE_DIR}")
        target_link_libraries(utdraw_core PUBLIC "${UT_SKIA_LIBRARY}")
    endif()
endif()

enable_testing()
add_executable(utdraw_tests tests/native_test.cpp)
target_link_libraries(utdraw_tests PRIVATE utdraw_core)
add_test(NAME utdraw_tests COMMAND utdraw_tests)
