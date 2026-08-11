# ScreenCode

A tiny native Windows utility for decoding barcodes directly from the screen.

**Launch → select an area → decoded text is copied to the clipboard → exit.**

Nothing is saved to disk. Nothing stays running. If no readable barcode is found, nothing happens.

## Features

- Native Win32 C++ application
- Windows-style selection overlay: the frozen desktop dims immediately, while the selected area stays at full brightness
- Windows 11 x64 focused
- Single application EXE
- No tray icon, settings window, history, logging, network access, or temporary screenshots
- Screen image exists only in memory while the program is running
- Supports all barcode formats readable by ZXing-C++, including QR Code, Data Matrix, Aztec, PDF417, Code 128, Code 39, Code 93, EAN/UPC, ITF, DataBar, MaxiCode, Telepen, and others
- Multi-monitor virtual desktop capture
- Per-monitor DPI aware
- `Esc` or right click cancels silently
- If multiple codes are inside the selection, the code nearest the selection center is copied

## Usage

1. Run `ScreenCode.exe`.
2. Drag a rectangle around a barcode.
3. Release the left mouse button.
4. Paste with `Ctrl+V`.

If decoding fails, the clipboard is left unchanged and the program exits silently.

## Requirements

- Windows 11 x64
- Microsoft Visual C++ v14 Redistributable x64, at least as new as the MSVC toolset used to build the release

## Build

### Required tools

Install Visual Studio 2026 and select **Desktop development with C++**. Make sure these components are installed:

- MSVC v145 x64/x86 Build Tools
- Windows 11 x64 SDK
- C++ CMake tools for Windows

### Build

Run:

```bat
build-release.bat
```

The script initializes the native x64 MSVC environment and uses the CMake + Ninja bundled with Visual Studio 2026.

The executable will be created at:

```text
dist\ScreenCode.exe
```

You can also run:

```bat
build-release.bat
```

The first CMake configure downloads the pinned official ZXing-C++ v3.1.0 release archive automatically; Git is not required just to build ScreenCode.

## Runtime/linking model

- ScreenCode uses `/MD` in Release builds, so the Microsoft Visual C++ Runtime is not embedded in the EXE.
- ZXing-C++ is built as a static library and linked into `ScreenCode.exe`.
- ZXing writers, examples, tests, wrappers, and C API are disabled.

## Privacy

ScreenCode does not save screenshots, keep history, write logs, or access the network at runtime. The selected pixels are decoded from memory and released when the process exits.

## Third-party software

Barcode decoding is provided by [ZXing-C++](https://github.com/zxing-cpp/zxing-cpp), licensed under the Apache License 2.0. See `THIRD_PARTY_NOTICES.md`.

## License

ScreenCode is released under the MIT License. See `LICENSE`.


## Architecture policy

ScreenCode is intentionally **Windows 11 x64 only**. There is no x86/32-bit build and no compatibility target for 32-bit Windows 10.
