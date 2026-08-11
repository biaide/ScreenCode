# Changelog

## 0.1.5
- Selection mode now visibly dims the entire frozen desktop to 50% brightness immediately after launch.
- The active selection is restored to full brightness, matching the interaction model of the Windows Snipping Tool more closely.
- Replaced runtime `AlphaBlend` dimming with a precomputed in-memory dimmed DIB for more consistent behavior on RDP/Windows Server/display-driver combinations.
- Increased the selection outline from 1 px to 2 px.
- No image is written to disk; both original and dimmed surfaces exist only in memory until the process exits.
- Removed the now-unused `msimg32` link dependency.
- Windows 11 x64-only policy unchanged.

## 0.1.4
- Fixed final-link failure `CVT1100` / `LNK1123` caused by two `RT_MANIFEST` resources using ID 1.
- Removed the hand-embedded application manifest from `resource.rc`.
- Kept CMake/MSVC's normal executable manifest as the single embedded manifest.
- Per-Monitor V2 DPI awareness remains enabled programmatically before the overlay window is created.
- Windows 11 x64-only policy unchanged.

## 0.1.3

- Fix ZXing-C++ build-tree include: use `ZXingCpp.h` because the `ZXing::ZXing` build target exports `core/src` directly.
- Keep Windows 11 x64-only policy.
- Replace the build BAT with an ASCII/no-BOM script to avoid CMD interpreting the UTF-8 BOM as part of `@echo off`.

## 0.1.2

- Fixed Visual Studio discovery in `build-release.bat` when Visual Studio is installed under `C:\Program Files\...`.
- Removed the fragile `for /f` nested-command quoting path that could execute `C:\Program` by mistake.
- Build script now initializes MSVC explicitly as x64/host-x64.
- CMake now rejects 32-bit/x86 builds and non-MSVC builds.
- Project policy is Windows 11 x64 only.
