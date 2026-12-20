#include "core/TileCache.h"

#include <cmath>
#include <functional>
#include <limits>

namespace lc::core {

std::size_t TileKeyHash::operator()(const TileKey& key) const noexcept {
    const std::uint64_t x = static_cast<std::uint32_t>(key.x);
    const std::uint64_t y = static_cast<std::uint32_t>(key.y);
    const std::uint64_t combined = (x << 32) | y;
    return std::hash<std::uint64_t>{}(combined);
}

TileKey TileCache::tileFor(const Vec2& content) {
    return {
        static_cast<int>(std::floor(content.x / static_cast<double>(kTileSize))),
        static_cast<int>(std::floor(content.y / static_cast<double>(kTileSize))),
    };
}

Bounds TileCache::tileContentBounds(const TileKey& tile) {
    const double minX = static_cast<double>(tile.x) * kTileSize;
    const double minY = static_cast<double>(tile.y) * kTileSize;
    return {minX, minY, minX + kTileSize, minY + kTileSize};
}

std::vector<TileKey> TileCache::tilesCovering(const Bounds& contentBounds) {
    std::vector<TileKey> tiles;
    if (contentBounds.maxX < contentBounds.minX || contentBounds.maxY < contentBounds.minY) {
        return tiles;
    }

    const int minTileX = tileFor({contentBounds.minX, 0.0}).x;
    const int maxTileX = tileFor({contentBounds.maxX, 0.0}).x;
    const int minTileY = tileFor({0.0, contentBounds.minY}).y;
    const int maxTileY = tileFor({0.0, contentBounds.maxY}).y;

    const std::int64_t columns = static_cast<std::int64_t>(maxTileX) - minTileX + 1;
    const std::int64_t rows = static_cast<std::int64_t>(maxTileY) - minTileY + 1;
    // 防止异常的包围盒把内存直接撑爆；正常笔迹远达不到这个规模。
    constexpr std::int64_t kMaxTilesPerQuery = 1'000'000;
    if (columns <= 0 || rows <= 0 || columns * rows > kMaxTilesPerQuery) {
        return tiles;
    }

    tiles.reserve(static_cast<std::size_t>(columns * rows));
    for (int y = minTileY; y <= maxTileY; ++y) {
        for (int x = minTileX; x <= maxTileX; ++x) {
            tiles.push_back({x, y});
        }
    }
    return tiles;
}

std::vector<TileKey> TileCache::visibleTiles(const Bounds& visibleContentBounds) {
    return tilesCovering(visibleContentBounds);
}

void TileCache::markDirtyForBounds(const Bounds& contentBounds) {
    for (const TileKey& tile : tilesCovering(contentBounds)) {
        entries_[tile].dirty = true;
    }
}

void TileCache::markDirtyForStroke(const Stroke& stroke) {
    markDirtyForBounds(stroke.bbox);
}

bool TileCache::hasTile(const TileKey& tile) const {
    return entries_.find(tile) != entries_.end();
}

bool TileCache::isDirty(const TileKey& tile) const {
    const auto it = entries_.find(tile);
    return it != entries_.end() && it->second.dirty;
}

void TileCache::markClean(const TileKey& tile) {
    const auto it = entries_.find(tile);
    if (it != entries_.end()) {
        it->second.dirty = false;
    }
}

void TileCache::invalidateAll() {
    for (auto& [tile, entry] : entries_) {
        (void)tile;
        entry.dirty = true;
    }
}

} // namespace lc::core
