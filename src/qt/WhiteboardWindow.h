#pragma once

#include <QWidget>

#include <functional>
#include <vector>

class QStackedWidget;

namespace lc::qt {

class CanvasWidget;

// 白板窗口：全屏、无边框，内部按页保存多个独立的 CanvasWidget。
// 每页有自己的 Controller / 文档 / 撤销栈 / 视口，切页不会丢内容。
class WhiteboardWindow final : public QWidget {
public:
    explicit WhiteboardWindow(QWidget* parent = nullptr);

    CanvasWidget* currentCanvas() const;
    int pageCount() const;
    int currentPageIndex() const;

    void forEachCanvas(const std::function<void(CanvasWidget*)>& callback) const;

    bool selectPage(int index);
    bool previousPage();
    // 当前页不是最后一页时切到下一页；已是最后一页时创建并切到一个新页面。
    bool nextOrCreatePage();

    // 桌面模式：透明全屏覆盖层；clickThrough 时让鼠标穿过覆盖层。
    void setDesktopOverlay(bool overlay, bool clickThrough);
    void retranslateUi();

    std::function<void()> onPageChanged;
    std::function<void()> onCurrentCanvasStateChanged;

private:
    CanvasWidget* addPage(bool select);
    void wireCanvas(CanvasWidget* canvas);
    void notifyPageChanged();

    QStackedWidget* stack_ = nullptr;
    std::vector<CanvasWidget*> pages_;
    bool overlayMode_ = false;
    bool clickThrough_ = false;
};

} // namespace lc::qt
