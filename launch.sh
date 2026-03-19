#!/usr/bin/env bash
# ──────────────────────────────────────────────────────
#  FrameVault — Build & Launch Script (macOS / Linux)
# ──────────────────────────────────────────────────────

set -e

CYAN='\033[0;36m'
YELLOW='\033[1;33m'
GREEN='\033[0;32m'
RED='\033[0;31m'
DIM='\033[2m'
RESET='\033[0m'

echo ""
echo -e "${YELLOW}  ███████╗██████╗  █████╗ ███╗   ███╗███████╗${RESET}"
echo -e "${YELLOW}  ██╔════╝██╔══██╗██╔══██╗████╗ ████║██╔════╝${RESET}"
echo -e "${YELLOW}  █████╗  ██████╔╝███████║██╔████╔██║█████╗  ${RESET}"
echo -e "${YELLOW}  ██╔══╝  ██╔══██╗██╔══██║██║╚██╔╝██║██╔══╝  ${RESET}"
echo -e "${YELLOW}  ██║     ██║  ██║██║  ██║██║  ╚═╝ ██║███████╗${RESET}"
echo -e "${YELLOW}  ╚═╝     ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝     ╚═╝╚══════╝${RESET}"
echo -e "${CYAN}            V A U L T  ·  Precision Capture${RESET}"
echo ""

# ── Dependency checks ─────────────────────────────────────────────────────

check() {
    if ! command -v "$1" &> /dev/null; then
        echo -e "${RED}  ✗ '$1' not found.${RESET} $2"
        exit 1
    fi
    echo -e "${GREEN}  ✓ $1${RESET} ${DIM}$(command -v $1)${RESET}"
}

echo -e "${CYAN}  Checking dependencies...${RESET}"
check cmake   "Install from https://cmake.org or via Homebrew: brew install cmake"
check make    "Install Xcode Command Line Tools: xcode-select --install"

# Qt6 — look for qmake6 or qmake in PATH, or common install locations
QT_CMAKE_PATH=""
for candidate in \
    "$HOME/Qt/6.*/macos/lib/cmake/Qt6" \
    "$HOME/Qt/6.*/gcc_64/lib/cmake/Qt6" \
    "/usr/local/lib/cmake/Qt6" \
    "/opt/homebrew/lib/cmake/Qt6" \
    "/opt/homebrew/opt/qt/lib/cmake/Qt6"
do
    for expanded in $candidate; do
        if [ -d "$expanded" ]; then
            QT_CMAKE_PATH="$expanded"
            break 2
        fi
    done
done

if [ -n "$QT_CMAKE_PATH" ]; then
    echo -e "${GREEN}  ✓ Qt6 found:${RESET} ${DIM}$QT_CMAKE_PATH${RESET}"
else
    echo -e "${YELLOW}  ⚠ Qt6 not auto-detected.${RESET}"
    echo -e "    Set CMAKE_PREFIX_PATH or install via:"
    echo -e "    ${CYAN}brew install qt${RESET}  (macOS)"
    echo -e "    ${CYAN}sudo apt install qt6-base-dev qt6-multimedia-dev${RESET}  (Ubuntu)"
fi

# FFmpeg
if pkg-config --exists libavcodec 2>/dev/null; then
    echo -e "${GREEN}  ✓ FFmpeg (pkg-config)${RESET}"
else
    echo -e "${YELLOW}  ⚠ FFmpeg not found via pkg-config.${RESET}"
    echo -e "    ${CYAN}brew install ffmpeg${RESET}  (macOS)"
    echo -e "    ${CYAN}sudo apt install libavcodec-dev libavformat-dev libswscale-dev libavutil-dev${RESET}  (Ubuntu)"
fi

echo ""

# ── Build ─────────────────────────────────────────────────────────────────

BUILD_DIR="build"
BUILD_TYPE="${1:-Release}"   # pass 'Debug' as first arg to get debug build

echo -e "${CYAN}  → Configuring (${BUILD_TYPE})...${RESET}"

CMAKE_ARGS="-DCMAKE_BUILD_TYPE=${BUILD_TYPE}"

if [ -n "$QT_CMAKE_PATH" ]; then
    CMAKE_ARGS="$CMAKE_ARGS -DCMAKE_PREFIX_PATH=$(dirname $(dirname $QT_CMAKE_PATH))"
fi

mkdir -p "$BUILD_DIR"
cmake -S . -B "$BUILD_DIR" $CMAKE_ARGS

echo ""
echo -e "${CYAN}  → Building...${RESET}"
JOBS=$(sysctl -n hw.logicalcpu 2>/dev/null || nproc 2>/dev/null || echo 4)
cmake --build "$BUILD_DIR" --config "$BUILD_TYPE" -j "$JOBS"

echo ""
echo -e "${GREEN}  ✓ Build successful.${RESET}"
echo ""

# ── Launch ────────────────────────────────────────────────────────────────

if [[ "$OSTYPE" == "darwin"* ]]; then
    APP="$BUILD_DIR/FrameVault.app/Contents/MacOS/FrameVault"
    # Try bundle first, then plain binary
    if [ -f "$BUILD_DIR/FrameVault.app/Contents/MacOS/FrameVault" ]; then
        echo -e "${CYAN}  → Launching FrameVault.app...${RESET}"
        open "$BUILD_DIR/FrameVault.app"
    elif [ -f "$BUILD_DIR/FrameVault" ]; then
        echo -e "${CYAN}  → Launching FrameVault...${RESET}"
        "$BUILD_DIR/FrameVault"
    fi
else
    if [ -f "$BUILD_DIR/FrameVault" ]; then
        echo -e "${CYAN}  → Launching FrameVault...${RESET}"
        "$BUILD_DIR/FrameVault"
    fi
fi
