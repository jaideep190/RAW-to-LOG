#include "Panels.h"
#include "ImageProcessor.h"
#include "Export.h"

static RECT s_sliderExpTrack = {};
static RECT s_exportBtnRc = {};
static bool s_exportDDOpen = false;
static RECT s_ddExportPNG_ = {};
static RECT s_ddExportTIFF_ = {};
static bool s_draggingExp = false;

// ── Draw helpers ────────────────────────────────────────────────
static void FillRc(Graphics& g, int x, int y, int w, int h, COLORREF c, int a = 255) {
    SolidBrush br(Color(a, GetRValue(c), GetGValue(c), GetBValue(c)));
    g.FillRectangle(&br, x, y, w, h);
}

static void DrawText_(Graphics& g, const wchar_t* text, int x, int y, int w, int h,
    COLORREF c, float size = 8.0f,
    StringAlignment ha = StringAlignmentNear,
    StringAlignment va = StringAlignmentCenter)
{
    Font font(L"Segoe UI", size, FontStyleRegular, UnitPoint);
    SolidBrush br(Color(255, GetRValue(c), GetGValue(c), GetBValue(c)));
    StringFormat sf;
    sf.SetAlignment(ha);
    sf.SetLineAlignment(va);
    g.DrawString(text, -1, &font, RectF((REAL)x, (REAL)y, (REAL)w, (REAL)h), &sf, &br);
}

static void DrawTextC(Graphics& g, const wchar_t* text, int x, int y, int w, int h,
    COLORREF c, float size = 8.5f)
{
    DrawText_(g, text, x, y, w, h, c, size, StringAlignmentCenter, StringAlignmentCenter);
}

static void DrawBtn(Graphics& g, int x, int y, int w, int h,
    const wchar_t* label, bool active = false)
{
    COLORREF bg = active ? CLR_BTN_ACT : CLR_BTN;
    FillRc(g, x, y, w, h, bg);
    if (active) {
        SolidBrush accent(Color(255, GetRValue(CLR_ACCENT), GetGValue(CLR_ACCENT), GetBValue(CLR_ACCENT)));
        g.FillRectangle(&accent, x, y, 3, h);
    }
    DrawTextC(g, label, x, y, w, h, CLR_BTN_TEXT);
}

static void DrawDDBtn(Graphics& g, int x, int y, int w, int h, const wchar_t* label)
{
    FillRc(g, x, y, w, h, CLR_BTN);
    DrawTextC(g, label, x, y, w, h, CLR_BTN_TEXT);
}

static void DrawSection(Graphics& g, int x, int y, int w, const wchar_t* label)
{
    DrawText_(g, label, x, y, w, 16, CLR_TEXT_DIM, 7.5f);
    Pen sep(Color(255, GetRValue(CLR_SEP), GetGValue(CLR_SEP), GetBValue(CLR_SEP)), 1.0f);
    g.DrawLine(&sep, x, y + 18, x + w, y + 18);
}

