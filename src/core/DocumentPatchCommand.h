#pragma once

#include "core/Command.h"
#include "core/Stroke.h"

#include <cstddef>
#include <vector>

namespace lc::core {

// 一次范围替换：把文档 index 位置的 before 笔迹替换成 after 笔迹。
// 例如画笔 = 插入 1 条、线擦 = 删除整条、面积擦 = 替换成 0 到多条断笔、
// 清空 = 在 0 位置删除全部。命令按存储顺序 redo，按逆序 undo。
class DocumentPatchCommand final : public Command {
public:
    struct Operation {
        std::size_t index = 0;
        std::vector<Stroke> before;
        std::vector<Stroke> after;
    };

    void appendOperation(
        std::size_t index,
        std::vector<Stroke> before,
        std::vector<Stroke> after);

    bool empty() const { return operations_.empty(); }

    void redo(Document& document, TileCache& tiles) override;
    void undo(Document& document, TileCache& tiles) override;

private:
    std::vector<Operation> operations_;
};

} // namespace lc::core
