# 纯 C++ 核心层。这里不查找、不链接 Qt，也不允许出现 Windows 专用 API。
add_library(lc_core STATIC
    Core.cpp
    Point.h
)
add_library(lc::core ALIAS lc_core)

target_include_directories(lc_core PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_features(lc_core PUBLIC cxx_std_20)
