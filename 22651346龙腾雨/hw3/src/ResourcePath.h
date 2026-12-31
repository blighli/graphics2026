#pragma once

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>
#include <vector>

#if defined(__APPLE__)
#include <mach-o/dyld.h>
#elif defined(_WIN32)
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace ResourcePath {

inline std::filesystem::path getExecutableDir() {
    namespace fs = std::filesystem;
#if defined(__APPLE__)
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    if (size > 0) {
        std::string buf(size, '\0');
        if (_NSGetExecutablePath(buf.data(), &size) == 0) {
            std::error_code ec;
            fs::path p = fs::weakly_canonical(fs::path(buf.c_str()), ec);
            if (!ec) return p.parent_path();
            return fs::path(buf.c_str()).parent_path();
        }
    }
#elif defined(_WIN32)
    char buf[MAX_PATH] = {0};
    DWORD len = GetModuleFileNameA(nullptr, buf, MAX_PATH);
    if (len > 0 && len < MAX_PATH) {
        return fs::path(buf).parent_path();
    }
#else
    char buf[4096] = {0};
    ssize_t len = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (len > 0) {
        buf[len] = '\0';
        return fs::path(buf).parent_path();
    }
#endif
    return fs::current_path();
}

inline std::string toLowerCopy(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

inline bool isSupportedModelExtension(const std::filesystem::path& p) {
    const std::string ext = toLowerCopy(p.extension().string());
    return ext == ".obj" || ext == ".3ds" || ext == ".stl";
}

// Resolve a relative asset path (e.g. "shaders/model.vert" or "models/meridian.obj")
// across working directory, executable directory, and parent source directories.
inline std::filesystem::path resolveAssetPath(const std::string& rawPath) {
    namespace fs = std::filesystem;
    std::error_code ec;

    fs::path input(rawPath);
    if (fs::exists(input, ec)) {
        return input;
    }

    const fs::path exeDir = getExecutableDir();
    const std::vector<fs::path> searchRoots = {
        exeDir,
        fs::current_path(ec),
        exeDir.parent_path(),
        exeDir.parent_path().parent_path(),
        fs::current_path(ec).parent_path()
    };

    for (const auto& root : searchRoots) {
        if (root.empty()) continue;
        fs::path candidate = root / input;
        if (fs::exists(candidate, ec)) {
            return candidate;
        }
    }
    return input;
}

inline std::vector<std::filesystem::path> scanBuiltInModels() {
    namespace fs = std::filesystem;
    std::vector<fs::path> result;
    std::error_code ec;

    fs::path modelsDir = resolveAssetPath("models");
    if (!fs::exists(modelsDir, ec) || !fs::is_directory(modelsDir, ec)) {
        return result;
    }

    for (const auto& entry : fs::directory_iterator(modelsDir, ec)) {
        if (entry.is_regular_file(ec) && isSupportedModelExtension(entry.path())) {
            result.push_back(entry.path());
        }
    }

    // Sort deterministically, placing meridian.obj first as the flagship showcase model.
    std::sort(result.begin(), result.end(), [](const fs::path& a, const fs::path& b) {
        const std::string na = toLowerCopy(a.filename().string());
        const std::string nb = toLowerCopy(b.filename().string());
        const bool aFlagship = (na == "meridian.obj");
        const bool bFlagship = (nb == "meridian.obj");
        if (aFlagship != bFlagship) return aFlagship;
        return na < nb;
    });

    return result;
}

} // namespace ResourcePath
