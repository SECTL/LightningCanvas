#include "qt/AppController.h"

#include <QApplication>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    // 白板和浮动工具栏都不会出现在任务栏；关闭窗口时应用仍留在托盘。
    app.setQuitOnLastWindowClosed(false);

    lc::qt::AppController controller;
    controller.start();

    return QApplication::exec();
}
