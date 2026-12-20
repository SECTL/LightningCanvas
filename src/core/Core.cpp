// 这个编译单元让核心层作为独立的 C++ 目标参与构建：
// 它没有 Qt 的 include 路径，所以 core 头文件一旦误引入 Qt 就会在这里编译失败。
// 后续的 Stroke、Document、UndoStack、Eraser、TileCache 实现文件都加入这个目标。
#include "core/Point.h"
