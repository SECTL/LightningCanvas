# 平台抽象层：输入、窗口覆盖层/穿透、托盘等能力的纯 C++ 接口。
# Windows 专用代码以后放在 platform/win/，通过接口与 UI 隔离。
add_library(lc_platform INTERFACE)
add_library(lc::platform ALIAS lc_platform)

target_link_libraries(lc_platform INTERFACE lc::core)
