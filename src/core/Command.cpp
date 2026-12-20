#include "core/Command.h"

namespace lc::core {

CompositeCommand::CompositeCommand(std::vector<std::unique_ptr<Command>> commands)
    : commands_(std::move(commands)) {
}

void CompositeCommand::redo(Document& document, TileCache& tiles) {
    for (const std::unique_ptr<Command>& command : commands_) {
        command->redo(document, tiles);
    }
}

void CompositeCommand::undo(Document& document, TileCache& tiles) {
    for (auto it = commands_.rbegin(); it != commands_.rend(); ++it) {
        (*it)->undo(document, tiles);
    }
}

} // namespace lc::core
