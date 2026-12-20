#pragma once

#include "core/Bounds.h"
#include "core/Stroke.h"
#include "core/Vec2.h"

#include <compare>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace lc::core {

constexpr int kTileSize = 256;

struct TileKey {
    int x = 0;
    int y = 0;

    friend bool operator==(const TileKey&, const TileKey&) = default;
    friend auto operator<=>(const TileKey&, const TileKey&) = default;
};

struct TileKeyHash {
    std::size_t operator()(const TileKey& key) const noexcept;
};

// 纯 C++ 的 tile 状态缓存：记录哪些 tile 被笔迹覆盖、哪些需要重建。
// 真正的位图由渲染器持有；本类不依赖 Qt，也不保存像素数据。
//
// 以后需要 LRU 淘汰时，可在这里增加 tile 集合查询 / 移除接口，
// 并在渲染器侧同步释放位图，不影响现有的调用方式。
class TileCache {
public:
    static TileKey tileFor(const Vec2& content);
    static Bounds tileContentBounds(const TileKey& tile);

    // 某个包围盒覆盖到的所有 tile。
    static std::vector<TileKey> tilesCovering(const Bounds& contentBounds);

    // 当前屏幕可见区域对应的所有候选 tile。
    static std::vector<TileKey> visibleTiles(const Bounds& visibleContentBounds);

    void markDirtyForBounds(const Bounds& contentBounds);
    void markDirtyForStroke(const Stroke& stroke);

    bool hasTile(const TileKey& tile) const;
    bool isDirty(const TileKey& tile) const;
    void markClean(const TileKey& tile);

    void invalidateAll();

    std::size_t entryCount() const { return entries_.size(); }

private:
    struct Entry {
        bool dirty = true;
    };

    std::unordered_map<TileKey, Entry, TileKeyHash> entries_;
};

} // namespace lc::core
