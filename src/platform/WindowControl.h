#pragma once

#include <cstdint>

namespace lc::platform {

using NativeWindowHandle = std::uintptr_t;

// 平台窗口能力：桌面覆盖层在“鼠标”状态需要把输入穿透到下层窗口。
// handle 使用 Qt 的 WId / 原生窗口句柄转换为整数，具体细节留在平台实现里。
bool setWindowClickThrough(NativeWindowHandle handle, bool clickThrough);

} // namespace lc::platform
