#include "qt/MainWindow.h"

#include "i18n/I18n.h"

#include <QString>

namespace lc::qt {
namespace {

QString translated(i18n::Key key) {
    const std::string_view text = i18n::text(key);
    return QString::fromUtf8(text.data(), static_cast<qsizetype>(text.size()));
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QWidget(parent) {
    setWindowTitle(translated(i18n::Key::MainWindowTitle));
    resize(960, 600);
}

} // namespace lc::qt
