#include "platform/FileExplorer.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#endif

#include <cwchar>
#include <string>

namespace lc::platform {
namespace {

#ifdef _WIN32
std::string wideToUtf8(const wchar_t* text) {
    if (text == nullptr || *text == L'\0') {
        return {};
    }
    const int size = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    if (size <= 1) {
        return {};
    }
    std::string result(static_cast<std::size_t>(size - 1), '\0');
    WideCharToMultiByte(
        CP_UTF8,
        0,
        text,
        -1,
        result.data(),
        size - 1,
        nullptr,
        nullptr);
    return result;
}

std::wstring utf8ToWide(const std::string& text) {
    if (text.empty()) {
        return {};
    }
    const int size = MultiByteToWideChar(
        CP_UTF8,
        0,
        text.c_str(),
        static_cast<int>(text.size()),
        nullptr,
        0);
    if (size <= 0) {
        return {};
    }
    std::wstring result(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(
        CP_UTF8,
        0,
        text.c_str(),
        static_cast<int>(text.size()),
        result.data(),
        size);
    return result;
}
#endif

} // namespace

std::string firstRemovableDrive() {
#ifdef _WIN32
    wchar_t drives[600] = {};
    if (GetLogicalDriveStringsW(599, drives) == 0) {
        return {};
    }

    for (const wchar_t* root = drives; *root != L'\0'; root += wcslen(root) + 1) {
        const UINT type = GetDriveTypeW(root);
        if (type != DRIVE_REMOVABLE) {
            continue;
        }

        wchar_t volumeName[MAX_PATH + 1] = {};
        wchar_t fileSystem[MAX_PATH + 1] = {};
        DWORD serial = 0;
        DWORD maxComponentLength = 0;
        DWORD flags = 0;
        if (!GetVolumeInformationW(
                root,
                volumeName,
                MAX_PATH,
                &serial,
                &maxComponentLength,
                &flags,
                fileSystem,
                MAX_PATH)) {
            // 读卡器空插槽等没有介质的卷不算是可用移动存储设备。
            continue;
        }

        (void)flags;
        return wideToUtf8(root);
    }
#endif
    return {};
}

bool openFileExplorerThisPc() {
#ifdef _WIN32
    const HINSTANCE result = ShellExecuteW(
        nullptr,
        L"open",
        L"explorer.exe",
        L"shell:MyComputerFolder",
        nullptr,
        SW_SHOWNORMAL);
    return reinterpret_cast<INT_PTR>(result) > 32;
#else
    return false;
#endif
}

bool openFileExplorerAt(const std::string& path) {
#ifdef _WIN32
    if (path.empty()) {
        return false;
    }
    const std::wstring wide = utf8ToWide(path);
    if (wide.empty()) {
        return false;
    }
    const std::wstring params = L"\"" + wide + L"\"";
    const HINSTANCE result = ShellExecuteW(
        nullptr,
        L"open",
        L"explorer.exe",
        params.c_str(),
        nullptr,
        SW_SHOWNORMAL);
    return reinterpret_cast<INT_PTR>(result) > 32;
#else
    (void)path;
    return false;
#endif
}

} // namespace lc::platform
