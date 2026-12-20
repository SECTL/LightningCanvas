#pragma once

#include <QWidget>

namespace lc::qt {

// 阶段 0 的空窗口；阶段 1 起在这里承载画布。
class MainWindow final : public QWidget {
public:
    explicit MainWindow(QWidget* parent = nullptr);
};

} // namespace lc::qt
