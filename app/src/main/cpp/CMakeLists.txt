cmake_minimum_required(VERSION 3.22.1)
project(utdraw_native CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# shared/ C++ core lives at repo root: app/src/main/cpp -> up 4 -> root -> shared/
get_filename_component(UT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../.." ABSOLUTE)
set(UT_SHARED "${UT_ROOT}/shared")

add_library(utdraw_native SHARED
    native-lib.cpp
    "${UT_SHARED}/engine/FrameStore.cpp"
    "${UT_SHARED}/engine/CanvasEngine.cpp"
    "${UT_SHARED}/brush/BrushPresets.cpp"
    "${UT_SHARED}/brush/DabGenerator.cpp"
    "${UT_SHARED}/model/UnifiedTimeline.cpp"
    "${UT_SHARED}/engine/PlaybackEngine.cpp"
    "${UT_SHARED}/engine/OnionSkin.cpp"
)
target_include_directories(utdraw_native PRIVATE "${UT_SHARED}")
target_compile_definitions(utdraw_native PRIVATE)
target_link_libraries(utdraw_native PRIVATE android log)
