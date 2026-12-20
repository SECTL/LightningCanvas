#include "qt/MainWindow.h"

#include "qt/CanvasWidget.h"
#include "qt/EditorToolbar.h"
#include "qt/QtI18n.h"

#include <QVBoxLayout>

namespace lc::qt {

MainWindow::MainWindow(QWidget* parent)
    : QWidget(parent) {
    setWindowTitle(uiText(i18n::Key::MainWindowTitle));

    auto* canvas = new CanvasWidget(this);
    auto* toolbar = new EditorToolbar(canvas, this);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(toolbar);
    layout->addWidget(canvas, 1);

    canvas->onStateChanged = [toolbar]() {
        toolbar->refresh();
    };
    toolbar->refresh();

    setFocusProxy(canvas);
    resize(1200, 800);
}

} // namespace lc::qt
