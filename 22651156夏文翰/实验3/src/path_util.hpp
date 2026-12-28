#pragma once

#include <filesystem>
#include <string>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace gm {

inline std::filesystem::path path_from_utf8_or_native(const std::string &s) {
    if (s.empty()) return {};
#ifdef _WIN32
    // Try strict UTF-8 first (GLFW drop callbacks, UTF-8 files, CMake UTF-8 strings).
    int wlen = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (wlen > 0) {
        std::wstring ws(static_cast<std::size_t>(wlen), L'\0');
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), static_cast<int>(s.size()), ws.data(), wlen);
        return std::filesystem::path(ws);
    }
    // Fall back to Windows ANSI code page (e.g., GBK/CP936 argv passed by legacy shells).
    wlen = MultiByteToWideChar(CP_ACP, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (wlen > 0) {
        std::wstring ws(static_cast<std::size_t>(wlen), L'\0');
        MultiByteToWideChar(CP_ACP, 0, s.data(), static_cast<int>(s.size()), ws.data(), wlen);
        return std::filesystem::path(ws);
    }
    return {};
#else
    return std::filesystem::u8path(s);
#endif
}

inline std::string path_to_utf8(const std::filesystem::path &p) {
    if (p.empty()) return {};
#ifdef _WIN32
    const std::wstring ws = p.wstring();
    int len = WideCharToMultiByte(CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()), nullptr, 0, nullptr, nullptr);
    if (len > 0) {
        std::string out(static_cast<std::size_t>(len), '\0');
        WideCharToMultiByte(CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()), out.data(), len, nullptr, nullptr);
        return out;
    }
    return {};
#else
    return p.u8string();
#endif
}

}  // namespace gm
