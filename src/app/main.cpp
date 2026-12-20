#include "qt/MainWindow.h"

#include <QApplication>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    lc::qt::MainWindow window;
    window.show();

    return QApplication::exec();
}
