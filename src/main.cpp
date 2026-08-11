#include <windows.h>
#include <windowsx.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>

#include "ZXingCpp.h"

namespace {

constexpr int kDimDivisor = 2; // 50% brightness outside the selection
constexpr int kMinSelectionSize = 4;
constexpr wchar_t kWindowClassName[] = L"ScreenCodeSelectionOverlay";
constexpr wchar_t kMutexName[] = L"Local\\ScreenCode.SingleInstance";

struct ScreenCapture {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
    int stride = 0;
    HDC memoryDc = nullptr;
    HBITMAP bitmap = nullptr;
    HGDIOBJ oldBitmap = nullptr;
    void* pixels = nullptr;

    HDC dimmedDc = nullptr;
    HBITMAP dimmedBitmap = nullptr;
    HGDIOBJ oldDimmedBitmap = nullptr;
    void* dimmedPixels = nullptr;

    ~ScreenCapture()
    {
        reset();
    }

    void reset()
    {
        if (memoryDc && oldBitmap)
            SelectObject(memoryDc, oldBitmap);
        if (dimmedDc && oldDimmedBitmap)
            SelectObject(dimmedDc, oldDimmedBitmap);

        if (bitmap)
            DeleteObject(bitmap);
        if (dimmedBitmap)
            DeleteObject(dimmedBitmap);

        if (memoryDc)
            DeleteDC(memoryDc);
        if (dimmedDc)
            DeleteDC(dimmedDc);

        memoryDc = nullptr;
        bitmap = nullptr;
        oldBitmap = nullptr;
        pixels = nullptr;

        dimmedDc = nullptr;
        dimmedBitmap = nullptr;
        oldDimmedBitmap = nullptr;
        dimmedPixels = nullptr;

        width = height = stride = 0;
    }

    bool captureVirtualDesktop()
    {
        reset();

        x = GetSystemMetrics(SM_XVIRTUALSCREEN);
        y = GetSystemMetrics(SM_YVIRTUALSCREEN);
        width = GetSystemMetrics(SM_CXVIRTUALSCREEN);
        height = GetSystemMetrics(SM_CYVIRTUALSCREEN);

        if (width <= 0 || height <= 0)
            return false;

        HDC screenDc = GetDC(nullptr);
        if (!screenDc)
            return false;

        memoryDc = CreateCompatibleDC(screenDc);
        dimmedDc = CreateCompatibleDC(screenDc);
        if (!memoryDc || !dimmedDc) {
            ReleaseDC(nullptr, screenDc);
            reset();
            return false;
        }

        BITMAPINFO bmi{};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = width;
        bmi.bmiHeader.biHeight = -height; // top-down DIB
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;

        bitmap = CreateDIBSection(screenDc, &bmi, DIB_RGB_COLORS, &pixels, nullptr, 0);
        dimmedBitmap = CreateDIBSection(screenDc, &bmi, DIB_RGB_COLORS, &dimmedPixels, nullptr, 0);

        if (!bitmap || !pixels || !dimmedBitmap || !dimmedPixels) {
            ReleaseDC(nullptr, screenDc);
            reset();
            return false;
        }

        oldBitmap = SelectObject(memoryDc, bitmap);
        oldDimmedBitmap = SelectObject(dimmedDc, dimmedBitmap);
        stride = width * 4;

        const BOOL ok = BitBlt(
            memoryDc,
            0,
            0,
            width,
            height,
            screenDc,
            x,
            y,
            SRCCOPY | CAPTUREBLT);

        ReleaseDC(nullptr, screenDc);

        if (!ok) {
            reset();
            return false;
        }

        // Build a second in-memory surface at exactly 50% brightness.
        // This is more reliable than AlphaBlend on remote sessions / unusual
        // display drivers and makes selection mode obvious immediately.
        const auto* src = static_cast<const uint8_t*>(pixels);
        auto* dst = static_cast<uint8_t*>(dimmedPixels);
        const size_t byteCount =
            static_cast<size_t>(stride) * static_cast<size_t>(height);

        for (size_t i = 0; i + 3 < byteCount; i += 4) {
            dst[i + 0] = static_cast<uint8_t>(src[i + 0] / kDimDivisor); // B
            dst[i + 1] = static_cast<uint8_t>(src[i + 1] / kDimDivisor); // G
            dst[i + 2] = static_cast<uint8_t>(src[i + 2] / kDimDivisor); // R
            dst[i + 3] = src[i + 3];
        }

        return true;
    }
};

ScreenCapture gCapture;
POINT gDragStart{};
POINT gDragCurrent{};
bool gDragging = false;

POINT ClampToClient(HWND hwnd, POINT pt)
{
    RECT client{};
    GetClientRect(hwnd, &client);
    pt.x = std::clamp(pt.x, client.left, client.right);
    pt.y = std::clamp(pt.y, client.top, client.bottom);
    return pt;
}

RECT NormalizeSelection()
{
    RECT r{};
    r.left = std::min(gDragStart.x, gDragCurrent.x);
    r.top = std::min(gDragStart.y, gDragCurrent.y);
    r.right = std::max(gDragStart.x, gDragCurrent.x);
    r.bottom = std::max(gDragStart.y, gDragCurrent.y);
    return r;
}

bool HasUsableSelection(const RECT& r)
{
    return (r.right - r.left) >= kMinSelectionSize &&
           (r.bottom - r.top) >= kMinSelectionSize;
}

void PaintOverlay(HWND hwnd)
{
    PAINTSTRUCT ps{};
    HDC hdc = BeginPaint(hwnd, &ps);
    if (!hdc)
        return;

    RECT client{};
    GetClientRect(hwnd, &client);

    // The entire frozen desktop is visibly dimmed as soon as selection mode starts.
    BitBlt(
        hdc,
        0,
        0,
        gCapture.width,
        gCapture.height,
        gCapture.dimmedDc,
        0,
        0,
        SRCCOPY);

    // Restore the selected part to full brightness and outline it.
    if (gDragging) {
        const RECT selection = NormalizeSelection();
        if (selection.right > selection.left && selection.bottom > selection.top) {
            BitBlt(
                hdc,
                selection.left,
                selection.top,
                selection.right - selection.left,
                selection.bottom - selection.top,
                gCapture.memoryDc,
                selection.left,
                selection.top,
                SRCCOPY);

            HPEN pen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
            if (pen) {
                HGDIOBJ oldPen = SelectObject(hdc, pen);
                HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));
                Rectangle(hdc, selection.left, selection.top, selection.right, selection.bottom);
                SelectObject(hdc, oldBrush);
                SelectObject(hdc, oldPen);
                DeleteObject(pen);
            }
        }
    }

    EndPaint(hwnd, &ps);
}

