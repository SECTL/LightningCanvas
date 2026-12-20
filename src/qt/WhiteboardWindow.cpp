#include "qt/WhiteboardWindow.h"

#include "qt/CanvasWidget.h"
#include "qt/IconFactory.h"
#include "qt/QtI18n.h"

#include "platform/WindowControl.h"

#include <QGuiApplication>
#include <QScreen>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace lc::qt {

WhiteboardWindow::WhiteboardWindow(QWidget* parent)
    : QWidget(parent) {
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAttribute(Qt::WA_ShowWithoutActivating, true);
    setWindowTitle(uiText(i18n::Key::MainWindowTitle));
    setWindowIcon(appIcon());
    setFocusPolicy(Qt::StrongFocus);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    stack_ = new QStackedWidget(this);
    layout->addWidget(stack_);

    addPage(true);

    if (QScreen* screen = QGuiApplication::primaryScreen()) {
        // 留出任务栏，这样白板模式下也能看到并操作托盘图标。
        setGeometry(screen->availableGeometry());
    }
}

void WhiteboardWindow::setDesktopOverlay(bool overlay, bool clickThrough) {
    overlayMode_ = overlay;
    clickThrough_ = clickThrough;
    for (CanvasWidget* canvas : pages_) {
        canvas->setDesktopOverlay(overlay, clickThrough);
    }

    if (QScreen* screen = QGuiApplication::primaryScreen()) {
        setGeometry(overlay ? screen->geometry() : screen->availableGeometry());
    }
    lc::platform::setWindowClickThrough(
        static_cast<lc::platform::NativeWindowHandle>(winId()),
        clickThrough);
}

void WhiteboardWindow::retranslateUi() {
    setWindowTitle(uiText(i18n::Key::MainWindowTitle));
    for (CanvasWidget* canvas : pages_) {
        canvas->update();
    }
}

CanvasWidget* WhiteboardWindow::currentCanvas() const {
    if (pages_.empty()) {
        return nullptr;
    }
    const int index = stack_->currentIndex();
    if (index < 0 || static_cast<std::size_t>(index) >= pages_.size()) {
        return nullptr;
    }
    return pages_[static_cast<std::size_t>(index)];
}

int WhiteboardWindow::pageCount() const {
    return static_cast<int>(pages_.size());
}

int WhiteboardWindow::currentPageIndex() const {
    return stack_->currentIndex();
}

void WhiteboardWindow::forEachCanvas(
    const std::function<void(CanvasWidget*)>& callback) const {
    if (!callback) {
        return;
    }
    for (CanvasWidget* canvas : pages_) {
        callback(canvas);
    }
}

bool WhiteboardWindow::selectPage(int index) {
    if (index < 0 || index >= pageCount() || index == stack_->currentIndex()) {
        return false;
    }
    stack_->setCurrentIndex(index);
    if (CanvasWidget* canvas = currentCanvas()) {
        canvas->setFocus();
    }
    notifyPageChanged();
    return true;
}

bool WhiteboardWindow::previousPage() {
    const int index = stack_->currentIndex();
    if (index <= 0) {
        return false;
    }
    return selectPage(index - 1);
}

bool WhiteboardWindow::nextOrCreatePage() {
    const int index = stack_->currentIndex();
    if (index + 1 < pageCount()) {
        return selectPage(index + 1);
    }

    addPage(true);
    notifyPageChanged();
    return true;
}

CanvasWidget* WhiteboardWindow::addPage(bool select) {
    auto* canvas = new CanvasWidget(stack_);
    canvas->setDesktopOverlay(overlayMode_, clickThrough_);
    stack_->addWidget(canvas);
    pages_.push_back(canvas);
    wireCanvas(canvas);

    if (select) {
        stack_->setCurrentWidget(canvas);
        canvas->setFocus();
    }
    return canvas;
}

void WhiteboardWindow::wireCanvas(CanvasWidget* canvas) {
    canvas->onStateChanged = [this, canvas]() {
        if (canvas == currentCanvas() && onCurrentCanvasStateChanged) {
            onCurrentCanvasStateChanged();
        }
    };
}

void WhiteboardWindow::notifyPageChanged() {
    if (onPageChanged) {
        onPageChanged();
    }
}

} // namespace lc::qt
