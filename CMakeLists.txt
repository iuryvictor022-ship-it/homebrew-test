cmake_minimum_required(VERSION 3.20)
project(legacy_voxel_research LANGUAGES CXX)

add_executable(legacy_voxel
    src/main.cpp
    src/world.cpp
    src/chunk.cpp
    src/mesh.cpp
    src/player.cpp
    src/renderer.cpp
    src/interaction.cpp
    src/x360/ppc_cpu.cpp
    src/x360/cpu_tests.cpp
    src/x360/xex2_header.cpp
)

target_include_directories(legacy_voxel PRIVATE include)
target_compile_features(legacy_voxel PRIVATE cxx_std_17)

if(MSVC)
    target_compile_options(legacy_voxel PRIVATE /W4 /permissive-)
else()
    target_compile_options(legacy_voxel PRIVATE -Wall -Wextra -Wpedantic)
endif()
