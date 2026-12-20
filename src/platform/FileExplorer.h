#pragma once

#include <string>

namespace lc::platform {

// 返回第一个已插入的移动存储设备根路径（例如 "E:\\"），没有则返回空字符串。
std::string firstRemovableDrive();

// 打开文件资源管理器的“此电脑”。
bool openFileExplorerThisPc();

// 打开指定路径（通常是 firstRemovableDrive() 的返回值）。
bool openFileExplorerAt(const std::string& path);

} // namespace lc::platform
