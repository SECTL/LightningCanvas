#include "core/UndoStack.h"

#include "core/Document.h"
#include "core/TileCache.h"

#include <utility>

namespace lc::core {

void UndoStack::execute(
    std::unique_ptr<Command> command,
    Document& document,
    TileCache& tiles) {
    if (!command) {
        return;
    }

    command->redo(document, tiles);

    if (macroDepth_ > 0) {
        macroChildren_.push_back(std::move(command));
        return;
    }

    undo_.push_back(std::move(command));
    redo_.clear();
}

void UndoStack::beginMacro() {
    if (macroDepth_ == 0) {
        macroChildren_.clear();
    }
    ++macroDepth_;
}

void UndoStack::endMacro() {
    if (macroDepth_ <= 0) {
        return;
    }

    --macroDepth_;
    if (macroDepth_ > 0) {
        return;
    }

    if (!macroChildren_.empty()) {
        undo_.push_back(std::make_unique<CompositeCommand>(std::move(macroChildren_)));
        macroChildren_.clear();
        redo_.clear();
    }
}

bool UndoStack::undo(Document& document, TileCache& tiles) {
    if (macroDepth_ > 0 || undo_.empty()) {
        return false;
    }

    std::unique_ptr<Command> command = std::move(undo_.back());
    undo_.pop_back();
    command->undo(document, tiles);
    redo_.push_back(std::move(command));
    return true;
}

bool UndoStack::redo(Document& document, TileCache& tiles) {
    if (macroDepth_ > 0 || redo_.empty()) {
        return false;
    }

    std::unique_ptr<Command> command = std::move(redo_.back());
    redo_.pop_back();
    command->redo(document, tiles);
    undo_.push_back(std::move(command));
    return true;
}

void UndoStack::clear() {
    undo_.clear();
    redo_.clear();
    macroChildren_.clear();
    macroDepth_ = 0;
}

} // namespace lc::core
