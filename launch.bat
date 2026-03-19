@echo off
:: ──────────────────────────────────────────────────────
::  FrameVault — Build & Launch Script (Windows)
:: ──────────────────────────────────────────────────────
title FrameVault Build
color 0E
setlocal EnableDelayedExpansion

echo.
echo   ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^
echo   FRAMEVAULT  -  Precision Capture
echo   ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^  ^^^
echo.

:: ── Config — EDIT THESE if your paths differ ──────────────────────────────

:: Qt6 install root, e.g. C:\Qt\6.7.0\msvc2019_64
set QT_ROOT=C:\Qt\6.7.0\msvc2019_64

:: FFmpeg dev build root (must contain include\ and lib\ folders)
:: Download from https://github.com/BtbN/FFmpeg-Builds/releases
:: Get the ffmpeg-master-latest-win64-gpl-shared.zip build
set FFMPEG_ROOT=C:\ffmpeg

:: Generator — change to "Visual Studio 17 2022" for VS 2022
set CMAKE_GENERATOR=Visual Studio 17 2022

:: Build type: Release or Debug
set BUILD_TYPE=Release

:: ── Dependency checks ─────────────────────────────────────────────────────

echo   [CHECK] Looking for CMake...
where cmake >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo   [ERROR] CMake not found. Install from https://cmake.org
    echo           Make sure to tick "Add to PATH" during install.
    pause
    exit /b 1
)
for /f "tokens=*" %%v in ('cmake --version ^| findstr /r "cmake version"') do (
    echo   [OK] %%v
)

echo   [CHECK] Looking for Qt6 at %QT_ROOT%...
if not exist "%QT_ROOT%\lib\cmake\Qt6" (
    echo   [ERROR] Qt6 not found at %QT_ROOT%
    echo           Install Qt6 from https://www.qt.io/download-open-source
    echo           Then update QT_ROOT at the top of this script.
    pause
    exit /b 1
)
echo   [OK] Qt6 found.

echo   [CHECK] Looking for FFmpeg at %FFMPEG_ROOT%...
if not exist "%FFMPEG_ROOT%\include\libavcodec\avcodec.h" (
    echo   [ERROR] FFmpeg headers not found at %FFMPEG_ROOT%\include
    echo           Download from https://github.com/BtbN/FFmpeg-Builds/releases
    echo           Extract and update FFMPEG_ROOT at the top of this script.
    pause
    exit /b 1
)
echo   [OK] FFmpeg found.

echo.

:: ── Configure ─────────────────────────────────────────────────────────────

set BUILD_DIR=build

echo   [CMAKE] Configuring...
cmake -S . -B %BUILD_DIR% ^
    -G "%CMAKE_GENERATOR%" ^
    -A x64 ^
    -DCMAKE_BUILD_TYPE=%BUILD_TYPE% ^
    -DCMAKE_PREFIX_PATH="%QT_ROOT%" ^
    -DFFMPEG_ROOT="%FFMPEG_ROOT%"

if %ERRORLEVEL% neq 0 (
    echo.
    echo   [ERROR] CMake configuration failed.
    pause
    exit /b 1
)

:: ── Build ─────────────────────────────────────────────────────────────────

echo.
echo   [BUILD] Compiling FrameVault...
cmake --build %BUILD_DIR% --config %BUILD_TYPE% --parallel

if %ERRORLEVEL% neq 0 (
    echo.
    echo   [ERROR] Build failed. Check the output above.
    pause
    exit /b 1
)

echo.
echo   [OK] Build successful.
echo.

:: ── Copy FFmpeg DLLs next to the exe ─────────────────────────────────────

set EXE_DIR=%BUILD_DIR%\%BUILD_TYPE%

echo   [SETUP] Copying FFmpeg DLLs...
for %%f in (avcodec avformat avutil swscale swresample) do (
    if exist "%FFMPEG_ROOT%\bin\%%f-*.dll" (
        copy /Y "%FFMPEG_ROOT%\bin\%%f-*.dll" "%EXE_DIR%\" >nul
        echo          %%f DLL copied.
    )
)

:: Copy Qt DLLs (windeployqt handles this properly)
echo   [SETUP] Running windeployqt...
set WINDEPLOY=%QT_ROOT%\bin\windeployqt.exe
if exist "%WINDEPLOY%" (
    "%WINDEPLOY%" "%EXE_DIR%\FrameVault.exe" --no-translations --release
    echo   [OK] Qt runtime deployed.
) else (
    echo   [WARN] windeployqt not found — Qt DLLs may be missing at runtime.
    echo          Expected: %WINDEPLOY%
)

:: ── Launch ────────────────────────────────────────────────────────────────

echo.
echo   [LAUNCH] Starting FrameVault...
echo.

if exist "%EXE_DIR%\FrameVault.exe" (
    start "" "%EXE_DIR%\FrameVault.exe"
) else (
    echo   [ERROR] Executable not found at %EXE_DIR%\FrameVault.exe
    pause
    exit /b 1
)

endlocal
