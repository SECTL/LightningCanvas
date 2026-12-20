#pragma once

#include "core/Bounds.h"
#include "core/Stroke.h"

#include <cstddef>
#include <unordered_map>
#include <vector>

namespace lc::core {

// 当前白板的已完成笔迹。阶段 1 只有一层、一页，后续阶段继续扩展。
class Document {
public:
    StrokeId allocateStrokeId();
    void addStroke(Stroke stroke);

    // 用 replacement 替换 [index, index + removeCount) 区间，保持其余笔迹顺序。
    // 撤销 / 重做和橡皮的差量命令都通过它改文档。
    bool replaceRange(std::size_t index, std::size_t removeCount, std::vector<Stroke> replacement);

    const std::vector<Stroke>& strokes() const { return strokes_; }
    const Stroke* findStroke(StrokeId id) const;

    // 当前用简单的 bbox 遍历（图片缓存重建时对单个 tile 调用），
    // 以后可替换成更复杂的 SpatialIndex，而调用方不变。
    std::vector<const Stroke*> strokesIntersecting(const Bounds& bounds) const;

private:
    void rebuildIndex();

    std::vector<Stroke> strokes_;
    std::unordered_map<StrokeId, std::size_t> index_;
    StrokeId nextId_ = 1;
};

} // namespace lc::core
