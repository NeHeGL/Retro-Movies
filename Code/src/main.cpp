#include <windows.h>
#include <objbase.h>
#include <gdiplus.h>
#include "AppWindow.h"

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nCmdShow) {
    // Initialize GDI+ for JPEG decoding
    Gdiplus::GdiplusStartupInput gdipInput;
    ULONG_PTR gdipToken;
    Gdiplus::GdiplusStartup(&gdipToken, &gdipInput, nullptr);

    AppWindow app;
    if (!app.Create(hInst, nCmdShow)) return 1;
    app.Run();

    Gdiplus::GdiplusShutdown(gdipToken);
    return 0;
}
