cmake_minimum_required(VERSION 3.16)
project(utdraw VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(utdraw_core
    shared/engine/FrameStore.cpp
    shared/engine/CanvasEngine.cpp
    shared/brush/BrushPresets.cpp
    shared/brush/DabGenerator.cpp
)
target_include_directories(utdraw_core PUBLIC shared)

enable_testing()
add_executable(utdraw_tests tests/native_test.cpp)
target_link_libraries(utdraw_tests PRIVATE utdraw_core)
add_test(NAME utdraw_tests COMMAND utdraw_tests)
