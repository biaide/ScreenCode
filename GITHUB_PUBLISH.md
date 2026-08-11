# GitHub publishing copy

## Repository name

`ScreenCode`

## Short description

A tiny native Windows screen barcode scanner — launch, select, copy, exit.

## Slightly longer description

Select any barcode directly from your screen and copy its decoded text to the clipboard. Native Win32 C++, single EXE, no screenshots saved, no history, no background process.

## Topics

`windows` `windows11` `win32` `cpp` `qrcode` `barcode` `zxing` `clipboard` `screenshot` `utility`

## README hero

# ScreenCode

**Launch. Select. Copy. Exit.**

ScreenCode is a tiny native Windows utility for reading QR codes and other barcodes directly from the screen.

Run the EXE, drag around a code, and release the mouse. If decoding succeeds, the decoded text is already in your clipboard. If it fails, nothing happens.

No screenshot files. No history. No tray icon. No background service. No network access at runtime.

## Release title

`ScreenCode v0.1.5 — first public build`

## Release notes

ScreenCode is a minimal native Windows screen barcode scanner.

- Launch the EXE and the screen immediately enters a dimmed selection mode.
- Drag around a QR code, Data Matrix, Aztec, PDF417, Code 128, EAN/UPC, or another ZXing-readable barcode.
- Release the mouse and the decoded content is copied directly to the clipboard.
- If nothing readable is found, ScreenCode exits silently and leaves the clipboard unchanged.
- Screenshots are never saved to disk.
- No tray process, history, settings, telemetry, or runtime network access.
- Windows 11 x64 only.
- Microsoft Visual C++ v14 Redistributable x64 is required.

## Chinese announcement

### 一个只做一件事的 Windows 屏幕扫码工具：ScreenCode

电脑屏幕上看到二维码/条形码时，我不想先截图、保存图片、打开扫码软件，再复制结果。

所以做了 ScreenCode：

**双击 → 框选 → 内容已经在剪贴板 → 程序退出。**

它没有主界面，没有托盘，没有历史记录，也不会把截图保存到磁盘。框选失败时什么都不会弹，原剪贴板也不会被修改。

支持 QR Code、Data Matrix、Aztec、PDF417、Code 128、EAN/UPC 等 ZXing-C++ 可读取的码制。

技术上是原生 Win32 C++，Windows 11 x64 only。ZXing-C++ 静态链接进 EXE，程序运行时不联网。

项目适合放到桌面、开始菜单，或者给快捷方式设置一个全局快捷键，当成 Windows 自己的一项小功能来用。

## English launch post

### ScreenCode — launch, select, copy, exit

I wanted a Windows utility that does exactly one thing:

1. Launch it.
2. Drag around a barcode on the screen.
3. The decoded text is copied to the clipboard.
4. The process exits.

No screenshot files, no history, no tray icon, no settings window, and no runtime network access. If decoding fails, nothing pops up and the clipboard is left unchanged.

ScreenCode is native Win32 C++, Windows 11 x64 only, and uses ZXing-C++ for QR Code, Data Matrix, Aztec, PDF417, Code 128, EAN/UPC and other supported formats.
