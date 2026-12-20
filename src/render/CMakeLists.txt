# 渲染抽象层：只依赖 core，提供纯 C++ 的渲染接口。
# 具体实现（Qt 渲染器、未来的 Slint 渲染器）放在 qt/ 或更高层，不放进这里。
add_library(lc_render INTERFACE
    ICanvasRenderer.h
)
add_library(lc::render ALIAS lc_render)

target_link_libraries(lc_render INTERFACE lc::core)
