#include "platform/WindowControl.h"

namespace lc::platform {

bool setWindowClickThrough(NativeWindowHandle handle, bool clickThrough) {
    (void)handle;
    (void)clickThrough;
    return false;
}

} // namespace lc::platform
