# Qt Widgets 适配层：窗口、工具栏、Qt 渲染/输入实现。
add_library(lc_qt STATIC
    CanvasWidget.cpp
    CanvasWidget.h
    EditorToolbar.cpp
    EditorToolbar.h
    EraserOptionsWidget.cpp
    EraserOptionsWidget.h
    MainWindow.cpp
    MainWindow.h
    QtCanvasRenderer.cpp
    QtCanvasRenderer.h
    QtI18n.h
)
add_library(lc::qt ALIAS lc_qt)

target_include_directories(lc_qt PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_features(lc_qt PUBLIC cxx_std_20)
target_link_libraries(lc_qt
    PUBLIC
        Qt6::Widgets
        lc::core
        lc::render
        lc::platform
        lc::i18n
    PRIVATE
        Qt6::Svg
)
