#include "Renderer.h"
#include "Panels.h"

// ── Draw helpers ────────────────────────────────────────────────
static void Fill(Graphics& g, int x, int y, int w, int h, COLORREF c, int a = 255) {
    SolidBrush br(Color(a, GetRValue(c), GetGValue(c), GetBValue(c)));
    g.FillRectangle(&br, x, y, w, h);
}

static void DrawStr(Graphics& g, const wchar_t* text, int x, int y, int w, int h,
    COLORREF c, float size = 9.0f,
    StringAlignment ha = StringAlignmentCenter,
    StringAlignment va = StringAlignmentCenter)
{
    Font font(L"Segoe UI", size, FontStyleRegular, UnitPoint);
    SolidBrush br(Color(255, GetRValue(c), GetGValue(c), GetBValue(c)));
    StringFormat sf;
    sf.SetAlignment(ha);
    sf.SetLineAlignment(va);
    g.DrawString(text, -1, &font, RectF((REAL)x, (REAL)y, (REAL)w, (REAL)h), &sf, &br);
}

static void DrawBtn(Graphics& g, int x, int y, int w, int h, const wchar_t* label)
{
    Fill(g, x, y, w, h, CLR_BTN);
    DrawStr(g, label, x, y, w, h, CLR_BTN_TEXT);
}

static void DrawDDPanel(Graphics& g, int px, int py, int pw, int itemH,
    const wchar_t* item1, const wchar_t* item2, bool firstSelected)
{
    Fill(g, px, py, pw, itemH * 2 + 4, CLR_DD_BG);
    Pen border(Color(255, GetRValue(CLR_DD_BOR), GetGValue(CLR_DD_BOR), GetBValue(CLR_DD_BOR)), 1.0f);
    g.DrawRectangle(&border, px, py, pw, itemH * 2 + 4);

    if (firstSelected)  Fill(g, px + 1, py + 2, pw - 2, itemH, CLR_DD_HOV);
    else                Fill(g, px + 1, py + itemH + 2, pw - 2, itemH, CLR_DD_HOV);

    DrawStr(g, item1, px, py + 2, pw, itemH, CLR_DD_TEXT, 9.0f);
    Pen div(Color(255, GetRValue(CLR_DD_BOR), GetGValue(CLR_DD_BOR), GetBValue(CLR_DD_BOR)), 1.0f);
    g.DrawLine(&div, px + 6, py + itemH + 2, px + pw - 6, py + itemH + 2);
    DrawStr(g, item2, px, py + itemH + 2, pw, itemH, CLR_DD_TEXT, 9.0f);
}

// ────────────────────────────────────────────────────────────────
void DrawToolbar(Graphics& g, int winW)
{
    int by = 5, bh = TOOLBAR_H - 10;

    DrawBtn(g, LEFT_PANEL_W + 10, by, 130, bh, L"+ Import Assets");

    int dx = LEFT_PANEL_W + 150, dw = 155;
    g_ddQualBtnRc = { dx, by, dx + dw, by + bh };
    const wchar_t* ql = (g_quality == Quality::Half)
        ? L"Quality: Half Proxy  \u25be"
        : L"Quality: Full Res  \u25be";
    DrawBtn(g, dx, by, dw, bh, ql);
}

// ────────────────────────────────────────────────────────────────
void DrawViewport(Graphics& g, int x, int y, int w, int h)
{
    Fill(g, x, y, w, h, CLR_BG);

    std::lock_guard<std::mutex> lk(g_mutex);
    Bitmap* vpBmp = nullptr;
    if (g_selected >= 0)
        vpBmp = (g_quality == Quality::Half)
        ? g_images[g_selected].proxyDisplay
        : g_images[g_selected].fullDisplay;

    if (vpBmp) {
        float imgW = (float)vpBmp->GetWidth(), imgH = (float)vpBmp->GetHeight();
        float scale = min((w - 40.f) / imgW, (h - 40.f) / imgH);
        int dw = (int)(imgW * scale), dh = (int)(imgH * scale);
        int dx = x + (w - dw) / 2, dy = y + (h - dh) / 2;
        g.DrawImage(vpBmp, dx, dy, dw, dh);

        // Badge
        bool logOn = g_images[g_selected].settings.logApplied;
        const wchar_t* badge = logOn ? L"CINEON LOG" : L"GAMMA 2.2";
        Font bf(L"Segoe UI", 7.5f, FontStyleRegular, UnitPoint);
        SolidBrush badgeBg(Color(BADGE_BG_ALPHA,
            GetRValue(CLR_BADGE_BG), GetGValue(CLR_BADGE_BG), GetBValue(CLR_BADGE_BG)));
        SolidBrush badgeTx(Color(255,
            GetRValue(CLR_BADGE_TEXT), GetGValue(CLR_BADGE_TEXT), GetBValue(CLR_BADGE_TEXT)));
        g.FillRectangle(&badgeBg, dx, dy, 90, 18);
        g.DrawString(badge, -1, &bf, PointF((REAL)(dx + 6), (REAL)(dy + 3)), &badgeTx);

    }
    else if (g_selected >= 0) {
        DrawStr(g, L"Loading...", x, y, w, h, CLR_TEXT_DIM, 10.f);
    }
    else {
        DrawStr(g, L"Import DNG files to begin", x, y, w, h, CLR_TEXT_DIM, 11.f);
    }
}

