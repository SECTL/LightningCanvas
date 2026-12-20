cmake_minimum_required(VERSION 3.21)

project(LightningCanvas VERSION 0.1.0 LANGUAGES CXX)

option(LC_BUILD_TESTS "Build LightningCanvas core tests" ON)

# 全项目统一使用 C++20；模块统一采用“头文件 + .cpp”，不使用 C++20 modules。
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 演示时所有产物集中到 build/bin 与 build/lib，方便查找。
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

# 只有 UI 适配层需要 Qt Widgets / Qt SVG；core/render/platform/i18n 目标都不链接 Qt。
find_package(Qt6 6.9.3 REQUIRED COMPONENTS Widgets Svg)

add_subdirectory(src/i18n)
add_subdirectory(src/core)
add_subdirectory(src/render)
add_subdirectory(src/platform)
add_subdirectory(src/qt)
add_subdirectory(src/app)

if(LC_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
