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
constexpr std::array<Entry, 1> kEntries{{
    {Key::MainWindowTitle, "LightningCanvas 批注白板", "LightningCanvas Whiteboard"},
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
