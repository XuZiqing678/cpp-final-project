#include "../../KitchenPlay.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

#include <algorithm>
#include <chrono>
#include <memory>
#include <string>

namespace {
using namespace Gdiplus;
using namespace restaurant;
using Clock = std::chrono::steady_clock;

std::wstring wide(const std::string& text) {
    const auto length = static_cast<int>(text.size());
    if (!length) return {};
    std::wstring result(MultiByteToWideChar(CP_UTF8, 0, text.data(), length, nullptr, 0), L' ');
    if (!result.empty()) {
        MultiByteToWideChar(CP_UTF8, 0, text.data(), length, &result[0], static_cast<int>(result.size()));
    }
    return result;
}

Color color(unsigned value) {
    return Color(255, (value >> 16) & 255, (value >> 8) & 255, value & 255);
}

std::wstring assetPath() {
    std::wstring path(32768, L'\0');
    const DWORD length = GetModuleFileNameW(nullptr, &path[0], static_cast<DWORD>(path.size()));
    if (!length || length >= path.size()) return L"characters\\baker.png";
    path.resize(length);
    return path.substr(0, path.find_last_of(L"\\/") + 1) + L"characters\\baker.png";
}

bool mapKey(WPARAM input, PlayKey& key) {
    switch (input) {
        case 'A': key = PlayKey::Left; break;
        case 'D': key = PlayKey::Right; break;
        case 'W': key = PlayKey::Up; break;
        case 'S': key = PlayKey::Down; break;
        case 'F': key = PlayKey::Use; break;
        case VK_ESCAPE: key = PlayKey::Pause; break;
        default: return false;
    }
    return true;
}

void drawPanel(Graphics& surface, const Tile& tile) {
    const Box b = tile.box;
    SolidBrush brush(color(tile.color));
    const float r = std::min(tile.radius, std::min(b.w, b.h) / 2);
    if (r <= 0) {
        surface.FillRectangle(&brush, b.x, b.y, b.w, b.h);
        return;
    }
    const float d = r * 2;
    GraphicsPath outline;
    outline.AddArc(b.x, b.y, d, d, 180, 90);
    outline.AddArc(b.x + b.w - d, b.y, d, d, 270, 90);
    outline.AddArc(b.x + b.w - d, b.y + b.h - d, d, d, 0, 90);
    outline.AddArc(b.x, b.y + b.h - d, d, d, 90, 90);
    outline.CloseFigure();
    surface.FillPath(&brush, &outline);
}

void drawBoard(Graphics& surface, const Board& board, Bitmap& baker) {
    surface.SetSmoothingMode(SmoothingModeAntiAlias);
    FontFamily cjk(L"Microsoft YaHei");
    StringFormat format;
    format.SetAlignment(StringAlignmentCenter);
    format.SetLineAlignment(StringAlignmentCenter);
    format.SetFormatFlags(StringFormatFlagsNoWrap);
    for (const Tile& tile : board.tiles) {
        if (tile.text.empty()) {
            drawPanel(surface, tile);
            continue;
        }
        const std::wstring label = wide(tile.text);
        const auto count = static_cast<INT>(label.size());
        const auto style = tile.fontSize >= 24 ? FontStyleBold : FontStyleRegular;
        Font desired(&cjk, tile.fontSize, style, UnitPixel);
        RectF measured;
        surface.MeasureString(label.c_str(), count, &desired, PointF(0, 0), &measured);
        const float actual = std::min(tile.fontSize,
            tile.fontSize * tile.box.w / std::max(1.f, measured.Width));
        Font font(&cjk, actual, style, UnitPixel);
        SolidBrush brush(color(tile.color));
        surface.DrawString(label.c_str(), count, &font,
            RectF(tile.box.x, tile.box.y, tile.box.w, tile.box.h), &format, &brush);
    }
    if (board.chefImage.w > 0) {
        const Box b = board.chefImage;
        surface.SetInterpolationMode(InterpolationModeNearestNeighbor);
        surface.SetPixelOffsetMode(PixelOffsetModeHalf);
        surface.DrawImage(&baker, RectF(b.x, b.y, b.w, b.h),
                          32.f * board.chefColumn, 32.f * board.chefRow, 32, 32, UnitPixel);
    }
}

struct WindowState {
    KitchenPlay game;
    std::unique_ptr<Bitmap> baker;
    std::unique_ptr<Bitmap> buffer;
    Clock::time_point last = Clock::now();

    void tick() {
        const auto now = Clock::now();
        game.advance(std::chrono::duration<double>(now - last).count());
        last = now;
    }

    RectF viewport(int width, int height) const {
        const float scale = std::min(width / 1280.f, height / 720.f);
        return {(width - 1280 * scale) / 2, (height - 720 * scale) / 2,
                1280 * scale, 720 * scale};
    }

