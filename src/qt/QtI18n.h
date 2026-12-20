#pragma once

#include "i18n/I18n.h"

#include <QString>

#include <string_view>

namespace lc::qt {

// Qt 层统一把 i18n key 转成 QString；窗口 / 提示 / 后续工具栏都走这里。
inline QString uiText(i18n::Key key) {
    const std::string_view text = i18n::text(key, i18n::currentLanguage());
    return QString::fromUtf8(text.data(), static_cast<qsizetype>(text.size()));
}

} // namespace lc::qt
