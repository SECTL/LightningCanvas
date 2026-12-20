#include "i18n/I18n.h"

#include <array>

namespace lc::i18n {
namespace {

struct Entry {
    Key key;
    std::string_view zhCn;
    std::string_view enUs;
};

// 新增文本时同时补上中英文；漏掉的 key 会返回空字符串。
constexpr std::array<Entry, 11> kEntries{{
    {Key::MainWindowTitle, "LightningCanvas 批注白板", "LightningCanvas Whiteboard"},
    {Key::CanvasHint,
     "左键书写 · 右键/中键拖动平移（松手后惯性滑动）\n"
     "滚轮缩放 · Shift+滚轮旋转 · R 复位视角\n"
     "触屏：单指书写，双指平移 / 缩放 / 旋转\n"
     "双指近竖直滑动（±10°）会锁定为上下滑动",
     "Left drag: draw · Right/middle drag: pan (flings on release)\n"
     "Wheel: zoom · Shift+wheel: rotate · R: reset view\n"
     "Touch: one finger draws, two fingers pan / pinch-zoom / rotate\n"
     "Near-vertical two-finger pans (±10°) lock to up/down"},
    {Key::ToolPen, "笔", "Pen"},
    {Key::ToolEraser, "橡皮", "Eraser"},
    {Key::EraserWidth, "粗细", "Thickness"},
    {Key::EraserMode, "模式", "Mode"},
    {Key::EraserArea, "面积擦", "Area"},
    {Key::EraserLine, "线擦", "Stroke"},
    {Key::Clear, "清空", "Clear"},
    {Key::Undo, "撤销", "Undo"},
    {Key::Redo, "重做", "Redo"},
}};

} // namespace

std::string_view text(Key key, Language language) {
    for (const Entry& entry : kEntries) {
        if (entry.key != key) {
            continue;
        }
        return language == Language::English ? entry.enUs : entry.zhCn;
    }
    return {};
}

} // namespace lc::i18n
