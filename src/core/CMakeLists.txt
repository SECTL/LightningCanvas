# 纯 C++ 核心层。这里不查找、不链接 Qt，也不允许出现 Windows 专用 API。
add_library(lc_core STATIC
    ActiveStroke.cpp
    ActiveStroke.h
    Bounds.cpp
    Bounds.h
    Brush.h
    CanvasController.cpp
    CanvasController.h
    Command.cpp
    Command.h
    Document.cpp
    Document.h
    DocumentPatchCommand.cpp
    DocumentPatchCommand.h
    Eraser.cpp
    Eraser.h
    Inertia.cpp
    Inertia.h
    PointerEvent.h
    Point.h
    Stroke.cpp
    Stroke.h
    TileCache.cpp
    TileCache.h
    Tool.h
    Transform2D.cpp
    Transform2D.h
    TwoFingerGesture.cpp
    TwoFingerGesture.h
    UndoStack.cpp
    UndoStack.h
    Vec2.h
    VelocityTracker.cpp
    VelocityTracker.h
    Viewport.cpp
    Viewport.h
)
add_library(lc::core ALIAS lc_core)

target_include_directories(lc_core PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_features(lc_core PUBLIC cxx_std_20)