// ────────────────────────────────────────────────────────────────
void DrawLeftPanel(Graphics& g, int panelH)
{
    int px = 0, pw = LEFT_PANEL_W;
    FillRc(g, px, TOOLBAR_H, pw, panelH, CLR_PANEL_L);

    // Right border
    Pen border(Color(255, GetRValue(CLR_SEP), GetGValue(CLR_SEP), GetBValue(CLR_SEP)), 1.0f);
    g.DrawLine(&border, pw, TOOLBAR_H, pw, TOOLBAR_H + panelH);

    int cy = TOOLBAR_H + 20;
    int mx = px + 16;
    int mw = pw - 32;

    // ── DEVELOP section ─────────────────────────────────────────
    DrawSection(g, mx, cy, mw, L"DEVELOP");
    cy += 28;

    // Exposure label + value
    wchar_t evStr[16] = L"+0.00";
    if (g_selected >= 0) {
        float ev = g_images[g_selected].settings.exposure;
        swprintf(evStr, 16, ev >= 0 ? L"+%.2f" : L"%.2f", ev);
    }
    DrawText_(g, L"EXPOSURE", mx, cy, mw - 50, 16, CLR_TEXT_DIM, 7.5f);
    DrawText_(g, evStr, mx + mw - 50, cy, 50, 16, CLR_TEXT, 8.0f,
        StringAlignmentFar, StringAlignmentCenter);
    cy += 18;

    // Slider track
    int trackH = 4, thumbSz = 12;
    int trackY = cy + (16 - trackH) / 2;
    s_sliderExpTrack = { mx, cy, mx + mw, cy + 16 };
    FillRc(g, mx, trackY, mw, trackH, CLR_DD_HOV);

    if (g_selected >= 0) {
        float norm = (g_images[g_selected].settings.exposure + 4.0f) / 8.0f;
        int   fillW = (int)(norm * mw);
        int   thumbX = mx + fillW - thumbSz / 2;
        FillRc(g, mx, trackY, fillW, trackH, CLR_ACCENT);
        FillRc(g, thumbX, cy + (16 - thumbSz) / 2, thumbSz, thumbSz, CLR_BTN);
    }
    cy += 26;

    // ── LOG ENCODING section ────────────────────────────────────
    cy += 10;
    DrawSection(g, mx, cy, mw, L"LOG ENCODING");
    cy += 28;

    // Log dropdown button + Apply button
    int ddW = mw - 58, ddH = 26;
    int apW = 52;
    g_ddLogBtnRc = { mx,       cy, mx + ddW,    cy + ddH };
    g_applyLogBtnRc = { mx + ddW + 4, cy, mx + ddW + 4 + apW, cy + ddH };

    const wchar_t* toneName = L"Linear";
    if (g_selected >= 0 && g_images[g_selected].settings.tone == ToneMode::Cineon)
        toneName = L"Cineon Log";

    DrawDDBtn(g, mx, cy, ddW, ddH, toneName);
    bool logApplied = g_selected >= 0 && g_images[g_selected].settings.logApplied;
    DrawBtn(g, mx + ddW + 4, cy, apW, ddH, L"Apply", logApplied);
    cy += ddH + 4;

    // Log dropdown panel
    if (g_ddLogOpen) {
        int itemH = 26;
        FillRc(g, mx, cy, ddW, itemH * 2 + 4, CLR_DD_BG);
        Pen ddBor(Color(255, GetRValue(CLR_DD_BOR), GetGValue(CLR_DD_BOR), GetBValue(CLR_DD_BOR)), 1.0f);
        g.DrawRectangle(&ddBor, mx, cy, ddW, itemH * 2 + 4);

        bool isCineon = g_selected >= 0 && g_images[g_selected].settings.tone == ToneMode::Cineon;
        if (!isCineon) FillRc(g, mx + 1, cy + 2, ddW - 2, itemH, CLR_DD_HOV);
        else           FillRc(g, mx + 1, cy + itemH + 2, ddW - 2, itemH, CLR_DD_HOV);

        g_ddLogItemLinear = { mx, cy,        mx + ddW, cy + itemH + 2 };
        g_ddLogItemCineon = { mx, cy + itemH + 2, mx + ddW, cy + itemH * 2 + 4 };

        DrawTextC(g, L"Linear", mx, cy + 2, ddW, itemH, CLR_DD_TEXT, 8.5f);
        Pen div(Color(255, GetRValue(CLR_DD_BOR), GetGValue(CLR_DD_BOR), GetBValue(CLR_DD_BOR)), 1.0f);
        g.DrawLine(&div, mx + 6, cy + itemH + 2, mx + ddW - 6, cy + itemH + 2);
        DrawTextC(g, L"Cineon Log", mx, cy + itemH + 2, ddW, itemH, CLR_DD_TEXT, 8.5f);
        cy += itemH * 2 + 4 + 4;
    }

    // ── EXPORT section ──────────────────────────────────────────
    cy += 16;
    DrawSection(g, mx, cy, mw, L"EXPORT");
    cy += 28;

    int expBtnH = 28;
    s_exportBtnRc = { mx, cy, mx + mw, cy + expBtnH };
    DrawDDBtn(g, mx, cy, mw, expBtnH, L"Export Image  \u25be");
    cy += expBtnH + 2;

    if (s_exportDDOpen) {
        int itemH = 26;
        FillRc(g, mx, cy, mw, itemH * 2 + 4, CLR_DD_BG);
        Pen ddBor(Color(255, GetRValue(CLR_DD_BOR), GetGValue(CLR_DD_BOR), GetBValue(CLR_DD_BOR)), 1.0f);
        g.DrawRectangle(&ddBor, mx, cy, mw, itemH * 2 + 4);

        s_ddExportPNG_ = { mx, cy,          mx + mw, cy + itemH + 2 };
        s_ddExportTIFF_ = { mx, cy + itemH + 2,  mx + mw, cy + itemH * 2 + 4 };

        DrawTextC(g, L"Export as PNG", mx, cy + 2, mw, itemH, CLR_DD_TEXT, 8.5f);
        Pen div(Color(255, GetRValue(CLR_DD_BOR), GetGValue(CLR_DD_BOR), GetBValue(CLR_DD_BOR)), 1.0f);
        g.DrawLine(&div, mx + 6, cy + itemH + 2, mx + mw - 6, cy + itemH + 2);
        DrawTextC(g, L"Export as TIFF", mx, cy + itemH + 2, mw, itemH, CLR_DD_TEXT, 8.5f);
    }
}