std::wstring Utf8ToWide(const std::string& utf8)
{
    if (utf8.empty())
        return {};

    int count = MultiByteToWideChar(
        CP_UTF8,
        MB_ERR_INVALID_CHARS,
        utf8.data(),
        static_cast<int>(utf8.size()),
        nullptr,
        0);

    if (count <= 0) {
        count = MultiByteToWideChar(
            CP_UTF8,
            0,
            utf8.data(),
            static_cast<int>(utf8.size()),
            nullptr,
            0);
    }

    if (count <= 0)
        return {};

    std::wstring result(static_cast<size_t>(count), L'\0');
    if (MultiByteToWideChar(
            CP_UTF8,
            0,
            utf8.data(),
            static_cast<int>(utf8.size()),
            result.data(),
            count) <= 0) {
        return {};
    }

    return result;
}

bool CopyTextToClipboard(HWND owner, const std::string& utf8)
{
    const std::wstring text = Utf8ToWide(utf8);
    if (text.empty())
        return false;

    const SIZE_T bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!memory)
        return false;

    void* target = GlobalLock(memory);
    if (!target) {
        GlobalFree(memory);
        return false;
    }

    memcpy(target, text.c_str(), bytes);
    GlobalUnlock(memory);

    bool opened = false;
    for (int attempt = 0; attempt < 8; ++attempt) {
        if (OpenClipboard(owner)) {
            opened = true;
            break;
        }
        Sleep(5);
    }

    if (!opened) {
        GlobalFree(memory);
        return false;
    }

    bool success = false;
    if (EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, memory)) {
        // Ownership transferred to the system.
        memory = nullptr;
        success = true;
    }

    if (memory)
        GlobalFree(memory);

    CloseClipboard();
    return success;
}

