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
)
target_include_directories(utdraw_core PUBLIC shared)

# Phase 1B step 1: Skia is opt-in. Default OFF = CPU raster fallback (CI/tests).
# Step 2 will fetch prebuilt Skia in CI and pass -DUT_DRAW_ENABLE_SKIA=ON -DSKIA_DIR=...
option(UT_DRAW_ENABLE_SKIA "Build with Skia backend (requires SKIA_DIR)" OFF)
if(UT_DRAW_ENABLE_SKIA)
    if(NOT SKIA_DIR)
        message(FATAL_ERROR "UT_DRAW_ENABLE_SKIA=ON requires -DSKIA_DIR=<skia include/lib root> (Phase 1B step 2)")
    endif()
    target_compile_definitions(utdraw_core PUBLIC UT_DRAW_HAS_SKIA=1)
    target_include_directories(utdraw_core PUBLIC "${SKIA_DIR}/include")
    target_link_directories(utdraw_core PUBLIC "${SKIA_DIR}/lib")
    target_link_libraries(utdraw_core PUBLIC skia)
endif()

enable_testing()
add_executable(utdraw_tests tests/native_test.cpp)
target_link_libraries(utdraw_tests PRIVATE utdraw_core)
add_test(NAME utdraw_tests COMMAND utdraw_tests)
