#pragma once

#include "core/ActiveStroke.h"
#include "core/Stroke.h"
#include "core/TileCache.h"
#include "render/ICanvasRenderer.h"

#include <QPixmap>

#include <memory>
#include <unordered_map>
#include <vector>

class QPainter;
class QWidget;

namespace lc::qt {

// Qt 位图 tile 缓存与矢量绘制的具体实现。
class QtCanvasRenderer final : public render::ICanvasRenderer {
public:
    explicit QtCanvasRenderer(QWidget* target);
    ~QtCanvasRenderer() override;

    void beginFrame(const core::Viewport& viewport, double pixelsPerContentUnit) override;
    void clear() override;
    void setTransparentBackground(bool transparent) override;
    void rebuildTile(
        const core::TileKey& tile,
        const std::vector<const core::Stroke*>& strokes) override;
    void drawTile(const core::TileKey& tile) override;
    void drawStroke(const core::Stroke& stroke) override;
    void drawActiveStroke(const core::ActiveStroke& stroke) override;
    void endFrame() override;

private:
    QPixmap buildTileImage(
        const core::TileKey& tile,
        const std::vector<const core::Stroke*>& strokes) const;
    void drawTileImage(const core::TileKey& tile, const QPixmap& pixmap);

    QWidget* target_ = nullptr;
    std::unique_ptr<QPainter> painter_;
    double rasterScale_ = 1.0;
    bool transparentBackground_ = false;
    std::unordered_map<core::TileKey, QPixmap, core::TileKeyHash> tiles_;
};

} // namespace lc::qt