std::string DecodeSelection(const RECT& selection)
{
    if (!gCapture.pixels || !HasUsableSelection(selection))
        return {};

    try {
        ZXing::ImageView fullImage(
            static_cast<const uint8_t*>(gCapture.pixels),
            gCapture.width,
            gCapture.height,
            ZXing::ImageFormat::BGRA,
            gCapture.stride);

        ZXing::ImageView selectedImage = fullImage.cropped(
            selection.left,
            selection.top,
            selection.right - selection.left,
            selection.bottom - selection.top);

        ZXing::ReaderOptions options;
        options
            .formats(ZXing::BarcodeFormat::AllReadable)
            .tryHarder(true)
            .tryRotate(true)
            .tryInvert(true)
            .tryDownscale(true)
            .maxNumberOfSymbols(16)
            .textMode(ZXing::TextMode::HRI);

        const auto barcodes = ZXing::ReadBarcodes(selectedImage, options);
        if (barcodes.empty())
            return {};

        // If the user accidentally includes several symbols, choose the one
        // closest to the center of the selected rectangle.
        const double targetX = selectedImage.width() / 2.0;
        const double targetY = selectedImage.height() / 2.0;
        double bestDistance = std::numeric_limits<double>::infinity();
        std::string bestText;

        for (const auto& barcode : barcodes) {
            if (!barcode.isValid())
                continue;

            const std::string text = barcode.text();
            if (text.empty())
                continue;

            const auto& position = barcode.position();
            double centerX = 0.0;
            double centerY = 0.0;
            for (const auto& point : position) {
                centerX += static_cast<double>(point.x);
                centerY += static_cast<double>(point.y);
            }
            centerX /= 4.0;
            centerY /= 4.0;

            const double dx = centerX - targetX;
            const double dy = centerY - targetY;
            const double distance = dx * dx + dy * dy;

            if (distance < bestDistance) {
                bestDistance = distance;
                bestText = text;
            }
        }

        return bestText;
    }
    catch (...) {
        // Deliberately silent: failure must not disturb the user.
        return {};
    }
}

void FinishSelection(HWND hwnd)
{
    const RECT selection = NormalizeSelection();

    // Make the overlay disappear before decoding.
    ShowWindow(hwnd, SW_HIDE);

    if (HasUsableSelection(selection)) {
        const std::string decoded = DecodeSelection(selection);
        if (!decoded.empty())
            CopyTextToClipboard(hwnd, decoded);
    }

    DestroyWindow(hwnd);
}

LRESULT CALLBACK OverlayWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_ERASEBKGND:
        return 1;

    case WM_SETCURSOR:
        SetCursor(LoadCursor(nullptr, IDC_CROSS));
        return TRUE;

    case WM_LBUTTONDOWN:
        gDragStart = ClampToClient(hwnd, POINT{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) });
        gDragCurrent = gDragStart;
        gDragging = true;
        SetCapture(hwnd);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;

    case WM_MOUSEMOVE:
        if (gDragging) {
            gDragCurrent = ClampToClient(hwnd, POINT{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) });
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;

    case WM_LBUTTONUP:
        if (gDragging) {
            gDragCurrent = ClampToClient(hwnd, POINT{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) });
            ReleaseCapture();
            FinishSelection(hwnd);
        }
        return 0;

    case WM_RBUTTONDOWN:
        DestroyWindow(hwnd);
        return 0;

    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            DestroyWindow(hwnd);
            return 0;
        }
        break;

    case WM_PAINT:
        PaintOverlay(hwnd);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    // ScreenCode targets Windows 11 x64 only. Set Per-Monitor V2 DPI awareness
    // before creating any window, so no custom application manifest is required.
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    HANDLE mutex = CreateMutexW(nullptr, FALSE, kMutexName);
    if (!mutex)
        return 0;

    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(mutex);
        return 0;
    }

    if (!gCapture.captureVirtualDesktop()) {
        CloseHandle(mutex);
        return 0;
    }

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.hInstance = instance;
    wc.lpfnWndProc = OverlayWndProc;
    wc.lpszClassName = kWindowClassName;
    wc.hCursor = LoadCursor(nullptr, IDC_CROSS);
    wc.hbrBackground = nullptr;
    wc.style = CS_HREDRAW | CS_VREDRAW;

    if (!RegisterClassExW(&wc)) {
        CloseHandle(mutex);
        return 0;
    }

    HWND hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        kWindowClassName,
        L"ScreenCode",
        WS_POPUP,
        gCapture.x,
        gCapture.y,
        gCapture.width,
        gCapture.height,
        nullptr,
        nullptr,
        instance,
        nullptr);

    if (!hwnd) {
        CloseHandle(mutex);
        return 0;
    }

    ShowWindow(hwnd, SW_SHOW);
    SetWindowPos(
        hwnd,
        HWND_TOPMOST,
        gCapture.x,
        gCapture.y,
        gCapture.width,
        gCapture.height,
        SWP_SHOWWINDOW);
    SetForegroundWindow(hwnd);
    SetFocus(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    CloseHandle(mutex);
    return 0;
}
