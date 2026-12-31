#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"
BUILD_ONLY=0

# Parse optional --build-only flag; pass remaining arguments (e.g. model path) to ModelViewer
APP_ARGS=()
for arg in "$@"; do
    if [[ "$arg" == "--build-only" ]]; then
        BUILD_ONLY=1
    else
        APP_ARGS+=("$arg")
    fi
done

# Check essential macOS build tools
if ! command -v cmake >/dev/null 2>&1; then
    echo "[Error] CMake is not installed. Run: brew install cmake"
    exit 1
fi

if command -v brew >/dev/null 2>&1; then
    MISSING_PKGS=()
    brew list --versions glfw >/dev/null 2>&1 || MISSING_PKGS+=(glfw)
    brew list --versions assimp >/dev/null 2>&1 || MISSING_PKGS+=(assimp)
    if [[ ${#MISSING_PKGS[@]} -gt 0 ]]; then
        echo "[Info] System packages not found via Homebrew: ${MISSING_PKGS[*]}"
        echo "[Info] Tip: install faster prebuilt bottles with: brew install ${MISSING_PKGS[*]}"
        echo "[Info] Continuing — CMake will automatically fetch missing dependencies if needed..."
    fi
fi

echo "[Build] Configuring CMake (Release)..."
cmake -S "${SCRIPT_DIR}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Release

JOBS="$(sysctl -n hw.ncpu 2>/dev/null || echo 4)"
echo "[Build] Compiling ModelViewer with ${JOBS} parallel jobs..."
cmake --build "${BUILD_DIR}" --parallel "${JOBS}"

if [[ "${BUILD_ONLY}" -eq 1 ]]; then
    echo "[Done] Build succeeded: ${BUILD_DIR}/ModelViewer"
    exit 0
fi

echo "[Run] Launching ModelViewer..."
if [[ ${#APP_ARGS[@]} -gt 0 ]]; then
    exec "${BUILD_DIR}/ModelViewer" "${APP_ARGS[@]}"
else
    exec "${BUILD_DIR}/ModelViewer"
fi
