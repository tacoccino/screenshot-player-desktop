cmake_minimum_required(VERSION 3.20)
project(FrameVault VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# ── Qt6 ───────────────────────────────────────────────────────────────────
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Multimedia
    MultimediaWidgets
)

# ── FFmpeg ────────────────────────────────────────────────────────────────
# On Windows, set FFMPEG_ROOT to your FFmpeg dev build folder, e.g.:
#   cmake -DFFMPEG_ROOT="C:/ffmpeg" ..
# On macOS (Homebrew):
#   brew install ffmpeg
#   cmake will find it automatically via pkg-config

if(WIN32 AND DEFINED FFMPEG_ROOT)
    set(FFMPEG_INCLUDE_DIRS "${FFMPEG_ROOT}/include")
    set(FFMPEG_LIB_DIR      "${FFMPEG_ROOT}/lib")
    find_library(AVCODEC_LIB    avcodec    PATHS ${FFMPEG_LIB_DIR} REQUIRED)
    find_library(AVFORMAT_LIB   avformat   PATHS ${FFMPEG_LIB_DIR} REQUIRED)
    find_library(AVUTIL_LIB     avutil     PATHS ${FFMPEG_LIB_DIR} REQUIRED)
    find_library(SWSCALE_LIB    swscale    PATHS ${FFMPEG_LIB_DIR} REQUIRED)
    set(FFMPEG_LIBRARIES ${AVCODEC_LIB} ${AVFORMAT_LIB} ${AVUTIL_LIB} ${SWSCALE_LIB})
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(FFMPEG REQUIRED
        libavcodec
        libavformat
        libavutil
        libswscale
    )
endif()

# ── Sources ───────────────────────────────────────────────────────────────
set(SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/VideoPlayer.cpp
    src/FrameExtractor.cpp
    src/ScreenshotManager.cpp
    src/PostProcessor.cpp
    src/SubtitleParser.cpp
    src/HotkeyManager.cpp
    src/SettingsDialog.cpp
    src/VideoControls.cpp
    src/TimelineWidget.cpp
)

set(HEADERS
    src/MainWindow.h
    src/VideoPlayer.h
    src/FrameExtractor.h
    src/ScreenshotManager.h
    src/PostProcessor.h
    src/SubtitleParser.h
    src/HotkeyManager.h
    src/SettingsDialog.h
    src/VideoControls.h
    src/TimelineWidget.h
)

# ── App icon / resources ──────────────────────────────────────────────────
if(WIN32)
    set(APP_ICON_RESOURCE "resources/app.rc")
endif()

qt_add_executable(FrameVault
    ${SOURCES}
    ${HEADERS}
    ${APP_ICON_RESOURCE}
)

# ── Includes ──────────────────────────────────────────────────────────────
target_include_directories(FrameVault PRIVATE
    src
    ${FFMPEG_INCLUDE_DIRS}
)

# ── Link ──────────────────────────────────────────────────────────────────
target_link_libraries(FrameVault PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Multimedia
    Qt6::MultimediaWidgets
    ${FFMPEG_LIBRARIES}
)

if(UNIX AND NOT APPLE)
    target_link_libraries(FrameVault PRIVATE ${FFMPEG_LDFLAGS})
endif()

# ── macOS bundle ──────────────────────────────────────────────────────────
if(APPLE)
    set_target_properties(FrameVault PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_BUNDLE_NAME "FrameVault"
        MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
        MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
    )
endif()

# ── Windows: hide console window in Release ───────────────────────────────
if(WIN32)
    set_target_properties(FrameVault PROPERTIES
        WIN32_EXECUTABLE $<CONFIG:Release>
    )
endif()
