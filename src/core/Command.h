#pragma once

#include <memory>
#include <vector>

namespace lc::core {

class Document;
class TileCache;

// 撤销 / 重做命令只包含“差量”：被移除和插入的笔迹，不保存整份文档快照。
class Command {
public:
    virtual ~Command() = default;
    virtual void redo(Document& document, TileCache& tiles) = 0;
    virtual void undo(Document& document, TileCache& tiles) = 0;
};

// 把一次拖拽中的多个细小命令合并成一个用户可见的撤销步骤。
class CompositeCommand final : public Command {
public:
    explicit CompositeCommand(std::vector<std::unique_ptr<Command>> commands);

    void redo(Document& document, TileCache& tiles) override;
    void undo(Document& document, TileCache& tiles) override;

    bool empty() const { return commands_.empty(); }

private:
    std::vector<std::unique_ptr<Command>> commands_;
};

} // namespace lc::core
