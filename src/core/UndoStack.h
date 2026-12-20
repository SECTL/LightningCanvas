#pragma once

#include "core/Command.h"

#include <memory>
#include <vector>

namespace lc::core {

class Document;
class TileCache;

class UndoStack final {
public:
    // 执行一条命令并压入撤销栈；会清掉当前可重做的分支。
    void execute(std::unique_ptr<Command> command, Document& document, TileCache& tiles);

    // 现场操作宏：宏内的命令立即生效，但只在 endMacro 时合并成一个撤销步骤。
    // 支持嵌套；undo / redo 在宏打开期间会被拒绝。
    void beginMacro();
    void endMacro();
    bool macroActive() const { return macroDepth_ > 0; }

    bool canUndo() const { return !undo_.empty(); }
    bool canRedo() const { return !redo_.empty(); }
    bool undo(Document& document, TileCache& tiles);
    bool redo(Document& document, TileCache& tiles);

    void clear();

    std::size_t undoCount() const { return undo_.size(); }
    std::size_t redoCount() const { return redo_.size(); }

private:
    std::vector<std::unique_ptr<Command>> undo_;
    std::vector<std::unique_ptr<Command>> redo_;
    std::vector<std::unique_ptr<Command>> macroChildren_;
    int macroDepth_ = 0;
};

} // namespace lc::core
