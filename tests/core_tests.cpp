#include "core/ActiveStroke.h"
#include "core/Bounds.h"
#include "core/CanvasController.h"
#include "core/DocumentPatchCommand.h"
#include "core/Document.h"
#include "core/Eraser.h"
#include "core/Inertia.h"
#include "core/TileCache.h"
#include "core/Tool.h"
#include "core/Transform2D.h"
#include "core/TwoFingerGesture.h"
#include "core/UndoStack.h"
#include "core/VelocityTracker.h"
#include "core/Viewport.h"

#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <memory>
#include <numbers>
#include <utility>
#include <vector>

namespace {

int gChecks = 0;
int gFailures = 0;

#define CHECK(...)                                                                      \
    do {                                                                                \
        ++gChecks;                                                                      \
        if (!(__VA_ARGS__)) {                                                           \
            ++gFailures;                                                                \
            std::cerr << __FILE__ << ':' << __LINE__                                    \
                      << ": CHECK failed: " #__VA_ARGS__ << '\n';                       \
        }                                                                               \
    } while (false)

bool nearValue(double a, double b, double epsilon = 1e-6) {
    return std::abs(a - b) <= epsilon;
}

bool nearVec(const lc::core::Vec2& a, const lc::core::Vec2& b, double epsilon = 1e-6) {
    return nearValue(a.x, b.x, epsilon) && nearValue(a.y, b.y, epsilon);
}

using namespace lc::core;

PointerEvent mouseEvent(PointerPhase phase, const Vec2& position, double timeSeconds) {
    PointerEvent event;
    event.id = 0;
    event.phase = phase;
    event.position = position;
    event.pressure = 1.0f;
    event.timeSeconds = timeSeconds;
    event.kind = PointerKind::Mouse;
    return event;
}

PointerEvent touchEvent(
    PointerId id,
    PointerPhase phase,
    const Vec2& position,
    double timeSeconds) {
    PointerEvent event;
    event.id = id;
    event.phase = phase;
    event.position = position;
    event.pressure = 1.0f;
    event.timeSeconds = timeSeconds;
    event.kind = PointerKind::Touch;
    return event;
}

Stroke makeStroke(StrokeId id, std::initializer_list<Point> points) {
    Stroke stroke;
    stroke.id = id;
    stroke.points = points;
    stroke.bbox = strokeBounds(stroke.points, stroke.brush);
    return stroke;
}

std::vector<Vec2> horizontalPoints(double fromX, double toX, double step, double y) {
    std::vector<Vec2> points;
    const int count = static_cast<int>((toX - fromX) / step);
    points.reserve(static_cast<std::size_t>(count + 1));
    for (int i = 0; i <= count; ++i) {
        points.push_back({fromX + i * step, y});
    }
    return points;
}

void drawMouseStroke(CanvasController& controller, const std::vector<Vec2>& points, double startTime) {
    controller.handlePointerDown(mouseEvent(PointerPhase::Down, points.front(), startTime));
    for (std::size_t i = 1; i < points.size(); ++i) {
        controller.handlePointerMove(
            mouseEvent(PointerPhase::Move, points[i], startTime + 0.001 * static_cast<double>(i)));
    }
    controller.handlePointerUp(
        mouseEvent(
            PointerPhase::Up,
            points.back(),
            startTime + 0.001 * static_cast<double>(points.size())));
}

void dragMouse(CanvasController& controller, const Vec2& from, const Vec2& to, double startTime) {
    controller.handlePointerDown(mouseEvent(PointerPhase::Down, from, startTime));
    controller.handlePointerMove(mouseEvent(PointerPhase::Move, to, startTime + 0.01));
    controller.handlePointerUp(mouseEvent(PointerPhase::Up, to, startTime + 0.02));
}

void testTransform2D() {
    Transform2D transform;
    const Vec2 anchor{320.0, 240.0};
    const Vec2 contentAtAnchor = transform.inverseMap(anchor);

    CHECK(transform.zoomAt(anchor, 2.0));
    CHECK(nearValue(transform.scale(), 2.0));
    CHECK(nearVec(transform.map(contentAtAnchor), anchor));

    CHECK(transform.rotateAt(anchor, std::numbers::pi / 2.0));
    CHECK(nearValue(transform.rotation(), std::numbers::pi / 2.0));
    CHECK(nearVec(transform.map(contentAtAnchor), anchor));

    transform.panBy({15.0, -5.0});
    const Vec2 content{37.5, -12.25};
    CHECK(nearVec(transform.inverseMap(transform.map(content)), content));
    CHECK(nearVec(transform.map(transform.inverseMap(anchor)), anchor));

    const Transform2D rotated = transform;
    CHECK(rotated.scale() == transform.scale());

    for (int i = 0; i < 20; ++i) {
        transform.zoomAt(anchor, 2.0);
    }
    CHECK(nearValue(transform.scale(), Transform2D::kMaxScale));

    for (int i = 0; i < 40; ++i) {
        transform.zoomAt(anchor, 0.5);
    }
    CHECK(nearValue(transform.scale(), Transform2D::kMinScale));

    transform.reset();
    CHECK(nearValue(transform.scale(), 1.0));
    CHECK(nearValue(transform.rotation(), 0.0));
    CHECK(nearVec(transform.translation(), {}));
}

void testActiveStrokeChunking() {
    Brush brush;
    brush.width = 4.0;
    ActiveStroke active(7, 3, brush, 1000);

    CHECK(active.empty());
    CHECK(active.pointCount() == 0);
    CHECK(active.chunkCount() == 0);

    for (int i = 0; i < 600; ++i) {
        Point point;
        point.x = i * 0.5;
        point.y = i * 0.25;
        point.pressure = 0.5f;
        point.timeMs = static_cast<std::uint32_t>(i);
        active.append(point);
    }

    CHECK(!active.empty());
    CHECK(active.pointCount() == 600);
    CHECK(active.chunkCount() == 3);

    const Stroke stroke = active.finish();
    CHECK(stroke.id == 7);
    CHECK(stroke.layerId == 3);
    CHECK(stroke.startTimeMs == 1000);
    CHECK(stroke.points.size() == 600);
    CHECK(nearValue(stroke.points[256].x, 128.0));
    CHECK(nearValue(stroke.points[599].y, 149.75));
    CHECK(stroke.points[500].timeMs == 500);
    CHECK(stroke.bbox.minX <= -3.0);
    CHECK(nearValue(stroke.bbox.minX, -3.0));
    CHECK(nearValue(stroke.bbox.maxX, 299.5 + 3.0));
    CHECK(nearValue(stroke.bbox.maxY, 149.75 + 3.0));

    // finish() 不破坏活跃笔迹，活跃数据仍然保持分块。
    CHECK(active.pointCount() == 600);
    CHECK(active.chunkCount() == 3);
}

void testVelocityTracker() {
    VelocityTracker tracker;
    CHECK(nearVec(tracker.velocity(0.0), {}));

    tracker.addSample({0.0, 0.0}, 0.0);
    CHECK(nearVec(tracker.velocity(0.01), {}));
    tracker.addSample({10.0, 0.0}, 0.02);
    tracker.addSample({30.0, 0.0}, 0.04);

    const Vec2 velocity = tracker.velocity(0.045);
    CHECK(nearValue(velocity.x, 750.0, 1.0));
    CHECK(nearValue(velocity.y, 0.0, 1e-6));

    // 停顿一段时间后松手，不应再产生甩动速度。
    CHECK(nearVec(tracker.velocity(0.2), {}));

    tracker.reset();
    tracker.addSample({0.0, 0.0}, 0.0);
    tracker.addSample({10.0, 0.0}, 0.1);
    tracker.addSample({20.0, 0.0}, 0.2);
    CHECK(nearValue(tracker.velocity(0.205).x, 100.0, 1.0));
}

void testInertia() {
    Inertia inertia;
    CHECK(nearValue(inertia.damping(), Inertia::kDefaultDamping));

    inertia.start({10.0, 0.0});
    CHECK(!inertia.active());
    CHECK(nearVec(inertia.advance(0.016), {}));

    inertia.start({1000.0, 0.0});
    CHECK(inertia.active());

    double totalDistance = 0.0;
    int steps = 0;
    while (inertia.active() && steps < 1000) {
        const Vec2 delta = inertia.advance(1.0 / 60.0);
        totalDistance += delta.x;
        ++steps;
    }
    CHECK(!inertia.active());
    CHECK(steps > 0);
    CHECK(steps < 200);
    // 解析积分下，滑行总距离约为 (v0 - vStop) / damping。
    CHECK(totalDistance > 218.0);
    CHECK(totalDistance < 222.5);
    CHECK(nearVec(inertia.velocity(), {}, 1e-6));

    inertia.start({1000.0, 0.0});
    inertia.stop();
    CHECK(!inertia.active());
    CHECK(nearVec(inertia.advance(0.016), {}));

    inertia.start({5000.0, 0.0});
    inertia.setDamping(2.0);
    CHECK(nearValue(inertia.damping(), 2.0));
    const Vec2 first = inertia.advance(0.5);
    CHECK(first.x > 0.0);
    CHECK(inertia.active());
    CHECK(inertia.velocity().x > 0.0);
}

void testTileMathAndDirtyState() {
    CHECK(TileCache::tileFor({0.0, 0.0}) == TileKey{0, 0});
    CHECK(TileCache::tileFor({255.9, 255.9}) == TileKey{0, 0});
    CHECK(TileCache::tileFor({256.0, -0.1}) == TileKey{1, -1});
    CHECK(TileCache::tileFor({-1.0, -256.0}) == TileKey{-1, -1});

    const Bounds tileBounds = TileCache::tileContentBounds({1, -1});
    CHECK(nearValue(tileBounds.minX, 256.0));
    CHECK(nearValue(tileBounds.minY, -256.0));
    CHECK(nearValue(tileBounds.maxX, 512.0));
    CHECK(nearValue(tileBounds.maxY, 0.0));

    const std::vector<TileKey> singleTile = TileCache::tilesCovering({10.0, 10.0, 20.0, 20.0});
    CHECK(singleTile.size() == 1);
    CHECK(singleTile.front() == TileKey{0, 0});

    TileCache cache;
    Stroke stroke;
    stroke.brush.width = 4.0;
    stroke.points = {{256.0, 100.0, 1.0f, 0}, {270.0, 100.0, 1.0f, 10}};
    stroke.bbox = strokeBounds(stroke.points, stroke.brush);

    cache.markDirtyForStroke(stroke);
    CHECK(cache.entryCount() == 2);
    CHECK(cache.hasTile({0, 0}));
    CHECK(cache.hasTile({1, 0}));
    CHECK(cache.isDirty({0, 0}));
    CHECK(cache.isDirty({1, 0}));

    cache.markClean({0, 0});
    CHECK(!cache.isDirty({0, 0}));
    cache.invalidateAll();
    CHECK(cache.isDirty({0, 0}));
    CHECK(cache.isDirty({1, 0}));
}

void testDocumentReplaceRange() {
    Document document;
    document.addStroke(makeStroke(1, {{0.0, 0.0, 1.0f, 0}}));
    document.addStroke(makeStroke(2, {{1.0, 0.0, 1.0f, 0}}));
    document.addStroke(makeStroke(3, {{2.0, 0.0, 1.0f, 0}}));

    std::vector<Stroke> replacement;
    replacement.push_back(makeStroke(10, {{10.0, 0.0, 1.0f, 0}}));
    replacement.push_back(makeStroke(11, {{11.0, 0.0, 1.0f, 0}}));
    CHECK(document.replaceRange(1, 1, std::move(replacement)));

    CHECK(document.strokes().size() == 4);
    CHECK(document.strokes()[0].id == 1);
    CHECK(document.strokes()[1].id == 10);
    CHECK(document.strokes()[2].id == 11);
    CHECK(document.strokes()[3].id == 3);
    CHECK(document.findStroke(2) == nullptr);
    CHECK(document.findStroke(10) != nullptr);
    CHECK(document.findStroke(11) != nullptr);
    CHECK(document.findStroke(3) != nullptr);

    CHECK(!document.replaceRange(5, 0, {}));
    CHECK(!document.replaceRange(0, 99, {}));
    CHECK(document.strokes().size() == 4);

    Document emptyDocument;
    CHECK(emptyDocument.replaceRange(0, 0, {makeStroke(20, {{0.0, 0.0, 1.0f, 0}})}));
    CHECK(emptyDocument.strokes().size() == 1);
    CHECK(emptyDocument.strokes().front().id == 20);
}

std::unique_ptr<Command> addStrokeCommand(const Document& document, Stroke stroke) {
    auto command = std::make_unique<DocumentPatchCommand>();
    command->appendOperation(document.strokes().size(), {}, {std::move(stroke)});
    return command;
}

void testUndoStack() {
    Document document;
    TileCache tiles;
    UndoStack stack;

    stack.execute(addStrokeCommand(document, makeStroke(1, {{0.0, 0.0, 1.0f, 0}})), document, tiles);
    stack.execute(addStrokeCommand(document, makeStroke(2, {{1.0, 0.0, 1.0f, 0}})), document, tiles);
    CHECK(document.strokes().size() == 2);
    CHECK(stack.canUndo());
    CHECK(!stack.canRedo());

    CHECK(stack.undo(document, tiles));
    CHECK(document.strokes().size() == 1);
    CHECK(document.strokes().front().id == 1);
    CHECK(stack.canRedo());

    // 撤销后执行新动作，必须清掉可重做分支。
    stack.execute(addStrokeCommand(document, makeStroke(3, {{2.0, 0.0, 1.0f, 0}})), document, tiles);
    CHECK(document.strokes().size() == 2);
    CHECK(document.strokes()[1].id == 3);
    CHECK(!stack.canRedo());
    CHECK(stack.redoCount() == 0);

    CHECK(stack.undo(document, tiles));
    CHECK(stack.undo(document, tiles));
    CHECK(document.strokes().empty());
    CHECK(!stack.undo(document, tiles));

    CHECK(stack.redo(document, tiles));
    CHECK(stack.redo(document, tiles));
    CHECK(document.strokes().size() == 2);
    CHECK(document.strokes()[1].id == 3);

    // 宏：内部多个命令立即生效，但只占一个撤销步骤。
    Document macroDocument;
    TileCache macroTiles;
    UndoStack macroStack;
    macroStack.beginMacro();
    CHECK(macroStack.macroActive());
    macroStack.execute(
        addStrokeCommand(macroDocument, makeStroke(4, {{4.0, 0.0, 1.0f, 0}})),
        macroDocument,
        macroTiles);
    macroStack.execute(
        addStrokeCommand(macroDocument, makeStroke(5, {{5.0, 0.0, 1.0f, 0}})),
        macroDocument,
        macroTiles);
    CHECK(macroDocument.strokes().size() == 2);
    CHECK(!macroStack.undo(macroDocument, macroTiles));
    macroStack.endMacro();
    CHECK(!macroStack.macroActive());
    CHECK(macroStack.undoCount() == 1);
    CHECK(macroStack.undo(macroDocument, macroTiles));
    CHECK(macroDocument.strokes().empty());
    CHECK(macroStack.redo(macroDocument, macroTiles));
    CHECK(macroDocument.strokes().size() == 2);

    // 空宏不改变可重做分支。
    Document redoDocument;
    TileCache redoTiles;
    UndoStack redoStack;
    redoStack.execute(
        addStrokeCommand(redoDocument, makeStroke(6, {{6.0, 0.0, 1.0f, 0}})),
        redoDocument,
        redoTiles);
    CHECK(redoStack.undo(redoDocument, redoTiles));
    CHECK(redoStack.canRedo());
    redoStack.beginMacro();
    redoStack.endMacro();
    CHECK(redoStack.canRedo());
}

void testEraserArea() {
    const Transform2D identity;

    Stroke stroke = makeStroke(7, {});
    stroke.layerId = 2;
    stroke.brush.width = 2.0;
    stroke.startTimeMs = 42;
    for (int i = 0; i <= 10; ++i) {
        stroke.points.push_back({static_cast<double>(i), 0.0, 1.0f, static_cast<std::uint32_t>(i)});
    }
    stroke.bbox = strokeBounds(stroke.points, stroke.brush);

    const AreaEraseResult single = Eraser::eraseArea(
        stroke,
        identity,
        {5.0, 0.0},
        {5.0, 0.0},
        2.0);
    CHECK(single.changed);
    CHECK(single.pieces.size() == 2);
    CHECK(single.pieces[0].id == 0);
    CHECK(single.pieces[0].points.size() == 5);
    CHECK(nearValue(single.pieces[0].points.front().x, 0.0));
    CHECK(nearValue(single.pieces[0].points.back().x, 4.0));
    CHECK(single.pieces[1].points.size() == 5);
    CHECK(nearValue(single.pieces[1].points.front().x, 6.0));
    CHECK(nearValue(single.pieces[1].points.back().x, 10.0));
    CHECK(single.pieces[0].layerId == 2);
    CHECK(single.pieces[0].startTimeMs == 42);
    CHECK(nearValue(single.pieces[0].brush.width, 2.0));
    CHECK(nearValue(single.pieces[0].bbox.minX, -2.0));
    CHECK(nearValue(single.pieces[0].bbox.maxX, 6.0));

    const AreaEraseResult untouched = Eraser::eraseArea(
        stroke,
        identity,
        {5.0, 10.0},
        {5.0, 10.0},
        2.0);
    CHECK(!untouched.changed);
    CHECK(untouched.pieces.empty());

    // 黑板擦图片是竖长矩形（38 x 56）：粗细 = 2 时，高度方向能碰到 y = 1.2，
    // 但碰不到 y = 1.6；旧的正方形足迹（半高 1）会漏掉 y = 1.2。
    const AreaEraseResult portraitInside = Eraser::eraseArea(
        makeStroke(20, {{0.0, 1.2, 1.0f, 0}}),
        identity,
        {0.0, 0.0},
        {0.0, 0.0},
        2.0);
    CHECK(portraitInside.changed);
    CHECK(portraitInside.pieces.empty());

    const AreaEraseResult portraitOutside = Eraser::eraseArea(
        makeStroke(21, {{0.0, 1.6, 1.0f, 0}}),
        identity,
        {0.0, 0.0},
        {0.0, 0.0},
        2.0);
    CHECK(!portraitOutside.changed);

    // 图标四角是圆角：旧矩形会擦到的 (0.98, 1.46) 在圆角外的空白处，不应命中。
    const AreaEraseResult roundedCornerOutside = Eraser::eraseArea(
        makeStroke(22, {{0.98, 1.46, 1.0f, 0}}),
        identity,
        {0.0, 0.0},
        {0.0, 0.0},
        2.0);
    CHECK(!roundedCornerOutside.changed);

    const AreaEraseResult roundedCornerInside = Eraser::eraseArea(
        makeStroke(23, {{0.8, 1.3, 1.0f, 0}}),
        identity,
        {0.0, 0.0},
        {0.0, 0.0},
        2.0);
    CHECK(roundedCornerInside.changed);

    // 只有两个采样点的稀疏笔迹：几何裁剪仍然要在 x=4/6 处切断，
    // 而不是因为原采样点都不在擦除范围内就整条留下。
    const AreaEraseResult sparse = Eraser::eraseArea(
        makeStroke(24, {{0.0, 0.0, 1.0f, 0}, {10.0, 0.0, 1.0f, 100}}),
        identity,
        {5.0, 0.0},
        {5.0, 0.0},
        2.0);
    CHECK(sparse.changed);
    CHECK(sparse.pieces.size() == 2);
    if (sparse.pieces.size() == 2) {
        CHECK(sparse.pieces[0].points.size() == 2);
        CHECK(nearValue(sparse.pieces[0].points.back().x, 4.0));
        CHECK(sparse.pieces[1].points.size() == 2);
        CHECK(nearValue(sparse.pieces[1].points.front().x, 6.0));
    }

    // 擦除区域扫过 x=7..31，笔迹只保留 x=0..7 这一段。
    const AreaEraseResult swept = Eraser::eraseArea(
        stroke,
        identity,
        {8.0, 0.0},
        {30.0, 0.0},
        2.0);
    CHECK(swept.changed);
    CHECK(swept.pieces.size() == 1);
    CHECK(swept.pieces[0].points.size() == 8);
    CHECK(nearValue(swept.pieces[0].points.back().x, 7.0));

    // 橡皮宽度和命中判定在屏幕空间：放大 2 倍后，同一个屏幕大小的橡皮
    // 只覆盖更少的内容点（内容 0、1、2 -> 屏幕 0、2、4，只擦掉内容 1）。
    Stroke scaledStroke = makeStroke(8, {});
    scaledStroke.points = {{0.0, 0.0, 1.0f, 0}, {1.0, 0.0, 1.0f, 0}, {2.0, 0.0, 1.0f, 0}};
    scaledStroke.bbox = strokeBounds(scaledStroke.points, scaledStroke.brush);
    Transform2D zoomed;
    CHECK(zoomed.zoomAt({0.0, 0.0}, 2.0));
    const AreaEraseResult scaled = Eraser::eraseArea(
        scaledStroke,
        zoomed,
        {2.0, 0.0},
        {2.0, 0.0},
        2.0);
    CHECK(scaled.changed);
    CHECK(scaled.pieces.size() == 2);
    CHECK(scaled.pieces[0].points.size() == 2);
    CHECK(scaled.pieces[1].points.size() == 2);
    CHECK(nearValue(scaled.pieces[0].points.front().x, 0.0));
    CHECK(nearValue(scaled.pieces[0].points.back().x, 0.5));
    CHECK(nearValue(scaled.pieces[1].points.front().x, 1.5));
    CHECK(nearValue(scaled.pieces[1].points.back().x, 2.0));

    // 旋转 90° 后：内容 (0,0)、(1,0)、(2,0) 映射到屏幕 (0,0)、(0,1)、(0,2)，
    // 屏幕上的矩形仍然保持屏幕方向，只擦掉中间那个点。
    Transform2D rotated;
    CHECK(rotated.rotateAt({0.0, 0.0}, std::numbers::pi / 2.0));
    const AreaEraseResult rotatedResult = Eraser::eraseArea(
        scaledStroke,
        rotated,
        {0.0, 1.0},
        {0.0, 1.0},
        1.0);
    CHECK(rotatedResult.changed);
    CHECK(rotatedResult.pieces.size() == 2);
    if (rotatedResult.pieces.size() == 2) {
        CHECK(rotatedResult.pieces[0].points.size() == 2);
        CHECK(rotatedResult.pieces[1].points.size() == 2);
        CHECK(nearValue(rotatedResult.pieces[0].points.front().x, 0.0));
        CHECK(nearValue(rotatedResult.pieces[0].points.back().x, 0.263158, 1e-5));
        CHECK(nearValue(rotatedResult.pieces[1].points.front().x, 1.736842, 1e-5));
        CHECK(nearValue(rotatedResult.pieces[1].points.back().x, 2.0));
    }
}

void testEraserLine() {
    const Transform2D identity;
    Stroke stroke = makeStroke(1, {{0.0, 0.0, 1.0f, 0}, {10.0, 0.0, 1.0f, 0}});

    // 线擦只认指针尖端：默认笔宽 3，在 1x 下可见墨迹半径是 1.5。
    CHECK(!Eraser::lineHitsStroke(stroke, identity, {5.0, 5.0}, {5.0, 9.0}));
    CHECK(Eraser::lineHitsStroke(stroke, identity, {5.0, -5.0}, {5.0, 5.0}));
    CHECK(Eraser::lineHitsStroke(stroke, identity, {5.0, 1.5}, {5.0, 1.5}));
    CHECK(!Eraser::lineHitsStroke(stroke, identity, {5.0, 1.6}, {5.0, 1.6}));

    // 指针尖端不需要正好碰到采样点；只要碰到连接两个点的线段就算命中整条笔迹。
    Stroke twoPoints = makeStroke(2, {{0.0, 0.0, 1.0f, 0}, {10.0, 0.0, 1.0f, 0}});
    CHECK(Eraser::lineHitsStroke(twoPoints, identity, {5.0, -5.0}, {5.0, 5.0}));

    Stroke dot = makeStroke(3, {{5.0, 0.0, 1.0f, 0}});
    CHECK(!Eraser::lineHitsStroke(dot, identity, {5.0, 2.0}, {5.0, 4.0}));
    CHECK(Eraser::lineHitsStroke(dot, identity, {5.0, 1.4}, {5.0, 1.4}));
    CHECK(!Eraser::lineHitsStroke(dot, identity, {5.0, 1.6}, {5.0, 1.6}));

    Transform2D zoomed;
    CHECK(zoomed.zoomAt({0.0, 0.0}, 2.0));
    Stroke scaledDot = makeStroke(4, {{5.0, 0.0, 1.0f, 0}});
    CHECK(Eraser::lineHitsStroke(scaledDot, zoomed, {10.0, 0.0}, {10.0, 0.0}));
    CHECK(Eraser::lineHitsStroke(scaledDot, zoomed, {12.5, 0.0}, {12.5, 0.0}));
    CHECK(!Eraser::lineHitsStroke(scaledDot, zoomed, {13.5, 0.0}, {13.5, 0.0}));
    CHECK(!Eraser::lineHitsStroke(scaledDot, zoomed, {5.0, 0.0}, {5.0, 0.0}));

    Transform2D rotated;
    CHECK(rotated.rotateAt({0.0, 0.0}, std::numbers::pi / 2.0));
    CHECK(Eraser::lineHitsStroke(stroke, rotated, {0.0, 5.0}, {0.0, 5.0}));
    CHECK(Eraser::lineHitsStroke(stroke, rotated, {1.4, 5.0}, {1.4, 5.0}));
    CHECK(!Eraser::lineHitsStroke(stroke, rotated, {1.6, 5.0}, {1.6, 5.0}));
    CHECK(!Eraser::lineHitsStroke(stroke, rotated, {5.0, 5.0}, {5.0, 5.0}));
}

void testTwoFingerGesture() {
    Viewport viewport;
    viewport.setScreenSize(1000.0, 800.0);

    TwoFingerGesture gesture;
    gesture.begin({100.0, 100.0}, {200.0, 100.0}, 0.0);
    TwoFingerGesture::UpdateResult result =
        gesture.update({150.0, 140.0}, {250.0, 140.0}, viewport, 0.016);
    CHECK(result.panChanged);
    CHECK(!result.scaleChanged);
    CHECK(!result.rotationChanged);
    CHECK(nearVec(viewport.transform().translation(), {50.0, 40.0}));

    Viewport pinchViewport;
    pinchViewport.setScreenSize(1000.0, 800.0);
    TwoFingerGesture pinch;
    pinch.begin({100.0, 100.0}, {200.0, 100.0}, 0.0);
    const Vec2 contentAtCenter = pinchViewport.transform().inverseMap({150.0, 100.0});
    result = pinch.update({50.0, 100.0}, {250.0, 100.0}, pinchViewport, 0.016);
    CHECK(result.scaleChanged);
    CHECK(!result.rotationChanged);
    CHECK(nearValue(pinchViewport.transform().scale(), 2.0));
    CHECK(nearVec(pinchViewport.transform().map(contentAtCenter), {150.0, 100.0}));

    Viewport rotateViewport;
    rotateViewport.setScreenSize(1000.0, 800.0);
    TwoFingerGesture rotate;
    rotate.begin({100.0, 100.0}, {200.0, 100.0}, 0.0);
    const Vec2 contentAtRotateCenter = rotateViewport.transform().inverseMap({150.0, 100.0});
    result = rotate.update({150.0, 50.0}, {150.0, 150.0}, rotateViewport, 0.016);
    CHECK(result.rotationChanged);
    CHECK(nearValue(rotateViewport.transform().rotation(), std::numbers::pi / 2.0));
    CHECK(nearVec(rotateViewport.transform().map(contentAtRotateCenter), {150.0, 100.0}));

    Viewport velocityViewport;
    velocityViewport.setScreenSize(1000.0, 800.0);
    TwoFingerGesture flick;
    flick.begin({0.0, 0.0}, {100.0, 0.0}, 0.0);
    flick.update({20.0, 0.0}, {120.0, 0.0}, velocityViewport, 0.016);
    flick.update({40.0, 0.0}, {140.0, 0.0}, velocityViewport, 0.032);
    const Vec2 releaseVelocity = flick.end(0.036);
    CHECK(nearValue(releaseVelocity.x, 1250.0, 1.0));
    CHECK(!flick.active());
}

void testTwoFingerGestureVerticalSnap() {
    const auto snap = TwoFingerGesture::PanConstraint::SnapVerticalWithin10Degrees;

    // 位移不足 8 像素时不判定方向，先攒着；超过阈值后一次补上，且只保留竖直分量。
    Viewport pendingViewport;
    pendingViewport.setScreenSize(1000.0, 800.0);
    TwoFingerGesture pending;
    pending.begin({100.0, 100.0}, {200.0, 100.0}, 0.0, snap);
    TwoFingerGesture::UpdateResult result =
        pending.update({102.0, 105.0}, {202.0, 105.0}, pendingViewport, 0.016);
    CHECK(!result.panChanged);
    CHECK(nearVec(pendingViewport.transform().translation(), {}));

    result = pending.update({103.0, 130.0}, {203.0, 130.0}, pendingViewport, 0.032);
    CHECK(result.panChanged);
    CHECK(nearVec(pendingViewport.transform().translation(), {0.0, 30.0}));

    // 锁定后即使后续移动带明显横向分量，仍然只上下移动。
    result = pending.update({123.0, 150.0}, {223.0, 150.0}, pendingViewport, 0.048);
    CHECK(result.panChanged);
    CHECK(nearVec(pendingViewport.transform().translation(), {0.0, 50.0}));

    // 竖直锁定后的松手速度去掉横向分量，惯性只沿竖直方向。
    const Vec2 verticalRelease = pending.end(0.052);
    CHECK(nearValue(verticalRelease.x, 0.0));
    CHECK(verticalRelease.y > 0.0);

    // 同样接近竖直的移动，在 Free 策略下保持自由二维平移。
    Viewport freeViewport;
    freeViewport.setScreenSize(1000.0, 800.0);
    TwoFingerGesture freeGesture;
    freeGesture.begin({100.0, 100.0}, {200.0, 100.0}, 0.0);
    result = freeGesture.update({103.0, 130.0}, {203.0, 130.0}, freeViewport, 0.016);
    CHECK(result.panChanged);
    CHECK(nearVec(freeViewport.transform().translation(), {3.0, 30.0}));

    // 10 度边界：以内锁竖直，以外保持自由。
    const double halfAngle = 10.0 * std::numbers::pi / 180.0;
    const double insideX = std::tan(halfAngle) * 100.0 - 0.1;
    const double outsideX = std::tan(halfAngle) * 100.0 + 0.1;

    Viewport insideViewport;
    insideViewport.setScreenSize(1000.0, 800.0);
    TwoFingerGesture inside;
    inside.begin({100.0, 100.0}, {200.0, 100.0}, 0.0, snap);
    result = inside.update(
        {100.0 + insideX, 200.0},
        {200.0 + insideX, 200.0},
        insideViewport,
        0.016);
    CHECK(result.panChanged);
    CHECK(nearVec(insideViewport.transform().translation(), {0.0, 100.0}));

    Viewport outsideViewport;
    outsideViewport.setScreenSize(1000.0, 800.0);
    TwoFingerGesture outside;
    outside.begin({100.0, 100.0}, {200.0, 100.0}, 0.0, snap);
    result = outside.update(
        {100.0 + outsideX, 200.0},
        {200.0 + outsideX, 200.0},
        outsideViewport,
        0.016);
    CHECK(result.panChanged);
    CHECK(nearVec(outsideViewport.transform().translation(), {outsideX, 100.0}));

    // 向下滑动同样适用；极短且方向未定的手势既不平移也不产生惯性。
    Viewport downViewport;
    downViewport.setScreenSize(1000.0, 800.0);
    TwoFingerGesture down;
    down.begin({100.0, 100.0}, {200.0, 100.0}, 0.0, snap);
    result = down.update({96.0, 60.0}, {196.0, 60.0}, downViewport, 0.016);
    CHECK(result.panChanged);
    CHECK(nearVec(downViewport.transform().translation(), {0.0, -40.0}));

    Viewport shortViewport;
    shortViewport.setScreenSize(1000.0, 800.0);
    TwoFingerGesture shortGesture;
    shortGesture.begin({100.0, 100.0}, {200.0, 100.0}, 0.0, snap);
    result = shortGesture.update({102.0, 105.0}, {202.0, 105.0}, shortViewport, 0.016);
    CHECK(!result.panChanged);
    CHECK(nearVec(shortGesture.end(0.020), {}));
}

void testControllerDrawing() {
    CanvasController controller;
    controller.setViewportSize(1000.0, 800.0);

    controller.handlePointerDown(mouseEvent(PointerPhase::Down, {100.0, 100.0}, 1.0));
    CHECK(controller.activeStrokes().size() == 1);
    controller.handlePointerMove(mouseEvent(PointerPhase::Move, {110.0, 120.0}, 1.01));
    controller.handlePointerMove(mouseEvent(PointerPhase::Move, {130.0, 140.0}, 1.02));
    controller.handlePointerUp(mouseEvent(PointerPhase::Up, {130.0, 140.0}, 1.03));

    CHECK(controller.activeStrokes().empty());
    CHECK(controller.document().strokes().size() == 1);
    const Stroke& stroke = controller.document().strokes().front();
    // 抬笔只负责结束笔迹；最后一个移动事件的位置就是终点。
    CHECK(stroke.points.size() == 3);
    CHECK(stroke.startTimeMs == 1000);
    CHECK(stroke.points[0].timeMs == 0);
    CHECK(stroke.points[1].timeMs == 10);
    CHECK(stroke.points[2].timeMs == 20);
    CHECK(nearValue(stroke.bbox.minX, 97.5));
    CHECK(nearValue(stroke.bbox.maxX, 132.5));
    CHECK(nearValue(stroke.bbox.maxY, 142.5));

    CHECK(controller.tileCache().hasTile({0, 0}));
    CHECK(controller.tileCache().isDirty({0, 0}));
    controller.markTileClean({0, 0});
    CHECK(!controller.tileCache().isDirty({0, 0}));

    controller.handlePointerDown(mouseEvent(PointerPhase::Down, {50.0, 50.0}, 2.0));
    controller.handlePointerUp(mouseEvent(PointerPhase::Up, {50.0, 50.0}, 2.01));
    CHECK(controller.document().strokes().size() == 2);
    CHECK(controller.tileCache().isDirty({0, 0}));
    CHECK(controller.useTileCache());
}

void testControllerInertiaAndStop() {
    CanvasController controller;
    controller.setViewportSize(1000.0, 800.0);

    controller.startInertia({600.0, 0.0});
    CHECK(controller.inertiaActive());
    const Vec2 before = controller.viewport().transform().translation();
    controller.advanceInertia(1.0 / 60.0);
    const Vec2 after = controller.viewport().transform().translation();
    CHECK(after.x > before.x + 5.0);
    CHECK(nearValue(after.y, before.y));
    CHECK(controller.inertiaActive());

    // 按下立即停止惯性，但这一下不落笔。
    controller.handlePointerDown(mouseEvent(PointerPhase::Down, {200.0, 200.0}, 0.0));
    CHECK(!controller.inertiaActive());
    CHECK(controller.activeStrokes().empty());
    controller.handlePointerUp(mouseEvent(PointerPhase::Up, {200.0, 200.0}, 0.01));
    CHECK(controller.document().strokes().empty());

    // 再一次按下则可以正常画。
    controller.handlePointerDown(mouseEvent(PointerPhase::Down, {200.0, 200.0}, 0.02));
    controller.handlePointerUp(mouseEvent(PointerPhase::Up, {200.0, 200.0}, 0.03));
    CHECK(controller.document().strokes().size() == 1);

    // 触摸按下同样立即停止惯性，且不会留下点。
    controller.startInertia({600.0, 0.0});
    CHECK(controller.inertiaActive());
    controller.handlePointerDown(touchEvent(1, PointerPhase::Down, {300.0, 300.0}, 0.1));
    CHECK(!controller.inertiaActive());
    CHECK(controller.activeStrokes().empty());
    controller.handlePointerUp(touchEvent(1, PointerPhase::Up, {300.0, 300.0}, 0.11));
    CHECK(controller.document().strokes().size() == 1);
}

void testControllerTwoFingerScaleAndTileInvalidation() {
    CanvasController controller;
    controller.setViewportSize(1000.0, 800.0);

    controller.handlePointerDown(mouseEvent(PointerPhase::Down, {100.0, 100.0}, 0.0));
    controller.handlePointerUp(mouseEvent(PointerPhase::Up, {100.0, 100.0}, 0.01));
    CHECK(controller.document().strokes().size() == 1);
    controller.markTileClean({0, 0});
    CHECK(!controller.tileCache().isDirty({0, 0}));

    const PointerId firstFinger = 1;
    const PointerId secondFinger = 2;
    controller.handlePointerDown(
        touchEvent(firstFinger, PointerPhase::Down, {100.0, 100.0}, 0.10));
    CHECK(controller.activeStrokes().size() == 1);

    // 第二根手指按下：先把未完成的单指笔迹正常提交，再进入双指手势。
    controller.handlePointerDown(
        touchEvent(secondFinger, PointerPhase::Down, {300.0, 100.0}, 0.11));
    CHECK(controller.activeStrokes().empty());
    CHECK(controller.document().strokes().size() == 2);
    CHECK(controller.isTouchGestureActive());
    CHECK(controller.useTileCache());

    // 两指从 (100, 300) 对称张开到 (0, 400)：整体放大到 2 倍。
    controller.beginTouchFrame();
    controller.handlePointerMove(
        touchEvent(firstFinger, PointerPhase::Move, {0.0, 100.0}, 0.12));
    controller.handlePointerMove(
        touchEvent(secondFinger, PointerPhase::Move, {400.0, 100.0}, 0.13));
    controller.endTouchFrame();
    CHECK(controller.isTouchGestureActive());
    CHECK(!controller.useTileCache());
    CHECK(nearValue(controller.viewport().transform().scale(), 2.0));
    CHECK(nearValue(controller.viewport().transform().translation().x, -200.0));
    CHECK(nearValue(controller.viewport().transform().translation().y, -100.0));

    // 先抬起一根手指：手势结束，tile 按新比例全部标脏，但剩下那根手指不能开始画。
    controller.handlePointerUp(
        touchEvent(firstFinger, PointerPhase::Up, {0.0, 100.0}, 0.14));
    CHECK(!controller.isTouchGestureActive());
    CHECK(controller.useTileCache());
    CHECK(controller.tileCache().isDirty({0, 0}));
    CHECK(controller.activeStrokes().empty());

    controller.handlePointerMove(
        touchEvent(secondFinger, PointerPhase::Move, {420.0, 100.0}, 0.145));
    CHECK(controller.activeStrokes().empty());

    controller.handlePointerUp(
        touchEvent(secondFinger, PointerPhase::Up, {420.0, 100.0}, 0.15));
    CHECK(controller.activeStrokes().empty());
    CHECK(controller.document().strokes().size() == 2);
    controller.stopInertia();

    // 全部抬起后，新的一根手指恢复书写。
    controller.handlePointerDown(
        touchEvent(3, PointerPhase::Down, {500.0, 500.0}, 0.2));
    controller.handlePointerUp(
        touchEvent(3, PointerPhase::Up, {500.0, 500.0}, 0.21));
    CHECK(controller.document().strokes().size() == 3);
}

void testWheelZoomInvalidatesTiles() {
    CanvasController controller;
    controller.setViewportSize(1000.0, 800.0);

    controller.handlePointerDown(mouseEvent(PointerPhase::Down, {100.0, 100.0}, 0.0));
    controller.handlePointerUp(mouseEvent(PointerPhase::Up, {100.0, 100.0}, 0.01));
    controller.markTileClean({0, 0});

    CHECK(controller.rotateAt({500.0, 400.0}, 0.3));
    CHECK(!controller.tileCache().isDirty({0, 0}));

    CHECK(controller.zoomAt({500.0, 400.0}, 2.0));
    CHECK(nearValue(controller.viewport().transform().scale(), 2.0));
    CHECK(controller.tileCache().isDirty({0, 0}));

    controller.resetView();
    CHECK(nearValue(controller.viewport().transform().scale(), 1.0));
    CHECK(nearValue(controller.viewport().transform().rotation(), 0.0));
    CHECK(nearVec(controller.viewport().transform().translation(), {}));
}

void testControllerGestureReleaseInertia() {
    CanvasController controller;
    controller.setViewportSize(1000.0, 800.0);

    const PointerId firstFinger = 1;
    const PointerId secondFinger = 2;
    controller.handlePointerDown(
        touchEvent(firstFinger, PointerPhase::Down, {100.0, 100.0}, 0.10));
    controller.handlePointerDown(
        touchEvent(secondFinger, PointerPhase::Down, {200.0, 100.0}, 0.11));
    CHECK(controller.isTouchGestureActive());

    // 两指依次向右移动，让双指中点获得明显的右向速度。
    controller.beginTouchFrame();
    controller.handlePointerMove(
        touchEvent(firstFinger, PointerPhase::Move, {150.0, 100.0}, 0.12));
    controller.handlePointerMove(
        touchEvent(secondFinger, PointerPhase::Move, {250.0, 100.0}, 0.13));
    controller.endTouchFrame();

    // 第一根手指抬起时，还有手指在屏幕上，因此不能开始滑。
    controller.handlePointerUp(
        touchEvent(firstFinger, PointerPhase::Up, {150.0, 100.0}, 0.14));
    CHECK(!controller.isTouchGestureActive());
    CHECK(!controller.inertiaActive());

    // 最后一根手指很快离开，这时才开始平移惯性。
    controller.handlePointerUp(
        touchEvent(secondFinger, PointerPhase::Up, {250.0, 100.0}, 0.15));
    CHECK(controller.inertiaActive());

    const Vec2 before = controller.viewport().transform().translation();
    controller.advanceInertia(1.0 / 60.0);
    const Vec2 after = controller.viewport().transform().translation();
    CHECK(after.x > before.x);
    CHECK(nearValue(after.y, before.y));
}

void testControllerSecondFingerKeepsActiveStroke() {
    CanvasController controller;
    controller.setViewportSize(1000.0, 800.0);

    controller.handlePointerDown(touchEvent(1, PointerPhase::Down, {100.0, 100.0}, 0.10));
    controller.handlePointerMove(touchEvent(1, PointerPhase::Move, {150.0, 130.0}, 0.11));
    CHECK(controller.document().strokes().empty());
    CHECK(controller.activeStrokes().size() == 1);

    // 第二根手指落下：已经写下的两个点必须变成正式笔迹，而不是被取消。
    controller.handlePointerDown(touchEvent(2, PointerPhase::Down, {300.0, 200.0}, 0.12));
    CHECK(controller.activeStrokes().empty());
    CHECK(controller.document().strokes().size() == 1);
    CHECK(controller.isTouchGestureActive());

    const Stroke& kept = controller.document().strokes().front();
    CHECK(kept.points.size() == 2);
    CHECK(nearValue(kept.points[0].x, 100.0));
    CHECK(nearValue(kept.points[0].y, 100.0));
    CHECK(nearValue(kept.points[1].x, 150.0));
    CHECK(nearValue(kept.points[1].y, 130.0));
    CHECK(kept.startTimeMs == 100);
    CHECK(kept.points[1].timeMs == 10);
    CHECK(controller.tileCache().hasTile({0, 0}));
    CHECK(controller.tileCache().isDirty({0, 0}));

    // 两指直接抬起，不再额外生成笔迹。
    controller.handlePointerUp(touchEvent(1, PointerPhase::Up, {150.0, 130.0}, 0.13));
    controller.handlePointerUp(touchEvent(2, PointerPhase::Up, {300.0, 200.0}, 0.14));
    CHECK(controller.document().strokes().size() == 1);
    CHECK(controller.activeStrokes().empty());
    CHECK(!controller.isTouchGestureActive());
}

void testControllerTwoFingerVerticalSnap() {
    CanvasController controller;
    controller.setViewportSize(1000.0, 800.0);

    const PointerId firstFinger = 1;
    const PointerId secondFinger = 2;
    controller.handlePointerDown(
        touchEvent(firstFinger, PointerPhase::Down, {100.0, 500.0}, 0.10));
    controller.handlePointerDown(
        touchEvent(secondFinger, PointerPhase::Down, {200.0, 500.0}, 0.11));
    CHECK(controller.isTouchGestureActive());

    // 两指一起移动，中点只上升 40 像素、横向漂移 3 像素（约 4.3 度）：锁定竖直。
    controller.beginTouchFrame();
    controller.handlePointerMove(
        touchEvent(firstFinger, PointerPhase::Move, {103.0, 460.0}, 0.12));
    controller.handlePointerMove(
        touchEvent(secondFinger, PointerPhase::Move, {203.0, 460.0}, 0.12));
    controller.endTouchFrame();
    CHECK(controller.isTouchGestureActive());
    CHECK(controller.useTileCache());
    CHECK(nearVec(controller.viewport().transform().translation(), {0.0, -40.0}));

    // 继续一起移动，横向漂移更大；已经判定为竖直后，本手势保持竖直锁定。
    controller.beginTouchFrame();
    controller.handlePointerMove(
        touchEvent(firstFinger, PointerPhase::Move, {135.0, 420.0}, 0.14));
    controller.handlePointerMove(
        touchEvent(secondFinger, PointerPhase::Move, {235.0, 420.0}, 0.14));
    controller.endTouchFrame();
    CHECK(nearVec(controller.viewport().transform().translation(), {0.0, -80.0}));
    CHECK(controller.useTileCache());

    // 松手后的惯性也只能沿竖直方向。
    controller.handlePointerUp(
        touchEvent(firstFinger, PointerPhase::Up, {135.0, 420.0}, 0.15));
    CHECK(!controller.inertiaActive());
    controller.handlePointerUp(
        touchEvent(secondFinger, PointerPhase::Up, {235.0, 420.0}, 0.16));
    CHECK(controller.inertiaActive());

    const Vec2 before = controller.viewport().transform().translation();
    controller.advanceInertia(1.0 / 60.0);
    const Vec2 after = controller.viewport().transform().translation();
    CHECK(nearValue(after.x, before.x));
    CHECK(after.y < before.y);
}

void testControllerEraserAndHistory() {
    CanvasController controller;
    controller.setViewportSize(1000.0, 800.0);

    const std::vector<Vec2> lineA = horizontalPoints(100.0, 300.0, 10.0, 100.0);
    std::vector<Vec2> lineB;
    for (int i = 0; i <= 20; ++i) {
        lineB.push_back({500.0, 100.0 + i * 10.0});
    }

    drawMouseStroke(controller, lineA, 0.0);
    CHECK(controller.document().strokes().size() == 1);
    CHECK(controller.canUndo());
    CHECK(!controller.canRedo());

    // 撤销 / 重做画笔时，tile 缓存也要被重新标脏。
    controller.markTileClean({0, 0});
    CHECK(controller.undo());
    CHECK(controller.document().strokes().empty());
    CHECK(controller.tileCache().isDirty({0, 0}));
    CHECK(controller.redo());
    CHECK(controller.document().strokes().size() == 1);
    CHECK(controller.tileCache().isDirty({0, 0}));

    drawMouseStroke(controller, lineB, 1.0);
    CHECK(controller.document().strokes().size() == 2);

    // 面积擦：宽 20 的矩形从 (200,100) 拖到 (220,100)，
    // 扫过 x=190..230，把 A 在这段里的线段裁掉，断成 x=100..190 和
    // x=230..300 两笔；B 保留。
    controller.setTool(Tool::EraserArea);
    controller.setEraserWidthScreen(20.0);
    dragMouse(controller, {200.0, 100.0}, {220.0, 100.0}, 2.0);

    CHECK(controller.document().strokes().size() == 3);
    const auto& split = controller.document().strokes();
    CHECK(split[0].points.size() == 10);
    CHECK(nearValue(split[0].points.front().x, 100.0));
    CHECK(nearValue(split[0].points.back().x, 190.0));
    CHECK(split[1].points.size() == 8);
    CHECK(nearValue(split[1].points.front().x, 230.0));
    CHECK(nearValue(split[1].points.back().x, 300.0));
    CHECK(split[2].points.size() == 21);

    // 一次拖拽只占一个撤销步骤。
    CHECK(controller.undo());
    CHECK(controller.document().strokes().size() == 2);
    CHECK(controller.document().strokes()[0].points.size() == 21);
    CHECK(controller.document().strokes()[1].points.size() == 21);
    CHECK(controller.redo());
    CHECK(controller.document().strokes().size() == 3);

    // 线擦只用普通鼠标指针的尖端，且不受“橡皮粗细”影响：
    // 先把粗细故意开到 200，让指针在 B 左侧 10px 处滑过，不应该命中。
    controller.setTool(Tool::EraserLine);
    controller.setEraserWidthScreen(200.0);
    dragMouse(controller, {480.0, 205.0}, {490.0, 205.0}, 2.0);
    CHECK(controller.document().strokes().size() == 3);

    // 指针尖端横穿 B（不碰到采样点，只碰到连接点的线段）时，整条 B 删除。
    dragMouse(controller, {480.0, 205.0}, {520.0, 205.0}, 3.0);
    CHECK(controller.document().strokes().size() == 2);
    for (const Stroke& stroke : controller.document().strokes()) {
        CHECK(stroke.points.size() < 21);
    }

    CHECK(controller.undo());
    CHECK(controller.document().strokes().size() == 3);
    CHECK(controller.document().strokes()[2].points.size() == 21);
    CHECK(controller.redo());
    CHECK(controller.document().strokes().size() == 2);

    // 清空可撤销：清空 -> 撤销清空 -> 撤销线擦 -> 撤销面积擦，全部恢复。
    CHECK(controller.clearDocument());
    CHECK(controller.document().strokes().empty());
    CHECK(!controller.clearDocument());

    CHECK(controller.undo());
    CHECK(controller.document().strokes().size() == 2);
    CHECK(controller.undo());
    CHECK(controller.document().strokes().size() == 3);
    CHECK(controller.document().strokes()[2].points.size() == 21);
    CHECK(controller.undo());
    CHECK(controller.document().strokes().size() == 2);
    CHECK(controller.document().strokes()[0].points.size() == 21);
    CHECK(nearValue(controller.document().strokes()[0].points.front().x, 100.0));
    CHECK(nearValue(controller.document().strokes()[0].points.back().x, 300.0));
    CHECK(controller.document().strokes()[1].points.size() == 21);

    // 重做面积擦、线擦、清空，回到空文档。
    CHECK(controller.redo());
    CHECK(controller.redo());
    CHECK(controller.redo());
    CHECK(controller.document().strokes().empty());
    CHECK(controller.clearDocument() == false);
}

void testAdjustToolAndMultiFingerWriting() {
    CanvasController adjust;
    adjust.setViewportSize(1000.0, 800.0);
    adjust.setTool(Tool::Adjust);
    const Vec2 adjustBefore = adjust.viewport().transform().translation();
    adjust.handlePointerDown(mouseEvent(PointerPhase::Down, {100.0, 100.0}, 0.1));
    adjust.handlePointerMove(mouseEvent(PointerPhase::Move, {180.0, 150.0}, 0.2));
    adjust.handlePointerUp(mouseEvent(PointerPhase::Up, {180.0, 150.0}, 0.3));
    const Vec2 adjustAfter = adjust.viewport().transform().translation();
    CHECK(nearValue(adjustAfter.x - adjustBefore.x, 80.0));
    CHECK(nearValue(adjustAfter.y - adjustBefore.y, 50.0));
    CHECK(adjust.document().strokes().empty());

    CanvasController adjustTouch;
    adjustTouch.setViewportSize(1000.0, 800.0);
    adjustTouch.setTool(Tool::Adjust);
    const Vec2 touchBefore = adjustTouch.viewport().transform().translation();
    adjustTouch.handlePointerDown(touchEvent(1, PointerPhase::Down, {300.0, 300.0}, 0.1));
    adjustTouch.handlePointerMove(touchEvent(1, PointerPhase::Move, {340.0, 320.0}, 0.2));
    adjustTouch.handlePointerUp(touchEvent(1, PointerPhase::Up, {340.0, 320.0}, 0.3));
    const Vec2 touchAfter = adjustTouch.viewport().transform().translation();
    CHECK(nearVec(
        {touchAfter.x - touchBefore.x, touchAfter.y - touchBefore.y},
        {40.0, 20.0}));

    CanvasController multi;
    multi.setViewportSize(1000.0, 800.0);
    multi.setTool(Tool::Pen);
    multi.setMultiFingerWriteMode(true);
    const Vec2 multiBefore = multi.viewport().transform().translation();
    multi.handlePointerDown(touchEvent(1, PointerPhase::Down, {200.0, 200.0}, 0.1));
    multi.handlePointerDown(touchEvent(2, PointerPhase::Down, {300.0, 200.0}, 0.1));
    multi.handlePointerMove(touchEvent(1, PointerPhase::Move, {220.0, 210.0}, 0.2));
    multi.handlePointerMove(touchEvent(2, PointerPhase::Move, {320.0, 210.0}, 0.2));
    multi.handlePointerUp(touchEvent(1, PointerPhase::Up, {220.0, 210.0}, 0.3));
    multi.handlePointerUp(touchEvent(2, PointerPhase::Up, {320.0, 210.0}, 0.3));
    CHECK(multi.document().strokes().size() == 2);
    CHECK(nearVec(
        {multi.viewport().transform().translation().x - multiBefore.x,
         multi.viewport().transform().translation().y - multiBefore.y},
        {0.0, 0.0}));
}

void testViewportVisibleBounds() {
    Viewport viewport;
    viewport.setScreenSize(800.0, 600.0);
    const Bounds bounds = viewport.visibleContentBounds();
    CHECK(nearValue(bounds.minX, 0.0));
    CHECK(nearValue(bounds.minY, 0.0));
    CHECK(nearValue(bounds.maxX, 800.0));
    CHECK(nearValue(bounds.maxY, 600.0));

    viewport.transform().zoomAt({400.0, 300.0}, 2.0);
    const Bounds zoomed = viewport.visibleContentBounds();
    CHECK(nearValue(zoomed.minX, 200.0));
    CHECK(nearValue(zoomed.minY, 150.0));
    CHECK(nearValue(zoomed.maxX, 600.0));
    CHECK(nearValue(zoomed.maxY, 450.0));
}

} // namespace

int main() {
    testTransform2D();
    testActiveStrokeChunking();
    testVelocityTracker();
    testInertia();
    testTileMathAndDirtyState();
    testDocumentReplaceRange();
    testUndoStack();
    testEraserArea();
    testEraserLine();
    testTwoFingerGesture();
    testTwoFingerGestureVerticalSnap();
    testControllerDrawing();
    testControllerInertiaAndStop();
    testControllerTwoFingerScaleAndTileInvalidation();
    testWheelZoomInvalidatesTiles();
    testControllerGestureReleaseInertia();
    testControllerSecondFingerKeepsActiveStroke();
    testControllerTwoFingerVerticalSnap();
    testControllerEraserAndHistory();
    testAdjustToolAndMultiFingerWriting();
    testViewportVisibleBounds();

    if (gFailures == 0) {
        std::cout << "All " << gChecks << " core checks passed.\n";
        return 0;
    }

    std::cerr << gFailures << " of " << gChecks << " core checks failed.\n";
    return 1;
}
