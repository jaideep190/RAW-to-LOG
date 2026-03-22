// DNGViewer.cpp — entry point only
#include "resource.h"
#include "App.h"
#include "LUTs.h"
#include "Decoder.h"
#include "ImageProcessor.h"
#include "Renderer.h"
#include "Panels.h"
#include "Export.h"
#include <commdlg.h>
#include <thread>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "Comdlg32.lib")

static void ImportAssets(HWND hwnd)
{
    wchar_t buf[32768] = {};
    OPENFILENAME ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter = L"DNG Files\0*.dng\0All Files\0*.*\0";
    ofn.lpstrFile = buf;
    ofn.nMaxFile = _countof(buf);
    ofn.Flags = OFN_ALLOWMULTISELECT | OFN_EXPLORER | OFN_FILEMUSTEXIST;
    ofn.lpstrTitle = L"Import DNG Files";
    if (!GetOpenFileName(&ofn)) return;

    std::vector<std::wstring> paths;
    wchar_t* dir = buf, * p = buf + wcslen(buf) + 1;
    if (*p == L'\0') { paths.push_back(dir); }
    else { while (*p) { paths.push_back(std::wstring(dir) + L"\\" + p); p += wcslen(p) + 1; } }

    for (auto& path : paths) {
        int idx = (int)g_images.size();
        g_images.push_back({ path });
        std::thread([idx]() {
            LinearBuf lin = DecodeDNGLinear(g_images[idx].path, true);
            if (lin.data.empty()) return;
            Bitmap* thumb = ApplyTone(lin, ToneMode::Linear, 0.0f);
            { std::lock_guard<std::mutex> lk(g_mutex); g_images[idx].thumb = thumb; }
            InvalidateRect(g_hwnd, nullptr, FALSE);
            }).detach();
    }
    InvalidateRect(hwnd, nullptr, FALSE);
}

static bool PtIn(int x, int y, const RECT& r) {
    return x >= r.left && x <= r.right && y >= r.top && y <= r.bottom;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_PAINT: PaintAll(hwnd); return 0;

    case WM_LBUTTONDOWN: {
        int mx = LOWORD(lp), my = HIWORD(lp);
        RECT rc; GetClientRect(hwnd, &rc);
        int winH = rc.bottom;

        // Quality dropdown items
        if (g_ddQualOpen) {
            if (PtIn(mx, my, g_ddQualHalf)) {
                g_quality = Quality::Half; g_ddQualOpen = false;
                if (g_selected >= 0) LoadImageAsync(g_selected, g_quality);
                InvalidateRect(hwnd, nullptr, FALSE); return 0;
            }
            if (PtIn(mx, my, g_ddQualFull)) {
                g_quality = Quality::Full; g_ddQualOpen = false;
                if (g_selected >= 0) LoadImageAsync(g_selected, g_quality);
                InvalidateRect(hwnd, nullptr, FALSE); return 0;
            }
            g_ddQualOpen = false; InvalidateRect(hwnd, nullptr, FALSE);
        }

        // Import button
        RECT importRc = { LEFT_PANEL_W + 10, 5, LEFT_PANEL_W + 140, TOOLBAR_H - 5 };
        if (PtIn(mx, my, importRc)) { ImportAssets(hwnd); return 0; }

        // Quality dropdown button
        if (PtIn(mx, my, g_ddQualBtnRc)) {
            g_ddQualOpen = !g_ddQualOpen;
            InvalidateRect(hwnd, nullptr, FALSE); return 0;
        }

        // Left panel clicks
        if (mx < LEFT_PANEL_W) {
            HandleLeftPanelClick(mx, my);
            return 0;
        }

        // Filmstrip clicks
        int stripY = winH - FILMSTRIP_H;
        if (my >= stripY) {
            int x = LEFT_PANEL_W + THUMB_PAD;
            for (int i = 0; i < (int)g_images.size(); i++) {
                if (mx >= x && mx <= x + THUMB_W) {
                    if (g_selected != i) {
                        g_selected = i;
                        LoadImageAsync(i, g_quality);
                        InvalidateRect(hwnd, nullptr, FALSE);
                    }
                    break;
                }
                x += THUMB_W + THUMB_PAD;
            }
        }
        return 0;
    }

    case WM_MOUSEMOVE:
        HandleLeftPanelMouseMove(LOWORD(lp), HIWORD(lp), (wp & MK_LBUTTON) != 0);
        return 0;

    case WM_LBUTTONUP:
        HandleLeftPanelMouseUp();
        return 0;

    case WM_SIZE: InvalidateRect(hwnd, nullptr, FALSE); return 0;

    case WM_DESTROY:
        for (auto& e : g_images) {
            delete e.thumb;
            delete e.proxyDisplay;
            delete e.fullDisplay;
        }
        PostQuitMessage(0); return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int nCmdShow)
{
    BuildLUTs();

    GdiplusStartupInput gsi;
    GdiplusStartup(&g_gdiplusToken, &gsi, nullptr);

    HICON hIcon = LoadIcon(hInst, MAKEINTRESOURCE(IDI_DNGVIEWER));

    WNDCLASSEX wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(CLR_BG);
    wc.hIcon = hIcon;
    wc.hIconSm = hIcon;
    wc.lpszClassName = L"RAWtoLOG";
    RegisterClassEx(&wc);

    g_hwnd = CreateWindowEx(0, L"RAWtoLOG", L"RAWtoLOG",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1400, 860,
        nullptr, nullptr, hInst, nullptr);
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(CLR_BG);
    wc.lpszClassName = L"DNGViewerClass";
    RegisterClassEx(&wc);

    g_hwnd = CreateWindowEx(0, L"DNGViewerClass", L"DNG Viewer",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1400, 860,
        nullptr, nullptr, hInst, nullptr);

    ShowWindow(g_hwnd, nCmdShow);
    UpdateWindow(g_hwnd);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    delete[] g_lutGamma16;
    delete[] g_lutLog16;
    GdiplusShutdown(g_gdiplusToken);
    return (int)msg.wParam;
}