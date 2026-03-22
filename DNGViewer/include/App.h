#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <vector>
#include <string>
#include <mutex>
#include "Theme.h"

using namespace Gdiplus;

// ── Enums ───────────────────────────────────────────────────────
enum class Quality { Half, Full };
enum class ToneMode { Linear, Cineon };

// ── Per-image settings ──────────────────────────────────────────
struct ImageSettings {
    ToneMode tone = ToneMode::Linear;
    bool     logApplied = false;
    float    exposure = 0.0f;
};

// ── Raw linear buffer ───────────────────────────────────────────
struct LinearBuf {
    std::vector<UINT16> data;
    int w = 0, h = 0;
};

// ── Per-image entry ─────────────────────────────────────────────
struct ImageEntry {
    std::wstring  path;
    ImageSettings settings;
    Bitmap* thumb = nullptr;
    Bitmap* proxyDisplay = nullptr;
    Bitmap* fullDisplay = nullptr;
    float         proxyCachedExp = -999.f;
    ToneMode      proxyCachedTone = ToneMode::Linear;
    float         fullCachedExp = -999.f;
    ToneMode      fullCachedTone = ToneMode::Linear;
};

// ── Layout ──────────────────────────────────────────────────────
static const int TOOLBAR_H = 40;
static const int FILMSTRIP_H = 110;
static const int LEFT_PANEL_W = 220;
static const int THUMB_W = 90;
static const int THUMB_H = 90;
static const int THUMB_PAD = 10;

// ── Global state ────────────────────────────────────────────────
extern std::vector<ImageEntry> g_images;
extern int                     g_selected;
extern Quality                 g_quality;
extern std::mutex              g_mutex;
extern HWND                    g_hwnd;
extern ULONG_PTR               g_gdiplusToken;

// ── Toolbar dropdown ────────────────────────────────────────────
extern bool g_ddQualOpen;
extern RECT g_ddQualBtnRc;
extern RECT g_ddQualHalf;
extern RECT g_ddQualFull;

// ── Log dropdown ────────────────────────────────────────────────
extern bool g_ddLogOpen;
extern RECT g_ddLogBtnRc;
extern RECT g_ddLogItemLinear;
extern RECT g_ddLogItemCineon;
extern RECT g_applyLogBtnRc;

// ── Export dropdown ─────────────────────────────────────────────
extern bool g_ddExportOpen;
extern RECT g_ddExportBtnRc;
extern RECT g_ddExportPNG;
extern RECT g_ddExportTIFF;