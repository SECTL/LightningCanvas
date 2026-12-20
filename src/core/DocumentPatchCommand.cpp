#include "core/DocumentPatchCommand.h"

#include "core/Document.h"
#include "core/TileCache.h"

#include <utility>

namespace lc::core {
namespace {

void applyRange(
    Document& document,
    TileCache& tiles,
    std::size_t index,
    const std::vector<Stroke>& remove,
    const std::vector<Stroke>& insert) {
    for (const Stroke& stroke : remove) {
        tiles.markDirtyForStroke(stroke);
    }
    for (const Stroke& stroke : insert) {
        tiles.markDirtyForStroke(stroke);
    }
    (void)document.replaceRange(index, remove.size(), insert);
}

} // namespace

void DocumentPatchCommand::appendOperation(
    std::size_t index,
    std::vector<Stroke> before,
    std::vector<Stroke> after) {
    if (before.empty() && after.empty()) {
        return;
    }
    operations_.push_back({index, std::move(before), std::move(after)});
}

void DocumentPatchCommand::redo(Document& document, TileCache& tiles) {
    for (const Operation& operation : operations_) {
        applyRange(document, tiles, operation.index, operation.before, operation.after);
    }
}

void DocumentPatchCommand::undo(Document& document, TileCache& tiles) {
    for (auto it = operations_.rbegin(); it != operations_.rend(); ++it) {
        applyRange(document, tiles, it->index, it->after, it->before);
    }
}

} // namespace lc::core