    void paint(HWND window) {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(window, &ps);
        RECT client{};
        GetClientRect(window, &client);
        const int width = client.right, height = client.bottom;
        if (width > 0 && height > 0) {
            if (!buffer || buffer->GetWidth() != static_cast<UINT>(width) ||
                buffer->GetHeight() != static_cast<UINT>(height)) {
                buffer.reset(new Bitmap(width, height, PixelFormat32bppPARGB));
            }
            {
                Graphics surface(buffer.get());
                surface.Clear(color(0x202e30));
                const auto frame = viewport(width, height);
                surface.TranslateTransform(frame.X, frame.Y);
                surface.ScaleTransform(frame.Width / 1280, frame.Height / 720);
                drawBoard(surface, game.draw(true), *baker);
            }
            Graphics target(dc);
            target.DrawImage(buffer.get(), 0, 0, width, height);
        }
        EndPaint(window, &ps);
    }
};

LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
    }
    auto* state = reinterpret_cast<WindowState*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (!state) return DefWindowProcW(window, message, wParam, lParam);

    switch (message) {
        case WM_CREATE:
            if (!SetTimer(window, 1, 16, nullptr)) return -1;
            return 0;
        case WM_TIMER:
            state->tick();
            if (state->game.board().session().state() == SessionState::Playing) {
                InvalidateRect(window, nullptr, FALSE);
            } else if (IsWindowVisible(window)) {
                InvalidateRect(window, nullptr, FALSE);
            }
            return 0;
        case WM_PAINT:
            state->paint(window);
            return 0;
        case WM_ERASEBKGND:
            return 1;
        case WM_GETMINMAXINFO: {
            auto* minimum = reinterpret_cast<MINMAXINFO*>(lParam);
            minimum->ptMinTrackSize = {660, 405};
            return 0;
        }
        case WM_LBUTTONDOWN: {
            RECT client{};
            GetClientRect(window, &client);
            const RectF frame = state->viewport(client.right, client.bottom);
            const float x = static_cast<short>(LOWORD(lParam));
            const float y = static_cast<short>(HIWORD(lParam));
            if (frame.Width > 0 && frame.Height > 0 && frame.Contains(x, y)) {
                state->tick();
                state->game.press(state->game.draw(true).hit(
                    (x - frame.X) * 1280 / frame.Width, (y - frame.Y) * 720 / frame.Height));
                InvalidateRect(window, nullptr, FALSE);
            }
            return 0;
        }
        case WM_KEYDOWN:
        case WM_KEYUP: {
            PlayKey key;
            if (!mapKey(wParam, key)) break;
            state->tick();
            state->game.key(key, message == WM_KEYDOWN);
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        }
        case WM_KILLFOCUS:
            state->game.clearInput();
            if (state->game.board().session().state() == SessionState::Playing) {
                state->game.press(Action::Pause);
                InvalidateRect(window, nullptr, FALSE);
            }
            return 0;
        case WM_DESTROY:
            KillTimer(window, 1);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

int run(HINSTANCE instance, int show) {
    WindowState state;
    state.baker.reset(new Bitmap(assetPath().c_str(), FALSE));
    if (state.baker->GetLastStatus() != Ok || state.baker->GetWidth() != 192 ||
        state.baker->GetHeight() != 128) {
        MessageBoxW(nullptr, L"请解压整个运行包，保留 characters\\baker.png。",
                    L"限时餐厅", MB_OK | MB_ICONERROR);
        return 1;
    }
    WNDCLASSW definition{};
    definition.lpfnWndProc = windowProc;
    definition.hInstance = instance;
    definition.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    definition.lpszClassName = L"RestaurantWindowsPreview";
    if (!RegisterClassW(&definition)) return 1;
    RECT screen{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &screen, 0);
    const int workWidth = screen.right - screen.left;
    const int width = std::min(1280, std::max(660, workWidth - 80));
    const int height = width * 9 / 16;
    RECT windowSize{0, 0, width, height};
    AdjustWindowRect(&windowSize, WS_OVERLAPPEDWINDOW, FALSE);
    const HWND window = CreateWindowW(definition.lpszClassName, L"限时餐厅 · C 模块可玩验证版",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, windowSize.right - windowSize.left,
        windowSize.bottom - windowSize.top, nullptr, nullptr, instance, &state);
    if (!window) return 1;
    ShowWindow(window, show);
    MSG message{};
    BOOL received;
    while ((received = GetMessageW(&message, nullptr, 0, 0)) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return received < 0 ? 1 : static_cast<int>(message.wParam);
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int show) {
    ULONG_PTR token = 0;
    GdiplusStartupInput input;
    if (GdiplusStartup(&token, &input, nullptr) != Ok) return 1;
    const int result = run(instance, show);
    GdiplusShutdown(token);
    return result;
}
