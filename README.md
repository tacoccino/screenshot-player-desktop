# 🎞️ FrameVault — Precision Video Capture

> A native desktop video player for Mac and Windows focused on frame-accurate screenshot capture, post-processing, and full hotkey customization.

![C++](https://img.shields.io/badge/C++-17-00599C?style=flat-square&logo=cplusplus)
![Qt](https://img.shields.io/badge/Qt-6-41CD52?style=flat-square&logo=qt)
![FFmpeg](https://img.shields.io/badge/FFmpeg-latest-007808?style=flat-square&logo=ffmpeg)
![CMake](https://img.shields.io/badge/CMake-3.20+-064F8C?style=flat-square&logo=cmake)
![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20macOS-lightgrey?style=flat-square)

---

## ✨ Features

- **Frame-accurate stepping** — previous/next frame via FFmpeg, exact to the sample
- **Custom timeline scrubber** — click or drag to any position with live timecode preview
- **High-quality screenshots** — captured at native video resolution via FFmpeg frame extraction
- **Post-processing FX** — sharpness (unsharp mask), saturation, brightness, contrast, film grain — all baked into saved screenshots
- **Subtitle support** — load `.srt` files, overlay rendered on playback, burnt into screenshots
- **Color space tagging** — Rec.709, Rec.2020, DCI-P3, sRGB, ACES (metadata label)
- **Custom filename templates** — `{video}`, `{timecode}`, `{counter}`, `{colorspace}` variables
- **Native folder saving** — screenshots go straight to a folder you choose, no browser downloads
- **Fully customizable hotkeys** — rebind any action in Settings
- **Drag & drop** — drop a video or .srt file directly onto the window
- **Screenshot gallery dock** — thumbnail strip of recent captures with filenames
- **Settings persistence** — all preferences saved across sessions via QSettings

---

## 📋 Requirements

| Requirement | Version | Notes |
|---|---|---|
| Qt 6 | 6.5+ | Multimedia + MultimediaWidgets modules required |
| FFmpeg | 6.x / 7.x | Dev headers + shared libs |
| CMake | 3.20+ | |
| MSVC | 2019 or 2022 | Windows only |
| Xcode CLT | Latest | macOS only (`xcode-select --install`) |

---

## 🚀 Quick Start

### macOS

**1. Install dependencies (Homebrew)**
```bash
brew install qt ffmpeg cmake
```

**2. Clone & build**
```bash
git clone https://github.com/yourusername/framevault.git
cd framevault
chmod +x launch.sh
./launch.sh
```

The script auto-detects Qt and FFmpeg, configures CMake, builds, and launches the app.

For a debug build:
```bash
./launch.sh Debug
```

---

### Windows

**1. Install Qt 6**

Download the Qt Online Installer from [qt.io/download-open-source](https://www.qt.io/download-open-source).
Select: `Qt 6.x.x → MSVC 2019 64-bit` (or MSVC 2022 64-bit).

**2. Install FFmpeg dev build**

Download the latest `ffmpeg-master-latest-win64-gpl-shared.zip` from:
[github.com/BtbN/FFmpeg-Builds/releases](https://github.com/BtbN/FFmpeg-Builds/releases)

Extract it to `C:\ffmpeg` (or any folder — just update `FFMPEG_ROOT` in `launch.bat`).

**3. Install CMake**

Download from [cmake.org](https://cmake.org/download/) — tick "Add to PATH" during install.

**4. Edit launch.bat**

Open `launch.bat` and update the config section at the top:
```bat
set QT_ROOT=C:\Qt\6.7.0\msvc2019_64    :: adjust to your Qt version/kit
set FFMPEG_ROOT=C:\ffmpeg               :: wherever you extracted FFmpeg
set CMAKE_GENERATOR=Visual Studio 17 2022  :: or "Visual Studio 16 2019"
```

**5. Build & run**
```
Double-click launch.bat
```

The script will configure, build, copy FFmpeg DLLs, run `windeployqt`, and launch the app.

---

## 🗂️ Project Structure

```
framevault/
├── CMakeLists.txt
├── launch.sh                   macOS / Linux build & run
├── launch.bat                  Windows build & run
├── README.md
└── src/
    ├── main.cpp                Entry point, dark palette setup
    ├── MainWindow.h/.cpp       Central hub — wires all systems together
    ├── VideoPlayer.h/.cpp      QMediaPlayer wrapper, subtitle overlay
    ├── VideoControls.h/.cpp    Transport bar (play, scrub, snap, etc.)
    ├── TimelineWidget.h/.cpp   Custom painted scrubber with hover timecode
    ├── FrameExtractor.h/.cpp   FFmpeg-based exact frame seeking & decode
    ├── PostProcessor.h/.cpp    Pixel-level FX (sharpen, sat, bright, grain)
    ├── SubtitleParser.h/.cpp   SRT parser + subtitle lookup by timestamp
    ├── ScreenshotManager.h/.cpp Capture, FX bake, subtitle burn, save to disk
    ├── HotkeyManager.h/.cpp    Rebindable hotkeys with QSettings persistence
    └── SettingsDialog.h/.cpp   Settings UI (screenshots, FX, hotkeys)
```

---

## 🎮 Default Hotkeys

| Action | Key |
|---|---|
| Play / Pause | `Space` |
| Previous Frame | `←` |
| Next Frame | `→` |
| Take Screenshot | `S` |
| Toggle Subtitles | `C` |
| Seek Back 5s | `J` |
| Seek Forward 5s | `L` |
| Mute Toggle | `M` |
| Fullscreen | `F` |

All hotkeys are rebindable via **Settings → Hotkeys**.

---

## 📸 Filename Templates

| Variable | Description | Example |
|---|---|---|
| `{video}` | Source filename (no extension) | `my_clip` |
| `{timecode}` | Current timecode | `00-01-23-456` |
| `{counter}` | Auto-incrementing number (4 digits) | `0001` |
| `{colorspace}` | Active color space label | `Rec.709` |

**Default:** `{video}_{timecode}_{counter}`
**Output:** `my_clip_00-01-23-456_0001.png`

---

## 🎨 Post-Processing FX

Applied live as a preview on the video widget, and baked into screenshots at native resolution.

| Effect | Range | Method |
|---|---|---|
| Sharpness | 0–100 | Unsharp mask (3×3 box blur + difference) |
| Saturation | 0–200% | Luminance-weighted per-pixel desaturation |
| Brightness | 50–150% | Scalar multiplication per channel |
| Contrast | 50–150% | Mid-point stretch around 128 |
| Film Grain | 0–100 | Per-pixel random noise (QRandomGenerator) |

---

## 🛠️ Manual CMake Build

If you prefer to build manually without the launch scripts:

**macOS / Linux**
```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j$(nproc)
./FrameVault
```

**Windows (from a Visual Studio Developer Command Prompt)**
```bat
mkdir build && cd build
cmake .. -G "Visual Studio 17 2022" -A x64 ^
    -DCMAKE_PREFIX_PATH="C:\Qt\6.7.0\msvc2019_64" ^
    -DFFMPEG_ROOT="C:\ffmpeg"
cmake --build . --config Release
```

---

## 🐛 Troubleshooting

**`avcodec.h not found`**
FFmpeg headers are missing or `FFMPEG_ROOT` is set incorrectly. Verify:
```
FFMPEG_ROOT/
├── include/
│   ├── libavcodec/avcodec.h   ← must exist
│   ├── libavformat/
│   ├── libavutil/
│   └── libswscale/
└── lib/
    ├── avcodec.lib            (Windows)
    └── ...
```

**`Qt6Multimedia not found`**
Re-run the Qt installer and make sure the `Qt Multimedia` component is checked under your kit.

**Blank video on macOS**
Qt6 multimedia on macOS requires the `AVFoundation` backend. Ensure you're running macOS 12+ and Qt 6.5+.

**Frame stepping is slow**
Frame extraction via FFmpeg involves seeking to a keyframe then decoding forward — this is expected for heavily compressed formats. ProRes or high-bitrate sources will step faster.

---

## 🤝 Contributing

Pull requests welcome. For major changes, open an issue first.

1. Fork the repo
2. Create a feature branch (`git checkout -b feature/my-feature`)
3. Commit changes (`git commit -m 'Add my feature'`)
4. Push (`git push origin feature/my-feature`)
5. Open a Pull Request

---

## 📄 License

MIT © [Your Name](https://github.com/yourusername)
