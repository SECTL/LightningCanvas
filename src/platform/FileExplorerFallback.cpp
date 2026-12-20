#include "platform/FileExplorer.h"

namespace lc::platform {

std::string firstRemovableDrive() {
    return {};
}

bool openFileExplorerThisPc() {
    return false;
}

bool openFileExplorerAt(const std::string& path) {
    (void)path;
    return false;
}

} // namespace lc::platform
