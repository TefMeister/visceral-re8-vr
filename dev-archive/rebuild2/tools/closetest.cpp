// closetest.cpp -- a stand-in for the game, for close-game.sh's test (closetest.sh): the windows Village has with the pretend headset, far off
// the screen and never in front. Asked to close by its own window (class "via") it ends with 0; by the preview's it ends with 0xC0000005, as
// the game does. "both", "game" (another class: the case of 2026-11-29) or "preview". Ends by itself (77) after 25 s.
#include <windows.h>
#include <string>

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_CLOSE) {
        wchar_t c[64] = L"";
        GetClassNameW(h, c, 64);
        ExitProcess(std::wstring(c) == L"OpenXR Simulator" ? 0xC0000005u : 0u);
    }
    if (m == WM_TIMER) ExitProcess(77);
    return DefWindowProcW(h, m, w, l);
}
static HWND window(const wchar_t* cls) {
    WNDCLASSW c{};
    c.lpfnWndProc = proc; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = cls;
    RegisterClassW(&c);
    HWND h = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, cls, cls, WS_POPUP, -32000, -32000, 40, 40, nullptr, nullptr, c.hInstance, nullptr);
    ShowWindow(h, SW_SHOWNOACTIVATE);
    return h;
}
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR args, int) {
    const std::string what = args;
    HWND h = window(what == "game" ? L"other" : what == "preview" ? L"OpenXR Simulator" : L"via");
    if (what == "both") h = window(L"OpenXR Simulator");   // made later = above it: what Windows calls the main window
    SetTimer(h, 1, 25000, nullptr);
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) DispatchMessageW(&m);
    return 0;
}
