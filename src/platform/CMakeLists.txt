# 平台抽象层：输入、窗口覆盖层/穿透、托盘等能力的纯 C++ 接口。
# Windows 专用代码以后放在 platform/win/，通过接口与 UI 隔离。
if(WIN32)
    add_library(lc_platform STATIC
        FileExplorer.h
        WindowControl.h
        win/FileExplorerWin.cpp
        win/WindowControlWin.cpp
    )
    target_link_libraries(lc_platform PRIVATE user32 shell32)
else()
    add_library(lc_platform STATIC
        FileExplorer.h
        FileExplorerFallback.cpp
        WindowControl.h
        WindowControlFallback.cpp
    )
endif()
add_library(lc::platform ALIAS lc_platform)

target_include_directories(lc_platform PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(lc_platform PUBLIC lc::core)
