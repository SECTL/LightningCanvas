# 纯 C++ 文本层：用 key 取文案，方便以后补充英文或替换成 Qt 翻译文件。
add_library(lc_i18n STATIC
    I18n.cpp
    I18n.h
)
add_library(lc::i18n ALIAS lc_i18n)

target_include_directories(lc_i18n PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_features(lc_i18n PUBLIC cxx_std_20)