// ────────────────────────────────────────────────────────────────
void DrawFilmstrip(Graphics& g, int winW, int stripY)
{
    Fill(g, 0, stripY, winW, FILMSTRIP_H, CLR_STRIP);
    Pen sep(Color(255, GetRValue(CLR_SEP), GetGValue(CLR_SEP), GetBValue(CLR_SEP)), 1.0f);
    g.DrawLine(&sep, 0, stripY, winW, stripY);

    std::lock_guard<std::mutex> lk(g_mutex);
    int x = LEFT_PANEL_W + THUMB_PAD;
    for (int i = 0; i < (int)g_images.size(); i++) {
        int ty = stripY + (FILMSTRIP_H - THUMB_H) / 2;
        Fill(g, x, ty, THUMB_W, THUMB_H, CLR_THUMB_BG);
        if (g_images[i].thumb)
            g.DrawImage(g_images[i].thumb, x, ty, THUMB_W, THUMB_H);

        // Blue dot if log applied
        if (g_images[i].settings.logApplied) {
            SolidBrush dot(Color(255, 30, 30, 30));
            g.FillEllipse(&dot, x + THUMB_W - 10, ty + 2, 7, 7);
        }

        if (i == g_selected) {
            Pen selPen(Color(255, GetRValue(CLR_SEL), GetGValue(CLR_SEL), GetBValue(CLR_SEL)), 2.f);
            g.DrawRectangle(&selPen, x, ty, THUMB_W, THUMB_H);
        }
        x += THUMB_W + THUMB_PAD;
    }
}

// ────────────────────────────────────────────────────────────────
void DrawDropdowns(Graphics& g)
{
    if (!g_ddQualOpen) return;
    int px = g_ddQualBtnRc.left, py = g_ddQualBtnRc.bottom + 2;
    int pw = g_ddQualBtnRc.right - px, itemH = 28;
    g_ddQualHalf = { px, py,        px + pw, py + itemH + 2 };
    g_ddQualFull = { px, py + itemH + 2, px + pw, py + itemH * 2 + 4 };
    DrawDDPanel(g, px, py, pw, itemH,
        L"Half Proxy  (faster)", L"Full Resolution",
        g_quality == Quality::Half);
}

// ────────────────────────────────────────────────────────────────
void PaintAll(HWND hwnd)
{
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT rc; GetClientRect(hwnd, &rc);
    int winW = rc.right, winH = rc.bottom;

    HDC     memDC = CreateCompatibleDC(hdc);
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, winW, winH);
    HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, memBmp);

    Graphics g(memDC);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetInterpolationMode(InterpolationModeHighQualityBicubic);

    Fill(g, 0, 0, winW, winH, CLR_BG);
    Fill(g, 0, 0, winW, TOOLBAR_H, CLR_PANEL);
    DrawToolbar(g, winW);

    int vpH = winH - TOOLBAR_H - FILMSTRIP_H;
    DrawLeftPanel(g, vpH);
    DrawViewport(g, LEFT_PANEL_W, TOOLBAR_H, winW - LEFT_PANEL_W, vpH);
    DrawFilmstrip(g, winW, winH - FILMSTRIP_H);
    DrawDropdowns(g);

    BitBlt(hdc, 0, 0, winW, winH, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);
    EndPaint(hwnd, &ps);
}