// ────────────────────────────────────────────────────────────────
void HandleLeftPanelClick(int mx, int my)
{
    if (g_selected < 0) return;

    // Export dropdown items
    if (s_exportDDOpen) {
        if (mx >= s_ddExportPNG_.left && mx <= s_ddExportPNG_.right &&
            my >= s_ddExportPNG_.top && my <= s_ddExportPNG_.bottom) {
            s_exportDDOpen = false;
            ExportCurrent(g_hwnd, ExportFormat::PNG);
            InvalidateRect(g_hwnd, nullptr, FALSE); return;
        }
        if (mx >= s_ddExportTIFF_.left && mx <= s_ddExportTIFF_.right &&
            my >= s_ddExportTIFF_.top && my <= s_ddExportTIFF_.bottom) {
            s_exportDDOpen = false;
            ExportCurrent(g_hwnd, ExportFormat::TIFF);
            InvalidateRect(g_hwnd, nullptr, FALSE); return;
        }
        s_exportDDOpen = false;
        InvalidateRect(g_hwnd, nullptr, FALSE); return;
    }

    // Export button
    if (mx >= s_exportBtnRc.left && mx <= s_exportBtnRc.right &&
        my >= s_exportBtnRc.top && my <= s_exportBtnRc.bottom) {
        s_exportDDOpen = !s_exportDDOpen;
        InvalidateRect(g_hwnd, nullptr, FALSE); return;
    }

    // Log dropdown items
    if (g_ddLogOpen) {
        if (mx >= g_ddLogItemLinear.left && mx <= g_ddLogItemLinear.right &&
            my >= g_ddLogItemLinear.top && my <= g_ddLogItemLinear.bottom) {
            g_images[g_selected].settings.tone = ToneMode::Linear;
            g_ddLogOpen = false;
            InvalidateRect(g_hwnd, nullptr, FALSE); return;
        }
        if (mx >= g_ddLogItemCineon.left && mx <= g_ddLogItemCineon.right &&
            my >= g_ddLogItemCineon.top && my <= g_ddLogItemCineon.bottom) {
            g_images[g_selected].settings.tone = ToneMode::Cineon;
            g_ddLogOpen = false;
            InvalidateRect(g_hwnd, nullptr, FALSE); return;
        }
        g_ddLogOpen = false;
        InvalidateRect(g_hwnd, nullptr, FALSE); return;
    }

    // Log dropdown button
    if (mx >= g_ddLogBtnRc.left && mx <= g_ddLogBtnRc.right &&
        my >= g_ddLogBtnRc.top && my <= g_ddLogBtnRc.bottom) {
        g_ddLogOpen = !g_ddLogOpen;
        InvalidateRect(g_hwnd, nullptr, FALSE); return;
    }

    // Apply button — per image
    if (mx >= g_applyLogBtnRc.left && mx <= g_applyLogBtnRc.right &&
        my >= g_applyLogBtnRc.top && my <= g_applyLogBtnRc.bottom) {
        g_images[g_selected].settings.logApplied =
            !g_images[g_selected].settings.logApplied;
        {
            std::lock_guard<std::mutex> lk(g_mutex);
            delete g_images[g_selected].proxyDisplay;
            g_images[g_selected].proxyDisplay = nullptr;
            delete g_images[g_selected].fullDisplay;
            g_images[g_selected].fullDisplay = nullptr;
        }
        LoadImageAsync(g_selected, g_quality);
        InvalidateRect(g_hwnd, nullptr, FALSE); return;
    }

    // Exposure slider
    if (mx >= s_sliderExpTrack.left && mx <= s_sliderExpTrack.right &&
        my >= s_sliderExpTrack.top && my <= s_sliderExpTrack.bottom) {
        s_draggingExp = true;
        float norm = (float)(mx - s_sliderExpTrack.left) /
            (float)(s_sliderExpTrack.right - s_sliderExpTrack.left);
        norm = max(0.f, min(1.f, norm));
        g_images[g_selected].settings.exposure = norm * 8.0f - 4.0f;
        {
            std::lock_guard<std::mutex> lk(g_mutex);
            delete g_images[g_selected].proxyDisplay;
            g_images[g_selected].proxyDisplay = nullptr;
        }
        LoadImageAsync(g_selected, g_quality);
        InvalidateRect(g_hwnd, nullptr, FALSE);
    }
}

void HandleLeftPanelMouseMove(int mx, int my, bool lbDown)
{
    if (!lbDown || !s_draggingExp || g_selected < 0) return;
    float norm = (float)(mx - s_sliderExpTrack.left) /
        (float)(s_sliderExpTrack.right - s_sliderExpTrack.left);
    norm = max(0.f, min(1.f, norm));
    g_images[g_selected].settings.exposure = norm * 8.0f - 4.0f;
    {
        std::lock_guard<std::mutex> lk(g_mutex);
        delete g_images[g_selected].proxyDisplay;
        g_images[g_selected].proxyDisplay = nullptr;
    }
    LoadImageAsync(g_selected, g_quality);
    InvalidateRect(g_hwnd, nullptr, FALSE);
}

void HandleLeftPanelMouseUp() {
    s_draggingExp = false;
}